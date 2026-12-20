#include "WorkshopCommander.h"
#include "Game/Zombie/CrystalDrummerRules.h"
#include "Game/Zombie/LotusParasolRules.h"
#include "Game/Zombie/PolarClockRules.h"
#include "Game/Zombie/PressureGuardRules.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace Workshop {
namespace {
using Z = ZombieType;
constexpr int kSectors = 5; // 按出兵进度分段，每段每种职责保留一个配合候选
constexpr int kFinalists = 32; // 每波进入短时推演的换位方案上限
constexpr int kPracticeWaves = 20; // 初遇后只组织一组的波数
constexpr float kMaxShift = 18.f; // 一只兵最多前移或延后多少游戏秒
constexpr float kSpacing = 12.f; // 两组主动调度之间的最小间隔，游戏秒
constexpr float kStep = .5f, kHorizon = 12.f; // 局部推演的步长与时长，游戏秒
constexpr float kMinGain = .16f; // 相对原队形的最低有效收益，普通主力的完整配合约为 1
constexpr float kWalk = .23f; // 预估普通兵入场行进速度，格/秒，不改实体步态

enum class Role { Guard, Parasol, Clock, Drum, Giant, Runner, Launcher, Count };
constexpr int kRoles = static_cast<int>(Role::Count);
Role Duty(Z type) {
    switch (type) {
    case Z::ZOMBIE_PRESSURE_GUARD: return Role::Guard;
    case Z::ZOMBIE_LOTUS_PARASOL: return Role::Parasol;
    case Z::ZOMBIE_POLAR_CLOCKMAKER: return Role::Clock;
    case Z::ZOMBIE_CRYSTAL_DRUMMER: return Role::Drum;
    case Z::ZOMBIE_GARGANTUAR: case Z::ZOMBIE_REDEYE_GARGANTUAR: return Role::Giant;
    case Z::ZOMBIE_FOOTBALL: case Z::ZOMBIE_PINK_FOOTBALL: return Role::Runner;
    case Z::ZOMBIE_CATAPULT: case Z::ZOMBIE_ELITE_CATAPULT: return Role::Launcher;
    default: return Role::Count;
    }
}

struct Unit {
    int slot, row;
    float time; // 相对首只出场的游戏秒数
    Z type;
};
struct Proposal {
    Unit lead, ally, destination;
    float score;
};

/** 只用已经打出的火力估计本路风险。各维度饱和，避免旧档首波没记录或超长波次主宰评分。 */
struct Fire {
    float volume, chill, lob, rail, blast;
    Fire(const DefenseRecord& last, int row) {
        const float shots = static_cast<float>(last.shots[row]);
        volume = shots / (shots + 350.f);
        chill = last.cold[row] / (last.cold[row] + 25.f);
        lob = last.lobbed[row] / (last.lobbed[row] + 25.f);
        rail = last.rail[row] / (last.rail[row] + 1.f);
        int shells = 0;
        for (int r = std::max(0, row - 1); r <= std::min(row + 1, Rows - 1); ++r) shells += last.mortar[r];
        blast = shells / (shells + 4.f);
    }
};

/** 距离最右列中心的格数。铸帅首令前急行，举旗时停步。 */
float LeadPosition(Z type, float walk, float time) {
    if (type != Z::ZOMBIE_LEGION_MARSHAL) return StandardEntry - walk * time;
    return MarshalEntry - walk * (2 * std::min(time, FirstMarch) + std::max(0.f, time - FirstMarch - FlagWindup));
}

/** 护卫先给前锋挡伤，后排到场时仍可能在一格内。按双方第一次同时在场的位置判断。 */
bool GuardsOpening(Unit leader, Unit guard) {
    const float delay = guard.time - leader.time;
    if (std::abs(leader.row - guard.row) > 1 || delay > FirstMarch) return false;
    const float x = LeadPosition(leader.type, kWalk, std::max(0.f, delay));
    return std::abs(x - (StandardEntry + kWalk * std::min(0.f, delay))) <= PressureGuardRules::RadiusCells;
}

/** 单次线性归类。只让廉价常规兵让位，其余成员保持原出场时刻。 */
struct Roster {
    const AssaultPlan& plan;
    const std::vector<int>& types;
    int total;
    std::vector<Unit> leads, allies, guards;
    std::array<std::vector<int>, Rows> targets;
    std::array<std::vector<int>, Rows> traffic;

