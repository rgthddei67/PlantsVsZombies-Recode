#include "WorkshopRoster.h"
#include <cmath>

namespace Workshop {
namespace {
constexpr std::array<SupportSpec, 5> kSupport{{
    {.35, 20, 6}, // 超频：储电 kWh、全基地冷却秒、持续秒
    {.30, 15, 0}, // 维修：另消耗该路一包，瞬时生效
    {.60, 32, 3}, // 冷冻：整路，尊重目标自身免疫
    {.20, 8, 0},  // 补种：每次只提交一个正常种植步骤
    {.80, 40, 5}  // 防护：持续拦截该路植物伤害
}};
int SupportIndex(Machine type) { return static_cast<int>(type) - static_cast<int>(Machine::Overdrive); }
}
const SupportSpec& Support(Machine type) { return kSupport.at(SupportIndex(type)); }

bool ValidField(const Cell& cell) {
    const auto& t = cell.field;
    if (t.column < 0 || t.column >= FrontColumns || cell.route < 0 || cell.route >= Rows) return false;
    if ((cell.type == Machine::HealthProbe || cell.type == Machine::ChargeProbe) && (cell.setting < 1 || cell.setting > 100)) return false;
    if (cell.type == Machine::FireWatch && (cell.setting < 1 || cell.setting > 30)) return false;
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
    auto candidate = mCells[i];
    candidate.field = {column, shell, species};
    candidate.field.bound = candidate.type == Machine::Controller;
    if (!ValidField(candidate)) return false;
    if (species >= 0 && !PlantUnlocked(*this,*FindPlant(static_cast<PlantType>(species)))) return false;
    mCells[i].field = candidate.field;
    return true;
}
void World::ObserveShot(int row) {
    if (row >= 0 && row < Rows) mQuiet[row] = 0;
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
bool World::Discharge(double kwh) {
    if (!CanDischarge(kwh)) return false;
    mStoredKwh = std::max(0., mStoredKwh - kwh);
    mUsedKwh += kwh;
    return true;
}
float World::SupportRemaining(Machine type) const { return IsSupport(type) ? mSupportCooldowns[SupportIndex(type)] : 0; }
float World::OverdriveRemaining(int row) const { return row >= 0 && row < Rows ? mOverdrive[row] : 0; }
float World::BarrierRemaining(int row) const { return row >= 0 && row < Rows ? mBarrier[row] : 0; }
bool World::CommitSupport(Machine type, int row) {
    if (!IsSupport(type) || row < 0 || row >= Rows || SupportRemaining(type) > 0 || !Discharge(Support(type).kwh)) return false;
    mSupportCooldowns[SupportIndex(type)] = Support(type).cooldown;
    if (type == Machine::Overdrive) mOverdrive[row] = Support(type).duration;
    if (type == Machine::Barrier) mBarrier[row] = Support(type).duration;
    return true;
}
/** 支援设备只认真实 A 高电平，未接线时等待手动指令，避免新建即耗电。 */
bool World::PoweredSignal(int i) const {
    return Valid(i) && mCells[i].manual && mCells[i].inputs[0] >= 0 && mCells[mCells[i].inputs[0]].signal;
}
}
