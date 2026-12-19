#pragma once

#include "Zombie.h"

/** 经典巨人僵尸：接触目标时砸击，并在半血后把唯一一只小鬼投向前方。 */
class GargantuarZombie : public Zombie {
public:
	/** 只读出生运动画像；参数与本品种实际 Setup 共用，不生成实体或消费 RNG。 */
	static ZombieMovementRules::BirthProfile GetBirthMovementProfile();
	using Zombie::Zombie;

	enum class Phase {
		WALKING,
		SMASHING,
		THROWING,
	};
	enum class WeaponVariant {
		TELEPHONE_POLE,
		DUCK_SIGN,
		ZOMBIE,
	};

	void Update() override;
	void ZombieUpdate(float scaledTime) override;
	void TakeBodyDamage(int damage) override;
	/** 劫持者处决清空可计生命后走巨人专属死亡轨，不生成普通僵尸断肢贴图。 */
	void TakeHijackerExecution() override;
	/** 治疗后按当前本体生命重建身体、手臂、脚和头部的可逆伤势贴图。 */
	void RefreshEquipmentPresentationAfterRepair() override;
	/** 巨人拒绝被大嘴花吞食；攻击者随后按统一规则结算小额咬伤。 */
	bool TakePlantInstantKill() override;
	bool CanBeSquashedInstantly() const override { return false; }
	void StartEat(ColliderComponent* other) override;
	/** 搬运时取消原格锤击或未脱手投掷；已生成小鬼保持独立。 */
	void TeleportWithinRow(float x) override;
	void Charred() override;
	void ZombieItemUpdate() const override;
	bool CanBeGrabbedByTangleKelp() const override { return false; }
	float GetButterSplatScaleMultiplier() const override;
	bool ShouldDrawButterSplatAfterAllTracks() const override { return false; }
	float GetIceTrapScaleMultiplier() const override;
	/** 估计锤击破障周期；真实逐层反应仍由 ResolveGargantuarSmash 提交。 */
	float GetMineSimulationSmashSeconds() const override;

	Phase GetPhase() const { return mPhase; }
	bool HasImp() const { return mHasImp; }
	bool HasAppliedSmash() const { return mSmashApplied; }
	/** 取当前重击动画相对原命中帧的进度，供前线落点预警使用。 */
	float SmashChargeProgress() const;
	bool HasReleasedImp() const { return mThrowReleased; }
	int GetActionTargetRow() const { return mTargetRow; }
	int GetActionTargetColumn() const { return mTargetColumn; }
	int GetActionTargetZombieID() const { return mTargetZombieID; }
	float GetThrowDistance() const { return mThrowDistance; }
	/** 主线程从两套 reanim 读取左投时的实际脱手横距（像素），不创建实体、不推进动画。 */
	static float GetForecastImpReleaseOffsetX(ZombieType type);
	WeaponVariant GetWeaponVariant() const { return mWeaponVariant; }
	int GetDamageStage() const;
	/** 返回当前伤势阶段实际应使用的头部贴图键，供表现重建与测试取证共用。 */
	const std::string& GetCurrentHeadTextureKey() const;
	const std::string& GetCurrentBodyTextureKey() const;
	const std::string& GetCurrentOuterArmTextureKey() const;
	const std::string& GetCurrentFootTextureKey() const;
	/** 返回投掷时间线上内嵌小鬼身体原点的实际渲染世界坐标。 */
	Vector GetHeldImpBodyRenderAnchor() const {
		return GetRenderedTrackWorldPosition("Zombie_imp_body1");
	}

protected:
	bool AttackIZombieBrain(float scaledTime) override;
	void SetupZombie() override;
	void RegisterFrameEvents() override;
	void ZombieMove(float scaledDelta, Transform* transform) override;
	void PlayWalkAnimation(float blendTime) override;
	float GetAbilityAnimSpeedMultiplier() const override;
	/** 巨人砸击接入鼓舞攻击层；与品种步频分别处理黄色冰道，不加速投掷。 */
	bool UsesDrumAttackSpeed() const override { return mPhase == Phase::SMASHING; }
	void OnMindControlled() override;
	/** 通用头部恢复必须保留巨人伤势与红眼变体的专属材质。 */
	void RestoreHeadImageAfterGarlic() override;
	void SaveExtraData(nlohmann::json& j) const override;
	void LoadExtraData(const nlohmann::json& j) override;
	/** 按伤势阶段选择头部材质；同时间线换色变体只需覆写此入口。 */
	virtual const std::string& GetHeadTextureKey(int damageStage) const;
	/** 按生命比例恢复身体、手臂、脚和头部的两档受伤换图。 */
	void ApplyDamagePresentation() const;
	/** 复用砸击时间轴的工坊变体可更换武器、取消背负并在原命中帧结算不同攻击。 */
	virtual bool CarriesImpAtBirth() const { return true; }
	virtual void ApplyWeaponPresentation() const;
	virtual void SmashPlants(int row, int column);
	/** 复用击中后的动画进度驱动喷火收束，读取原事件所在帧，不添加新事件。 */
	float SmashRecoveryProgress() const;

private:
	/** 从行走态进入一次砸击，并冻结本次植物格或敌对僵尸目标。 */
	void BeginSmash(int row, int column, int zombieID);
	/** 主人指定的第 93 帧回调：逐层结算目标格植物的锤击反应或重击敌对僵尸。 */
	void ApplySmashImpact();
	/** 半血且仍在原版投掷半场外侧时开始唯一一次投掷。 */
	void TryBeginThrow();
	/** 主人确认的第 131 帧回调：生成小鬼、对齐脱手锚点并继承阵营与剩余减速。 */
	void ReleaseImp();
	/** 原子清理移动抑制动作；死亡入口可保留随后接管的死亡轨。 */
	void AbortAction(bool playWalkingTrack);
	/** 按唯一权威 mHasImp 同步巨人本体内嵌的小鬼与白绳轨道。 */
	void ApplyHeldImpPresentation() const;
	void PlayWalking(float blendTime = 0.0f);

	Phase mPhase = Phase::WALKING;
	bool mHasImp = true;
	bool mSmashApplied = false;
	bool mThrowReleased = false;
	bool mDeathSoundPlayed = false;
	int mTargetRow = -1;
	int mTargetColumn = -1;
	int mTargetZombieID = NULL_ZOMBIE_ID;
	float mThrowDistance = 0.0f;
	float mAnimSpeedMultiplier = 0.5f; // 每只巨人出生时独立抽取并随关卡存档的整体动画倍率
	WeaponVariant mWeaponVariant = WeaponVariant::TELEPHONE_POLE;
};
