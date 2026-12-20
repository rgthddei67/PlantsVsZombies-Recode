#pragma once
#include "WorkshopRoster.h"
#include <cmath>
#include <format>
#include <utility>

namespace Workshop {
inline constexpr float FirstSpawnSeconds = 1.f; // 开波至首个出兵名额的游戏秒数，实际计时和预告共用
inline constexpr int SiegeStartWave = 25; // 三档围攻的首个可用波次
inline constexpr int HardSiegeCycle = 3, NormalSiegeCycle = 5; // 两档强制围攻间隔，单位：波
inline constexpr int FormationStartWave = 9, FormationCycle = 4; // 困难编队的首波与间隔，快攻和掩护交替
inline constexpr int BreachStartWave = 40, BreachCycle = 10; // 两段攻坚的首波与间隔
inline constexpr float HardSiegeSeconds = 38.f, NormalSiegeSeconds = 23.f; // 三路/双路持续供弹压力，游戏秒

/** 同一份波次参数驱动预告、接单倍率、路线与出兵时钟。序号均从零开始。 */
struct AssaultPlan {
    int wave;
    Difficulty difficulty;
    bool oldSchedule, optionalSiege;

    bool Formation() const { return !oldSchedule && difficulty == Difficulty::Hard && wave >= FormationStartWave && (wave - FormationStartWave) % FormationCycle == 0; }
    bool Rush() const { return Formation() && (wave - FormationStartWave) % (2 * FormationCycle) == 0; }
    bool Breach() const { return !oldSchedule && difficulty == Difficulty::Hard && wave >= BreachStartWave && wave % BreachCycle == 0; }
    int SiegeLanes() const {
        if (oldSchedule || wave < SiegeStartWave) return 0;
        if (difficulty == Difficulty::Hard) return (wave - SiegeStartWave) % HardSiegeCycle == 0 ? 3 : 0;
        return (difficulty == Difficulty::Easy ? optionalSiege : wave % NormalSiegeCycle == 0) ? 2 : 0;
    }
    /** 只计增兵效果；精锐权重改变抽取概率，不重复放大名额。 */
    AssaultScale CountScale(Challenge challenge) const {
        const int lanes = SiegeLanes();
        const int siegePercent = lanes == 3 ? 135 : lanes == 2 ? 115 : 100; // 双路/三路围攻的数量百分比
        return {DescribeChallenge(challenge).count * (Rush() ? 110 : 100) * siegePercent * (Breach() ? 160 : 100)};
    }
    /** 困难开局额外的一只普通兵只计入总数；legacyGrid 保留最早一代前八波排期。 */
    int Count(Challenge challenge, bool legacyGrid) const {
        const int base = oldSchedule && !legacyGrid && wave > 8 ? AssaultPacingCount(wave) : BaseAssaultCount(wave, legacyGrid);
        const int extra = !oldSchedule && difficulty == Difficulty::Hard && wave >= 5 && wave <= 8 ? 1 : 0;
        return CountScale(challenge).Apply(base + extra);
    }
    int FirstGroup(int total) const { return (total * 2 + 2) / 5; }
    int Lead() const { return ((wave - 1) * 2) % Rows; }
    /** 后期延长部分出兵时长，其余增量由同时在不同路线持续推进的部队承担。 */
    float Duration() const {
        const float spacing = std::max(0.8f, 2.5f - (wave - 1) * 0.08f);
        // 早期按正常攻速留出补弹和采光时间；新增一只普通兵仍会完整入场。
        const float opening = !oldSchedule && wave >= 5 && wave <= 8 ? 2.f * (wave - 1) : 0.f;
        const float extension = oldSchedule ? 0.f : opening + 8.f * std::log2(std::max(1.f, wave / 50.f));
        return spacing * (AssaultPacingCount(wave) - 1) + extension;
    }
    /** 前十秒快攻压缩间隔，余下名单仍在承诺的总时长内进场。 */
    float Arrival(int ordinal, int total) const {
        const float duration = Duration();
        const float time = duration * ordinal / std::max(1, total - 1);
        if (!Rush()) return time;
        constexpr float burst = 10.f; // 快攻的游戏秒数，出兵频率为平时的1.5倍
        if (time <= burst * 1.5f) return time / 1.5f;
        return burst + (time - burst * 1.5f) * (duration - burst) / (duration - burst * 1.5f);
    }
    int SiegeLane(int slot, bool switched) const {
        // 后半程只换最后一路，其他路线保持火力压力。
        return (Lead() + slot + (switched && slot == SiegeLanes() - 1 ? 1 : 0)) % Rows;
    }
    /** 返回当前围攻的前/后半段（0/1），其余出兵时段返回 -1。 */
    int SiegeStage(float time) const {
        const int lanes = SiegeLanes();
        if (!lanes) return -1;
        const float length = lanes == 3 ? HardSiegeSeconds : NormalSiegeSeconds;
        const float start = std::clamp(Duration() - length, 0.f, Duration() * .20f);
        if (time < start || time >= start + length) return -1;
        return time >= start + length * .5f ? 1 : 0;
    }
    int BreachLane(int group, int slot) const { return (Lead() + group * 2 + slot) % Rows; }
    static int StageEnd(int stage, int total) { return (total * (std::clamp(stage, 0, 2) + 1) + 2) / 3; }
    int Focus(int stage) const { return wave < 3 ? -1 : (Lead() + std::clamp(stage, 0, 2) * 2) % Rows; }
    /** 用同一序号计算预告和真实出生路线；主攻每五只占三只，其余轮流骚扰。 */
    int SpawnRow(int ordinal, int total) const {
        const int stage = ordinal < StageEnd(0, total) ? 0 : ordinal < StageEnd(1, total) ? 1 : 2;
        const int focus = Focus(stage);
        if (focus < 0) return ordinal % Rows;
        const int local = ordinal - (stage ? StageEnd(stage - 1, total) : 0);
        const int regular = local % 5 < 3 ? focus : (focus + 1 + (local / 5 * 2 + local % 5 - 3) % (Rows - 1)) % Rows;
        return AttackRow(ordinal, total, regular);
    }
    /** 高亮当前阶段的主攻路线，单只骚扰兵不改变补弹提示。 */
    bool FocusedLane(int row, int ordinal, int total, int regular) const {
        if (!Formation() && !Breach() && !SiegeLanes()) return row == regular;
        const float time = Arrival(ordinal, total);
        if (Formation() && (ordinal <= 2 || (Rush() && time < 10)) && row == Lead()) return true;
        const int stage = SiegeStage(time);
        if (stage >= 0) {
            for (int slot = 0; slot < SiegeLanes(); ++slot) if (row == SiegeLane(slot, stage == 1)) return true;
            return false;
        }
        if (Breach()) {
            const int group = ordinal >= FirstGroup(total) ? 1 : 0;
            return row == BreachLane(group, 0) || row == BreachLane(group, 1);
        }
        return row == regular;
    }
    int AttackRow(int ordinal, int total, int regular) const {
        const int lanes = SiegeLanes();
        if (!lanes && !Formation() && !Breach()) return regular;
        const float time = Arrival(ordinal, total);
        if (Formation() && (ordinal == 1 || ordinal == 2)) return Lead();
        if (Rush() && time < 10 && ordinal % 3 != 2) return Lead();
        const int stage = SiegeStage(time);
        if (stage >= 0) return SiegeLane(ordinal % lanes, stage == 1);
        if (Breach()) {
            const int group = ordinal >= FirstGroup(total) ? 1 : 0;
            return ordinal % 4 == 3 ? regular : BreachLane(group, ordinal % 2);
        }
        return regular;
    }

