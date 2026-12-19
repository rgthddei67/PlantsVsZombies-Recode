#include "WorkshopZombies.h"
#include "DeltaTime.h"
#include "Game/AudioSystem.h"
#include "Game/Board/Board.h"
#include "Game/Plant/Plant.h"
#include "Game/Workshop/Workshop.h"
#include "ResourceManager.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace {
constexpr float kToolLead = 1.2f; // 装备开始预警前的进场时间，游戏秒
constexpr float kToolWarning = 2.8f; // 截料与号角的预警时间，游戏秒
constexpr int kCrewLimit = 6; // 每次号角至多鼓舞的同路友军数
constexpr float kCrewHeat = 4.5f; // 号角驱散同路小队寒冰后保持抗寒的游戏秒数
constexpr float kRivetHeat = 5.f; // 铆盾入场抗寒游戏秒数，使重盾有机会走进弹道
constexpr float kGiantHeat = 8.f; // 重锤与熔炉入场抗寒的游戏秒数，之后可再被冰缓、冻结
constexpr float kGiantStride = 2.15f; // 相对普通巨人的行军步频，蓄势、攻击和死亡不加速
constexpr int kHammerDamage = 9000; // 重锤对首层植物的单次伤害
constexpr int kFlameDamage = 5400; // 熔炉每次对前方两格分别造成的伤害
constexpr int kOpenMultiplier = 2; // 开炉蓄热时承受的植物伤害倍率
constexpr int kFirstRam = 9500, kPushDamage = 2600; // 叉车首撞与后续推撞的伤害
constexpr float kChargeSpeed = 3.2f, kPushSpeed = 1.35f; // 相对车辆原始速度曲线的首撞和再次启动倍率
constexpr float kStall = 3.f, kRecovery = 1.8f; // 首撞熄火和后续推撞间隔，游戏秒
constexpr char kBody[] = "Zombie_gargantua_body1"; // 原时间轴的轨道名保留了末尾缺 r 的拼写
constexpr const char* kCaps[]{"IMAGE_WS_HARDHAT", "IMAGE_WS_HARDHAT_2", "IMAGE_WS_HARDHAT_3"};
constexpr const char* kBeacons[]{"IMAGE_WS_BEACON", "IMAGE_WS_BEACON_2", "IMAGE_WS_BEACON_3"};
constexpr const char* kLights[]{"IMAGE_WS_BEACON_LIT", "IMAGE_WS_BEACON_LIT_2", "IMAGE_WS_BEACON_LIT_3"};
constexpr const char* kFurnaces[]{"IMAGE_WS_FURNACE", "IMAGE_WS_FURNACE_2", "IMAGE_WS_FURNACE_3"};
constexpr const char* kOpenFurnaces[]{"IMAGE_WS_FURNACE_OPEN", "IMAGE_WS_FURNACE_OPEN_2", "IMAGE_WS_FURNACE_OPEN_3"};

const Texture* Part(const char* key) {
    return ResourceManager::GetInstance().GetTexture(key, false);
}

/** 贴图以实际分件为锚。只在本槽设置显隐，不覆盖黄油、护甲等同轨附件。 */
void Mount(Animator& animator, const char* track, const char* slot, const char* key, float x, float y,
    float scale, bool visible = true, bool inFront = false) {
    animator.SetTrackFollowerImage(track, slot, Part(key), x, y, scale, scale, inFront, true, true);
    animator.SetTrackFollowerVisible(track, slot, visible);
}

/** 重击和热浪先打外壳，单次不溢出到同格内层，保留植物自有的防护和伤害响应。 */
void HitFrontLayer(Board& board, int row, int column, int damage) {
    if (column < 0) return;
    if (auto* target = board.GetTopPlantAt(row, column); target && target->IsActive() && !target->IsSquished())
        target->TakeDamage(damage, DamageSource::ZOMBIE);
}
}