    Unit At(int slot) const {
        return {slot, plan.SpawnRow(slot, total), plan.Arrival(slot, total), static_cast<Z>(types[slot])};
    }
    Roster(const AssaultPlan& p, const std::vector<int>& roster, std::uint32_t seed)
        : plan(p), types(roster), total(static_cast<int>(types.size())) {
        std::array<std::array<int, kRoles>, kSectors> counts{}, picks{};
        for (auto& row : traffic) row.resize(static_cast<int>(plan.Duration()) + 2);
        for (int i = 0; i < total; ++i) {
            const auto u = At(i);
            ++traffic[u.row][static_cast<int>(u.time)];
            if (u.type == Z::ZOMBIE_PRESSURE_GUARD) guards.push_back(u);
            // 前五个名额含困难编队和首发。以后新增固定首发也不能被征用。
            if (i <= 4 || i % 3 == 0) continue;
            if (FindElite(u.type)) { leads.push_back(u); continue; }
            if (u.type == Z::ZOMBIE_NORMAL || u.type == Z::ZOMBIE_TRAFFIC_CONE || u.type == Z::ZOMBIE_BUCKET
                || u.type == Z::ZOMBIE_NEWSPAPER || u.type == Z::ZOMBIE_DOOR) {
                targets[u.row].push_back(i);
                continue;
            }
            const auto role = Duty(u.type);
            if (role == Role::Count) continue;
            if (std::ranges::any_of(Threats, [&](const Threat& t) { return t.type == u.type && t.wave == plan.wave; })) continue;
            const int band = i * kSectors / total, index = static_cast<int>(role);
            // 独立蓄水池抽样。每个时间段都给稀有能力留机会，预告不推进正式出兵随机流。
            seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
            if (seed % ++counts[band][index] == 0) picks[band][index] = i;
        }
        for (const auto& band : picks) {
            bool hasLeader = false;
            for (const int slot : band) if (slot) {
                const auto unit = At(slot);
                allies.push_back(unit);
                if (!hasLeader && Duty(unit.type) >= Role::Giant) {
                    leads.push_back(unit);
                    hasLeader = true;
                }
            }
        }
    }

    /** 选最接近目标时刻的既有出兵位，围攻换路、快攻压缩等均走实际排期。 */
    int Nearest(int row, float time) const {
        const auto& lane = targets[row];
        if (lane.empty()) return -1;
        const auto it = std::lower_bound(lane.begin(), lane.end(), time, [&](int index, float t) {
            return plan.Arrival(index, total) < t;
        });
        if (it == lane.begin()) return *it;
        if (it == lane.end() || time - plan.Arrival(it[-1], total) <= plan.Arrival(*it, total) - time) return it[-1];
        return *it;
    }

    /** 邻路已有承压盾时不再主动叠盾。 */
    bool Sheltered(const Unit& leader) const {
        return std::ranges::any_of(guards, [&](Unit guard) { return GuardsOpening(leader, guard); });
    }

