#include "WorkshopChallenges.h"
#include <algorithm>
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
    {Challenge::MasterFirst, 51, "极限", 1.5f, 2.25f, 2}, // 第51波至精英委托开放前，困难特殊兵权重再加2
}};
constexpr int kBaseCount = static_cast<int>(Challenge::FlawlessBlitz); // 19 种可抽委托，None 和疾行的已签约变体不占签位
static_assert(static_cast<int>(Challenge::MasterFirst) == static_cast<int>(Challenge::VeteranFirst) + kBaseCount);
static_assert(static_cast<int>(Challenge::EliteFirst) == static_cast<int>(Challenge::MasterFirst) + kBaseCount);
static_assert(static_cast<int>(Challenge::VanguardFirst) == static_cast<int>(Challenge::EliteFirst) + kBaseCount);
static_assert(static_cast<int>(Challenge::Count) == static_cast<int>(Challenge::VanguardFirst) + kBaseCount);

// 沿用抽单时的报酬档。一、二、三机制分别派一、二、三只；先后顺序决定它们跟随哪段主攻。
constexpr auto kForeman = ZombieType::ZOMBIE_OVERDRIVE_FOREMAN;
constexpr auto kLift = ZombieType::ZOMBIE_ARMORED_FORKLIFT;
constexpr auto kFurnace = ZombieType::ZOMBIE_FURNACE_GIANT;
constexpr auto kMarshal = ZombieType::ZOMBIE_LEGION_MARSHAL;
struct ContractTeam { const char* name; std::array<ZombieType, 3> types; };
constexpr std::array<ContractTeam, kBaseCount> kTeams{{
    {"领班巡线", {kForeman}}, {"炉火试炼", {kFurnace}}, {"叉车突袭", {kLift}}, {"铸帅点兵", {kMarshal}},
    {"炉火试炼", {kFurnace}}, {"叉车突袭", {kLift}}, {"领班巡线", {kForeman}},
    {"领班督战", {kForeman}}, {"熔炉压阵", {kFurnace}}, {"重车开道", {kLift}},
    {"先炉后车", {kFurnace, kLift}}, {"车队督战", {kLift, kForeman}}, {"冲进炉火", {kLift, kFurnace}},
    {"将令如山", {kMarshal, kLift}}, {"熔炉领航", {kFurnace, kForeman}}, {"号角引火", {kForeman, kFurnace}},
    {"三班强攻", {kLift, kForeman, kFurnace}}, {"炉火围城", {kFurnace, kLift, kForeman}}, {"万军压境", {kForeman, kMarshal, kFurnace}}
}};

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
    for (int i = 0; i < kBaseCount; ++i) {
        const auto& base = kBaseChallenges[i + 1];
        // 从中性规则起步，避免叠入旧单的数量、血甲、阵地限制或零漏怪条件。
        ChallengeDefinition rules{kTeams[i].name, base.difficulty, base.unlockWave, base.mechanisms};
        rules.stageName = "精英";
        rules.firstTargetWave = EliteContractWave;
        rules.team = kTeams[i].types;
        all[static_cast<int>(Challenge::EliteFirst) + i] = rules;
        rules.stageName = "协攻";
        rules.firstTargetWave = VanguardWave;
        all[static_cast<int>(Challenge::VanguardFirst) + i] = rules;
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
        if (targetWave >= VanguardWave) return static_cast<Challenge>(static_cast<int>(Challenge::VanguardFirst) + base - 1);
        if (targetWave >= EliteContractWave) return static_cast<Challenge>(static_cast<int>(Challenge::EliteFirst) + base - 1);
        for (auto it = kStages.rbegin(); it != kStages.rend(); ++it)
            if (targetWave >= it->targetWave) return static_cast<Challenge>(static_cast<int>(it->first) + base - 1);
    }
    if (challenge != Challenge::FastHorde) return challenge;
    if (targetWave >= kFastHordeTier3Wave) return Challenge::FastHordeTier3;
    if (targetWave >= kFastHordeTier2Wave) return Challenge::FastHordeTier2;
    return challenge;
}

std::vector<std::string> ChallengeEffects(Challenge challenge, int targetWave) {
    const auto& c = DescribeChallenge(challenge);
    std::vector<std::string> result;
    if (c.TeamSize()) {
        std::string team = "委托精英：";
        for (int i = 0; i < c.TeamSize(); ++i) {
            if (i) team += " → ";
            team += FindElite(c.team[i])->name;
        }
        result.push_back(team);
        if (c.Vanguard()) {
            result.push_back(std::format("前锋先上，约{:g}秒后点名精英从同路跟进", VanguardGap));
            if (c.difficulty == 2)
                result.push_back(std::format("血甲：点名×{:g}，自然精英×{:g}，援兵不变", VanguardTargetHealth, VanguardHealth));
        } else if (c.difficulty == 2)
            result.push_back(std::format("仅点名精英生命×{:g}，自然精英和援兵不加成", HardContractHealth));
        if (std::ranges::find(c.team, kMarshal) != c.team.end()) {
            result.emplace_back("铸帅免疫冻结和黄油，每波至多两名");
            if (const int heavy = MarshalHeavyOrders(targetWave))
                result.push_back(std::format("铸帅起手{}轮重装，随后改派步兵。优先集火断旗", heavy));
            else result.emplace_back("铸帅只派轻装部队，三路齐攻。优先集火断旗");
        }
        result.emplace_back("替换原有名额，守住本波即可，无需击杀精英");
    }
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