void ApplyWorkshopEntryHeat(Zombie& zombie) {
    switch (zombie.mZombieType) {
    case ZombieType::ZOMBIE_RIVET_SHIELD:
        zombie.GrantControlImmunity(WorkshopThermalMask, kRivetHeat);
        break;
    case ZombieType::ZOMBIE_WALL_BREAKER:
    case ZombieType::ZOMBIE_FURNACE_GIANT:
        zombie.GrantControlImmunity(WorkshopThermalMask, kGiantHeat);
        break;
    default: break;
    }
}

int WorkshopWorkerWear(const Zombie& worker) {
    const auto hp = static_cast<std::int64_t>(worker.mBodyHealth);
    const auto maximum = static_cast<std::int64_t>(worker.mBodyMaxHealth);
    return hp * 2 <= maximum ? 2 : hp * 4 <= maximum * 3 ? 1 : 0;
}

void RivetShieldZombie::SetupZombie() {
    DoorZombie::SetupZombie();
    const auto stats = ZombieBirthVitalsRules::Get(mZombieType);
    mBodyHealth = mBodyMaxHealth = stats.body;
    mShieldHealth = mShieldMaxHealth = stats.shield;
    mAttackDamage = stats.bite;
    ApplyDoorImage();
    SyncHelmet();
}

void RivetShieldZombie::SyncHelmet() const {
    constexpr const char* helmets[]{"IMAGE_WS_RIVET_CAP", "IMAGE_WS_RIVET_CAP_2", "IMAGE_WS_RIVET_CAP_3"};
    Mount(*mAnimator, "anim_head1", "workshop_helmet", helmets[WorkshopWorkerWear(*this)], -7, -20, 1.f, HasHead());
}

void RivetShieldZombie::TakeBodyDamage(int damage) {
    const int before = WorkshopWorkerWear(*this);
    DoorZombie::TakeBodyDamage(damage);
    if (before != WorkshopWorkerWear(*this)) SyncHelmet();
}

void RivetShieldZombie::ZombieItemUpdate() const {
    DoorZombie::ZombieItemUpdate();
    SyncHelmet();
}

void RivetShieldZombie::HeadDrop() {
    DoorZombie::HeadDrop();
    mAnimator->SetTrackFollowerVisible("anim_head1", "workshop_helmet", false);
}

void RivetShieldZombie::OnTemporalCoreStateRestored() {
    DoorZombie::OnTemporalCoreStateRestored();
    SyncHelmet();
}

void RivetShieldZombie::RefreshEquipmentPresentationAfterRepair() {
    DoorZombie::RefreshEquipmentPresentationAfterRepair();
    SyncHelmet();
}

const char* RivetShieldZombie::GetDoorImageKey(ArmorBrokenState stage) const {
    switch (stage) {
    case ArmorBrokenState::NO_BROKEN: return "IMAGE_WS_RIVET_1";
    case ArmorBrokenState::A_LITTLE_BROKEN: return "IMAGE_WS_RIVET_2";
    case ArmorBrokenState::REALLY_BROKEN: return "IMAGE_WS_RIVET_3";
    default: return nullptr;
    }
}

void RivetShieldZombie::TakeDamage(int damage, DamageSource source, bool penetrate, bool discard,
    bool bypass, PlantDamageOrigin origin) {
    // 普通铁门被瓜弹同时打盾和本体；铆盾顶部敞开，投掷物只伤本体。
    if (StopsPiercingShots() && source == DamageSource::PLANT) {
        if (origin == PlantDamageOrigin::FromPlant(PlantType::PLANT_MELONPULT)) bypass = true;
        if (!bypass) {
            penetrate = false;
            discard = true;
        }
    }
    DoorZombie::TakeDamage(damage, source, penetrate, discard, bypass, origin);
}

