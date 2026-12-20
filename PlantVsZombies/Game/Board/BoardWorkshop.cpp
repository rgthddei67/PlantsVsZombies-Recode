#include "Board.h"
#include "Game/Workshop/WorkshopRoster.h"
#include "Game/Plant/MelonPult.h"
#include "Game/Plant/GatlingPea.h"
#include "Game/Plant/PlantUpgradeRules.h"
#include "Game/Plant/Plant.h"
#include "Game/Plant/GameDataManager.h"
#include "Game/Zombie/Zombie.h"
#include "Game/AudioSystem.h"
#include "GameInfoSaver.h"
#include "GameApp.h"
#include "DeltaTime.h"
#include "ResourceKeys.h"
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <format>
#include <cmath>

namespace {
constexpr float kWorkshopSpawnX = 1060.0f; // 复用草坪右侧正常出生区域，单位：世界像素
constexpr float kMarshalEntry = .92f; // 铸帅在最右列外侧亮旗，单位：格宽，保证持续冰缓时仍能看清预警
constexpr int kWorkshopFirstShooterColumn = 2; // 第一株站第三列，增援依次补到房屋方向

/** 把存活植株的剩余生命换算到新上限，整数四舍五入，同上限时逐点继承。 */
int RescaleLivingPlantHealth(int health, int oldMaximum, int newMaximum) {
    oldMaximum = std::max(1, oldMaximum);
    const auto scaled = static_cast<std::int64_t>(std::clamp(health, 1, oldMaximum)) * newMaximum;
    return std::max(1, static_cast<int>((scaled + oldMaximum / 2) / oldMaximum));
}
}

/** 准备期锁定开波天气；查看预报、重进场景或读档均不重新抽取。 */
void Board::PrepareWorkshopWeather()
{
    mCurrentWave = mWorkshop->CompletedWaves() + 1;
    InitializeWeather();
    PrepareWeatherForecast();
    RefreshWorkshopPowerWeather();
}

void Board::RefreshWorkshopPowerWeather()
{
    const bool preview = mWorkshop->State() == Workshop::Phase::Planning && HasWeatherForecast();
    const auto rain = preview ? GetForecastRainIntensity() : GetRainIntensity();
    const auto wind = preview ? (IsHeavyRainIntensity(rain) ? GetPendingHeavyTyphoonStrength() : TyphoonStrength::NONE) : GetTyphoonStrength();
    mWorkshop->SetPowerWeather(rain, wind);
}

void Board::InitializeWorkshopFrontline()
{
    if (!mWorkshop) return;
    mMaxWave = std::numeric_limits<int>::max(); // 工坊无奖杯终局，清波由独立经营状态结算
    mBoardState = BoardState::GAME;
    PrepareWorkshopWeather();
    for (int row = 0; row < Workshop::Rows; ++row)
        CreatePlant(PlantType::PLANT_PEASHOOTER, row, kWorkshopFirstShooterColumn);
    RefreshWorkshopObservation();
}

/** 只观测真实注册表，不复制生命、动画、位置或战斗状态机。 */
void Board::RefreshWorkshopObservation()
{
    if (!mWorkshop) return;
    std::array<int, Workshop::Rows> enemies{}, shooters{};
    for (int id : mEntityRegistry.GetAllZombieIDs()) {
        const auto* zombie = mEntityRegistry.GetZombie(id);
        if (zombie && zombie->IsActive() && !zombie->IsMindControlled() && !zombie->IsDying()
            && zombie->mRow >= 0 && zombie->mRow < Workshop::Rows) ++enemies[zombie->mRow];
    }
    for (int id : mEntityRegistry.GetAllPlantIDs()) {
        const auto* plant = mEntityRegistry.GetPlant(id);
        // 旧档的 shooters 计数表示主植物占位，外壳不占增援位置。
        if (plant && plant->mPlantType != PlantType::PLANT_PUMPKINSHELL && plant->IsActive()
            && plant->mPlantHealth > 0 && plant->mRow >= 0 && plant->mRow < Workshop::Rows)
            ++shooters[plant->mRow];
    }
    mWorkshop->ObserveFrontline(enemies, shooters);
    ObserveWorkshopProbes();
}

