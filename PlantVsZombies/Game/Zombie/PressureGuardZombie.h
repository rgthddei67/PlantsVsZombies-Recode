#pragma once
#include "Zombie.h"
#include "PressureGuardRules.h"

/** 承压护卫：不可修复的一类装置替邻近同阵营僵尸承伤，破盾永久失效。 */
class PressureGuardZombie final : public Zombie {
public:
    using Zombie::Zombie;
    bool HasMagneticItem() const override { return false; }
    bool CanRepairHelm() const override { return false; }
    bool HasPressureShield() const;
    /** 有头存活且装置未破时持续保护；冻结、黄油、麻痹和水草束缚均不暂停。 */
    bool CanProtect() const;
    /** 接收已经完成来源增伤的代伤；不再次转移、缩放或触发植物攻击副作用。 */
    void TakeTransferredDamage(int damage);
    /** 灰烬先按共享滚动额度限伤，再以总耐久判断化灰；破盾后恢复无上限结算。 */
    void ResolvePlantAshDamage(int damage) override;
    int LimitFinalIncomingDamage(int damage, DamageSource source, PlantDamageOrigin origin) override;
    void HelmDrop() override;
    void ZombieItemUpdate() const override;
    void Draw(Graphics* g) override;
    /** 按相对余时保存滚动账本，读档不重置当前秒的承伤额度。 */
    void SaveExtraData(nlohmann::json& j) const override;
    void LoadExtraData(const nlohmann::json& j) override;
    PressureGuardRules::DamageWindow CaptureDamageWindow() const;
    float GetDamageWindowUsed() const;
    /** 受击范围提示只属于本次袭击，留场时不随限伤账本延续。 */
    bool IsPressureRangeVisible() const;
    int GetPressureStage() const;
protected:
    /** 保留普通僵尸整套动作与事件，仅配置装置、生命和啃食差额。 */
    void SetupZombie() override;
    void CheckHelmImage() override;
private:
    /** 承伤、预判与存档共用同一时钟，工坊只累计袭击游戏秒。 */
    double DamageWindowTime() const;
    /** 装备跟随身体主轨；破盾仍保留熄灭外壳，便于辨认终态。 */
    void SyncEquipment() const;
    PressureGuardRules::DamageWindow mDamageWindow;
    double mLastPressureHit = -10;
    int mLastPressureHitWave = -1; // 仅用于工坊受击提示，不入档
};