void WorkshopWorkerZombie::SetupZombie() {
    Zombie::SetupZombie();
    const auto stats = ZombieBirthVitalsRules::Get(mZombieType);
    mBodyHealth = mBodyMaxHealth = stats.body;
    mAttackDamage = stats.bite;
    SyncTool();
}

void WorkshopWorkerZombie::TakeBodyDamage(int damage) {
    const int before = WorkshopWorkerWear(*this);
    Zombie::TakeBodyDamage(damage);
    if (before != WorkshopWorkerWear(*this)) SyncTool();
}

void WorkshopWorkerZombie::RefreshEquipmentPresentationAfterRepair() {
    Zombie::RefreshEquipmentPresentationAfterRepair();
    SyncTool();
}

void WorkshopOperatorZombie::SetupZombie() {
    mRemaining = kToolLead + kToolWarning;
    WorkshopWorkerZombie::SetupZombie();
}

float WorkshopOperatorZombie::GetInterruptibleSpecialActionRemaining() const {
    return mRemaining > 0 && mRemaining <= kToolWarning && HasHead() && !IsDying() && !IsMindControlled()
        ? mRemaining : -1.f;
}

bool WorkshopOperatorZombie::WarningLit() const {
    return GetInterruptibleSpecialActionRemaining() > 0 && static_cast<int>(mRemaining * 6) % 2 == 0;
}

void WorkshopOperatorZombie::ZombieUpdate(float delta) {
    if (!mBoard || !mBoard->IsWorkshop() || delta <= 0 || mRemaining <= 0 || !HasHead() || IsMindControlled()) return;
    const bool lit = WarningLit();
    // 机械工具的预热不随步态减速，硬控仍由 Zombie::Update 暂停。
    mRemaining = std::max(0.f, mRemaining - DeltaTime::GetDeltaTime());
    if (mRemaining == 0) ActivateTool();
    if (lit != WarningLit() || mRemaining == 0) SyncTool();
}

bool WorkshopOperatorZombie::InterruptUncommittedSpecialAction() {
    if (GetInterruptibleSpecialActionRemaining() <= 0) return false;
    mRemaining = 0;
    SyncTool();
    return true;
}

void WorkshopOperatorZombie::HeadDrop() {
    mRemaining = 0;
    Zombie::HeadDrop();
    // 基类的调用方在掉头钩子返回后才清除 mHasHead，不能在这里再按旧标志点亮工具。
    mAnimator->SetTrackFollowerVisible("anim_head1", "workshop_helmet", false);
    mAnimator->SetTrackFollowerVisible("anim_innerarm3", "workshop_tool", false);
}

void WorkshopOperatorZombie::OnMindControlled() {
    mRemaining = 0;
    SyncTool();
}

void WorkshopWorkerZombie::ZombieItemUpdate() const {
    Zombie::ZombieItemUpdate();
    SyncTool();
}

void WorkshopWorkerZombie::OnTemporalCoreStateRestored() {
    Zombie::OnTemporalCoreStateRestored();
    SyncTool();
}

bool WorkshopOperatorZombie::CaptureTemporalAbilityState(ZombieTemporalAbilityState& state) const {
    state.phase = mRemaining > 0 ? 1 : 0;
    state.remaining = mRemaining;
    return true;
}

void WorkshopOperatorZombie::RestoreTemporalAbilityState(const ZombieTemporalAbilityState& state) {
    // 时间锚只恢复工具本身；已写到路线、受益者的效果不会在恢复时再次提交。
    mRemaining = state.phase == 1 && HasHead() && !IsMindControlled()
        ? std::clamp(state.remaining, 0.f, kToolLead + kToolWarning) : 0.f;
    SyncTool();
}

void WorkshopOperatorZombie::SaveExtraData(nlohmann::json& data) const {
    data["toolRemaining"] = mRemaining;
}

void WorkshopOperatorZombie::LoadExtraData(const nlohmann::json& data) {
    mRemaining = HasHead() && !IsMindControlled() && !IsDying()
        ? std::clamp(data.at("toolRemaining").get<float>(), 0.f, kToolLead + kToolWarning) : 0.f;
    SyncTool();
}