std::string Board::WorkshopPlantPlacementReason(PlantType type, int row, int column, int* totalCost, int replanter) {
    const auto* info = Workshop::FindPlant(type);
    if (!mWorkshop || !info) return "工坊尚未开放此植物";
    if (mWorkshop->State() == Workshop::Phase::Dead) return "基地已失守";
    if (mWorkshop->State() == Workshop::Phase::Assault && mWorkshop->ChallengeRules().lockFormation) return "阵地锁定：本波不能新种或原位改造，仍可修复";
    if (row < 0 || row >= Workshop::Rows || column < 0 || column >= Workshop::FrontColumns) return "请在前线草坪内种植";
    if (mWorkshop->CompletedWaves() < info->unlockWave) return "守住第 " + std::to_string(info->unlockWave) + " 波后解锁";
    if (!Workshop::PlantUnlocked(*mWorkshop, *info)) return "尚未获得本基地的委托蓝图";
    if (const float seconds = mWorkshop->PlantCooldown(info->key, replanter); seconds > 0)
        return std::format("{}补种冷却：还需 {:.1f} 秒", info->name, seconds);
    if (type == PlantType::PLANT_PUMPKINSHELL && GetPumpkinAt(row, column)) return "这格已有南瓜头，不能重复套壳";
    if (!CanPlantAt(type, row, column)) return type == PlantType::PLANT_WINTERMELON ? "请选一株可升级的西瓜投手"
        : type == PlantType::PLANT_DEEPWINTERMELON ? "请选一株冰瓜原位改造"
        : type == PlantType::PLANT_GATLINGPEA ? "请选一株普通豌豆射手原位改造" : "此格已有植物或暂时不能种植";
    const int planting = Workshop::PlantCost(*mWorkshop, *info);
    int difference = 0;
    if (IsUpgradePlantType(type)) {
        const auto* base = GetNormalPlantAt(row, column);
        const auto* original = base ? Workshop::FindPlant(base->mPlantType) : nullptr;
        if (!original) return "无法确认原株的升级费用";
        // 抵扣原株已买的攻速等级，保证先升级与先改造同价。蓝图首免只抵改造费。
        for (int level = 1; level < base->GetWorkshopUpgradeLevel(); ++level)
            difference += Workshop::UpgradeCost(info->cost, level) - Workshop::UpgradeCost(original->cost, level);
    }
    const int cost = planting + std::max(0, difference);
    if (mWorkshop->Energy() < cost) {
        if (difference > 0) return std::format("阳光不足，需 {} 阳光（改造 {} + 等级补差 {}）", cost, planting, difference);
        return std::format("阳光不足，需 {} 阳光", cost);
    }
    if (totalCost) *totalCost = cost;
    return {};
}

bool Board::PlaceWorkshopPlant(PlantType type, int row, int column) {
    return TryPlantInWorkshop(type, row, column, -1).empty();
}

std::string Board::TryPlantInWorkshop(PlantType type, int row, int column, int replanter) {
    int cost = 0;
    if (auto reason = WorkshopPlantPlacementReason(type, row, column, &cost, replanter); !reason.empty()) return reason;
    const auto& info = *Workshop::FindPlant(type);
    const bool isUpgrade = IsUpgradePlantType(type);
    int inheritedLevel = 1, oldHealth = 1, oldMaximum = 1;
    nlohmann::json inheritedRetrofit;
    if (isUpgrade) {
        const auto* base = GetNormalPlantAt(row, column);
        inheritedLevel = base->GetWorkshopUpgradeLevel();
        if (type == PlantType::PLANT_DEEPWINTERMELON) base->SaveWorkshopRetrofit(inheritedRetrofit);
        oldHealth = base->mPlantHealth;
        oldMaximum = base->mPlantMaxHealth;
    }
    if (cost > 0 && !mWorkshop->SpendEnergy(static_cast<float>(cost))) return "阳光不足";
    auto* plant = CreatePlayerPlant(type, row, column);
    if (!plant) { mWorkshop->RefundEnergy(static_cast<float>(cost)); return "无法创建植物"; }
    if (info.blueprint != Workshop::Blueprint::Count) mWorkshop->Tasks().ConsumeFreeUse(info.blueprint);
    if (type == PlantType::PLANT_GATLINGPEA) {
        static_cast<GatlingPea*>(plant)->InheritWorkshopLevel(inheritedLevel);
    } else if (type == PlantType::PLANT_WINTERMELON || type == PlantType::PLANT_DEEPWINTERMELON) {
        static_cast<MelonPult*>(plant)->InheritWorkshopLevel(inheritedLevel);
    }
    if (!inheritedRetrofit.is_null()) plant->LoadWorkshopRetrofit(inheritedRetrofit);
    mWorkshop->InterruptReplant(row,column,type == PlantType::PLANT_PUMPKINSHELL,false);
    if (isUpgrade) plant->mPlantHealth = RescaleLivingPlantHealth(oldHealth, oldMaximum, plant->mPlantMaxHealth);
    if (info.ammo != Workshop::Ammo::Count) mWorkshop->EnsureAmmoQuota(row, info.ammo);
    if (type == PlantType::PLANT_ICESTORAGENUT) mWorkshop->EnsureAmmoQuota(row, Workshop::Ammo::RepairKit);
    mWorkshop->StartPlantCooldown(info.key, GameDataManager::GetInstance().GetPlantCooldown(type), replanter);
    RefreshWorkshopObservation();
    return {};
}

