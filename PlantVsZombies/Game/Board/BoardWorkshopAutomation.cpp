#include "Board.h"
#include "Game/Workshop/WorkshopRoster.h"
#include "Game/Plant/Plant.h"
#include "Game/Plant/MagnetShroom.h"
#include "Game/Plant/PlantUpgradeRules.h"
#include "Game/Zombie/Zombie.h"
#include "Game/AudioSystem.h"
#include "ParticleSystem/ParticleSystem.h"
#include "GameApp.h"
#include <algorithm>
#include <format>

namespace {
using namespace Workshop;
using M = Machine;
using P = PlantType;
bool Alive(const Plant* plant) {
    return plant && plant->IsActive() && plant->mPlantHealth > 0 && plant->OccupiesGridSlot() && !plant->IsSquished();
}
bool Heavy(ZombieType type) {
    return FindElite(type) || type == ZombieType::ZOMBIE_GARGANTUAR || type == ZombieType::ZOMBIE_REDEYE_GARGANTUAR
        || type == ZombieType::ZOMBIE_GILDED_ZAMBONI || type == ZombieType::ZOMBIE_ZAMBONI
        || type == ZombieType::ZOMBIE_CATAPULT || type == ZombieType::ZOMBIE_ELITE_CATAPULT;
}
bool MatchesEnemy(ZombieType type, int enemy) {
    if (enemy == HeavyEnemies) return Heavy(type);
    if (enemy == EliteEnemies) return FindElite(type) != nullptr;
    return enemy == AnyEnemy || static_cast<int>(type) == enemy;
}

bool ArtilleryTarget(const Zombie* z) {
    return z && z->IsActive() && !z->IsDying() && z->HasHead() && !z->IsMindControlled()
        && z->CanBeTargetedByProjectile(false) && z->GetColliderComponent();
}

struct AimPoint {
    int id, row;
    Vector center;
};

/** 只在请求开火时收集可攻击的地面目标。按碰撞箱中心计算命中范围，避开进场动画和无头残躯。 */
std::vector<AimPoint> CollectTargets(Board& board, int row, bool mortar, int enemy) {
    std::vector<AimPoint> points;
    const int reach = mortar ? 1 : 0;
    for (int r = std::max(0,row-reach); r <= std::min(Rows-1,row+reach); ++r)
        board.mEntityRegistry.ForEachZombieInRow(r,[&](Zombie* z) {
            if (!ArtilleryTarget(z) || (!mortar && !MatchesEnemy(z->mZombieType,enemy))) return;
            const auto bounds = z->GetColliderComponent()->GetBoundingBox();
            const float x = bounds.x + bounds.w * .5f;
            if (x < 0 || x > SCENE_WIDTH) return;
            points.push_back({z->mZombieID,r,Vector(x,bounds.y + bounds.h*.5f)});
        });
    return points;
}

/** 同一优先级选离屋最近者，重叠时固定按实体 ID，存读档不依赖行桶顺序。 */
bool Nearer(const AimPoint& a, const AimPoint& b) {
    return a.center.x != b.center.x ? a.center.x < b.center.x : a.id < b.id;
}

/** 榴炮只瞄准中心路的敌人。排序后滑动左右边界，密集军团也只需一次扫描。 */
std::vector<int> MortarTargets(std::vector<AimPoint>& points, int row, Vector& impact) {
    std::ranges::sort(points,Nearer);
    const float radius = MortarRadius * CELL_COLLIDER_SIZE_X;
    size_t left = 0, right = 0, first = 0, count = 0;
    for (const auto& point : points) {
        if (point.row != row) continue;
        while (points[left].center.x < point.center.x - radius) ++left;
        while (right < points.size() && points[right].center.x <= point.center.x + radius) ++right;
        if (right-left <= count) continue;
        first = left;
        count = right-left;
        impact = point.center;
    }
    // 军团可能在同一格堆积数百只。单发破片数量有限，优先打离爆心最近的目标。
    if (count > MortarMaxTargets) {
        const auto distance = [=](const AimPoint& p) {
            const float dx = (p.center.x - impact.x) / CELL_COLLIDER_SIZE_X;
            const int dy = p.row - row;
            return dx*dx + dy*dy;
        };
        auto start = points.begin() + first;
        std::partial_sort(start,start+MortarMaxTargets,start+count,[&](const AimPoint& a, const AimPoint& b) {
            const float da = distance(a), db = distance(b);
            return da == db ? Nearer(a,b) : da < db;
        });
        count = MortarMaxTargets;
    }
    std::vector<int> result;
    result.reserve(count);
    for (size_t i = first; i < first+count; ++i) result.push_back(points[i].id);
    return result;
}

/** 面板预览与实际开火共用同一次选区算法，不改变战斗或消耗随机数。 */
std::vector<int> AimArtillery(Board& board, int index, Vector& impact) {
    auto& world = board.GetWorkshop();
    const auto& cell = world.Cells()[index];
    const int row = world.ActiveRoute(index), enemy = cell.field.enemies[world.ActivePlan(index)];
    const bool mortar = cell.type == M::ShockMortar;
    auto points = CollectTargets(board,row,mortar,enemy);
    if (mortar) return MortarTargets(points,row,impact);
    if (points.empty()) return {};
    const auto& point = *std::ranges::min_element(points,Nearer);
    impact = point.center;
    return {point.id};
}

/** A 控制自动开火，B 选择整套方案。各炮复核本拍仍在场的目标，避免对已击倒的铸帅重复付款。 */
std::string FireArtillery(Board& board, int index, bool automatic) {
    auto& world = board.GetWorkshop();
    const auto& cell = world.Cells()[index];
    const int row = world.ActiveRoute(index);
    const bool mortar = cell.type == M::ShockMortar;
    Vector impact;
    const auto targets = AimArtillery(board,index,impact);
    if (targets.empty()) return "当前方案没有可命中的目标";
    if (mortar && automatic && std::ssize(targets) < cell.setting) return "覆盖人数未达到开火门槛";
    if (!world.CommitSupport(index)) return "请检查本机冷却和储电";

    // 工坊火力走常规防具、承压分摊与单击限伤。本击不贯盾、不施加控制，也不冒充某一植物。
    for (int id : targets) {
        auto* z = board.mEntityRegistry.GetZombie(id);
        if (ArtilleryTarget(z)) z->TakeDamage(mortar ? MortarDamage : RailgunDamage,DamageSource::PLANT);
    }
    if (auto* particles = GetParticleSystem()) {
        if (mortar) {
            for (int r = std::max(0,row-1); r <= std::min(Rows-1,row+1); ++r)
                particles->EmitEffect("WorkshopMortarBurst",Vector(impact.x,board.GetCellCenterPosition(r,0).y));
        } else particles->EmitEffect("WorkshopRailImpact",impact);
    }
    AudioSystem::PlaySound(mortar ? ResourceKeys::Sounds::SOUND_EXPLOSION : ResourceKeys::Sounds::SOUND_MAGNETSHROOM,.35f);
    return {};
}

bool Attacker(const Plant* plant) {
    if (!Alive(plant)) return false;
    const auto* info = FindPlant(plant->mPlantType);
    return info && info->ammo < Ammo::RepairKit;
}
Plant* Target(const Board& board, const Workshop::Cell& c) {
    return c.field.shell ? board.GetPumpkinAt(c.route,c.field.column) : board.GetNormalPlantAt(c.route,c.field.column);
}
bool IsArmor(P type) { return type == P::PLANT_PUMPKINSHELL || type == P::PLANT_ICESTORAGENUT; }
}