void LineCutterZombie::SyncTool() const {
    const bool lit = WarningLit();
    Mount(*mAnimator, "anim_head1", "workshop_helmet", kCaps[WorkshopWorkerWear(*this)], -7, -20, 1.f, HasHead());
    Mount(*mAnimator, "anim_innerarm3", "workshop_tool", lit ? "IMAGE_WS_CUTTER_LIT" : "IMAGE_WS_CUTTER",
        -44, -30, 1.f, HasHead(), true);
}

void LineCutterZombie::ActivateTool() {
    mBoard->GetWorkshop().CutSupply(mRow);
    AudioSystem::PlaySound(ResourceKeys::Sounds::SOUND_LADDER_ZOMBIE, .4f);
}

void OverdriveForemanZombie::SyncTool() const {
    const bool lit = WarningLit();
    Mount(*mAnimator, "anim_head1", "workshop_helmet", (lit ? kLights : kBeacons)[WorkshopWorkerWear(*this)],
        -8, -34, 1.f, HasHead());
    Mount(*mAnimator, "anim_innerarm3", "workshop_tool", "IMAGE_WS_HORN", -39, -38, 1.f, HasHead(), true);
}

void OverdriveForemanZombie::ActivateTool() {
    // 锁定离领班最近的同路小队，等距按稳定 ID 排序。鼓舞沿用鼓手的独立来源与存档时钟。
    std::vector<Zombie*> crew;
    mBoard->mEntityRegistry.ForEachZombieInRow(mRow, [&](Zombie* target) {
        if (target != this && target->HasHead() && !target->IsMindControlled() && !Workshop::FindElite(target->mZombieType))
            crew.push_back(target);
    });
    const auto count = std::min(crew.size(), static_cast<size_t>(kCrewLimit));
    auto order = [x = GetPosition().x](const Zombie* z) { return std::pair{std::abs(z->GetPosition().x - x), z->mZombieID}; };
    std::partial_sort(crew.begin(), crew.begin() + count, crew.end(), [&](Zombie* a, Zombie* b) { return order(a) < order(b); });
    for (size_t i = 0; i < count; ++i) {
        crew[i]->GrantControlImmunity(WorkshopThermalMask, kCrewHeat);
        crew[i]->ApplyDrumInspiration(mZombieID);
    }
    EmitEquipmentParticles("IdentityDrumBeat", "anim_innerarm3", Vector(-32, -15));
    AudioSystem::PlaySound(ResourceKeys::Sounds::SOUND_GARGANTUAR_THUMP, .3f);
}

/** 令旗跟随躯干而非头部，侧身行进时扇柄仍握在内手。胸甲破损不增加独立防具。 */
void LegionMarshalZombie::SyncTool() const {
    constexpr const char* helmets[]{"IMAGE_WS_CROWN", "IMAGE_WS_CROWN_2", "IMAGE_WS_CROWN_3"};
    constexpr const char* armor[]{"IMAGE_WS_CUIRASS", "IMAGE_WS_CUIRASS_2", "IMAGE_WS_CUIRASS_3"};
    const int wear = WorkshopWorkerWear(*this);
    const bool raised = IsCommanding();
    const bool banner = HasHead() && !IsMindControlled() && !IsDying();
    mAnimator->SetTrackVisible("Zombie_tie", false);
    mAnimator->SetTrackVisible("anim_hair", false);
    Mount(*mAnimator, "Zombie_body", "standard", "IMAGE_WS_STANDARD", 32, raised ? -87.f : -70.f, 1.f, banner);
    Mount(*mAnimator, "Zombie_body", "cuirass", armor[wear], -9, -7, 1.f);
    Mount(*mAnimator, "anim_head1", "workshop_helmet", helmets[wear], -6, -47, 1.f, HasHead());
    // 军扇以扇柄为支点展开，行走和举旗时都扣在手掌上。
    const float spread = raised ? 1.18f : .94f;
    Mount(*mAnimator, "anim_innerarm3", "workshop_tool", "IMAGE_WS_FAN",
        5 - 29 * spread, 11 - 39 * spread, spread, banner, true);
}