float Board::GetWorkshopMoveMultiplier() const { return mWorkshop ? mWorkshop->ChallengeRules().movement : 1; }
float Board::GetWorkshopDamageMultiplier() const { return mWorkshop ? mWorkshop->Tasks().Bonuses().damage : 1; }
float Board::GetWorkshopZombieHealthMultiplier() const { return mWorkshop ? mWorkshop->ChallengeRules().health : 1; }

void Board::ScaleWorkshopPlantHealth(Plant* plant, float multiplier) {
    if (!plant || !plant->IsActive() || plant->mPlantHealth <= 0 || multiplier == 1) return;
    const int oldMaximum = plant->mPlantMaxHealth;
    plant->mPlantMaxHealth = std::max(1, static_cast<int>(std::lround(plant->mPlantMaxHealth * multiplier)));
    plant->mPlantHealth = RescaleLivingPlantHealth(plant->mPlantHealth, oldMaximum, plant->mPlantMaxHealth);
}

bool Board::ClaimWorkshopCommission(int index) {
    if (!mWorkshop) return false;
    const float previous = mWorkshop->Tasks().Bonuses().health;
    if (!mWorkshop->ClaimCommission(index)) return false;
    const float multiplier = mWorkshop->Tasks().Bonuses().health / previous;
    if (multiplier != 1) for (int id : mEntityRegistry.GetAllPlantIDs()) ScaleWorkshopPlantHealth(mEntityRegistry.GetPlant(id), multiplier);
    return true;
}

bool Board::RemoveWorkshopPlant(int plantID) {
    if (!mWorkshop || mWorkshop->State() == Workshop::Phase::Dead) return false;
    auto* plant = mEntityRegistry.GetPlant(plantID);
    if (!plant || !plant->IsActive() || plant->mPlantHealth <= 0 || plant->IsIceSealed()) return false;
    mWorkshop->InterruptReplant(plant->mRow, plant->mColumn, plant->mPlantType == PlantType::PLANT_PUMPKINSHELL,true);
    plant->Die(); RefreshWorkshopObservation(); return true;
}

/** 保留旧增援入口供旧脚本使用，从房屋侧起选择本行第一个可种植的格子。 */
bool Board::AddWorkshopShooter(int row, bool ice) {
    if (!mWorkshop || row < 0 || row >= Workshop::Rows) return false;
    const auto type = ice ? PlantType::PLANT_SNOWPEA : PlantType::PLANT_PEASHOOTER;
    for (int col = 0; col < Workshop::FrontColumns; ++col)
        if (WorkshopPlantPlacementReason(type, row, col).empty()) return PlaceWorkshopPlant(type, row, col);
    return false;
}

bool Board::BeginWorkshopAssault(bool reconnectPipes)
{
    if (!mWorkshop || mWorkshop->State() != Workshop::Phase::Planning) return false;
    nlohmann::json checkpoint;
    if (!GameInfoSaver::CaptureWorkshopFrontline(this, checkpoint) || !mWorkshop->StartAssault(reconnectPipes)) return false;
    mWorkshopBattleCheckpoint = std::move(checkpoint);
    mCurrentWave = mWorkshop->CompletedWaves() + 1;
    ConsumeWeatherForecast();
    RefreshWorkshopPowerWeather();
    AudioSystem::PlaySound(ResourceKeys::Sounds::SOUND_FIRSTWAVE, 0.7f);
    return true;
}

