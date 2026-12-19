#include "WorkshopZombies.h"
#include "DeltaTime.h"
#include "Game/AudioSystem.h"
#include "Game/Board/Board.h"
#include "Game/Workshop/Workshop.h"
#include "Graphics.h"
#include "ResourceKeys.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace {
constexpr float kFirstOrder = 1.5f; // 入场后首次举旗前的最短行军时间，游戏秒
constexpr float kEntrySpeed = 2.f; // 首令前急行军的步频倍率，避免尚未进场就被远程集火打断
constexpr float kSignal = 1.5f; // 举旗蓄势时间，游戏秒，硬控暂停，打断后重新行军
constexpr float kCadence = .10f; // 三门同时放行，每两排之间的游戏秒数
constexpr float kMarch = 2.f; // 两道军令之间主动向防线行进的游戏秒数
constexpr float kEntryOffset = 1.38f; // 相对第九列中心的格宽，给门前的旗手与受击特效留出位置
constexpr float kBlend = .12f; // 停步与重新行军的动画过渡秒数
constexpr float kMandateSize = 221.f; // 军令光轮外接正方形边长，世界像素
constexpr float kGateWidth = 134.f, kGateHeight = 139.f; // 铸门包围框，含散射与火星，世界像素
constexpr float kGateLift = 17.f; // 铸门中心距本行格心的上移量，世界像素
constexpr float kSilkHeight = 55.f; // 飞令光带总宽度，世界像素
constexpr int kVanguardRanks = 2; // 每扇门最前两排为旗队，后续援兵不享受冲锋
constexpr float kVanguardSeconds = 6.5f; // 旗队抗寒、加速的持续游戏秒数
constexpr float kVanguardSpeed = 2.65f; // 先锋相对本品种的移动倍率，不加速砸击
// 精锐开道，步兵跟进。后两批增加兵数，避免把每个新增名额都换成重甲或巨人。
constexpr std::array kRanks{
    ZombieType::ZOMBIE_DOOR, ZombieType::ZOMBIE_GARGANTUAR, ZombieType::ZOMBIE_FOOTBALL,
    ZombieType::ZOMBIE_NORMAL, ZombieType::ZOMBIE_BUCKET, ZombieType::ZOMBIE_TRAFFIC_CONE,
    ZombieType::ZOMBIE_NORMAL, ZombieType::ZOMBIE_NORMAL,
    ZombieType::ZOMBIE_NORMAL, ZombieType::ZOMBIE_PINK_FOOTBALL, ZombieType::ZOMBIE_NORMAL, ZombieType::ZOMBIE_TRAFFIC_CONE,
    ZombieType::ZOMBIE_NORMAL, ZombieType::ZOMBIE_NORMAL, ZombieType::ZOMBIE_FOOTBALL, ZombieType::ZOMBIE_NORMAL};
constexpr std::array kCenterRush{ZombieType::ZOMBIE_TRAFFIC_CONE, ZombieType::ZOMBIE_PINK_FOOTBALL};
constexpr int kOpeningRanks = 8, kAddedRanks = 4; // 首令每门人数、每次增援增加的排数
constexpr int kConscriptSpacing = 5; // 轻装步兵每隔多少排穿插一个路障
static_assert(kCenterRush.size() == kVanguardRanks);

/** 援军按实际出门时的工坊波次配装，已出门的士兵跨波不换装。 */
ZombieType SoldierForRank(int heavyOrders, int order, int rank, int slot) {
    // 百波前和重装军令结束后仍有同等数量的援军，避免巨人跨波反复积压。
    if (order >= heavyOrders) {
        if (order == 0 && rank == 0) return ZombieType::ZOMBIE_DOOR;
        if (rank == 1 && (order == 0 || slot != 0)) return ZombieType::ZOMBIE_FOOTBALL;
        return rank % kConscriptSpacing == 0 ? ZombieType::ZOMBIE_TRAFFIC_CONE : ZombieType::ZOMBIE_NORMAL;
    }
    // 完整编制只在两翼首令领加固门。本路留出集火窗口，避免单击限伤把铸帅护到下一波。
    if (heavyOrders == Workshop::MaxHeavyOrders && order == 0 && rank == 0 && slot != 0)
        return ZombieType::ZOMBIE_REINFORCED_DOOR;
    if (order > 0 && slot == 0 && rank < kVanguardRanks) return kCenterRush[rank];
    return kRanks[rank];
}
}