int Board::WorkshopArtilleryCoverage(int index) {
    if (!mWorkshop || index < 0 || index >= CellCount || !IsArtillery(mWorkshop->Cells()[index].type)) return 0;
    Vector impact;
    return static_cast<int>(AimArtillery(*this,index,impact).size());
}

void Plant::SaveWorkshopRetrofit(nlohmann::json& data) const {
    if (mRetrofit == Retrofit::None) return;
    data["retrofit"] = {{"branch",static_cast<int>(mRetrofit)},{"remaining",mControlRemaining},{"cooldown",mControlCooldown}};
}

void Plant::LoadWorkshopRetrofit(const nlohmann::json& data) {
    if (!data.contains("retrofit")) return;
    const auto& value = data.at("retrofit");
    const auto& branch = value.at("branch");
    if (!CanRetrofit(mPlantType) || mBoard->GetWorkshop().CompletedWaves() < RetrofitWave
        || !branch.is_number_integer() || (branch != 1 && branch != 2)) throw std::runtime_error("工坊改装资格错误");
    mRetrofit = static_cast<Retrofit>(branch.get<int>());
    mControlRemaining = value.at("remaining").get<float>();
    mControlCooldown = value.at("cooldown").get<float>();
    if (!(mControlRemaining >= 0 && mControlRemaining <= ControlDuration && mControlCooldown >= 0
        && mControlCooldown <= ControlCooldown) || (mControlRemaining > 0 && mRetrofit != Retrofit::Wired))
        throw std::runtime_error("工坊改装计时错误");
}

