#include "WorkshopAssault.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Workshop {
namespace {
constexpr std::array<float, 3> kPowerLevels{1, 1.2f, 1.4f}; // 升级功率倍率，增长低于产速，奖励升级效率
}

double PowerMeter::DirectKwh() const {
    double total = 0;
    for (const auto& [type, kwh] : direct) total += kwh;
    return total;
}
double PowerMeter::SampleSeconds() const {
    return elapsed - std::floor(elapsed) + (balances.size() - 1);
}

/** 每秒采一次累计值，差额包含支援脉冲与满储弃电。当前秒的扣电可立即反映在读数里。 */
void PowerMeter::Advance(float dt, const PowerInfo& power, double balance) {
    peakDemand = std::max(peakDemand, static_cast<double>(power.demand));
    if (power.supplied + .001f < power.demand) shortageSeconds += dt;
    const auto before = std::floor(elapsed);
    elapsed += dt;
    if (before == std::floor(elapsed)) return;
    pulse = 0;
    balances.push_back(balance);
    if (balances.size() > Window) balances.pop_front();
}

nlohmann::json PowerMeter::Save() const {
    nlohmann::json data = {{"elapsed",elapsed},{"peakDemand",peakDemand},{"shortageSeconds",shortageSeconds},
        {"pulse",pulse},{"peakPulse",peakPulse},{"balances",balances},{"partial",partial},{"direct",nlohmann::json::object()}};
    for (const auto& [type,kwh] : direct) data["direct"][Describe(type).key] = kwh;
    return data;
}

/** 展示账单也随检查点恢复；它不参与分电和付款。 */
void PowerMeter::Read(const nlohmann::json& data, double used) {
    auto check = [](bool ok) { if (!ok) throw std::runtime_error("工坊用电账单错误"); };
    auto number = [&](const nlohmann::json& value, double minimum = 0.) {
        check(value.is_number() && value >= minimum && value < 1e10);
        return value.get<double>();
    };
    elapsed = number(data.at("elapsed"));
    peakDemand = number(data.at("peakDemand"));
    shortageSeconds = number(data.at("shortageSeconds"));
    pulse = number(data.at("pulse"));
    peakPulse = number(data.at("peakPulse"));
    partial = data.at("partial").get<bool>();
    const auto& history = data.at("balances");
    check(history.is_array() && history.size() == std::min<double>(Window,std::floor(elapsed)+1));
    balances.clear();
    for (const auto& value : history) balances.push_back(number(value,-1e10));
    direct.clear();
    check(data.at("direct").is_object());
    for (const auto& [key,value] : data.at("direct").items()) {
        const auto type = FindMachine(key);
        check(IsSupport(type) || type == Machine::Controller);
        direct[type] = number(value);
    }
    check(shortageSeconds <= elapsed && pulse <= peakPulse && peakPulse <= DirectKwh() + 1e-6 && DirectKwh() <= used + 1e-6);
}

float RatedPower(Machine type, int level) {
    float base = 0;
    switch (type) {
    case Machine::Grower: case Machine::Recycler: base = 2; break;
    case Machine::PressureGrower: base = 2 * PressureGrowerPower; break;
    case Machine::SporeGrower: base = 3; break;
    case Machine::Cooler: case Machine::RepairAssembler: base = 4; break;
    case Machine::MelonGrower: base = 6; break;
    case Machine::WellPump: base = 1; break;
    default: break;
    }
    return base * 6.0f * kPowerLevels.at(level - 1); // 原功率刻度折算为 kW
}

int UnlockedGridLevel(int completedWaves) {
    int level = 1;
    while (level < static_cast<int>(GridUnlockWaves.size()) && completedWaves >= GridUnlockWaves[level]) ++level;
    return level;
}

bool IsPowerFacility(Machine type) { return type >= Machine::Battery && type <= Machine::Reactor; }

int World::ElectricityPrice() const {
    constexpr int earlyPrice = 60;   // 前八波购电单价，阳光/kWh
    constexpr int waveIncrease = 30; // 从第九波起，每波每 kWh 增收的阳光
    constexpr int maxSteps = 10;     // 连涨十次，第十八波达到 360 阳光/kWh
    return earlyPrice + waveIncrease * std::clamp(mCompletedWaves - 7, 0, maxSteps);
}

double World::StorageCapacity() const {
    const auto batteries = std::count_if(mCells.begin(), mCells.end(), [](const Cell& c) {
        return c.type == Machine::Battery && c.powerSource == MainPowerSource;
    });
    return BaseStorage + (mGridLevel - 1 + batteries) * BatteryStorage;
}

double World::Purchasable(double requested) const {
    if (mPhase != Phase::Planning || !std::isfinite(requested) || requested <= 0) return 0;
    return std::clamp(std::min(requested, mEnergy / ElectricityPrice()), 0.0,
        std::max(0.0, StorageCapacity() - mStoredKwh));
}

