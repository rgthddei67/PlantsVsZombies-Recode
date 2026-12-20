#pragma once
#include "WorkshopElites.h"
#include <array>
#include <string>
#include <vector>

namespace Workshop {
// 编号写入任务与本波存档，只能在 Count 前追加；None 也用于旧基地迁移。
enum class Challenge { None, DoubleHorde, Armor, Runners, Veterans, PowerShortage, FixedFormation, NoBreach,
    TripleHorde, HeavyArmor, Blitz, ArmoredHorde, FastHorde, FastArmor, VeteranBlackout, LockedSiege,
    NoMistakes, ArmoredBlitz, FactorySiege, FlawlessBlitz, FastHordeTier2, FastHordeTier3,
    // 各段已签约档位按 DoubleHorde 至 FlawlessBlitz 的原顺序存储，不能挪动区间。
    VeteranFirst = 22, MasterFirst = 41, EliteFirst = 60, VanguardFirst = 79, Count = 98 };

struct ChallengeDefinition {
    const char* name;
    int difficulty, unlockWave, mechanisms;
    int count = 1;
    float health = 1, movement = 1;
    int eliteWeight = 1;
    float power = 1;
    bool lockFormation = false, noBreach = false;
    const char* stageName = ""; // 已绑定的后期档位，供接单预览和已接任务共用
    int firstTargetWave = 0; // 签约变体适用的首个目标波；基础规则为 0
    std::array<ZombieType, 3> team{}; // 按进场顺序，空位为 ZOMBIE_NORMAL
    int TeamSize() const { return team.front() == ZombieType::ZOMBIE_NORMAL ? 0 : mechanisms; }
    bool Vanguard() const { return firstTargetWave == VanguardWave; }
    /** 点名位置只依赖签约档位和精英总数。协攻每段留一名前锋，同型铸帅也能按序号辨别来源。 */
    int TeamSlot(int member, int totalElites) const {
        if (Vanguard()) return (2 * member + 1) * totalElites / (2 * TeamSize());
        return (member + 1) * totalElites / (TeamSize() + 1);
    }
    int TeamMember(int slot, int totalElites) const {
        for (int i = 0; i < TeamSize(); ++i) if (slot == TeamSlot(i, totalElites)) return i;
        return -1;
    }
    float EliteHealth(int slot, int totalElites) const {
        if (difficulty != 2) return 1.f;
        const bool named = TeamMember(slot, totalElites) >= 0;
        if (Vanguard()) return named ? VanguardTargetHealth : VanguardHealth;
        return named ? HardContractHealth : 1.f;
    }
};

/** 委托和波次使用同一份倍率；移动增益不进入攻击动画或技能时钟。 */
const ChallengeDefinition& DescribeChallenge(Challenge challenge);
/** 将待接的挑战绑定到实际目标波；返回的编号同时用于委托、袭击及重试存档。 */
Challenge ChallengeAtWave(Challenge challenge, int targetWave);
/** 按实际签约目标波展示援军配置，与排兵时的选择一致。 */
std::vector<std::string> ChallengeEffects(Challenge challenge, int targetWave);
std::vector<Challenge> ChallengeCandidates(int difficulty, int completedWaves);
}