bool Board::RetrofitWorkshopPlant(int plantID, Workshop::Retrofit branch) {
    if (!mWorkshop || mWorkshop->State() != Phase::Planning || mWorkshop->CompletedWaves() < RetrofitWave
        || (branch != Retrofit::Passive && branch != Retrofit::Wired)) return false;
    auto* plant = mEntityRegistry.GetPlant(plantID);
    if (!plant || !plant->CanModifyInWorkshop() || !CanRetrofit(plant->mPlantType) || plant->mRetrofit == branch
        || !mWorkshop->SpendEnergy(RetrofitCost)) return false;
    if (IsArmor(plant->mPlantType)) {
        if (plant->mRetrofit == Retrofit::Passive) ScaleWorkshopPlantHealth(plant,1.f / ArmorFactor);
        if (branch == Retrofit::Passive) ScaleWorkshopPlantHealth(plant,ArmorFactor);
    }
    plant->mRetrofit = branch;
    // 换装取消当前效果但保留已发生的冷却，反复换装不能刷新技能。
    plant->mControlRemaining = 0;
    return true;
}

/** 感应器只采样真实 Board；电信号变更仍在 World 的统一物流节拍上提交。 */
void Board::ObserveWorkshopProbes() {
    const auto& cells = mWorkshop->Cells();
    for (int i = 0; i < CellCount; ++i) {
        const auto& c = cells[i];
        if (!IsProbe(c.type) || c.type == M::ChargeProbe) continue;
        const int row = c.route;
        bool high = false;
        if (c.type == M::Proximity || c.type == M::HeavyProbe) {
            const float edge = GetCellCenterPosition(row,c.field.column).x + CELL_COLLIDER_SIZE_X * .5f;
            mEntityRegistry.ForEachZombieInRow(row,[&](Zombie* z) {
                if (high || !z || !z->IsActive() || z->IsDying() || z->IsMindControlled()) return;
                high = c.type == M::HeavyProbe ? z->HasHead() && MatchesEnemy(z->mZombieType,c.field.enemies[0])
                    : z->GetPosition().x <= edge;
            });
        } else if (c.type == M::Vacancy) high = !Alive(Target(*this,c));
        else if (c.type == M::HealthProbe) {
            auto low = [&](const Plant* p) {
                return Alive(p) && static_cast<int64_t>(p->mPlantHealth)*100 < static_cast<int64_t>(p->mPlantMaxHealth)*c.setting;
            };
            if (c.field.species < 0) high = low(Target(*this,c));
            else for (int col = 0; col < mColumns && !high; ++col) {
                const auto* p = c.field.shell ? GetPumpkinAt(row,col) : GetNormalPlantAt(row,col);
                high = low(p) && static_cast<int>(p->mPlantType) == c.field.species;
            }
        } else if (c.type == M::FireWatch && mWorkshop->EnemyCounts()[row]) {
            high = mWorkshop->QuietSeconds(row) >= c.setting;
            for (int col = 0; col < mColumns && !high; ++col) {
                const auto* p = GetNormalPlantAt(row,col);
                if (!Attacker(p)) continue;
                const int batch = p->mPlantType == P::PLANT_GATLINGPEA ? HeavyGatlingVolley
                    : p->mPlantType == P::PLANT_THREEPEATER ? HeavyThreepeaterVolley : 1;
                high = mWorkshop->Lanes()[row].Inventory(FindPlant(p->mPlantType)->ammo) < batch;
            }
        }
        mWorkshop->SampleProbe(i,high);
    }
}