    /** 无委托看波次，已签单看冻结的档位。旧单不因升级游戏而变难。 */
    bool UsesVanguard(Challenge challenge) const {
        return challenge == Challenge::None ? !oldSchedule && wave >= VanguardWave : DescribeChallenge(challenge).Vanguard();
    }

    /** 在原来两个名额之间找同路前后队。只换精英占用的序号，不改围攻路线和每三只的普通兵保留位。 */
    void PairElites(int& front, int& rear, int total) const {
        const int center = (front + rear) / 2;
        const int half = std::lround(VanguardGap * (total - 1) / (2 * Duration()));
        // 主攻与骚扰每十个名额轮转一遍。只查目标时刻附近，避免随无尽波数扫描整张出兵表。
        constexpr int radius = 10; // 同路匹配允许前后各查的出兵名额数
        std::array<int, Rows> first;
        first.fill(-1);
        const int a = center - half, b = center + half;
        for (int i = std::max(front, a - radius); i <= std::min(center, a + radius); ++i) {
            if (i % 3 == 0) continue;
            auto& slot = first[SpawnRow(i, total)];
            if (slot < 0 || std::abs(i - a) < std::abs(slot - a)) slot = i;
        }
        int best = 2 * radius + 1;
        const int end = std::min(rear, b + radius);
        for (int i = std::max(center + 1, b - radius); i <= end; ++i) {
            if (i % 3 == 0) continue;
            const int slot = first[SpawnRow(i, total)];
            if (slot < 0) continue;
            const int cost = std::abs(slot - a) + std::abs(i - b);
            if (cost < best) {
                front = slot;
                rear = i;
                best = cost;
            }
        }
    }

