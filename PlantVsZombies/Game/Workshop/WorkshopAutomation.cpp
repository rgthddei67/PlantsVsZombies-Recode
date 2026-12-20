#include "WorkshopRoster.h"
#include <cmath>

namespace Workshop {
namespace {
constexpr std::array<SupportSpec, 5> kSupport{{
    {.35, 20, 6}, // 超频：储电 kWh、单台冷却秒、持续秒
    {.30, 15, 0}, // 维修：另消耗该路一包，瞬时生效
    {.60, 32, 3}, // 冷冻：整路，尊重目标自身免疫
    {.20, 8, 0},  // 补种：每次只提交一个正常种植步骤
    {.80, 40, 5}  // 防护：持续拦截该路植物伤害
}};
int SupportIndex(Machine type) { return static_cast<int>(type) - static_cast<int>(Machine::Overdrive); }
}
const SupportSpec& Support(Machine type) {
    static constexpr SupportSpec railgun{1.80, 34, 0}; // 每次直接放电 kWh、每台冷却游戏秒、持续秒
    static constexpr SupportSpec mortar{1.25, 22, 0}; // 覆盖三路的瞬时炮击，独立计时
    if (type == Machine::Railgun) return railgun;
    if (type == Machine::ShockMortar) return mortar;
    return kSupport.at(SupportIndex(type));
}

bool ValidField(const Cell& cell) {
    const auto& t = cell.field;
    if (t.column < 0 || t.column >= FrontColumns || cell.route < 0 || cell.route >= Rows) return false;
    if ((cell.type == Machine::HealthProbe || cell.type == Machine::ChargeProbe) && (cell.setting < 1 || cell.setting > 100)) return false;
    if (cell.type == Machine::FireWatch && (cell.setting < 1 || cell.setting > 30)) return false;
    if (cell.type == Machine::ShockMortar && (cell.setting < 1 || cell.setting > MortarMaxTargets)) return false;
    for (int plan = 0; plan < 2; ++plan) {
        if (t.enemies[plan] == HeavyEnemies) continue;
        if ((cell.type != Machine::Railgun && (plan != 0 || cell.type != Machine::HeavyProbe)) || !EnemyName(t.enemies[plan])) return false;
    }
    if (t.bound && cell.type != Machine::Controller) return false;
    if ((t.disarmed || t.pending) && (cell.type != Machine::Replanter || t.species == -1 || (t.disarmed && t.pending))) return false;
    if (t.species == -1) return true;
    if (t.species < 0 || t.species >= static_cast<int>(PlantType::NUM_PLANT_TYPES)) return false;
    const auto* definition = FindPlant(static_cast<PlantType>(t.species));
    return definition && (cell.type == Machine::Replanter || cell.type == Machine::HealthProbe)
        && t.shell == (definition->type == PlantType::PLANT_PUMPKINSHELL);
}

bool World::SetFieldTarget(int i, int column, bool shell, int species) {
    if (!Valid(i) || mPhase == Phase::Dead || !IsFieldDevice(mCells[i].type)) return false;
    if (IsArtillery(mCells[i].type) || mCells[i].type == Machine::HeavyProbe) return false;
    auto candidate = mCells[i];
    candidate.field = {column, shell, species};
    candidate.field.bound = candidate.type == Machine::Controller;
    if (!ValidField(candidate)) return false;
    if (species >= 0 && !PlantUnlocked(*this,*FindPlant(static_cast<PlantType>(species)))) return false;
    mCells[i].field = candidate.field;
    return true;
}
/** 机身冷却跨波，卡片冷却在收波时清空。拆下的设备保留这两种计时，防止换格刷新。 */
void World::TickCooldowns(float dt, bool endWave) {
    auto tickPlants = [dt, endWave](PlantTimers& plants) {
        for (auto& [key, time] : plants) time -= dt;
        std::erase_if(plants, [endWave](const auto& entry) { return endWave || entry.second <= 0; });
    };
    tickPlants(mPlantCooldowns);
    for (auto& [id, plants] : mReplantCooldowns) tickPlants(plants);
    std::erase_if(mReplantCooldowns, [](const auto& entry) { return entry.second.empty(); });
    for (auto& [type, devices] : mRemovedSupport) {
        for (auto& device : devices) {
            device.remaining = std::max(0.f, device.remaining - dt);
            tickPlants(device.plants);
        }
        std::erase_if(devices, [](const auto& device) { return device.remaining == 0 && device.plants.empty(); });
    }
    std::erase_if(mRemovedSupport, [](const auto& entry) { return entry.second.empty(); });
}

void World::ObserveShot(int row) {
    if (row >= 0 && row < Rows) mQuiet[row] = 0;
}
bool World::SetEnemyTarget(int i, int plan, int enemy) {
    if (!Valid(i) || mPhase == Phase::Dead || plan < 0 || plan > 1 || !EnemyName(enemy)) return false;
    auto& c = mCells[i];
    if (c.type != Machine::Railgun && (c.type != Machine::HeavyProbe || plan != 0)) return false;
    c.field.enemies[plan] = enemy;
    return true;
}
void World::SampleProbe(int i, bool high) {
    if (Valid(i) && IsProbe(mCells[i].type)) mCells[i].field.observed = high;
}
void World::InterruptReplant(int row, int column, bool shell, bool shovel) {
    for (auto& c : mCells) if (c.type == Machine::Replanter && c.route == row
        && c.field.column == column && c.field.shell == shell && c.field.species >= 0) {
        c.field.pending = false;
        if (shovel) c.field.disarmed = true;
    }
}
void World::ContinueReplant(int index, bool pending) {
    if (!Valid(index) || mCells[index].type != Machine::Replanter) return;
    auto& t = mCells[index].field;
    t.pending = pending && !t.disarmed && t.species >= 0;
}
bool World::CanDischarge(double kwh) const {
    return mPhase == Phase::Assault && std::isfinite(kwh) && kwh > 0 && mStoredKwh + 1e-8 >= kwh;
}
bool World::Discharge(Machine source) {
    if (!IsSupport(source) && source != Machine::Controller) return false;
    const double kwh = IsSupport(source) ? Support(source).kwh : ControlKwh;
    if (!CanDischarge(kwh)) return false;
    mStoredKwh = std::max(0., mStoredKwh - kwh);
    mUsedKwh += kwh;
    mMeter.direct[source] += kwh;
    mMeter.pulse += kwh;
    mMeter.peakPulse = std::max(mMeter.peakPulse, mMeter.pulse);
    return true;
}
float World::OverdriveRemaining(int row) const { return row >= 0 && row < Rows ? mOverdrive[row] : 0; }
float World::BarrierRemaining(int row) const { return row >= 0 && row < Rows ? mBarrier[row] : 0; }
bool World::CommitSupport(int index) {
    if (!Valid(index)) return false;
    auto& c = mCells[index];
    if (!IsSupport(c.type) || c.SupportRemaining() > 0) return false;
    const auto& spec = Support(c.type);
    if (!Discharge(c.type)) return false;
    c.clock = spec.cooldown;
    // 通过选敌和供电检查、真正开炮后才有可供下一波参考的记录。
    if (mPhase == Phase::Assault && IsArtillery(c.type))
        ++(c.type == Machine::Railgun ? mDefense.rail : mDefense.mortar)[ActiveRoute(index)];
    if (c.type == Machine::Overdrive) mOverdrive[c.route] = spec.duration;
    if (c.type == Machine::Barrier) mBarrier[c.route] = spec.duration;
    return true;
}
/** 支援设备接到 A 口的真信号才允许自动启动，未接线时等待手动指令，避免新建即耗电。 */
bool World::PoweredSignal(int i) const {
    return Valid(i) && mCells[i].manual && mCells[i].inputs[0] >= 0 && mCells[mCells[i].inputs[0]].signal;
}
}