ZombieMovementRules::BirthProfile WallBreakerZombie::GetBirthMovementProfile() {
    auto profile = GargantuarZombie::GetBirthMovementProfile();
    profile.abilityMinimum *= kGiantStride;
    profile.abilityMaximum *= kGiantStride;
    return profile;
}

float WallBreakerZombie::GetAbilityAnimSpeedMultiplier() const {
    const float pace = GargantuarZombie::GetAbilityAnimSpeedMultiplier();
    return GetPhase() == Phase::WALKING && !IsDying() ? pace * kGiantStride : pace;
}

void WallBreakerZombie::SetupZombie() {
    GargantuarZombie::SetupZombie();
    mBodyHealth = mBodyMaxHealth = ZombieBirthVitalsRules::Get(mZombieType).body;
}

void WallBreakerZombie::ApplyWeaponPresentation() const {
    mAnimator->SetTrackImage("Zombie_gargantuar_telephonepole", Part("IMAGE_WS_HAMMER"));
    Mount(*mAnimator, "anim_head1", "workshop_helmet", kCaps[GetDamageStage()], -11, -21, 1.22f);
}

void WallBreakerZombie::SmashPlants(int row, int column) {
    HitFrontLayer(*mBoard, row, column, kHammerDamage);
}

void FurnaceGiantZombie::ApplyWeaponPresentation() const {
    mAnimator->SetTrackVisible("Zombie_gargantuar_telephonepole", false);
    Mount(*mAnimator, kBody, "furnace", kFurnaces[GetDamageStage()], 45, -24, 1.f);
    Mount(*mAnimator, kBody, "furnace_open", kOpenFurnaces[GetDamageStage()], 45, -24, 1.f, WindingUp());
    Mount(*mAnimator, kBody, "furnace_fire", "IMAGE_WS_FLAME", -192, 25, .93f, HasAppliedSmash(), true);
}

void FurnaceGiantZombie::Update() {
    GargantuarZombie::Update();
    if (mIsPreview || mIsDead) return;
    mAnimator->SetTrackFollowerVisible(kBody, "furnace_open", WindingUp());
    const bool firing = HasAppliedSmash() && !mIsDying && !IsMindControlled();
    if (firing) {
        // 沿原砸击回收段先喷满两格再收束，右端始终留在喷口。停帧不推进火舌。
        const float t = SmashRecoveryProgress();
        const float size = .92f * (1.f - .87f * t * t) + .09f * std::sin(10.f * t);
        Mount(*mAnimator, kBody, "furnace_fire", "IMAGE_WS_FLAME", 7 - 214 * size, 63 - 44 * size, size, true, true);
    } else mAnimator->SetTrackFollowerVisible(kBody, "furnace_fire", false);
}

int FurnaceGiantZombie::AdjustIncomingDamage(int damage, DamageSource source, bool, bool) const {
    if (!WindingUp() || source != DamageSource::PLANT) return damage;
    return std::min(damage, std::numeric_limits<int>::max() / kOpenMultiplier) * kOpenMultiplier;
}

void FurnaceGiantZombie::SmashPlants(int row, int column) {
    HitFrontLayer(*mBoard, row, column, kFlameDamage);
    HitFrontLayer(*mBoard, row, column - 1, kFlameDamage);
    AudioSystem::PlaySound(ResourceKeys::Sounds::SOUND_JALAPENO, .28f);
}

