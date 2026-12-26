#include "WorkshopAssault.h"
#include "WorkshopCommander.h"
#include "Workshop.h"
#include "WorkshopText.h"
#include "WorkshopRoster.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string_view>
#include <unordered_set>
#include <utility>

namespace Workshop {
namespace {
constexpr float kInitialEnergy = 600.0f; // 新基地启动能源，足以建立五行基础供弹与补充集光器
constexpr std::array<Definition, static_cast<size_t>(Machine::Count)> kDefinitions{{
    {"empty", "拆除", 0, 0, 0},
    {"solar", "集光器", 50, 0, 0},
    {"grower", "育豆机", 75, 0, 5},
    {"belt", "运输带", 5, 0, 1},
    {"splitter", "分流器", 30, 1, 4},
    {"store", "弹药仓", 40, 1, 60},
    {"feeder", "装填口", 20, 0, 5},
    {"switch", "开关", 5, 2, 0},
    {"enemy", "敌情器", 10, 2, 0},
    {"stock", "库存器", 10, 2, 0},
    {"and", "与门", 5, 2, 0},
    {"or", "或门", 5, 2, 0},
    {"not", "非门", 5, 2, 0},
    {"timer", "定时器", 10, 2, 0},
    {"latch", "记忆器", 10, 2, 0},
    {"cooler", "冷凝机", 100, ColdUnlockWave, 20},
    {"spore_grower", "孢子培养机", 100, 4, 10},
    {"melon_grower", "瓜果培育机", 150, 5, 5},
    {"salvage_port", "回收入口", 30, 1, 5},
    {"recycler", "回收机", 100, 1, 10},
    {"counter", "计数器", 15, 4, 0},
    {"cannon", "瓜弹炮台", 350, 6, CannonBufferPerAmmo * 2},
    {"power_box", "配电箱", 25, 0, 0},
    {"repair_assembler", "维修包生产机", 125, 10, 10},
    {"pressure_grower", "高压育豆机", 200, BlueprintUnlockWaves[static_cast<int>(Blueprint::PressureGrower)], 5},
    {"delay_relay", "延时继电器", 15, 6, 0},
    {"pulse", "单脉冲器", 15, 8, 0},
    {"stock_regulator", "库存调节器", 20, 10, 0},
    {"battery", "铜桥电池组", 600, 1, 0},
    {"photovoltaic", "折翼光伏板", 1500, 3, 0},
    {"windmill", "庭院风机", 2200, 5, 0},
    {"reactor", "戴夫微型核电站", 6500, ReactorUnlockWave, 0},
    {"well_pump", "庭院井泵", 350, ReactorUnlockWave, 0},
    {"proximity", "越线感应器", 60, 5, 0},
    {"health_probe", "血量检测器", 60, 5, 0},
    {"heavy_probe", "重型敌情器", 60, 5, 0},
    {"vacancy", "防线检测器", 60, 5, 0},
    {"fire_watch", "火力检测器", 60, 5, 0},
    {"charge_probe", "电量检测器", 60, 5, 0},
    {"overdrive", "火力超频站", 3000, 15, 0},
    {"field_repair", "紧急维修站", 4500, 17, 0},
    {"cryo_station", "冷冻发生器", 6000, 19, 0},
    {"replanter", "自动补种机", 7500, 21, 0},
    {"barrier", "电磁防护站", 9000, 25, 0},
    {"controller", "改装控制器", 500, 20, 0},
    {"railgun", "磁轨重炮", 15000, 65, 0, 4}, // 造价（阳光）、守波门槛、无物流缓存、同时在场 4 台，允许两组双炮集火
    {"shock_mortar", "震荡榴炮", 10500, 55, 0, 3}, // 同时在场 3 台，足够覆盖五路，仍需选择各炮的中心路
    {"xor", "异或门", 10, 6, 0}
}};

void Require(bool condition, const char* reason) {
    if (!condition) throw std::runtime_error(reason);
}
int ReadInt(const nlohmann::json& j, const char* key, int min, int max) {
    const auto& value = j.at(key);
    Require(value.is_number_integer(), "整数类型错误");
    if (value.is_number_unsigned()) Require(value.get<std::uint64_t>() <= static_cast<std::uint64_t>(max), "整数超出允许范围");
    const auto n = value.get<std::int64_t>();
    Require(n >= min && n <= max, "整数超出允许范围");
    return static_cast<int>(n);
}
float ReadFloat(const nlohmann::json& j, const char* key, float min, float max) {
    const auto& value = j.at(key);
    Require(value.is_number(), "数值类型错误");
    const double n = value.get<double>();
    if (!std::isfinite(n) || n < min || n > max) throw std::runtime_error(std::string("数值超出允许范围：") + key);
    return static_cast<float>(n);
}
std::uint64_t ReadLifetimeCount(const nlohmann::json& value, std::uint64_t limit = 1000000000000ULL) {
    Require(value.is_number_integer() && value >= 0 && value <= limit, "累计物料计数无效");
    return value.get<std::uint64_t>();
}
/** 固定长度库存与配额逐项验证整数，防止 JSON 浮点或溢出被隐式截断。 */
template<size_t N> std::array<int, N> ReadCounts(const nlohmann::json& j, const char* key, int maximum) {
    const auto& values = j.at(key);
    if (!values.is_array() || values.size() != N) throw std::runtime_error(std::string("计数长度错误：") + key);
    std::array<int, N> result{};
    for (size_t i = 0; i < N; ++i) {
        if (!values[i].is_number_integer() || values[i] < 0 || values[i] > maximum)
            throw std::runtime_error(std::string("计数越界：") + key);
        result[i] = values[i].get<int>();
    }
    return result;
}
bool ReadBool(const nlohmann::json& j, const char* key) {
    Require(j.at(key).is_boolean(), "布尔类型错误");
    return j.at(key).get<bool>();
}

/** v17/v18 只记录同类余时，无法识别上次启动的设备。每台现有设备继承一次，之后各自计时。 */
void MigrateSupportCooldowns(nlohmann::json& state) {
    constexpr std::array types{Machine::Overdrive, Machine::FieldRepair, Machine::CryoStation, Machine::Replanter, Machine::Barrier};
    const auto& times = state.at("supportCooldowns");
    Require(times.is_array() && times.size() == types.size(), "支援冷却数量错误");
    for (size_t i = 0; i < types.size(); ++i)
        Require(times[i].is_number() && times[i] >= 0 && times[i] <= Support(types[i]).cooldown, "支援冷却越界");
    for (auto& cell : state.at("cells")) {
        const auto type = FindMachine(cell.at("type").get<std::string>());
        const auto it = std::ranges::find(types, type);
        if (it != types.end()) cell.at("clock") = times[it - types.begin()];
    }
    state.erase("supportCooldowns");
}
}

const std::string& PlantDefinition::Role() const { return Text(std::string("plant.") + key + ".role"); }
const std::string& Definition::Description() const { return Text(std::string("machine.") + key + ".description"); }
const Definition& Describe(Machine type) { return kDefinitions.at(static_cast<size_t>(type)); }
Machine FindMachine(const std::string& key) {
    for (int i = 0; i < static_cast<int>(Machine::Count); ++i)
        if (key == kDefinitions[i].key) return static_cast<Machine>(i);
    return Machine::Count;
}
bool IsLogic(Machine type) { return IsProbe(type) || type == Machine::Xor || (type >= Machine::Switch && type <= Machine::Latch) || type == Machine::Counter
    || type == Machine::DelayRelay || type == Machine::Pulse || type == Machine::StockRegulator; }
bool IsStockSensor(Machine type) { return type == Machine::StockSensor || type == Machine::StockRegulator; }
bool HasSignalOutput(Machine type) { return IsLogic(type) || type == Machine::Reactor; }
bool IsTimedLogic(Machine type) { return type == Machine::Timer || type == Machine::DelayRelay || type == Machine::Pulse; }
bool HasSelectionInput(Machine type) { return IsArtillery(type) || type == Machine::Cooler || type == Machine::Feeder || type == Machine::Splitter || type == Machine::Cannon || type == Machine::PowerBox; }
bool HasDirectionalOutput(Machine type) {
    return type == Machine::Grower || type == Machine::PressureGrower || type == Machine::Belt || type == Machine::Splitter
        || type == Machine::Store || type == Machine::Cooler || type == Machine::SporeGrower
        || type == Machine::MelonGrower || type == Machine::SalvagePort || type == Machine::RepairAssembler;
}
const char* DirectionName(int direction) {
    constexpr std::array<const char*, 4> names{"右", "下", "左", "上"};
    return names[direction & 3];
}
bool CanUpgradeMachine(Machine type) { return type == Machine::Solar || type == Machine::Store || ProductionPeriod(type, 1) > 0; }
const char* AmmoName(int filter) {
    constexpr std::array<const char*, ItemCount> names{"普通", "寒冰", "孢子", "西瓜", "冰瓜", "维修包", "残骸"};
    return filter >= 0 && filter < ItemCount ? names[filter] : "混合";
}
float ProductionPeriod(Machine type, int level) {
    if (type == Machine::PressureGrower) return GrowPeriods.at(level - 1) / PressureGrowerRate;
    if (type == Machine::Grower || type == Machine::Cooler) return GrowPeriods.at(level - 1);
    if (type == Machine::SporeGrower) return SporePeriods.at(level - 1);
    if (type == Machine::MelonGrower) return MelonPeriods.at(level - 1);
    if (type == Machine::Recycler) return RecyclePeriods.at(level - 1);
    if (type == Machine::RepairAssembler) return RepairKitPeriods.at(level - 1);
    return 0;
}
Ammo ProducedItem(Machine type) {
    if (type == Machine::SporeGrower) return Ammo::Spore;
    if (type == Machine::MelonGrower) return Ammo::Melon;
    if (type == Machine::SalvagePort) return Ammo::Scrap;
    if (type == Machine::RepairAssembler) return Ammo::RepairKit;
    return Ammo::Pea;
}
int Cell::TakeStock(Ammo type, int amount) {
    Inventory(type) -= amount;
    if (type == Ammo::Scrap) return 0;
    auto& returned = returnedStock.at(static_cast<int>(type));
    const int taken = std::min(returned, amount);
    returned -= taken;
    return taken;
}
void Cell::AddStock(Ammo type, int amount, int returned) {
    Inventory(type) += amount;
    if (returned) returnedStock.at(static_cast<int>(type)) += returned;
}
namespace {
/** 冷凝机只交出成品，原料留在输入缓冲；物流设备可运送全部物料。 */
bool CanOutputItem(const Cell& cell, Ammo item) {
    if (cell.type == Machine::Cooler) return item == Ammo::Ice || item == Ammo::IceMelon;
    if (cell.type == Machine::RepairAssembler) return item == Ammo::RepairKit;
    if (cell.type == Machine::Grower || cell.type == Machine::PressureGrower || cell.type == Machine::SporeGrower || cell.type == Machine::MelonGrower || cell.type == Machine::SalvagePort)
        return item == ProducedItem(cell.type);
    return HasDirectionalOutput(cell.type) || cell.type == Machine::Feeder;
}
int CoolerOutputCount(const Cell& cell) { return cell.iceStock + cell.Inventory(Ammo::IceMelon); }

struct InputBuffer {
    int room;
    int slot; // 独立料仓按物料编号预留；共享料仓的所有物料都占用第 0 槽。
};

/** 调用方先检查入库类型；剩余容量和预留槽必须取自同一个料仓。 */
InputBuffer GetInputBuffer(const Cell& cell, Ammo item) {
    if (cell.type == Machine::Cooler || cell.type == Machine::RepairAssembler)
        return {5 - cell.Inventory(item), static_cast<int>(item)};
    if (cell.type == Machine::Cannon)
        return {CannonBufferPerAmmo - cell.Inventory(item), static_cast<int>(item)};
    return {Capacity(cell.type, cell.level) - cell.TotalStock(), 0};
}
}
int UpgradeCost(int baseCost, int currentLevel) {
    return currentLevel > 0 && currentLevel < MaxUpgradeLevel ? baseCost * currentLevel : 0;
}
int Capacity(Machine type, int level) {
    return type == Machine::Store ? StoreCapacities.at(level - 1) : Describe(type).capacity;
}
World::World() { Reset(); }

void World::Reset() {
    mDifficulty = Difficulty::Normal; mOldSchedule = mOptionalSiege = false;
    mCommissions.Reset();
    mWaveChallenge = Challenge::None;
    mSpawnRandom = 0xA341316Cu; mAssaultTypes.clear(); mRetryRoster.reset(); mPreviewRoster.reset();
    mDefense = {}; mFormations.clear();
    mRewardedZombieIDs.clear();
    mCells.assign(CellCount, {}); mLanes = {}; mEnemyCounts = {};
    mPlantCooldowns.clear(); mReplantCooldowns.clear(); mRemovedSupport.clear(); mOverdrive = {}; mBarrier = {}; mQuiet = {}; mSupplyCut = {};
    mReactors.clear(); mReactorShocks.clear(); mReactorKits = StartingReactorKits; mReactorRandom = 1;
    mPhase = Phase::Planning; mColumns = 10; mRows = 10; mHealth = BaseMaxHealth; mCompletedWaves = 0;
    mEnergy = kInitialEnergy; mTransportClock = 0; mSpawnClock = 0;
    mRemainingSpawns = 0; mSpawned = 0;
    mGridLevel = 1; mLegacyAssault = false;
    mStoredKwh = BaseStorage; mUsedKwh = mGeneratedKwh = mSpilledKwh = 0;
    mMeter = {};
    mTailRemaining = TailDuration;
    SetPowerWeather(RainIntensity::CLEAR, TyphoonStrength::NONE);
    mProduced = 0; mFired = 0; mDelivered = 0; mCheckpoint = nullptr;
    mProcessed = 0; mIceFired = 0; mPendingScrap = 0; mWaveScrap = 0; mRecycled = 0;
    // 两座集光器避免拆线耗尽能源后无法恢复；拆除仍返还原价。
    mCells[0].type = Machine::Solar;
    mCells[FactoryIndex(1, 0)].type = Machine::Solar;
    mCells[0].paidCost = mCells[FactoryIndex(1, 0)].paidCost = Describe(Machine::Solar).cost;
    mCells[StarterPowerBox].type = Machine::PowerBox;
    mCells[StarterPowerBox].powerSource = MainPowerSource;
}
bool World::Valid(int i) const { return i >= 0 && i < CellCount && FactoryRow(i) < mRows && FactoryColumn(i) < mColumns; }
bool World::Unlocked(Machine type) const {
    return type >= Machine::Empty && type < Machine::Count && Describe(type).unlockWave <= mCompletedWaves
        && (type != Machine::PressureGrower || mCommissions.Has(Blueprint::PressureGrower));
}
int World::BuildCost(Machine type) const {
    return type == Machine::PressureGrower && mCommissions.FreeUses(Blueprint::PressureGrower) > 0 ? 0 : Describe(type).cost;
}
// 允许调整产线和阵地；变更本波挑战或围攻选择时按新条件排兵。
bool World::CanReuseRoster(Challenge challenge) const {
    return mRetryRoster && mRetryRoster->challenge == challenge && mRetryRoster->optionalSiege == mOptionalSiege;
}
ThreatPreview World::NextThreatPreview() const {
    if (mPhase != Phase::Planning) return Workshop::NextThreatPreview(mCompletedWaves, &mAssaultTypes);
    const int wave = mCompletedWaves + 1;
    const auto challenge = mCommissions.ChallengeForWave(wave);
    if (CanReuseRoster(challenge)) return Workshop::NextThreatPreview(mCompletedWaves, &mRetryRoster->types);
    // 旧档已签挑战即使还没排兵也沿用旧规则；没有首发名额时，预告下一次登场。
    if (std::ranges::any_of(Elites, [wave](const auto& e) { return e.debut == wave; })
        && !ScheduledElites(wave, challenge).count) return Workshop::NextThreatPreview(wave);
    return Workshop::NextThreatPreview(mCompletedWaves);
}
int World::PlannedSpawnCount(int wave, Challenge challenge) const {
    const bool current = wave == mCompletedWaves + 1;
    if (current && CanReuseRoster(challenge)) return static_cast<int>(mRetryRoster->types.size());
    return AssaultPlan{wave, mDifficulty, current && mOldSchedule, current && mOptionalSiege}.Count(challenge, current && mLegacyAssault);
}
const char* World::DifficultyName() const {
    constexpr std::array names{"简单", "普通", "困难"};
    return names.at(static_cast<int>(mDifficulty));
}
std::string World::AssaultStatus() const {
    const int wave = mCompletedWaves + 1;
    const AssaultPlan plan{wave, mDifficulty, mOldSchedule, mOptionalSiege};
    const int total = mPhase == Phase::Planning ? PlannedSpawnCount(wave, mCommissions.ChallengeForWave(wave)) : mSpawned + mRemainingSpawns;
    if (plan.Breach() && mPhase == Phase::Assault)
        return std::format("攻坚第{}段 · 已入场 {}/{}", mSpawned < plan.FirstGroup(total) ? 1 : 2, mSpawned, total);
    if (plan.SiegeLanes() || plan.Formation() || plan.Breach()) return plan.Compact(total);
    if (ChallengeRules().mechanisms) return std::format("{} · {}只", ChallengeRules().name, total);
    if (FocusRoute(0) < 0) return std::format("五路来敌 · {}只", total);
    return std::format("主攻 {} → {} → {} 路 · {}只", FocusRoute(0) + 1, FocusRoute(1) + 1, FocusRoute(2) + 1, total);
}
bool World::FocusedLane(int row) const {
    const AssaultPlan plan{mCompletedWaves + 1, mDifficulty, mOldSchedule, mOptionalSiege};
    if (!plan.SiegeLanes() && !plan.Formation() && !plan.Breach()) return row == FocusRoute(AssaultStage());
    const int total = mPhase == Phase::Planning ? PlannedSpawnCount(mCompletedWaves + 1, mCommissions.ChallengeForWave(mCompletedWaves + 1)) : mRemainingSpawns + mSpawned;
    const int ordinal = mPhase == Phase::Planning ? 0 : std::max(0, std::min(mSpawned, total - 1));
    return plan.FocusedLane(row, ordinal, total, FocusRoute(AssaultStage()));
}
bool World::SetOptionalSiege(bool enabled) {
    if (mDifficulty != Difficulty::Easy || mPhase != Phase::Planning || mCompletedWaves + 1 < SiegeStartWave || mOldSchedule) return false;
    mOptionalSiege = enabled;
    return true;
}
EliteSchedule World::ScheduledElites(int wave, Challenge challenge) const {
    const bool current = wave == mCompletedWaves + 1;
    const std::vector<int>* committed = nullptr;
    if (current && mPhase != Phase::Planning) committed = &mAssaultTypes;
    else if (current && CanReuseRoster(challenge)) committed = &mRetryRoster->types;
    if (committed) {
        EliteSchedule result;
        for (int i = 0; i < static_cast<int>(committed->size()); ++i) {
            const auto type = static_cast<ZombieType>((*committed)[i]);
            if (FindElite(type)) result.entries[result.count++] = {type, i};
        }
        return result;
    }
    const AssaultPlan plan{wave, mDifficulty, current && mOldSchedule, current && mOptionalSiege};
    return plan.PlanElites(PlannedSpawnCount(wave, challenge), challenge, mSpawnRandom);
}
std::string World::EliteForecast(int wave, Challenge challenge) const {
    const auto elites = ScheduledElites(wave, challenge);
    if (!elites.count) return {};
    const bool current = wave == mCompletedWaves + 1;
    const AssaultPlan plan{wave, mDifficulty, current && mOldSchedule, current && mOptionalSiege};
    const int total = current && mPhase != Phase::Planning ? mSpawned + mRemainingSpawns : PlannedSpawnCount(wave, challenge);
    const auto& rules = DescribeChallenge(challenge);
    const bool timed = plan.UsesVanguard(challenge);
    std::string result = std::format("精英{}只 · ", elites.count);
    if (timed) result += "预计登场时间（从开波算起）";
    int previousRow = -1;
    float previousTime = 0;
    for (int i = 0; i < elites.count; ++i) {
        const auto [type, ordinal] = elites.entries[i];
        const int row = plan.SpawnRow(ordinal, total) + 1;
        if (timed) {
            // 直接读实际序号。旧版跨波重试可能没有协攻，不能给两只相距很远的精英画跟进箭头。
            const float time = FirstSpawnSeconds + plan.Arrival(ordinal, total);
            if (row == previousRow && time - previousTime < 1.5f * VanguardGap) result += " → ";
            else result += std::format("\n{}路 ", row);
            result += std::format("{:.0f}秒 {}", time, FindElite(type)->name);
            previousRow = row;
            previousTime = time;
        } else {
            if (i) result += i == 2 || i == 5 ? "\n" : "  ";
            result += std::format("{}路{}", row, FindElite(type)->name);
        }
        if (rules.TeamMember(i, elites.count) >= 0) result += "(委)";
    }
    return result;
}
/** 用临时随机状态完整排一次兵。比较委托或切换围攻只替换预告，确认开波时才推进正式随机流。 */
void World::PrepareRoster(Challenge challenge) const {
    if (CanReuseRoster(challenge) || (mPreviewRoster && mPreviewRoster->challenge == challenge
        && mPreviewRoster->optionalSiege == mOptionalSiege)) return;
    const AssaultPlan plan{mCompletedWaves + 1, mDifficulty, mOldSchedule, mOptionalSiege};
    const int count = plan.Count(challenge, mLegacyAssault);
    const auto elites = plan.PlanElites(count, challenge, mSpawnRandom);
    const auto scale = plan.CountScale(challenge);
    AssaultRoster roster{challenge, mOptionalSiege, mSpawnRandom};
    roster.types = RollAssaultTypes(plan.wave, count, roster.randomAfter, DescribeChallenge(challenge).eliteWeight, scale);
    plan.Arrange(roster.types, scale);
    elites.Apply(roster.types);
    roster.formations = ArrangeFormations(plan, roster.types, mDefense, mSpawnRandom, challenge);
    mPreviewRoster = std::move(roster);
}

std::string World::FormationForecast(int wave, Challenge challenge) const {
    if (wave <= CommanderUnlockWave(mDifficulty) || wave <= mCompletedWaves) return {};
    if (wave != mCompletedWaves + 1) return "敌方指挥官将在本波结束后安排支援";
    if (mOldSchedule) return {};
    const AssaultRoster* preview = nullptr;
    if (mPhase == Phase::Planning) {
        PrepareRoster(challenge);
        preview = CanReuseRoster(challenge) ? &*mRetryRoster : &*mPreviewRoster;
    }
    const auto& orders = preview ? preview->formations : mFormations;
    const auto& types = preview ? preview->types : mAssaultTypes;
    const AssaultPlan plan{wave, mDifficulty, mOldSchedule, mOptionalSiege};
    const int total = static_cast<int>(types.size());
    auto member = [&](int slot) {
        return std::format("{}路 {:.0f}秒 {}", plan.SpawnRow(slot, total) + 1,
            FirstSpawnSeconds + plan.Arrival(slot, total), EnemyName(types[slot]));
    };
    std::string result = orders.empty() ? "" : "指挥官调度";
    for (auto [a, b] : orders) {
        if (a > b) std::swap(a, b);
        result += std::format("\n{} ＋ {}", member(a), member(b));
    }
    return result;
}
std::string World::AssaultForecast(int wave, Challenge challenge) const {
    const bool current = wave == mCompletedWaves + 1;
    const AssaultPlan plan{wave, mDifficulty, current && mOldSchedule, current && mOptionalSiege};
    const int total = current && mPhase != Phase::Planning ? mSpawned + mRemainingSpawns : PlannedSpawnCount(wave, challenge);
    const auto elites = EliteForecast(wave, challenge);
    const auto& rules = DescribeChallenge(challenge);
    std::string legend;
    if (rules.Vanguard() && rules.difficulty == 2)
        legend = std::format("\n协攻血甲 · 点名×{:g}  自然精英×{:g}", VanguardTargetHealth, VanguardHealth);
    else if (rules.TeamSize() && rules.difficulty == 2)
        legend = std::format(" · 委托精英生命×{:g}", HardContractHealth);
    const auto routes = plan.Routes();
    const auto formations = FormationForecast(wave, challenge);
    return plan.Brief(total) + legend + (routes.empty() ? "" : "\n" + routes)
        + (elites.empty() ? "" : "\n" + elites) + (formations.empty() ? "" : "\n" + formations);
}
std::string World::AssaultForecast(int wave, const CommissionAssault& schedule) const {
    const AssaultPlan plan{wave, mDifficulty, schedule.oldSchedule, schedule.optionalSiege};
    return plan.Forecast(schedule.spawnCount);
}
std::optional<CommissionAssault> World::CommissionSchedule(const Commission& c) const {
    if (c.assault || !c.IsBattle() || c.targetWave <= mCompletedWaves) return c.assault;
    const bool current = c.targetWave == mCompletedWaves + 1;
    const int total = current && mPhase != Phase::Planning ? mSpawned + mRemainingSpawns : PlannedSpawnCount(c.targetWave, c.challenge);
    return CommissionAssault{PlannedSpawnCount(c.targetWave, Challenge::None), total, current && mOldSchedule, current && mOptionalSiege};
}
bool World::AcceptCommission(int offer) { return mPhase != Phase::Dead && mCommissions.Accept(offer, NextCommissionWave()); }
bool World::AbandonCommission(int active) { return mPhase != Phase::Dead && mCommissions.Abandon(active); }
bool World::ClaimCommission(int active) {
    if (mPhase == Phase::Dead) return false;
    if (active < 0 || active >= static_cast<int>(mCommissions.Active().size())) return false;
    const int kits = mCommissions.Active()[active].reactorKits;
    const int reward = mCommissions.Claim(active);
    if (reward < 0) return false;
    mReactorKits += kits;
    RefundEnergy(static_cast<float>(reward)); return true;
}
bool World::Enabled(int i) const {
    if (!mReactorShocks.empty() && RatedPower(mCells[i].type) > 0 && Shocked(i)) return false;
    const int source = mCells[i].inputs[0];
    if (RatedPower(mCells[i].type, mCells[i].level) > 0) return mCells[i].manual;
    return (mCells[i].type == Machine::Cannon || mCells[i].manual) && (source < 0 || mCells[source].signal);
}
/** 双格核电站只在左格保存实体；右格的点击、拆除和占位都查同一所有者。 */
int World::FootprintOwner(int i) const {
    if (!Valid(i)) return -1;
    if (FactoryColumn(i) > 0) {
        const int left = FactoryIndex(FactoryRow(i), FactoryColumn(i) - 1);
        if (mCells[left].type == Machine::Reactor) return left;
    }
    return i;
}
int World::BuiltCount(Machine type) const {
    return static_cast<int>(std::ranges::count(mCells, type, &Cell::type));
}

std::string World::BuildLimitReason(Machine type, int additional) const {
    const auto& def = Describe(type);
    if (def.buildLimit == CellCount) return {};
    const int built = BuiltCount(type);
    if (additional <= def.buildLimit - built) return {};
    if (additional > def.buildLimit)
        return std::format("图纸含 {} 台{}，超出全厂同时在场上限 {} 台。",additional,def.name,def.buildLimit);
    return std::format("{}最多同时在场 {} 台，已放 {} 台。请先拆除 {} 台再建造。",def.name,def.buildLimit,built,built + additional - def.buildLimit);
}

bool World::CanBuild(int i, Machine type, int direction) const {
    return Valid(i) && mPhase != Phase::Dead && type > Machine::Empty && Unlocked(type)
        && direction >= 0 && direction <= 3 && FootprintOwner(i) == i && mCells[i].type == Machine::Empty
        && (type != Machine::Reactor || (FactoryColumn(i) + 1 < mColumns && mCells[RightCell(i)].type == Machine::Empty))
        && mEnergy >= BuildCost(type) && BuildLimitReason(type).empty();
}
float World::RebuildCooldown(Machine type) const {
    const auto it = mRemovedSupport.find(type);
    return it == mRemovedSupport.end() ? 0.f : std::ranges::min_element(it->second, {}, &RemovedSupport::remaining)->remaining;
}
bool World::Build(int i, Machine type, int direction) {
    if (!CanBuild(i, type, direction)) return false;
    const int cost = BuildCost(type);
    mEnergy -= cost;
    if (type == Machine::PressureGrower && cost == 0) mCommissions.ConsumeFreeUse(Blueprint::PressureGrower);
    mCells[i] = {}; mCells[i].type = type; mCells[i].direction = direction;
    mCells[i].paidCost = cost;
    // 拆除全额退款，换格和图纸重建也必须先接续同类旧机的余时。额外购置的新机仍独立就绪。
    if (auto it = mRemovedSupport.find(type); it != mRemovedSupport.end()) {
        auto& times = it->second;
        const auto first = std::ranges::min_element(times, {}, &RemovedSupport::remaining);
        mCells[i].clock = first->remaining;
        if (!first->plants.empty()) mReplantCooldowns.emplace(i, std::move(first->plants));
        times.erase(first);
        if (times.empty()) mRemovedSupport.erase(it);
    }
    if (type == Machine::Reactor) { mCells[i].manual = false; mReactors.emplace(i, ReactorState{}); }
    mCells[i].route = FactoryRow(i) % Rows;
    mCells[i].route2 = (mCells[i].route + 1) % Rows;
    if (type == Machine::Feeder) mCells[i].filter = mCells[i].filter2 = 0;
    if (type == Machine::Cannon) mCells[i].filter = mCells[i].filter2 = static_cast<int>(Ammo::Melon);
    if (type == Machine::Railgun) {
        mCells[i].route2 = mCells[i].route;
        mCells[i].field.enemies[1] = static_cast<int>(ZombieType::ZOMBIE_LEGION_MARSHAL);
    }
    if (type == Machine::ShockMortar) mCells[i].setting = MortarMinTargets;
    if (type == Machine::Timer) mCells[i].setting = 4;
    if (type == Machine::DelayRelay || type == Machine::Pulse) mCells[i].setting = 2;
    if (type == Machine::EnemySensor) mCells[i].setting = 1;
    if (type == Machine::HealthProbe || type == Machine::ChargeProbe) mCells[i].setting = 40;
    if (type == Machine::FireWatch) mCells[i].setting = 3;
    return true;
}
int World::RemoveRefund(int i) const {
    i = FootprintOwner(i);
    if (!Valid(i) || mCells[i].type == Machine::Empty) return 0;
    // 发电设施有一次性安装成本，临时建造后拆售不能无成本追逐天气。
    return IsPowerFacility(mCells[i].type) && mCells[i].type != Machine::Battery
        ? mCells[i].paidCost / 2 : mCells[i].paidCost;
}
bool World::Remove(int i) {
    i = FootprintOwner(i);
    if (!Valid(i) || mPhase == Phase::Dead || mCells[i].type == Machine::Empty) return false;
    if (mCells[i].type == Machine::Battery && mCells[i].powerSource == MainPowerSource
        && mStoredKwh > StorageCapacity() - BatteryStorage + 1e-8) return false;
    mEnergy += RemoveRefund(i);
    if (const float remaining = mCells[i].SupportRemaining(); remaining > 0 || mReplantCooldowns.contains(i)) {
        auto& device = mRemovedSupport[mCells[i].type].emplace_back();
        device.remaining = remaining;
        if (auto timers = mReplantCooldowns.extract(i)) device.plants = std::move(timers.mapped());
    }
    mReactors.erase(i);
    if (mCells[i].type == Machine::WellPump) for (auto& [owner, r] : mReactors)
        for (int p = 0; p < 2; ++p) if (r.pumps[p] == i) {
            r.pumps[p] = -1; r.loose[p] = false;
            if (r.waveFault == p) r.waveFault = -1;
            if (r.repairing == p) { r.repairing = -1; r.repairLeft = 0; }
        }
    mCells[i] = {};
    for (auto& c : mCells) {
        for (auto& input : c.inputs) if (input == i) input = -1;
        if (c.powerSource == i) c.powerSource = -1;
    }
    return true;
}
bool World::CanBuyUpgrade(int baseCost, int level) const {
    return mPhase != Phase::Dead && baseCost > 0 && level > 0 && level < MaxUpgradeLevel
        && mCompletedWaves >= UpgradeWaves[level] && mEnergy >= UpgradeCost(baseCost, level);
}
bool World::BuyUpgrade(int baseCost, int level) {
    if (!CanBuyUpgrade(baseCost, level)) return false;
    mEnergy -= UpgradeCost(baseCost, level); return true;
}
bool World::Upgrade(int i) {
    if (!Valid(i) || !CanUpgradeMachine(mCells[i].type)) return false;
    auto& c = mCells[i];
    if (!BuyUpgrade(Describe(c.type).cost, c.level)) return false;
    c.paidCost += UpgradeCost(Describe(c.type).cost, c.level);
    if (const float period = ProductionPeriod(c.type, c.level); period > 0) c.clock *= ProductionPeriod(c.type, c.level + 1) / period;
    ++c.level;
    return true;
}
bool World::Rotate(int i) {
    if (!Valid(i) || mPhase == Phase::Dead || !HasDirectionalOutput(mCells[i].type)) return false;
    mCells[i].direction = (mCells[i].direction + 1) % 4; return true;
}
bool World::CanConnect(int source, int target, int input) const {
    if (!Valid(target) || mPhase == Phase::Dead || input < 0 || input > 1
        || mCells[target].type == Machine::Empty) return false;
    if (source != -1 && (!Valid(source) || mCells[source].type == Machine::Empty)) return false;
    const auto targetType = mCells[target].type;
    if (source == -1) return HasSignalInput(targetType,input);
    if (!Unlocked(Machine::Switch)) return false;
    if (input == 1 && targetType == Machine::Cooler && mCompletedWaves < 8) return false;
    return SignalCompatible(mCells[source].type,mCells[target],input);
}
bool World::Connect(int source, int target, int input) {
    if (!CanConnect(source, target, input)) return false;
    mCells[target].inputs[input] = source;
    if (input == 0 && mCells[target].type == Machine::Counter) ResetCounterObservation(mCells[target]);
    if (input == 0 && (mCells[target].type == Machine::DelayRelay || mCells[target].type == Machine::Pulse)) {
        auto& c = mCells[target]; c.clock = 0; c.signal = false;
        c.previousInput = source >= 0 && mCells[source].signal;
    }
    return true;
}
bool World::Configure(int i) {
    if (!Valid(i) || mPhase == Phase::Dead) return false;
    auto& c = mCells[i];
    if (RatedPower(c.type, c.level) > 0) return SetMachineRunning(i, !c.manual);
    if (c.type == Machine::Reactor) return SetMachineRunning(i,!c.manual);
    if (CanSwitchMachine(c.type)) c.manual = !c.manual;
    else if (IsTimedLogic(c.type)) return SetSetting(i, c.setting >= 16 ? 2 : c.setting * 2);
    else if (c.type == Machine::StockSensor || c.type == Machine::Counter) return SetSetting(i, c.setting >= 40 ? 5 : c.setting * 2);
    else if (c.type == Machine::EnemySensor) return SetSetting(i, c.setting >= 16 ? 1 : c.setting * 2);
    else return false;
    return true;
}
bool World::SetRoute(int i, int row, int plan) {
    if (!Valid(i) || row < 0 || row >= Rows || plan < -1 || mPhase == Phase::Dead) return false;
    const auto type = mCells[i].type;
    if (type != Machine::Feeder && type != Machine::Cannon && type != Machine::EnemySensor && !IsStockSensor(type) && !IsFieldDevice(type)) return false;
    if (plan < 0) plan = ActivePlan(i);
    if (plan > 1 || (plan == 1 && type != Machine::Feeder && type != Machine::Cannon && !IsArtillery(type))) return false;
    if (type == Machine::Replanter && mCells[i].route != row) mCells[i].field = {};
    if (type == Machine::Controller && mCells[i].route != row) mCells[i].field.bound = false;
    (plan == 1 ? mCells[i].route2 : mCells[i].route) = row; return true;
}
bool World::SetFilter(int i, int filter, int plan) {
    if (!Valid(i) || filter < -1 || filter >= ItemCount || plan < -1 || mPhase == Phase::Dead) return false;
    const auto type = mCells[i].type;
    if (type != Machine::Feeder && type != Machine::Cannon && type != Machine::Counter && type != Machine::Store && type != Machine::Splitter && !IsStockSensor(type)) return false;
    if (type == Machine::Feeder && filter == static_cast<int>(Ammo::Scrap)) return false;
    if (type == Machine::Cannon && (filter < static_cast<int>(Ammo::Melon) || filter > static_cast<int>(Ammo::IceMelon)
        || (filter == static_cast<int>(Ammo::IceMelon) && mCompletedWaves < 8))) return false;
    if (plan < 0) plan = ActivePlan(i);
    if (plan > 1 || (plan == 1 && type != Machine::Feeder && type != Machine::Cannon)) return false;
    (plan == 1 ? mCells[i].filter2 : mCells[i].filter) = filter;
    if (type == Machine::Counter) ResetCounterObservation(mCells[i]);
    return true;
}
bool World::SetQuota(int row, int plainQuota) {
    if (row < 0 || row >= Rows || plainQuota < 0 || plainQuota > MagazineCapacity || mPhase == Phase::Dead) return false;
    mLanes[row].plainQuota = plainQuota; mLanes[row].iceQuota = MagazineCapacity - plainQuota;
    mLanes[row].extraQuota = {}; return true;
}
bool World::SetAmmoQuota(int row, Ammo type, int quota) {
    const int item = static_cast<int>(type);
    if (row < 0 || row >= Rows || item < 0 || item >= AmmoCount || quota < 0 || quota > MagazineCapacity || mPhase == Phase::Dead) return false;
    auto& lane = mLanes[row];
    int difference = quota - lane.Quota(type);
    lane.Quota(type) = quota;
    while (difference > 0) {
        int donor = -1;
        for (int a = 0; a < AmmoCount; ++a) if (a != item && (donor < 0 || lane.Quota(static_cast<Ammo>(a)) > lane.Quota(static_cast<Ammo>(donor)))) donor = a;
        --lane.Quota(static_cast<Ammo>(donor)); --difference;
    }
    if (difference < 0) lane.Quota(type == Ammo::Pea ? Ammo::Ice : Ammo::Pea) -= difference;
    return true;
}
void World::EnsureAmmoQuota(int row, Ammo type) {
    if (row >= 0 && row < Rows && static_cast<int>(type) < AmmoCount && mLanes[row].Quota(type) == 0) SetAmmoQuota(row, type, 20);
}
bool World::SetRecipe(int i, int recipe) {
    return Valid(i) && mCells[i].type == Machine::Cooler && SetPlan(i, recipe);
}
bool World::SpendEnergy(double amount) {
    if (mPhase == Phase::Dead || !std::isfinite(amount) || amount < 0 || mEnergy < amount) return false;
    mEnergy -= amount; return true;
}
void World::RefundEnergy(double amount) {
    if (std::isfinite(amount) && amount > 0) mEnergy += amount;
}
void World::RecordKill(int zombieID) {
    if (mPhase != Phase::Assault || (zombieID >= 0 && !mRewardedZombieIDs.insert(zombieID).second)) return;
    if (mPhase == Phase::Assault) mCommissions.Record(CommissionGoal::Defeat);
    if (mPhase != Phase::Assault || mWaveScrap >= ScrapPerWave) return;
    ++mWaveScrap; ++mPendingScrap;
}
bool World::AddShooter(int row, bool ice) {
    const int cost = ice ? IceShooterCost : ShooterCost;
    if (row < 0 || row >= Rows || mPhase == Phase::Dead || mLanes[row].shooters >= MaxShootersPerLane || mEnergy < cost
        || (ice && mCompletedWaves < ColdUnlockWave)) return false;
    mEnergy -= cost; ++mLanes[row].shooters; return true;
}
bool World::CanExpand() const {
    return mPhase != Phase::Dead && (mColumns < MaxColumns || mRows < MaxRows)
        && mCompletedWaves >= (mColumns < WingColumns ? 3 : EastWingWave) && mEnergy >= NextExpansionCost();
}
bool World::Expand() {
    if (!CanExpand()) return false;
    mEnergy -= NextExpansionCost();
    mColumns = std::min(MaxColumns, mColumns + 2);
    mRows = std::min(MaxRows, mRows + 2);
    return true;
}
bool World::StartAssault(bool reconnectPipes) {
    if (mPhase != Phase::Planning || BlockedReactorStart() >= 0) return false;
    const int startCost = ReactorStartTotal();
    if (mEnergy < startCost) return false;
    if (reconnectPipes)
        for (const auto& [index, pipe] : LooseReactorPipes()) ServicePipe(index, pipe);
    mCheckpoint = SaveState();
    mCheckpoint.erase("retryRoster"); // 战中仅保留一份正式名单，下一次失守再从该名单恢复。
    mEnergy -= startCost;
    mUsedKwh = mGeneratedKwh = mSpilledKwh = 0;
    mMeter = {};
    mTailRemaining = TailDuration;
    mPhase = Phase::Assault; mSpawned = 0; mWaveScrap = 0;
    StartReactors();
    mRewardedZombieIDs.clear();
    const int wave = mCompletedWaves + 1;
    mWaveChallenge = mCommissions.ChallengeForWave(wave);
    PrepareRoster(mWaveChallenge);
    auto& roster = CanReuseRoster(mWaveChallenge) ? *mRetryRoster : *mPreviewRoster;
    mAssaultTypes = std::move(roster.types);
    mRemainingSpawns = static_cast<int>(mAssaultTypes.size());
    mFormations = std::move(roster.formations);
    mSpawnRandom = roster.randomAfter;
    mDefense = {};
    mRetryRoster.reset();
    mPreviewRoster.reset();
    mSpawnClock = FirstSpawnSeconds; return true;
}
void World::SeedBase(std::uint32_t seed, Difficulty difficulty) {
    if (mCompletedWaves != 0 || mPhase != Phase::Planning) return;
    mPreviewRoster.reset();
    mSpawnRandom = seed ? seed : 1;
    mReactorRandom = (mSpawnRandom ^ 0xA5D76B91u) | 1u;
    mDifficulty = difficulty;
    mCommissions.Reset(seed ^ 0x9E3779B9u, 0, difficulty == Difficulty::Hard);
}
nlohmann::json World::RetryDocument() const {
    if (mPhase != Phase::Dead || mCheckpoint.is_null()) return nullptr;
    auto state = mCheckpoint;
    // 玩家可能在准备期存档后才更新兵种池，失守时就要锁定原名单和抽取后的随机状态。
    if (!mAssaultTypes.empty()) {
        state["retryRoster"] = {{"challenge", static_cast<int>(mWaveChallenge)}, {"optionalSiege", mOptionalSiege},
            {"spawnRandom", mSpawnRandom}, {"assaultTypes", mAssaultTypes}, {"formations", mFormations}};
    }
    return {{"schemaVersion", SaveVersion}, {"state", std::move(state)}, {"checkpoint", nullptr}};
}
bool World::Retry() {
    const auto retry = RetryDocument();
    if (retry.is_null()) return false;
    ReadState(retry.at("state")); mCheckpoint = nullptr; return true;
}
int World::Neighbor(int i, int direction) const {
    const int row = FactoryRow(i) + (direction == 1 ? 1 : direction == 3 ? -1 : 0);
    const int col = FactoryColumn(i) + (direction == 0 ? 1 : direction == 2 ? -1 : 0);
    return row >= 0 && row < mRows && col >= 0 && col < mColumns ? FactoryIndex(row, col) : -1;
}

/** 只约束入库类型；改变筛选时不销毁已经储存的其他弹药。 */
bool World::Accepts(const Cell& cell, Ammo type) const {
    if (cell.type == Machine::Cooler) return type == Ammo::Pea || (type == Ammo::Melon && mCompletedWaves >= 8);
    if (cell.type == Machine::Cannon) return type == Ammo::Melon || (type == Ammo::IceMelon && mCompletedWaves >= 8);
    if (cell.type == Machine::Recycler || cell.type == Machine::RepairAssembler) return type == Ammo::Scrap;
    if (cell.type == Machine::Feeder && type == Ammo::Scrap) return false;
    if (cell.type == Machine::Store || cell.type == Machine::Feeder) {
        const int filter = cell.type == Machine::Feeder && SelectedPlan(cell) == 1 ? cell.filter2 : cell.filter;
        return filter < 0 || filter == static_cast<int>(type);
    }
    return cell.type == Machine::Belt || cell.type == Machine::Splitter;
}

OutputInfo World::InspectOutput(int i, bool side) const {
    OutputInfo result;
    if (!Valid(i) || !HasDirectionalOutput(mCells[i].type)) { result.message = "此设备不通过格边出料"; return result; }
    const auto& cell = mCells[i];
    if (cell.type == Machine::Splitter && cell.strictSplit && (ActivePlan(i) == 1) != side) {
        result.message = "此出口未被选择口选中"; return result;
    }
    const int direction = (cell.direction + (side && cell.type == Machine::Splitter ? 1 : 0)) % 4;
    const std::string prefix = std::string(DirectionName(direction)) + "侧";
    result.target = Neighbor(i, direction);
    if (result.target < 0) { result.message = prefix + "超出地界"; return result; }
    const auto& target = mCells[result.target];
    if (target.type == Machine::Empty) { result.message = prefix + "没有接收设备"; return result; }
    bool accepts = false, hasCargoType = false;
    for (int a = 0; a < ItemCount; ++a) {
        const auto ammo = static_cast<Ammo>(a);
        if (!CanOutputItem(cell, ammo)) continue;
        if (cell.type == Machine::Cooler && CoolerOutputCount(cell) == 0 && ammo != (cell.recipe == 1 ? Ammo::IceMelon : Ammo::Ice)) continue;
        if (cell.type == Machine::Splitter && !cell.strictSplit && cell.filter >= 0 && ((cell.filter == static_cast<int>(ammo)) != side)) continue;
        if ((cell.type == Machine::Cooler ? CoolerOutputCount(cell) : cell.TotalStock()) > 0 && cell.Inventory(ammo) == 0) continue;
        hasCargoType = true;
        if (!Accepts(target, ammo)) continue;
        accepts = true;
        if (GetInputBuffer(target, ammo).room > 0) result.ready = true;
    }
    result.message = result.ready ? std::string("朝") + DirectionName(direction) + " → " + Describe(target.type).name
        : !hasCargoType ? "此出口暂无对应弹药"
        : !accepts ? prefix + "目标不接收此弹种" : prefix + "目标缓存已满";
    return result;
}

/** 电路读取上一拍信号；物流按拍初库存预留目标容量，选路结束后统一搬运。 */
void World::TransportStep() {
    std::array<bool, CellCount> previousSignals;
    for (int i = 0; i < FactorySlots(); ++i) previousSignals[i] = mCells[i].signal;
    for (int i = 0; i < FactorySlots(); ++i) {
        auto& c = mCells[i];
        const bool a = c.inputs[0] >= 0 && previousSignals[c.inputs[0]];
        const bool b = c.inputs[1] >= 0 && previousSignals[c.inputs[1]];
        switch (c.type) {
        case Machine::Switch: c.signal = c.manual; break;
        case Machine::Reactor: c.signal = ReactorAt(i).temperature >= 82; break;
        case Machine::Proximity: case Machine::HealthProbe: case Machine::HeavyProbe:
        case Machine::Vacancy: case Machine::FireWatch:
            c.signal = c.field.observed; break;
        case Machine::ChargeProbe: c.signal = mStoredKwh * 100 < StorageCapacity() * c.setting; break;
        case Machine::EnemySensor:
            c.signal = mEnemyCounts[c.route] >= c.setting; break;
        case Machine::StockSensor: case Machine::StockRegulator: {
            const auto& source = c.inputs[0] >= 0 ? mCells[c.inputs[0]] : c;
            const auto& lane = mLanes[c.route];
            const int count = c.inputs[0] >= 0 ? (c.filter < 0 ? source.TotalStock() : source.Inventory(static_cast<Ammo>(c.filter)))
                : c.filter < 0 ? lane.TotalStock() : c.filter < AmmoCount ? lane.Inventory(static_cast<Ammo>(c.filter)) : 0;
            if (c.type == Machine::StockSensor) c.signal = count >= c.setting;
            else if (count < c.setting) c.signal = true;
            else if (count >= c.upperSetting) c.signal = false;
            break;
        }
        case Machine::And: c.signal = a && b; break;
        case Machine::Or: c.signal = a || b; break;
        case Machine::Xor: c.signal = a != b; break;
        case Machine::Not: c.signal = !a; break;
        case Machine::Latch: if (b) c.signal = false; else if (a) c.signal = true; break;
        case Machine::Counter: {
            std::uint64_t amount = a && !c.previousInput ? 1 : 0;
            if (c.counterMode != CounterMode::Signal) {
                const auto total = CounterSourceTotal(c);
                amount = total >= c.counterObserved ? total - c.counterObserved : 0;
                c.counterObserved = total;
            }
            c.previousInput = a;
            if (b) { c.count = 0; c.signal = false; }
            else if (c.counterOutput == CounterOutput::Toggle) {
                const auto total = c.count + amount;
                if ((total / c.setting) % 2) c.signal = !c.signal;
                c.count = static_cast<int>(total % c.setting);
            } else {
                c.count = static_cast<int>(std::min<std::uint64_t>(1000000, c.count + amount));
                c.signal = c.count >= c.setting;
            }
            break;
        }
        case Machine::DelayRelay:
            c.clock = a ? std::min(static_cast<float>(c.setting), c.clock + TransportPeriod) : 0;
            c.signal = a && c.clock >= c.setting; break;
        case Machine::Pulse: {
            const bool wasPulsing = c.clock > 0;
            c.clock = std::max(0.0f, c.clock - TransportPeriod);
            if (a && !c.previousInput && !wasPulsing) c.clock = static_cast<float>(c.setting);
            c.previousInput = a; c.signal = c.clock > 0; break;
        }
        case Machine::Timer:
            if (c.inputs[0] < 0 || a) c.clock = std::fmod(c.clock + TransportPeriod, static_cast<float>(c.setting));
            else c.clock = 0;
            c.signal = (c.inputs[0] < 0 || a) && c.clock >= c.setting * 0.5f; break;
        default: c.signal = false; break;
        }
    }
    // 每格每拍至多出一份货。延后修改格内库存，同拍腾出的空间要等下一拍才能接货。
    struct Transfer { int source, target; Ammo ammo; int returned; };
    std::array<Transfer, CellCount> transfers;
    int transferCount = 0;
    // 四邻每格每拍最多送来一件，单个料仓的预留计数最多为 4。
    std::array<std::array<std::uint8_t, ItemCount>, CellCount> reserved{};
    for (int i = 0; i < FactorySlots(); ++i) {
        auto& c = mCells[i];
        if (!Valid(i) || c.TotalStock() <= 0 || (!Enabled(i) && RatedPower(c.type) == 0)) continue;
        bool moved = false;
        for (int choice = 0; choice < ItemCount && !moved; ++choice) {
            const auto ammo = static_cast<Ammo>((c.nextItem + choice) % ItemCount);
            if (c.Inventory(ammo) <= 0 || !CanOutputItem(c, ammo)) continue;
            if (c.type == Machine::Feeder) {
                if (mSupplyCut[ActiveRoute(i)] > 0) continue;
                const int filter = ActiveFilter(i);
                if (ammo == Ammo::Scrap || (filter >= 0 && filter != static_cast<int>(ammo))) continue;
                auto& lane = mLanes[ActiveRoute(i)];
                if (lane.TotalStock() < MagazineCapacity && lane.Inventory(ammo) < lane.Quota(ammo)) {
                    transfers[transferCount++] = {i, -1, ammo, 0}; // 前线弹仓立即占用配额，后续装填口可见。
                    ++lane.Inventory(ammo); moved = true;
                }
            } else {
                const bool split = c.type == Machine::Splitter;
                const bool strict = split && c.strictSplit;
                const bool filtered = split && !strict && c.filter >= 0;
                const bool sideFirst = strict ? ActivePlan(i) == 1 : filtered ? c.filter == static_cast<int>(ammo)
                    : c.inputs[1] >= 0 ? mCells[c.inputs[1]].signal : c.alternate;
                for (int attempt = 0; attempt < (split && !filtered && !strict ? 2 : 1); ++attempt) {
                    const int direction = (c.direction + (split && (sideFirst != (attempt != 0)) ? 1 : 0)) % 4;
                    const int next = Neighbor(i, direction);
                    if (next < 0) continue;
                    if (!Accepts(mCells[next], ammo)) continue;
                    const auto buffer = GetInputBuffer(mCells[next], ammo);
                    auto& reservedSlots = reserved[next][buffer.slot];
                    if (buffer.room <= reservedSlots) continue;
                    transfers[transferCount++] = {i, next, ammo, 0};
                    ++reservedSlots; c.alternate = !c.alternate; moved = true; break;
                }
            }
            if (moved) { ++c.transferredItems[static_cast<int>(ammo)]; c.nextItem = (static_cast<int>(ammo) + 1) % ItemCount; c.iceNext = ammo == Ammo::Pea; }
        }
    }
    // 先统一出库，避免同拍刚到的退料顶替本拍已安排送出的新货。计数器仍统计实际通过量。
    for (int i = 0; i < transferCount; ++i) {
        auto& transfer = transfers[i];
        transfer.returned = mCells[transfer.source].TakeStock(transfer.ammo, 1);
    }
    for (int i = 0; i < transferCount; ++i) {
        const auto& transfer = transfers[i];
        if (transfer.target >= 0) mCells[transfer.target].AddStock(transfer.ammo, 1, transfer.returned);
        else if (!transfer.returned) {
            ++mDelivered;
            mCommissions.Record(CommissionGoal::Deliver);
        }
    }
}

bool World::Tick(float seconds) {
    // 准备期只允许施工，不能靠等待囤阳光、弹药或推进电路；保留所有周期余时到开波。
    if (mPhase != Phase::Assault || !std::isfinite(seconds) || seconds <= 0) return false;
    bool signalUpdated = false;
    // 有限子步避免游戏倍速改变物流/战斗结果，并允许纯逻辑测试推进长时间。
    const float spawnCarry = std::min(seconds, 1.f);
    while (seconds > 0.000001f && mPhase == Phase::Assault) {
        const float dt = std::min(seconds, FactoryStep); seconds -= dt;
        mCommissions.Tick(dt);
        for (int row = 0; row < Rows; ++row) mQuiet[row] = mEnemyCounts[row] ? std::min(30.f,mQuiet[row]+dt) : 0.f;
        auto elapse = [dt](auto& timers) { for (float& time : timers) time = std::max(0.f,time-dt); };
        elapse(mOverdrive); elapse(mBarrier); elapse(mSupplyCut);
        TickCooldowns(dt);
        const int producedBefore = mProduced + mProcessed, recycledBefore = mRecycled;
        const auto network = Distribution(dt);
        if (!mReactors.empty() || !mReactorShocks.empty()) TickReactors(dt, network);
        if (!mLegacyAssault) {
            const double hours = static_cast<double>(dt) / 3600.0;
            const double generated = network.total.generation * hours;
            const double used = network.total.supplied * hours;
            const double balance = mStoredKwh + generated - used;
            const double capacity = StorageCapacity();
            mStoredKwh = std::clamp(balance, 0.0, capacity);
            mUsedKwh += used; mGeneratedKwh += generated; mSpilledKwh += std::max(0.0, balance - capacity);
        }
        mMeter.Advance(dt,network.total,WaveBalance());
        if (mRemainingSpawns == 0) mTailRemaining = std::max(0.0f, mTailRemaining - dt);
        std::array<bool, CellCount> working{};
        for (int i = 0; i < FactorySlots(); ++i) if (mCells[i].type != Machine::Empty) working[i] = CanProcess(i);
        mEnergy += SolarProduction() * dt;
        for (int i = 0; i < FactorySlots(); ++i) {
            auto& c = mCells[i];
            if (c.type == Machine::Empty) continue;
            // 关停或断开 A 口只停止请求，不冻结已经启动的冷却。
            if (IsSupport(c.type)) {
                c.clock = std::max(0.f, c.clock - dt);
                continue;
            }
            // 炮台 A 口只许可开火；待机时仍充能，已开始的一轮也不会被信号变化截断。
            if (c.type == Machine::Cannon) {
                c.clock = std::min(CannonChargeSeconds, c.clock + dt);
                if (c.volleyRemaining > 0) c.volleyClock = std::max(-CannonShotInterval * CannonVolleySize, c.volleyClock - dt);
            }
            if (!Enabled(i)) continue;
            const int box = c.powerSource;
            const float speed = box >= 0 ? network.branches[box].speed : 0;
            if (RatedPower(c.type) > 0 && speed <= 0) continue;
            const float processingDt = working[i] ? dt * speed * mCommissions.Bonuses().production : 0;
            const bool producer = c.type == Machine::Grower || c.type == Machine::PressureGrower || c.type == Machine::SporeGrower || c.type == Machine::MelonGrower;
            if (producer) {
                const float period = ProductionPeriod(c.type, c.level);
                const auto item = ProducedItem(c.type);
                const float cost = c.type == Machine::SporeGrower ? SporeEnergy : c.type == Machine::MelonGrower ? MelonEnergy : GrowEnergy;
                // 正常生产保留跨周期余时；堵塞最多保留一份准备进度。
                c.clock = std::min(period, c.clock) + processingDt;
                if (c.clock >= period && c.TotalStock() < Capacity(c.type, c.level) && mEnergy >= cost) {
                    c.clock -= period; mEnergy -= cost; ++c.Inventory(item); ++c.producedItems[static_cast<int>(item)]; ++mProduced;
                } else c.clock = std::min(period, c.clock);
            }
            if (c.type == Machine::Cooler) {
                const int requested = ActivePlan(i);
                if (!c.processing && c.recipe != requested) { c.recipe = requested; c.clock = 0; }
                const auto input = c.recipe == 1 ? Ammo::Melon : Ammo::Pea;
                const auto output = c.recipe == 1 ? Ammo::IceMelon : Ammo::Ice;
                if (c.Inventory(input) <= 0) continue;
                const float period = ProductionPeriod(c.type, c.level), cost = c.recipe == 1 ? IceMelonEnergy : CoolingEnergy;
                // 开工时预留自己的成品空间；输出满时不锁定旧配方，另一条配方仍能接管。
                if (!c.processing) {
                    if (c.Inventory(output) >= 5) continue;
                    c.processing = true;
                }
                c.clock = std::min(period, c.clock) + processingDt;
                if (c.clock >= period && c.Inventory(output) < 5 && mEnergy >= cost) {
                    c.clock -= period; mEnergy -= cost; ++mProcessed;
                    c.AddStock(output, 1, c.TakeStock(input, 1));
                    ++c.producedItems[static_cast<int>(output)]; c.processing = false;
                } else c.clock = std::min(period, c.clock);
            }
            if (c.type == Machine::SalvagePort && mPendingScrap > 0) {
                c.clock = std::min(TransportPeriod, c.clock) + dt;
                if (c.clock >= TransportPeriod && c.TotalStock() < Capacity(c.type, c.level)) {
                    c.clock -= TransportPeriod; --mPendingScrap; ++c.Inventory(Ammo::Scrap); ++c.producedItems[static_cast<int>(Ammo::Scrap)];
                } else c.clock = std::min(TransportPeriod, c.clock);
            }
            if (c.type == Machine::RepairAssembler && working[i]) {
                const float period = ProductionPeriod(c.type, c.level);
                c.clock = std::min(period, c.clock) + processingDt;
                if (c.clock >= period && SpendEnergy(RepairKitEnergy)) {
                    c.clock -= period; --c.Inventory(Ammo::Scrap); ++c.Inventory(Ammo::RepairKit);
                    ++c.producedItems[static_cast<int>(Ammo::RepairKit)];
                }
            }
            if (c.type == Machine::Recycler && c.Inventory(Ammo::Scrap) > 0) {
                const float period = ProductionPeriod(c.type, c.level);
                c.clock = std::min(period, c.clock) + processingDt;
                if (c.clock >= period) {
                    c.clock -= period; --c.Inventory(Ammo::Scrap); RefundEnergy(ScrapEnergy); ++mRecycled;
                } else c.clock = std::min(period, c.clock);
            }
        }
        mCommissions.Record(CommissionGoal::Produce, mProduced + mProcessed - producedBefore);
        mCommissions.Record(CommissionGoal::Recycle, mRecycled - recycledBefore);
        mTransportClock += dt;
        if (mTransportClock >= TransportPeriod) { mTransportClock -= TransportPeriod; TransportStep(); signalUpdated = true; }
        // 保留本步到期的同批出兵；对象创建失败或超长 Tick 最多积欠一秒。
        if (mRemainingSpawns > 0) mSpawnClock = std::max(-spawnCarry, mSpawnClock - dt);
    }
    return signalUpdated;
}

void World::ObserveFrontline(const std::array<int, Rows>& enemies, const std::array<int, Rows>& shooters) {
    mEnemyCounts = enemies;
    for (int row = 0; row < Rows; ++row) mLanes[row].shooters = shooters[row];
}
void World::CutSupply(int row) {
    if (mPhase == Phase::Assault && row >= 0 && row < Rows) mSupplyCut[row] = SupplyCutSeconds;
}
bool World::ReserveAmmo(int row, Ammo type, int count) {
    if (mPhase != Phase::Assault || row < 0 || row >= Rows || static_cast<int>(type) < 0 || static_cast<int>(type) >= AmmoCount
        || count <= 0 || mLanes[row].Inventory(type) < count) return false;
    mLanes[row].Inventory(type) -= count;
    RecordAttackAmmo(row, type, count);
    return true;
}
void World::RecordAttackAmmo(int row, Ammo type, int count) {
    if (type == Ammo::RepairKit || type == Ammo::Scrap) return;
    mDefense.shots[row] += count;
    if (type == Ammo::Ice || type == Ammo::IceMelon) mDefense.cold[row] += count;
    if (type == Ammo::Melon || type == Ammo::IceMelon) mDefense.lobbed[row] += count;
}
int World::StageSpawnEnd(int stage) const {
    const int total = mPhase == Phase::Planning ? PlannedSpawnCount(mCompletedWaves + 1, mCommissions.ChallengeForWave(mCompletedWaves + 1)) : mSpawned + mRemainingSpawns;
    return AssaultPlan::StageEnd(stage, total);
}

int World::NextSpawnRow() const {
    if (mPhase != Phase::Assault || mRemainingSpawns <= 0 || mSpawnClock > 0) return -1;
    return AssaultPlan{mCompletedWaves + 1, mDifficulty, mOldSchedule, mOptionalSiege}.SpawnRow(mSpawned, mSpawned + mRemainingSpawns);
}
float World::NextEliteHealthMultiplier() const {
    const auto& rules = DescribeChallenge(mWaveChallenge);
    if (!rules.TeamSize() || rules.difficulty != 2) return 1.f;
    const auto elites = ScheduledElites(mCompletedWaves + 1, mWaveChallenge);
    for (int i = 0; i < elites.count; ++i)
        if (elites.entries[i].ordinal == mSpawned) return rules.EliteHealth(i, elites.count);
    return 1.f;
}
void World::CommitSpawn() {
    if (NextSpawnRow() < 0) return;
    const AssaultPlan plan{mCompletedWaves + 1, mDifficulty, mOldSchedule, mOptionalSiege};
    const int totalCount = mSpawned + mRemainingSpawns;
    // 保留首尾到场时刻：前八波减量会拉开间隔，尸潮加量会缩短间隔；读档按已排好的名单推进。
    if (mOldSchedule)
        mSpawnClock += std::max(0.8f, 2.5f - mCompletedWaves * .08f) * (AssaultPacingCount(mCompletedWaves + 1) - 1.f) / std::max(1, totalCount - 1);
    else mSpawnClock += plan.Arrival(mSpawned + 1, totalCount) - plan.Arrival(mSpawned, totalCount);
    ++mSpawned; --mRemainingSpawns;
}
void World::CompleteAssault() {
    if (mPhase != Phase::Assault || mRemainingSpawns != 0) return;
    if (mTailRemaining > 0) for (const auto& cell : mCells) if (cell.volleyRemaining > 0) return;
    const CommissionAssault schedule{PlannedSpawnCount(mCompletedWaves + 1, Challenge::None), mSpawned, mOldSchedule, mOptionalSiege};
    mPhase = Phase::Planning; ++mCompletedWaves;
    mOldSchedule = mOptionalSiege = false;
    for (auto& [index, r] : mReactors) { r.power = 0; r.boost = false; r.stopped = false; r.legacyCooling = false; }
    mCommissions.Record(CommissionGoal::Survive);
    mCommissions.OnWaveCompleted(mCompletedWaves, schedule);
    mWaveChallenge = Challenge::None;
    mAssaultTypes.clear(); mFormations.clear();
    mLegacyAssault = false;
    TickCooldowns(0, true);
    mEnergy += 150 + mCompletedWaves * 20.0f;
    mCheckpoint = nullptr;
}
void World::RecordBreach() {
    if (mPhase != Phase::Assault) return;
    mCommissions.RecordBreach(mCompletedWaves + 1);
    mHealth = std::max(0, mHealth - 1);
    if (mHealth == 0) mPhase = Phase::Dead;
}

std::string World::Status(int i) const {
    if (!Valid(i)) return "完成第 3 波后可扩建";
    const auto& c = mCells[i];
    if (c.type == Machine::Empty) return "空地";
    if (c.type == Machine::WellPump) {
        if (!c.manual) return "井泵已手动关闭";
        if (c.powerSource < 0) return "井泵未接配电箱";
        if (Shocked(i)) return "井泵受震停机";
        if (!CanProcess(i)) return "待机 · 请接通冷却水管";
        if (mPhase != Phase::Assault) return "井泵停机 · 袭击中供水";
        const float speed = MachineSpeed(i);
        if (speed <= 0) return "井泵断电 · 无法供水";
        return speed < 1 ? "井泵供电不足 · 正在供水" : "井泵正在供水";
    }
    if (c.type == Machine::Reactor && ReactorAt(i).wreck) return "机组损毁 · 准备期检修";
    if (c.type == Machine::Reactor && mPhase == Phase::Planning && ReactorAt(i).NeedsCooldownBeforeStart())
        return "危险高温 · 本波停机，接通井泵后开波冷却";
    if (c.type == Machine::Reactor && ReactorAt(i).stopped) return "已紧急停机";
    if (IsPowerFacility(c.type)) {
        if (c.powerSource != MainPowerSource) return "请用电缆接入总站";
        if (c.type == Machine::Battery) return "已接入总站 · 储电扩容";
        if (c.type == Machine::Reactor && !c.manual) return "本波不开机";
        if (c.type == Machine::Reactor && mPhase == Phase::Assault) return ReactorAt(i).boost ? "超载发电" : "常规发电";
        return mPhase == Phase::Planning ? "已并网 · 开波后发电" : "正在发电";
    }
    if (IsSupport(c.type) || c.type == Machine::Controller) {
        if (c.type == Machine::Replanter && (c.field.disarmed || c.field.species < 0)) return "请去前线记住植物";
        if (c.type == Machine::Controller && !c.field.bound) return "请去前线指定植物";
        if (c.SupportRemaining() > 0) return std::format("本机冷却还剩 {:.1f} 秒",c.SupportRemaining());
        if (mStoredKwh < (IsSupport(c.type) ? Support(c.type).kwh : ControlKwh)) return "储电不足";
        if (!c.manual || (c.inputs[0] < 0 && !c.field.pending)) return "待机 · 可手动启动";
        if (c.field.pending) return "等待继续补种";
        return PoweredSignal(i) ? "已收到启动信号" : "等待 A 口信号";
    }
    if (mPhase == Phase::Planning) return "准备停机 · 开波后运行";
    if (mPhase == Phase::Dead) return "基地失守 · 已停机";
    if (IsLogic(c.type)) return std::string("信号：") + SignalName(c.signal);
    if (c.type == Machine::Cannon) {
        if (c.volleyRemaining > 0) return "齐射中 · 本轮路线与弹种已锁定";
        if (c.clock < CannonChargeSeconds) return "炮台充能中";
        if (!c.manual || !Enabled(i)) return "已充能 · 等待开火许可";
        if (c.Inventory(static_cast<Ammo>(ActiveFilter(i))) < CannonVolleySize) return "等待三颗对应瓜弹";
        return "已就绪 · 等待目标";
    }
    if (c.type == Machine::PowerBox) {
        const auto b = Distribution().branches[i];
        return !b.connected ? "未接总站 · 按P接电" : !b.enabled ? "支路关闭" : b.speed < .999f ? "支路缺电 · 点击配置查看分配" : b.priority ? "优先供电" : "普通供电";
    }
    if (RatedPower(c.type) > 0 && c.manual) {
        if (c.powerSource < 0) return "未接配电箱 · 按P接电";
        if (mCells[c.powerSource].powerSource != MainPowerSource) return "配电箱未接总站";
        if (!Enabled(c.powerSource)) return "配电箱关闭 · 进度保留";
        if (MachineSpeed(i) <= 0) return "未分到电 · 优先支路正在用电";
    }
    if (!Enabled(i)) return !c.manual ? (RatedPower(c.type,c.level) > 0 ? "手动断电 · 进度保留" : "已手动关闭 · 双击可开启") : "运行口关闭";
    if (c.type == Machine::Feeder) {
        const int row = ActiveRoute(i);
        if (const float cut = SupplyCutRemaining(row); cut > 0)
            return std::format("第{}路截料 · 停补 {:.1f} 秒", row + 1, cut);
    }
    if (c.type == Machine::Solar) return "采集阳光";
    const bool producer = c.type == Machine::Grower || c.type == Machine::PressureGrower || c.type == Machine::SporeGrower || c.type == Machine::MelonGrower;
    const float cost = c.type == Machine::SporeGrower ? SporeEnergy : c.type == Machine::MelonGrower ? MelonEnergy : GrowEnergy;
    if (producer && c.TotalStock() == 0 && mEnergy < cost) return "缺少能源";
    if (c.type == Machine::RepairAssembler) return c.Inventory(Ammo::Scrap) == 0 ? "等待残骸" : c.Inventory(Ammo::RepairKit) >= 5 ? "成品缓存已满" : mEnergy < RepairKitEnergy ? "阳光不足" : "加工维修包";
    if (c.type == Machine::Recycler) return c.TotalStock() == 0 ? "等待残骸" : "回收残骸中";
    if (c.type == Machine::SalvagePort && c.TotalStock() == 0) return mPendingScrap > 0 ? "提取击杀残骸" : "等待击杀残骸";
    if (c.type == Machine::Cooler) {
        if (c.processing && c.recipe != ActivePlan(i)) return "完成当前一份后切换配方";
        if (c.Inventory(c.recipe == 1 ? Ammo::IceMelon : Ammo::Ice) >= 5) return "当前配方成品缓存已满";
        if (c.Inventory(c.recipe == 1 ? Ammo::Melon : Ammo::Pea) == 0) return c.recipe == 1 ? "等待西瓜" : "等待普通豌豆";
        return mEnergy < (c.recipe == 1 ? IceMelonEnergy : CoolingEnergy) ? "缺少能源" : "冷凝加工中";
    }
    if (c.TotalStock() == 0) return producer ? "生产中" : "等待物料";
    if (c.type == Machine::Feeder) {
        const auto& lane = mLanes[ActiveRoute(i)];
        if (lane.TotalStock() >= MagazineCapacity) return "前线弹仓已满";
        bool hasMatching = false;
        for (int a = 0; a < AmmoCount; ++a) {
            const auto item = static_cast<Ammo>(a);
            if (c.Inventory(item) <= 0 || (ActiveFilter(i) >= 0 && ActiveFilter(i) != a)) continue;
            hasMatching = true;
            if (lane.Inventory(item) < lane.Quota(item)) return "装填中";
        }
        return hasMatching ? "对应弹种配额已满" : "等待指定弹种";
    }
    const auto output = InspectOutput(i);
    if (c.type == Machine::Splitter && c.strictSplit) return InspectOutput(i, ActivePlan(i) == 1).message;
    if (!output.ready && (c.type != Machine::Splitter || !InspectOutput(i, true).ready))
        return c.type == Machine::Splitter ? "两侧出口均无法送出" : output.message;
    return "输送中";
}

nlohmann::json World::SaveState() const {
    nlohmann::json cells = nlohmann::json::array(), lanes = nlohmann::json::array();
    // 未向东扩建时仍只写原厂区，避免空白地块加倍存档与自动保存耗时。
    const int slots = FactorySlots();
    cells.get_ref<nlohmann::json::array_t&>().reserve(slots);
    for (int i = 0; i < slots; ++i) {
        const auto& c = mCells[i];
        cells.push_back({{"type", Describe(c.type).key}, {"powerSource", c.powerSource}, {"level", c.level}, {"direction", c.direction}, {"stock", c.stock},
        {"iceStock", c.iceStock}, {"extraStock", c.extraStock}, {"nextItem", c.nextItem}, {"recipe", c.recipe},
        {"count", c.count}, {"previousInput", c.previousInput}, {"route", c.route}, {"filter", c.filter}, {"iceNext", c.iceNext},
        {"plan", c.plan}, {"route2", c.route2}, {"filter2", c.filter2}, {"strictSplit", c.strictSplit}, {"processing", c.processing}, {"paidCost", c.paidCost},
        {"counterMode", static_cast<int>(c.counterMode)}, {"counterOutput", static_cast<int>(c.counterOutput)}, {"counterObserved", c.counterObserved},
        {"producedItems", c.producedItems}, {"transferredItems", c.transferredItems},
        {"volleyRemaining", c.volleyRemaining}, {"volleyRoute", c.volleyRoute}, {"volleyAmmo", static_cast<int>(c.volleyAmmo)}, {"volleyClock", c.volleyClock},
        {"inputs", c.inputs}, {"setting", c.setting}, {"upperSetting", c.upperSetting}, {"clock", c.clock}, {"signal", c.signal}, {"manual", c.manual}, {"alternate", c.alternate}});
        if (std::ranges::any_of(c.returnedStock, [](int count) { return count != 0; }))
            cells[i]["returnedStock"] = c.returnedStock;
        if (!IsFieldDevice(c.type)) continue;
        if (const auto it = mReplantCooldowns.find(i); it != mReplantCooldowns.end())
            cells[i]["plantCooldowns"] = it->second;
        const auto& t = c.field;
        cells[i]["field"] = {{"column", t.column}, {"shell", t.shell}, {"species", t.species}, {"disarmed", t.disarmed},
            {"pending", t.pending}, {"bound", t.bound}};
        if (c.type == Machine::HeavyProbe || c.type == Machine::Railgun) cells[i]["field"]["enemies"] = t.enemies;
    }
    SaveReactors(cells);
    for (const auto& l : mLanes) lanes.push_back({{"ammo", l.ammo}, {"iceAmmo", l.iceAmmo}, {"plainQuota", l.plainQuota}, {"shooters", l.shooters},
        {"iceQuota", l.iceQuota}, {"extraAmmo", l.extraAmmo}, {"extraQuota", l.extraQuota}});
    nlohmann::json state = {{"difficulty", static_cast<int>(mDifficulty)}, {"oldSchedule",mOldSchedule}, {"optionalSiege",mOptionalSiege},
        {"phase", static_cast<int>(mPhase)}, {"columns", mColumns}, {"rows", mRows}, {"health", mHealth}, {"completedWaves", mCompletedWaves},
        {"energy", mEnergy}, {"transportClock", mTransportClock}, {"spawnClock", mSpawnClock}, {"remainingSpawns", mRemainingSpawns},
        {"spawned", mSpawned}, {"spawnRandom", mSpawnRandom}, {"assaultTypes", mAssaultTypes},
        {"formations", mFormations}, {"defense", {{"shots", mDefense.shots}, {"cold", mDefense.cold},
            {"lobbed", mDefense.lobbed}, {"rail", mDefense.rail}, {"mortar", mDefense.mortar}}},
        {"produced", mProduced}, {"fired", mFired}, {"delivered", mDelivered},
        {"processed", mProcessed}, {"iceFired", mIceFired},
        {"pendingScrap", mPendingScrap}, {"waveScrap", mWaveScrap}, {"recycled", mRecycled}, {"rewardedZombies", mRewardedZombieIDs},
        {"reactorKits", mReactorKits}, {"reactorRandom", mReactorRandom},
        {"storedKwh", mStoredKwh}, {"usedKwh", mUsedKwh}, {"generatedKwh", mGeneratedKwh},
        {"spilledKwh", mSpilledKwh}, {"powerMeter", mMeter.Save()}, {"tailRemaining", mTailRemaining},
        {"gridLevel", mGridLevel}, {"legacyAssault", mLegacyAssault}, {"commissions", mCommissions.Save()}, {"waveChallenge", static_cast<int>(mWaveChallenge)},
        {"overdrive", mOverdrive}, {"barrier", mBarrier}, {"quiet", mQuiet}, {"supplyCut", mSupplyCut}, {"removedSupport", nlohmann::json::object()},
        {"cells", std::move(cells)}, {"lanes", std::move(lanes)}, {"plantCooldowns", mPlantCooldowns}};
    for (const auto& [type, devices] : mRemovedSupport) {
        auto& list = state["removedSupport"][Describe(type).key];
        for (const auto& device : devices) {
            if (device.plants.empty()) list.push_back(device.remaining);
            else list.push_back({{"remaining",device.remaining},{"plantCooldowns",device.plants}});
        }
    }
    if (mRetryRoster) state["retryRoster"] = {{"challenge", static_cast<int>(mRetryRoster->challenge)},
        {"optionalSiege", mRetryRoster->optionalSiege}, {"spawnRandom", mRetryRoster->randomAfter}, {"assaultTypes", mRetryRoster->types},
        {"formations", mRetryRoster->formations}};
    return state;
}
nlohmann::json World::Save() const { return {{"schemaVersion", SaveVersion}, {"state", SaveState()}, {"checkpoint", mCheckpoint}}; }

/** 所有实体与信号索引在临时 World 中验证，避免坏档引入越界或部分覆盖。 */
void World::ReadState(const nlohmann::json& s) {
    mPhase = static_cast<Phase>(ReadInt(s, "phase", 0, 2));
    auto times = [&](const char* key, auto& out, float limit) {
        const auto& a = s.at(key);
        Require(a.is_array() && a.size() == out.size(), "战场计时数量错误");
        for (size_t i = 0; i < out.size(); ++i) {
            Require(a[i].is_number() && a[i] >= 0 && a[i] <= limit, "战场计时越界");
            out[i] = a[i].get<float>();
        }
    };
    times("overdrive", mOverdrive,Support(Machine::Overdrive).duration);
    times("barrier", mBarrier,Support(Machine::Barrier).duration);
    times("quiet", mQuiet,30.f);
    times("supplyCut", mSupplyCut, SupplyCutSeconds);
    mReactorKits = ReadInt(s, "reactorKits", 0, 1000000);
    Require(s.at("reactorRandom").is_number_integer() && s.at("reactorRandom") > 0 && s.at("reactorRandom") <= UINT32_MAX, "核电随机序列错误");
    mReactorRandom = s.at("reactorRandom").get<std::uint32_t>();
    mColumns = ReadInt(s, "columns", 10, MaxColumns); Require(mColumns % 2 == 0, "无效工厂宽度");
    mRows = ReadInt(s, "rows", 10, MaxRows); Require(mRows % 2 == 0, "无效工厂高度");
    mHealth = ReadInt(s, "health", 0, BaseMaxHealth); Require((mHealth == 0) == (mPhase == Phase::Dead), "死亡状态不一致");
    mCompletedWaves = ReadInt(s, "completedWaves", 0, 100000);
    Require(mColumns <= WingColumns || mCompletedWaves >= EastWingWave, "尚未开放工厂东区");
    const auto& rewarded = s.at("rewardedZombies");
    // 同波召唤和前一波留场对象也可能取得正式 ID，不能用计划入场数裁剪击杀记录。
    Require(rewarded.is_array(), "击杀收益记录错误");
    mRewardedZombieIDs.clear();
    for (const auto& id : rewarded) {
        Require(id.is_number_integer() && id >= 0 && id <= 2147483647, "击杀收益实体 ID 错误");
        Require(mRewardedZombieIDs.insert(id.get<int>()).second, "重复击杀收益记录");
    }
    mDifficulty = static_cast<Difficulty>(ReadInt(s, "difficulty", 0, 2));
    mOldSchedule = ReadBool(s, "oldSchedule");
    mOptionalSiege = ReadBool(s, "optionalSiege");
    Require(!mOptionalSiege || (mDifficulty == Difficulty::Easy && mCompletedWaves + 1 >= SiegeStartWave), "围攻选择与基地难度不符");
    mCommissions.Load(s.at("commissions"), mCompletedWaves, mDifficulty == Difficulty::Hard);
    mWaveChallenge = static_cast<Challenge>(ReadInt(s, "waveChallenge", 0, static_cast<int>(Challenge::Count) - 1));
    Require(mPhase != Phase::Planning || mWaveChallenge == Challenge::None, "准备期不能残留已生效挑战");
    const auto& waveRules = DescribeChallenge(mWaveChallenge);
    Require(waveRules.unlockWave <= mCompletedWaves && waveRules.firstTargetWave <= mCompletedWaves + 1, "本波挑战尚未开放");
    mGridLevel = ReadInt(s, "gridLevel", 1, UnlockedGridLevel(mCompletedWaves));
    mLegacyAssault = ReadBool(s, "legacyAssault");
    auto electricity = [&](const char* key) {
        const auto& value = s.at(key);
        Require(value.is_number(), "电量字段类型错误");
        const double kwh = value.get<double>();
        Require(std::isfinite(kwh) && kwh >= 0 && kwh < 1e10, "电量字段超界");
        return kwh;
    };
    mStoredKwh = electricity("storedKwh"); mUsedKwh = electricity("usedKwh");
    mGeneratedKwh = electricity("generatedKwh"); mSpilledKwh = electricity("spilledKwh");
    mMeter.Read(s.at("powerMeter"), mUsedKwh);
    mTailRemaining = ReadFloat(s, "tailRemaining", 0, TailDuration);
    auto readPlants = [this](const nlohmann::json& cooldowns) {
        Require(cooldowns.is_object() && cooldowns.size() <= Plants.size(), "种植冷却记录错误");
        PlantTimers timers;
        for (const auto& entry : cooldowns.items()) {
            Require(FindPlant(std::string_view(entry.key())) != nullptr, "种植冷却引用未知植物");
            const float seconds = ReadFloat(cooldowns, entry.key().c_str(), 0, 600);
            Require(mPhase != Phase::Planning || seconds == 0, "准备阶段不应有种植冷却");
            if (seconds > 0) timers.emplace(entry.key(), seconds);
        }
        return timers;
    };
    mPlantCooldowns = readPlants(s.at("plantCooldowns"));
    mReplantCooldowns.clear();
    Require(s.at("energy").is_number(), "阳光余额类型错误");
    mEnergy = s.at("energy").get<double>();
    Require(std::isfinite(mEnergy) && mEnergy >= 0, "阳光余额错误");
    mTransportClock = ReadFloat(s, "transportClock", 0, TransportPeriod);
    mSpawnClock = ReadFloat(s, "spawnClock", -1, 5); // 首波普通袭击的出兵间隔为 5 s，波前检查点也可能保留该倒计时。
    // 准备期的 spawned 可能仍保存上一波计数，按当前波最大合法组合校验。
    const int maxScheduled = AssaultSaveCountLimit(mCompletedWaves + 1);
    mRemainingSpawns = ReadInt(s, "remainingSpawns", 0, maxScheduled);
    mSpawned = ReadInt(s, "spawned", 0, maxScheduled);
    const auto& report = s.at("defense");
    constexpr int maxEvents = 1000000; // 单波每路可读入的最大火力事件数
    mDefense = {ReadCounts<Rows>(report, "shots", maxEvents), ReadCounts<Rows>(report, "cold", maxEvents),
        ReadCounts<Rows>(report, "lobbed", maxEvents), ReadCounts<Rows>(report, "rail", maxEvents),
        ReadCounts<Rows>(report, "mortar", maxEvents)};
    for (int r = 0; r < Rows; ++r)
        Require(mDefense.cold[r] <= mDefense.shots[r] && mDefense.lobbed[r] <= mDefense.shots[r], "分路火力记录错误");
    auto readRoster = [&](const nlohmann::json& source, std::vector<int>& result, Challenge challenge, FormationOrders& orders) {
        const auto& random = source.at("spawnRandom");
        Require(random.is_number_integer() && random > 0 && random <= UINT32_MAX, "出怪随机状态错误");
        const auto& types = source.at("assaultTypes");
        Require(types.is_array() && types.size() <= static_cast<size_t>(maxScheduled), "本波出怪名单错误");
        const auto& rules = DescribeChallenge(challenge);
        const int wave = mCompletedWaves + 1;
        EliteSchedule elites;
        result.clear();
        for (const auto& value : types) {
            Require(value.is_number_integer(), "出怪类型不是整数");
            bool valid = value == static_cast<int>(ZombieType::ZOMBIE_NORMAL);
            for (const auto& threat : Threats) if (threat.wave <= mCompletedWaves + 1 && value == static_cast<int>(threat.type)) valid = true;
            if (const auto* elite = FindElite(static_cast<ZombieType>(value.get<int>()))) {
                Require(elites.count < MaxWaveElites, "精英总数超过单波上限");
                elites.entries[elites.count++].type = elite->type;
                valid = true;
            }
            Require(valid, "出怪名单包含未开放品种");
            result.push_back(value.get<int>());
        }
        // 旧波次允许没有自然精英。已签精英单则必须保留完整的分段位置和顺序。
        const int minimum = rules.Vanguard() ? 2 * rules.TeamSize() : rules.TeamSize();
        Require(elites.count >= minimum && elites.count - rules.TeamSize() <= NaturalEliteCount(wave, 99),
            "精英名单与波次不符");
        int debut = 0, marshals = 0;
        for (int i = 0; i < elites.count; ++i) {
            const auto type = elites.entries[i].type;
            const bool marshal = type == ZombieType::ZOMBIE_LEGION_MARSHAL;
            if (marshal) Require(++marshals <= MaxWaveMarshals, "铸帅超过单波上限");
            if (const int member = rules.TeamMember(i, elites.count); member >= 0) {
                Require(rules.team[member] == type, "委托精英与签约不符");
            } else {
                const int first = FindElite(type)->debut;
                Require(marshal ? wave >= MarshalNaturalWave : first > 0 && first <= wave, "自然精英尚未登场");
                if (first == wave) Require(++debut == 1, "精英首发重复");
            }
        }
        // 调度只解释已冻结的成员，不按新版算法重新排兵。旧档及未调度的波次可没有编队。
        const auto& groups = source.at("formations");
        Require(groups.is_array() && groups.size() <= MaxFormations, "指挥官编队数量错误");
        orders.clear();
        for (const auto& pair : groups) {
            Require(pair.is_array() && pair.size() == 2 && wave > CommanderUnlockWave(mDifficulty), "编队尚未开放或人数错误");
            for (const auto& index : pair) {
                Require(index.is_number_integer() && index >= 0 && index < result.size(), "编队成员越界");
                const int slot = index.get<int>();
                Require(slot > 4 && slot % 3 && std::ranges::none_of(orders, [slot](const auto& order) {
                    return order[0] == slot || order[1] == slot;
                }), "编队占用保留名额或重复成员");
            }
            Require(pair[0] != pair[1], "编队成员重复");
            orders.push_back(pair.get<std::array<int, 2>>());
        }
        return random.get<std::uint32_t>();
    };
    mSpawnRandom = readRoster(s, mAssaultTypes, mWaveChallenge, mFormations);
    Require(mPhase == Phase::Planning ? mAssaultTypes.empty() : mAssaultTypes.size() == mSpawned + mRemainingSpawns, "本波出怪名单与进度不符");
    mRetryRoster.reset();
    if (auto it = s.find("retryRoster"); it != s.end()) {
        Require(mPhase == Phase::Planning, "战中不能残留重试名单");
        auto& retry = mRetryRoster.emplace();
        retry.challenge = static_cast<Challenge>(ReadInt(*it, "challenge", 0, static_cast<int>(Challenge::Count) - 1));
        retry.optionalSiege = ReadBool(*it, "optionalSiege");
        const auto& rules = DescribeChallenge(retry.challenge);
        Require(rules.unlockWave <= mCompletedWaves && rules.firstTargetWave <= mCompletedWaves + 1, "重试挑战尚未开放");
        Require(!retry.optionalSiege || (mDifficulty == Difficulty::Easy && mCompletedWaves + 1 >= SiegeStartWave), "重试围攻条件不符");
        retry.randomAfter = readRoster(*it, retry.types, retry.challenge, retry.formations);
        Require(!retry.types.empty(), "重试名单为空");
    }
    mProduced = ReadInt(s, "produced", 0, 1000000000); mFired = ReadInt(s, "fired", 0, 1000000000); mDelivered = ReadInt(s, "delivered", 0, 1000000000);
    mProcessed = ReadInt(s, "processed", 0, 1000000000); mIceFired = ReadInt(s, "iceFired", 0, 1000000000);
    mPendingScrap = ReadInt(s, "pendingScrap", 0, 1000000000);
    mWaveScrap = ReadInt(s, "waveScrap", 0, ScrapPerWave); mRecycled = ReadInt(s, "recycled", 0, 1000000000);
    const int slots = FactorySlots();
    const auto& cells = s.at("cells"); Require(cells.is_array() && std::ssize(cells) == slots, "工厂格数错误");
    mCells.assign(CellCount, {}); // 东扩前的波前检查点必须清掉战中新增的整个东区。
    std::array<int, static_cast<size_t>(Machine::Count)> built{};
    for (int i = 0; i < slots; ++i) {
        const auto& j = cells[i]; auto& c = mCells[i];
        c.type = FindMachine(j.at("type").get<std::string>()); Require(c.type < Machine::Count, "未知机器");
        Require(Unlocked(c.type) && (Valid(i) || c.type == Machine::Empty), "机器尚未解锁或在地界外");
        Require(++built[static_cast<size_t>(c.type)] <= Describe(c.type).buildLimit, "机器超过同时在场上限");
        c.level = j.contains("level") ? ReadInt(j, "level", 1, MaxUpgradeLevel) : 1;
        Require(c.level == 1 || (CanUpgradeMachine(c.type) && mCompletedWaves >= UpgradeWaves[c.level - 1]), "机器等级尚未解锁或类型不支持升级");
        c.powerSource = ReadInt(j, "powerSource", MainPowerSource, CellCount - 1);
        c.direction = ReadInt(j, "direction", 0, 3); c.stock = ReadInt(j, "stock", 0, Capacity(c.type, c.level));
        c.iceStock = ReadInt(j, "iceStock", 0, Capacity(c.type, c.level));
        c.extraStock = ReadCounts<ItemCount - 2>(j, "extraStock", Capacity(c.type, c.level));
        c.returnedStock = {}; // v17 及以前没有来源记录。原地重试也不能保留战中的标记。
        if (j.contains("returnedStock")) {
            c.returnedStock = ReadCounts<AmmoCount>(j, "returnedStock", Capacity(c.type, c.level));
            for (int a = 0; a < AmmoCount; ++a)
                Require(c.returnedStock[a] <= c.Inventory(static_cast<Ammo>(a)), "退料数量超过对应库存");
        }
        c.nextItem = ReadInt(j, "nextItem", 0, ItemCount - 1); c.recipe = ReadInt(j, "recipe", 0, 1);
        c.count = ReadInt(j, "count", 0, 1000000); c.previousInput = ReadBool(j, "previousInput");
        Require(c.recipe == 0 || (c.type == Machine::Cooler && mCompletedWaves >= 8), "配方尚未解锁或设备不支持");
        Require(c.TotalStock() <= Capacity(c.type, c.level), "混合库存超过设备容量");
        Require(c.type != Machine::Cooler || (c.stock <= 5 && c.iceStock <= 5 && c.Inventory(Ammo::Melon) <= 5 && c.Inventory(Ammo::IceMelon) <= 5
            && c.Inventory(Ammo::Spore) == 0 && c.Inventory(Ammo::RepairKit) == 0 && c.Inventory(Ammo::Scrap) == 0), "冷凝机输入输出缓冲越界");
        if (c.type == Machine::RepairAssembler) {
            Require(c.Inventory(Ammo::Scrap) <= 5 && c.Inventory(Ammo::RepairKit) <= 5
                && c.TotalStock() == c.Inventory(Ammo::Scrap) + c.Inventory(Ammo::RepairKit), "维修机缓存越界");
        }
        c.route = ReadInt(j, "route", 0, Rows - 1); c.filter = ReadInt(j, "filter", -1, ItemCount - 1); c.iceNext = ReadBool(j, "iceNext");
        Require(c.type != Machine::Feeder || c.filter != static_cast<int>(Ammo::Scrap), "装填口不接收残骸");
        c.setting = ReadInt(j, "setting", 1, IsTimedLogic(c.type) ? 120 : 1000000);
        c.clock = ReadFloat(j, "clock", 0, IsSupport(c.type) ? Support(c.type).cooldown : 120.f);
        c.upperSetting = ReadInt(j, "upperSetting", 1, 1000000);
        c.field = {};
        if (j.contains("plantCooldowns")) {
            Require(c.type == Machine::Replanter, "非补种机带有植物冷却");
            auto timers = readPlants(j.at("plantCooldowns"));
            if (!timers.empty()) mReplantCooldowns.emplace(i,std::move(timers));
        }
        if (IsFieldDevice(c.type)) {
            const auto& field = j.at("field");
            c.field.column = ReadInt(field, "column", 0, FrontColumns - 1);
            c.field.shell = ReadBool(field, "shell");
            c.field.species = ReadInt(field, "species", -1, static_cast<int>(PlantType::NUM_PLANT_TYPES) - 1);
            c.field.disarmed = ReadBool(field, "disarmed");
            c.field.pending = ReadBool(field, "pending");
            c.field.bound = ReadBool(field, "bound");
            if (field.contains("enemies")) {
                const auto& enemies = field.at("enemies");
                Require(enemies.is_array() && enemies.size() == 2, "敌情方案数量错误");
                for (int plan = 0; plan < 2; ++plan) {
                    const auto& id = enemies[plan];
                    Require(id.is_number_integer() && id >= AnyEnemy && id < static_cast<int>(ZombieType::NUM_ZOMBIE_TYPES), "敌情目标越界");
                    c.field.enemies[plan] = id.get<int>();
                }
            }
            Require(ValidField(c), "战场目标或阈值错误");
            if (c.field.species >= 0)
                Require(PlantUnlocked(*this,*FindPlant(static_cast<PlantType>(c.field.species))),"前线设备绑定了未解锁植物");
        }
        Require(c.type != Machine::StockRegulator || c.setting < c.upperSetting, "库存上下限顺序错误");
        Require((c.type != Machine::DelayRelay && c.type != Machine::Pulse) || c.clock <= c.setting, "电路时长越界");
        c.signal = ReadBool(j, "signal"); c.manual = ReadBool(j, "manual"); c.alternate = ReadBool(j, "alternate");
        c.plan = ReadInt(j, "plan", 0, 1); c.route2 = ReadInt(j, "route2", 0, Rows - 1); c.filter2 = ReadInt(j, "filter2", -1, ItemCount - 1);
        c.strictSplit = ReadBool(j, "strictSplit"); c.processing = ReadBool(j, "processing");
        c.paidCost = ReadInt(j, "paidCost", 0, 1000000000);
        c.counterMode = static_cast<CounterMode>(ReadInt(j, "counterMode", 0, 2));
        c.counterOutput = static_cast<CounterOutput>(ReadInt(j, "counterOutput", 0, 1));
        c.counterObserved = ReadLifetimeCount(j.at("counterObserved"), 1000000000000ULL * ItemCount);
        for (const char* key : {"producedItems", "transferredItems"}) {
            const auto& values = j.at(key); Require(values.is_array() && values.size() == ItemCount, "累计物料统计长度错误");
            auto& destination = std::string_view(key) == "producedItems" ? c.producedItems : c.transferredItems;
            for (int a = 0; a < ItemCount; ++a) destination[a] = ReadLifetimeCount(values[a]);
        }
        c.volleyRemaining = ReadInt(j, "volleyRemaining", 0, CannonVolleySize);
        c.volleyRoute = ReadInt(j, "volleyRoute", 0, Rows - 1);
        c.volleyAmmo = static_cast<Ammo>(ReadInt(j, "volleyAmmo", static_cast<int>(Ammo::Melon), static_cast<int>(Ammo::IceMelon)));
        c.volleyClock = ReadFloat(j, "volleyClock", -CannonShotInterval * CannonVolleySize, CannonShotInterval);
        Require(c.plan == 0 || HasSelectionInput(c.type), "设备没有选择口");
        Require(c.type != Machine::Cooler || c.plan == 0 || mCompletedWaves >= 8, "冷凝方案尚未解锁");
        Require(!c.strictSplit || c.type == Machine::Splitter, "严格选路设备错误");
        Require(!c.processing || (c.type == Machine::Cooler && c.Inventory(c.recipe == 1 ? Ammo::Melon : Ammo::Pea) > 0
            && c.Inventory(c.recipe == 1 ? Ammo::IceMelon : Ammo::Ice) < 5), "在制品没有原料或成品空间");
        Require(c.type != Machine::Feeder || c.filter2 != static_cast<int>(Ammo::Scrap), "装填方案不接收残骸");
        Require(c.counterMode == CounterMode::Signal || c.type == Machine::Counter, "物料计数设备错误");
        Require(c.counterOutput == CounterOutput::Hold || c.type == Machine::Counter, "批次输出设备错误");
        Require(c.volleyRemaining == 0 || (c.type == Machine::Cannon && (mPhase != Phase::Planning || mTailRemaining == 0)), "齐射状态错误");
        if (c.type == Machine::Cannon) {
            Require(c.clock <= CannonChargeSeconds && c.stock == 0 && c.iceStock == 0 && c.Inventory(Ammo::Spore) == 0 && c.Inventory(Ammo::RepairKit) == 0 && c.Inventory(Ammo::Scrap) == 0
                && c.Inventory(Ammo::Melon) <= CannonBufferPerAmmo && c.Inventory(Ammo::IceMelon) <= CannonBufferPerAmmo, "炮台缓存或充能越界");
            for (int filter : {c.filter, c.filter2}) Require(filter == static_cast<int>(Ammo::Melon)
                || (filter == static_cast<int>(Ammo::IceMelon) && mCompletedWaves >= 8), "炮台弹种尚未解锁");
            Require(c.volleyAmmo != Ammo::IceMelon || mCompletedWaves >= 8, "齐射弹种尚未解锁");
        }
        const auto& inputs = j.at("inputs"); Require(inputs.is_array() && inputs.size() == 2, "信号端口错误");
        for (int p = 0; p < 2; ++p) {
            Require(inputs[p].is_number_integer(), "信号索引类型错误");
            if (inputs[p].is_number_unsigned()) Require(inputs[p].get<std::uint64_t>() < CellCount, "信号索引越界");
            const auto source = inputs[p].get<std::int64_t>(); Require(source >= -1 && source < CellCount, "信号索引越界"); c.inputs[p] = static_cast<int>(source);
        }
    }
    mRemovedSupport.clear();
    const auto& removed = s.at("removedSupport");
    Require(removed.is_object(), "已拆支援设备记录错误");
    for (const auto& [key, pending] : removed.items()) {
        const auto type = FindMachine(key);
        Require(IsSupport(type) && Unlocked(type) && pending.is_array() && !pending.empty(), "已拆支援设备类型错误");
        // 每次重建先取回旧机冷却，在场数加未过期的旧机数不会超过该类设备的历史并存上限。
        const int limit = std::min(mRows * mColumns, Describe(type).buildLimit);
        Require(std::cmp_less_equal(pending.size(), limit - built[static_cast<size_t>(type)]), "已拆支援设备数量越界");
        auto& timers = mRemovedSupport[type];
        for (const auto& time : pending) {
            auto& device = timers.emplace_back();
            if (type == Machine::Replanter && time.is_object()) {
                device.remaining = ReadFloat(time,"remaining",0,Support(type).cooldown);
                device.plants = readPlants(time.at("plantCooldowns"));
                Require(!device.plants.empty(), "已拆补种机缺少种植冷却");
            } else {
                Require(time.is_number() && time > 0 && time <= Support(type).cooldown, "已拆支援设备冷却越界");
                device.remaining = time.get<float>();
            }
        }
    }
    for (int i = 0; i < FactorySlots(); ++i) for (int p = 0; p < 2; ++p) if (mCells[i].inputs[p] >= 0) {
        const int source = mCells[i].inputs[p];
        Require(Valid(source) && mCells[source].type != Machine::Empty && mCells[i].type != Machine::Empty, "信号引用空格");
        const auto& target = mCells[i];
        Require(SignalCompatible(mCells[source].type,target,p) && Unlocked(Machine::Switch), "无效信号/计量来源或目标端口");
        Require(p != 1 || target.type != Machine::Cooler || mCompletedWaves >= 8, "冷凝选择口尚未解锁");
    }
    Require(mStoredKwh <= StorageCapacity() + 1e-8, "储电超过已接入电池容量");
    ReadReactors(s.at("cells"));
    for (int i = 0; i < FactorySlots(); ++i) {
        const auto& c = mCells[i];
        if (c.type == Machine::Reactor) Require(FactoryColumn(i) + 1 < mColumns && mCells[RightCell(i)].type == Machine::Empty, "核电站占地重叠或越界");
        if (c.powerSource == -1) continue;
        Require((c.type == Machine::PowerBox || IsPowerFacility(c.type)) ? c.powerSource == MainPowerSource
            : RatedPower(c.type) > 0 && Valid(c.powerSource) && mCells[c.powerSource].type == Machine::PowerBox, "无效供电来源或配电箱串接");
    }
    const auto& lanes = s.at("lanes"); Require(lanes.is_array() && lanes.size() == Rows, "前线行数错误");
    for (int i = 0; i < Rows; ++i) {
        mLanes[i].ammo = ReadInt(lanes[i], "ammo", 0, MagazineCapacity); mLanes[i].shooters = ReadInt(lanes[i], "shooters", 0, FrontColumns);
        mLanes[i].iceAmmo = ReadInt(lanes[i], "iceAmmo", 0, MagazineCapacity);
        mLanes[i].plainQuota = ReadInt(lanes[i], "plainQuota", 0, MagazineCapacity);
        mLanes[i].iceQuota = ReadInt(lanes[i], "iceQuota", 0, MagazineCapacity);
        mLanes[i].extraAmmo = ReadCounts<AmmoCount - 2>(lanes[i], "extraAmmo", MagazineCapacity);
        mLanes[i].extraQuota = ReadCounts<AmmoCount - 2>(lanes[i], "extraQuota", MagazineCapacity);
        int quota = 0; for (int a = 0; a < AmmoCount; ++a) quota += mLanes[i].Quota(static_cast<Ammo>(a));
        Require(quota == MagazineCapacity, "前线弹种配额总数错误");
        Require(mLanes[i].TotalStock() <= MagazineCapacity, "前线混合弹仓超出总容量");
    }
    Require(mPhase != Phase::Planning || mRemainingSpawns == 0, "准备阶段存在未完成生成队列");

}
bool World::Load(const nlohmann::json& document, std::string& error) {
    try {
        Require(document.contains("schemaVersion") && document["schemaVersion"].is_number_integer() && document["schemaVersion"] >= 7 && document["schemaVersion"] <= SaveVersion,
            "配电与维修补给已重构，旧版工坊需要重新建造基地；原存档不会自动覆盖。");
        auto upgraded = document;
        if (document["schemaVersion"] == 7) {
            Commissions initial;
            // 旧基地第一次接入时按当前阶段生成任务；不存在历史任务或已走过的新时钟。
            initial.Reset(0x4D595DF4u, ReadInt(document.at("state"), "completedWaves", 0, 100000));
            for (const char* key : {"state", "checkpoint"}) if (upgraded[key].is_object()) {
                auto& state = upgraded[key]; state["commissions"] = initial.Save();
                state["spawnRandom"] = 0xA341316Cu;
                state["assaultTypes"] = nlohmann::json::array();
                if (state.value("phase", 0) != 0) {
                    const int count = ReadInt(state, "spawned", 0, 105) + ReadInt(state, "remainingSpawns", 0, 105);
                    Require(count <= 105, "旧档本波出怪数量错误");
                    for (int i = 0; i < count; ++i) state["assaultTypes"].push_back(static_cast<int>(SpawnType(ReadInt(state, "completedWaves", 0, 100000) + 1, i)));
                }
            }
        }
        if (document["schemaVersion"] <= 8) {
            for (const char* key : {"state", "checkpoint"}) if (upgraded[key].is_object()) {
                auto& state = upgraded[key]; state["waveChallenge"] = 0;
                if (document["schemaVersion"] == 8) {
                    auto& tasks = state.at("commissions");
                    tasks["traits"] = std::array<int, TraitCount>{};
                    tasks.erase("refreshRemaining");
                    // 原委托的领取承诺不变，首次刷新之后才不再出现旧困难累计任务。
                    constexpr std::array<float, 3> oldDeadlines{300, 480, 720}; // v8 的三档时限，迁移值而非新平衡参数
                    for (const char* group : {"offers", "active"}) for (auto& task : tasks.at(group)) {
                        task["challenge"] = 0; task["targetWave"] = 0; task["trait"] = TraitCount; task["legacy"] = true;
                        task["timeLimit"] = oldDeadlines.at(ReadInt(task, "difficulty", 0, 2));
                    }
                }
            }
        }
        if (document["schemaVersion"] <= 9) {
            for (const char* key : {"state", "checkpoint"}) if (upgraded[key].is_object()) {
                auto& state = upgraded[key];
                for (auto& cell : state.at("cells")) cell["upperSetting"] = 40;
                state["rewardedZombies"] = nlohmann::json::array();
            }
        }
        if (document["schemaVersion"] <= 10) {
            // 旧袭击与其重试仍按已购电网供电；结算后切换。已购每级永久折为一组储量。
            const bool inAssault = upgraded.at("state").at("phase") != 0;
            for (const char* key : {"state", "checkpoint"}) if (upgraded[key].is_object()) {
                auto& state = upgraded[key];
                const int level = ReadInt(state, "gridLevel", 1, static_cast<int>(GridCapacities.size()));
                state["storedKwh"] = BaseStorage + (level - 1) * BatteryStorage;
                state["usedKwh"] = state["generatedKwh"] = state["spilledKwh"] = 0.0;
                state["tailRemaining"] = TailDuration;
                state["legacyAssault"] = inAssault;
            }
        }
        if (document["schemaVersion"] <= 11) {
            const bool inAssault = upgraded.at("state").at("phase") != 0;
            for (const char* key : {"state", "checkpoint"}) if (auto& state = upgraded[key]; state.is_object()) {
                state["reactorKits"] = StartingReactorKits;
                state["reactorRandom"] = 1;
                for (auto& c : state.at("cells")) if (c.at("type") == "reactor") {
                    ReactorState r;
                    r.legacyCooling = inAssault && c.at("manual") == true && c.at("powerSource") == MainPowerSource;
                    if (state.at("phase") != 0 && c.at("manual") == true && c.at("powerSource") == MainPowerSource) r.power = 96;
                    c["reactor"] = r;
                }
            }
        }
        if (document["schemaVersion"] == 12) {
            // 旧档把事故余时挂在机组上；基地与波前检查点分别保留当时的震区。
            for (const char* key : {"state", "checkpoint"}) if (auto& state = upgraded[key]; state.is_object())
                for (auto& cell : state.at("cells")) if (cell.at("type") == "reactor") {
                    auto& reactor = cell.at("reactor");
                    cell["reactorShockLeft"] = reactor.at("shockLeft");
                    reactor.erase("shockLeft");
                }
        }
        // v7 的委托已按当前格式生成。之后各版以各自的蓝图数代表“无奖励”，新 ID 不能接管旧承诺。
        const int version = document.at("schemaVersion").get<int>();
        if (version >= 8 && version <= 15) {
            const int oldCount = version <= 9 ? 3 : version <= 13 ? 6 : 8;
            for (const char* key : {"state", "checkpoint"}) if (upgraded[key].is_object()) {
                auto& tasks = upgraded[key].at("commissions");
                for (const char* inventory : {"blueprints", "freeUses"}) {
                    auto& values = tasks.at(inventory);
                    Require(values.is_array() && values.size() == static_cast<size_t>(oldCount), "旧蓝图库存长度错误");
                    for (int b = oldCount; b < BlueprintCount; ++b)
                        values.push_back(std::string_view(inventory) == "blueprints" ? nlohmann::json(false) : nlohmann::json(0));
                }
                for (const char* group : {"offers", "active"}) for (auto& task : tasks.at(group))
                    if (ReadInt(task, "blueprint", 0, oldCount) == oldCount) task["blueprint"] = BlueprintCount;
            }
        }
        if (version <= 14) {
            const bool started = upgraded.at("state").at("phase") != 0;
            for (const char* key : {"state", "checkpoint"}) if (auto& state = upgraded[key]; state.is_object()) {
                state["difficulty"] = static_cast<int>(Difficulty::Normal);
                state["optionalSiege"] = false;
                state["oldSchedule"] = started || state.value("legacyAssault", false);
            }
        }
        if (version <= 16) {
            for (const char* key : {"state", "checkpoint"}) if (auto& state = upgraded[key]; state.is_object()) {
                state["quiet"] = state["overdrive"] = state["barrier"] = std::array<float, Rows>{};
            }
        } else if (version <= 18) {
            for (const char* key : {"state", "checkpoint"}) if (auto& state = upgraded[key]; state.is_object())
                MigrateSupportCooldowns(state);
        }
        if (version <= 19) {
            for (const char* key : {"state", "checkpoint"}) if (auto& state = upgraded[key]; state.is_object())
                state["removedSupport"] = nlohmann::json::object();
        }
        if (version <= 20) {
            for (const char* key : {"state", "checkpoint"}) if (auto& state = upgraded[key]; state.is_object())
                state["supplyCut"] = std::array<float, Rows>{};
        }
        if (version <= 21) {
            // 旧档只知共享余时。现有补种机继承一次，下一次种植开始各自计时。
            for (const char* key : {"state", "checkpoint"}) if (auto& state = upgraded[key]; state.is_object()) {
                Require(state.at("cells").size() == WingCells, "旧厂区格数错误");
                PowerMeter meter;
                meter.partial = state.at("usedKwh") != 0 || state.at("generatedKwh") != 0;
                meter.balances.front() = state.at("generatedKwh").get<double>() - state.at("usedKwh").get<double>()
                    - state.at("spilledKwh").get<double>();
                state["powerMeter"] = meter.Save();
                const auto& cards = state.at("plantCooldowns");
                if (!cards.empty()) {
                    for (auto& cell : state.at("cells")) if (cell.at("type") == "replanter")
                        cell["plantCooldowns"] = cards;
                    auto& removed = state.at("removedSupport");
                    if (removed.contains("replanter")) for (auto& time : removed.at("replanter")) {
                        Require(time.is_number() && time > 0, "已拆补种机冷却错误");
                        time = {{"remaining", time}, {"plantCooldowns", cards}};
                    }
                }
            }
        }
        if (version <= 22) {
            // 原本已排好的一波和重试绝不补调度。旧账单没有分路信息，按未观察处理。
            const std::array<int, Rows> none{};
            for (const char* key : {"state", "checkpoint"}) if (auto& state = upgraded[key]; state.is_object()) {
                state["defense"] = {{"shots", none}, {"cold", none}, {"lobbed", none}, {"rail", none}, {"mortar", none}};
                state["formations"] = nlohmann::json::array();
                if (state.contains("retryRoster")) state.at("retryRoster")["formations"] = nlohmann::json::array();
            }
        }
        World candidate; candidate.ReadState(upgraded.at("state"));
        candidate.mCheckpoint = upgraded.at("checkpoint");
        if (candidate.mPhase != Phase::Planning) {
            World checkpoint; checkpoint.ReadState(candidate.mCheckpoint);
            Require(checkpoint.mPhase == Phase::Planning && checkpoint.mCompletedWaves == candidate.mCompletedWaves, "袭击检查点不一致");
            Require(checkpoint.mLegacyAssault == candidate.mLegacyAssault, "袭击电网规则与检查点不一致");
            Require(checkpoint.mDifficulty == candidate.mDifficulty && checkpoint.mOptionalSiege == candidate.mOptionalSiege
                && checkpoint.mOldSchedule == candidate.mOldSchedule, "袭击难度或排期与检查点不符");
            candidate.mCheckpoint = checkpoint.SaveState();
        } else Require(candidate.mCheckpoint.is_null(), "准备阶段不应带检查点");
        *this = std::move(candidate); error.clear(); return true;
    } catch (const std::exception& e) { error = e.what(); return false; }
}
nlohmann::json World::InspectSummary() const {
    const int wave = mCompletedWaves + 1;
    const int count = mPhase == Phase::Planning ? PlannedSpawnCount(wave, mCommissions.ChallengeForWave(wave)) : mSpawned + mRemainingSpawns;
    const char* phase = mPhase == Phase::Planning ? "planning" : mPhase == Phase::Assault ? "assault" : "dead";
    return {{"phaseName", phase}, {"completedWaves", mCompletedWaves}, {"difficulty", static_cast<int>(mDifficulty)},
        {"health", mHealth}, {"energy", mEnergy}, {"plannedCount", count},
        {"commanderUnlockWave", CommanderUnlockWave(mDifficulty)}, {"commanderUnlocked", mCompletedWaves >= CommanderUnlockWave(mDifficulty)},
        {"forecast", AssaultForecast(wave, mPhase == Phase::Planning ? mCommissions.ChallengeForWave(wave) : mWaveChallenge)}};
}
nlohmann::json World::Inspect() const {
    auto j = SaveState();
    j.update(InspectSummary());
    const auto bonuses = mCommissions.Bonuses();
    j["traitBonuses"] = {{"damage", bonuses.damage}, {"health", bonuses.health}, {"production", bonuses.production}, {"power", bonuses.power}, {"sunshine", bonuses.sunshine}};
    j["refreshWavesRemaining"] = Commissions::RefreshWavesRemaining(mCompletedWaves);
    j["challenge"] = {{"name", ChallengeRules().name}, {"count", ChallengeRules().count}, {"health", ChallengeRules().health},
        {"movement", ChallengeRules().movement}, {"power", ChallengeRules().power}, {"lockFormation", ChallengeRules().lockFormation}};
    const auto network = Distribution(); const auto power = network.total;
    j["power"] = {{"storageCapacity", StorageCapacity()}, {"electricityPrice", ElectricityPrice()},
        {"generation", power.generation}, {"supplied", power.supplied}, {"reactorStartCost", ReactorStartTotal()}, {"capacity", power.capacity}, {"demand", power.demand}, {"speed", power.speed},
        {"liveDemand", mPhase == Phase::Assault && !mLegacyAssault ? power.demand : 0}, {"unlockedLevel", UnlockedGridLevel(mCompletedWaves)}};
    j["power"]["onlineReactors"] = power.online;
    j["power"]["reactors"] = power.reactors;
    j["power"]["nuclearKw"] = power.nuclear;
    j["power"]["waveBalance"] = WaveBalance();
    j["power"]["recentBalance"] = RecentBalance();
    j["power"]["recentSeconds"] = mMeter.SampleSeconds();
    j["power"]["directKwh"] = mMeter.DirectKwh();
    j["focusRoutes"] = std::array<int, 3>{FocusRoute(0), FocusRoute(1), FocusRoute(2)};
    j["assaultStage"] = AssaultStage(); j["focusRoute"] = FocusRoute(AssaultStage());
    for (const auto& plant : Plants) j["plantCooldownRemaining"][plant.key] = PlantCooldown(plant.key);
    j["cannonCount"] = 0; j["cannonShots"] = std::uint64_t{};
    for (int i = 0; i < FactorySlots(); ++i) if (mCells[i].type != Machine::Empty) {
        auto& cell = j["cells"][i];
        cell["activePlan"] = ActivePlan(i); cell["activeRoute"] = ActiveRoute(i); cell["activeFilter"] = ActiveFilter(i);
        cell["refund"] = RemoveRefund(i);
        cell["power"] = MachinePower(i);
        if (mCells[i].type == Machine::PowerBox) {
            const auto& b = network.branches[i];
            cell["branch"] = {{"demand", b.demand}, {"allocated", b.allocated}, {"speed", b.speed}, {"priority", b.priority}, {"connected", b.connected}, {"enabled", b.enabled}};
        }
        if (RatedPower(mCells[i].type) > 0) cell["processingSpeed"] = mCells[i].powerSource >= 0 ? network.branches[mCells[i].powerSource].speed : 0;
         cell["ratedPower"] = RatedPower(mCells[i].type, mCells[i].level);
        if (mCells[i].type == Machine::Cannon) {
            j["cannonCount"] = j["cannonCount"].get<int>() + 1;
            j["cannonShots"] = j["cannonShots"].get<std::uint64_t>() + mCells[i].transferredItems[static_cast<int>(Ammo::Melon)] + mCells[i].transferredItems[static_cast<int>(Ammo::IceMelon)];
        }
    }
    j["machineCount"] = std::ranges::count_if(mCells, [](const Cell& c) { return c.type != Machine::Empty; });
    j["unlocked"] = nlohmann::json::array();
    for (int i = 1; i < static_cast<int>(Machine::Count); ++i) if (Unlocked(static_cast<Machine>(i))) j["unlocked"].push_back(Describe(static_cast<Machine>(i)).key);
    return j;
}
}