PlantType Board::UpgradeBasePlantType(PlantType type) const {
    return IsWorkshop() && type == PlantType::PLANT_GATLINGPEA ? PlantType::PLANT_PEASHOOTER : GetUpgradeBasePlantType(type);
}

bool Board::ReserveWorkshopAmmo(int row, PlantType type, int count)
{
    if (!mWorkshop) return true;
    const auto* info = Workshop::FindPlant(type);
    return info && info->ammo != Workshop::Ammo::Count && mWorkshop->ReserveAmmo(row, info->ammo, count);
}
void Board::RecordWorkshopPlantShot(PlantType type, int row) {
    if (!mWorkshop) return;
    mWorkshop->ObserveShot(row);
    if (const auto* info = Workshop::FindPlant(type); info && info->ammo != Workshop::Ammo::Count) mWorkshop->RecordShot(info->ammo);
}
/** 只收真实死亡的敌方尸骸；直接清理存活对象、越线及时间替换均不领取。 */
void Board::RecordWorkshopKill(const Zombie& zombie) {
    if (mWorkshop && zombie.mZombieID != mWorkshopRetiringBreach && !zombie.IsMindControlled() && (zombie.IsDying() || zombie.mBodyHealth <= 0)) mWorkshop->RecordKill(zombie.mZombieID);
}

/** 入侵者沿用 Zombie 的房屋判定；每只越线只扣一次基地生命，不干预走路或啃食。 */
void Board::RecordWorkshopBreach(int zombieID)
{
    if (!mWorkshop || mWorkshop->State() != Workshop::Phase::Assault) return;
    auto* zombie = mEntityRegistry.GetZombie(zombieID);
    if (!zombie || !zombie->IsActive()) return;
    const int previousBreach = mWorkshopRetiringBreach;
    mWorkshopRetiringBreach = zombieID;
    MarkTemporalTargetIrreversible(zombieID); // 已越线入侵不能通过时间锚再次扣基地生命。
    zombie->Die();
    mWorkshopRetiringBreach = previousBreach;
    mWorkshop->RecordBreach();
    if (mWorkshop->State() == Workshop::Phase::Dead) {
        mBoardState = BoardState::LOSE_GAME;
        AudioSystem::PlaySound(ResourceKeys::Sounds::SOUND_LOSTGAME, 0.65f);
    }
}

void Board::UpdateWorkshop()
{
    if (!mWorkshop || mWorkshop->State() != Workshop::Phase::Assault) return;
    const float dt = DeltaTime::GetDeltaTime();
    // 原生场景事务必须随袭击推进；准备期停表，已提交时间锚不能被提前清波丢弃。
    UpdateWeather(dt);
    RefreshWorkshopPowerWeather();
    UpdateIceTrails(dt);
    UpdatePolarFinaleRituals(dt);
    mShakeTimer = std::max(0.0f, mShakeTimer - dt);
    RefreshWorkshopObservation();
    const bool signalUpdated = mWorkshop->Tick(dt);
    mBoardFrameAccum += dt / DeltaTime::GetFixedStep();
    while (mBoardFrameAccum >= 1) { mBoardFrameAccum -= 1; ++mBoardFrame; }
    // 高密度波允许多路同一步入场；创建失败保留序号，交给下一逻辑步重试。
    for (int row = mWorkshop->NextSpawnRow(); row >= 0; row = mWorkshop->NextSpawnRow()) {
        const auto type = static_cast<ZombieType>(mWorkshop->NextSpawnType());
        const float x = type == ZombieType::ZOMBIE_LEGION_MARSHAL
            ? GetCellCenterPosition(row, Workshop::FrontColumns - 1).x + kMarshalEntry * CELL_COLLIDER_SIZE_X : kWorkshopSpawnX;
        auto* zombie = CreateZombie(type, row, x);
        if (!zombie) break;
        if (Workshop::FindElite(type)) {
            zombie->ApplyHealthMultiplier(mWorkshop->NextEliteHealthMultiplier());
            GameAPP::GetInstance().RecordWorkshopEliteEncounter(type);
        }
        mWorkshop->CommitSpawn();
    }
    UpdateWorkshopAutomation(dt,signalUpdated);
    UpdateWorkshopCannons();
    bool anyZombie = false;
    for (int id : mEntityRegistry.GetAllZombieIDs()) {
        const auto* zombie = mEntityRegistry.GetZombie(id);
        if (zombie && zombie->IsActive() && !zombie->IsMindControlled()) { anyZombie = true; break; }
    }
    if (mWorkshop->State() == Workshop::Phase::Assault && mWorkshop->RemainingSpawns() == 0 && (mWorkshop->TailRemaining() <= 0 || (!anyZombie && mTemporalAnchors.empty() && mPendingAuroraRifts.empty()))) {
        mWorkshop->CompleteAssault();
        if (mWorkshop->State() == Workshop::Phase::Planning) {
            mWorkshopBattleCheckpoint = nullptr;
            PrepareWorkshopWeather();
        }
    }
    UpdateZombieMetrics();
    AudioSystem::UpdateAdaptiveMusic(dt, mHostileZombieCountForMusic);
}