ZombieMovementRules::BirthProfile LegionMarshalZombie::GetBirthMovementProfile() {
    auto profile = Zombie::GetBirthMovementProfile();
    profile.abilityMinimum = profile.abilityMaximum = kEntrySpeed;
    profile.phaseDependent = true;
    return profile;
}

float LegionMarshalZombie::GetAbilityAnimSpeedMultiplier() const {
    return mOrders == 0 && mOrder == Order::March && !IsEating() && !IsDying() ? kEntrySpeed : 1.f;
}

void LegionMarshalZombie::SetupZombie() {
    mOrder = mIsPreview ? Order::Disabled : Order::March;
    mRemaining = kFirstOrder;
    WorkshopWorkerZombie::SetupZombie();
}

int LegionMarshalZombie::OrderSize() const {
    return Gates * std::min(static_cast<int>(kRanks.size()), kOpeningRanks + mOrders * kAddedRanks);
}

int LegionMarshalZombie::HeavyOrders() const {
    return mBoard && mBoard->IsWorkshop()
        ? Workshop::MarshalHeavyOrders(mBoard->GetWorkshop().CompletedWaves() + 1) : 0;
}

bool LegionMarshalZombie::IsCommanding() const {
    return (mOrder == Order::Signal || mOrder == Order::Muster) && HasHead() && !IsDying() && !IsMindControlled();
}

/** 本路先出，随后两翼交错。边路用最邻近的三条有效路线，不重复开门。 */
int LegionMarshalZombie::GateRow(int slot) const {
    if (slot == 0) return mRow;
    if (mRow == 0) return slot;
    if (mRow == Workshop::Rows - 1) return mRow - slot;
    return mRow + (slot == 1 ? -1 : 1);
}

Vector LegionMarshalZombie::GatePosition(int slot) const {
    const auto center = mBoard->GetCellCenterPosition(GateRow(slot), Workshop::FrontColumns - 1);
    return center + Vector(CELL_COLLIDER_SIZE_X * kEntryOffset, 0);
}

/** 预警与出兵分别按自己的阶段求进度，暂停、硬控和读档时法阵与兵列同步。 */
float LegionMarshalZombie::OrderProgress() const {
    if (mOrder == Order::Signal) return 1.f - mRemaining / kSignal;
    if (mOrder == Order::Muster) return (mDispatched / Gates - mRemaining / kCadence) / (OrderSize() / Gates - 1);
    return 0;
}

void LegionMarshalZombie::StartEat(ColliderComponent* other) {
    if (!IsCommanding()) Zombie::StartEat(other);
}

void LegionMarshalZombie::ZombieMove(float delta, Transform* transform) {
    if (!IsCommanding()) Zombie::ZombieMove(delta, transform);
}

/** 急行军只在首令前生效。Animator 的额外倍率跨轨道保留，切阶段和恢复存档时都要重算。 */
void LegionMarshalZombie::SetOrder(Order order) {
    mOrder = order;
    UpdateAnimSpeed();
}

void LegionMarshalZombie::ResumeMarch() {
    SetOrder(Order::March);
    mRemaining = kMarch;
    mDispatched = 0;
    if (!IsDying() && !IsEating()) PlayWalkAnimation(kBlend);
    SyncTool();
}