void ArmoredForkliftZombie::SetupZombie() {
    ZamboniZombie::SetupZombie();
    mBodyHealth = mBodyMaxHealth = ZombieBirthVitalsRules::Get(mZombieType).body;
    mAnimator->SetTrackVisible("Zombie_zamboni_brush", false);
    ApplyDamageVisuals();
}

ZombieMovementRules::BirthProfile ArmoredForkliftZombie::GetBirthMovementProfile() {
    auto profile = ZamboniZombie::GetBirthMovementProfile();
    profile.velocityMinimum *= kChargeSpeed;
    profile.velocityMaximum *= kChargeSpeed;
    return profile;
}

void ArmoredForkliftZombie::ApplyDamageVisuals() const {
    ZamboniZombie::ApplyDamageVisuals();
    constexpr const char* hoods[]{"IMAGE_WS_HOOD_1", "IMAGE_WS_HOOD_2", "IMAGE_WS_HOOD_3"};
    mAnimator->SetTrackImage("Zombie_zamboni_1", Part(hoods[GetDamageStage()]));
    mAnimator->SetTrackImage("Zombie_zambonidriver_beanie", Part(kCaps[GetDamageStage()]));
    Mount(*mAnimator, "Zombie_zamboni_1", "forks", "IMAGE_WS_FORKS", -80, mStall > 0 ? -12.f : -25.f, 1.f, true, true);
}

float ArmoredForkliftZombie::GetBaseDriveSpeedMultiplier() const {
    return mStall > 0 ? 0.f : mImpacted ? kPushSpeed : kChargeSpeed;
}

bool ArmoredForkliftZombie::CanCrushPlant(const Plant* plant) const {
    return mStall <= 0 && ZamboniZombie::CanCrushPlant(plant);
}

VehicleCrushResponse ArmoredForkliftZombie::HitPlant(Plant& plant) {
    // 首撞只结算一次；重启后继续攻击挡路的最外层，不把同格南瓜和内层一起压掉。
    HitFrontLayer(*mBoard, plant.mRow, plant.mColumn, mImpacted ? kPushDamage : kFirstRam);
    mStall = mImpacted ? kRecovery : kStall;
    mImpacted = true;
    UpdateAnimSpeed();
    ApplyDamageVisuals();
    AudioSystem::PlaySound(ResourceKeys::Sounds::SOUND_GARGANTUAR_THUMP, .45f);
    mBoard->ShakeBoard(2.f, .5f);
    return {true, CELL_COLLIDER_SIZE_X * .15f};
}

void ArmoredForkliftZombie::ZombieUpdate(float delta) {
    if (delta <= 0) return;
    if (mStall > 0) {
        mStall = std::max(0.f, mStall - delta);
        if (mStall == 0) { ApplyDamageVisuals(); UpdateAnimSpeed(); }
    }
    ZamboniZombie::ZombieUpdate(delta);
}

bool ArmoredForkliftZombie::CaptureTemporalAbilityState(ZombieTemporalAbilityState& state) const {
    state.phase = mImpacted ? 1 : 0;
    state.remaining = mStall;
    return true;
}

void ArmoredForkliftZombie::RestoreTemporalAbilityState(const ZombieTemporalAbilityState& state) {
    mImpacted = state.phase == 1;
    mStall = mImpacted ? std::clamp(state.remaining, 0.f, kStall) : 0.f;
    ApplyDamageVisuals();
    UpdateAnimSpeed();
}

void ArmoredForkliftZombie::SaveExtraData(nlohmann::json& data) const {
    ZamboniZombie::SaveExtraData(data);
    data["impacted"] = mImpacted;
    data["stall"] = mStall;
}

void ArmoredForkliftZombie::LoadExtraData(const nlohmann::json& data) {
    mImpacted = data.at("impacted").get<bool>();
    mStall = mImpacted ? std::clamp(data.at("stall").get<float>(), 0.f, kStall) : 0.f;
    ZamboniZombie::LoadExtraData(data);
    UpdateAnimSpeed();
}
