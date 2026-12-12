#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "WorkshopChallenges.h"
#include "WorkshopTraits.h"

namespace Workshop {
enum class Blueprint { PressureGrower, HeavyGatling, BlazeTorch, RapidMagnet, HeavyThreepeater, EmergencyCotton, SpringSquash, DeepWinterMelon, Pumpkin, Count };
enum class CommissionGoal { Produce, Deliver, Recycle, Defeat, Survive, Battle, Count };
enum class CommissionStatus { Offered, Running, Ready, Expired, Taken };
inline constexpr int BlueprintCount = static_cast<int>(Blueprint::Count);
inline constexpr int CommissionOfferCount = 6; // 两简单、一中等经营、一中等战斗，另两格独立随机
inline constexpr int CommissionActiveLimit = 2; // 同时接取上限；完成待领取仍占名额，过期不占
inline constexpr int CommissionRefreshWaves = 5; // 每守住五波刷新未接任务，重试不计为新波
inline constexpr std::array<float, 2> CommissionDeadlines{90, 150}; // 经营任务时限，单位：袭击游戏秒；战斗只限目标波
inline constexpr int HardCommissionChance = 50; // 后两格各自抽困难的百分比，允许整批没有困难
inline constexpr std::array<int, BlueprintCount> BlueprintUnlockWaves{6, 10, 14, 12, 18, 22, 15, 25, 15}; // 必须守住的波数；新蓝图追加以保留既有 ID

const char* BlueprintKey(Blueprint blueprint);
const char* BlueprintName(Blueprint blueprint);
const char* CommissionGoalName(CommissionGoal goal);
const char* CommissionDifficultyName(int difficulty);
/** 有候选蓝图时的抽取百分比，wave 为该批委托刷新后即将开始的波号。 */
int BlueprintDropPercent(int difficulty, int wave);

/** 本波实际采用的出兵数量及路线规则，随已接委托保留到领奖或放弃。 */
struct CommissionAssault {
    int baseCount, spawnCount;
    bool oldSchedule, optionalSiege;
};

struct Commission {
    std::uint64_t id = 0;
    CommissionGoal goal = CommissionGoal::Produce;
    CommissionStatus status = CommissionStatus::Offered;
    int difficulty = 0, target = 1, progress = 0, sunReward = 0;
    int reactorKits = 0; // 随这条经营委托一次领取的核电专用抢修包数
    float remaining = 0;
    Blueprint blueprint = Blueprint::Count;
    Challenge challenge = Challenge::None;
    int targetWave = 0;
    std::optional<CommissionAssault> assault; // 收波时从本波名单取证；早期旧档可能没有记录
    float timeLimit = 0;
    Trait trait = Trait::Count;
    bool startupDelivery = false; // 困难基地头两批的戴夫急需配送单
    bool legacy = false; // v8 未完成委托保留原目标/期限，不追溯新增战斗或词条奖励
    /** 预览与接单共用同一目标波和挑战档位，已绑定的任务保持原条款。 */
    Commission ForTargetWave(int wave) const;
    bool IsBattle() const { return challenge != Challenge::None; }
};

/** 持有委托、随机序列和本基地奖励；只接受已提交的经营/战斗事件，独立于玩家教程档。 */
class Commissions {
public:
    void Reset(std::uint32_t seed = 0x4D595DF4u, int completedWaves = 0, bool hardBase = false);
    void Tick(float seconds);
    /** 仅在正式守波结算时调用一次；按累计波次刷新，保留已接任务。 */
    void OnWaveCompleted(int completedWaves, std::optional<CommissionAssault> assault = std::nullopt);
    void Record(CommissionGoal goal, int amount = 1);
    bool CanAccept(int offer) const;
    bool Accept(int offer, int nextWave = 1);
    Challenge ChallengeForWave(int wave) const;
    void RecordBreach(int wave);
    bool Abandon(int active);
    /** 领奖原子消费该任务，返回阳光数；失败为 -1，不改变任务或蓝图。 */
    int Claim(int active);
    bool Has(Blueprint blueprint) const;
    int FreeUses(Blueprint blueprint) const;
    bool ConsumeFreeUse(Blueprint blueprint);
    static int RefreshWavesRemaining(int completedWaves) { return CommissionRefreshWaves - completedWaves % CommissionRefreshWaves; }
    int ActiveCount() const;
    const auto& Offers() const { return mOffers; }
    const auto& Active() const { return mActive; }
    const auto& Traits() const { return mTraits; }
    /** 目标波困难委托实际能产出各档词条的百分比；已集满的档位为零。 */
    std::array<double, 3> TraitDropPercents(int targetWave) const;
    TraitBonuses Bonuses() const { return AggregateTraits(mTraits); }
    nlohmann::json Save() const;
    /** 严格验证后提交；错误抛出，由 World 的临时对象事务边界处理。 */
    void Load(const nlohmann::json& document, int completedWaves, bool hardBase = false);
    int HardOfferChance() const { return mHardBase ? 75 : HardCommissionChance; }
private:
    std::array<Commission, CommissionOfferCount> mOffers{};
    std::vector<Commission> mActive;
    std::array<bool, BlueprintCount> mBlueprints{};
    std::array<int, BlueprintCount> mFreeUses{};
    std::array<int, TraitCount> mTraits{};
    std::uint32_t mRandom = 1;
    std::uint64_t mNextId = 1;
    std::uint32_t Random();
    bool mHardBase = false; // 基地难度由工坊所有者保存
    void Refresh(int completedWaves);
    void Complete(Commission& commission);
};
}