/** 与舞王一样通过正式实体入口出兵。每个名额在创建成功后才推进，不计入波次名单和委托加成。 */
void LegionMarshalZombie::ZombieUpdate(float delta) {
    if (!mBoard || !mBoard->IsWorkshop() || mOrder == Order::Disabled || delta <= 0 || !HasHead() || IsMindControlled()) return;
    // 军令沿游戏时钟发出。冰瓜仍通过基类减慢步态与啃食，硬控期间基类不调用 ZombieUpdate。
    mRemaining -= DeltaTime::GetDeltaTime();
    if (mRemaining > .00001f) return;
    const float overshoot = std::min(kCadence, std::max(0.f, -mRemaining));
    mRemaining = 0;
    if (mOrder == Order::March) {
        // 仅按军令时钟停步。首排有坚果或持续冰缓时也能在草坪入口发令。
        CancelEatingForSpecialAction();
        SetOrder(Order::Signal);
        mRemaining = kSignal;
        PlayTrack("anim_idle", .8f, kBlend);
        SyncTool();
        AudioSystem::PlaySound(ResourceKeys::Sounds::SOUND_HUGEWAVE, .26f);
        return;
    }
    const int rank = mDispatched / Gates;
    const int heavyOrders = HeavyOrders();
    // 只有首个未放行名额会重试。极端容量压力下允许恢复半排，绝不重复生成前两路。
    for (int slot = mDispatched % Gates; slot < Gates; ++slot) {
        const auto type = SoldierForRank(heavyOrders, mOrders, rank, slot);
        Zombie* soldier = mBoard->CreateZombie(type, GateRow(slot), GatePosition(slot).x);
        if (!soldier) return;
        if (rank < kVanguardRanks) {
            // 复用已有红旗突击状态，旗帜、移动预测与读档共享倒计时。只改接敌，不加血甲。
            soldier->GrantControlImmunity(WorkshopThermalMask, kVanguardSeconds);
            soldier->ApplyRoofMarshalAssault(kVanguardSeconds, kVanguardSpeed, 1.f);
        }
        ++mDispatched;
    }
    if (rank % 4 == 0) AudioSystem::PlaySound(ResourceKeys::Sounds::SOUND_GARGANTUAR_THUMP, rank ? .14f : .36f);
    if (mOrder != Order::Muster) SetOrder(Order::Muster);
    mRemaining = kCadence - overshoot;
    if (mDispatched >= OrderSize()) {
        ++mOrders;
        ResumeMarch();
    }
}

float LegionMarshalZombie::GetInterruptibleSpecialActionRemaining() const {
    return IsCommanding() && mOrder == Order::Signal ? mRemaining : -1.f;
}

bool LegionMarshalZombie::InterruptUncommittedSpecialAction() {
    if (GetInterruptibleSpecialActionRemaining() <= 0) return false;
    ResumeMarch();
    return true;
}

void LegionMarshalZombie::HeadDrop() {
    const bool stopped = IsCommanding();
    SetOrder(Order::Disabled);
    mRemaining = 0;
    mDispatched = 0;
    Zombie::HeadDrop();
    if (stopped && !IsDying()) PlayWalkAnimation(kBlend);
    mAnimator->SetTrackFollowerVisible("anim_head1", "workshop_helmet", false);
    mAnimator->SetTrackFollowerVisible("anim_innerarm3", "workshop_tool", false);
    mAnimator->SetTrackFollowerVisible("Zombie_body", "standard", false);
}

void LegionMarshalZombie::OnMindControlled() {
    const bool stopped = mOrder == Order::Signal || mOrder == Order::Muster;
    SetOrder(Order::Disabled);
    mRemaining = 0;
    mDispatched = 0;
    if (stopped && !IsDying()) PlayWalkAnimation(kBlend);
    SyncTool();
}

bool LegionMarshalZombie::CaptureTemporalAbilityState(ZombieTemporalAbilityState& state) const {
    state = {static_cast<int>(mOrder), mRemaining, mOrders, static_cast<float>(mDispatched)};
    return true;
}

