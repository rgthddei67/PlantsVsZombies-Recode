#include "Workshop.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <stdexcept>

namespace Workshop {
namespace {
constexpr float kRated = 96, kBoost = 160; // 常规与超载目标发电功率，kW
constexpr float kPipeFlow = 4.3f, kPumpFlow = 8.6f; // 单管与满电井泵流量上限，水箱百分比/游戏秒
constexpr float kNormalUse = 3.6f, kExtraUse = 4.1f; // 常规耗水与满超载额外耗水，百分比/游戏秒
constexpr float kRepairGrace = 16, kLoadTime = 24; // 修复保护与超载风险增长时间，游戏秒
constexpr float kMaxFaultRate = .038f, kNormalChance = .35f; // 超载的额外每秒风险强度和每波基础故障概率
constexpr float kWarning = 82, kDanger = 99, kFailure = 112; // 游戏机组预警、危险与损毁温度，摄氏度
constexpr float kShockTime = 4; // 炸炉时周边加工设备震停的游戏秒数
bool Port(int pipe) { return pipe == 0 || pipe == 1; }
float Follow(float value, float target, float dt, float seconds) {
    return value + (target - value) * -std::expm1(-dt / seconds);
}
}

bool ReactorState::NeedsCooldownBeforeStart() const {
    return temperature >= kDanger;
}

int World::BlockedReactorStart() const {
    for (const auto& [i, r] : mReactors)
        if (mCells[i].IsScheduledReactor() && (r.wreck || r.NeedsCooldownBeforeStart())) return i;
    return -1;
}

bool World::ReactorHeldAtNormal(int i) const {
    const int source = mCells[i].inputs[1];
    return source >= 0 && mCells[source].signal;
}

float World::ReactorRandom() {
    mReactorRandom ^= mReactorRandom << 13; mReactorRandom ^= mReactorRandom >> 17; mReactorRandom ^= mReactorRandom << 5;
    return ((mReactorRandom >> 9) + .5f) / 8388608.f;
}

void World::StartReactors() {
    for (auto& [i, r] : mReactors) {
        r.boost = r.stopped = false; r.waveFault = -1;
        r.baseFaultIn = -1; r.power = 0;
        if (!mCells[i].IsScheduledReactor() || r.wreck) continue;
        r.power = kRated;
        r.baseFaultIn = ReactorRandom() < kNormalChance ? 12 + 18 * ReactorRandom() : -1;
        r.faultBudget = -std::log(ReactorRandom());
    }
}

bool World::ConnectPipe(int i, int p, int pump) {
    if (!mReactors.contains(i) || !Port(p) || mPhase != Phase::Planning ||
        (pump != -1 && (!Valid(pump) || mCells[pump].type != Machine::WellPump))) return false;
    auto& r = mReactors.at(i);
    if (r.pumps[p] == pump || (pump != -1 && !SpendEnergy(ReactorPipeCost))) return false;
    r.pumps[p] = pump; r.loose[p] = false;
    if (r.waveFault == p) r.waveFault = -1;
    if (r.repairing == p) { r.repairing = -1; r.repairLeft = 0; }
    return true;
}

std::vector<std::pair<int, int>> World::LooseReactorPipes() const {
    std::vector<std::pair<int, int>> pipes;
    if (mPhase == Phase::Planning) for (const auto& [index, reactor] : mReactors) {
        if (reactor.wreck) continue;
        for (int p = 0; p < 2; ++p)
            if (reactor.pumps[p] >= 0 && reactor.loose[p]) pipes.emplace_back(index, p);
    }
    return pipes;
}

bool World::ServicePipe(int i, int p) {
    if (!mReactors.contains(i) || !Port(p) || mPhase == Phase::Dead) return false;
    auto& r = mReactors.at(i);
    if (r.pumps[p] < 0 || !r.loose[p]) return false;
    if (mPhase == Phase::Planning) {
        r.loose[p] = false;
        if (r.waveFault == p) r.waveFault = -1;
        if (r.repairing == p) { r.repairing = -1; r.repairLeft = 0; }
        return true;
    }
    if (r.repairing >= 0 || r.wreck || mReactorKits == 0) return false;
    --mReactorKits; r.repairing = p; r.repairLeft = ReactorRepairSeconds;
    return true;
}

bool World::SetReactorMode(int i, int mode) {
    if (!mReactors.contains(i) || mPhase != Phase::Assault || mode < 0 || mode > 2 || !mCells[i].IsScheduledReactor()) return false;
    auto& r = mReactors.at(i);
    if (r.stopped || r.wreck || (mode == 1 && (r.legacyCooling || ReactorHeldAtNormal(i)))) return false;
    r.boost = mode == 1; r.stopped = mode == 2;
    if (r.stopped) r.power = 0;
    return true;
}

bool World::RestoreReactor(int i) {
    if (!mReactors.contains(i) || mPhase != Phase::Planning || !mReactors.at(i).wreck ||
        !SpendEnergy(static_cast<float>(Describe(Machine::Reactor).cost / 4))) return false;
    auto& r = mReactors.at(i); r.wreck = false; r.stopped = false;
    return true; // 检修只恢复机体，原水位和温度仍由开波后的冷却决定。
}

float World::ReactorShockRemaining(int origin) const {
    const auto it = mReactorShocks.find(origin);
    return it == mReactorShocks.end() ? 0.f : it->second;
}

bool World::Shocked(int i) const {
    for (const auto& [owner, remaining] : mReactorShocks) if (
        std::abs(FactoryRow(owner) - FactoryRow(i)) <= 1 &&
        FactoryColumn(i) >= FactoryColumn(owner) - 1 && FactoryColumn(i) <= FactoryColumn(owner) + 2) return true;
    return false;
}

std::string World::ReactorAlert() const {
    if (mPhase != Phase::Assault) return {};
    // 袭击中可以抢修脱管，损毁机组要到准备期才能检修。
    enum class Alert { None, Wreck, LoosePipe, Hot, Danger };
    Alert highest = Alert::None;
    int index = -1;
    for (const auto& [i, r] : mReactors) {
        Alert level = Alert::None;
        if (r.wreck) level = Alert::Wreck;
        else if (r.temperature >= kDanger) level = Alert::Danger;
        else if (r.temperature >= kWarning) level = Alert::Hot;
        else if (r.loose[0] || r.loose[1]) level = Alert::LoosePipe;
        if (level > highest) { highest = level; index = i; }
    }
    if (index < 0) return {};
    constexpr std::array labels{"", "机组损毁", "水管脱落", "高温", "危险高温"};
    return std::format("核电 ({},{}) · {}", FactoryRow(index) + 1, FactoryColumn(index) + 1, labels[static_cast<size_t>(highest)]);
}

void World::TickReactors(float dt, const PowerNetwork& network) {
    for (auto it = mReactorShocks.begin(); it != mReactorShocks.end();) {
        it->second -= dt;
        if (it->second <= 0) it = mReactorShocks.erase(it);
        else ++it;
    }
    if (mReactors.empty()) return;
    // 同一台井泵先分流再限流；多台机组、双管不会复制井泵流量。
    std::array<int, CellCount> outlets{};
    for (const auto& [i, r] : mReactors) if (!r.wreck)
        for (int p = 0; p < 2; ++p) if (!r.loose[p] && r.pumps[p] >= 0) ++outlets[r.pumps[p]];
    for (auto& [i, r] : mReactors) {
        if (r.wreck) continue;
        const auto& cell = mCells[i];
        const bool running = cell.IsScheduledReactor() && !r.stopped;
        if (r.legacyCooling) { r.power = running ? kRated : 0; continue; }
        if (ReactorHeldAtNormal(i)) r.boost = false;
        r.power = running ? Follow(r.power, r.boost ? kBoost : kRated, dt, 2.6f) : 0;
        const float extra = std::clamp((r.power - kRated) / (kBoost - kRated), 0.f, 1.f);
        r.load = Follow(r.load, extra, dt, kLoadTime);
        r.elapsed = std::fmod(r.elapsed + dt, 100000.f);
        float inlet = 0;
        int healthy[2]{}, count = 0;
        for (int p = 0; p < 2; ++p) {
            const int pump = r.pumps[p];
            if (pump < 0 || r.loose[p]) continue;
            healthy[count++] = p;
            const int box = mCells[pump].powerSource;
            if (box >= 0 && Enabled(pump)) inlet += std::min(kPipeFlow, kPumpFlow * network.branches[box].speed / outlets[pump]);
        }
        if (r.repairing >= 0) {
            r.repairLeft = std::max(0.f, r.repairLeft - dt);
            if (r.repairLeft == 0) {
                r.loose[r.repairing] = false;
                if (r.waveFault == r.repairing) r.waveFault = -1;
                r.repairing = -1; r.grace = kRepairGrace;
            }
        } else if (r.grace > 0) r.grace = std::max(0.f, r.grace - dt);
        else if (running && r.waveFault < 0 && count > 0) {
            const bool due = r.baseFaultIn >= 0 && r.baseFaultIn <= dt;
            if (r.baseFaultIn >= 0) r.baseFaultIn = std::max(0.f, r.baseFaultIn - dt);
            r.faultBudget -= kMaxFaultRate * r.load * extra * dt;
            if (due || r.faultBudget <= 0) {
                r.waveFault = healthy[static_cast<int>(ReactorRandom() * count)];
                r.loose[r.waveFault] = true; r.baseFaultIn = -1; r.faultBudget = -std::log(ReactorRandom());
            }
        }
        if (cell.inputs[0] >= 0 && mCells[cell.inputs[0]].signal && r.repairing < 0)
            for (int p = 0; p < 2; ++p) if (r.loose[p] && ServicePipe(i, p)) break;
        const float fraction = std::min(1.f, r.power / kRated);
        r.water = std::clamp(r.water + dt * (inlet - kNormalUse * fraction - kExtraUse * extra), 0.f, 100.f);
        const float shortage = 1 - r.water / 100;
        const float drift = fraction * (2.7f * std::sin(r.elapsed / 6.7f) + .9f * std::sin(r.elapsed / 11.9f));
        const float target = 42 + drift + 13 * extra + (running ? 100 * shortage * shortage : 0);
        const bool cool = r.temperature < kWarning;
        r.temperature = std::clamp(Follow(r.temperature, target, dt, 5), 37.f, kFailure);
        if (cool && r.temperature >= kWarning) ++mReactorAlarms[0];
        if (running && r.temperature >= kFailure) {
            ++mReactorAlarms[1];
            r.wreck = true; r.power = 0; r.boost = false; mReactorShocks[i] = kShockTime;
            r.repairing = -1; r.repairLeft = 0; mCells[i].manual = false;
        }
    }
}

void to_json(nlohmann::json& j, const ReactorState& r) {
    j = {{"pumps",r.pumps},{"loose",r.loose},{"water",r.water},{"temperature",r.temperature},{"power",r.power},
        {"elapsed",r.elapsed},{"load",r.load},{"faultBudget",r.faultBudget},{"baseFaultIn",r.baseFaultIn},{"grace",r.grace},
        {"repairLeft",r.repairLeft},{"repairing",r.repairing},{"waveFault",r.waveFault},
        {"boost",r.boost},{"stopped",r.stopped},{"wreck",r.wreck},{"legacyCooling",r.legacyCooling}};
}
void World::SaveReactors(nlohmann::json& cells) const {
    for (const auto& [i, r] : mReactors) cells.at(i)["reactor"] = r;
    for (const auto& [origin, remaining] : mReactorShocks) cells.at(origin)["reactorShockLeft"] = remaining;
}
void World::ReadReactors(const nlohmann::json& cells) {
    mReactors.clear();
    mReactorShocks.clear();
    auto check = [](bool valid) { if (!valid) throw std::runtime_error("核电机组状态或供水接线错误"); };
    for (int i = 0; i < std::ssize(cells); ++i) {
        const auto& c = cells.at(i);
        if (const auto shock = c.find("reactorShockLeft"); shock != c.end()) {
            check(Valid(i) && FactoryColumn(i) + 1 < mColumns && shock->is_number() && *shock >= 0 && *shock <= kShockTime);
            if (const float remaining = shock->get<float>(); remaining > 0) mReactorShocks.emplace(i, remaining);
        }
        if (mCells[i].type != Machine::Reactor) { check(!c.contains("reactor")); continue; }
        auto& r = mReactors[i]; const auto& j = c.at("reactor");
        auto number = [&](const char* key, float lo, float hi) {
            const auto& v = j.at(key); check(v.is_number() && v >= lo && v <= hi); return v.get<float>();
        };
        check(j.at("pumps").is_array() && j.at("loose").is_array() && j.at("pumps").size() == 2 && j.at("loose").size() == 2);
        for (int p = 0; p < 2; ++p) {
            const auto& v = j.at("pumps").at(p); check(v.is_number_integer() && v >= -1 && v < CellCount);
            r.pumps[p] = v.get<int>(); r.loose[p] = j.at("loose").at(p).get<bool>();
            check(r.pumps[p] < 0 ? !r.loose[p] : Valid(r.pumps[p]) && mCells[r.pumps[p]].type == Machine::WellPump);
        }
        r.water = number("water",0,100); r.temperature = number("temperature",37,kFailure); r.power = number("power",0,kBoost);
        r.elapsed = number("elapsed",0,100000); r.load = number("load",0,1); r.faultBudget = number("faultBudget",0,32);
        r.baseFaultIn = number("baseFaultIn",-1,30); r.grace = number("grace",0,kRepairGrace);
        r.repairLeft = number("repairLeft",0,ReactorRepairSeconds);
        check(j.at("repairing").is_number_integer() && j.at("waveFault").is_number_integer());
        r.repairing = static_cast<int>(number("repairing",-1,1)); r.waveFault = static_cast<int>(number("waveFault",-1,1));
        check((r.repairing >= 0) == (r.repairLeft > 0) && (r.repairing < 0 || r.loose[r.repairing]));
        check(r.waveFault < 0 || r.loose[r.waveFault]);
        r.boost = j.at("boost").get<bool>(); r.stopped = j.at("stopped").get<bool>(); r.wreck = j.at("wreck").get<bool>();
        r.legacyCooling = j.at("legacyCooling").get<bool>();
        check(!(r.wreck || r.stopped || mPhase == Phase::Planning || !mCells[i].IsScheduledReactor()) || r.power == 0);
    }
}
}