nlohmann::json Board::SaveWorkshopDocument()
{
    if (!mWorkshop) return nullptr;
    RefreshWorkshopObservation();
    auto document = mWorkshop->Save();
    document["frontlineVersion"] = 1;
    if (!GameInfoSaver::CaptureWorkshopFrontline(this, document["battle"])) return nullptr;
    document["battleCheckpoint"] = mWorkshopBattleCheckpoint;
    return document;
}

/** 仅恢复到新建 Board；调用方在失败时停止整个场景并保留磁盘原档。 */
bool Board::RestoreWorkshopDocument(const nlohmann::json& original, std::string& error)
{
    if (!mWorkshop) return false;
    try {
        auto document = original;
        if (!document.contains("battle")) {
            // 开发期简化前线档迁移：保留基地，未完成袭击回到原检查点，不猜造原生实体。
            if (document.at("state").at("phase").get<int>() != 0) {
                document["state"] = document.at("checkpoint"); document["checkpoint"] = nullptr;
            }
            if (!mWorkshop->Load(document, error)) return false;
            InitializeWorkshopFrontline();
            return true;
        }
        if (document.at("frontlineVersion") != 1) throw std::runtime_error("不支持的工坊前线版本");
        if (!GameInfoSaver::ValidateWorkshopFrontline(document.at("battle"), error)) return false;
        if (!document.at("battleCheckpoint").is_null()
            && !GameInfoSaver::ValidateWorkshopFrontline(document.at("battleCheckpoint"), error)) return false;
        if (!mWorkshop->Load(document, error)) return false;
        if ((mWorkshop->State() == Workshop::Phase::Planning) != document.at("battleCheckpoint").is_null())
            throw std::runtime_error("工坊前线检查点与阶段不一致");
        const auto expectedState = mWorkshop->State() == Workshop::Phase::Dead ? BoardState::LOSE_GAME : BoardState::GAME;
        if (document.at("battle").at("boardState") != static_cast<int>(expectedState))
            throw std::runtime_error("工坊阶段与真实前线状态不一致");
        if (!GameInfoSaver::RestoreWorkshopFrontline(this, document.at("battle"))) throw std::runtime_error("原生前线对象恢复失败");
        mWorkshopBattleCheckpoint = document.at("battleCheckpoint");
        mMaxWave = std::numeric_limits<int>::max();
        mHxyModeEnabled = false;
        if (mWorkshop->State() == Workshop::Phase::Planning) PrepareWorkshopWeather();
        else { InitializeWeather(); RefreshWorkshopPowerWeather(); }
        RefreshWorkshopObservation();
        return true;
    } catch (const std::exception& e) { error = e.what(); return false; }
}

nlohmann::json Board::WorkshopRetryDocument()
{
    if (!mWorkshop || mWorkshop->State() != Workshop::Phase::Dead) return nullptr;
    auto document = mWorkshop->RetryDocument();
    if (document.is_null()) return nullptr;
    document["frontlineVersion"] = 1;
    document["battle"] = mWorkshopBattleCheckpoint; document["battleCheckpoint"] = nullptr;
    return document;
}