bool Board::BindWorkshopPlant(int i, int row, int column, bool shell) {
    if (!mWorkshop || i < 0 || i >= CellCount || row < 0 || row >= Rows || column < 0 || column >= FrontColumns) return false;
    const auto type = mWorkshop->Cells()[i].type;
    if (!UsesPlantSlot(type)) return false;
    const auto* plant = shell ? GetPumpkinAt(row,column) : GetNormalPlantAt(row,column);
    if (type == M::Replanter && (!Alive(plant) || !FindPlant(plant->mPlantType))) return false;
    if (type == M::Controller && (!Alive(plant) || plant->GetRetrofit() != Retrofit::Wired)) return false;
    const int species = type == M::Replanter ? static_cast<int>(plant->mPlantType) : -1;
    return mWorkshop->SetRoute(i,row) && mWorkshop->SetFieldTarget(i,column,shell,species);
}

/** 高电平持续请求，目标和资源齐备时才结算；手动按钮不依赖 A 口。 */
std::string Board::ActivateWorkshopDevice(int i, bool automatic) {
    if (!mWorkshop || i < 0 || i >= CellCount || mWorkshop->State() != Phase::Assault) return "袭击开始后才能启动";
    const auto& c = mWorkshop->Cells()[i];
    const auto type = c.type;
    const int row = c.route;
    if (type == M::Controller) {
        if (!c.field.bound) return "请先去前线指定植物";
        auto* p = Target(*this,c);
        if (!p || !p->CanModifyInWorkshop() || p->mRetrofit != Retrofit::Wired) return "该格没有可用的电控改装植物";
        if (p->mControlCooldown > 0) return "植物正在冷却";
        if (!mWorkshop->CanDischarge(ControlKwh)) return "控制器储电不足";
        if (p->mPlantType == P::PLANT_ICESTORAGENUT) {
            if (!p->RestoreHealth(WiredRepairHealth)) return "坚果无需维修";
        } else if (p->mPlantType == P::PLANT_MAGNETSHROOM) {
            if (!static_cast<MagnetShroom*>(p)->TriggerWorkshopMagnet()) return "附近没有可吸取的装备";
        } else {
            if (Attacker(p) && !mWorkshop->EnemyCounts()[row]) return "本路还没有敌人";
            p->mControlRemaining = ControlDuration;
        }
        p->mControlCooldown = ControlCooldown;
        mWorkshop->Discharge(type);
        return {};
    }
    if (!IsSupport(type)) return "请先选中支援设备";
    if (c.SupportRemaining() > 0) return "这台设备正在冷却";
    if (!mWorkshop->CanDischarge(Support(type).kwh)) return "电池储量不够";
    if (IsArtillery(type)) return FireArtillery(*this,i,automatic);
    if (type == M::Replanter) {
        if (c.field.disarmed || c.field.species < 0) return "先重新记住一株植物";
        const auto* existing = Target(*this,c);
        const auto wanted = static_cast<P>(c.field.species);
        const auto* info = FindPlant(wanted);
        if (!info || !PlantUnlocked(*mWorkshop,*info)) return "还没解锁目标植物";
        if (existing && existing->mPlantType == wanted) return "目标仍在岗";
        if (existing && !c.field.pending) return "已有人接手，保留当前植物";
        // 从最终品种沿升级表回溯，每次只买紧邻现有基础株的一步。
        P step = wanted;
        while (IsUpgradePlantType(step) && (!existing || existing->mPlantType != UpgradeBasePlantType(step)))
            step = UpgradeBasePlantType(step);
        if (existing && !IsUpgradePlantType(step)) return "格内已有其他植物";
        if (auto reason = TryPlantInWorkshop(step,row,c.field.column,i); !reason.empty()) return reason;
        mWorkshop->ContinueReplant(i,step != wanted);
    } else if (type == M::CryoStation) {
        bool applied = false;
        mEntityRegistry.ForEachZombieInRow(row,[&](Zombie* z) {
            if (!z || !z->IsActive() || z->IsMindControlled() || z->IsDying()) return;
            const float before = z->GetFrozenTimer();
            // 持续高电平下各站只拦截新目标或已解冻者，避免下一拍就为同一批敌人再次耗电。
            if (automatic && before > 0) return;
            z->ApplyTimedFreeze(Support(type).duration);
            applied |= z->GetFrozenTimer() > before;
        });
        if (!applied) return "本路没有可冻结的目标";
    } else {
        Plant* target = nullptr;
        for (int col = 0; col < mColumns; ++col) for (auto* p : {GetNormalPlantAt(row,col),GetPumpkinAt(row,col)}) {
            if (!Alive(p)) continue;
            if (type == M::Overdrive && !Attacker(p)) continue;
            if (type == M::FieldRepair && (!p->CanReceiveHealing() || (target
                && int64_t(p->mPlantHealth)*target->mPlantMaxHealth >= int64_t(target->mPlantHealth)*p->mPlantMaxHealth))) continue;
            target = p;
        }
        if (!target) return "本路暂时没有适用的植物";
        if (type == M::FieldRepair) {
            if (!mWorkshop->SpendRepair(row,0)) return "请先给这一路送维修包";
            target->RestoreHealth(FieldRepairHealth);
        } else if (type == M::Overdrive && !mWorkshop->EnemyCounts()[row]) return "本路还没有敌人";
    }
    mWorkshop->CommitSupport(i);
    return {};
}