    /** 从准备期已有的出兵随机状态派生本波名额；预览、换任务或切围攻不推进正式随机流。 */
    EliteSchedule PlanElites(int total, Challenge challenge, std::uint32_t seed) const {
        EliteSchedule plan;
        const auto& rules = DescribeChallenge(challenge);
        if (wave < EliteContractWave || ((oldSchedule || challenge != Challenge::None) && !rules.TeamSize())) return plan;
        seed ^= static_cast<std::uint32_t>(wave) * 0x9E3779B9u;
        auto next = [&] {
            seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
            return seed;
        };
        const int natural = NaturalEliteCount(wave, next() % 100);
        std::array<ZombieType, 3> pool{};
        int unlocked = 0;
        for (const auto& elite : Elites) if (elite.debut) {
            if (elite.debut == wave) plan.entries[plan.count++].type = elite.type;
            else if (elite.debut < wave) pool[unlocked++] = elite.type;
        }
        // 旧单照常替换一个非首发名额。协攻至少有三名精英，困难单尽量保留全部自然名额。
        const bool paired = UsesVanguard(challenge);
        int retain = std::max(plan.count, natural - (rules.TeamSize() > 0 ? 1 : 0));
        if (paired) {
            const int regular = std::clamp(natural + 1, 3, NaturalEliteCount(wave, 99));
            retain = std::min(regular - (rules.difficulty == 1 ? 1 : 0), MaxWaveElites - rules.TeamSize());
        }
        // 点名的铸帅先占名额。自然骰与兵种抽签相互独立，不因换单、围攻或达到上限重抽。
        int marshals = static_cast<int>(std::count(rules.team.begin(), rules.team.end(), ZombieType::ZOMBIE_LEGION_MARSHAL));
        while (plan.count < retain) {
            const auto roll = next();
            const int choice = roll % unlocked;
            const bool marshal = wave >= MarshalNaturalWave && roll / unlocked % 100 < MarshalChance && marshals < MaxWaveMarshals;
            if (marshal) ++marshals;
            plan.entries[plan.count++].type = marshal ? ZombieType::ZOMBIE_LEGION_MARSHAL : pool[choice];
        }
        // 将委托目标穿插在自然精英间。首发最先出场，全部在收尾前留足行进距离。
        const int size = retain + rules.TeamSize();
        for (int i = 0; i < rules.TeamSize(); ++i) {
            const int slot = rules.TeamSlot(i, size);
            for (int j = plan.count; j > slot; --j) plan.entries[j] = plan.entries[j - 1];
            plan.entries[slot].type = rules.team[i];
            ++plan.count;
        }
        for (int i = 0; i < size; ++i) {
            int slot = total * (2 * i + 1) / (2 * size);
            if (slot % 3 == 0) ++slot;
            plan.entries[i].ordinal = slot;
        }
        // 委托每个点名目标各有一个前锋。无委托时首尾各成一队，三人时只配第一队。
        if (paired) for (int i = 1; i < size; ++i) {
            const bool follows = rules.TeamSize() ? rules.TeamMember(i, size) >= 0 : i == 1 || (size >= 4 && i == size - 1);
            if (!follows) continue;
            auto& front = plan.entries[i - 1];
            auto& rear = plan.entries[i];
            // 两名铸帅分开下令，保留原有概率与总数，不让两支军团同时在一路开门。
            if (front.type == ZombieType::ZOMBIE_LEGION_MARSHAL && rear.type == front.type) {
                for (int j = 0; j < size; ++j) {
                    if (rules.TeamMember(j, size) >= 0 || plan.entries[j].type == front.type) continue;
                    std::swap(front.type, plan.entries[j].type);
                    break;
                }
            }
            PairElites(front.ordinal, rear.ordinal, total);
        }
        return plan;
    }