/** 只回溯旗手的阶段，不扫描、回收或重建先前出场的士兵。 */
void LegionMarshalZombie::RestoreTemporalAbilityState(const ZombieTemporalAbilityState& state) {
    // 旧时间锚可能在免疫生效前记录了定身，回溯仍须服从常驻免疫。
    if (IsFrozen()) ClearFrozen();
    if (IsButtered()) ClearButter();
    RestoreOrder(state.phase, state.remaining, state.releaseCount,
        static_cast<int>(std::clamp(state.auxiliaryValue, 0.f, static_cast<float>(Gates * kRanks.size()))));
    if (IsCommanding()) {
        CancelEatingForSpecialAction();
        PlayTrack("anim_idle", .8f, kBlend);
    } else if (!IsDying() && !IsEating()) PlayWalkAnimation(kBlend);
}

void LegionMarshalZombie::SaveExtraData(nlohmann::json& data) const {
    data["order"] = static_cast<int>(mOrder);
    data["orderRemaining"] = mRemaining;
    data["orders"] = mOrders;
    data["dispatched"] = mDispatched;
}

void LegionMarshalZombie::LoadExtraData(const nlohmann::json& data) {
    RestoreOrder(data.at("order").get<int>(), data.at("orderRemaining").get<float>(),
        data.at("orders").get<int>(), data.at("dispatched").get<int>());
}

/** 读档仅恢复已经确认的游标，不重新播放号角或立刻生成一队。 */
void LegionMarshalZombie::RestoreOrder(int phase, float remaining, int orders, int dispatched) {
    mOrders = std::clamp(orders, 0, 100000000);
    SetOrder(IsDying() || !HasHead() || IsMindControlled() ? Order::Disabled
        : static_cast<Order>(std::clamp(phase, 0, static_cast<int>(Order::Disabled))));
    mDispatched = mOrder == Order::Muster ? std::clamp(dispatched, Gates, OrderSize() - 1)
        : mOrder == Order::Signal ? std::clamp(dispatched, 0, Gates - 1) : 0;
    const float limit = mOrder == Order::March ? kMarch : mOrder == Order::Signal ? kSignal : mOrder == Order::Muster ? kCadence : 0.f;
    mRemaining = std::clamp(remaining, 0.f, limit);
    SyncTool();
}

/** 在世界层绘制有方向的军令和分路铸门。使用游戏计时，不在 Draw 中推演或创建实体。 */
void LegionMarshalZombie::DrawOrder(Graphics& g, std::array<int, 3>& submissions) const {
    if (!IsCommanding()) return;
    using Effect = Graphics::LegionEffect;
    const bool muster = mOrder == Order::Muster;
    const float progress = OrderProgress();
    const float beat = muster ? mDispatched / Gates - mRemaining / kCadence : -1.f;
    const float seconds = muster ? kSignal + kCadence * beat : kSignal - mRemaining;
    const auto draw = [&](Effect effect, Vector center, float w, float h, int slot) {
        if (g.DrawLegionEffect(effect, center.x - w * .5f, center.y - h * .5f, w, h, seconds, progress, beat, slot))
            ++submissions[static_cast<int>(effect)];
    };
    const auto blend = g.GetBlendMode();
    g.SetBlendMode(BlendMode::Alpha);
    const auto center = GetPosition() + Vector(-7, -39);
    for (int slot = 0; slot < Gates; ++slot) {
        const Vector gate = GatePosition(slot) + Vector(0, -kGateLift);
        const Vector delta = gate - center;
        const float length = std::hypot(delta.x, delta.y);
        if (length > 1.f) {
            g.PushTransform();
            g.Translate(center.x, center.y);
            g.Rotate(std::atan2(delta.y, delta.x) * 180.f / 3.14159265f);
            draw(Effect::Pennant, Vector(length * .5f, 0), length, kSilkHeight, slot);
            g.PopTransform();
        }
        draw(Effect::Gate, gate, kGateWidth, kGateHeight, slot);
    }
    draw(Effect::Mandate, center, kMandateSize, kMandateSize, 0);
    g.SetBlendMode(blend);
}