bool World::BuyElectricity(double requested) {
    const double amount = Purchasable(requested);
    // 报价受余额限制时全额结清，避免除后再乘的舍入让扣款超额或留下零头。
    const double price = ElectricityPrice();
    const double cost = amount == mEnergy / price ? mEnergy : std::min(mEnergy, amount * price);
    if (amount <= 0 || !SpendEnergy(cost)) return false;
    mStoredKwh += amount;
    return true;
}

void World::SetPowerWeather(RainIntensity rain, TyphoonStrength wind) {
    constexpr std::array<float, 4> solar{24, 18, 10, 4}; // 晴、小中大雨下单块光伏功率，kW
    constexpr std::array<float, 4> calmWind{6, 9, 12, 18}; // 无台风时四档天气的风电功率，kW
    constexpr std::array<float, 4> stormWind{18, 30, 42, 48}; // 大雨及各级台风的风电功率，kW
    const int index = std::clamp(static_cast<int>(rain), 0, 3);
    mSolarKw = solar[index];
    mWindKw = index == 3 ? stormWind.at(static_cast<int>(wind)) : calmWind[index];
}

float World::UnitGeneration(Machine type) const {
    if (type == Machine::Photovoltaic) return mSolarKw;
    if (type == Machine::Windmill) return mWindKw;
    return type == Machine::Reactor ? 96.0f : 0.0f;
}

int World::ReactorStartTotal() const {
    return static_cast<int>(std::ranges::count_if(mCells, &Cell::IsScheduledReactor)) * ReactorStartCost;
}

bool World::SetMachineRunning(int index, bool running) {
    if (Valid(index) && mCells[index].type == Machine::Reactor) {
        const auto& r = ReactorAt(index);
        if (mPhase != Phase::Planning || (running && (r.wreck || r.NeedsCooldownBeforeStart()))) return false;
        mCells[index].manual = running;
        return true;
    }
    if (!Valid(index) || mPhase == Phase::Dead || (RatedPower(mCells[index].type, mCells[index].level) == 0 && mCells[index].type != Machine::PowerBox)) return false;
    mCells[index].manual = running; return true;
}

/** 与生产事务使用相同的开工条件；需求在每个模拟子步开始时同时采样，避免格位先后改变分电。 */
bool World::CanProcess(int index) const {
    const auto& c = mCells[index];
    if (!Enabled(index)) return false;
    switch (c.type) {
    case Machine::WellPump:
        for (const auto& [owner, r] : mReactors) if (!r.wreck)
            for (int p = 0; p < 2; ++p) if (r.pumps[p] == index && !r.loose[p]) return true;
        return false;
    case Machine::Grower: case Machine::PressureGrower: case Machine::SporeGrower: case Machine::MelonGrower: {
        const float cost = c.type == Machine::SporeGrower ? SporeEnergy : c.type == Machine::MelonGrower ? MelonEnergy : GrowEnergy;
        return c.TotalStock() < Capacity(c.type, c.level) && mEnergy >= cost;
    }
    case Machine::Cooler: {
        const int recipe = c.processing ? c.recipe : ActivePlan(index);
        return c.Inventory(recipe ? Ammo::Melon : Ammo::Pea) > 0
            && c.Inventory(recipe ? Ammo::IceMelon : Ammo::Ice) < 5 && mEnergy >= (recipe ? IceMelonEnergy : CoolingEnergy);
    }
    case Machine::RepairAssembler: return c.Inventory(Ammo::Scrap) > 0 && c.Inventory(Ammo::RepairKit) < 5 && mEnergy >= RepairKitEnergy;
    case Machine::Recycler: return c.Inventory(Ammo::Scrap) > 0;
    default: return false;
    }
}

bool HasSignalInput(Machine type, int port) {
    if (IsProbe(type)) return false;
    if (type == Machine::Reactor) return port == 0 || port == 1;
    if (port == 1) return HasSelectionInput(type) || type == Machine::And || type == Machine::Or || type == Machine::Xor || type == Machine::Latch || type == Machine::Counter;
    return port == 0 && !IsPowerFacility(type) && type != Machine::Empty && RatedPower(type) == 0 && type != Machine::Switch && type != Machine::EnemySensor;
}

bool World::CanConnectPower(int source, int target) const {
    if (!Valid(target) || mPhase == Phase::Dead) return false;
    const auto type = mCells[target].type;
    if (IsPowerFacility(type)) {
        if (type == Machine::Reactor && mPhase != Phase::Planning) return false;
        if (type == Machine::Battery && source == -1 && mCells[target].powerSource == MainPowerSource
            && mStoredKwh > StorageCapacity() - BatteryStorage + 1e-8) return false;
        return source == -1 || source == MainPowerSource;
    }
    if (type != Machine::PowerBox && RatedPower(type) == 0) return false;
    if (source == -1) return true;
    if (type == Machine::PowerBox) return source == MainPowerSource;
    return Valid(source) && mCells[source].type == Machine::PowerBox;
}

bool World::ConnectPower(int source, int target) {
    if (!CanConnectPower(source, target)) return false;
    mCells[target].powerSource = source;
    if (mCells[target].type == Machine::Battery) mStoredKwh = std::min(mStoredKwh, StorageCapacity());
    return true;
}

