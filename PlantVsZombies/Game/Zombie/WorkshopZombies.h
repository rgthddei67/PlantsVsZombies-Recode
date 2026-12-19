#pragma once
#include "DoorZombie.h"
#include "GargantuarZombie.h"
#include "ZamboniZombie.h"
#include <array>

/** 刚出炉的装备短暂隔绝冰缓和冻结，沿用通用免控时钟。读档和时间锚替身不重复领取。 */
void ApplyWorkshopEntryHeat(Zombie& zombie);
/** 工坊热甲与军令先锋共用的抗寒范围；保留黄油、麻痹和受击。 */
constexpr ZombieControlMask WorkshopThermalMask = ZombieControlBit(ZombieControlEffect::SLOW)
    | ZombieControlBit(ZombieControlEffect::FROZEN);

/** 工人掉头前先显示轻伤与重伤，避免受损头盔和掉头共用同一个阈值。 */
int WorkshopWorkerWear(const Zombie& worker);

/** 铆盾拦下本次贯穿弹，破盾的这一发也不会继续飞行。磁吸仍走铁门卸装。 */
class RivetShieldZombie final : public DoorZombie {
public:
    using DoorZombie::DoorZombie;
    bool StopsPiercingShots() const override { return mShieldHealth > 0 && mShieldType == ShieldType::SHIELDTYPE_DOOR; }
    bool BlocksFumePiercing() const override { return StopsPiercingShots(); }
    bool BlocksProjectileShieldBypass() const override { return StopsPiercingShots(); }
    void TakeDamage(int damage, DamageSource source, bool penetrateShield, bool discardShieldOverflow,
        bool bypassShield, PlantDamageOrigin origin) override;
    void TakeBodyDamage(int damage) override;
    void ZombieItemUpdate() const override;
    void OnTemporalCoreStateRestored() override;
    void RefreshEquipmentPresentationAfterRepair() override;
    void HeadDrop() override;

protected:
    void SetupZombie() override;
    const char* GetDoorImageKey(ArmorBrokenState stage) const override;
    const char* GetDoorDropParticleName() const override { return "WorkshopShieldOff"; }
private:
    void SyncHelmet() const;
};

/** 使用步兵骨架的工坊角色，工具、头盔和胸甲随真实本体血量同步。 */
class WorkshopWorkerZombie : public Zombie {
public:
    using Zombie::Zombie;
    void TakeBodyDamage(int damage) override;
    void RefreshEquipmentPresentationAfterRepair() override;
    void ZombieItemUpdate() const override;
    void OnTemporalCoreStateRestored() override;
protected:
    void SetupZombie() override;
    virtual void SyncTool() const = 0;
};

/** 轻装工人的一次性工具。行进和啃食照常进行，硬控暂停读条，断头或魅惑丢弃未提交动作。 */
class WorkshopOperatorZombie : public WorkshopWorkerZombie {
public:
    using WorkshopWorkerZombie::WorkshopWorkerZombie;
    void ZombieUpdate(float delta) override;
    void HeadDrop() override;
    float GetInterruptibleSpecialActionRemaining() const override;
    bool InterruptUncommittedSpecialAction() override;
    bool CaptureTemporalAbilityState(ZombieTemporalAbilityState& state) const override;
    void RestoreTemporalAbilityState(const ZombieTemporalAbilityState& state) override;

protected:
    void SetupZombie() override;
    void OnMindControlled() override;
    void SaveExtraData(nlohmann::json& data) const override;
    void LoadExtraData(const nlohmann::json& data) override;
    virtual void ActivateTool() = 0;
    bool WarningLit() const;
    float mRemaining = 0; // 使用工具前的剩余游戏秒数，0 表示已提交或取消
};

class LineCutterZombie final : public WorkshopOperatorZombie {
public:
    using WorkshopOperatorZombie::WorkshopOperatorZombie;
protected:
    void ActivateTool() override;
    void SyncTool() const override;
};

class OverdriveForemanZombie final : public WorkshopOperatorZombie {
public:
    using WorkshopOperatorZombie::WorkshopOperatorZombie;
protected:
    void ActivateTool() override;
    void SyncTool() const override;
};

