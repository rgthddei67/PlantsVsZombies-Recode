#include "WorkshopChallenges.h"
#include <format>

namespace Workshop {
namespace {
constexpr int kFastHordeTier2Wave = 21; // 疾行尸潮第二档的首个目标波
constexpr int kFastHordeTier3Wave = 31; // 疾行尸潮封顶档的首个目标波

constexpr ChallengeDefinition FastHorde(float movement) {
    return {"疾行尸潮", 2, 5, 2, 2, 1, movement};
}

constexpr std::array<ChallengeDefinition, static_cast<int>(Challenge::VeteranFirst)> kBaseChallenges{{
    {"普通袭击", 0, 0, 0},
    {"双倍尸潮", 1, 0, 1, 2},
    {"厚甲来袭", 1, 0, 1, 1, 1.5f},
    {"疾行部队", 1, 0, 1, 1, 1, 1.5f},
    {"精锐集结", 1, 3, 1, 1, 1, 1, 2},
    {"供电吃紧", 1, 0, 1, 1, 1, 1, 1, .85f},
    {"阵地锁定", 1, 0, 1, 1, 1, 1, 1, 1, true},
    {"滴水不漏", 1, 0, 1, 1, 1, 1, 1, 1, false, true},
    {"三倍尸潮", 2, 0, 1, 3},
    {"钢铁军团", 2, 0, 1, 1, 2},
    {"闪电突袭", 2, 0, 1, 1, 1, 2},
    {"重甲尸潮", 2, 5, 2, 2, 1.5f},
    FastHorde(1.5f),
    {"装甲急行", 2, 5, 2, 1, 1.5f, 1.5f},
    {"断电精锐", 2, 5, 2, 1, 1, 1, 3, .7f},
    {"固守重围", 2, 5, 2, 1, 1.5f, 1, 1, 1, true},
    {"无漏尸潮", 2, 5, 2, 2, 1, 1, 1, 1, false, true},
    {"重甲闪击", 2, 10, 3, 2, 1.5f, 1.5f},
    {"孤城围攻", 2, 10, 3, 1, 1.5f, 1, 1, .7f, true},
    {"极限防线", 2, 10, 3, 2, 1, 1.5f, 1, 1, false, true},
    FastHorde(1.65f), FastHorde(1.8f), // 绑定目标波后冻结的两档移速；其余机制与奖励相同
}}; // 波次为已守住波数；数量保持总出兵时长，血量含全部护甲，power 是本波用电效率比例

struct ChallengeStage {
    Challenge first;
    int targetWave;
    const char* name;
    float mediumHealth, hardHealth;
    int hardEliteBonus;
};
constexpr std::array<ChallengeStage, 2> kStages{{
    {Challenge::VeteranFirst, 36, "进阶", 1.25f, 1.75f, 1}, // 第36波起，中等/困难血甲倍率，困难特殊兵权重再加1
    {Challenge::MasterFirst, 51, "极限", 1.5f, 2.25f, 2}, // 第51波起的封顶档，困难特殊兵权重再加2
}};
constexpr int kBaseCount = static_cast<int>(Challenge::FlawlessBlitz); // 19 种可抽委托，None 和疾行的已签约变体不占签位
static_assert(static_cast<int>(Challenge::MasterFirst) == static_cast<int>(Challenge::VeteranFirst) + kBaseCount);
static_assert(static_cast<int>(Challenge::Count) == static_cast<int>(Challenge::MasterFirst) + kBaseCount);

/** 延续原机制与奖励，只在接单时绑定额外压力。直接按存档编号取表，放弃、重试和旧档都不会重算。 */
constexpr auto kChallenges = [] {
    std::array<ChallengeDefinition, static_cast<int>(Challenge::Count)> all{};
    for (size_t i = 0; i < kBaseChallenges.size(); ++i) all[i] = kBaseChallenges[i];
    all[static_cast<int>(Challenge::FastHordeTier2)].firstTargetWave = kFastHordeTier2Wave;
    all[static_cast<int>(Challenge::FastHordeTier3)].firstTargetWave = kFastHordeTier3Wave;
    for (const auto& stage : kStages) for (int i = 1; i <= kBaseCount; ++i) {
        auto rules = static_cast<Challenge>(i) == Challenge::FastHorde
            ? kBaseChallenges[static_cast<int>(Challenge::FastHordeTier3)] : kBaseChallenges[i];
        rules.stageName = stage.name;
        rules.firstTargetWave = stage.targetWave;
        rules.health *= rules.difficulty == 2 ? stage.hardHealth : stage.mediumHealth;
        if (rules.difficulty == 2) rules.eliteWeight += stage.hardEliteBonus;
        all[static_cast<int>(stage.first) + i - 1] = rules;
    }
    return all;
}();
}

const ChallengeDefinition& DescribeChallenge(Challenge challenge) {
    return kChallenges.at(static_cast<int>(challenge));
}

Challenge ChallengeAtWave(Challenge challenge, int targetWave) {
    const int base = static_cast<int>(challenge);
    if (base >= 1 && base <= kBaseCount) {
        for (auto it = kStages.rbegin(); it != kStages.rend(); ++it)
            if (targetWave >= it->targetWave) return static_cast<Challenge>(static_cast<int>(it->first) + base - 1);
    }
    if (challenge != Challenge::FastHorde) return challenge;
    if (targetWave >= kFastHordeTier3Wave) return Challenge::FastHordeTier3;
    if (targetWave >= kFastHordeTier2Wave) return Challenge::FastHordeTier2;
    return challenge;
}

std::vector<std::string> ChallengeEffects(Challenge challenge) {
    const auto& c = DescribeChallenge(challenge);
    std::vector<std::string> result;
    if (c.count > 1) result.push_back(std::format("数量×{} · 出兵时长不变", c.count));
    if (c.health > 1) result.push_back(std::format("本体与全部护甲×{:g}", c.health));
    if (c.movement > 1) result.push_back(std::format("移动速度×{:g} · 攻击技能不加速", c.movement));
    if (c.eliteWeight > 1) result.push_back(std::format("已开放特殊僵尸抽取权重×{}", c.eliteWeight));
    if (c.power < 1) result.push_back(std::format("本波用电效率降至{:.0f}%", c.power * 100));
    if (c.lockFormation) result.emplace_back("本波禁止新种与原位改造，仍可修复");
    if (c.noBreach) result.emplace_back("本波不能漏怪，漏怪即失去奖励");
    return result;
}

std::vector<Challenge> ChallengeCandidates(int difficulty, int completedWaves) {
    std::vector<Challenge> result;
    for (int i = 1; i <= kBaseCount; ++i) {
        const auto challenge = static_cast<Challenge>(i);
        if (kChallenges[i].difficulty == difficulty && kChallenges[i].unlockWave <= completedWaves)
            result.push_back(challenge);
    }
    return result;
}
}