void Board::UpdateWorkshopAutomation(float dt, bool signalUpdated) {
    for (int id : mEntityRegistry.GetAllPlantIDs()) {
        auto* p = mEntityRegistry.GetPlant(id);
        if (!p || p->mRetrofit == Retrofit::None) continue;
        p->mControlRemaining = std::max(0.f,p->mControlRemaining - dt);
        p->mControlCooldown = std::max(0.f,p->mControlCooldown - dt);
    }
    // 只在电路提交时响应，避免跨波遗留的高电平在第一次现场采样前误扣储电。
    if (!signalUpdated) return;
    // 同拍按固定格位编号消耗储电和物料，原厂区先于东区。整路效果不叠加，自动站等效果结束再接力，手动仍可提前刷新。
    for (int i = 0; i < CellCount; ++i) {
        const auto& c = mWorkshop->Cells()[i];
        if ((!IsSupport(c.type) && c.type != M::Controller) || c.SupportRemaining() > 0) continue;
        if ((c.type == M::Overdrive && mWorkshop->OverdriveRemaining(c.route) > 0)
            || (c.type == M::Barrier && mWorkshop->BarrierRemaining(c.route) > 0)) continue;
        if (mWorkshop->PoweredSignal(i) || (c.manual && c.field.pending)) ActivateWorkshopDevice(i,true);
    }
}