float World::MachinePower(int index) const {
    if (!Valid(index) || !Enabled(index) || RatedPower(mCells[index].type) == 0) return 0;
    const int box = mCells[index].powerSource;
    if (!Valid(box) || mCells[box].type != Machine::PowerBox || mCells[box].powerSource != MainPowerSource || !Enabled(box)) return 0;
    return RatedPower(mCells[index].type, mCells[index].level) * (CanProcess(index) ? 1 : StandbyPowerRatio);
}

/** 每拍先汇总真实负载，再按优先层级分配；同级同比分配，未使用电力立即供下一层。 */
PowerNetwork World::Distribution(float seconds, Machine preview) const {
    PowerNetwork result;
    for (int i = 0; i < FactorySlots(); ++i) {
        const auto& c = mCells[i];
        if (c.type == Machine::Reactor) ++result.total.reactors;
        if (c.powerSource != MainPowerSource || !c.manual) continue;
        if (c.type == Machine::Reactor) {
            const float kw = mPhase == Phase::Planning ? UnitGeneration(c.type) : ReactorAt(i).power;
            result.total.online += kw > 0;
            result.total.nuclear += kw;
            result.total.generation += kw;
        } else result.total.generation += UnitGeneration(c.type);
    }
    std::array<int, CellCount> boxes;
    int boxCount = 0;
    for (int i = 0; i < FactorySlots(); ++i) if (mCells[i].type == Machine::PowerBox) {
        boxes[boxCount++] = i;
        auto& b = result.branches[i];
        b.connected = mCells[i].powerSource == MainPowerSource;
        b.enabled = b.connected && Enabled(i);
        b.priority = ActivePlan(i) == 1;
        b.speed = b.enabled ? 1 : 0;
    }
    for (int i = 0; i < FactorySlots(); ++i) if (RatedPower(mCells[i].type) > 0) {
        const int box = mCells[i].powerSource;
        if (box >= 0) result.branches[box].demand += MachinePower(i);
    }
    // 电网效率词条和供电挑战作用于每份加工所需的电力，空载不会凭空发电。
    const float efficiency = mCommissions.Bonuses().power * ChallengeRules().power;
    const float previewDemand = RatedPower(preview) / efficiency;
    result.total.demand = previewDemand;
    // 按实际配电箱遍历，两级分配无需每拍反复扫描扩建后的所有空格。
    for (int i = 0; i < boxCount; ++i) {
        auto& b = result.branches[boxes[i]];
        b.demand /= efficiency;
        result.total.demand += b.demand;
    }
    result.total.capacity = mLegacyAssault ? GridCapacities[mGridLevel - 1] * 6
        : static_cast<float>(std::min<double>(result.total.demand, result.total.generation + mStoredKwh * 3600 / seconds));
    float remaining = result.total.capacity, weighted = 0;
    for (bool priority : {true, false}) {
        float demand = priority ? 0 : previewDemand;
        for (int i = 0; i < boxCount; ++i) {
            const auto& b = result.branches[boxes[i]];
            if (b.priority == priority) demand += b.demand;
        }
        const float supply = std::min(remaining, demand);
        remaining -= supply; result.total.supplied += supply;
        const float ratio = demand > 0 ? supply / demand : 1;
        const float speed = ratio * ratio;
        weighted += demand * speed;
        for (int i = 0; i < boxCount; ++i) {
            auto& b = result.branches[boxes[i]];
            if (b.priority != priority || !b.enabled) continue;
            b.allocated = b.demand * ratio;
            b.speed = speed;
        }
    }
    result.total.speed = result.total.demand > 0 ? weighted / result.total.demand : 1;
    return result;
}

float World::MachineSpeed(int index) const {
    if (!Valid(index) || !Enabled(index) || mCells[index].powerSource < 0) return 0;
    return Distribution().branches[mCells[index].powerSource].speed;
}

PowerInfo World::Power() const { return Distribution().total; }

PowerInfo World::PowerAfterBuild(Machine type) const {
    return Distribution(FactoryStep, type).total;
}

bool World::ItemUnlocked(int item) const {
    constexpr std::array<int, ItemCount> waves{0, 3, 4, 5, 8, 10, 1}; // 各物资的已守住波次门槛
    return item < 0 || (item < ItemCount && mCompletedWaves >= waves[item]);
}

bool World::CanRepair(int row, float sunCost) const {
    return mPhase == Phase::Assault && row >= 0 && row < Rows && sunCost >= 0
        && mEnergy >= sunCost && mLanes[row].Inventory(Ammo::RepairKit) > 0;
}

bool World::SpendRepair(int row, float sunCost) {
    if (!CanRepair(row, sunCost)) return false;
    mEnergy -= sunCost; --mLanes[row].Inventory(Ammo::RepairKit); return true;
}

int World::AssaultStage() const {
    if (mPhase == Phase::Planning) return 0;
    return mSpawned < StageSpawnEnd(0) ? 0 : mSpawned < StageSpawnEnd(1) ? 1 : 2;
}

int World::FocusRoute(int stage) const {
    return AssaultPlan{mCompletedWaves + 1, mDifficulty, mOldSchedule, mOptionalSiege}.Focus(stage);
}
}