    /** 估算指定时刻前后一秒内的同路拥挤程度。 */
    int Around(int row, float time) const {
        const auto& lane = traffic[row];
        int result = 0;
        for (int s = std::max(0, static_cast<int>(time) - 1); s <= static_cast<int>(time) + 1 && s < std::ssize(lane); ++s)
            result += lane[s];
        return result;
    }
};

/** 受益时刻因技能而异。钟匠先蓄力，冲锋成员要在号角或断供期间赶上主力。 */
float DesiredDelay(Role role, Z leader) {
    switch (role) {
    case Role::Guard: return leader == Z::ZOMBIE_LEGION_MARSHAL ? -1.2f : -.45f;
    case Role::Parasol: return -.9f;
    case Role::Clock: return .7f - PolarClockRules::Preparation - PolarClockRules::Windup;
    case Role::Drum: return -6.f; // 场外敲鼓不传播，让鼓手提前行进至草坪边界
    default:
        if (leader == Z::ZOMBIE_LINE_CUTTER) return -1.f;
        return role == Role::Runner ? 2.4f : 1.f;
    }
}

/** 以实际到场差、相邻路线和前一波的分路记录估计机会，空白旧档仍能按一般威胁排兵。 */
float Opportunity(const Roster& roster, const Fire& fire, Unit leader, Unit ally) {
    const auto role = Duty(ally.type);
    const float delay = ally.time - leader.time;
    const int distance = std::abs(leader.row - ally.row);
    const bool foreman = leader.type == Z::ZOMBIE_OVERDRIVE_FOREMAN;
    const bool cutter = leader.type == Z::ZOMBIE_LINE_CUTTER;
    if (leader.slot == ally.slot || distance > 1 || (role >= Role::Giant && (distance || (!foreman && !cutter)))) return 0;
    if (role >= Role::Giant && foreman && delay >= ToolLead + ToolWarning) return 0; // 吹号后入场赶不上锁定
    float value = 1.f;
    switch (role) {
    case Role::Guard:
        value = .8f + 1.1f * fire.rail + .35f * fire.volume;
        break;
    case Role::Parasol: value = .35f + 1.6f * fire.lob; break;
    case Role::Clock: value = .75f + .5f * fire.volume - .35f * fire.chill; break;
    case Role::Drum: value = .55f + .5f * std::min(1.f, roster.Around(leader.row, leader.time) / 12.f) - .2f * fire.blast; break;
    default:
        value = (role == Role::Giant ? 1.2f : .95f) * (foreman ? 1 + fire.chill : .85f + fire.volume);
    }
    if (FindElite(leader.type)) value *= leader.type == Z::ZOMBIE_LEGION_MARSHAL ? 1.45f : 1.2f;
    const float error = std::abs(delay - DesiredDelay(role, leader.type));
    return value * std::max(0.f, 1 - error / 5.f);
}

/** 短窗只推演配合双方，杂兵用分路密度近似。核对有效覆盖和生效时机，不预测隐藏接线或未来按钮。 */
float Project(const Roster& roster, const Fire& fire, Unit leader, Unit ally) {
    const float value = Opportunity(roster, fire, leader, ally);
    if (value <= 0) return 0;
    const Role role = Duty(ally.type);
    const float delay = ally.time - leader.time;
    const float walk = kWalk * (1 - .35f * fire.chill);
    const float speed = role == Role::Runner ? 2.6f * walk : role == Role::Giant ? 1.25f * walk : walk;
    const float tool = ToolLead + ToolWarning;
    const float cast = delay + (PolarClockRules::Preparation + PolarClockRules::Windup) * (1 + .35f * fire.chill);
    const float cycle = 1 + .35f * fire.chill;
    float beat = delay + (CrystalDrummerRules::FirstWait + CrystalDrummerRules::Windup) * cycle;
    float march = CrystalDrummerRules::FirstWait;
    float inspiredUntil = -1.f;
    float useful = 0, weight = 0;
    for (float t = 0; t < kHorizon; t += kStep) {
        // 重炮频繁的路线侧重刚进场的保护。
        const float x = LeadPosition(leader.type, walk, t);
        const float exposure = 1 + (t < 1.f ? 5 * fire.rail : 0.f);
        weight += exposure;
        if (t < delay) continue;
        const float partner = StandardEntry - speed * (t - delay);
        const float gap = std::abs(x - partner);
        switch (role) {
        case Role::Guard:
            if (gap <= PressureGuardRules::RadiusCells)
                useful += exposure * PressureGuardRules::Share;
            break;
        case Role::Parasol:
            if (x < .5f && partner < .5f && gap <= LotusParasolRules::Radius) useful += exposure;
            break;
        case Role::Clock:
            // 太早无目标，太晚则可能来不及记录。回溯前的损伤越多才越有价值。
            if (cast >= 0 && t >= cast && t < cast + PolarClockRules::AnchorDuration) useful += 1.f;
            break;
        case Role::Drum:
            // 每次敲响时锁定受益者。鼓手停步蓄力，双方均进入草坪后才有连通范围。
            while (beat <= t) {
                const float drummer = StandardEntry - kWalk * march;
                if (beat >= 0 && x < .5f && drummer < .5f
                    && std::abs(x - drummer) + std::abs(leader.row - ally.row) <= CrystalDrummerRules::Range)
                    inspiredUntil = beat + CrystalDrummerRules::Duration;
                beat += CrystalDrummerRules::BeatInterval * cycle;
                march += CrystalDrummerRules::BeatInterval - CrystalDrummerRules::Windup;
            }
            if (t < inspiredUntil) useful += 1.f;
            break;
        default:
            if (leader.type == Z::ZOMBIE_OVERDRIVE_FOREMAN) {
                // 号角只选最近的六名非精英，挤进同一路也不等于能吃到鼓舞。
                if (t < tool) continue;
                const float offset = std::abs(walk * tool - speed * (tool - delay));
                const int nearby = roster.Around(leader.row, leader.time + tool);
                useful += std::min(1.f, CrewLimit / (1.f + nearby * offset));
            } else if (t >= tool && t < tool + SupplyCutSeconds) {
                useful += std::min(1.f, (t - delay) * speed);
            }
            break;
        }
    }
    return value * useful / weight;
}
}