/** 万军铸帅的令旗、三路铸门和出兵进度共用同一状态，援兵出生后独立行动。 */
class LegionMarshalZombie final : public WorkshopWorkerZombie {
public:
    using WorkshopWorkerZombie::WorkshopWorkerZombie;
    enum class Order { March, Signal, Muster, Disabled };
    static constexpr int Gates = 3; // 每道令覆盖三路，边路向场内顺延
    static ZombieMovementRules::BirthProfile GetBirthMovementProfile();
    void StartEat(ColliderComponent* other) override;
    void ZombieUpdate(float delta) override;
    void HeadDrop() override;
    float GetInterruptibleSpecialActionRemaining() const override;
    bool InterruptUncommittedSpecialAction() override;
    bool CaptureTemporalAbilityState(ZombieTemporalAbilityState& state) const override;
    void RestoreTemporalAbilityState(const ZombieTemporalAbilityState& state) override;
    Order Phase() const { return mOrder; }
    int OrdersCompleted() const { return mOrders; }
    int Dispatched() const { return mDispatched; }
    int OrderSize() const;
    /** 侧栏与三道铸门共用本轮的重装配额判定。 */
    int HeavyOrders() const;
    float OrderProgress() const;
    Vector GatePosition(int slot) const;
    bool IsCommanding() const;
    /** 前线世界层主线程绘制，返回各类着色器成功提交次数。 */
    void DrawOrder(Graphics& graphics, std::array<int, 3>& submissions) const;
protected:
    void SetupZombie() override;
    void SyncTool() const override;
    void OnStartEating() override { UpdateAnimSpeed(); }
    void OnStopEating() override { UpdateAnimSpeed(); }
    void ZombieMove(float delta, Transform* transform) override;
    float GetAbilityAnimSpeedMultiplier() const override;
    /** 免疫定身与黄油，保留冰缓、伤害、麻痹和技能打断。 */
    ZombieControlMask GetPermanentControlImmunityMask() const override {
        return ZombieControlBit(ZombieControlEffect::FROZEN) | ZombieControlBit(ZombieControlEffect::BUTTER);
    }
    void OnMindControlled() override;
    void SaveExtraData(nlohmann::json& data) const override;
    void LoadExtraData(const nlohmann::json& data) override;
private:
    int GateRow(int slot) const;
    void SetOrder(Order order);
    void ResumeMarch();
    void RestoreOrder(int phase, float remaining, int orders, int dispatched);
    Order mOrder = Order::March;
    float mRemaining = 0; // 当前阶段剩余游戏秒，列阵中为距下一名援军的时间
    int mOrders = 0, mDispatched = 0; // 完整发令次数、本轮已成功创建的人数
};

/** 两种重型工人共用巨人步态与原有锤击事件，背部设备取代小鬼。 */
class WallBreakerZombie : public GargantuarZombie {
public:
    using GargantuarZombie::GargantuarZombie;
    static ZombieMovementRules::BirthProfile GetBirthMovementProfile();
    bool WindingUp() const { return GetPhase() == Phase::SMASHING && !HasAppliedSmash() && !IsDying(); }
protected:
    void SetupZombie() override;
    bool CarriesImpAtBirth() const override { return false; }
    float GetAbilityAnimSpeedMultiplier() const override;
    void ApplyWeaponPresentation() const override;
    void SmashPlants(int row, int column) override;
};

class FurnaceGiantZombie final : public WallBreakerZombie {
public:
    using WallBreakerZombie::WallBreakerZombie;
    void Update() override;
    int AdjustIncomingDamage(int damage, DamageSource source, bool penetrateShield, bool bypassShield) const override;
protected:
    void ApplyWeaponPresentation() const override;
    void SmashPlants(int row, int column) override;
};

/** 首撞后熄火，重新发动只作低速推撞。与冰车共用车辆碰撞和轮胎，不铺冰。 */
class ArmoredForkliftZombie final : public ZamboniZombie {
public:
    using ZamboniZombie::ZamboniZombie;
    static ZombieMovementRules::BirthProfile GetBirthMovementProfile();
    void ZombieUpdate(float delta) override;
    bool IsCharging() const { return !mImpacted; }
    float StallRemaining() const { return mStall; }
    bool CaptureTemporalAbilityState(ZombieTemporalAbilityState& state) const override;
    void RestoreTemporalAbilityState(const ZombieTemporalAbilityState& state) override;
protected:
    void SetupZombie() override;
    void LayIceTrails(const Vector&) override {}
    void ApplyDamageVisuals() const override;
    float GetBaseDriveSpeedMultiplier() const override;
    float GetAbilityAnimSpeedMultiplier() const override { return mStall > 0 ? 0.f : 1.f; }
    bool CanCrushPlant(const Plant* plant) const override;
    VehicleCrushResponse HitPlant(Plant& plant) override;
    void SaveExtraData(nlohmann::json& data) const override;
    void LoadExtraData(const nlohmann::json& data) override;
private:
    bool mImpacted = false;
    float mStall = 0; // 碰撞后禁止行驶和再次撞击的剩余游戏秒数
};