    /** 编队仅使用已经首发过的常规兵种，跳过本波固定首发位。 */
    void Arrange(std::vector<int>& types, AssaultScale scale) const {
        if (Formation() && types.size() >= 3) {
            types[1] = static_cast<int>(Rush() || wave <= 16 ? ZombieType::ZOMBIE_BUCKET : ZombieType::ZOMBIE_LADDER);
            types[2] = static_cast<int>(Rush() ? ZombieType::ZOMBIE_FOOTBALL : wave > 10 ? ZombieType::ZOMBIE_POLEVAULTER : ZombieType::ZOMBIE_NORMAL);
        }
        if (!oldSchedule && wave >= 5 && wave <= 8) {
            // 短波中报纸和铁桶各有独立名额，超额改为普通兵，保留开局供弹节奏。
            const int limit = scale.Apply(1);
            int newspaper = 0, bucket = 0;
            for (int& type : types) {
                if (type == static_cast<int>(ZombieType::ZOMBIE_NEWSPAPER) && ++newspaper > limit)
                    type = static_cast<int>(ZombieType::ZOMBIE_NORMAL);
                if (type == static_cast<int>(ZombieType::ZOMBIE_BUCKET) && ++bucket > limit)
                    type = static_cast<int>(ZombieType::ZOMBIE_NORMAL);
            }
            if (difficulty == Difficulty::Hard && !types.empty()) types.back() = static_cast<int>(ZombieType::ZOMBIE_NORMAL);
        }
    }
    std::string Brief(int total) const {
        std::string summary = std::format("第{}波 · {}只", wave, total);
        if (Formation()) summary += std::format(" · {}路{}", Lead() + 1, Rush() ? "快攻" : "编队");
        if (SiegeLanes()) summary += SiegeLanes() == 3 ? " · 三路围攻" : " · 双路围攻";
        if (Breach()) summary += std::format(" · 攻坚{}＋{}", FirstGroup(total), total - FirstGroup(total));
        return summary;
    }
    std::string Compact(int total) const {
        std::string status;
        if (Formation()) status += Rush() ? "快攻 " : "编队 ";
        if (SiegeLanes()) status += SiegeLanes() == 3 ? "三路围攻 " : "双路围攻 ";
        if (Breach()) status += "攻坚 ";
        return status + std::format("· {}只", total);
    }
    std::string Routes() const {
        std::string result;
        if (const int lanes = SiegeLanes()) {
            for (int i = 0; i < lanes; ++i) {
                if (i) result += "、";
                result += std::to_string(SiegeLane(i, false) + 1);
            }
            result += "路围攻，后半";
            result += std::format("{}路转{}路", SiegeLane(lanes - 1, false) + 1, SiegeLane(lanes - 1, true) + 1);
        }
        if (Breach()) result += std::format("{}攻坚 {}、{}路 → {}、{}路", result.empty() ? "" : "；",
            BreachLane(0, 0) + 1, BreachLane(0, 1) + 1, BreachLane(1, 0) + 1, BreachLane(1, 1) + 1);
        if (Formation()) result += std::format("{}{}路{}", result.empty() ? "" : "；", Lead() + 1,
            Rush() ? "铁桶带橄榄球，前10秒快攻" : wave > 16 ? "扶梯带撑杆" : "铁桶带撑杆");
        return result;
    }
    std::string Forecast(int total) const {
        const auto routes = Routes();
        return Brief(total) + (routes.empty() ? "" : "\n" + routes);
    }
};
}