/** 先在每段找候选，再让不同主力、职责和到达时刻竞争同一批推演名额。 */
FormationOrders ArrangeFormations(const AssaultPlan& plan, std::vector<int>& types, const DefenseRecord& defense,
    std::uint32_t seed, Challenge challenge) {
    const int experience = plan.wave - CommanderUnlockWave(plan.difficulty);
    if (experience <= 0 || plan.oldSchedule || types.empty()) return {};
    Roster roster(plan, types, seed ^ (static_cast<std::uint32_t>(plan.wave) * 0x85ebca6bu));
    // 已巧遇护卫的铸帅占用本波唯一的护送名额。前锋身边的鼓手、护卫也会惠及后排，按整队判断。
    auto nearMarshal = [&](const Unit& member) {
        return std::ranges::any_of(roster.leads, [&](const Unit& u) {
            return u.type == Z::ZOMBIE_LEGION_MARSHAL && std::abs(u.row - member.row) <= 1
                && std::abs(u.time - member.time) < kHorizon;
        });
    };
    bool marshalCovered = std::ranges::any_of(roster.leads, [&](const Unit& u) {
        return u.type == Z::ZOMBIE_LEGION_MARSHAL && roster.Sheltered(u);
    });
    std::vector<Proposal> choices;
    for (const auto& leader : roster.leads) {
        if (marshalCovered && nearMarshal(leader)) continue;
        const bool sheltered = roster.Sheltered(leader);
        const Fire fire(defense, leader.row);
        for (const auto& ally : roster.allies) {
            const Role role = Duty(ally.type);
            if (ally.slot == leader.slot || std::abs(ally.time - leader.time) > kMaxShift) continue;
            if (role == Role::Guard && (sheltered || std::ranges::any_of(roster.leads, [&](const Unit& other) {
                return GuardsOpening(other, ally);
            }))) continue;
            if (role >= Role::Giant && leader.type != Z::ZOMBIE_OVERDRIVE_FOREMAN && leader.type != Z::ZOMBIE_LINE_CUTTER) continue;
            const int reach = role >= Role::Giant ? 0 : 1;
            const float desired = leader.time + DesiredDelay(role, leader.type);
            const float baseline = Opportunity(roster, fire, leader, ally);
            for (int row = std::max(0, leader.row - reach); row <= std::min(Rows - 1, leader.row + reach); ++row) {
                int previous = -1;
                for (float offset : {0.f, -.9f, .9f}) {
                    const int slot = roster.Nearest(row, desired + offset);
                    if (slot < 0 || slot == previous) continue;
                    previous = slot;
                    auto destination = roster.At(slot);
                    if (std::abs(destination.time - ally.time) > kMaxShift || (marshalCovered && nearMarshal(destination))) continue;
                    destination.type = ally.type;
                    const float score = Opportunity(roster, fire, leader, destination) - baseline;
                    if (score > kMinGain) choices.push_back({leader, ally, destination, score});
                }
            }
        }
    }

    // 每个主力与职责先留两种时机，避免一堆几乎相同的护卫方案抢完预算。
    const auto better = [](const Proposal& a, const Proposal& b) { return a.score > b.score; };
    std::stable_sort(choices.begin(), choices.end(), better);
    std::vector<Proposal> finalists;
    for (auto candidate : choices) {
        const auto& [lead, ally, target, score] = candidate;
        if (std::ranges::count_if(finalists, [&](const Proposal& p) {
            return p.lead.slot == lead.slot && Duty(p.ally.type) == Duty(ally.type);
        }) >= 2) continue;
        // 与原地不动比较，也扣除拆散其他现成配合的代价。
        float original = 0;
        for (auto other : roster.leads)
            original = std::max(original, Project(roster, Fire(defense, other.row), other, ally));
        candidate.score = Project(roster, Fire(defense, lead.row), lead, target) - original;
        finalists.push_back(candidate);
        if (finalists.size() == kFinalists) break;
    }
    std::stable_sort(finalists.begin(), finalists.end(), better);
    const auto& rules = DescribeChallenge(challenge);
    const int limit = experience <= kPracticeWaves || (plan.difficulty == Difficulty::Easy && rules.difficulty != 2)
        ? 1 : rules.Vanguard() && rules.TeamSize() >= 2 ? MaxFormations : 2;
    FormationOrders orders;
    std::array<bool, kRoles> used{};
    for (const auto& [lead, ally, target, score] : finalists) {
        if (score < kMinGain || std::ssize(orders) >= limit) break;
        const int role = static_cast<int>(Duty(ally.type));
        if (used[role] || types[lead.slot] != static_cast<int>(lead.type)) continue;
        if (std::ranges::any_of(orders, [&](const auto& pair) {
            return pair[0] == ally.slot || pair[1] == target.slot
                || std::abs(roster.At(pair[0]).time - lead.time) < kSpacing;
        })) continue;
        const bool escortsMarshal = nearMarshal(lead) || nearMarshal(target);
        if (escortsMarshal && marshalCovered) continue;
        marshalCovered |= escortsMarshal;
        std::swap(types[ally.slot], types[target.slot]);
        orders.push_back({lead.slot, target.slot});
        used[role] = true;
    }
    std::ranges::sort(orders, {}, [](const auto& order) { return std::min(order[0], order[1]); });
    return orders;
}
}
