#include "Game/Zombie/WeatherJammerRules.h"
#include "Game/Zombie/FogFerryZombie.h"
#include "Game/Plant/MendingCotton.h"
#include "Game/Plant/RainBamboo.h"
#include "Game/Zombie/FloodMortarZombie.h"
#include "Game/Zombie/PressureShooterZombie.h"
#include "Game/Zombie/HeavyDiverZombie.h"
#include "Game/Zombie/SalvageZombie.h"
#include "Game/Zombie/SludgeZombie.h"
#include "Game/Zombie/LotusParasolZombie.h"
#include "Board.h"
#include "BoardPresentation.h"
#include "Game/AdventureProgression.h"
#include "Game/AI/PlantDefenseMonteCarlo.h"
#include "Game/AI/ColdStorageStrategy.h"
#include "Game/AI/ColdStoragePolicy.h"
#include "Game/AI/ColdStoragePlanner.h"
#include "ColdStorageDeploymentRules.h"
#include "Game/AutoTest/TestDriver.h"
#include "Profiler.h"
#include <chrono>
#include <bit>
#include "Game/CardSlotManager.h"
#include "Game/Card.h"
#include "Game/PlantCardRechargeRules.h"
#include "Game/LawnMower.h"
#include "Game/Plant/GameDataManager.h"
#include "Game/Plant/Plant.h"
#include "Game/Plant/CobCannon.h"
#include "Game/Plant/PlantFootprint.h"
#include "Game/Zombie/Zombie.h"
#include "Game/Bullet/Bullet.h"
#include "Game/Zombie/DancerRules.h"
#include "Game/Zombie/ZombieBirthVitalsRules.h"
#include "Game/Zombie/DancerZombie.h"
#include "Game/Zombie/BackupDancerZombie.h"
#include "Game/Zombie/JackInTheBoxZombie.h"
#include "Game/Zombie/EliteJackInTheBoxZombie.h"
#include "Game/Zombie/HealerZombie.h"
#include "Game/Zombie/BalloonZombie.h"
#include "Game/Zombie/DiggerZombie.h"
#include "Game/Zombie/LadderZombie.h"
#include "Game/Zombie/IceWorkerZombie.h"
#include "Game/AI/ColdStorageTrialPersistence.h"
#include "Game/Zombie/BoilerZombie.h"
#include "Game/Zombie/ColdChainGuardZombie.h"
#include "Game/Zombie/PressureGuardZombie.h"
#include "Game/Zombie/CatapultZombie.h"
#include "Game/Zombie/ColdChainGuardRules.h"
#include "Game/Zombie/DisasterEngineerZombie.h"
#include "Game/Zombie/DisasterEngineerRules.h"
#include "Game/Plant/ThunderFlower.h"
#include "Game/Plant/ThunderFlowerRules.h"
#include "Game/Plant/EchoWaveRules.h"
#include "Game/Plant/UmbrellaLeaf.h"
#include "Game/Plant/MagnetShroom.h"
#include "Game/Plant/Blover.h"
#include "Game/Zombie/CrystalDrummerZombie.h"
#include "Game/Zombie/CrystalDrummerRules.h"
#include "Game/Zombie/AdaptiveHelmetZombie.h"
#include "Game/Zombie/AdaptiveHelmetRules.h"
#include "Game/Zombie/ThermalSniperZombie.h"
#include "Game/Zombie/ThermalSniperRules.h"
#include "Game/Zombie/PolarClockmakerZombie.h"
#include "Game/Zombie/PolarClockRules.h"
#include "Game/Zombie/AuroraPriestZombie.h"
#include "Game/Zombie/AuroraPriestRules.h"
#include "Game/Plant/BoundaryFlower.h"
#include "Game/Plant/BoundaryFlowerRules.h"
#include "Game/Plant/IceStorageNut.h"
#include "Game/Plant/ColdPineapple.h"
#include "Game/Plant/EliteScaredyShroom.h"
#include "Game/Plant/IceMirrorGrass.h"
#include "Game/Plant/DoomShroom.h"
#include "Game/Plant/CherryBomb.h"
#include "Game/Plant/Jalapeno.h"
#include "Game/Plant/CoffeeBean.h"
#include "Game/Zombie/GargantuarZombie.h"
#include "Game/Zombie/ZamboniZombie.h"
#include "Game/Zombie/GildedZamboniZombie.h"
#include "Game/Zombie/WeatherJammerZombie.h"
#include "Game/Zombie/HijackerZombie.h"
#include "Game/Crater.h"
#include "Game/Zombie/InsulatorZombie.h"
#include "Game/Plant/Plantern.h"
#include "Game/Zombie/ReinforcedDoorZombie.h"
#include "Game/Bullet/Bullet.h"
#include "Game/Plant/IceMint.h"
#include "Game/Plant/Squash.h"
#include "Game/Plant/DawnLotus.h"
#include "Game/Plant/PlantUpgradeRules.h"
#include "GameApp.h"
#include "DeltaTime.h"
#include "ColdStorageSkillRules.h"
#include "ResourceKeys.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <limits>

namespace {
	constexpr float kPlanningMaxAge = 3.0f; // 后台快照允许的最大游戏时差，秒；超时必须重采
    constexpr double kPlanningWallBudgetMs = 600; // 1倍速下实时搜索的墙钟预算，毫秒；倍速时同比缩短
	constexpr double kPlanningRecoveryBudgetMs = 1800; // 空场限时等待后的计算上限，按1倍速毫秒计，给3秒过期门禁留余量
	constexpr float kEarlyStationCatapultSeconds = 180; // 11-3至11-5普通投篮增援最早开放时间，本局游戏秒；另需满足配置的解锁波次
	constexpr float kPlanningSurvivingFraction = .75f; // 原部队剩余有效生命低于快照此比例时重采，避免沿用已被炸掉的护卫
	constexpr int kStallWaitDecisions = 3; // 最终复查前至少连续采用的空行动决策次数，不含失败或过期结果
	/** 只统计主线程入口时间；后台耗时由任务自己计时，不能跨线程调用 Profiler。 */
	struct PlanningTimer {
		double& maximum;
		std::chrono::steady_clock::time_point begin = std::chrono::steady_clock::now();
		~PlanningTimer() {
			maximum = std::max(maximum,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-begin).count());
		}
	};
	constexpr std::array<int, 9> kOpeningIce{350, 400, 450, 500, 550, 780, 900, 1020, 1200}; // 各关难度1初始敌方冰块；后段平滑增加，避免10-6库存突增
	constexpr int kSurvivalOpeningIce = 150; // 冷藏站无尽第一轮敌方库存，冰块，不再叠乘菜单难度
	constexpr double kSurvivalIceGrowth = 0.08; // 每轮开局库存线性增加首轮库存的8%，独立于普通无尽点数预算
	constexpr float kOpeningPreparationSeconds = 150.0f; // 选择准备支援后的首轮布阵时间，游戏秒；补给照常推进
	constexpr float kSupplySeconds = 30.0f; // 固定敌方补给间隔，游戏秒
	constexpr int kSupplyIce = 20; // 每次补给冰块，不随难度再放大，给库存消耗留出空间
	constexpr int kLargeOrderSun = 225; // 大额购冰的阳光价格，同时供双方资产预测折算
	constexpr int kLargeOrderIce = 100; // 大额购冰的实际到货量
	constexpr int kSmallOrderSun = 100, kSmallOrderIce = 40; // 小额购冰的阳光价格和实际到货量
	constexpr float kLargeOrderDelay = 10, kSmallOrderDelay = 5; // 商店订单从付款到到货的游戏秒
	constexpr int kMaxIce = 1000000; // 存档与长期对局资源安全上限，避免整数溢出
	constexpr int kHugeWaveIceThreshold = 75; // 单波实际付费达到此冰量时显示原版大波提示
	constexpr float kDeploySpacing = 0.65f; // 同一队伍逐只入场间隔，游戏秒
	constexpr float kDecisionSeconds = 12.0f; // 常规指挥决策间隔，游戏秒
	constexpr float kOpeningDecisionSeconds = 18.0f; // 前两分钟两波之间留出经济恢复时间，游戏秒
	constexpr float kDevelopingDecisionSeconds = 15.0f; // 两至四分钟的过渡出兵间隔，游戏秒
	constexpr int kForecastSamples = 8; // 每候选短时压力推演的采样次数
	constexpr float kForecastHorizon = 20.0f; // 防线火力与候选生存推演时域，游戏秒
	constexpr float kEconomyHorizon = 60.0f; // 经济评估时域，游戏秒；覆盖新工人首次满产
	constexpr float kInvestmentMargin = 8.0f; // 预计净收入超过此冰量才追加经济投资
	constexpr float kWorkerEntryDelay = 6.0f; // 护卫先入场后制冰工跟进的最小间隔，游戏秒
	constexpr float kWorkerLateEntryDelay = 12.0f; // 经营组合可选的较晚跟进间隔，游戏秒
	constexpr float kEscortForecastStep = 0.5f; // 护卫位置与承伤预测步长，游戏秒
	constexpr float kForecastContactDistance = 55.0f; // 接近可啃食植物时的预测停步距离，像素
	constexpr float kWorkerForecastSpeed = 20.0f; // 新工人的保守水平移速估计，像素/游戏秒
	constexpr float kEconomySplashReach = 100.0f; // 含碰撞箱的溅射接近窗口，像素；不把整路都当成命中
	constexpr float kUnusedBlastRisk = 0.22f; // 未提交炸弹的基础投资折损权重，不等同于确定命中
	constexpr float kCrowdedBlastRisk = 0.10f; // 爆区每多一个可同时命中的敌人，增加的风险权重
	constexpr float kMaximumBlastRisk = 0.80f; // 仅卡槽可用时的最高折损，已提交爆炸另按实际范围截断
	constexpr float kHabitDecay = 0.97f; // 每次正式落种衰减旧画像，防止长期偏好锁死
	constexpr float kReserveFraction = 0.12f; // 常规储备占初始库存比例，总攻可动用一半
	constexpr float kRapidDecisionSeconds = 9.0f; // 抢攻时的重评间隔，游戏秒，仍遵循付费队列与按波解锁
	constexpr float kAssaultCooldownSeconds = 48.0f; // 两次总攻之间的最短重组时间，秒
	constexpr float kMaxObserveSeconds = 24.0f; // 场上兵力充足时最多连续观望的游戏秒
	constexpr float kExhaustionGraceSeconds = 180.0f; // 开战后最早允许失去作战能力判负的游戏秒
	constexpr float kExhaustionIdleSeconds = 90.0f; // 无击杀且经营不盈利的滚动窗口，游戏秒
	constexpr float kStallProbeSeconds = 90.0f; // 长空场诊断捕获与计时饱和门槛，游戏秒；不再授予强制采购权
	constexpr size_t kMaxIncomeWindowRecords = 4096; // 读档收支记录上限，高于满场工人在窗口内的合法事务数量
	constexpr float kResponseLookaheadSeconds = 18.0f; // 判断炸弹即将恢复的观察窗，秒
	constexpr float kAssaultOpportunityThreshold = 2.4f; // 已有前锋可利用的突破评分下限
	constexpr float kSupportHealthRequired = 1200.0f; // 派治疗或钟匠前，同路有效前锋的最低生命
	constexpr int kNormalEarlyBudget = 72; // 前五关每波常规冰块预算上限，可容纳进攻队伍与跟进工人
	constexpr int kNormalLateBudget = 96; // 后四关每波常规冰块预算上限
	constexpr float kRandomWeatherInterval = 45.0f; // 随机设备尝试间隔，游戏秒；每次最多操作一台
	constexpr int kRandomWeatherReserve = 96; // 操作设备后至少保留的出兵冰块，避免天气耗尽库存
	constexpr int kAssaultEarlyBudget = 192; // 前五关一次集中进攻冰块预算上限，不是额外收入
	constexpr int kAssaultLateBudget = 256; // 后四关一次集中进攻冰块预算上限
	constexpr float kCollateralScorePerIce = 0.4f; // 邻路额外损失每冰折算的出兵评分，可被突破价值抵消
	constexpr float kEscortIncomeShare = 0.5f; // 工人预期收入分配给护卫的保护价值权重
	constexpr float kStagingRecheck = 3.0f; // 暂缓后续梯队后重新看战况的间隔，游戏秒
	constexpr int kGargantuarUnlockWave = 20; // 冷藏站 AI 普通巨人首次可购买波次，留出前期发育空间
	constexpr int kRedeyeUnlockWave = 30; // 冷藏站 AI 红眼首次可购买波次，普通关卡沿用 gamedata.json
	constexpr float kBlastStakeMinimum = 24.0f; // 爆炸牌可用时仍允许投入的小队风险额度，冰块
	constexpr float kBlastStakeMaximum = 40.0f; // 库存充裕时单个爆区的常规最高投资损失，冰块
	constexpr float kBlastStakeFraction = 0.06f; // 库存折算为可承受爆区风险的比例
	constexpr float kBlastScorePerIce = 0.15f; // 候选新增爆炸损失折算的评分惩罚
	constexpr float kAshForecastDamage = 1800.0f; // 樱桃/辣椒/毁灭菇正式灰烬伤害的预测值
	constexpr float kBreachFrontHealth = 2000.0f; // 当前最前格达到此耐久时，快速跟进需等待破障前锋

	/** 新波付款后提示一次；只计本批实际支出，旧在途队伍重排不重复提示。 */
	void ShowPaidWavePrompt(BoardPresentation* presentation, int spent)
	{
		if (presentation && spent >= kHugeWaveIceThreshold) {
			// 沿用原版提示时长；场景保留每条提示的独立生命周期，连续大波不覆盖旧提示。
			presentation->ShowPrompt(ResourceKeys::Textures::IMAGE_HUGE_WAVE_APPROACHING,
				0.4f, 4.0f, 0.3f);
			AudioSystem::PlaySound(ResourceKeys::Sounds::SOUND_HUGEWAVE, 0.7f);
		}
	}

	/** 统一计划与预算采用的决策间隔，避免两处调整后预算速度失配。 */
	float DecisionInterval(float elapsed, bool rapid = false)
	{
		if (rapid && elapsed >= 80.0f) return kRapidDecisionSeconds;
		return elapsed < 120 ? kOpeningDecisionSeconds
			: elapsed < 240 ? kDevelopingDecisionSeconds : kDecisionSeconds;
	}

	/** 预测和正式击杀共用返冰舍入规则；预测收入不直接计入库存。 */
	int PlantKillIce(int plantCost, int difficulty)
	{
		return plantCost * (difficulty + 2) / 4;
	}

	/** 紫卡炮台的建造卡不是一次性爆炸牌；其已部署技能从战场快照读取。 */
	bool IsInstantBlast(PlantType type)
	{
		return type == PlantType::PLANT_CHERRYBOMB || type == PlantType::PLANT_JALAPENO
			|| type == PlantType::PLANT_DOOMSHROOM;
	}

	/** 同一植物可同时具有多项战略标签，画像记录实际使用而非选卡次数。 */
	std::array<float, 4> PlantStrategy(PlantType type)
	{
		const auto& p = GameDataManager::GetInstance().GetPlantSimulationProfile(type);
		const bool explosive = type == PlantType::PLANT_CHERRYBOMB || type == PlantType::PLANT_DOOMSHROOM
			|| type == PlantType::PLANT_JALAPENO || type == PlantType::PLANT_COBCANNON;
		return {p.sunPerSecond > 0 ? 1.0f : 0.0f, explosive ? 1.0f : 0.0f,
			p.slowApplicationsPerSecond + p.frozenApplicationsPerSecond > 0 ? 1.0f : 0.0f,
			p.baseHealth >= 2000 || type == PlantType::PLANT_PUMPKINSHELL ? 1.0f : 0.0f};
	}

	/** 已种下的爆炸只威胁其当前范围；卡槽威胁记录实际可用格位与最早就绪时间。 */
	struct EconomyBlast {
		PlantType type;
		int row;
		float x;
		float ready;
		bool committed;
		float radius = 0.0f;
		int rowRadius = 0;
		float damage = kAshForecastDamage;
	};

	/** 炮弹可在整个可见场景选点；格中心之外的两侧边缘也必须参与同一装填的择点。 */
	std::vector<std::pair<int,float>> CobForecastAimPoints(const PlantDefenseMonteCarlo::Snapshot& snapshot)
	{
		std::vector<std::pair<int,float>> points;
		for(const auto& cell:snapshot.cells) points.emplace_back(cell.row,cell.x);
		if(snapshot.cells.empty()) return points;
		float left=snapshot.sceneWidth,right=0;
		for(const auto& cell:snapshot.cells) {left=std::min(left,cell.x);right=std::max(right,cell.x);}
		const float step=snapshot.columns>1 ? (right-left)/(snapshot.columns-1) : snapshot.sceneWidth;
		if(step<=0) return points;
		for(int row=0;row<snapshot.rows;++row) {
			for(float x=0;x<left;x+=step) points.emplace_back(row,x);
			for(float x=right+step;x<snapshot.sceneWidth;x+=step) points.emplace_back(row,x);
			if(right<snapshot.sceneWidth) points.emplace_back(row,snapshot.sceneWidth);
		}
		return points;
	}

	/** 返回对应结算几何在目标行的水平半径；负值表示该行不会命中。 */
	float EconomyBlastReach(const EconomyBlast& blast, int row, float targetDeltaY)
	{
		const int rows = std::abs(blast.row - row);
		if (blast.type == PlantType::PLANT_COBCANNON) return rows <= blast.rowRadius ? blast.radius : -1.0f;
		if (blast.type == PlantType::PLANT_JALAPENO) return rows == 0 ? 10000.0f : -1.0f;
		if (blast.type == PlantType::PLANT_CHERRYBOMB) return rows <= 1 ? 130.0f : -1.0f;
		if (blast.type == PlantType::PLANT_SQUASH) return rows == 0 ? 50.0f : -1.0f;
		// 使用实际出生行 Y 与植物爆心之差，保留地图的僵尸锚点偏移，不能只用“行差 × 100”。
		const float dy = std::max({0.0f,targetDeltaY-65.0f,-targetDeltaY-35.0f});
		return dy <= 250.0f ? 25.0f + std::sqrt(250.0f * 250.0f - dy * dy) : -1.0f;
	}

	struct AssaultProfile { float health; float speed; bool bypass; bool support; bool splash; float smashSeconds = 0.0f; };
	/** 只供经营预测的运动状态；出生前、定身和啃食期间不前进。 */
	struct EconomyMover {
		float x = 0.0f, speed = 0.0f, health = 0.0f;
		float spawnAt = 0.0f, stopped = 0.0f, slow = 0.0f, eating = 0.0f;
		float stopX = 0.0f, futureSlowFactor = 1.0f;
		float slowFactor = 0.3f; // 未生成普通单位按动画 0.6 × 位移时间 0.5 估计；已有实体读取品种接口
	};

	/** 将现有控制按剩余时间积分；新护卫进场后才受到防线持续减速。 */
	float EconomyPosition(const EconomyMover& mover, float time)
	{
		const float pause = mover.stopped + mover.eating;
		const float active = std::max(0.0f, time - mover.spawnAt - pause);
		const float slowed = std::clamp(mover.slow - pause, 0.0f, active);
		const float distance = mover.speed * (active - slowed * (1.0f - mover.slowFactor));
		const float outside = std::max(0.0f, mover.x - SCENE_WIDTH);
		// 已有减速与后续持续减速取较慢者，不能重复叠乘同一种减速。
		const float futureDistance = std::min(mover.speed * active, outside)
			+ std::max(0.0f, mover.speed * active - outside) * mover.futureSlowFactor;
		return std::max(mover.stopX, mover.x - std::min(distance, futureDistance));
	}

	struct EconomySurvival {
		float life = 0.0f, cover = 0.0f;
		std::array<float, static_cast<int>(kEconomyHorizon / kEscortForecastStep) + 1> positions{};
		float PositionAt(float time) const {
			return positions[std::clamp(static_cast<int>(time / kEscortForecastStep), 0, static_cast<int>(positions.size()) - 1)];
		}
	};

	/** 在决策时域内逐段消耗实际位于工人前方的护卫；追过、死亡或尚未出生均不挡伤害。 */
	EconomySurvival ForecastEconomySurvival(const EconomyMover& worker, std::vector<EconomyMover> guards,
		float directFire, float adjacentFire, float splashFire, float slowDuty, float splashSlowDuty, float slowDuration)
	{
		float health = worker.health;
		float workerX = worker.x, futureSlowUntil = 0.0f, futureSlowDuty = 0.0f;
		EconomySurvival result;
		result.positions.fill(worker.x);
		for (float time = 0.0f; time < kEconomyHorizon; time += kEscortForecastStep) {
			const float dt = std::min(kEscortForecastStep, kEconomyHorizon - time);
			const float sample = time + dt * 0.5f;
			if (sample >= worker.spawnAt + worker.stopped + worker.eating) {
				const float currentSlow = sample < worker.spawnAt + worker.slow ? worker.slowFactor : 1.0f;
				const float futureSlow = sample < futureSlowUntil ? 1.0f - (1.0f - worker.slowFactor) * futureSlowDuty : 1.0f;
				workerX = std::max(worker.stopX, workerX - worker.speed * std::min(currentSlow, futureSlow) * dt);
			}
			result.positions[static_cast<int>((time + dt) / kEscortForecastStep)] = workerX;
			const bool present = time + dt > worker.spawnAt;
			EconomyMover* front = nullptr;
			float frontPosition = present ? workerX : std::numeric_limits<float>::max();
			for (auto& guard : guards) {
				if (guard.health <= 0.0f || sample < guard.spawnAt) continue;
				const float x = EconomyPosition(guard, sample);
				if (x < frontPosition) { front = &guard; frontPosition = x; }
			}
			float protectedTime = 0.0f;
			if (front && frontPosition <= SCENE_WIDTH) {
				protectedTime = directFire > 0.0f ? std::min(dt, front->health / directFire) : dt;
				front->health = std::max(0.0f, front->health - directFire * dt);
			}
			else if (front) protectedTime = dt;
			if (!present) continue; // 等工人期间，前排仍会承伤；未出生工人不生产。
			const float aliveStep = std::min(dt, time + dt - worker.spawnAt);
			float damage = 0.0f;
			if (workerX <= SCENE_WIDTH) {
				// 冰西瓜溅到后排时，工人也会被减速；不能假定它始终全速冲过同样变慢的巨人。
				const bool splashed = front && workerX - frontPosition < kEconomySplashReach;
				const float appliedSlow = front ? (splashed ? splashSlowDuty : 0.0f) : slowDuty;
				if (appliedSlow > 0.0f) {
					futureSlowUntil = sample + slowDuration;
					futureSlowDuty = std::clamp(appliedSlow, 0.0f, 1.0f);
				}
				const float leak = front ? splashFire / 3.0f
					* std::clamp(1.0f - (workerX - frontPosition) / kEconomySplashReach, 0.0f, 1.0f) : 0.0f;
				damage = adjacentFire * aliveStep + leak * protectedTime
					+ directFire * std::max(0.0f, aliveStep - protectedTime);
			}
			const float fraction = damage > health && damage > 0.0f ? health / damage : 1.0f;
			result.life += aliveStep * fraction;
			result.cover += std::min(aliveStep, protectedTime) * fraction;
			health -= damage;
			if (health <= 0.0f) break;
		}
		return result;
	}

	/** 目标自有的防具与化灰特性在此投影，纯数值推演不辨认僵尸枚举。 */
	void ProjectShieldRules(ColdStorageSearch::Unit& unit, ZombieType type)
	{
		using Z=ZombieType;
		unit.ashBodyThreshold = type!=Z::ZOMBIE_PRESSURE_GUARD && type!=Z::ZOMBIE_COLD_CHAIN_GUARD
			&& type!=Z::ZOMBIE_CRYSTAL_HORN_MINER && type!=Z::ZOMBIE_ICE_STATUE_EXECUTIONER
			&& type!=Z::ZOMBIE_BALLOON && type!=Z::ZOMBIE_ROOF_MARSHAL;
		if (type != ZombieType::ZOMBIE_REINFORCED_DOOR) return;
		unit.shieldedHitCap = ReinforcedDoorZombie::ShieldedHitCap;
		unit.shieldedAshCap = ReinforcedDoorZombie::ShieldedAshCap;
		unit.fumeMultiplier = ReinforcedDoorZombie::FumeMultiplier;
		unit.blocksShieldBypass = unit.blocksFumePiercing = true;
	}

    /** 新购和活体共用水岸能力画像，私有余时只在主线程读取。 */
    void ProjectWatersideUnit(ColdStorageSearch::Unit& unit,ZombieType type,const Zombie* live=nullptr) {
        if(type==ZombieType::ZOMBIE_HEAVY_DIVER) {
            auto& d=unit.diver;d.present=true;d.damage=live ? live->mAttackDamage : unit.biteDps;
            unit.biteDps=d.damage/HeavyDiverRules::SmashCycle;
            if(const auto* diver=dynamic_cast<const HeavyDiverZombie*>(live)) {
                d.inWater=diver->IsInPool();d.breathing=diver->IsBreathing();d.airRemaining=diver->GetAirRemaining();
                d.smashRemaining=diver->GetSmashRemaining();d.eatingTargetID=diver->IsEating() ? diver->GetEatingPlantID() : 0;
            }
        }
        if(type==ZombieType::ZOMBIE_SALVAGE) {
            unit.salvage.present=true;unit.magneticLayer=3;
            if(const auto* salvage=dynamic_cast<const SalvageZombie*>(live)) {
                unit.salvage.hasHook=salvage->HasHook();unit.salvage.targetID=salvage->GetSalvageTargetID();
                unit.salvage.windup=salvage->GetSalvageWindup();unit.salvage.cooldown=salvage->GetSalvageCooldown();
                if(!unit.salvage.hasHook) unit.magneticLayer=0;
            }
        }
        if(type==ZombieType::ZOMBIE_SLUDGE) {
            unit.sludge.present=true;
            unit.sludge.muzzleOffset=unit.body.blastAnchorOffset-35; // 新生普通躯干喷口近似；活体读取最终轨道锚点
            if(const auto* sludge=dynamic_cast<const SludgeZombie*>(live)) {
                unit.sludge.targetID=sludge->GetSludgeTargetID();unit.sludge.windup=sludge->GetWindup();unit.sludge.reload=sludge->GetReload();
                unit.sludge.muzzleOffset=sludge->GetMuzzlePosition().x-unit.body.x;
            }
        }
        if(type==ZombieType::ZOMBIE_LOTUS_PARASOL) {
            unit.parasol=true;unit.parasolHealth=LotusParasolRules::Durability;
            if(const auto* parasol=dynamic_cast<const LotusParasolZombie*>(live)) unit.parasolHealth=parasol->GetParasolHealth();
        }
    }

	/** 当前和未来植物共用正式弹丸伤害；防具上限按每击结算，不能直接截断持续 DPS。 */
	void ProjectPlantAttack(ColdStorageSearch::Plant& plant, PlantType type)
	{
		plant.ladderTarget=type==PlantType::PLANT_WALLNUT || type==PlantType::PLANT_TALLNUT
			|| type==PlantType::PLANT_PUMPKINSHELL || type==PlantType::PLANT_ICESTORAGENUT;
		using P = PlantType;
        plant.foundationKind=IsLilyPadPlantType(type) ? 1 : type==P::PLANT_FLOWERPOT || type==P::PLANT_LIGHTNINGRODPOT ? 2 : 0;
        plant.salvageable=plant.foundationKind!=0;
        plant.aquatic=IsLilyPadPlantType(type) || type==P::PLANT_TANGLEKELP || type==P::PLANT_SEASHROOM || type==P::PLANT_ANCHORLOTUS;
        plant.amphibious=IsAmphibiousPlantType(type);
        plant.supportHazard=type!=P::PLANT_INSTANT_COFFEE;
        plant.diverResisted=type==P::PLANT_PEASHOOTER || type==P::PLANT_SNOWPEA || type==P::PLANT_REPEATER
            || type==P::PLANT_THREEPEATER || type==P::PLANT_SPLITPEA || type==P::PLANT_LEFTPEATER || type==P::PLANT_GATLINGPEA
            || type==P::PLANT_PUFFSHROOM || type==P::PLANT_SCAREDYSHROOM || type==P::PLANT_ELITE_SCAREDYSHROOM
            || type==P::PLANT_SEASHROOM || type==P::PLANT_TOXICPEASHOOTER || type==P::PLANT_CACTUS;
        plant.parasolInterceptable=type==P::PLANT_CABBAGEPULT || type==P::PLANT_KERNELPULT || type==P::PLANT_MELONPULT
            || type==P::PLANT_WINTERMELON || type==P::PLANT_MELTSNOWPULT || type==P::PLANT_LOTUSPULT;
		plant.catapultTargetable=CatapultZombie::CanLobAtPlantType(type);
		plant.catapultCrushable=CatapultZombie::CanCrushPlantType(type,false);
		plant.airborneDefenseRadius=type==P::PLANT_UMBRELLA ? UmbrellaLeaf::ProtectionCells : -1;
		plant.damageOrigin = PlantDamageOrigin::FromPlant(type);
		plant.eliteQuota = type == P::PLANT_ELITE_SCAREDYSHROOM;
        plant.pumpkin=type==P::PLANT_PUMPKINSHELL;
        const auto& profile=GameDataManager::GetInstance().GetPlantSimulationProfile(type);
        if(type==P::PLANT_TOXICPEASHOOTER) {
            // 沿用当前等效DPS画像，以同节奏普通豌豆反推直击份额；余下毒素不受潜水减伤。
            const float direct=GameDataManager::GetInstance().GetPlantSimulationProfile(P::PLANT_PEASHOOTER).attackDps
                *Bullet::GetBaseDamage(BulletType::BULLET_TOXICPEA)/Bullet::GetBaseDamage(BulletType::BULLET_PEA);
            plant.diverDirectFraction=std::clamp(direct/std::max(.001f,profile.attackDps),0.0f,1.0f);
        }
        plant.targetValue=std::max(0,GameDataManager::GetInstance().GetPlantSunCost(type))
            +(profile.sunPerSecond>0 ? JackBoxRules::ProducerValue : 0);
        plant.magnetRecharge=profile.magneticPulseCooldown;
        plant.magnetRadius=profile.magneticSearchRadiusInCells*CELL_COLLIDER_SIZE_X;
        plant.magnetEatingRadius=profile.magneticEatingSearchRadiusInCells*CELL_COLLIDER_SIZE_X;
        plant.magnetRows=profile.magneticSearchRowRadius; plant.magnetRowPenalty=CELL_COLLIDER_SIZE_X;
        plant.magneticPulseRadius=profile.magneticPulseRadius; plant.magneticPulseParalysis=profile.magneticPulseParalysisDuration;
        plant.targetsAir=type==P::PLANT_CACTUS || type==P::PLANT_PRISMFLOWER;
        if(type==P::PLANT_MAGNETSHROOM) {
            plant.magnetRecharge=MagnetShroom::ForecastRecharge;
            plant.magnetRadius=MagnetShroom::ForecastRadiusCells*CELL_COLLIDER_SIZE_X;
            plant.magnetEatingRadius=MagnetShroom::ForecastEatingRadiusCells*CELL_COLLIDER_SIZE_X;
            plant.magnetRows=MagnetShroom::ForecastRowRadius;
        }
		plant.vehicleCrushable=ZamboniZombie::CanCrushPlantType(type,false);
		plant.cotton = type == P::PLANT_MENDINGCOTTON;
        plant.rainBamboo=type==P::PLANT_RAINBAMBOO;
		plant.thunder = type == P::PLANT_THUNDERFLOWER;
		if (plant.thunder) {
			plant.hitDamage = ThunderFlowerRules::Damage; plant.stopDuty = 0;
			plant.thunderAttack = {};
		}
		plant.melon = type == P::PLANT_MELONPULT || type == P::PLANT_WINTERMELON;
		if (plant.melon)
			plant.hitDamage = static_cast<float>(Bullet::GetBaseDamage(type == P::PLANT_MELONPULT ? BulletType::BULLET_MELON : BulletType::BULLET_WINTERMELON));
		else if (type == P::PLANT_CABBAGEPULT) {
			plant.bypassShield = true;
			plant.hitDamage = static_cast<float>(Bullet::GetBaseDamage(BulletType::BULLET_CABBAGE));
		} else if (type == P::PLANT_KERNELPULT) {
			plant.bypassShield = true;
			plant.hitDamage = 25; // 玉米/黄油混合的等效单击；保持现有连续 DPS 近似
		}
		plant.fume = type == P::PLANT_FUMESHROOM || type == P::PLANT_GLOOMSHROOM || type == P::PLANT_ICEFUMESHROOM;
		if (type == P::PLANT_ICEFUMESHROOM) plant.hitDamage = 10; // 寒冰大喷每次喷射的实际基础伤害
		plant.echo = type == P::PLANT_ECHOSHROOM;
		if (plant.echo) plant.hitDamage = EchoWaveRules::Damage;
	}

	/** 携梯与卸梯运动均从实际轨道采样；精英只投影已经兑现的无限搭梯能力。 */
	void ProjectLadder(ColdStorageSearch::Unit& unit,ZombieType type,const LadderZombie* live=nullptr)
	{
		if(type!=ZombieType::ZOMBIE_LADDER && type!=ZombieType::ZOMBIE_ELITE_LADDER) return;
		if(live) {
			unit.ladder=live->GetLadderForecast();
			unit.ladder.normalSpeed/=(unit.inspiration.empty() ? 1 : live->GetDrumSpeedAmplifier()*live->GetDrumMoveMultiplier());
			unit.ladder.carryingSpeed/=(unit.inspiration.empty() ? 1 : live->GetDrumSpeedAmplifier()*live->GetDrumMoveMultiplier());
		} else {
			unit.ladder.present=true;
			unit.ladder.carryingSpeed=unit.body.speed;
			unit.ladder.placementSeconds=LadderZombie::GetForecastPlacementSeconds();
			unit.ladder.normalSpeed=GameDataManager::GetInstance().GetZombieMoveSpeeds(type,
				LadderZombie::GetUnloadedMovementProfile()).lowerQuartile;
		}
		if(!live) unit.ladder.stopHealth=unit.temporalStopHealth;
	}

	/** 新购/活体/在途车共用正式弹药和资源片段；射击读冻结落点，后台不借用 Animator。 */
	void ProjectCatapult(ColdStorageSearch::Unit& unit,ZombieType type,float gridLeft,float cellWidth,const CatapultZombie* live=nullptr)
	{
		auto& attack=unit.catapult; attack.present=true;
		const auto timing=CatapultZombie::GetForecastShotTiming();
		attack.release=timing.first; attack.duration=timing.second;
		attack.damage=Bullet::GetBaseDamage(BulletType::BULLET_BASKETBALL);
		attack.ammunition=live ? live->GetBasketballCount() : CatapultRules::kInitialBasketballs;
		attack.animationBase=live ? live->GetForecastAnimationBase() : 1;
		if(!live) {
			unit.body.blastAnchorOffset=-(GameDataManager::GetInstance().GetZombieOffset(type).x
				+CatapultZombie::GetForecastColliderCenterFromVisualX());
			// 通用出生 X 是车身原点；数值战斗使用碰撞中心，必须连同宽度一起换算。
			unit.body.x-=unit.body.blastAnchorOffset;
			unit.body.boundsWidth=CatapultRules::kColliderWidth;
			unit.body.boundsOffset=-CatapultRules::kColliderWidth*.5f;
			return;
		}
		using Phase=ColdStorageSearch::CatapultAttack::Phase;
		switch(live->GetPhase()) {
		case CatapultZombie::Phase::WALKING: attack.phase=Phase::WALKING; break;
		case CatapultZombie::Phase::SHOOTING: {
			attack.phase=Phase::SHOOTING; attack.launched=live->HasLaunchedBasketball();
			const auto remaining=live->GetForecastShotRemaining();
			attack.releaseRemaining=remaining.first; attack.remaining=remaining.second;
			attack.targetColumn=static_cast<int>(std::floor((live->GetShotTargetPosition().x-gridLeft)/cellWidth));
			break;
		}
		case CatapultZombie::Phase::RELOADING: attack.phase=Phase::RELOADING; attack.remaining=live->GetPhaseTimer(); break;
		case CatapultZombie::Phase::CALTROP_DYING: attack.phase=Phase::PUNCTURED; attack.remaining=live->GetPhaseTimer(); break;
		}
	}

	/** 将实体阶段投影为纯数值能力；未出生候选从待机开始，不提前扣技能费。 */
	void ProjectBoiler(ColdStorageSearch::Unit& unit, const BoilerZombie* live = nullptr)
	{
		auto& b = unit.burst;
		b.range = BoilerRules::kTriggerCells*CELL_COLLIDER_SIZE_X;
		b.cost = BoilerRules::kOverdriveCost; b.stopHealth = static_cast<int>(unit.body.health-unit.helmHealth-unit.shieldHealth)/3;
		b.windup = BoilerRules::kPreheat; b.duration = BoilerRules::kOverdrive;
		b.recovery = BoilerRules::kVenting; b.retry = BoilerRules::kRetry;
		b.moveMultiplier = BoilerRules::kOverdriveSpeed;
		b.biteMultiplier = BoilerRules::kOverdriveSpeed*BoilerRules::kOverdriveDamage;
		b.recoveryMoveMultiplier = BoilerRules::kVentingSpeed;
		if (!live) return;
		using Stage = ColdStorageSearch::PaidBurst::Stage;
		switch (live->GetBoilerPhase()) {
		case BoilerZombie::Phase::READY: b.stage = Stage::READY; break;
		case BoilerZombie::Phase::PREHEATING: b.stage = Stage::WINDUP; break;
		case BoilerZombie::Phase::OVERDRIVE: b.stage = Stage::ACTIVE; break;
		case BoilerZombie::Phase::VENTING: b.stage = Stage::RECOVERY; break;
		case BoilerZombie::Phase::SPENT: b.stage = Stage::SPENT; break;
		}
		b.remaining = live->GetPhaseRemaining(); b.retryRemaining = live->GetRetryRemaining();
		b.stopHealth = live->mBodyMaxHealth/3;
		unit.body.speed = live->GetForecastBaseMoveSpeed();
		unit.biteDps = live->GetForecastBaseBiteDps();
	}

	/** 投影可再生的一类冰盾；活体余时/损伤始终来自实例，破盾后保留零盾终态。 */
	void ProjectColdChainGuard(ColdStorageSearch::Unit& unit, const ColdChainGuardZombie* live = nullptr)
	{
		using namespace ColdChainGuardRules;
		auto& r = unit.repair;
		r.health = live && !live->HasIceShield() ? 0 : live ? live->mHelmHealth : unit.helmHealth;
		r.maximum = live ? live->mHelmMaxHealth : unit.helmHealth;
		const int bodyMaximum=live ? live->mBodyMaxHealth : static_cast<int>(unit.body.health-unit.helmHealth-unit.shieldHealth);
		r.totalMaximum = r.maximum+bodyMaximum;
		r.stopBodyHealth = bodyMaximum/3;
		r.remaining = live ? live->GetRepairRemaining() : kRepairInterval;
		r.interval = kRepairInterval; r.amount = kRepairHealth; r.cost = kRepairIce;
	}

	/** 同时投影来源动作和目标已承诺层，移除当前临时倍率后在后台逐步重放。 */
	void ProjectDrum(ColdStorageSearch::Unit& unit, const Zombie* live = nullptr)
	{
		if (live) {
			unit.inspiration = live->CopyDrumInspirationLayers();
			unit.body.speed /= (unit.inspiration.empty() ? 1 : live->GetDrumSpeedAmplifier()*live->GetDrumMoveMultiplier());
			unit.biteDps /= live->GetDrumBiteMultiplier();
		}
		const auto* drummer = dynamic_cast<const CrystalDrummerZombie*>(live);
		if (live && !drummer) return;
		unit.drum.enabled = !drummer || (!drummer->IsDrumDisabled() && drummer->HasHead());
		unit.drum.winding = drummer && drummer->IsDrumWindingUp();
		unit.drum.remaining = drummer ? drummer->GetDrumRemaining() : CrystalDrummerRules::FirstWait;
		unit.drum.stopHealth = (drummer ? drummer->mBodyMaxHealth : static_cast<int>(unit.body.health-unit.helmHealth-unit.shieldHealth))/3;
	}

	/** 适应只能由首次击穿的合法来源提交；活体已记录的免疫不会被新快照重置。 */
	void ProjectAdaptation(ColdStorageSearch::Unit& unit, const AdaptiveHelmetZombie* live = nullptr)
	{
		unit.adaptiveHelmet = live ? live->mHelmHealth : unit.helmHealth;
		unit.adaptedOrigin = live ? live->GetAdaptedOrigin() : PlantDamageOrigin{};
	}

	/** 投影独立装填和已经锁定的单株；不能把同行已有植物误当成落种事件。 */
	void ProjectDeploymentSniper(ColdStorageSearch::Unit& unit, const ThermalSniperZombie* live = nullptr)
	{
		auto& sniper = unit.sniper;
		sniper.enabled = !live || (live->HasHead() && live->GetSniperPhase() != ThermalSniperZombie::SniperPhase::DISABLED);
		sniper.stopHealth = (live ? live->mBodyMaxHealth : unit.body.health)/3;
		// 活体以实际视觉枪口换算；候选沿用当前出生碰撞近似，并读取品种的视觉偏移。
		sniper.muzzleOffset = (live ? live->GetVisualPosition().x-unit.body.x
			: unit.body.blastAnchorOffset+GameDataManager::GetInstance().GetZombieOffset(ZombieType::ZOMBIE_THERMAL_SNIPER).x)
			-ThermalSniperRules::MuzzleOffset;
		sniper.aiming = live && live->GetSniperPhase() == ThermalSniperZombie::SniperPhase::AIMING;
		sniper.remaining = !live ? ThermalSniperRules::Reload : sniper.aiming ? live->GetAimRemaining() : live->GetReloadRemaining();
		if (sniper.aiming) {
			sniper.targetID = live->GetLockedPlantID(); sniper.targetX = live->GetLockedPosition().x;
			sniper.damage = static_cast<float>(live->GetLockedDamage());
		}
	}

	/** 仪器、余时、已用额度均读实例；场外加速和过载在预测的时间线上重新派生。 */
	void ProjectRitual(ColdStorageSearch::Unit& unit, const AuroraPriestZombie* live = nullptr)
	{
		auto& r = unit.ritual; r.present = true;
		r.armor = live ? live->mHelmHealth : unit.helmHealth;
		r.stopHealth = (live ? live->mBodyMaxHealth : static_cast<int>(unit.body.health-unit.helmHealth-unit.shieldHealth))/3;
		r.releases = live ? live->GetRitualReleaseCount() : 0;
		r.remaining = live ? live->GetRitualRemaining() : AuroraPriestRules::Preparation;
		r.winding = live && live->GetRitualPhase() == AuroraPriestZombie::RitualPhase::WINDUP;
		r.enabled = !live || (live->GetRitualPhase() != AuroraPriestZombie::RitualPhase::DISABLED
			&& live->GetRitualPhase() != AuroraPriestZombie::RitualPhase::COMMITTED && live->HasHead());
		if (live) { unit.body.speed = live->GetForecastBaseMoveSpeed(); unit.biteDps = AuroraPriestRules::NormalBite*live->GetDrumBiteMultiplier(); }
	}

	/** 当前与未来坚果共用抗碾压/修复参数，未来种植不继承在场实体的冷却或无敌。 */
	void ProjectIceStorageNut(ColdStorageSearch::Plant& plant, const IceStorageNut* live = nullptr)
	{
		using namespace IceStorageNutRules;
		plant.repairMaximum = live ? live->mPlantMaxHealth : kHealth;
		plant.repairAmount = kRepairHealth; plant.repairCost = kRepairIce; plant.repairRecharge = kRepairCooldown;
		plant.crushDamage = kCrushDamage; plant.hasBurstProtection = true;
		plant.vehicleRetreat = kVehicleRetreatCells*CELL_COLLIDER_SIZE_X;
		if (!live) return;
		plant.repairRemaining = live->GetCooldownRemaining(); plant.repairAutomatic = live->IsAutomatic();
		plant.burstProtection = live->GetProtectionState();
		plant.repairBlockedUntil = live->GetShutdownTimeRemaining();
		if (live->GetSleepState() || live->IsBungeeTargeted() || live->IsSquished() || live->IsIceSealed()) plant.repairBlockedUntil = 10000;
		if (live->IsIceSealed()) plant.immuneRemaining = 10000; // 当前封存不能被砸伤；解封边沿重新采样
	}

	/** 提供候选出生承伤及排序画像；召唤能力不能用虚增本体生命替代。 */
	AssaultProfile Assault(ZombieType type)
	{
		using Z = ZombieType;
		const auto vitals=ZombieBirthVitalsRules::Get(type);
		const float health=static_cast<float>(vitals.Total()); // 生命只能来自实体共用入口，角色标签仍只服务候选排序
		switch (type) {
		case Z::ZOMBIE_REDEYE_GARGANTUAR: return {health, 1, false, false, true, 4.0f};
		case Z::ZOMBIE_GARGANTUAR: return {health, 1, false, false, true, 4.0f};
		case Z::ZOMBIE_PINK_FOOTBALL: return {health, 2, false, false, false};
		case Z::ZOMBIE_FOOTBALL: return {health, 2, false, false, false};
		case Z::ZOMBIE_BUNGEE: return {health, 0, false, false, false};
		case Z::ZOMBIE_HIJACKER: return {health, 1, false, true, false};
		case Z::ZOMBIE_GROUNDING: return {health, 1, false, true, false};
		case Z::ZOMBIE_INSULATOR: return {health, 1, false, true, false};
		case Z::ZOMBIE_HEALER: return {health, 1, false, true, false};
		case Z::ZOMBIE_DANCER: return {health, 1, false, true, false};
		case Z::ZOMBIE_ELITE_DANCER: return {health, 1, false, true, false};
		case Z::ZOMBIE_BACKUP_DANCER: return {health, 1, false, false, false};
		case Z::ZOMBIE_AURORA_PRIEST: return {health, 1, true, true, false};
		case Z::ZOMBIE_POLAR_CLOCKMAKER: return {health, 1, false, true, false};
		case Z::ZOMBIE_DIGGER: case Z::ZOMBIE_ELITE_DIGGER: return {health, 1.5f, true, false, true};
		case Z::ZOMBIE_POLEVAULTER: case Z::ZOMBIE_ELITE_POLEVAULTER:
		case Z::ZOMBIE_POGO: case Z::ZOMBIE_ELITE_POGO: return {health, 1.8f, true, false, false};
		case Z::ZOMBIE_JACK_IN_THE_BOX: case Z::ZOMBIE_ELITE_JACK_IN_THE_BOX: return {health, 1.4f, false, false, true};
		case Z::ZOMBIE_ZAMBONI: case Z::ZOMBIE_GILDED_ZAMBONI: return {health, 1.2f, false, false, true};
		case Z::ZOMBIE_CATAPULT: return {health, 1, true, false, false};
		case Z::ZOMBIE_ELITE_CATAPULT: return {health, 1, true, false, false};
		case Z::ZOMBIE_ADAPTIVE_HELMET: return {health, 1, false, false, false};
		case Z::ZOMBIE_BUCKET: case Z::ZOMBIE_FASTBUCKET:
			return {health, 1, false, false, false};
		case Z::ZOMBIE_DOOR: return {health, 1, false, false, false};
		case Z::ZOMBIE_REINFORCED_DOOR: return {health, 1, false, false, false};
		case Z::ZOMBIE_DISASTER_ENGINEER: return {health, 1, false, true, false};
		case Z::ZOMBIE_ICE_WORKER: return {health, 1, false, true, false};
		case Z::ZOMBIE_COLD_CHAIN_GUARD: return {health, 1, false, false, false};
		case Z::ZOMBIE_BOILER: return {health, 1, false, false, false};
		case Z::ZOMBIE_CRYSTAL_DRUMMER: return {health, 1, false, true, false};
		case Z::ZOMBIE_NORMAL: return {health, 1, false, false, false};
		default: return {health, 1.2f, false, false, false};
		}
	}
}

int Board::GetPlantIceCost(PlantType type) const
{
	using P = PlantType;
	switch (type) {
	case P::PLANT_PUFFSHROOM: case P::PLANT_POTATOMINE: case P::PLANT_LILYPAD:
	case P::PLANT_FLOWERPOT: case P::PLANT_INSTANT_COFFEE: return 5;
	case P::PLANT_CARRYVINE: return 0; // 搬运既有植物不重复收取种植冰块
	case P::PLANT_RAINBAMBOO: return RainBambooRules::IceCost;
	case P::PLANT_MENDINGCOTTON: return MendingCottonRules::IceCost;
	case P::PLANT_ICEVOUCHER: return 0; // 技能卡只消耗阳光，不生成植物
	case P::PLANT_WALLNUT: case P::PLANT_REPEATER: case P::PLANT_FUMESHROOM:
	case P::PLANT_TORCHWOOD: case P::PLANT_MAGNETSHROOM: return 15;
	case P::PLANT_ICESTORAGENUT: return 20; // 抗碾压坚果的正式种植冰价
	case P::PLANT_CHERRYBOMB: case P::PLANT_JALAPENO: case P::PLANT_SNOWPEA:
	case P::PLANT_PUMPKINSHELL: case P::PLANT_TALLNUT: case P::PLANT_ICESHROOM:
	case P::PLANT_TWINSUNFLOWER: case P::PLANT_THREEPEATER: return 20;
	case P::PLANT_MELONPULT: case P::PLANT_WINTERMELON: case P::PLANT_GLOOMSHROOM:
	case P::PLANT_DOOMSHROOM: case P::PLANT_GATLINGPEA: case P::PLANT_ELITE_SCAREDYSHROOM: return 30;
	case P::PLANT_COBCANNON: return 40;
	default: return 10;
	}
}

/** 按兵种威胁分档定价；重装和支援必须消耗足够库存，击杀回收沿用实际支付价。 */
int Board::GetZombieIceCost(ZombieType type) const
{
	using Z = ZombieType;
	switch (type) {
	case Z::ZOMBIE_PRESSURE_GUARD: return PressureGuardRules::Cost;
	case Z::ZOMBIE_COLD_CHAIN_GUARD: return 12; // 沿用原默认价，周期修复另付公共冰块
	case Z::ZOMBIE_BOILER: return 15; // 另有成功超频时的5冰技能费
	case Z::ZOMBIE_FOG_FERRY: return FogFerryRules::Cost;
	case Z::ZOMBIE_FLOOD_MORTAR: return FloodMortarRules::Cost;
	case Z::ZOMBIE_PRESSURE_SHOOTER: return PressureShooterRules::Cost;
	case Z::ZOMBIE_DISASTER_ENGINEER: return DisasterEngineerRules::Cost;
	case Z::ZOMBIE_ICE_WORKER: return IceProduction::WorkerCost;
	case Z::ZOMBIE_NORMAL: return 4; // 保留低库存收尾时可派出的基础兵
	case Z::ZOMBIE_TRAFFIC_CONE: case Z::ZOMBIE_NEWSPAPER: return 6;
	case Z::ZOMBIE_BUCKET: case Z::ZOMBIE_DOOR: case Z::ZOMBIE_POLEVAULTER: return 8;
	case Z::ZOMBIE_DANCER: return 12;
	case Z::ZOMBIE_FOOTBALL: case Z::ZOMBIE_GARGANTUAR: case Z::ZOMBIE_HEALER: return 16;
	case Z::ZOMBIE_PINK_FOOTBALL: return 22;
	case Z::ZOMBIE_ELITE_JACK_IN_THE_BOX:
	case Z::ZOMBIE_POLAR_CLOCKMAKER: return 18;
	case Z::ZOMBIE_REDEYE_GARGANTUAR: return 24;
	case Z::ZOMBIE_AURORA_PRIEST:
	case Z::ZOMBIE_ELITE_DANCER: return 24;
	default: return 12;
	}
}

bool Board::CanAffordPlantIce(PlantType type) const
{
	return !IsColdStorage() || (GameAPP::mDevelopMode && GameAPP::mDevFreePlant)
		|| mColdStorage.playerIce >= GetPlantIcePaymentCost(type);
}

bool Board::SupportsColdStorageOpeningBonus() const
{
	return IsColdStorage() && !mIsSurvival && (MiniGame::IsBrawl(mLevel) || IsWeatherStation() || (mLevel >= 87 && mLevel <= 90));
}

bool Board::NeedsColdStorageOpeningBonus() const
{
	return SupportsColdStorageOpeningBonus() && !mColdStorage.openingBonusSelectionComplete;
}

bool Board::IsColdStorageOpeningBonusChosen(ColdStorageOpeningBonus bonus) const
{
	return bonus >= ColdStorageOpeningBonus::ELITE_QUOTA && bonus <= ColdStorageOpeningBonus::CARD_RECHARGE
		&& (mColdStorage.openingBonusMask & (1 << (static_cast<int>(bonus) - 1))) != 0;
}

int Board::GetColdStorageOpeningBonusSelectionCount() const
{
	return static_cast<int>(IsColdStorageOpeningBonusChosen(ColdStorageOpeningBonus::ELITE_QUOTA))
		+ static_cast<int>(IsColdStorageOpeningBonusChosen(ColdStorageOpeningBonus::PREPARATION))
		+ static_cast<int>(IsColdStorageOpeningBonusChosen(ColdStorageOpeningBonus::CARD_RECHARGE));
}

bool Board::HasColdStorageOpeningBonus(ColdStorageOpeningBonus bonus) const
{
	return SupportsColdStorageOpeningBonus() && mColdStorage.openingBonusSelectionComplete
		&& IsColdStorageOpeningBonusChosen(bonus);
}

bool Board::SelectColdStorageOpeningBonus(ColdStorageOpeningBonus bonus)
{
	if (!NeedsColdStorageOpeningBonus() || mBoardState != BoardState::CHOOSE_CARD
		|| bonus < ColdStorageOpeningBonus::NONE || bonus > ColdStorageOpeningBonus::CARD_RECHARGE) return false;
	if (bonus == ColdStorageOpeningBonus::NONE) {
		mColdStorage.openingBonusMask = 0;
		mColdStorage.openingBonusSelectionComplete = true;
		return true;
	}

	if (IsColdStorageOpeningBonusChosen(bonus) || GetColdStorageOpeningBonusSelectionCount() >= 2) return false;
	mColdStorage.openingBonusMask |= 1 << (static_cast<int>(bonus) - 1);
	if (GetColdStorageOpeningBonusSelectionCount() == 2) {
		mColdStorage.openingBonusSelectionComplete = true;
		// 整组选完才应用准备时间；重复点击、读档和第一项后放弃均不会额外延长。
		if (HasColdStorageOpeningBonus(ColdStorageOpeningBonus::PREPARATION))
			mColdStorage.decisionRemaining = kOpeningPreparationSeconds;
	}
	return true;
}

double Board::GetPlantCardRechargeMultiplier(PlantType gameplayType) const
{
	return PlantCardRechargeRules::GetMultiplier(gameplayType,
		HasColdStorageOpeningBonus(ColdStorageOpeningBonus::CARD_RECHARGE),
		mPerkManager.GetPlantCardRechargeMultiplier());
}

bool Board::SupportsColdStorageSpawnChoice() const
{
	return IsColdStorage() && !mIsSurvival
		&& mLevel > AdventureProgression::LEVELS_PER_AREA * 9
		&& mLevel <= AdventureProgression::LEVELS_PER_AREA * 11;
}

bool Board::SelectColdStorageSpawnMode(bool random)
{
	if (!SupportsColdStorageSpawnChoice() || mIsLoadSave || mColdStorage.spawnModeChosen || mColdStorage.battleStarted
		|| mBoardState != BoardState::CHOOSE_CARD) return false;
	mColdStorage.randomSpawns = random;
	mColdStorage.spawnModeChosen = true;
	mColdStorage.commanderStrategy = random ? "random" : "balanced";
	return true;
}

/** 新建冰块经济与指挥官；无尽按轮次库存初始化，冒险沿用章内开局表。 */
void Board::InitializeColdStorage()
{
	ResetColdStorageResponse();
	if (!IsColdStorage()) return;
	mColdStoragePlanner.reset();
	mColdStorage = {};
	mWeatherStation = {};
	if (SupportsColdStorageOpeningBonus()) mColdStorage.openingBonusSelectionComplete = false;
	mMaxWave = 0; // 冷藏站没有最终波；波号用于解锁兵种，胜利由破产清场、复查认输或久守时限判定。
	mColdStorage.difficulty = std::clamp(GameAPP::GetInstance().Difficulty, 1, 4);
	const int stage = std::clamp(AdventureProgression::GetLevelNumberInArea(mLevel) - 1, 0, 8);
	const int openingIce = mIsSurvival ? static_cast<int>(std::min(static_cast<double>(kMaxIce),
		std::round(kSurvivalOpeningIce * (1.0 + kSurvivalIceGrowth * (mSurvivalRound - 1)))))
		: (IsWeatherStation() ? WeatherStationRules::EnemyIce[stage] : kOpeningIce[stage]);
	mColdStorage.initialEnemyIce = mIsSurvival ? openingIce : MiniGame::IsBrawl(mLevel) ? MiniGame::BRAWL_ENEMY_ICE
		: static_cast<int>(std::min(static_cast<long long>(kMaxIce),
			static_cast<long long>(openingIce) * (4 + mColdStorage.difficulty - 1) / 4));
	mColdStorage.enemyIce = mColdStorage.initialEnemyIce;
	if (IsWeatherStation()) mColdStorage.playerIce = WeatherStationRules::PlayerIce[stage];
	mColdStorage.habits = GameAPP::GetInstance().mColdStorageHabits;
}

void Board::ResetColdStorageForSurvivalRound()
{
	// 取消上一轮搜索后清掉敌方付款/经营状态，避免旧队列在选卡后重新提交。
	auto previous = std::move(mColdStorage);
	InitializeColdStorage();
	++mColdStoragePlanningVersion;
	mColdStoragePlanningTickets.clear();
	mColdStorage.playerIce = previous.playerIce;
	mColdStorage.playerProductionIncome = previous.playerProductionIncome;
	mColdStorage.playerKillIncome = previous.playerKillIncome;
	mColdStorage.orderIce = previous.orderIce;
	mColdStorage.orderRemaining = previous.orderRemaining;
	mColdStorage.discountRemaining = previous.discountRemaining;
	mColdStorage.interferenceRemaining = previous.interferenceRemaining;
	mColdStorage.interferenceCooldownRemaining = previous.interferenceCooldownRemaining;
	mColdStorage.habits = previous.habits;
}

bool Board::BuyColdStorageIce(bool large)
{
	if (!IsColdStorage() || mBoardState != BoardState::GAME || mTrophySpawned
		|| DeltaTime::IsPaused() || mColdStorage.orderIce > 0) return false;
	const int price = large ? kLargeOrderSun : kSmallOrderSun;
	if (mSun < price) return false;
	SubSun(price);
	mColdStorage.orderIce = large ? kLargeOrderIce : kSmallOrderIce;
	mColdStorage.orderRemaining = large ? kLargeOrderDelay : kSmallOrderDelay;
	return true;
}

void Board::CreditProducedIce(bool player, int amount, int sourceWave)
{
	if (!IsColdStorage() || mBoardState != BoardState::GAME || mTrophySpawned || amount <= 0) return;
	int& balance = player ? mColdStorage.playerIce : mColdStorage.enemyIce;
	int& income = player ? mColdStorage.playerProductionIncome : mColdStorage.workerIncome;
	const int accepted = std::min(amount, kMaxIce - balance);
	balance += accepted;
	income = std::min(kMaxIce, income + accepted);
	if (!player && accepted > 0) {
		// 政策反馈只登记钱包本次真正接纳的收入；预测、补给和其他采购波不冒充此试验回款。
		mColdStorage.boundedTrials.CreditProduction(sourceWave,accepted);
		mColdStorage.incomeIdleSeconds = 0;
		mColdStorage.incomeWindow.push_back({mColdStorage.elapsed,accepted,0});
		if (GameAPP::mAutoTestMode) {
			auto& events = mColdStorage.productionEvents;
			events.push_back({mColdStorage.elapsed,sourceWave,accepted});
			while (events.size() > 4096 || (!events.empty() && events.front().at < mColdStorage.elapsed - 120)) events.pop_front();
		}
	}
}

void Board::CommitColdStoragePlant(PlantType type)
{
	if (!IsColdStorage()) return;
	if (!(GameAPP::mDevelopMode && GameAPP::mDevFreePlant))
		mColdStorage.playerIce = std::max(0, mColdStorage.playerIce - GetPlantIcePaymentCost(type));
	if (UsesRandomColdStorageSpawns()) return;
	const auto use = PlantStrategy(type);
	for (std::size_t i = 0; i < use.size(); ++i)
		mColdStorage.habits[i] = mColdStorage.habits[i] * kHabitDecay + use[i] * (1.0f - kHabitDecay);
	// 小游戏内仍逐步适应本局布阵，但不把试玩画像写回冒险模式。
	if (!MiniGame::IsBrawl(mLevel))
		GameAPP::GetInstance().mColdStorageHabits = mColdStorage.habits;
}

void Board::RewardColdStoragePlantKill(PlantType type, ColdStorageKillOrigin origin)
{
	if (!IsColdStorage() || mBoardState != BoardState::GAME || mTrophySpawned) return;
	// 难度1～4分别返还植物冰价的0.75/1/1.25/1.5倍，抑制破阵后的资源滚雪球。
	const int reward = PlantKillIce(GetPlantIceCost(type), mColdStorage.difficulty);
	const int accepted = std::min(reward, kMaxIce - mColdStorage.enemyIce);
	mColdStorage.enemyIce += accepted;
	mColdStorage.killIncome = std::min(kMaxIce, mColdStorage.killIncome + accepted);
	if (accepted > 0) mColdStorage.incomeIdleSeconds = 0;
	// 返冰与整局判负沿用全部真实击杀；只有部队自身破坏才解除部队试攻周期。
	// 计数不依赖accepted，零价植物/满库存仍能证明部队有实际进展。
	if(origin==ColdStorageKillOrigin::Troop) {
		mColdStorage.troopPlantKills=std::min(kMaxIce,mColdStorage.troopPlantKills+1);
		mColdStorage.troopNoKillSeconds=0;
	}
	mColdStorage.plantKillIdleSeconds = 0;
}

void Board::SettleColdStorageZombieDeath(const Zombie& zombie)
{
	if (!IsColdStorage()) return;
	auto& s = mColdStorage;
	const auto it = s.refundableCosts.find(zombie.mZombieID);
	if (it == s.refundableCosts.end()) return;
	const int reward = it->second * 3 / 4;
	// 先关闭资格再发放；即使库存已满也不能留到复活后再次结算。
	s.refundableCosts.erase(it);
	if (zombie.IsPreview() || zombie.IsMindControlled() || mBoardState != BoardState::GAME) return;
	const int accepted = std::min(reward, kMaxIce - s.playerIce);
	s.playerIce += accepted;
	s.playerKillIncome = std::min(kMaxIce, s.playerKillIncome + accepted);
}

int Board::GetColdStorageHostileCount() const
{
	int count = 0;
	for (int id : mEntityRegistry.GetAllZombieIDs()) {
		const Zombie* z = mEntityRegistry.GetZombie(id);
		if (z && z->IsActive() && !z->IsPreview() && !z->IsDying()
			&& !z->IsMindControlled()) ++count;
	}
	return count;
}

bool Board::HasColdStorageTroopActivity() const
{
	return GetColdStorageHostileCount()>0 || HasColdStoragePendingTroopTransactions();
}

bool Board::HasColdStoragePendingTroopTransactions() const
{
	if(!mColdStorage.pending.empty()
		|| !mPendingAuroraRifts.empty() || !mPendingSnowHoleSpawns.empty()) return true;
	for(const auto& anchor:mTemporalAnchors)
		for(const auto& target:anchor.targets) if(!target.irreversible) return true;
	return false;
}

std::int64_t Board::GetColdStorageDeploymentCapital() const
{
	std::int64_t capital = mColdStorage.enemyIce;
	for (const auto& paid : mColdStorage.pending) capital += paid.cost;
	for (const auto& [id,cost] : mColdStorage.refundableCosts) {
		const Zombie* zombie = mEntityRegistry.GetZombie(id);
		if (zombie && zombie->IsActive() && !zombie->IsPreview() && !zombie->IsDying()
			&& !zombie->IsMindControlled()) capital += cost;
	}
	return capital;
}

int Board::GetColdStorageDeploymentLimit() const
{
	return ColdStorageDeploymentRules::Capacity(GetColdStorageDeploymentCapital());
}

/** 清场后结算破产、低库存败局或经完整复查的认输，不中断仍在作战或在途的部队。 */
bool Board::IsColdStorageCleared() const
{
	if (!IsColdStorage() || !mColdStorage.battleStarted || mTrophySpawned
		|| mColdStorage.strikeTargetID >= 0
		|| !mColdStorage.pending.empty() || !mPendingSnowHoleSpawns.empty()
		|| !mPendingAuroraRifts.empty() || GetColdStorageHostileCount() != 0) return false;
	if (mIsSurvival) {
		// 活体计数已排除死亡动画，但付款退款到 Die 才结算；换轮重建账本前必须等它完成。
		for (const auto& [id, cost] : mColdStorage.refundableCosts) {
			const Zombie* zombie = mEntityRegistry.GetZombie(id);
			if (zombie && zombie->IsActive() && !zombie->IsPreview()
				&& !zombie->IsMindControlled()) return false;
		}
	}
	// 钟匠已经提交的复活同样属于在途兵力；施法者死亡不能让本局提前结束。
	for (const auto& anchor : mTemporalAnchors)
		for (const auto& target : anchor.targets)
			if (!target.irreversible) return false;
	if(mColdStorage.stallSurrendered && !GameAPP::mDevSpawnPaused
		&& GameAPP::GetInstance().mEnableMonteCarloAI && ColdStoragePolicy::Get()
		&& ColdStorageStallStamp()==mColdStorageStallStamp) return true;
	if (mColdStorage.elapsed >= kExhaustionGraceSeconds
		&& mColdStorage.plantKillIdleSeconds >= kExhaustionIdleSeconds
		&& mColdStorage.enemyIce < ColdStorageState::RecoveryReserveIce) {
		// 只看完整的最近窗口，少量亏本产冰不能为每轮送兵重新续命。
		long long net = 0;
		for (const auto& flow : mColdStorage.incomeWindow)
			if (flow.at >= mColdStorage.elapsed - kExhaustionIdleSeconds)
				net += static_cast<long long>(flow.production) - flow.spent;
		if (net <= 0) return true;
	}
	for (ZombieType type : mSpawnZombieList)
		if (mColdStorage.enemyIce >= GetZombieIceCost(type)) return false;
	return true;
}

void Board::ConcedeColdStorageDefense()
{
	auto& s=mColdStorage;
	if(s.defenseSurrendered || mTrophySpawned || mBoardState!=BoardState::GAME) return;
	// 先关闭后台与付费/复活事务；实体 Die 仍完成各品种的啃食、占位及音效清理。
	mColdStoragePlanner.reset();s.planning=false;s.stallReviewRunning=false;s.assaultIntentActive=false;
	s.defenseSurrendered=true;s.commanderMode="surrender";
	s.pending.clear();s.refundableCosts.clear();
	s.strikeTargetID=-1;s.strikeAdditionalTargetIDs.clear();s.strikeAimRemaining=0;
	mPendingSnowHoleSpawns.clear();mPendingAuroraRifts.clear();mTemporalAnchors.clear();
	const auto zombies=mEntityRegistry.GetAllZombieIDs();
	for(int id:zombies) if(auto* z=mEntityRegistry.GetZombie(id);z && z->IsActive() && !z->IsPreview() && !z->IsMindControlled())
		z->Die();
	// 战斗结束的弹丸统一回收，不能让独立在途水弹/篮球在撤军后继续伤害阵地。
	for(int id:mEntityRegistry.GetAllBulletIDs()) if(auto* bullet=mEntityRegistry.GetBullet(id);bullet && bullet->IsActive()) bullet->Die();
	UpdateZombieMetrics();
	if(mIsSurvival) OnSurvivalRoundClear();
	else CreateTrophy(GetCellCenterPosition(2,4));
}

int Board::GetColdStorageUnlockWave(ZombieType type) const
{
	// 无尽已由冻结的本轮候选池按 survivalRound 解锁，不再叠加冒险 appearWave 门槛。
	if (mIsSurvival) return 1;
	if (type == ZombieType::ZOMBIE_GARGANTUAR) return kGargantuarUnlockWave;
	if (type == ZombieType::ZOMBIE_REDEYE_GARGANTUAR) return kRedeyeUnlockWave;
	return GameDataManager::GetInstance().GetZombieAppearWave(type);
}

float Board::GetColdStorageUnlockSeconds(ZombieType type) const
{
	return !mIsSurvival && mLevel>=93 && mLevel<=95 && type==ZombieType::ZOMBIE_CATAPULT
		? kEarlyStationCatapultSeconds : 0;
}

bool Board::IsColdStorageZombieUnlocked(ZombieType type) const
{
	return mColdStorage.elapsed>=GetColdStorageUnlockSeconds(type)
		&& GetColdStorageUnlockWave(type)<=mColdStorage.decisions+1;
}

bool Board::QueueColdStorageZombie(ZombieType type, int row, float delay)
{
	if (!IsColdStorage() || mBoardState != BoardState::GAME || mTrophySpawned
		|| row < 0 || row >= mRows || !IsSpawnRowCompatible(type, row)
		|| (!(GameAPP::mAutoTestMode && ColdStoragePolicy::AllUnits())
			&& !IsColdStorageZombieUnlocked(type))
		|| std::find(mSpawnZombieList.begin(), mSpawnZombieList.end(), type) == mSpawnZombieList.end()
		|| GetColdStorageHostileCount() + static_cast<int>(mColdStorage.pending.size()) >= GetColdStorageDeploymentLimit()) return false;
	const int cost = GetZombieIceCost(type);
	if (mColdStorage.enemyIce < cost || !std::isfinite(delay)) return false;
	// 先登记再扣款，只有成功提交的事务能改变余额；免费技能召唤不经过这里。
	mColdStorage.pending.push_back({type, row, cost, std::clamp(delay, 0.0f, 60.0f), mColdStorage.decisions, ++mColdStorage.nextTicket});
	mColdStorage.enemyIce -= cost;
	mColdStorage.spent = std::min(kMaxIce, mColdStorage.spent + cost);
	mColdStorage.incomeWindow.push_back({mColdStorage.elapsed,0,cost});
	return true;
}

void Board::PlanRandomColdStorageAttack()
{
	if (!UsesRandomColdStorageSpawns() || mBoardState != BoardState::GAME || mTrophySpawned
		|| !mColdStorage.pending.empty()) return;
	auto& s = mColdStorage;
	s.commanderStrategy = "random";
	s.commanderMode = "random";
	s.commanderBudget = std::min(s.enemyIce, AdventureProgression::GetLevelNumberInArea(mLevel) <= 5
		? kNormalEarlyBudget : kNormalLateBudget);
	s.commanderSpent = 0;
	s.commanderFocusRow = -1;
	s.attackDeferred = false;
	const int slots = std::max(0, GetColdStorageDeploymentLimit() - GetColdStorageHostileCount());
	// 先均匀抽品种，再均匀抽兼容行；既不看阵型，也不让兼容行较多的品种得到额外权重。
	for (int count = 0; count < slots; ++count) {
		std::vector<ZombieType> candidates;
		for (auto type : mSpawnZombieList) {
			const int cost = GetZombieIceCost(type);
			if (cost <= 0 || cost > s.commanderBudget - s.commanderSpent
				|| !IsColdStorageZombieUnlocked(type) || !IsStationZombieAllowed(type)
				|| GameDataManager::GetInstance().GetZombieWeight(type) <= 0) continue;
			for (int row = 0; row < mRows; ++row) if (IsSpawnRowCompatible(type, row)) {
				candidates.push_back(type);
				break;
			}
		}
		if (candidates.empty()) break;
		const auto type = candidates[GameRandom::Range(0, static_cast<int>(candidates.size()) - 1)];
		std::vector<int> rows;
		for (int row = 0; row < mRows; ++row) if (IsSpawnRowCompatible(type, row)) rows.push_back(row);
		const int row = rows[GameRandom::Range(0, static_cast<int>(rows.size()) - 1)];
		if (!QueueColdStorageZombie(type, row, count * kDeploySpacing)) break;
		s.commanderSpent += GetZombieIceCost(type);
	}
	// 真实付款才推进解锁波次；出生、死亡返冰、产冰及胜负仍由原经济路径结算。
	if (!s.pending.empty()) {
		mCurrentWave = ++s.decisions;
		if (IsWeatherStation()) mMistFuelAssignedThisWave = 0;
		for (auto& paid : s.pending) paid.wave = s.decisions;
		s.dispatchQuietSeconds = 0;
		ShowPaidWavePrompt(mPresentation, s.commanderSpent);
	}
}

void Board::UpdateRandomStationControl(float dt)
{
	if (!IsWeatherStation() || !UsesRandomColdStorageSpawns() || mColdStorage.decisions == 0) return;
	auto& s = mColdStorage;
	s.randomWeatherRemaining -= dt;
	if (s.randomWeatherRemaining > 0) return;
	s.randomWeatherRemaining = kRandomWeatherInterval;
	std::array<std::vector<int>, WeatherStationRules::COUNT> settings;
	std::vector<int> devices;
	for (int device = 0; device < WeatherStationRules::COUNT; ++device) {
		for (int setting = 0; setting < WeatherStationRules::Count(device); ++setting) {
			if (s.enemyIce - WeatherStationRules::Cost(device, setting) >= kRandomWeatherReserve
				&& CanChangeStationControl(device, setting, false)) settings[device].push_back(setting);
		}
		if (!settings[device].empty()) devices.push_back(device);
	}
	if (devices.empty()) return; // 开幕锁定、保护期或缺钱时等待下次，不免费切天、不补发过期指令。
	const int device = devices[GameRandom::Range(0, static_cast<int>(devices.size()) - 1)];
	const auto& choices = settings[device];
	TryChangeStationControl(device, choices[GameRandom::Range(0, static_cast<int>(choices.size()) - 1)], false);
}

/** 先决定是否值得增援及本波预算，再在合法候选中组织队伍；未派兵不推进波号。 */
void Board::PlanColdStorageAttack(bool background, ColdStorageSearch::Probe* probe)
{
	if (probe) probe->captured = false;
	if (!IsColdStorage() || mBoardState != BoardState::GAME || mTrophySpawned) return;
	if (UsesRandomColdStorageSpawns()) {
		if (!probe) PlanRandomColdStorageAttack();
		return;
	}
	PROFILE_SCOPE("Commander.PlanMain");
	// 诊断复用正式采样，但统计清零只作用于临时副本，不能扰动正在运行的 AI。
	auto diagnosticState = probe ? std::make_unique<ColdStorageState>(mColdStorage) : nullptr;
	auto& s = probe ? *diagnosticState : mColdStorage;
	PlanningTimer timer{s.planningMainMaxMs};
	if (!probe && mColdStoragePlanner && mColdStoragePlanner->Busy()) {
		if (background) return;
		mColdStoragePlanner->Cancel(); // 显式同步测试/干预不能同时提交一个旧后台结果。
		mColdStorage.planning = false;
		mColdStorage.stallReviewRunning=false;
	}
	const auto* learnedWeights = GameAPP::GetInstance().mEnableMonteCarloAI ? ColdStoragePolicy::Get() : nullptr;
	if (probe && !learnedWeights) return;
	if (!mColdStorage.pending.empty() && !learnedWeights) return;
	const bool allUnitsUnlocked = ColdStoragePolicy::AllUnits();
	// 真实卡槽与每张未来建设/反制牌共用实战类型倍率；炮卡例外不改变实体装填。
	const auto cardRecharge = [this](const Card* card) {
		return static_cast<float>(GetPlantCardRechargeMultiplier(card->GetGameplayPlantType()));
	};
	const auto isUnlocked = [&](ZombieType type) {
		return allUnitsUnlocked || IsColdStorageZombieUnlocked(type);
	};
	const auto blastReach = [&](const EconomyBlast& blast, int row) {
		return EconomyBlastReach(blast,row,GetZombieSpawnY(row,blast.x)-GetCellCenterPosition(blast.row,0).y);
	};
	const bool resumePortfolio = s.searchExpandedForecast && s.attackDeferred && s.commanderSpent==0;
	s.commanderMode = "pressure";
	s.commanderBudget = s.commanderSpent = s.commanderReserve = 0;
	s.commanderFocusRow = -1;
	s.candidatesEvaluated = 0;
	s.searchUnitCandidates.clear();
	s.searchRouteEvaluated = s.searchCombinationEvaluated = s.searchReinforcementEvaluated = 0;
	s.searchRefinementEvaluated = 0;
	s.searchIncomeEvaluated = s.searchPruningEvaluated = 0;
	s.searchAssaultEvaluated = 0; s.searchProposalEvaluated = 0;
	s.searchExperiencedEvaluated=0; s.searchExperiencedSelected=false;
	s.searchExperiencedAshEvaluated=0; s.searchExperiencedAshSelected=false;
	s.searchCohortEvaluated = s.searchUnevenMixEvaluated = s.searchDuplicatesSkipped = s.searchPaidCounterCasts = 0;
	s.searchPaidDefensesRetained = false; s.searchVisibleCounterResponse=false;
	s.searchCombinationBaseScore = s.searchCombinationBestScore = 0;
	s.searchCombinationBaseBreach = s.searchCombinationBestBreach = false;
	s.searchCombinationBaseBreachSeconds = s.searchCombinationBestBreachSeconds = -1;
	s.predictedProduction = 0.0f;
	s.economyValue = 0.0f;
	s.economyRow = -1;
	s.economicFollowups = 0;
	s.predictedKillIncome = 0.0f;
	s.raidNetByRow.fill(0.0f);
	s.splashRiskByRow.fill(0.0f);
	s.attackDeferred = false;
	s.formationBlastLoss = 0.0f;
	s.economyNetByRow.fill(0.0f);
	s.economyBlastLossByRow.fill(0.0f);
	s.economyGuardCostByRow.fill(0);
	s.economyEntryDelayByRow.fill(0.0f);
	s.economyCoverByRow.fill(0.0f);
	s.searchCommittedCount = s.searchQueueEvaluated = s.searchQueueChanged = 0;
	s.searchQueueBeforeScore = s.searchQueueAfterScore = 0;
	s.searchQueueBeforeBreach = s.searchQueueAfterBreach = false;
	PlantDefenseMonteCarlo::Snapshot snapshot;
	if (!BuildMonteCarloCombatSnapshot(snapshot, false, false)) return;
	std::array<float, 6> directDps{}, directSplash{}, slowDuty{}, splashSlowDuty{}, slowDuration{}, dps{}, value{}, armor{}, frontArmor{}, escort{}, splash{}, control{}, frontX{};
	std::array<int, 6> committed{}, frontlineCount{}, waveRows{}, healers{}, specialists{};
	std::array<int, 6> frontColumn;
	frontColumn.fill(-1);
	std::array<float, 6> frontHealth{};
	for (int row = 0; row < mRows; ++row) frontX[row] = GetCellCenterPosition(row, 0).x;
	for (const auto& p : snapshot.plants) {
		if (p.canBeEaten && p.column >= frontColumn[p.row]) {
			if (p.column > frontColumn[p.row]) frontHealth[p.row] = 0;
			frontColumn[p.row] = p.column;
			frontHealth[p.row] += p.health;
		}
		directDps[p.row] += p.attackDps;
		slowDuty[p.row] += p.slowApplicationsPerSecond * p.slowDuration;
		slowDuration[p.row] = std::max(slowDuration[p.row], p.slowDuration);
		if (p.attackRowRadius > 0) splashSlowDuty[p.row] += p.slowApplicationsPerSecond * p.slowDuration;
		if (p.attackRowRadius > 0) directSplash[p.row] += p.attackDps;
		value[p.row] += 1.0f + p.strategicValue / 100.0f;
		armor[p.row] += p.health / 1000.0f;
		frontX[p.row] = std::max(frontX[p.row], p.x);
		if (p.column >= 3) frontArmor[p.row] += p.health;
		for (int row = std::max(0, p.row - p.attackRowRadius); row <= std::min(mRows - 1, p.row + p.attackRowRadius); ++row) {
			dps[row] += p.attackDps;
			control[row] += p.slowApplicationsPerSecond + p.frozenApplicationsPerSecond;
			if (p.attackRowRadius > 0) splash[row] += p.attackDps;
		}
	}
	float totalHealth = 0.0f, totalDps = 0.0f, totalArmor = 0.0f;
	bool likelyBreach = false;
	for (int row = 0; row < mRows; ++row) { totalDps += dps[row]; totalArmor += armor[row] * 1000.0f; }
	for (const auto& z : snapshot.zombies) if (!z.mindControlled && z.row >= 0 && z.row < mRows) {
		const float health = z.bodyHealth + z.helmHealth + z.shieldHealth;
		const bool economicUnit = dynamic_cast<const IceWorkerZombie*>(mEntityRegistry.GetZombie(z.id)) != nullptr;
		if (!economicUnit) { totalHealth += health; ++frontlineCount[z.row]; }
		++committed[z.row];
		// 太深入的旧部队不能替刚从右侧入场的支援挡伤害。
		if (z.x >= frontX[z.row] - 100.0f
			&& !dynamic_cast<const IceWorkerZombie*>(mEntityRegistry.GetZombie(z.id))) escort[z.row] += health;
		float blocking = 0.0f;
		for (const auto& p : snapshot.plants) if (p.row == z.row && p.canBeEaten && p.x < z.x) blocking += p.health;
		const float travel = std::max(0.0f, z.x - GetCellCenterPosition(z.row, 0).x + 150.0f) / std::max(5.0f, z.moveSpeed);
		if (z.x < GetCellCenterPosition(z.row, 1).x && blocking < 200.0f
			&& health > dps[z.row] * travel * 1.2f) {
			// 空路不等于已经获胜：主人仍可能用可支付的南瓜或坚果临时堵住漏怪。
			bool canIntercept = false;
			if (mCardSlotManager) for (const Card* card : mCardSlotManager->GetCards()) {
				if (!card || (card->GetCooldownTimer() / cardRecharge(card)) > travel || card->GetSunCost() > mSun) continue;
				const auto type = card->GetGameplayPlantType();
				if (GetPlantIceCost(type) > s.playerIce
					|| GameDataManager::GetInstance().GetPlantSimulationProfile(type).baseHealth < 2000) continue;
				for (int col = 0; col < mColumns && !canIntercept; ++col)
					if (GetCellCenterPosition(z.row, col).x <= z.x + 30.0f && CanPlantAt(type, z.row, col)) canIntercept = true;
			}
			if (!canIntercept) likelyBreach = true;
		}
	}
	// 每次决策一次全场身份采样；正式同时容量有限，不放进逐帧能力路径。
	for (int id : mEntityRegistry.GetAllZombieIDs()) {
		const Zombie* z = mEntityRegistry.GetZombie(id);
		if (!z || !z->IsActive() || z->IsPreview() || z->IsDying() || z->IsMindControlled()
			|| z->mRow < 0 || z->mRow >= mRows) continue;
		if (z->mZombieType == ZombieType::ZOMBIE_HEALER) ++healers[z->mRow];
		if (z->mZombieType == ZombieType::ZOMBIE_HEALER || z->mZombieType == ZombieType::ZOMBIE_POLAR_CLOCKMAKER
			|| z->mZombieType == ZombieType::ZOMBIE_AURORA_PRIEST) ++specialists[z->mRow];
	}

	// 读取真正可支付的反制。毁灭菇卡还需要咖啡，已种下的睡菇不受毁灭菇卡冷却限制。
	std::vector<EconomyBlast> economyBlasts;
	float responseWindow = 60.0f, coffeeWait = 60.0f;
	float coffeeRecharge = 0.0f;
	int coffeeSun = 0;
	bool hasCoffee = false;
	const bool doomNeedsCoffee = !GameAPP::GetInstance().GetBackgroundIsNight(mBackGround);
	const int futureIce = s.playerIce + (s.orderRemaining <= kResponseLookaheadSeconds ? s.orderIce : 0);
	if (mCardSlotManager) for (const Card* card : mCardSlotManager->GetCards()) {
		if (card && card->GetGameplayPlantType() == PlantType::PLANT_INSTANT_COFFEE) {
			hasCoffee = true;
			coffeeWait = std::min(coffeeWait, (card->GetCooldownTimer() / cardRecharge(card)));
			coffeeSun = card->GetSunCost();
			coffeeRecharge = (card->GetCooldownTime() / cardRecharge(card));
		}
	}
	if (mCardSlotManager) for (const Card* card : mCardSlotManager->GetCards()) {
		if (!card) continue;
		const auto type = card->GetGameplayPlantType();
		if (!IsInstantBlast(type)) continue;
		const bool doom = type == PlantType::PLANT_DOOMSHROOM && doomNeedsCoffee;
		if (doom && !hasCoffee) continue;
		const int sunCost = card->GetSunCost() + (doom ? coffeeSun : 0);
		const int iceCost = GetPlantIceCost(type) + (doom ? GetPlantIceCost(PlantType::PLANT_INSTANT_COFFEE) : 0);
		if (mSun < sunCost || futureIce < iceCost) continue;
		bool legal = false;
		const float ready = std::max((card->GetCooldownTimer() / cardRecharge(card)), doom ? coffeeWait : 0.0f);
		for (int row = 0; row < mRows; ++row)
			for (int col = 0; col < mColumns; ++col) if (CanPlantAt(type, row, col)) {
				legal = true;
				economyBlasts.push_back({type, row, GetCellCenterPosition(row, col).x, ready, false});
			}
		if (legal) responseWindow = std::min(responseWindow, std::max((card->GetCooldownTimer() / cardRecharge(card)), doom ? coffeeWait : 0.0f));
	}
	for (const auto& p : snapshot.plants) {
		const Plant* plant = mEntityRegistry.GetPlant(p.id);
		if (!plant) continue;
		if (IsInstantBlast(plant->GetPlacementType())) {
			const auto* doom = dynamic_cast<const DoomShroom*>(plant);
			const float committedRemaining = doom ? doom->GetExplosionTimeRemaining() : -1.0f;
			if (committedRemaining >= 0) {
				responseWindow = 0.0f;
				economyBlasts.push_back({plant->GetPlacementType(),p.row,p.x,committedRemaining,true});
			} else if (!plant->GetSleepState()) {
				responseWindow = 0.0f;
				economyBlasts.push_back({plant->GetPlacementType(), p.row, p.x, 1.0f, true});
			}
			else if (hasCoffee && CanPlantAt(PlantType::PLANT_INSTANT_COFFEE,p.row,p.column)
				&& mSun >= coffeeSun && futureIce >= GetPlantIceCost(PlantType::PLANT_INSTANT_COFFEE))
			{
				responseWindow = std::min(responseWindow, coffeeWait);
				economyBlasts.push_back({plant->GetPlacementType(),p.row,p.x,
					coffeeWait+CoffeeBean::GetFullWakeDelay()+(doom ? DoomShroom::GetChargeDuration() : 0),false});
			}
		}
		if (p.cobBlastDamage > 0.0f) {
			responseWindow = std::min(responseWindow, p.abilityCooldownRemaining);
			for (const auto& [row,x] : CobForecastAimPoints(snapshot)) economyBlasts.push_back({PlantType::PLANT_COBCANNON,
				row, x, p.abilityCooldownRemaining, false, p.cobBlastRadius, p.cobBlastRowRadius, p.cobBlastDamage});
		}
	}
	for (const auto& blast : snapshot.pendingCobBlasts) economyBlasts.push_back({PlantType::PLANT_COBCANNON,
		blast.targetRow, blast.x, blast.resolveSeconds, true, blast.radius, blast.rowRadius, blast.damage});
	s.responseWindow = responseWindow;
	const bool blastSoon = responseWindow <= kResponseLookaheadSeconds;

	// 经济预测只发生在指挥边沿；逐只按真实位置累计前方护卫，后方血量不能挡枪。
	std::array<float, 6> workerValue{}, investment{}, guardNeed{};
	std::array<int, 6> workers{};
	float playerProduction = 0.0f;
	for (const auto& p : snapshot.plants) {
		if (dynamic_cast<const IceMint*>(mEntityRegistry.GetPlant(p.id))) {
			playerProduction += IceProduction::MintYield * kEconomyHorizon / IceProduction::MintInterval;
			value[p.row] += 2.0f; // 可被摧毁的生产设施也构成进攻路线价值
		}
	}
	// 用真实实体的稳态走路速度，避免啃食/定身动画的零位移被当成永久静止。
	auto makeMover = [&](const PlantDefenseMonteCarlo::ZombieSnapshot& z, bool guard) {
		EconomyMover mover;
		mover.x = z.x;
		mover.health = z.bodyHealth + z.helmHealth + z.shieldHealth;
		const Zombie* entity = mEntityRegistry.GetZombie(z.id);
		mover.speed = entity ? entity->GetMineSimulationMoveSpeed() : z.moveSpeed;
		mover.slowFactor = entity ? entity->GetSimulationSlowMoveMultiplier() : 0.3f;
		mover.slow = z.slowRemaining;
		mover.stopped = std::max({z.frozenRemaining, z.butterRemaining, z.paralysisRemaining});
		if (guard && z.canBeChilled && z.slowImmunityRemaining < kEconomyHorizon)
			mover.futureSlowFactor = 1.0f - (1.0f - mover.slowFactor) * std::clamp(slowDuty[z.row], 0.0f, 1.0f);
		for (const auto& plant : snapshot.plants) {
			if (plant.row != z.row || !plant.canBeEaten) continue;
			if (z.isEating && plant.id == z.eatingPlantId) {
				// 正在吃的目标用剩余生命估算停留；控制到期后可继续，不永远锁在原地。
				const float biteDps = std::max(1.0f, entity ? entity->GetMineSimulationAttackDps() : z.attackDamage);
				mover.eating = plant.health / biteDps;
				mover.eating += std::min(mover.eating, std::max(0.0f, mover.slow - mover.stopped)) * 0.5f;
			}
			else if (plant.x + kForecastContactDistance < z.x)
				mover.stopX = std::max(mover.stopX, plant.x + kForecastContactDistance);
		}
		return mover;
	};
	std::array<std::vector<EconomyMover>, 6> rowGuards;
	for (const auto& z : snapshot.zombies) {
		const Zombie* entity = mEntityRegistry.GetZombie(z.id);
		if (z.mindControlled || !entity || !entity->HasHead() || dynamic_cast<const IceWorkerZombie*>(entity)
			|| z.x < frontX[z.row] - 100.0f) continue;
		rowGuards[z.row].push_back(makeMover(z, true));
	}
	// 先预测双方位置与承伤，再对存活期间的收入计入可支付爆炸风险。
	auto expectedIncome = [&](int row, const EconomyMover& worker, const std::vector<EconomyMover>& guards,
		float remainingProduction, float amount, int addedGuards, int workerID, float* blastLoss, float* cover) {
		float adjacentFire = 0.0f;
		for (int otherRow = std::max(0, row - 1); otherRow <= std::min(mRows - 1, row + 1); ++otherRow) {
			if (otherRow == row) continue;
			const bool nearbyTarget = std::any_of(snapshot.zombies.begin(), snapshot.zombies.end(), [&](const auto& z) {
				return !z.mindControlled && z.row == otherRow && std::abs(z.x - worker.x) < kEconomySplashReach;
			});
			if (nearbyTarget) adjacentFire += directSplash[otherRow] / 3.0f;
		}
		const auto survival = ForecastEconomySurvival(worker, guards, directDps[row], adjacentFire, directSplash[row],
			slowDuty[row], splashSlowDuty[row], slowDuration[row]);
		if (cover) *cover = survival.cover;
		auto incomeUntil = [&](float time) {
			return static_cast<float>(IceProduction::Forecast(remainingProduction, amount,
				std::max(0.0f, time - worker.stopped)));
		};
		const float income = incomeUntil(survival.life);
		float worstLoss = 0.0f;
		for (const auto& blast : economyBlasts) {
			const float reach = blastReach(blast, row);
			if (reach < 0.0f || (blast.committed && blast.ready < worker.spawnAt)) continue;
			float impact = std::max(0.0f, blast.ready - worker.spawnAt) + (blast.committed ? 0.0f : 1.0f);
			// 跟进延迟、减速和啃食也会改变进入爆区的时间，不再按固定速度外推。
			if (!blast.committed) while (impact < survival.life
				&& std::abs(survival.PositionAt(worker.spawnAt + impact) - blast.x) > reach)
				impact += kEscortForecastStep;
			if (impact >= survival.life || std::abs(survival.PositionAt(worker.spawnAt + impact) - blast.x) > reach) continue;
			const float safeIncome = incomeUntil(impact);
			int collateral = addedGuards;
			for (const auto& z : snapshot.zombies) {
				if (z.id == workerID || z.mindControlled || blastReach(blast, z.row) < 0.0f) continue;
				const float projectedX = std::max(frontX[z.row], z.x - z.moveSpeed * (worker.spawnAt + impact));
				if (std::abs(projectedX - blast.x) <= blastReach(blast, z.row)) ++collateral;
			}
			const float risk = blast.committed ? 1.0f
				: std::min(kMaximumBlastRisk, kUnusedBlastRisk + collateral * kCrowdedBlastRisk);
			worstLoss = std::max(worstLoss, (income - safeIncome) * risk);
		}
		if (blastLoss) *blastLoss = worstLoss;
		return income - worstLoss;
	};
	for (const auto& z : snapshot.zombies) {
		const auto* worker = dynamic_cast<const IceWorkerZombie*>(mEntityRegistry.GetZombie(z.id));
		if (!worker || z.mindControlled) continue;
		float cover = 0.0f;
		const float income = expectedIncome(z.row, makeMover(z, false), rowGuards[z.row],
			worker->GetIceRemaining(), worker->GetNextIceYield(), 0, z.id, nullptr, &cover);
		s.predictedProduction += income;
		workerValue[z.row] += income;
		++workers[z.row];
		// 老工人的产能只有在前排撑得住时可兑现，不能一味追加新工人。
		guardNeed[z.row] += std::max(0.0f, dps[z.row] * (25.0f - cover))
			* worker->GetNextIceYield() / IceProduction::MaximumYield;
	}
	const bool workerUnlocked = std::find(mSpawnZombieList.begin(), mSpawnZombieList.end(),
		ZombieType::ZOMBIE_ICE_WORKER) != mSpawnZombieList.end()
		&& isUnlocked(ZombieType::ZOMBIE_ICE_WORKER);
	ColdStorageStrategy::SplashField splashField;
	splashField.directDps = directDps;
	splashField.directSlowDuty = slowDuty;
	splashField.slowDuration = slowDuration;
	splashField.targetRight = SCENE_WIDTH;
	// 只有同路索敌、跨路溅射的西瓜会产生这里的引火外部损失；不能把三线射手也当成西瓜。
	for (const auto& p : snapshot.plants) {
		const Plant* plant = mEntityRegistry.GetPlant(p.id);
		if (!plant) continue;
		const auto type = plant->GetPlacementType();
		if (type != PlantType::PLANT_MELONPULT && type != PlantType::PLANT_WINTERMELON) continue;
		splashField.melonDps[p.row] += p.attackDps;
		splashField.melonSlowDuty[p.row] += p.slowApplicationsPerSecond * p.slowDuration;
		if (splashField.plantX[p.row] == 0 || p.x < splashField.plantX[p.row]) splashField.plantX[p.row] = p.x;
	}
	std::vector<ColdStorageStrategy::SplashUnit> formation;
	for (const auto& z : snapshot.zombies) {
		const Zombie* entity = mEntityRegistry.GetZombie(z.id);
		if (z.mindControlled || !entity || !entity->HasHead()) continue;
		const auto mover = makeMover(z, false);
		ColdStorageStrategy::SplashUnit u;
		u.row = z.row; u.x = mover.x; u.speed = mover.speed; u.health = mover.health;
		u.stopped = mover.stopped; u.eating = mover.eating; u.slow = mover.slow;
		u.slowFactor = mover.slowFactor; u.stopX = mover.stopX;
		u.boundsOffset = z.bounds.x - z.x; u.boundsWidth = z.bounds.width;
		u.canBeChilled = z.canBeChilled; u.slowImmunity = z.slowImmunityRemaining;
		u.value = static_cast<float>(GetZombieIceCost(entity->mZombieType));
		u.purchaseCost = u.value;
		u.smashSeconds = entity->GetMineSimulationSmashSeconds();
		u.blastAnchorOffset = entity->GetPosition().x - z.x;
		u.economic = entity->mZombieType == ZombieType::ZOMBIE_ICE_WORKER;
		if (const auto* worker = dynamic_cast<const IceWorkerZombie*>(entity))
			u.value += expectedIncome(z.row, mover, rowGuards[z.row], worker->GetIceRemaining(), worker->GetNextIceYield(), 0, z.id, nullptr, nullptr);
		else if (z.x >= frontX[z.row] - 100.0f)
			u.value += kEscortIncomeShare * workerValue[z.row] * u.health / std::max(1.0f, escort[z.row]);
		formation.push_back(u);
	}
	// 每次采样按兵种缓存纯数值；不把资源/Animator 带给后台线程，也不猜未来随机步态。
	std::map<ZombieType,ZombieMovementRules::SpeedRange> spawnMovement;
	// 待购单位沿用经营推演的接触近似；每次付款后立即加入基线，后续选兵不会忽略队友。
	auto projectMovementCurve = [&](ColdStorageSearch::Unit& unit, ZombieType type) {
		unit.movementCurve=GameDataManager::GetInstance().GetZombieBirthMovement(type).positionCurve;
		unit.movementCurveBase=IsRoofBackground() ? GetRoofSlopeEndX()-unit.movementCurve.innerAt : CELL_INITALIZE_POS_X;
		unit.movementCurveReference=unit.body.x;
	};
	auto newSplashUnit = [&](ZombieType type, int row, float delay) {
		ColdStorageStrategy::SplashUnit u;
		u.row = row; u.x = SCENE_WIDTH + 40.0f;
		u.speed = kWorkerForecastSpeed * Assault(type).speed;
		auto motion = spawnMovement.find(type);
		if (motion == spawnMovement.end()) motion = spawnMovement.emplace(type,GameDataManager::GetInstance().GetZombieBirthMoveSpeeds(type)).first;
		if (motion->second.valid) u.speed = motion->second.speed[1]; // 已含品种自身倍率，不能再乘旧 Assault 近似。
		const auto vitals=ZombieBirthVitalsRules::Scaled(ZombieBirthVitalsRules::Get(type),GetZombieHpMultiplier(),
			mHxyModeEnabled ? ZombieBirthVitalsRules::HxyArmorHealthMultiplier : 1.0);
		u.health = static_cast<float>(vitals.Total()); u.value = static_cast<float>(GetZombieIceCost(type));
		u.purchaseCost = u.value;
		u.smashSeconds = Assault(type).smashSeconds;
		u.economic = type == ZombieType::ZOMBIE_ICE_WORKER;
		u.spawnAt = delay; u.stopX = frontX[row] + kForecastContactDistance;
		if (type == ZombieType::ZOMBIE_ICE_WORKER)
			u.value += IceProduction::Forecast(IceProduction::Interval, IceProduction::InitialYield, kEconomyHorizon);
		return u;
	};
	auto collateral = [&](const std::vector<ColdStorageStrategy::SplashUnit>& additions) {
		return ColdStorageStrategy::ForecastSplashExternality(splashField, formation, additions);
	};
	std::vector<ColdStorageStrategy::BlastThreat> blastThreats;
	for (const auto& blast : economyBlasts) {
		ColdStorageStrategy::BlastThreat threat;
		threat.x = blast.x; threat.ready = blast.ready; threat.damage = blast.damage;
		threat.committed = blast.committed;
		threat.usesObjectX = true; // 毁灭的圆/判定矩形也基于僵尸对象原点，不是其实际碰撞箱中心
		threat.reach.fill(-1.0f);
		for (int row = 0; row < mRows; ++row) threat.reach[row] = blastReach(blast, row);
		blastThreats.push_back(threat);
	}
	auto blastRisk = [&](const std::vector<ColdStorageStrategy::SplashUnit>& additions) {
		auto combined = formation;
		combined.insert(combined.end(), additions.begin(), additions.end());
		return ColdStorageStrategy::ForecastBlastRisk(combined, formation.size(), blastThreats, slowDuty, SCENE_WIDTH);
	};
	// 学习分支只搜索当前可以买到的自由序列；所有扣款/出生仍提交正式 Board 队列。
	if (const auto* weights = learnedWeights) {
		ColdStorageSearch::Snapshot search;
		search.observedRiskEnabled = !GameAPP::mAutoTestMode || TestDriver::GetInstance().CommanderObservedRisk();
        search.reuseRawWorlds = !GameAPP::mAutoTestMode || TestDriver::GetInstance().CommanderRawWorldCache();
        search.traceEconomy = GameAPP::mAutoTestMode && TestDriver::GetInstance().CommanderForecastTrace();
		search.traceCombat = GameAPP::mAutoTestMode && TestDriver::GetInstance().CommanderCombatTrace();
		search.fuelAwarePlantern = !GameAPP::mAutoTestMode || TestDriver::GetInstance().CommanderFuelAwareLamp();
		search.goldenRightX=GetIceTrailRightX();
		search.goldenLeftLimit=IsRoofBackground() ? GetRoofSlopeEndX() : GoldenIceRules::LeftLimit;
		for (int row=0;row<static_cast<int>(search.goldenTrails.size());++row) {
			search.goldenAllowedRows[row]=row<mRows && !IsPoolRow(row);
			search.goldenTrails[row]={GetGoldenIceTrailMinX(row),GetGoldenIceTrailTimeRemaining(row)};
		}
		search.impWalkSpeed=GameDataManager::GetInstance().GetZombieBirthMoveSpeeds(ZombieType::ZOMBIE_IMP).speed[1];
		search.roofThrow = IsRoofBackground();
		const int requestedVersion = ColdStoragePolicy::SearchVersion();
		search.searchVersion = requestedVersion;
		search.resumePortfolio = resumePortfolio;
		search.productionCalibration = ColdStoragePolicy::ProductionModel();
		search.observedResponse = mColdStorageResponse.BuildForecast(s.elapsed);
        // 非气象站雾场尚无逐步公共视野投影；保留原风险世界，不把雾后坐标用于习惯收益。
        if(SupportsFogWeather() && !IsWeatherStation()) search.observedResponse.profiles.clear();
		search.stateModel = ColdStoragePolicy::AdaptiveModel();
		search.netEconomy = ColdStoragePolicy::NetEconomy();
		search.anticipateEconomy = ColdStoragePolicy::AnticipateEconomy();
		search.opponentWeight = ColdStoragePolicy::OpponentWeight();
		search.sunIceValue = static_cast<float>(kLargeOrderIce)/kLargeOrderSun;
		auto plantCapital = [&](const Plant* entity) {
			const auto type = entity->GetPlacementType();
			const float price = GetPlantIceCost(type)+std::max(0,GameDataManager::GetInstance().GetPlantSunCost(type))*search.sunIceValue;
			return price*std::clamp(static_cast<float>(entity->mPlantHealth)/std::max(1,entity->mPlantMaxHealth),0.0f,1.0f);
		};
		search.noProgressSeconds = s.plantKillIdleSeconds;
		search.troopNoKillSeconds = s.troopNoKillSeconds;
		search.defenseWave = s.decisions;
		search.budget = s.enemyIce;
		search.weatherStation=IsWeatherStation();
        search.fogLeftColumn=GetEffectiveFogLeftColumn();
		if(search.weatherStation) {
			search.stationWave=mCurrentWave;
			search.station=mWeatherStation; search.stationCharge=mNightRoofChargeCycle.Charge(); search.stationOvercharge=mNightRoofChargeCycle.Overcharge();
			search.stationChargePhase=static_cast<int>(mNightRoofChargeCycle.Phase()); search.stationWarning=mNightRoofChargeCycle.Timer();
			search.stationRow=mNightRoofChargeRow; search.stationHijackerID=mNightRoofHijackerID; search.stationGuideID=mNightRoofChargeGuideID;
			search.stationSelectionAttempted=mNightRoofHijackerSelectionAttempted; search.stationGuided=mNightRoofChargeGuided;
			search.stationJammed=mWeatherPanelInterferenceTimer;
            for(int r=0;r<mRows;++r) for(int c=0;c<mColumns;++c) search.stationFogAlpha[r*mColumns+c]=GetFogCellAlpha(r,c);
			search.sampledRainPlant=GetPlantRainActionSpeedMultiplier(); search.sampledRainZombie=GetZombieRainSpeedMultiplier();
			for(int rain=0;rain<4;++rain) { search.rainZombie[rain]=ForecastZombieRainMultiplier(static_cast<RainIntensity>(rain)); search.rainPlant[rain]=ForecastPlantRainMultiplier(static_cast<RainIntensity>(rain)); }
		}
		search.experiencedFormations=!TestDriver::GetInstance().IsActive() || TestDriver::GetInstance().CommanderExperiencedFormations();
		search.precisionReady = CanUseColdStoragePrecisionStrike();
		search.precisionTargetLimit = ColdStorageSkillRules::StrikeTargetLimit;
		// 兵种按下一波开放，技能却要求已真实推进到解锁波；只预测这一步的付费机会，仍允许等待。
		// 不授予提前施法资格，也不要求购买某种兵；整支队伍和未来技能费用由搜索共用钱包比较。
		search.precisionUnlockAfterPurchase = !search.precisionReady
			&& (MiniGame::IsBrawl(mLevel) || IsWeatherStation() || (mLevel>=ColdStorageSkillRules::StrikeUnlockLevel && mLevel<=90))
			&& s.decisions+1==ColdStorageSkillRules::StrikeUnlockWave
			&& s.strikeCooldownRemaining<=0 && s.strikeTargetID<0
			&& std::any_of(mSpawnZombieList.begin(),mSpawnZombieList.end(),[&](ZombieType type) {
				const int cost=GetZombieIceCost(type);
				return isUnlocked(type) && cost>0 && cost<=s.enemyIce-ColdStorageSkillRules::StrikeIceCost;
			});
		if(search.precisionUnlockAfterPurchase) {
			// 后台从当前采样到采购仍有计算等待；采购后正式复查再启动下一轮计算，最后才开始共用时长的瞄准。
			// 新兵在场/在途后下一轮恢复常规预算，不把当前空场恢复预算误当作未来每轮的固定成本。
			// 这里使用1倍速预算基准；实际提交会除以倍速，换回游戏秒时倍率抵消，不能再乘一次。
			double currentBaseBudgetMs=kPlanningWallBudgetMs;
			const double scale=std::max(1.0f,DeltaTime::GetTimeScale());
			if(background && resumePortfolio && s.planningTimeLimited && GetColdStorageHostileCount()==0 && s.pending.empty())
				currentBaseBudgetMs=std::min(kPlanningRecoveryBudgetMs,std::max(kPlanningWallBudgetMs,s.planningBudgetMs*scale)*2);
			search.precisionUnlockAimStartSeconds=std::max(kStagingRecheck,s.decisionRemaining)
				+static_cast<float>(background ? (currentBaseBudgetMs+kPlanningWallBudgetMs)/1000 : 0);
		}
		search.pendingPrecisionID = std::max(0,s.strikeTargetID);
		search.pendingPrecisionAdditionalIDs = s.strikeAdditionalTargetIDs;
		search.pendingPrecisionRemaining = s.strikeAimRemaining;
		search.discountRemaining = s.discountRemaining;
		search.interferenceAvailable = SupportsTemporalInterference();
		search.interferenceRemaining = s.interferenceRemaining;
		search.interferenceReady = s.interferenceCooldownRemaining;
		search.rows = mRows; search.columns = mColumns; search.cellWidth = CELL_COLLIDER_SIZE_X; search.cellHeight = CELL_COLLIDER_SIZE_Y;
		search.gridLeft = GetCellCenterPosition(0,0).x-CELL_COLLIDER_SIZE_X*.5f;
        search.watersideHazards=SupportsWatersideFlood();
        for(int row=0;row<mRows;++row) for(int col=0;col<mColumns;++col) {
            search.waterCells[row*mColumns+col]=IsPoolSquare(row,col);
            search.potCells[row*mColumns+col]=RequiresFlowerPotAt(row,col) || IsWatersideStoneSquare(row,col);
        }
        PlantDefenseMonteCarlo::Config impactConfig;
        ConfigureMonteCarloPlantImpactConfig(impactConfig,1,1,JackBoxRules::BoxDamage,JackBoxRules::BoxRadius);
        search.pumpkinProtectionCells=impactConfig.pumpkinProtectionCellRadius;
        search.pumpkinDamageMultiplier=impactConfig.pumpkinImpactDamageMultiplier;
        for(int row=0;row<mRows;++row) {
            search.rowY[row]=GetCellCenterPosition(row,0).y;
            for(int col=0;col<mColumns;++col) search.cellY[row*mColumns+col]=GetCellCenterPosition(row,col).y;
        }
		for(const auto& weak:mLadders) if(const auto ladder=weak.lock()) {
			if(ladder->IsActive()) search.ladders.push_back({ladder->mRow,ladder->mColumn});
		}
		search.supplyRemaining = s.supplyRemaining; search.supplyInterval = kSupplySeconds; search.supplyIce = kSupplyIce;
		search.recoveryReserve = ColdStorageState::RecoveryReserveIce;
		search.deploymentCapital=GetColdStorageDeploymentCapital();
		search.deploymentOccupied=GetColdStorageHostileCount()+static_cast<int>(s.pending.size());
		search.capacity = std::max(0,ColdStorageDeploymentRules::Capacity(search.deploymentCapital)-search.deploymentOccupied);
		// 观望时长不能把负收益方案变成必选项，否则成型防线会诱发周期性单兵送死。
		// 唯一例外是下方确有后续兵种可解锁、且能支付整条解锁路径的合法小额探路。
		search.allowWait = true;
		// 波次由付费派兵推进。只评当前卡池会在弱兵被克制时永久观望，错失下一档能力。
		// 解锁可能相隔不止一波；把到下一档的最低出兵成本算全，避免开局停在空白解锁波。
		s.unlockProbe = false;
		if (!allUnitsUnlocked) {
			// 后续兵价只用于保留现在已能资助的资本；空场探路仍须提交真实付费兵，不靠设备刷波次。
			int probeCost = kMaxIce;
			for (auto type : mSpawnZombieList) {
				bool compatible=false;
				for(int row=0;row<mRows;++row) compatible|=IsSpawnRowCompatible(type,row);
				if (compatible && IsColdStorageZombieUnlocked(type))
					probeCost = std::min(probeCost,GetZombieIceCost(type));
			}
			if (probeCost > 0 && probeCost<kMaxIce) for (auto type : mSpawnZombieList) {
				// 等待游戏时间不能靠付费刷波跳过，不为尚未到时的增援强制探路。
				if(s.elapsed<GetColdStorageUnlockSeconds(type)) continue;
				const int wavesNeeded = GetColdStorageUnlockWave(type) - (s.decisions + 1);
				if (wavesNeeded > 0 && static_cast<long long>(wavesNeeded)*probeCost + GetZombieIceCost(type)
					+ ColdStorageState::RecoveryReserveIce <= s.enemyIce) {
					bool compatible=false;
					for(int row=0;row<mRows;++row) compatible|=IsSpawnRowCompatible(type,row);
					if(compatible) search.fundableUnlockTroopCost=std::max(search.fundableUnlockTroopCost,GetZombieIceCost(type));
				}
			}
			s.unlockProbe=search.fundableUnlockTroopCost>0 && s.pending.empty() && GetColdStorageHostileCount()==0;
			if (s.unlockProbe) search.allowWait = false;
		}

		search.rightEdge = SCENE_WIDTH;
		search.danceBeatSeconds=(mBoardFrame%(12*23))/60.0f;
		for (const int id:mEntityRegistry.GetAllBulletIDs()) {
			const auto* bullet=mEntityRegistry.GetBullet(id);
            if(bullet && bullet->IsActive() && bullet->mBulletType==BulletType::BULLET_SLUDGE && bullet->GetVelocityX()<0)
                search.sludgeRays.push_back({bullet->mRow,bullet->GetPosition().x,0,bullet->GetSludgeTravelRemaining(),static_cast<float>(bullet->GetBulletDamage())});
            if(bullet && bullet->IsActive() && bullet->mBulletType==BulletType::BULLET_PRESSURE
                && bullet->GetVelocityX()<0)
                search.pressureRays.push_back({bullet->mRow,bullet->GetPosition().x,0,static_cast<float>(bullet->GetBulletDamage())});
			if (bullet && bullet->IsActive() && bullet->mBulletType==BulletType::BULLET_THUNDER_SEED)
				search.thunderRays.push_back({bullet->GetPosition().x,bullet->mRow,bullet->mPlantDamageOrigin});
            if(bullet && bullet->IsActive() && bullet->mBulletType==BulletType::BULLET_RAIN_BAMBOO)
                search.bambooRays.push_back({bullet->GetPosition().x,bullet->mRow,bullet->mPlantDamageOrigin,bullet->GetBambooHitIDs()});
            if(bullet && bullet->IsActive() && bullet->mBulletType==BulletType::BULLET_FLOOD_MORTAR && !bullet->GetFloodCharmed())
                search.floodShots.push_back({bullet->mRow,static_cast<int>(std::floor((bullet->GetLobTarget().x-search.gridLeft)/search.cellWidth)),
                    std::max(0.0f,bullet->GetLobDuration()-bullet->GetLobElapsed()),static_cast<float>(bullet->GetBulletDamage())});
			if(bullet && bullet->IsActive() && bullet->mBulletType==BulletType::BULLET_BASKETBALL && bullet->IsLobbedMotion()) {
				const int column=static_cast<int>(std::floor((bullet->GetLobTarget().x-search.gridLeft)/search.cellWidth));
				if(column>=0 && column<search.columns) search.basketballs.push_back({bullet->mRow,column,
					std::max(0.0f,bullet->GetLobDuration()-bullet->GetLobElapsed()),static_cast<float>(bullet->GetBulletDamage())});
			}
		}
		// 清洁车是共同战斗规则，不能因候选搜索版本不同而从局面中消失。
		for (int id : mEntityRegistry.GetAllMowerIDs()) {
			const Mower* mower = mEntityRegistry.GetMower(id);
			if (!mower || !mower->IsActive()) continue;
			const auto bounds = mower->GetColliderComponent()->GetBoundingBox();
			search.mowers.push_back({mower->mRow,bounds.x,bounds.w,mower->mSpeed,mower->mState == MowerState::MOVING,true,bounds.y,bounds.h});
		}
		search.houseX = GetCellCenterPosition(0, 0).x - 120;
		search.playerSun = mSun; search.playerIce = s.playerIce;
		search.playerSunLimit = MAX_SUN; search.playerIceLimit = kMaxIce;
		search.incomingIce = s.orderIce; search.incomingIceAt = s.orderRemaining;
		// 只从真实卡槽和当前合法格读取周转能力；不偷看陪练策略，也不给正式玩家免费资源。
		if (search.anticipateEconomy) {
			search.shop = {{kSmallOrderSun,kSmallOrderIce,kSmallOrderDelay},{kLargeOrderSun,kLargeOrderIce,kLargeOrderDelay}};
			if (mCardSlotManager) for (const Card* card : mCardSlotManager->GetCards()) {
				if (!card || card->GetGameplayPlantType() != PlantType::PLANT_MARIGOLD || card->GetSunCost() >= 0) continue;
				ColdStorageSearch::SunExchange exchange;
				exchange.sunGain = -card->GetSunCost(); exchange.iceCost = GetPlantIceCost(card->GetGameplayPlantType());
				exchange.ready = (card->GetCooldownTimer() / cardRecharge(card)); exchange.recharge = (card->GetCooldownTime() / cardRecharge(card));
				for (int row = 0; row < mRows; ++row) for (int col = 0; col < mColumns; ++col)
					if (CanPlantAt(card->GetGameplayPlantType(),row,col)) exchange.cells.push_back({row,col});
				if (!exchange.cells.empty()) search.exchanges.push_back(std::move(exchange));
			}
		}
		// 一个卡槽只代表一张可用反制牌，合法格位是替代落点，不能凭空复制次数。
		int source = 0;
		const int coffeeSource = hasCoffee ? source++ : -1;
		auto addCounter = [&](const EconomyBlast& blast, int id, int sun, int ice, float recharge, bool targeted) {
			ColdStorageSearch::Counter counter;
			counter.source = id; counter.sunCost = sun; counter.iceCost = ice;
			counter.recharge = recharge; counter.targeted = targeted;
			counter.windup = blast.type == PlantType::PLANT_COBCANNON ? CobCannon::GetSimulationShotWindup() : targeted ? 1.7f : 1.0f;
			if (blast.type == PlantType::PLANT_CHERRYBOMB) counter.windup = CherryBomb::GetMinimumChargeDuration();
			if (blast.type == PlantType::PLANT_DOOMSHROOM)
				counter.windup = DoomShroom::GetChargeDuration()+(doomNeedsCoffee ? CoffeeBean::GetFullWakeDelay() : 0);
			counter.blast.x = blast.x; counter.blast.ready = blast.ready; counter.blast.damage = blast.damage;
			counter.blast.committed = blast.committed;
			counter.blast.usesObjectX = true;
			counter.blast.requiresGroundTarget = targeted || blast.type == PlantType::PLANT_POTATOMINE;
			counter.blast.pressureAshReduction = blast.type != PlantType::PLANT_SQUASH;
			// 观察模型另带正式形状；旧伤害reach保持原样，未知工具不能借宽包络制造局部经验。
			using ColdStorageResponse::AreaKind;
			const auto responseKind=blast.type==PlantType::PLANT_CHERRYBOMB ? AreaKind::Cherry
				: blast.type==PlantType::PLANT_JALAPENO ? AreaKind::Jalapeno
				: blast.type==PlantType::PLANT_DOOMSHROOM ? AreaKind::Doom
				: blast.type==PlantType::PLANT_COBCANNON ? AreaKind::Cob : AreaKind::Unknown;
			counter.blast.responseArea={responseKind,blast.row,blast.x,GetRowCenterYAtX(blast.row,blast.x)};
			counter.ladderClearRow=blast.row;
			counter.ladderClearRadius=blast.type==PlantType::PLANT_DOOMSHROOM ? 3
				: blast.type==PlantType::PLANT_CHERRYBOMB || blast.type==PlantType::PLANT_COBCANNON ? 1 : -1;
			counter.clearsLadderRow=blast.type==PlantType::PLANT_JALAPENO;
			counter.blast.reach.fill(-1);
			for (int row = 0; row < mRows; ++row) counter.blast.reach[row] = blastReach(blast,row);
			if (blast.type == PlantType::PLANT_DOOMSHROOM && doomNeedsCoffee && !blast.committed) {
				counter.sharedSource = coffeeSource; counter.sharedReady = coffeeWait; counter.sharedRecharge = coffeeRecharge;
			}
			search.counters.push_back(counter);
		};
		if (mCardSlotManager) for (const Card* card : mCardSlotManager->GetCards()) {
			if (!card) continue;
			const auto type = card->GetGameplayPlantType();
			if(type==PlantType::PLANT_BLOVER) {
                ColdStorageSearch::WindCounter wind;
                wind.source=source++; wind.sunCost=card->GetSunCost(); wind.iceCost=GetPlantIceCost(type);
                wind.ready=card->GetCooldownTimer()/cardRecharge(card); wind.recharge=card->GetCooldownTime()/cardRecharge(card);
                wind.windup=Blover::GetForecastBlowDelay(); wind.house=card->GetBloverDirection()==WindDirection::TOWARD_HOUSE;
                // 后台只选一个当前合法空格；真实占位和付款在每次释放前复核。
                for(int row=0;row<mRows;++row) for(int col=0;col<mColumns;++col)
                    if(CanPlantAt(type,row,col)) wind.cells.push_back({row,col});
                wind.deployment.health=GameDataManager::GetInstance().GetPlantSimulationProfile(type).baseHealth;
                wind.deployment.maximumHealth=wind.deployment.initialHealth=wind.deployment.health;
                wind.deployment.reward=PlantKillIce(GetPlantIceCost(type),s.difficulty);
                wind.deployment.assetValue=wind.iceCost+wind.sunCost*search.sunIceValue;
                wind.deployment.boundsX=wind.deployment.boundsY=-30; wind.deployment.boundsWidth=wind.deployment.boundsHeight=65;
                if(!wind.cells.empty()) search.windCounters.push_back(wind);
                continue;
            }
            if (!IsInstantBlast(type) && type != PlantType::PLANT_SQUASH) continue;
			const bool doom = type == PlantType::PLANT_DOOMSHROOM && doomNeedsCoffee;
			if (doom && !hasCoffee) continue;
			const int id = source++;
			// 当前满格不代表未来安全：战损、精准清除或玩家主动腾位后仍能使用同一卡槽反制。
			for (int row = 0; row < mRows; ++row) for (int col = 0; col < mColumns; ++col) if (CanForecastCounterAt(type,row,col)) {
				addCounter({type,row,GetCellCenterPosition(row,col).x,std::max((card->GetCooldownTimer() / cardRecharge(card)),doom ? coffeeWait : 0.0f),false},
					id,card->GetSunCost() + (doom ? coffeeSun : 0),GetPlantIceCost(type) + (doom ? GetPlantIceCost(PlantType::PLANT_INSTANT_COFFEE) : 0),
					(card->GetCooldownTime() / cardRecharge(card)),type == PlantType::PLANT_SQUASH);
				auto& counter = search.counters.back();
				counter.cellRow = row; counter.cellColumn = col;
				counter.observedSourceKey = GetColdStorageObservedSourceKey(*card);
				// 是否能铲由推演中当前占位决定：原炮死亡后补出的单格玉米可以合法让位。
				counter.shovelAllowed = true;
				if (IsInstantBlast(type)) {
					counter.deploymentHealth = static_cast<float>(GameDataManager::GetInstance().GetPlantSimulationProfile(type).baseHealth);
					counter.deploymentReward = search.searchVersion == 2 ? static_cast<float>(PlantKillIce(GetPlantIceCost(type),s.difficulty)) : 0;
					counter.deploymentAssetValue = GetPlantIceCost(type)+card->GetSunCost()*search.sunIceValue;
					counter.clearsCell = type == PlantType::PLANT_DOOMSHROOM;
					counter.craterSeconds = counter.clearsCell ? Crater::CRATER_DURATION : 0;
					if (doom) counter.vulnerableSeconds = CoffeeBean::GetFullWakeDelay();
				}
			}
		}
		// 从当前实战卡槽采集可能的建设，不读取陪练脚本或未来随机结果。
		// 常规单格补种与显式双玉米升级各自检查资格；不全局开放未知升级卡的预测。
		if (ColdStoragePolicy::AnticipateBuilding() && mCardSlotManager) {
			// 卡槽来源仍各自共享冷却；只为明确选择的真玉米/炮牌打开这条升级链。
			const bool kernelCardSelected=std::any_of(mCardSlotManager->GetCards().begin(),mCardSlotManager->GetCards().end(),[](const Card* card) {
				return card && card->GetPlantType()==PlantType::PLANT_KERNELPULT;
			});
			const bool cobCardSelected=std::any_of(mCardSlotManager->GetCards().begin(),mCardSlotManager->GetCards().end(),[](const Card* card) {
				return card && card->GetPlantType()==PlantType::PLANT_COBCANNON;
			});
			if(cobCardSelected) for(const auto& [row,x]:CobForecastAimPoints(snapshot)) search.cobAimPoints.push_back({row,x});
			int source = 0;
			for (const Card* card : mCardSlotManager->GetCards()) {
				if (!card) continue;
				const auto type = card->GetGameplayPlantType();
				const auto& profile = GameDataManager::GetInstance().GetPlantSimulationProfile(type);
				const bool cob=card->GetPlantType()==PlantType::PLANT_COBCANNON;
				const bool kernel=card->GetPlantType()==PlantType::PLANT_KERNELPULT;
				if (((!profile.persistent && type != PlantType::PLANT_ICESTORAGENUT) || !profile.futurePlantable || profile.supportOnly || IsUpgradePlantType(type)) && !cob) continue;
				if (type == PlantType::PLANT_SPIKEWEED
					|| card->GetSunCost() < 0 || (profile.daytimeDormant && !GameAPP::GetInstance().GetBackgroundIsNight(mBackGround))) continue;
				const bool lotus = type == PlantType::PLANT_DAWNLOTUS;
				const bool lamp = IsWeatherStation() && type == PlantType::PLANT_PLANTERN;
				if (!cob && !lotus && !lamp && profile.magneticSearchRadiusInCells<=0 && type!=PlantType::PLANT_MAGNETSHROOM && profile.attackDps <= 0 && profile.sunPerSecond <= 0 && profile.baseHealth < 1000) continue;
				const int id = source++;
				for (int row = 0; row < mRows; ++row) for (int col = 0; col < mColumns; ++col)
					if (cob ? CanForecastCobUpgradeAt(row,col,kernelCardSelected)
						: kernel && cobCardSelected ? CanForecastKernelAfterVacancyAt(row,col)
						: CanPlantAt(type,row,col) || CanForecastReplacementAt(type,row,col)) {
					ColdStorageSearch::Construction future;
					future.source = id; future.sunCost = card->GetSunCost(); future.iceCost = GetPlantIceCost(type);
					future.ready = (card->GetCooldownTimer() / cardRecharge(card)); future.recharge = (card->GetCooldownTime() / cardRecharge(card));
					future.firstSunDelay = profile.firstSunDelay;
					if (type == PlantType::PLANT_ELITE_SCAREDYSHROOM) {
						future.remainingUses = std::max(0,GetEliteScaredyShroomTotalPlantLimit()-GetEliteScaredyShroomsPlanted());
						future.quotaGroup = 0; // 本卡和模仿者共享本关累计名额。
						future.simultaneousLimit = GetEliteScaredyShroomPlantLimit();
					}
					auto& p = future.plant;
					p.actualType=static_cast<int>(card->GetPlantType()==PlantType::PLANT_IMITATER ? PlantType::PLANT_IMITATER : type);
					p.cobBaseEligible=kernel;
					p.footprintColumns=cob ? 2 : 1;
					if(kernel || cob) for(int n=0;n<(cob ? 2 : 1);++n) {
						if(const Plant* support=GetUnderPlantAt(row,col+n)) future.requiredSupportIDs[n]=support->mPlantID;
					}
					if(cob) {
						future.requiredBaseKind=static_cast<int>(PlantType::PLANT_KERNELPULT);
						future.cob={CobCannon::GetSimulationInitialReadySeconds(),profile.cobBlastCooldown,
							CobCannon::GetSimulationShotWindup(),CobCannon::GetSimulationFlightSeconds(),
							profile.cobBlastDamage,profile.cobBlastRadius,profile.cobBlastRowRadius};
					}
					p.row = row; p.column = col; p.x = GetCellCenterPosition(row,col).x;
                    p.y=GetCellCenterPosition(row,col).y; p.boundsX=p.boundsY=-30; p.boundsWidth=p.boundsHeight=65;
					if(cob) {p.boundsY=-35;p.boundsWidth=140;p.boundsHeight=80;}
					p.layer = type == PlantType::PLANT_PUMPKINSHELL ? 2 : 1;
					p.maximumHealth = static_cast<float>(profile.baseHealth);
					p.health = static_cast<float>(profile.baseHealth); p.dps = profile.attackDps; p.sunPerSecond = profile.sunPerSecond;
					p.assetValue = future.iceCost+future.sunCost*search.sunIceValue;
					if (type == PlantType::PLANT_ICESTORAGENUT) ProjectIceStorageNut(p);
                    if(lamp) {
                        p.plantern=true; p.lightFuel=PlanternRules::InitialFuel; p.lightGear=PlanternGear::LOW;
                        p.lightIntakeLimit=GetMistFuelWaveBudget()*mPerkManager.GetMistFuelMultiplier();
                        for(int r=0;r<mRows;++r) for(int c=0;c<mColumns;++c)
                            p.illumination[r*mColumns+c]=PlanternRules::Illumination(p.lightGear,r-row,c-col);
                    }
					// 新版完整预测这笔交易：玩家付费造出且随后被消灭，才在推演中结算预期返冰。
					// 这不会提前增加实际余额或允许预支购买；旧配置保留原来的零收益近似。
					p.reward = search.searchVersion == 2 || kernel || cob ? static_cast<float>(PlantKillIce(GetPlantIceCost(type),s.difficulty)) : 0;
					p.rowRadius = profile.attackRowRadius; p.multiTarget = profile.mineMultiTarget;
					p.around = profile.mineAttackShape == 2;
					p.range = CELL_COLLIDER_SIZE_X*(p.around ? 1.5f : static_cast<float>(profile.mineAttackRange));
					ProjectPlantAttack(p, type);
					if(p.thunder) p.thunderAttack.sampledRate=GetPlantRainActionSpeedMultiplier()
						*static_cast<float>(mPerkManager.GetPlantAttackSpeedMultiplier());
					if (type == PlantType::PLANT_ELITE_SCAREDYSHROOM) {
						p.growth = EliteScaredyShroom::InitialSimulationAttackGrowth(GameAPP::GetInstance().GetBackgroundIsNight(mBackGround));
						p.hitDamage = p.growth.Damage(); p.dps = p.hitDamage/p.growth.Interval();
					}
					p.slowRate = profile.slowApplicationsPerSecond; p.slowDuration = profile.slowDuration;
					p.stopDuty = profile.frozenApplicationsPerSecond*profile.frozenDuration + profile.butterApplicationsPerSecond*profile.butterDuration;
					if (lotus) {
						future.strike.ready = future.strike.recharge = DawnLotusRules::MaxEnergy/DawnLotusRules::NormalEnergyRate;
						future.strike.damage = DawnLotusRules::Damage; future.strike.splashDamage = DawnLotusRules::SplashDamage;
						future.strike.radius = CELL_COLLIDER_SIZE_X*DawnLotusRules::SplashRadiusCells;
					}
					search.construction.push_back(future);
				}
			}
		}
		for (const auto& p : snapshot.plants) {
			const Plant* entity = mEntityRegistry.GetPlant(p.id);
			if (!entity) continue;
			if (const auto* pineapple = dynamic_cast<const ColdPineapple*>(entity); pineapple && !pineapple->IsSquished() && !pineapple->IsBungeeTargeted()) {
				ColdStorageSearch::AttackAura aura;
				aura.plantID = p.id; aura.row = p.row; aura.column = p.column;
				aura.active = pineapple->GetActiveRemaining(); aura.cooldown = pineapple->GetCooldownRemaining();
				aura.duration = ColdPineappleRules::kDuration; aura.recharge = ColdPineappleRules::kCooldown;
				aura.iceCost = ColdPineappleRules::kIceCost; aura.bonus = 1;
				aura.automatic = pineapple->IsAutomatic();
				aura.blockedUntil = pineapple->GetShutdownTimeRemaining();
				if (pineapple->GetSleepState()) aura.blockedUntil = 10000;
				search.attackAuras.push_back(aura);
			}
			if (const auto* lotus = dynamic_cast<const DawnLotus*>(entity)) {
				if (!lotus->IsShutdown() && !lotus->IsActionPaused() && !lotus->IsBungeeTargeted())
					search.rowStrikes.push_back({p.id,lotus->GetChargeSecondsRemaining(),
						DawnLotusRules::MaxEnergy/lotus->GetEnergyRate(),static_cast<float>(DawnLotusRules::Damage),
						static_cast<float>(DawnLotusRules::SplashDamage),CELL_COLLIDER_SIZE_X*DawnLotusRules::SplashRadiusCells});
			}
			if (const auto* squash = dynamic_cast<const Squash*>(entity)) {
				if (squash->HasAppliedDamage()) continue;
				const Zombie* target = mEntityRegistry.GetZombie(squash->GetTargetZombieID());
				addCounter({PlantType::PLANT_SQUASH,p.row,target ? target->GetPosition().x : p.x,target ? 1.0f : 0.0f,target != nullptr},source++,0,0,10000,target == nullptr);
			} else if (IsInstantBlast(entity->GetPlacementType())) {
				const auto counterBegin = search.counters.size();
				const auto* doom = dynamic_cast<const DoomShroom*>(entity);
				const auto* cherry = dynamic_cast<const CherryBomb*>(entity);
				const auto* jalapeno = dynamic_cast<const Jalapeno*>(entity);
				const float committedRemaining = doom ? doom->GetExplosionTimeRemaining() : cherry ? cherry->GetExplosionTimeRemaining()
					: jalapeno ? jalapeno->GetExplosionTimeRemaining() : -1.0f;
				if (committedRemaining >= 0) {
					addCounter({entity->GetPlacementType(),p.row,p.x,committedRemaining,true},source++,0,0,10000,false);
					search.counters.back().plantID = p.id;
					search.counters.back().vulnerableSeconds = doom ? std::max(0.0f,committedRemaining-DoomShroom::GetChargeDuration()) : 0;
				} else if (!entity->GetSleepState()) {
					addCounter({entity->GetPlacementType(),p.row,p.x,1,true},source++,0,0,10000,false);
					search.counters.back().plantID = p.id;
				} else if (hasCoffee && CanPlantAt(PlantType::PLANT_INSTANT_COFFEE,p.row,p.column)) {
					addCounter({entity->GetPlacementType(),p.row,p.x,coffeeWait,false},source++,coffeeSun,GetPlantIceCost(PlantType::PLANT_INSTANT_COFFEE),10000,false);
					auto& counter = search.counters.back();
					counter.plantID = p.id; counter.stored = true;
					counter.vulnerableSeconds = CoffeeBean::GetFullWakeDelay();
					counter.windup = counter.vulnerableSeconds+DoomShroom::GetChargeDuration();
					counter.sharedSource = coffeeSource; counter.sharedReady = coffeeWait; counter.sharedRecharge = coffeeRecharge;
				}
				if (search.counters.size()>counterBegin) {
					auto& counter = search.counters.back();
					counter.blast.responseArea.y=entity->GetPosition().y;
					counter.clearsCell = entity->GetPlacementType() == PlantType::PLANT_DOOMSHROOM;
					counter.craterSeconds = counter.clearsCell ? Crater::CRATER_DURATION : 0;
				}
			} else if (p.cobBlastDamage > 0) {
				const int id = source++;
				// 本体接口返回到爆炸的总余时；候选就绪应扣除发射/飞行，不能再重复加四秒。
				for (const auto& [row,x] : CobForecastAimPoints(snapshot)) {
					addCounter({PlantType::PLANT_COBCANNON,row,x,
						std::max(0.0f,p.abilityCooldownRemaining-CobCannon::GetSimulationShotWindup()),false,
						p.cobBlastRadius,p.cobBlastRowRadius,p.cobBlastDamage},id,0,0,p.cobBlastCooldown,false);
					auto& counter=search.counters.back();
					counter.plantID=p.id; counter.consumesPlant=false;
					counter.flightSeconds=CobCannon::GetSimulationFlightSeconds();
				}
			}
		}
		for (const auto& blast : snapshot.pendingCobBlasts) {
			addCounter({PlantType::PLANT_COBCANNON,blast.targetRow,blast.x,blast.resolveSeconds,true,blast.radius,blast.rowRadius,blast.damage},source++,0,0,10000,false);
			auto& counter=search.counters.back();
			counter.blast.responseArea={ColdStorageResponse::AreaKind::Cob,blast.targetRow,blast.x,blast.y};
			counter.plantID=std::max(0,blast.sourcePlantId); counter.consumesPlant=false;
			counter.flightSeconds=CobCannon::GetSimulationFlightSeconds();
		}
		float currentCapital = static_cast<float>(s.enemyIce);
		for (const auto& body : formation) search.current.push_back({body});
		// 生产进度使用同一实体，不以成熟工人的默认第一批代替实际收入。
		size_t index = 0;
		for (const auto& z : snapshot.zombies) {
			const Zombie* entity = mEntityRegistry.GetZombie(z.id);
			if(const auto* elite=dynamic_cast<const EliteJackInTheBoxZombie*>(entity); elite && elite->IsActive() && elite->IsBoxInFlight()) {
                const auto target=elite->GetThrowTargetPosition();
                search.jackBoxes.push_back({target.x,target.y,JackBoxRules::Flight*(1-elite->GetBoxFlightProgress()),elite->WasThrownByMindControlledZombie(),elite->mZombieID});
            }
            if (z.mindControlled || !entity || !entity->HasHead()) continue;
			auto& unit = search.current[index++];
			unit.id = z.id;
			unit.responseNominalCapital = static_cast<float>(GetZombieIceCost(entity->mZombieType));
			unit.responseObjectYOffset = entity->GetPosition().y - GetRowCenterYAtX(z.row, entity->GetPosition().x);
			unit.responseObjectYKnown = GetRowCenterYAtX(z.row, 0) == GetRowCenterYAtX(z.row, SCENE_WIDTH);
			unit.responseCobTargetKnown=entity->GetColliderComponent()!=nullptr;
			unit.responseCobTargetable=entity->CanBeAffectedByCobCannonExplosion();
			unit.mistFuelReward=entity->GetMistFuelReward()*mPerkManager.GetMistFuelMultiplier();
			unit.hijacker=entity->mZombieType==ZombieType::ZOMBIE_HIJACKER;
            if(const auto* hijacker=dynamic_cast<const HijackerZombie*>(entity)) unit.hijackerBoosted=hijacker->HasLockHealthBoost();
            if(const auto* insulator=dynamic_cast<const InsulatorZombie*>(entity)) {
                unit.overloadRemaining=insulator->GetOverloadTimeRemaining();
                unit.sampledOverload=insulator->IsOverloaded() ? 2.2f : 1.0f;
            }
			unit.grounding=entity->CanGuideNightRoofCharge();
			unit.insulator=entity->mZombieType==ZombieType::ZOMBIE_INSULATOR;
			unit.ferryPassengerEligible=!entity->IsTangleKelpTarget();
            unit.groundHazard=entity->CanBeAffectedByGroundHazards(); unit.paralysisAllowed=entity->CanBeParalyzed();
			unit.rawRainMultiplier=GetZombieRainSpeedMultiplier();
			if(const auto* jammer=dynamic_cast<const WeatherJammerZombie*>(entity)) {
				unit.jammer=jammer->GetJammerPhase()!=WeatherJammerZombie::JammerPhase::SPENT;
				unit.jammerChanneling=jammer->GetJammerPhase()==WeatherJammerZombie::JammerPhase::CHANNELING;
                unit.jammerRemaining=unit.jammerChanneling ? jammer->GetChannelRemaining() : WeatherJammerRules::Channel;
                unit.jammerReboot=jammer->GetRebootRemaining();
			}
			unit.maximumBody=z.bodyMaxHealth; unit.maximumHelm=z.helmMaxHealth; unit.maximumShield=z.shieldMaxHealth;
            unit.boundsY=z.bounds.y-GetCellCenterPosition(z.row,std::clamp(static_cast<int>((z.x-search.gridLeft)/search.cellWidth),0,mColumns-1)).y; unit.boundsHeight=z.bounds.height;
            unit.magneticLayer=!z.magneticItemAvailable ? 0 : z.magneticRemovesHelm ? 1 : z.magneticRemovesShield ? 2 : 3;
			unit.ladderClimb=entity->GetLadderClimbForecast();
            if(entity->mZombieType==ZombieType::ZOMBIE_JACK_IN_THE_BOX) {
                unit.jack=static_cast<const JackInTheBoxZombie*>(entity)->GetBoxForecast();
                unit.jack.disarmedSpeed=GameDataManager::GetInstance().GetZombieMoveSpeeds(ZombieType::ZOMBIE_JACK_IN_THE_BOX,JackInTheBoxZombie::GetDisarmedMovementProfile()).lowerQuartile;
            }
            if(const auto* elite=dynamic_cast<const EliteJackInTheBoxZombie*>(entity)) {
                unit.jack.present=unit.jack.elite=true;
                unit.jack.remaining=elite->IsBoxInFlight() ? -1 : elite->GetThrowCountdown();
                unit.jack.stopHealth=elite->mBodyMaxHealth/3;

            }
            if(const auto* healer=dynamic_cast<const HealerZombie*>(entity)) unit.healer=healer->GetTreatmentForecast();
            if(const auto* digger=dynamic_cast<const DiggerZombie*>(entity)) {
                unit.digger=digger->GetDiggerForecast();
                // 出生时的地下资格不能封死出土后的充电伤害，动态阶段由预测核心过滤。
                unit.groundHazard=true;
            }
            if(const auto* balloon=dynamic_cast<const BalloonZombie*>(entity)) {
                unit.balloon=balloon->GetBalloonForecast();
				unit.ladderClimb.eligible=true; // 未来落地时由balloon阶段门禁放开，不能沿用采样时的飞行禁用。
                unit.balloon.walkSpeed/=(unit.inspiration.empty() ? 1 : entity->GetDrumSpeedAmplifier()*entity->GetDrumMoveMultiplier());
                unit.body.health+=unit.balloon.health;
                unit.temporalStopHealth=0;
            }
            if(entity->mZombieType==ZombieType::ZOMBIE_INSULATOR) unit.magneticBacklash=InsulatorZombie::MagneticBacklashDamage;
            unit.helmHealth = static_cast<float>(z.helmHealth);
			unit.temporalStopHealth = entity->mNeedDropHead && entity->mZombieType!=ZombieType::ZOMBIE_ROOF_MARSHAL ? entity->mBodyMaxHealth/3 : 0;
			unit.temporalEligible = entity->mZombieType != ZombieType::ZOMBIE_BOBSLED_TEAM
				&& entity->mZombieType != ZombieType::ZOMBIE_ROOF_MARSHAL && entity->mZombieType != ZombieType::ZOMBIE_BOSS;
			projectMovementCurve(unit,entity->mZombieType);
			unit.shieldHealth = z.shieldHealth;
			ProjectShieldRules(unit, entity->mZombieType);
			unit.ashBodyThreshold = unit.ashBodyThreshold && !entity->IsInPool();
			unit.biteDps = entity->GetMineSimulationAttackDps();
            ProjectWatersideUnit(unit,entity->mZombieType,entity);
			if (const auto* boiler = dynamic_cast<const BoilerZombie*>(entity)) ProjectBoiler(unit,boiler);
			unit.thunderResistance = entity->GetThunderResistanceRemaining();
			unit.paralysisRemaining = entity->GetParalysisTimeRemaining();
			if (const auto* engineer = dynamic_cast<const DisasterEngineerZombie*>(entity)) {
				unit.engineer = true; unit.canisterFull = engineer->HasFullCanister();
				unit.engineerStopHealth=engineer->mBodyMaxHealth/3;
				unit.reloadPaid = engineer->IsReloadPaid(); unit.reloadRemaining = engineer->GetReloadRemaining();
			}
			unit.pressureProtectorID = std::max(0, entity->mPressureProtectorID);
			if (const auto* guard = dynamic_cast<const PressureGuardZombie*>(entity)) {
				unit.pressureGuard = true; unit.pressureWindow = guard->CaptureDamageWindow();
			}
			if (const auto* guard = dynamic_cast<const ColdChainGuardZombie*>(entity)) ProjectColdChainGuard(unit,guard);
			if (const auto* catapult = dynamic_cast<const CatapultZombie*>(entity)) ProjectCatapult(unit,entity->mZombieType,search.gridLeft,search.cellWidth,catapult);
			if (const auto* adaptive = dynamic_cast<const AdaptiveHelmetZombie*>(entity)) ProjectAdaptation(unit,adaptive);
			if (const auto* sniper = dynamic_cast<const ThermalSniperZombie*>(entity)) ProjectDeploymentSniper(unit,sniper);
            if(const auto* ferry=dynamic_cast<const FogFerryZombie*>(entity)) {
                unit.ferry={true,ferry->GetFerryPhase()!=FogFerryZombie::Phase::DISABLED,
                    ferry->GetFerryPhase()==FogFerryZombie::Phase::CHANNELING,ferry->GetFerryRemaining(),
                    static_cast<float>(entity->mBodyMaxHealth/3)};
            }
            if(const auto* mortar=dynamic_cast<const FloodMortarZombie*>(entity)) {
                unit.floodMortar=true;unit.floodReload=mortar->GetReloadRemaining();unit.floodStopHealth=entity->mBodyMaxHealth/3;
            }
            if(const auto* gun=dynamic_cast<const PressureShooterZombie*>(entity)) {
                unit.pressure=gun->HasHead(); unit.pressureStopHealth=gun->mBodyMaxHealth/3;
                unit.pressureShot=gun->GetBurstShot()%4;
                unit.pressureMuzzle=gun->GetMuzzlePosition().x-unit.body.x;
                unit.pressureRemaining=gun->GetBurstShot()<4
                    ? std::max(0.0f,(PressureShooterRules::Frames[unit.pressureShot]-gun->GetGunFrame())/PressureShooterRules::FramesPerSecond)
                    : gun->GetReloadRemaining()+10/PressureShooterRules::FramesPerSecond;
            }
			if (const auto* clock = dynamic_cast<const PolarClockmakerZombie*>(entity)) {
				const auto phase = clock->GetClockPhase();
				unit.clock = {true,phase != PolarClockmakerZombie::ClockPhase::DISABLED && phase != PolarClockmakerZombie::ClockPhase::COMMITTED,
					phase == PolarClockmakerZombie::ClockPhase::WINDUP,clock->GetClockRemaining(),static_cast<float>(entity->mBodyMaxHealth/3)};
			}
			if (const auto* priest = dynamic_cast<const AuroraPriestZombie*>(entity)) ProjectRitual(unit,priest);
			if(entity->mZombieType==ZombieType::ZOMBIE_DANCER)
				unit.dance=static_cast<const DancerZombie*>(entity)->GetDanceForecast();
			if(const auto* backup=dynamic_cast<const BackupDancerZombie*>(entity)) unit.dance=backup->GetDanceForecast();
			ProjectDrum(unit,entity);
			if(const auto* ladder=dynamic_cast<const LadderZombie*>(entity)) ProjectLadder(unit,entity->mZombieType,ladder);
			const auto* gilded=dynamic_cast<const GildedZamboniZombie*>(entity);
			unit.goldenMoveRatios=entity->GetSimulationGoldenMoveRatios(gilded!=nullptr || unit.burst.range>0 || unit.ritual.present);
			// 去掉当前烘焙的减速放大与无伤能力，后续随覆盖/承伤逐步重算，不能重复乘。
			unit.body.slowFactor/=GoldenIceRules::Amplify(0.5f,entity->GetGoldenIceEffectStacks())/0.5f;
			if (gilded) {
				unit.body.speed/=gilded->GetAccelerationMultiplier();
				unit.goldenDrive={true,gilded->GetUndamagedTime(),gilded->GetGoldenTrailMinX(),gilded->GetSimulationIceTrailFrontOffset()};
			}
			unit.instantVehicleCrush=entity->mZombieType==ZombieType::ZOMBIE_ZAMBONI || entity->mZombieType==ZombieType::ZOMBIE_GILDED_ZAMBONI;
			unit.vehicleCrush = entity->mZombieType == ZombieType::ZOMBIE_ZAMBONI || entity->mZombieType == ZombieType::ZOMBIE_GILDED_ZAMBONI
				|| entity->mZombieType == ZombieType::ZOMBIE_CATAPULT || entity->mZombieType == ZombieType::ZOMBIE_ELITE_CATAPULT;
			unit.mowerImmune = !entity->CanBeKilledByMower(); unit.consumesOtherMowers = entity->ConsumesOtherMowersOnContact();
			if (const auto* giant = dynamic_cast<const GargantuarZombie*>(entity); giant && giant->HasImp() && !giant->HasReleasedImp()) {
				unit.throwHealth = entity->mBodyMaxHealth*.5f;
				unit.throwAnchorX = GetCellCenterPosition(z.row,std::min(5,mColumns-1)).x;
				unit.impReleaseOffsetX = GargantuarZombie::GetForecastImpReleaseOffsetX(entity->mZombieType);
			}
			if (const auto paid = s.refundableCosts.find(z.id); paid != s.refundableCosts.end()) {
				unit.body.purchaseCost = static_cast<float>(paid->second); // 资产沿用原成交价，不按当前品种价格重估。
				unit.playerRefund = static_cast<float>(paid->second * 3 / 4);
			}
			else unit.body.purchaseCost = 0; // 免费召唤仍有战斗威胁，但不能制造可回收的采购资产。
			const float maximum = static_cast<float>(z.bodyMaxHealth+z.helmMaxHealth+z.shieldMaxHealth);
			currentCapital += unit.body.purchaseCost*std::clamp(unit.body.health/std::max(1.0f,maximum),0.0f,1.0f);
			if (const auto* worker = dynamic_cast<const IceWorkerZombie*>(entity)) {
				unit.productionRemaining = worker->GetIceRemaining(); unit.nextYield = worker->GetNextIceYield();
				unit.productionStopHealth = entity->mBodyMaxHealth / 3;
			}
		}
		for (const auto& p : snapshot.plants) {
			ColdStorageSearch::Plant plant;
			plant.row = p.row; plant.column = p.column; plant.layer = p.eatingLayerPriority;
			plant.id = p.id;
			plant.x = p.x; plant.health = p.health; plant.dps = p.attackDps;
            plant.y=p.y; plant.boundsX=p.bounds.x-p.x; plant.boundsY=p.bounds.y-p.y;
            plant.boundsWidth=p.bounds.width; plant.boundsHeight=p.bounds.height;
			plant.sunPerSecond = p.sunPerSecond;
			plant.rowRadius = p.attackRowRadius; plant.edible = p.canBeEaten;
			plant.slowRate = p.slowApplicationsPerSecond; plant.slowDuration = p.slowDuration;
			plant.stopDuty = p.frozenApplicationsPerSecond * p.frozenDuration + p.butterApplicationsPerSecond * p.butterDuration;
			if (const Plant* entity = mEntityRegistry.GetPlant(p.id)) {
				const auto type = entity->GetPlacementType();
				plant.actualType=static_cast<int>(entity->mPlantType);
				plant.footprintColumns=IsMultiCellPlantType(entity->mPlantType) ? 2 : 1;
				plant.cobBaseEligible=entity->mPlantType==PlantType::PLANT_KERNELPULT
					&& entity->IsActive() && entity->mPlantHealth>0 && !entity->IsSquished() && !entity->IsBungeeTargeted();
				if(const Plant* overlay=GetOverlayPlantAt(p.row,p.column);overlay && overlay->mPlantID==p.id) plant.layer=3;
				// 毁灭菇是可预存、可被吃掉的反制来源；保留实体才能判断后续咖啡是否仍有目标。
				if (type == PlantType::PLANT_SQUASH) continue;
				if (IsInstantBlast(type) && !entity->GetSleepState()) {
					plant.edible = false; plant.deploymentInterceptionOnly = true;
				}
				plant.reward = static_cast<float>(PlantKillIce(GetPlantIceCost(type), s.difficulty));
				plant.assetValue = plantCapital(entity);
				plant.maximumHealth = static_cast<float>(entity->mPlantMaxHealth);
				if (const auto* mirror = dynamic_cast<const IceMirrorGrass*>(entity)) plant.hostileMirrors = mirror->GetMirrorCount();
				if (const auto* boundary = dynamic_cast<const BoundaryFlower*>(entity)) {
					plant.boundaryShards = boundary->GetShardCount(); plant.boundaryCharge = boundary->GetShardCharge();
					plant.boundaryRecharge = BoundaryFlowerRules::ShardSeconds;
					plant.boundaryBlockedUntil = boundary->GetShutdownTimeRemaining();
				}
				if (const auto* nut = dynamic_cast<const IceStorageNut*>(entity)) {
					ProjectIceStorageNut(plant,nut);
					// 可修复植物的资产按完整价格/最大生命结算，回血不是凭空消耗玩家资产。
					plant.assetValue = GetPlantIceCost(type)+std::max(0,GameDataManager::GetInstance().GetPlantSunCost(type))*search.sunIceValue;
				}
				const auto& profile = GameDataManager::GetInstance().GetPlantSimulationProfile(type);
				plant.multiTarget = profile.mineMultiTarget;
				plant.around = profile.mineAttackShape == 2;
				plant.range = static_cast<float>(CELL_COLLIDER_SIZE_X) * (plant.around ? 1.5f : static_cast<float>(profile.mineAttackRange));
				ProjectPlantAttack(plant, type);
                plant.salvageable=plant.salvageable && !entity->IsIceSealed() && !entity->IsBungeeTargeted() && !entity->IsDamageImmune();
                plant.sludgeUntil=entity->GetSludgeRemaining();
                plant.sludgeTargetable=entity->OccupiesGridSlot() && !entity->IsBungeeTargeted();
                plant.supportHazard=plant.supportHazard && entity->OccupiesGridSlot() && !entity->IsBungeeTargeted();
                plant.supportHazardKind=entity->GetWatersideHazardKind();plant.supportHazardElapsed=entity->GetWatersideHazardElapsed();
                plant.floodSlowUntil=entity->GetFloodSlowRemaining();
                if(const auto* bamboo=dynamic_cast<const RainBamboo*>(entity)) {
                    plant.bambooCharge=bamboo->GetCharge();
                    plant.bambooRate=entity->GetSkillSpeedMultiplier()/std::max(.001f,entity->GetWeatherActionSpeedMultiplier()*entity->GetSludgeActionMultiplier());
                }
                if(const auto* cotton=dynamic_cast<const MendingCotton*>(entity)) plant.cottonRemaining=cotton->GetHealRemaining();
				plant.ladderTarget=entity->SupportsLadderPlacement();
                plant.magnetRemaining=p.abilityCooldownRemaining;
                // 挂泥由后台按剩余时长推进；采样只折算其他倍率，避免重复减速及到期后仍延长充能。
                const float magnetRate=std::max(.01f,entity->GetSkillSpeedMultiplier()/entity->GetSludgeActionMultiplier());
                if(const auto* magnet=dynamic_cast<const MagnetShroom*>(entity))
                    plant.magnetRemaining=magnet->GetRechargeTimeRemaining()/magnetRate;
                plant.magnetRecharge/=magnetRate;
                if(const auto* blover=dynamic_cast<const Blover*>(entity); blover && !blover->HasTriggeredBlow()) {
                    ColdStorageSearch::WindCounter wind;
                    wind.committed=true; wind.plantID=entity->mPlantID; wind.ready=blover->GetForecastBlowRemaining()/std::max(.01f,entity->GetSkillSpeedMultiplier());
                    wind.house=blover->GetBlowDirection()==WindDirection::TOWARD_HOUSE;
                    search.windCounters.push_back(wind);
                }
                if(entity->GetSleepState()) plant.magnetRadius=0;
				if(plant.airborneDefenseRadius>=0 && !entity->ProtectsCellFromAirborneThreat(plant.row,plant.column)) plant.airborneDefenseRadius=-1;
				if (const auto* flower=dynamic_cast<const ThunderFlower*>(entity)) {
					plant.thunderAttack=flower->GetAttackForecast();
					// 当前领域在 sampledRate 中已生效，后台须剥离后独立重放其剩余阶段。
					plant.thunderAttack.sampledRate/=std::max(.001f,1+GetAreaPlantAttackSpeedBonus(entity));
                    plant.thunderAttack.sampledRate/=std::min(entity->GetSludgeActionMultiplier(),entity->GetFloodSlowRemaining()>0 ? FloodMortarRules::AttackMultiplier : 1);
				}
				plant.vehicleCrushable=ZamboniZombie::CanCrushPlantType(type,entity->GetSleepState());
				plant.catapultCrushable=CatapultZombie::CanCrushPlantType(type,entity->GetSleepState());
				if (const auto* growing = dynamic_cast<const EliteScaredyShroom*>(entity); growing && !entity->GetSleepState()) {
					plant.growth = growing->GetSimulationAttackGrowth();
					plant.growthSpeed = entity->GetSkillSpeedMultiplier()/entity->GetSludgeActionMultiplier();
					// 当前领域在 attackAuras 中按剩余时长处理，不永久烘焙进基础 DPS。
					plant.hitDamage = plant.growth.Damage();
					plant.dps = plant.hitDamage/plant.growth.Interval()*plant.growthSpeed;
				}
			}

            if(IsWeatherStation()) {
                if(const Plant* entity=mEntityRegistry.GetPlant(p.id)) {
                    plant.id=p.id; plant.shutdownUntil=entity->GetShutdownTimeRemaining();
                    plant.grounding=entity->mPlantType==PlantType::PLANT_GROUNDINGSHROOM && !entity->GetSleepState();
                    plant.lightningPot=entity->mPlantType==PlantType::PLANT_LIGHTNINGRODPOT;
                    plant.support=entity->IsRoofSupportPlant();
                    plant.plantern=entity->mPlantType==PlantType::PLANT_PLANTERN;
                    plant.executionGroup=plant.row*mColumns+plant.column;
                    plant.countsExecution=plant.layer==1 || plant.layer==2;
                    plant.diesExecution=plant.layer>0;
                    if(const auto* lamp=dynamic_cast<const Plantern*>(entity)) {
                        plant.lightFuel=lamp->GetFuel(); plant.lightGear=lamp->GetGear();
                        plant.lightIntakeLimit=lamp->GetWaveIntakeLimit();
                        // 在途剩余飞行时间未暴露；用完整飞行上界，不能在快照时预支燃料。
                        if(lamp->GetPendingFuel()>0) plant.lightDeliveries.push_back({PlanternRules::FuelFlightSeconds,lamp->GetPendingFuel()});
                        for(int row=0;row<mRows;++row) for(int col=0;col<mColumns;++col)
                            plant.illumination[row*mColumns+col]=PlanternRules::Illumination(plant.lightGear,row-plant.row,col-plant.column);
                    }
                }
            }
            search.plants.push_back(plant);
		}
		// 支撑层同样会阻挡、受击和产生返冰，不能在预测中凭空消失。
		for (const auto& p : snapshot.supports) {
			ColdStorageSearch::Plant plant;
			plant.row = p.row; plant.column = p.column; plant.layer = 0;
			plant.x = p.x; plant.health = p.health; plant.edible = p.canBeEaten;
            plant.y=GetCellCenterPosition(p.row,p.column).y; plant.id=p.id;
            if(const auto* entity=mEntityRegistry.GetPlant(p.id)) if(const auto* collider=entity->GetColliderComponent()) {
                const auto bounds=collider->GetBoundingBox(); plant.boundsX=bounds.x-plant.x; plant.boundsY=bounds.y-plant.y;
                plant.boundsWidth=bounds.w; plant.boundsHeight=bounds.h;
            }
			if (const Plant* entity = mEntityRegistry.GetPlant(p.id)) {
				plant.reward = static_cast<float>(PlantKillIce(GetPlantIceCost(entity->GetPlacementType()), s.difficulty));
                ProjectPlantAttack(plant,entity->GetPlacementType());
                plant.salvageable=plant.salvageable && !entity->IsIceSealed() && !entity->IsBungeeTargeted() && !entity->IsDamageImmune();
                plant.sludgeUntil=entity->GetSludgeRemaining();
                plant.sludgeTargetable=entity->OccupiesGridSlot() && !entity->IsBungeeTargeted();
                plant.supportHazardKind=entity->GetWatersideHazardKind();plant.supportHazardElapsed=entity->GetWatersideHazardElapsed();
                plant.supportHazard=plant.supportHazard && !entity->IsBungeeTargeted();
				plant.assetValue = plantCapital(entity);
				plant.maximumHealth = static_cast<float>(entity->mPlantMaxHealth);
				if (const auto* boundary = dynamic_cast<const BoundaryFlower*>(entity)) {
					plant.boundaryShards = boundary->GetShardCount(); plant.boundaryCharge = boundary->GetShardCharge();
					plant.boundaryRecharge = BoundaryFlowerRules::ShardSeconds;
					plant.boundaryBlockedUntil = boundary->GetShutdownTimeRemaining();
				}
			}

            if(IsWeatherStation()) {
                if(const Plant* entity=mEntityRegistry.GetPlant(p.id)) {
                    plant.id=p.id; plant.shutdownUntil=entity->GetShutdownTimeRemaining();
                    plant.grounding=entity->mPlantType==PlantType::PLANT_GROUNDINGSHROOM && !entity->GetSleepState();
                    plant.lightningPot=entity->mPlantType==PlantType::PLANT_LIGHTNINGRODPOT;
                    plant.support=entity->IsRoofSupportPlant();
                    plant.plantern=entity->mPlantType==PlantType::PLANT_PLANTERN;
                    plant.executionGroup=plant.row*mColumns+plant.column;
                    plant.countsExecution=plant.layer==1 || plant.layer==2;
                    plant.diesExecution=plant.layer>0;
                    if(const auto* lamp=dynamic_cast<const Plantern*>(entity)) {
                        plant.lightFuel=lamp->GetFuel(); plant.lightGear=lamp->GetGear();
                        plant.lightIntakeLimit=lamp->GetWaveIntakeLimit();
                        // 在途剩余飞行时间未暴露；用完整飞行上界，不能在快照时预支燃料。
                        if(lamp->GetPendingFuel()>0) plant.lightDeliveries.push_back({PlanternRules::FuelFlightSeconds,lamp->GetPendingFuel()});
                        for(int row=0;row<mRows;++row) for(int col=0;col<mColumns;++col)
                            plant.illumination[row*mColumns+col]=PlanternRules::Illumination(plant.lightGear,row-plant.row,col-plant.column);
                    }
                }
            }
            search.plants.push_back(plant);
		}
		// 新购与已付款单位共用能力投影；已有队列的成交价不能被当前价格覆盖。
		auto danceProfile=DancerZombie::GetBirthMovementProfile();
		danceProfile.clip="anim_walk";
		danceProfile.animationMinimum=danceProfile.animationMaximum=DancerRules::DanceSpeed;
		const auto danceWalk=GameDataManager::GetInstance().GetZombieMoveSpeeds(ZombieType::ZOMBIE_DANCER,danceProfile);
		const auto backupWalk=GameDataManager::GetInstance().GetZombieMoveSpeeds(ZombieType::ZOMBIE_BACKUP_DANCER,BackupDancerZombie::GetDancingMovementProfile());
		const float snapSeconds=DancerZombie::GetForecastSnapSeconds();
        const float popSeconds=JackInTheBoxZombie::GetForecastExplosionSeconds();
        const float balloonPop=BalloonZombie::GetForecastPopDuration();
        const auto balloonWalk=GameDataManager::GetInstance().GetZombieMoveSpeeds(ZombieType::ZOMBIE_BALLOON,BalloonZombie::GetWalkingMovementProfile());
        const auto disarmed=GameDataManager::GetInstance().GetZombieMoveSpeeds(ZombieType::ZOMBIE_JACK_IN_THE_BOX,JackInTheBoxZombie::GetDisarmedMovementProfile());
		auto purchaseUnit = [&](ZombieType type, int row, int cost, float delay) {
			ColdStorageSearch::Unit unit;
			// 公开威胁名义价独立于成交价；免费召唤仍有威胁，但不因此获得采购资产或返冰。
			unit.responseNominalCapital = static_cast<float>(GetZombieIceCost(type));
			unit.body = newSplashUnit(type,row,delay);
			// 普通实体出生/随地形移动使用同一Board入口；未表达完整坡段时不宣称精确Doom几何。
			const float responseObjectX = unit.body.x + unit.body.blastAnchorOffset;
			unit.responseObjectYOffset = GetZombieSpawnY(row,responseObjectX) - GetRowCenterYAtX(row,responseObjectX);
			unit.responseObjectYKnown = GetRowCenterYAtX(row,0) == GetRowCenterYAtX(row,SCENE_WIDTH);
			const auto vitals=ZombieBirthVitalsRules::Scaled(ZombieBirthVitalsRules::Get(type),GetZombieHpMultiplier(),
				mHxyModeEnabled ? ZombieBirthVitalsRules::HxyArmorHealthMultiplier : 1.0);
			unit.helmHealth=vitals.helm; unit.shieldHealth=vitals.shield; unit.biteDps=vitals.bite;
            unit.maximumBody=vitals.body; unit.maximumHelm=vitals.helm; unit.maximumShield=vitals.shield;
            ProjectWatersideUnit(unit,type);
            if(type==ZombieType::ZOMBIE_HEALER) {
                unit.healer.present=true;
                unit.healer.disableBodyHealth=s.difficulty<=HealerRules::ArmDisableDifficulty ? static_cast<std::int64_t>(vitals.body)*2/3 : vitals.body/3;
            }
            if(type==ZombieType::ZOMBIE_BALLOON) {
                auto& balloon=unit.balloon; balloon.present=true; balloon.popDuration=balloonPop;
                balloon.walkSpeed=balloonWalk.lowerQuartile;
                balloon.flightSpeed=unit.body.speed; balloon.windMultiplier=GetZombieWindMoveMultiplier(false);
                balloon.poolRow=IsPoolRow(row); balloon.health=balloon.maximumHealth=ZombieBirthVitalsRules::ScaleHealth(BalloonRules::Health,GetZombieHpMultiplier()); unit.body.health+=balloon.health;
            }
            if(type==ZombieType::ZOMBIE_INSULATOR) unit.magneticBacklash=InsulatorZombie::MagneticBacklashDamage;
            if(type==ZombieType::ZOMBIE_DIGGER || type==ZombieType::ZOMBIE_ELITE_DIGGER) {
                unit.digger=DiggerZombie::GetBirthDiggerForecast();
                unit.digger.rightWindMultiplier=GetZombieWindMoveMultiplier(true);
                unit.digger.leftWindMultiplier=GetZombieWindMoveMultiplier(false);
                if(type==ZombieType::ZOMBIE_ELITE_DIGGER) {
                    unit.digger.losePickaxeImmediatelyWhenStunned=true;
                    unit.digger.rightWalkSpeed*=1.25f;
                }
            }
            unit.boundsY=GetZombieSpawnY(row,unit.body.x)-GetCellCenterPosition(row,mColumns-1).y-65-(type==ZombieType::ZOMBIE_BALLOON ? BalloonRules::ColliderRise : 0); unit.boundsHeight=100;
            if(type==ZombieType::ZOMBIE_JACK_IN_THE_BOX || type==ZombieType::ZOMBIE_ELITE_JACK_IN_THE_BOX) {
                auto& jack=unit.jack; jack.present=true; jack.elite=type==ZombieType::ZOMBIE_ELITE_JACK_IN_THE_BOX;
                jack.remaining=jack.elite ? (JackBoxRules::ThrowMin+JackBoxRules::ThrowMax)*.5f : JackBoxRules::BirthPopSeconds(.67f);
                jack.release=jack.releaseRemaining=popSeconds; jack.stopHealth=vitals.body/3;
                jack.disarmedSpeed=disarmed.lowerQuartile;
                if(!jack.elite) unit.magneticLayer=3;
            }
            using Z=ZombieType;
            if(type==Z::ZOMBIE_BUCKET || type==Z::ZOMBIE_POOL_BUCKET || type==Z::ZOMBIE_FASTBUCKET || type==Z::ZOMBIE_WEATHER_JAMMER
                || type==Z::ZOMBIE_FOOTBALL || type==Z::ZOMBIE_INSULATOR || type==Z::ZOMBIE_ICE_STATUE_EXECUTIONER) unit.magneticLayer=1;
            if(type==Z::ZOMBIE_DOOR || type==Z::ZOMBIE_REINFORCED_DOOR || type==Z::ZOMBIE_LADDER || type==Z::ZOMBIE_ELITE_LADDER) unit.magneticLayer=2;
            if(type==Z::ZOMBIE_DIGGER || type==Z::ZOMBIE_POGO) unit.magneticLayer=3;
			unit.hijacker=type==ZombieType::ZOMBIE_HIJACKER; unit.grounding=type==ZombieType::ZOMBIE_GROUNDING; unit.insulator=type==ZombieType::ZOMBIE_INSULATOR;
			unit.jammer=type==ZombieType::ZOMBIE_WEATHER_JAMMER; unit.jammerRemaining=WeatherJammerRules::Channel;
			unit.groundHazard=type!=ZombieType::ZOMBIE_BALLOON && type!=ZombieType::ZOMBIE_BUNGEE;
			unit.rawRainMultiplier=GetZombieRainSpeedMultiplier();
			const auto& motion = spawnMovement.at(type);
			unit.minimumMoveSpeed = motion.speed[0];
			unit.maximumMoveSpeed = motion.speed[2];
			unit.birthMovementKnown = motion.valid;
			unit.lowerForecastMoveSpeed=motion.lowerQuartile;
			unit.upperForecastMoveSpeed=motion.upperQuartile;
			projectMovementCurve(unit,type);
			unit.body.purchaseCost = static_cast<float>(cost);
			if(type==ZombieType::ZOMBIE_DANCER) {
				unit.dance.leader=true; unit.dance.remaining=DancerRules::EntrySeconds;
				unit.dance.snapSeconds=snapSeconds; unit.dance.walkSpeed=danceWalk.lowerQuartile;
				unit.dance.entrySpeed=unit.body.speed; unit.dance.stopHealth=vitals.body/3;
			} else if(type==ZombieType::ZOMBIE_BACKUP_DANCER) {
				unit.dance.backup=true; unit.dance.phase=DancerRules::Forecast::Phase::HOLD;
				unit.dance.remaining=DancerRules::HoldSeconds; unit.dance.walkSpeed=backupWalk.lowerQuartile;
			}
            if(type==ZombieType::ZOMBIE_FOG_FERRY) unit.ferry={true,true,false,FogFerryRules::FirstWait,static_cast<float>(vitals.body/3)};
            if(type==ZombieType::ZOMBIE_FLOOD_MORTAR) {unit.floodMortar=true;unit.floodStopHealth=vitals.body/3;}
            if(type==ZombieType::ZOMBIE_PRESSURE_SHOOTER) {
                unit.pressure=true; unit.pressureStopHealth=vitals.body/3;
                // 出生画像从普通身体头轨的稳定偏移估计枪口；活体则采样真实动画锚点。
                unit.pressureMuzzle=unit.body.blastAnchorOffset-40;
            }
			unit.engineer = type == ZombieType::ZOMBIE_DISASTER_ENGINEER;
			unit.engineerStopHealth=vitals.body/3;
			if (type == ZombieType::ZOMBIE_BOILER) ProjectBoiler(unit);
			unit.pressureGuard = type == ZombieType::ZOMBIE_PRESSURE_GUARD;
			if (type == ZombieType::ZOMBIE_COLD_CHAIN_GUARD) ProjectColdChainGuard(unit);
			if (type == ZombieType::ZOMBIE_CATAPULT || type == ZombieType::ZOMBIE_ELITE_CATAPULT) ProjectCatapult(unit,type,search.gridLeft,search.cellWidth);
			if (type == ZombieType::ZOMBIE_CRYSTAL_DRUMMER) ProjectDrum(unit);
			if (type == ZombieType::ZOMBIE_ADAPTIVE_HELMET) ProjectAdaptation(unit);
			if (type == ZombieType::ZOMBIE_THERMAL_SNIPER) ProjectDeploymentSniper(unit);
			if (type == ZombieType::ZOMBIE_AURORA_PRIEST) ProjectRitual(unit);
			if (type == ZombieType::ZOMBIE_POLAR_CLOCKMAKER) {
				unit.clock = {true,true,false,PolarClockRules::Preparation,static_cast<float>(vitals.body/3)};
			}
			const auto profile=GameDataManager::GetInstance().GetZombieBirthMovement(type);
			unit.ladderClimb.eligible=LadderRules::CanClimbAtBirth(type);
			const float root=(profile.rootMinimum+profile.rootMaximum)*.5f
				*(profile.rootMultiplierMinimum+profile.rootMultiplierMaximum)*.5f;
			unit.ladderClimb.horizontalBoost=root<LadderRules::SlowRootThreshold ? LadderRules::HorizontalBoost : 0;
			unit.body.slowFactor=.5f*profile.slowAnimationFactor;
			unit.body.canBeChilled=profile.canBeChilled; unit.paralysisAllowed=profile.canBeParalyzed;
			const float ability=(profile.abilityMinimum+profile.abilityMaximum)*.5f;
			for (int stacks=0;stacks<=GoldenIceRules::MaxStacks;++stacks)
				unit.goldenMoveRatios[stacks]=GoldenIceRules::Amplify(ability,stacks)/std::max(.001f,ability)
					* GoldenIceRules::Amplify(GetZombieRainSpeedMultiplier(),stacks)
					* GoldenIceRules::Amplify(GetZombieWindMoveMultiplier(false),stacks);
			if (type==ZombieType::ZOMBIE_GILDED_ZAMBONI)
				unit.goldenDrive={true,0,search.goldenRightX,ZamboniZombie::GetSimulationIceTrailFrontOffset(type)};
			unit.instantVehicleCrush=type==ZombieType::ZOMBIE_ZAMBONI || type==ZombieType::ZOMBIE_GILDED_ZAMBONI;
			unit.vehicleCrush = type == ZombieType::ZOMBIE_ZAMBONI || type == ZombieType::ZOMBIE_GILDED_ZAMBONI
				|| type == ZombieType::ZOMBIE_CATAPULT || type == ZombieType::ZOMBIE_ELITE_CATAPULT;
			ProjectShieldRules(unit, type);
			unit.ashBodyThreshold = unit.ashBodyThreshold && !IsPoolRow(row);
			unit.helmHealth = std::max({unit.helmHealth,unit.adaptiveHelmet,unit.ritual.armor,unit.repair.health});
			unit.temporalStopHealth = ZombieBirthVitalsRules::DropsHeadAtBirth(type) ? vitals.body/3 : 0;
			ProjectLadder(unit,type);
			if(unit.body.economic) unit.productionStopHealth=vitals.body/3;
			unit.temporalEligible = type != ZombieType::ZOMBIE_BOBSLED_TEAM && type != ZombieType::ZOMBIE_ROOF_MARSHAL && type != ZombieType::ZOMBIE_BOSS;
			unit.playerRefund = static_cast<float>(cost * 3 / 4);
			unit.mowerImmune = type == ZombieType::ZOMBIE_ROOF_MARSHAL;
			unit.consumesOtherMowers = type == ZombieType::ZOMBIE_ELITE_DANCER;
			if (type == ZombieType::ZOMBIE_GARGANTUAR || type == ZombieType::ZOMBIE_REDEYE_GARGANTUAR) {
				unit.throwHealth = unit.body.health*.5f;
				unit.throwAnchorX = GetCellCenterPosition(row,std::min(5,mColumns-1)).x;
				unit.impReleaseOffsetX = GargantuarZombie::GetForecastImpReleaseOffsetX(type);
			}
			return unit;
		};
		search.dancerBackup=purchaseUnit(ZombieType::ZOMBIE_BACKUP_DANCER,0,0,0);
		for (size_t i=0; i<search.ritualSummons.size(); ++i) {
			search.ritualSummons[i] = purchaseUnit(AuroraPriestRules::SummonTypes[i],0,0,0);
			search.ritualSummons[i].body.value = static_cast<float>(GetZombieIceCost(AuroraPriestRules::SummonTypes[i]));
		}
		search.ritualWhiteout = IsPolarSnowBlindActive();
		for (int row=0; row<mRows; ++row) for (int col=4; col<=std::min(6,mColumns-1); ++col)
			if (!HasSnowHoleAt(row,col) && CanPlantOnMineCell(row,col)) search.riftCells.push_back({row,col});
		for (const auto& pending : mPendingAuroraRifts) {
			ColdStorageSearch::Rift rift;
			rift.unit = purchaseUnit(pending.type,pending.row,0,pending.timer);
			rift.unit.body.x = GetCellCenterPosition(pending.row,pending.column).x;
			rift.unit.body.value = static_cast<float>(GetZombieIceCost(pending.type));
			rift.column = pending.column; rift.remaining = pending.timer; search.rifts.push_back(std::move(rift));
		}
		// 已提交锚连死亡目标也要采样。复建没有第二次采购/返款资格，仅数值核心和显式可回溯阶段回到记录时。
		for (const auto& liveAnchor : mTemporalAnchors) {
			ColdStorageSearch::TemporalAnchor anchor; anchor.ownerID = liveAnchor.ownerZombieID; anchor.at = liveAnchor.timer;
			for (const auto& recorded : liveAnchor.targets) {
				if (recorded.irreversible || !recorded.hasHead || recorded.type == ZombieType::ZOMBIE_BOBSLED_TEAM
					|| recorded.type == ZombieType::ZOMBIE_ROOF_MARSHAL || recorded.type == ZombieType::ZOMBIE_BOSS) continue;
				auto found = std::find_if(search.current.begin(),search.current.end(),[&](const auto& unit) { return unit.id == recorded.zombieID; });
				if (found == search.current.end()) {
					auto ghost = purchaseUnit(recorded.type,recorded.row,0,0); ghost.id = recorded.zombieID; ghost.body.health = 0;
					search.current.push_back(ghost); found = search.current.end()-1;
				}
				ColdStorageSearch::TemporalTarget target; target.unit = static_cast<int>(found-search.current.begin()); target.saved = *found;
				auto& saved = target.saved;
				saved.body.row = recorded.row; saved.body.x = recorded.x-saved.body.blastAnchorOffset;
				saved.helmHealth = static_cast<float>(recorded.helmHealth); saved.shieldHealth = static_cast<float>(recorded.shieldHealth);
				saved.body.health = static_cast<float>(recorded.bodyHealth+recorded.helmHealth+recorded.shieldHealth)+(saved.balloon.present ? saved.balloon.health : 0);
				saved.body.slow = recorded.slowTimer; saved.body.stopped = std::max({recorded.frozenTimer,recorded.butterTimer,recorded.paralysisTimer});
				target.restoreHelm = recorded.restoreHelm; target.restoreShield = recorded.restoreShield;
				target.restoreAbility = recorded.abilityStateValid && recorded.zombieID != liveAnchor.ownerZombieID;
				if (recorded.type == ZombieType::ZOMBIE_ADAPTIVE_HELMET) {
					saved.adaptiveHelmet = saved.helmHealth;
					saved.adaptedOrigin = recorded.abilityPhase == 1 ? PlantDamageOrigin::Ash() : recorded.abilityPhase >= 2
						? PlantDamageOrigin::FromPlant(static_cast<PlantType>(recorded.abilityPhase-2)) : PlantDamageOrigin{};
				}
				if (recorded.type == ZombieType::ZOMBIE_POLAR_CLOCKMAKER && target.restoreAbility)
					saved.clock = {true,recorded.abilityPhase != 3 && recorded.abilityPhase != 4,recorded.abilityPhase == 1,
						recorded.abilityRemaining,saved.clock.stopBodyHealth};
				if (recorded.type == ZombieType::ZOMBIE_CRYSTAL_DRUMMER && target.restoreAbility)
					saved.drum = {recorded.abilityPhase != 2,recorded.abilityPhase == 1,recorded.abilityRemaining,saved.drum.stopHealth};
				// 使用锚中记录的本地能力，不能从锚后活体或死亡替身的出生默认值猜测。
				if (recorded.type == ZombieType::ZOMBIE_ICE_WORKER && target.restoreAbility) {
					saved.productionRemaining = std::clamp(recorded.abilityRemaining,0.0f,IceProduction::Interval);
					saved.nextYield = std::clamp(recorded.abilityAuxiliaryValue,IceProduction::InitialYield,IceProduction::MaximumYield);
				}
				if (recorded.type == ZombieType::ZOMBIE_BOILER && target.restoreAbility) {
					using Stage = ColdStorageSearch::PaidBurst::Stage;
					saved.burst.stage = static_cast<Stage>(std::clamp(recorded.abilityPhase,0,4));
					if (recorded.abilityReleaseCount != 0 && recorded.abilityPhase <= 1) saved.burst.stage = Stage::SPENT;
					const float maximum = saved.burst.stage == Stage::WINDUP ? BoilerRules::kPreheat
						: saved.burst.stage == Stage::ACTIVE ? BoilerRules::kOverdrive
						: saved.burst.stage == Stage::RECOVERY ? BoilerRules::kVenting : 0.0f;
					saved.burst.remaining = std::clamp(recorded.abilityRemaining,0.0f,maximum);
					saved.burst.retryRemaining = std::clamp(recorded.abilityAuxiliaryValue,0.0f,BoilerRules::kRetry);
				}
				if (recorded.type == ZombieType::ZOMBIE_COLD_CHAIN_GUARD && target.restoreAbility)
					saved.repair.remaining = std::clamp(recorded.abilityRemaining,0.0f,ColdChainGuardRules::kRepairInterval);
				if (recorded.type == ZombieType::ZOMBIE_AURORA_PRIEST && target.restoreAbility) {
					saved.ritual.enabled = recorded.abilityPhase != 3 && recorded.abilityPhase != 4;
					saved.ritual.winding = recorded.abilityPhase == 1; saved.ritual.remaining = recorded.abilityRemaining;
					saved.ritual.releases = recorded.abilityReleaseCount;
				}
				anchor.targets.push_back(std::move(target));
			}
			search.temporalAnchors.push_back(std::move(anchor));
		}
		for (const auto& paid : s.pending) {
			currentCapital += paid.cost; // 已付款未出生的队员仍是完整资产，不能提前算作战损。
			ColdStorageSearch::CommittedUnit committed;
			committed.unit = static_cast<int>(search.current.size());
			for (int row = 0; row < mRows; ++row) committed.legalRows[row] = IsSpawnRowCompatible(paid.type,row);
			search.committed.push_back(committed);
			search.current.push_back(purchaseUnit(paid.type,paid.row,paid.cost,paid.remaining));
		}
		// 钱包与在场/在途付费资产共同反映已兑现净亏损；该投影每次重采，无需新增存档状态。
		search.capitalRiskAllowance=ColdStorageSearch::RemainingCapitalRisk(
			static_cast<float>(s.initialEnemyIce)+s.supplied,currentCapital);
		for (ZombieType type : mSpawnZombieList) {
			if (!isUnlocked(type)) continue;
			// 特殊能力的收益由真实对局训练的局势偏好补充，不排除支援或绕后兵种。
			for (int row = 0; row < mRows; ++row) if (IsSpawnRowCompatible(type, row)) {
				ColdStorageSearch::Option option;
				option.type = static_cast<int>(type); option.row = row; option.cost = GetZombieIceCost(type);
				option.unit = purchaseUnit(type,row,option.cost,0);
				option.preference = ColdStoragePolicy::UnitPreference(type);
				if (option.unit.shieldHealth > 0) {
					float totalFire = 0, protectedFire = 0;
					for (const auto& plant : search.plants) {
						if (plant.health <= 0 || plant.dps <= 0 || (plant.melon ? plant.row != row : std::abs(plant.row-row) > plant.rowRadius)) continue;
						totalFire += plant.dps;
						protectedFire += plant.dps*ColdStorageSearch::ShieldProtectionFraction(option.unit,plant);
					}
					if (totalFire > 0) option.firePreferenceScale = protectedFire/totalFire;
				}
				search.options.push_back(option);
			}
		}
		if(IsWeatherStation()) for(int d=0;d<3;++d) for(int v=0;v<WeatherStationRules::Count(d);++v) {
			if(!CanChangeStationControl(d,v,false)) continue;
			ColdStorageSearch::Option option; option.device=d; option.setting=v; option.type=-1-d*8-v; option.row=0; option.cost=WeatherStationRules::Cost(d,v);
			search.options.push_back(option);
		}
		for (int row = 0; row < mRows; ++row) {
			auto& context = search.context[row]; context[0] = 1;
			float maximum = 0, health = 0;
			for (const auto& z : snapshot.zombies) if (!z.mindControlled && z.row == row) {
				maximum += z.bodyMaxHealth + z.helmMaxHealth + z.shieldMaxHealth;
				health += z.bodyHealth + z.helmHealth + z.shieldHealth;
				context[2] += 1.0f / 3;
				const Zombie* entity = mEntityRegistry.GetZombie(z.id);
				if (entity && entity->mZombieType == ZombieType::ZOMBIE_ICE_WORKER) context[6] += 1;
			}
			context[1] = maximum > 0 ? 1 - health / maximum : 0;
			context[3] = frontHealth[row] / 4000;
			context[4] = std::clamp(slowDuty[row], 0.0f, 1.0f);
			context[5] = directDps[row] / 60;
			for (const auto& p : snapshot.plants) if (p.row == row && p.column <= 2 && p.pumpkinShell)
				context[7] += p.health / 4000;
		}
		// 只在正常决策开放有界信息试验；所有能力仍来自当前合法选项。
		// 真实开局准备由正常决策时钟保持，尚未兑现的队列/可返回事务不叠加试验。
		// 已有普通部队可参与同世界经营对照，其全额成交资本先占风险，不需等前锋死光。
		// 没有90秒强制采购、三轮升级或昂贵兵种绕过上限；资金在搜索和提交时各重验。
		search.informationalTrials=search.allowWait && (s.decisions>0 || s.decisionRemaining<=0)
			&& !HasColdStoragePendingTroopTransactions() && !s.boundedTrials.Disabled()
			&& std::none_of(search.current.begin(),search.current.end(),[](const auto& unit) {
				// 后付费能力无法由本次采购标价封顶，支援延寿也可能使旧兵额外扣费。
				return unit.body.health>0 && ColdStorageSearch::HasInformationalTrialAutomaticFees(unit);
			});
		search.trialHistory=s.boundedTrials;
		// 最终复查必须完整执行有限搜索，始终在后台；不让墙钟截止冒充无路可走。
		const bool finalReview=!probe && search.allowWait && CanReviewColdStorageStall();
		search.stallReview=finalReview;
		if(finalReview) search.searchVersion=2;

		const auto seed = 0xC01D1234u + static_cast<unsigned>(s.decisions * 31) + static_cast<unsigned>(s.elapsed);
		if (probe) {
			probe->snapshot = std::move(search); probe->weights = *weights; probe->seed = seed;
			probe->captured = true;
			return;
		}
		std::vector<std::uint64_t> tickets;
		for (const auto& paid : s.pending) tickets.push_back(paid.ticket);
		if (background || finalReview) {
			if (!mColdStoragePlanner) mColdStoragePlanner = std::make_unique<ColdStorageSearch::Planner>();
			mColdStoragePlanningTickets = std::move(tickets);
			mColdStoragePlanningAt = s.elapsed;
			mColdStoragePlanningVersion = requestedVersion;
			mColdStoragePlanningStamp = ColdStoragePlanningStamp();
			if(finalReview) mColdStorageStallStamp=ColdStorageStallStamp();
			const double scale=std::max(1.0f,DeltaTime::GetTimeScale());
			double budgetMs=kPlanningWallBudgetMs;
			// 空场连续因计算用尽而等待时加深搜索；有在场/在途兵力或已经出手就恢复常规预算。
			// 只增加后台计算机会，不放宽旧快照门禁，也不把等待时间转成购买奖励。
			if (resumePortfolio && s.planningTimeLimited && search.current.empty() && s.pending.empty())
				budgetMs=std::min(kPlanningRecoveryBudgetMs,std::max(kPlanningWallBudgetMs,s.planningBudgetMs*scale)*2);
			s.planning = mColdStoragePlanner->Start(std::move(search),*weights,seed,
				finalReview ? 0 : budgetMs/scale);
			if (s.planning) ++s.planningStarted;
			s.stallReviewRunning=s.planning && finalReview;
			if(s.stallReviewRunning) ++s.stallReviewsStarted;
			// 启动失败留待下一次重试，不在渲染帧中突然回退执行昂贵的完整搜索。
			s.attackDeferred = true;
			return;
		}
		// 同局面消融须固定已付款的行与到达时刻，不能把队列重排混成预测能力差异。
		const auto revision = GameAPP::mAutoTestMode && TestDriver::GetInstance().CommanderPreservePaidQueue()
			? ColdStorageSearch::QueueRevision{} : ColdStorageSearch::ReplanCommitted(search,*weights,seed ^ 0x91A7u);
		auto result = ColdStorageSearch::Search(search,*weights,seed);
		ApplyColdStoragePlan(search,result,revision,requestedVersion,0,tickets,seed);
		return;
	}
	// 对每条路线比较裸投与各个已解锁护卫，护卫是否值得买由净收益决定。
	// 普通僵尸也可作早期护卫；不改其他关卡的兵种解锁波数，不强制先凑重甲血量。
	std::array<ZombieType, 6> economyGuards;
	economyGuards.fill(ZombieType::NUM_ZOMBIE_TYPES);
	for (int row = 0; row < mRows; ++row) {
		investment[row] = -1000.0f;
		auto evaluateGuard = [&](ZombieType guard, float entryDelay) {
			const bool buyingGuard = guard != ZombieType::NUM_ZOMBIE_TYPES;
			const int charge = buyingGuard ? GetZombieIceCost(guard) : 0;
			if (!workerUnlocked || charge + IceProduction::WorkerCost > s.enemyIce) return;
			auto guards = rowGuards[row];
			EconomyMover worker;
			worker.x = SCENE_WIDTH + 40.0f;
			worker.speed = kWorkerForecastSpeed;
			worker.health = IceProduction::WorkerHealth;
			worker.spawnAt = 1.0f + (buyingGuard ? kDeploySpacing + entryDelay : 0.0f);
			worker.stopX = frontX[row] + kForecastContactDistance;
			if (buyingGuard) {
				EconomyMover newGuard = worker;
				newGuard.speed *= Assault(guard).speed;
				newGuard.health = Assault(guard).health;
				newGuard.spawnAt = 1.0f;
				newGuard.futureSlowFactor = 1.0f - (1.0f - newGuard.slowFactor) * std::clamp(slowDuty[row], 0.0f, 1.0f);
				guards.push_back(newGuard);
			}
			float loss = 0.0f, cover = 0.0f;
			const float income = expectedIncome(row, worker, guards, IceProduction::Interval,
				IceProduction::InitialYield, buyingGuard ? 1 : 0, -1, &loss, &cover);
			std::vector<ColdStorageStrategy::SplashUnit> additions{newSplashUnit(ZombieType::ZOMBIE_ICE_WORKER, row, worker.spawnAt)};
			if (buyingGuard) additions.push_back(newSplashUnit(guard, row, 1.0f));
			const float net = income - IceProduction::WorkerCost - charge
				- workers[row] * (6.0f + directSplash[row] * 0.05f) - std::max(0.0f, collateral(additions));
			if (net > investment[row]) {
				investment[row] = net;
				economyGuards[row] = guard;
				s.economyBlastLossByRow[row] = loss;
				s.economyGuardCostByRow[row] = charge;
				s.economyEntryDelayByRow[row] = entryDelay;
				s.economyCoverByRow[row] = cover;
			}
		};
		evaluateGuard(ZombieType::NUM_ZOMBIE_TYPES, 0.0f);
		for (ZombieType type : mSpawnZombieList) {
			const auto profile = Assault(type);
			if (type == ZombieType::ZOMBIE_ICE_WORKER || profile.support || profile.bypass
				|| !IsSpawnRowCompatible(type, row)
				|| (s.elapsed < 80 && GetZombieIceCost(type) >= 8)
				|| !isUnlocked(type)) continue;
			evaluateGuard(type, kWorkerEntryDelay);
			evaluateGuard(type, kWorkerLateEntryDelay);
		}
		s.economyNetByRow[row] = investment[row];
		if (investment[row] > s.economyValue) { s.economyValue = investment[row]; s.economyRow = row; }
	}


	// 战略层按实战目标读取模仿者，不把其代理卡身份当成没有生产/攻击能力。
	std::vector<PlantDefenseMonteCarlo::CardSnapshot> growthCards;
	if (mCardSlotManager) for (const Card* card : mCardSlotManager->GetCards()) {
		if (!card) continue;
		const auto type = card->GetGameplayPlantType();
		const auto& profile = GameDataManager::GetInstance().GetPlantSimulationProfile(type);
		if (card->GetSunCost() >= 0 && (profile.attackDps <= 0.0f || !profile.persistent || profile.daytimeDormant)) continue;
		PlantDefenseMonteCarlo::CardSnapshot future;
		future.typeKey = static_cast<int>(type);
		future.cost = card->GetSunCost();
		future.cooldownRemaining = (card->GetCooldownTimer() / cardRecharge(card));
		future.cooldownTime = (card->GetCooldownTime() / cardRecharge(card));
		future.attackDps = profile.attackDps;
		for (int row = 0; row < mRows; ++row) for (int col = 0; col < mColumns; ++col)
			if (CanPlantAt(type, row, col)) future.legalCellMask |= std::uint64_t{1} << (row * mColumns + col);
		if (future.legalCellMask) growthCards.push_back(future);
	}
	// 只按当前卡槽、冷却和资源估计补阵能力；双金盏花是两张独立经济卡，共享冰块预算。
	float futureSun = static_cast<float>(mSun), growthIce = static_cast<float>(s.playerIce + s.orderIce) + playerProduction;
	for (const auto& plant : snapshot.plants)
		if (!dynamic_cast<const IceMint*>(mEntityRegistry.GetPlant(plant.id)))
			futureSun += std::max(0.0f, plant.sunPerSecond) * kEconomyHorizon;
	auto cardUses = [&](const auto& card) {
		return card.cooldownRemaining > kEconomyHorizon ? 0
			: 1 + static_cast<int>((kEconomyHorizon - card.cooldownRemaining) / std::max(1.0f, card.cooldownTime));
	};
	for (const auto& card : growthCards) if (card.cost < 0) {
		const int iceCost = std::max(1, GetPlantIceCost(static_cast<PlantType>(card.typeKey)));
		const int uses = std::min(cardUses(card), static_cast<int>(growthIce) / iceCost);
		futureSun -= card.cost * uses;
		growthIce -= iceCost * uses;
	}
	std::vector<const PlantDefenseMonteCarlo::CardSnapshot*> attacks;
	for (const auto& card : growthCards) if (card.attackDps > 0 && card.cost > 0) attacks.push_back(&card);
	std::stable_sort(attacks.begin(), attacks.end(), [](const auto* a, const auto* b) {
		return a->attackDps / a->cost > b->attackDps / b->cost;
	});
	std::uint64_t builtCells = 0;
	s.playerGrowthDps = 0.0f;
	for (const auto* card : attacks) {
		const int iceCost = GetPlantIceCost(static_cast<PlantType>(card->typeKey));
		for (int use = 0; use < cardUses(*card) && futureSun >= card->cost && growthIce >= iceCost; ++use) {
			int bestCell = -1;
			float gain = 0.0f;
			for (int cell = 0; cell < mRows * mColumns; ++cell) {
				const auto bit = std::uint64_t{1} << cell;
				if (!(card->legalCellMask & bit) || (builtCells & bit)) continue;
				float oldDps = 0.0f;
				for (const auto& plant : snapshot.plants)
					if (plant.row * mColumns + plant.column == cell) oldDps += plant.attackDps;
				if (card->attackDps - oldDps > gain) { gain = card->attackDps - oldDps; bestCell = cell; }
			}
			if (bestCell < 0) break;
			builtCells |= std::uint64_t{1} << bestCell;
			futureSun -= card->cost;
			growthIce -= iceCost;
			s.playerGrowthDps += gain;
		}
	}

	const int stage = MiniGame::IsBrawl(mLevel) || mIsSurvival ? 9
		: std::clamp(AdventureProgression::GetLevelNumberInArea(mLevel), 1, 9);
	const int assaultCap = stage <= 5 ? kAssaultEarlyBudget : kAssaultLateBudget;
	const int availableSlots = std::max(0, GetColdStorageDeploymentLimit() - GetColdStorageHostileCount() - static_cast<int>(s.pending.size()));
	struct RaidChoice {
		ZombieType type = ZombieType::NUM_ZOMBIE_TYPES;
		ColdStorageStrategy::RaidResult forecast;
		float score = -100000.0f;
		int count = 0, cost = 0;
		std::vector<ZombieType> troops;
	};
	std::array<RaidChoice, 6> raids;
	int raidRow = -1;
	float bestRaidScore = -100000.0f, totalDirectDps = 0.0f;
	for (int row = 0; row < mRows; ++row) {
		totalDirectDps += directDps[row];
		ColdStorageStrategy::Raid raid;
		for (int col = mColumns - 1; col >= 0; --col) {
			ColdStorageStrategy::Target target;
			target.x = GetCellCenterPosition(row, col).x;
			for (const auto& plant : snapshot.plants) if (plant.row == row && plant.column == col && plant.canBeEaten) {
				target.health += plant.health;
				target.attackDps += plant.attackDps;
				if (const Plant* entity = mEntityRegistry.GetPlant(plant.id))
					target.reward += PlantKillIce(GetPlantIceCost(entity->GetPlacementType()), s.difficulty);
			}
			if (target.health > 0.0f) raid.targets.push_back(target);
		}
		raid.spawnX = SCENE_WIDTH + 40.0f;
		raid.guardHealth = escort[row];
		for (const auto& unit : formation) if (unit.row == row && unit.smashSeconds > 0 && unit.x >= frontX[row] - 100.0f) {
			raid.guardSmashSeconds = unit.smashSeconds;
			raid.guardSpeed = unit.speed;
		}
		raid.directDps = directDps[row] + std::max(0.0f, dps[row] - directDps[row]) / 3.0f;
		raid.splashDps = directSplash[row];
		raid.slowFactor = 1.0f - 0.7f * std::clamp(slowDuty[row], 0.0f, 1.0f);
		auto evaluateRaid = [&](const std::vector<ZombieType>& troops) {
			raid.members.clear();
			std::vector<ColdStorageStrategy::SplashUnit> additions;
			int cost = 0;
			for (size_t i = 0; i < troops.size(); ++i) {
				const auto profile = Assault(troops[i]);
				const int price = GetZombieIceCost(troops[i]);
				cost += price;
				raid.members.push_back({profile.health, kWorkerForecastSpeed * profile.speed, static_cast<float>(price), profile.smashSeconds});
				additions.push_back(newSplashUnit(troops[i], row, 1.0f + i * kDeploySpacing));
			}
			if (cost > std::min(s.enemyIce, assaultCap)) return;
			const auto risk = blastRisk(additions);
			raid.blastTime = risk.time; raid.guardBlastDamage = 0;
			raid.blastDamage.assign(troops.size(), 0);
			if (!risk.damageByUnit.empty()) {
				for (size_t i = 0; i < formation.size(); ++i)
					if (formation[i].row == row && !formation[i].economic) raid.guardBlastDamage += std::min(formation[i].health, risk.damageByUnit[i]);
				for (size_t i = 0; i < troops.size(); ++i) raid.blastDamage[i] = risk.damageByUnit[formation.size() + i];
			}
			auto forecast = ColdStorageStrategy::ForecastRaid(raid);
			forecast.net -= std::max(0.0f, collateral(additions));
			const float score = forecast.net + (forecast.cellsBroken > 0 ? forecast.cellsBroken * 60.0f : -1000.0f)
				+ std::min(24.0f, forecast.remainingHealth / 500.0f);
			if (score > raids[row].score)
				raids[row] = {troops.front(), forecast, score, static_cast<int>(troops.size()), cost, troops};
		};
		for (ZombieType type : mSpawnZombieList) {
			const auto profile = Assault(type);
			if (profile.support || profile.bypass || !IsSpawnRowCompatible(type, row)
				|| (s.elapsed < 80 && GetZombieIceCost(type) >= 8)
				|| !isUnlocked(type)) continue;
			const int maxCount = std::min({stage <= 5 ? 12 : 16, availableSlots,
				std::min(s.enemyIce, assaultCap) / GetZombieIceCost(type)});
			for (int count = 1; count <= maxCount; ++count) {
				evaluateRaid(std::vector<ZombieType>(count, type));
				// 同时比较破障在前、快兵在后的组合，避免只能在纯巨人与纯橄榄中二选一。
				if (type == ZombieType::ZOMBIE_FOOTBALL && count >= 3) {
					const auto heavy = ZombieType::ZOMBIE_GARGANTUAR;
					if (std::find(mSpawnZombieList.begin(), mSpawnZombieList.end(), heavy) != mSpawnZombieList.end()
						&& IsSpawnRowCompatible(heavy, row) && isUnlocked(heavy)) {
						auto mixed = std::vector<ZombieType>(count, type);
						mixed[0] = mixed[1] = heavy;
						evaluateRaid(mixed);
					}
				}
			}
		}
		s.raidNetByRow[row] = raids[row].forecast.net;
		if (raids[row].score > bestRaidScore) { bestRaidScore = raids[row].score; raidRow = row; }
	}
	ColdStorageStrategy::Situation situation;
	situation.rows = mRows;
	situation.defenseDps = totalDirectDps;
	situation.defenseHealth = totalArmor;
	situation.playerGrowthDps = s.playerGrowthDps;
	situation.productionIncome = s.predictedProduction;
	situation.investmentNet = s.economyValue;
	if (raidRow >= 0) {
		situation.raidNet = raids[raidRow].forecast.net;
		situation.raidCellsBroken = raids[raidRow].forecast.cellsBroken;
		s.predictedKillIncome = raids[raidRow].forecast.income;
	}
	const auto policy = ColdStorageStrategy::Choose(situation);
	s.commanderStrategy = policy.name;
	s.spendingHorizon = policy.spendingHorizon;
	int reserve = s.enemyIce < 64 ? 0 : static_cast<int>(std::min(s.enemyIce / 3.0f,
		std::clamp(s.initialEnemyIce * kReserveFraction, 24.0f, 120.0f)));
	if (policy.racePlayer) reserve /= 3;
	const int normalCap = stage <= 5 ? kNormalEarlyBudget : kNormalLateBudget;
	const float forecastIncome = s.predictedProduction + (policy.racePlayer ? s.predictedKillIncome : 0.0f);
	const int baseBudget = std::clamp(static_cast<int>(std::ceil((s.enemyIce / policy.spendingHorizon
		+ static_cast<float>(kSupplyIce) / kSupplySeconds + forecastIncome / kEconomyHorizon)
		* DecisionInterval(s.elapsed, policy.racePlayer))), s.elapsed < 120 ? 8 : 16, normalCap);
	int budget = baseBudget;
	int slots = s.elapsed < 120 ? 2 : s.elapsed < 240 ? 4 : (stage <= 5 ? 8 : 11);

	float bestOpportunity = -1.0f;
	int focus = -1;
	for (int row = 0; row < mRows; ++row) {
		// 有前锋且屏障薄弱才值得总攻；空场并不是花光库存的理由。
		if (escort[row] < kSupportHealthRequired || frontlineCount[row] < 2) continue;
		const float pressure = escort[row] / std::max(1000.0f, dps[row] * kForecastHorizon + frontArmor[row] * 0.5f);
		const float opportunity = pressure + std::max(0.0f, 2.0f - frontArmor[row] / 2000.0f);
		if (opportunity > bestOpportunity) { bestOpportunity = opportunity; focus = row; }
	}
	const bool saturated = GetColdStorageHostileCount() >= 12
		&& totalHealth > totalDps * kForecastHorizon + totalArmor * 0.6f + 4000.0f;
	if (((likelyBreach && !blastSoon) || saturated) && s.dispatchQuietSeconds < kMaxObserveSeconds) {
		s.commanderMode = "observe";
		budget = 0;
	}
	else if (focus >= 0 && bestOpportunity >= kAssaultOpportunityThreshold && !blastSoon
		&& s.elapsed >= 120 && s.assaultCooldown <= 0.0f) {
		const float fastestArrival = (static_cast<float>(SCENE_WIDTH) + 40.0f - frontX[focus]) / 40.0f + 4.0f;
		if (responseWindow > fastestArrival) {
			s.commanderMode = "assault";
			budget = std::min(assaultCap, std::max(96, baseBudget * 2));
			slots = stage <= 5 ? 12 : 16;
			reserve /= 2;
			s.commanderFocusRow = focus;
		}
	}
	// 玩家发展更快或需要集中攻坚时，可主动组织整批进攻；不再要求已有两只前锋才敢发起。
	if (s.commanderMode != "observe" && (policy.racePlayer || policy.siege) && raidRow >= 0
		&& raids[raidRow].forecast.cellsBroken > 0 && s.elapsed >= 80.0f && s.assaultCooldown <= 0.0f) {
		s.commanderMode = "assault";
		s.commanderFocusRow = raidRow;
		budget = std::min(assaultCap, std::max({baseBudget * 2, raids[raidRow].cost, policy.siege ? 96 : 128}));
		slots = stage <= 5 ? 12 : 16;
		reserve = policy.racePlayer ? 0 : reserve / 2;
	}
	if (s.commanderMode == "pressure" && blastSoon) {
		s.commanderMode = "probe";
		budget = std::max(8, baseBudget * 2 / 3);
		slots = std::min(slots, 3);
	}
	// 有明确突破机会时优先猛攻；否则比较可兑现的经济收益与玩家扩张速度。
	// 生产收入已经进入基础预算，不会因为赚到更多冰仍只按固定补给花钱。
	if (workerUnlocked && s.commanderMode != "assault" && s.commanderMode != "observe"
		&& !policy.racePlayer && !policy.siege
		&& s.economyRow >= 0 && s.economyValue > kInvestmentMargin) {
		s.commanderMode = "economy";
		s.commanderFocusRow = s.economyRow;
		const int packageCost = IceProduction::WorkerCost + s.economyGuardCostByRow[s.economyRow];
		reserve = std::min(reserve, std::max(0, s.enemyIce - packageCost));
		budget = std::min(normalCap, std::max(baseBudget, packageCost));
		slots = std::max(slots, 2);
	}
	if (s.commanderMode == "observe" && !likelyBreach && workerUnlocked && s.economyRow >= 0
		&& s.economyValue > kInvestmentMargin && s.economyGuardCostByRow[s.economyRow] == 0) {
		s.commanderMode = "harvest";
		budget = IceProduction::WorkerCost;
		reserve = 0;
		slots = 0;
	}
	// 余额很低时主动花完，不靠保留一只普通僵尸的钱维持永不结束的补给循环。
	if (s.enemyIce <= 24 && s.commanderMode != "observe" && s.commanderMode != "economy" && s.commanderMode != "harvest") {
		s.commanderMode = "last_stand";
		budget = s.enemyIce;
		reserve = 0;
	}
	if (s.commanderMode == "assault" && s.commanderFocusRow >= 0) {
		const auto& core = raids[s.commanderFocusRow];
		if (core.forecast.cellsBroken > 0) {
			// 为预计核心预留足够预算；实际付款仍受下方爆区和梯队门禁约束。
			reserve = std::min(reserve, std::max(0, s.enemyIce - core.cost));
			budget = std::max(budget, core.cost);
		}
	}
	budget = std::min(budget, std::max(0, s.enemyIce - reserve));
	s.commanderBudget = budget;
	s.commanderReserve = reserve;
	if (budget <= 0) return;

	bool heavyUnlocked = false;
	for (ZombieType type : mSpawnZombieList)
		if (Assault(type).smashSeconds > 0.0f && isUnlocked(type))
			heavyUnlocked = true;
	const int attackRow = s.commanderMode == "assault" ? s.commanderFocusRow : -1;
	const int requiredFront = attackRow >= 0 && raids[attackRow].forecast.cellsBroken > 0 ? raids[attackRow].count : 0;
	const int requiredFrontCost = requiredFront > 0 ? raids[attackRow].cost : 0;
	// 进攻预算中预留一名工人的价款；最终仍按实际已购买前排算边际收益，不满足就保留库存。
	const int followupReserve = workerUnlocked && (s.commanderMode == "harvest"
		|| (s.commanderMode != "economy" && s.commanderMode != "observe" && budget >= 72
			&& (heavyUnlocked || totalHealth >= 3000.0f) && budget - IceProduction::WorkerCost >= requiredFrontCost))
		? IceProduction::WorkerCost : 0;
	budget -= followupReserve;
	std::array<float, 6> lastGuardSpawn{};
	const bool investing = s.commanderMode == "economy";
	const ZombieType economyGuard = investing ? economyGuards[s.economyRow] : ZombieType::NUM_ZOMBIE_TYPES;
	bool guardCommitted = economyGuard == ZombieType::NUM_ZOMBIE_TYPES;
	std::array<int, static_cast<int>(ZombieType::NUM_ZOMBIE_TYPES)> chosen{};
	const int initialIce = s.enemyIce;
	const float blastStake = std::max(investing ? static_cast<float>(IceProduction::WorkerCost + s.economyGuardCostByRow[s.economyRow]) : 0.0f,
		std::clamp(16.0f + initialIce * kBlastStakeFraction, kBlastStakeMinimum, kBlastStakeMaximum));
	bool riskBlocked = false;
	for (int slot = 0; slot < slots; ++slot) {
		const bool formingAttack = requiredFront > 0 && waveRows[attackRow] < requiredFront;
		float best = std::numeric_limits<float>::lowest();
		ZombieType selected = ZombieType::NUM_ZOMBIE_TYPES;
		int selectedRow = -1;
		float selectedDelay = 0, selectedBlastLoss = 0;
		for (ZombieType type : mSpawnZombieList) {
			const int cost = GetZombieIceCost(type);
			if (cost > budget || cost > s.enemyIce || !isUnlocked(type)) continue;
			const auto profile = Assault(type);
			const bool economicUnit = type == ZombieType::ZOMBIE_ICE_WORKER;
			if (economicUnit && s.commanderMode != "economy") continue;
			if (s.elapsed < 80 && cost >= 8 && !economicUnit) continue;
			for (int row = 0; row < mRows; ++row) {
				if (!IsSpawnRowCompatible(type, row)) continue;
				// 战略收益来自完整编队，不能在实际提交时把核心拆散成各路少量送兵。
				if (formingAttack && (row != attackRow || type != raids[attackRow].troops[waveRows[attackRow]])) continue;
				if (economicUnit && (row != s.economyRow || !guardCommitted
					|| investment[row] <= kInvestmentMargin)) continue;
				// 新经济组合先买护卫且保留工人成交价，避免预算被其他兵种抢走。
				if (investing && !guardCommitted
					&& (type != economyGuard || row != s.economyRow
						|| budget < cost + IceProduction::WorkerCost)) continue;
				const bool specialist = type == ZombieType::ZOMBIE_HEALER || type == ZombieType::ZOMBIE_POLAR_CLOCKMAKER
					|| type == ZombieType::ZOMBIE_AURORA_PRIEST;
				if (specialist && escort[row] < kSupportHealthRequired) continue;
				if (type == ZombieType::ZOMBIE_HEALER && healers[row] > 0) continue;
				// 炸弹风险已按经营组合整体估价；允许已选护卫后跟一名工人，其他兵力仍分路。
				if (blastSoon && !formingAttack && waveRows[row] >= (slots + mRows - 1) / mRows
					&& !(economicUnit && chosen[static_cast<int>(type)] == 0)) continue;
				++s.candidatesEvaluated;
				float score = 0.0f;
				for (int sample = 0; sample < kForecastSamples; ++sample) {
					const float fire = dps[row] * (0.85f + 0.05f * sample);
					const float exposure = kForecastHorizon / profile.speed * (1.0f + std::min(0.7f, control[row] * 0.2f));
					const float shield = std::min(escort[row] * 0.35f, fire * exposure * 0.7f);
					const float remainingHealth = profile.health - std::max(0.0f, fire * exposure - shield);
					score += std::clamp(remainingHealth / profile.health, -1.5f, 1.0f) * 4.0f;
				}
				score /= kForecastSamples;
				score += 1.5f * std::log1p(profile.health / cost / 100.0f) + value[row] * 0.12f;
				score += 3.0f * profile.speed / (1.0f + armor[row]);
				if (profile.bypass) score += std::min(3.0f, armor[row] * 0.5f) + s.habits[0] + s.habits[3];
				if (type == ZombieType::ZOMBIE_ADAPTIVE_HELMET) score += s.habits[2];
				if (profile.support) score += std::min(4.0f, escort[row] / 1200.0f) - (escort[row] < 500 ? 3.0f : 0.0f);
				if (specialist) score += std::min(3.0f, escort[row] / 1800.0f) - specialists[row] * 2.5f;
				if (profile.splash) score += std::min(2.0f, value[row] * 0.15f);
				score -= committed[row] * (0.25f + std::min(1.0f, splash[row] / 100.0f) + (blastSoon ? 0.35f : 0.0f) + s.habits[1]);
				score -= chosen[static_cast<int>(type)] * (s.commanderMode == "assault" ? 0.3f : 1.25f);
				if (profile.smashSeconds > 0.0f) score += std::min(7.0f, armor[row] * 0.6f);
				if (s.commanderMode == "assault" && raids[row].type == type) score += 4.0f;
				if (s.commanderFocusRow == row) score += 2.5f;
				else if (!blastSoon && waveRows[row] > 0) score += 0.9f;
				// 慢速重装抵达前炸弹会转好时，不把当前冷却误认为安全的集结窗口。
				const float arrival = (static_cast<float>(SCENE_WIDTH) + 40.0f - frontX[row]) / (20.0f * profile.speed);
				if (responseWindow <= arrival && profile.health >= 1500.0f) score -= 0.8f + waveRows[row] * 0.5f;
				if (economicUnit) score += 15.0f + std::min(8.0f, investment[row] * 0.05f) - chosen[static_cast<int>(type)] * 10.0f;
				else if (!profile.support && !profile.bypass && profile.health >= 1000.0f) {
					// 为成熟且缺掩护的工人补肉盾，也适用于暂停经济扩张的回合。
					score += std::min(10.0f, workerValue[row] / 15.0f) * std::min(1.0f, guardNeed[row] / 1000.0f);
				}
				float candidateDelay = 1.0f + slot * kDeploySpacing
					+ (economicUnit && economyGuard != ZombieType::NUM_ZOMBIE_TYPES ? s.economyEntryDelayByRow[row] : 0.0f);
				if (economicUnit && economyGuard != ZombieType::NUM_ZOMBIE_TYPES)
					candidateDelay = std::max(candidateDelay, lastGuardSpawn[row] + s.economyEntryDelayByRow[row]);
				if (profile.speed > 1.5f && frontHealth[row] >= kBreachFrontHealth) {
					float firstBreach = std::numeric_limits<float>::max();
					const float slow = 1.0f - 0.7f * std::clamp(slowDuty[row], 0.0f, 1.0f);
					for (const auto& front : formation) if (front.row == row && front.smashSeconds > 0 && front.health > 0) {
						const float arrival = front.spawnAt + front.stopped + front.eating
							+ std::max(0.0f, front.x - frontX[row] - kForecastContactDistance) / std::max(1.0f, front.speed * slow);
						firstBreach = std::min(firstBreach, arrival + front.smashSeconds / std::max(0.5f, slow));
					}
					if (firstBreach < std::numeric_limits<float>::max()) {
						const float travel = std::max(0.0f, SCENE_WIDTH + 40.0f - frontX[row] - kForecastContactDistance)
							/ (kWorkerForecastSpeed * profile.speed * slow);
						if (firstBreach - travel > candidateDelay + kStagingRecheck) { riskBlocked = true; continue; }
						candidateDelay = std::max(candidateDelay, firstBreach - travel);
					}
				}
				float safeDelay = candidateDelay;
				auto exposure = blastRisk({newSplashUnit(type, row, safeDelay)});
				// 短暂错开能真正拉开爆区时才预付；前队被堵住时，钱留在库存，下一轮再看战况。
				while (exposure.loss > blastStake && safeDelay < candidateDelay + kStagingRecheck) {
					safeDelay += 1.0f;
					exposure = blastRisk({newSplashUnit(type, row, safeDelay)});
				}
				if (exposure.loss > blastStake) { riskBlocked = true; continue; }
				score -= exposure.addedLoss * kBlastScorePerIce;
				const float loss = collateral({newSplashUnit(type, row, safeDelay)});
				s.splashRiskByRow[row] = std::max(s.splashRiskByRow[row], loss);
				// 总攻核心已按整批损益选定；零散增援则须靠自身战术收益覆盖引火损失。
				const bool formingEconomy = investing && (!guardCommitted || (economicUnit && chosen[static_cast<int>(type)] == 0));
				if (!formingAttack && !formingEconomy) {
					score -= std::max(0.0f, loss) * kCollateralScorePerIce;
					if (loss > 0.0f && score <= 0.0f) continue;
				}
				score += GameRandom::Range(0.0f, 0.65f);
				if (score > best) {
					best = score; selected = type; selectedRow = row;
					selectedDelay = safeDelay; selectedBlastLoss = exposure.loss;
				}
			}
		}
		if (selectedRow < 0) break;
		const bool buyingWorker = selected == ZombieType::ZOMBIE_ICE_WORKER;
		const float delay = selectedDelay;
		if (!QueueColdStorageZombie(selected, selectedRow, delay)) break;
		s.formationBlastLoss = std::max(s.formationBlastLoss, selectedBlastLoss);
		formation.push_back(newSplashUnit(selected, selectedRow, delay));
		if (investing && selected == economyGuard && selectedRow == s.economyRow) guardCommitted = true;
		budget -= GetZombieIceCost(selected);
		s.lastAttackRow = selectedRow;
		s.lastBestScore = best;
		++chosen[static_cast<int>(selected)];
		++committed[selectedRow];
		++waveRows[selectedRow];
		if (selected == ZombieType::ZOMBIE_HEALER) ++healers[selectedRow];
		if (selected == ZombieType::ZOMBIE_HEALER || selected == ZombieType::ZOMBIE_POLAR_CLOCKMAKER
			|| selected == ZombieType::ZOMBIE_AURORA_PRIEST) ++specialists[selectedRow];
		else if (!buyingWorker) {
			escort[selectedRow] += Assault(selected).health;
			if (!Assault(selected).support && !Assault(selected).bypass) {
				EconomyMover guard;
				guard.x = SCENE_WIDTH + 40.0f;
				guard.speed = kWorkerForecastSpeed * Assault(selected).speed;
				guard.health = Assault(selected).health;
				guard.spawnAt = delay;
				guard.stopX = frontX[selectedRow] + kForecastContactDistance;
				guard.futureSlowFactor = 1.0f - (1.0f - guard.slowFactor) * std::clamp(slowDuty[selectedRow], 0.0f, 1.0f);
				rowGuards[selectedRow].push_back(guard);
				lastGuardSpawn[selectedRow] = delay;
			}
			guardNeed[selectedRow] = std::max(0.0f, guardNeed[selectedRow] - Assault(selected).health);
		}
		if (buyingWorker) { ++workers[selectedRow]; investment[selectedRow] -= 12.0f; }
	}
	if (followupReserve > 0 && s.enemyIce >= IceProduction::WorkerCost) {
		int followRow = -1;
		float followDelay = 0.0f, bestNet = kInvestmentMargin;
		for (int row = 0; row < mRows; ++row) {
			for (float spacing : {kWorkerEntryDelay, kWorkerLateEntryDelay}) {
				EconomyMover worker;
				worker.x = SCENE_WIDTH + 40.0f;
				worker.speed = kWorkerForecastSpeed;
				worker.health = IceProduction::WorkerHealth;
				worker.stopX = frontX[row] + kForecastContactDistance;
				worker.spawnAt = lastGuardSpawn[row] > 0.0f ? lastGuardSpawn[row] + spacing : 1.0f;
				if (blastRisk({newSplashUnit(ZombieType::ZOMBIE_ICE_WORKER, row, worker.spawnAt)}).loss > blastStake) {
					riskBlocked = true;
					continue;
				}
				const int freshGuards = static_cast<int>(std::count_if(rowGuards[row].begin(), rowGuards[row].end(),
					[](const auto& guard) { return guard.spawnAt > 0.0f; }));
				const float income = expectedIncome(row, worker, rowGuards[row], IceProduction::Interval,
					IceProduction::InitialYield, freshGuards, -1, nullptr, nullptr);
				// 前排已为进攻付款，跟进仅比较工人新增费用；仍扣同路堆积与溅射风险。
				const float net = income - IceProduction::WorkerCost - workers[row] * (6.0f + directSplash[row] * 0.05f)
					- std::max(0.0f, collateral({newSplashUnit(ZombieType::ZOMBIE_ICE_WORKER, row, worker.spawnAt)}));
				if (net > bestNet) { bestNet = net; followRow = row; followDelay = worker.spawnAt; }
			}
		}
		if (followRow >= 0 && QueueColdStorageZombie(ZombieType::ZOMBIE_ICE_WORKER, followRow, followDelay)) {
			s.formationBlastLoss = std::max(s.formationBlastLoss,
				blastRisk({newSplashUnit(ZombieType::ZOMBIE_ICE_WORKER, followRow, followDelay)}).loss);
			++s.economicFollowups;
		}
	}
	s.commanderSpent = initialIce - s.enemyIce;
	s.attackDeferred = s.enemyIce > 0 && ((riskBlocked && s.commanderSpent < s.commanderBudget) || s.commanderMode == "probe");
	if (!s.pending.empty()) {
		mCurrentWave = ++s.decisions;
		if(IsWeatherStation()) mMistFuelAssignedThisWave=0;
		for (auto& paid : s.pending) paid.wave = s.decisions;
		ShowPaidWavePrompt(mPresentation, s.commanderSpent);
		s.dispatchQuietSeconds = 0.0f;
		if (s.commanderMode == "assault" && !s.attackDeferred) s.assaultCooldown = kAssaultCooldownSeconds;
	}
}

void Board::ApplyColdStoragePlan(const ColdStorageSearch::Snapshot& search, ColdStorageSearch::Result& result,
	const ColdStorageSearch::QueueRevision& revision, int requestedVersion, float age,
	const std::vector<std::uint64_t>& tickets, std::uint32_t searchSeed)
{
	PROFILE_SCOPE("Commander.Commit");
	// 连付款前拒绝的尝试也保留完整原诊断，不能把旧一次的乐观分数当作本次学习证据。
	mColdStorage.searchTrialDiagnostics=result.trialDiagnostics;
	mColdStorage.trialCommitReason.clear();
	mColdStorage.trialCommitRiskCap=0;
	mColdStorage.trialCommitOutstandingPaidCapital=0;
	const bool informationTrial=result.trialDiagnostics.selected;
	// 旧“明知全亏仍全押”结果没有任何当前付款资格；试验也必须带完整的新诊断。
	if(result.fallbackMode==2 || (result.fallbackMode==1)!=informationTrial) {
		++mColdStorage.trialCommitChecks; ++mColdStorage.trialCommitRejections;
		mColdStorage.trialCommitReason="obsolete_or_inconsistent_fallback";
		mColdStorage.decisionRemaining=0; return;
	}
	mColdStorage.searchObservedDecision=result.observedDecision;
	mColdStorage.searchObservedResponse=search.observedResponse;
	mColdStorage.searchObservedCommitRejected=false;
	mColdStorage.searchObservedCommitRiskCap=0;
	mColdStorage.searchObservedCommitOutstandingPaidCapital=0;
	if(result.assaultContinuationSelected && search.assaultContinuationRelativeTiming) {
		// 时间到期没有实体签名边沿；付款前再次核对未付款锚，不能提交过期的条件后队。
		if(mColdStoragePlanner) mColdStoragePlanner->ObserveAssault(mColdStorage.elapsed,ObserveColdStorageAssault());
		if(!mColdStoragePlanner || !mColdStoragePlanner->AssaultIntent().Eligible()
			|| mColdStoragePlanner->AssaultIntent().Revision()!=search.assaultIntentRevision) {
			mColdStorage.decisionRemaining=0; return;
		}
	}
	const int beforeSkill = mColdStorage.enemyIce;
	// 环境与出兵先共同验证，失效时整案重采，不支付失去配合的半个方案。
	std::vector<int> strikeTargets;
	if(result.precisionTargetID>0) {
		strikeTargets.push_back(result.precisionTargetID);
		strikeTargets.insert(strikeTargets.end(),result.precisionAdditionalTargetIDs.begin(),result.precisionAdditionalTargetIDs.end());
	}
	int jointCost=ColdStorageSkillRules::StrikeIceCost*static_cast<int>(strikeTargets.size());
	int abilityCost=jointCost, newTroops=0;
	for(const auto& action:result.actions) {
		if(action.option<0 || action.option>=static_cast<int>(search.options.size()) || !std::isfinite(action.delay)) {
			mColdStorage.decisionRemaining=0; return;
		}
		const auto& option=search.options[action.option]; jointCost+=option.cost;
		if(option.device>=0 && !CanChangeStationControl(option.device,option.setting,false)) { mColdStorage.decisionRemaining=0; return; }
		if(option.device>=0) abilityCost+=option.cost;
		else {
			const auto type=static_cast<ZombieType>(option.type);
			if(option.row<0 || option.row>=mRows || !IsSpawnRowCompatible(type,option.row)
				|| GetZombieIceCost(type)!=option.cost || std::find(mSpawnZombieList.begin(),mSpawnZombieList.end(),type)==mSpawnZombieList.end()
				|| (!(GameAPP::mAutoTestMode && ColdStoragePolicy::AllUnits()) && !IsColdStorageZombieUnlocked(type))) {
				mColdStorage.decisionRemaining=0; return;
			}
			++newTroops;
		}
	}
	if(jointCost>mColdStorage.enemyIce) { mColdStorage.decisionRemaining=0; return; }
	float currentRisk=0,outstandingCapital=0;
	if(result.observedDecision.selected || informationTrial) {
		// 两类有界风险共用当前伤势折价；已付部队/队列的风险占用仍按成交全价。
		float currentCapital=static_cast<float>(mColdStorage.enemyIce);
		for(const auto& paid:mColdStorage.pending) currentCapital+=paid.cost;
		for(const auto& [id,cost]:mColdStorage.refundableCosts) {
			const auto* zombie=mEntityRegistry.GetZombie(id);
			if(!zombie || !zombie->IsActive() || zombie->IsPreview() || zombie->IsDying()
				|| zombie->IsMindControlled() || !zombie->HasHead()) continue;
			const float maximum=static_cast<float>(zombie->mBodyMaxHealth+zombie->mHelmMaxHealth+zombie->mShieldMaxHealth);
			const float health=static_cast<float>(zombie->mBodyHealth+zombie->mHelmHealth+zombie->mShieldHealth);
			currentCapital+=cost*std::clamp(health/std::max(1.0f,maximum),0.0f,1.0f);
		}
		currentRisk=ColdStorageSearch::RemainingCapitalRisk(
			static_cast<float>(mColdStorage.initialEnemyIce)+mColdStorage.supplied,currentCapital);
		outstandingCapital=static_cast<float>(GetColdStorageDeploymentCapital()-mColdStorage.enemyIce);
	}
	if(informationTrial) {
		++mColdStorage.trialCommitChecks;
		const auto& trial=result.trialDiagnostics;
		const auto checked=mColdStorage.boundedTrials.CheckPurchase(trial.signature,jointCost,
			static_cast<float>(mColdStorage.enemyIce),ColdStorageState::RecoveryReserveIce,currentRisk,outstandingCapital);
		mColdStorage.trialCommitRiskCap=static_cast<float>(checked.cap);
		mColdStorage.trialCommitOutstandingPaidCapital=outstandingCapital;
		mColdStorage.trialCommitReason=ColdStorageTrials::ReasonName(checked.reason);
		// 同一主线程事务验证当前现金和全部标价；不把上轮额度、假想回款或未付后队当作资金。
		// 正式首攻准备不能由诊断/外部结果提前跳过，未兑现/可返回事务也不叠加信息试验。
		bool valid=search.informationalTrials && search.allowWait && trial.complete && trial.signature!=0
			&& trial.signature==ColdStorageSearch::InformationalTrialSignature(search,result.actions)
			&& trial.bill==jointCost && newTroops>0 && abilityCost==0 && strikeTargets.empty()
			&& !result.phasedPlanning.selected && !result.observedDecision.selected
			&& result.forecastPrecisionTargetID==0 && result.forecastPrecisionAdditionalTargetIDs.empty()
			&& result.forecastPrecisionIce==0 && result.followupPolicy.actions.empty()
			&& result.construction.followup.status==ColdStorageSearch::FollowupForecast::Status::Disabled
			&& result.construction.followup.spent==0 && result.construction.followup.realizedActions.empty()
			&& mBoardState==BoardState::GAME && !mTrophySpawned && !HasColdStoragePendingTroopTransactions() && !DeltaTime::IsPaused()
			&& !GameAPP::mDevSpawnPaused;
		if(valid && checked.Allowed()) {
			// 只在将要真实付款的试验上重采公开粗情境；原通用规划戳不覆盖资金够牌/生命档变化。
			// Probe使用状态副本，不取消后台、不推进队列、不重评或追加任何真钱采购。
			ColdStorageSearch::Probe current;
			PlanColdStorageAttack(false,&current);
			std::vector<ColdStorageSearch::Action> mapped;
			if(current.captured && current.snapshot.informationalTrials && current.snapshot.allowWait) {
				for(const auto& action:result.actions) {
					const auto& old=search.options[action.option];
					const auto found=std::find_if(current.snapshot.options.begin(),current.snapshot.options.end(),[&](const auto& option) {
						return option.type==old.type && option.row==old.row && option.device==old.device
							&& option.setting==old.setting && option.cost==old.cost;
					});
					if(found==current.snapshot.options.end()) break;
					mapped.push_back({static_cast<int>(found-current.snapshot.options.begin()),action.delay});
				}
			}
			valid=mapped.size()==result.actions.size()
				&& ColdStorageSearch::InformationalTrialSignature(current.snapshot,mapped)==trial.signature;
		}
		if(!valid || !checked.Allowed()) {
			++mColdStorage.trialCommitRejections;
			if(!valid) mColdStorage.trialCommitReason="changed_trial_state";
			mColdStorage.decisionRemaining=0;return;
		}
	}
	if(result.observedDecision.selected) {
		++mColdStorage.searchObservedCommitChecks;
		const float cap=ColdStorageResponse::PurchaseRiskCap(static_cast<float>(mColdStorage.enemyIce),
			ColdStorageState::RecoveryReserveIce,currentRisk,outstandingCapital);
		mColdStorage.searchObservedCommitRiskCap=cap;
		mColdStorage.searchObservedCommitOutstandingPaidCapital=outstandingCapital;
		const float bill=result.observedDecision.plannedBill;
        // 采样间隔内也可能刚跨过H；直接读取连续来源年龄，不能用尚未更新的revision续一轮宽容。
        const auto currentResponse=mColdStorageResponse.BuildForecast(mColdStorage.elapsed);
        bool crossedResponseWindow=false;
        for(size_t slot=0;slot<currentResponse.sourceExposureSeconds.size();++slot) {
            const float before=search.observedResponse.sourceExposureSeconds[slot];
            crossedResponseWindow|=before>=0 && before<result.observedDecision.windowSeconds
                && currentResponse.sourceExposureSeconds[slot]>=result.observedDecision.windowSeconds;
        }
		// 整案标价包含条件后队；当前零付款的等待也须持有仍有效的证据，不给未来购物车预付权。
		if(crossedResponseWindow || result.observedDecision.revision!=mColdStorageResponse.Revision()
			|| (std::bit_cast<std::uint32_t>(bill)&0x7f800000u)==0x7f800000u
			|| bill<0 || bill>cap || static_cast<float>(jointCost)>bill) {
			mColdStorage.searchObservedCommitRejected=true;
			++mColdStorage.searchObservedCommitRejections;
			mColdStorage.decisionRemaining=0;
			return;
		}
	}
	// 买兵只转移资本，技能/设备会消耗资本并缩减名额；付款前验证最小容量，避免只排入半队。
	const int occupied=GetColdStorageHostileCount()+static_cast<int>(mColdStorage.pending.size());
	const int slots=std::max(0,ColdStorageDeploymentRules::Capacity(GetColdStorageDeploymentCapital()-abilityCost)-occupied);
	if(!search.allowWait && newTroops==0) { mColdStorage.decisionRemaining=0; return; }
	if(newTroops>slots) { mColdStorage.decisionRemaining=0; return; }
	// 诊断保存必须早于同案技能的第一笔扣款；失败只留痕，不影响原提交。
	const auto diagnosticCapture=GameAPP::mAutoTestMode ? TestDriver::GetInstance().CaptureCommanderPlanBeforePayment(
		*this,search,result,requestedVersion,age,tickets,searchSeed) : 0;
	if (!strikeTargets.empty() && !TryStartColdStoragePrecisionStrike(strikeTargets)) {
		if(diagnosticCapture) TestDriver::GetInstance().CaptureCommanderPlanAfterPayment(*this,diagnosticCapture,false);
		mColdStorage.decisionRemaining = 0;
		return; // 目标或钱包变动时重算整案，不提交失去技能掩护的后续采购。
	}
	auto& s = mColdStorage;
	const size_t paidCount = s.pending.size();
	s.searchCommittedCount = static_cast<int>(tickets.size());
	s.searchQueueEvaluated = revision.evaluated; s.searchQueueChanged = revision.changed;
	s.searchQueueBeforeScore = revision.beforeScore; s.searchQueueAfterScore = revision.afterScore;
	s.searchQueueBeforeBreach = revision.beforeBreach; s.searchQueueAfterBreach = revision.afterBreach;
	for (size_t i = 0; i < tickets.size(); ++i) {
		const auto paid = std::find_if(s.pending.begin(),s.pending.end(),[&](const auto& item) { return item.ticket == tickets[i]; });
		if (paid == s.pending.end()) continue; // 已经出生的旧事务不能被重新插回队列。
		const auto& body = search.current[search.committed[i].unit].body;
		if (IsSpawnRowCompatible(paid->type,body.row)) paid->row = body.row;
		paid->remaining = std::min(paid->remaining,std::max(0.0f,body.spawnAt-age));
	}
	result.expandedForecast |= requestedVersion == 1 && !search.committed.empty();
	s.commanderStrategy = "learned_search";
	s.commanderMode = informationTrial ? "information_trial"
		: result.regrouping ? "regroup" : result.actions.empty() ? (result.precisionTargetID > 0 ? "strike" : "observe") : s.unlockProbe ? "unlock" : "search";
	s.commanderBudget = search.budget; s.candidatesEvaluated = result.evaluated;
    s.searchRawWorldEvaluations=result.rawWorldEvaluations;s.searchRawWorldCacheHits=result.rawWorldCacheHits;
    s.searchRawWorldCacheEntries=result.rawWorldCacheEntries;s.searchRawWorldCacheBytes=result.rawWorldCacheBytes;
	s.lastBestScore = result.score; s.searchPreferenceScore = result.preferenceScore;
	s.searchRawPreferenceScore=result.rawPreferenceScore;
	s.searchUnitCandidates = result.candidates;
	s.searchOpponentAssets = result.opponentAssets; s.searchBaselineOpponentAssets = result.baselineOpponentAssets;
	s.searchOpponentWeight = search.opponentWeight; s.searchOpponentScore = result.opponentScore;
	s.searchAnticipateEconomy = search.anticipateEconomy;
	s.searchExchangeCards = static_cast<int>(search.exchanges.size());
	s.searchExchanges = result.construction.exchanges; s.searchOrders = result.construction.orders;
	s.searchExchangeSun = result.construction.exchangeSun; s.searchExchangeIce = result.construction.exchangeIce;
	s.searchOrderSun = result.construction.orderSun; s.searchOrderIce = result.construction.orderIce;
	s.searchPendingIce = result.construction.pendingIce;
	s.searchStateInputs = result.stateInputs; s.searchEffectiveWeights = result.effectiveWeights;
	s.searchCapitalInputs=result.capitalUtilityInputs;
	s.searchVersion = requestedVersion; s.searchLargestPlan = result.largestPlan;
	s.searchWidestComposition=result.widestComposition;
	s.searchAdaptive = search.stateModel != nullptr;
	s.searchExpandedForecast = result.expandedForecast;
	s.searchNetEconomy = search.netEconomy;
	s.searchAnticipateBuilding = ColdStoragePolicy::AnticipateBuilding();
	s.searchConstructionOptions = static_cast<int>(search.construction.size());
	s.searchPredictedPlantings = result.construction.planted;
	s.searchCobUpgrades=result.construction.cobUpgrades; s.searchConstructedCobShots=result.construction.constructedCobShots;
	s.searchCobTransferredAssets=result.construction.cobTransferredAssets;
	s.searchWorkerTrace = result.construction.workerTrace;
	s.searchCounterTrace = result.construction.counterTrace;
	s.searchFeatures = result.features; s.searchBaselineFeatures = result.baselineFeatures; ++s.searchSerial;
	s.searchElapsed = s.elapsed; s.searchRawProduction = result.rawProduction;
	s.searchCounterHoldSeconds = result.counterHoldSeconds;
	s.searchPlanternResponseGear = result.construction.planternResponseGear;
	s.searchFogCounters = result.construction.stationFogCounters;
    s.searchFerryTransfers=result.construction.ferryTransfers; s.searchFerryPassengers=result.construction.ferryPassengers;
	s.searchCounterSpaceReserved = result.construction.counterSpaceReserved;
	s.searchCounterShovels = result.construction.counterShovels;
	s.searchCounterShovelAssets = result.construction.counterShovelAssets;
	s.searchRowStrikeCount = static_cast<int>(search.rowStrikes.size());
	s.searchBurstOptions = static_cast<int>(std::count_if(search.options.begin(),search.options.end(),[](const auto& option) { return option.unit.burst.range > 0; }));
	s.searchAttackAuraCount = static_cast<int>(search.attackAuras.size());
	s.searchGrowingPlants = static_cast<int>(std::count_if(search.plants.begin(),search.plants.end(),[](const auto& plant) { return plant.growth.perShot > 0; }));
	s.searchMovementBoundsApplied = result.construction.movementBoundsApplied;
	s.searchGoldenAccelerationSteps=result.construction.goldenAccelerationSteps;
	s.searchGoldenDrumSteps=result.construction.goldenDrumSteps;
	s.searchGoldenResidualSteps=result.construction.goldenResidualSteps;
	s.searchGoldenMaxStacks=result.construction.goldenMaxStacks;
	s.searchInstantCrushTypes.clear();
	for (const auto& option : search.options) if (option.unit.instantVehicleCrush) {
		const auto type=static_cast<ZombieType>(option.type);
		if (std::find(s.searchInstantCrushTypes.begin(),s.searchInstantCrushTypes.end(),type)==s.searchInstantCrushTypes.end()) s.searchInstantCrushTypes.push_back(type);
	}
	s.searchCapitalRejected = result.capitalRejected;
	s.searchCapitalRiskAllowance=search.capitalRiskAllowance;
	s.searchRepairOptions = static_cast<int>(std::count_if(search.options.begin(),search.options.end(),[](const auto& o) { return o.unit.repair.interval > 0; }));
	s.searchRepairPlants = static_cast<int>(std::count_if(search.plants.begin(),search.plants.end(),[](const auto& p) { return p.repairMaximum > 0; }));
	s.searchArmorRepairs = result.construction.armorRepairs; s.searchPlantRepairs = result.construction.plantRepairs;
	s.searchArmorRepairIce = result.construction.armorRepairIce; s.searchPlantRepairIce = result.construction.plantRepairIce;
	s.searchAbilityIce = result.construction.abilityIceSpent;
	s.searchDrumOptions = static_cast<int>(std::count_if(search.options.begin(),search.options.end(),[](const auto& o) { return o.unit.drum.enabled; }));
	s.searchDeploymentSniperOptions = static_cast<int>(std::count_if(search.options.begin(),search.options.end(),[](const auto& o) { return o.unit.sniper.enabled; }));
	s.searchEngineerBlocks=result.construction.engineerBlocks; s.searchThunderStuns=result.construction.thunderStuns;
	s.searchEngineerReloadIce=result.construction.engineerReloadIce;
	s.searchDeploymentShots = result.construction.deploymentShots; s.searchDeploymentHits = result.construction.deploymentHits;
	s.searchClockOptions = static_cast<int>(std::count_if(search.options.begin(),search.options.end(),[](const auto& o){return o.unit.clock.present;}));
	s.searchClockAnchors = result.construction.clockAnchors; s.searchClockTargets = result.construction.clockTargets;
	s.searchClockRewinds = result.construction.clockRewinds; s.searchClockRevivals = result.construction.clockRevivals;
	s.searchClockRedirects = result.construction.clockRedirects;
	s.searchEliteReplacementOptions = static_cast<int>(std::count_if(search.construction.begin(),search.construction.end(),[](const auto& card) { return card.quotaGroup == 0; }));
	s.searchEliteRemainingUses = std::max(0,GetEliteScaredyShroomTotalPlantLimit()-GetEliteScaredyShroomsPlanted());
	s.searchAdaptationOptions = static_cast<int>(std::count_if(search.options.begin(),search.options.end(),[](const auto& o) { return o.unit.adaptiveHelmet > 0; }));
	s.searchRitualOptions = static_cast<int>(std::count_if(search.options.begin(),search.options.end(),[](const auto& o) { return o.unit.ritual.present; }));
	s.searchRitualReleases = result.construction.ritualReleases; s.searchRiftSummons = result.construction.riftSummons;
	s.searchRiftRedirects = result.construction.riftRedirects;
	s.searchDrumBeats = result.construction.drumBeats; s.searchDrumRecipients = result.construction.drumRecipients;
	s.searchAssaultTiming = result.assaultDiagnostics;
	s.assaultContinuationSelected=result.assaultContinuationSelected;
	s.searchPrecisionTargetID = result.precisionTargetID; s.searchPrecisionEvaluated = result.precisionEvaluated;
	s.searchPrecisionAdditionalTargetIDs=result.precisionAdditionalTargetIDs;
	s.searchPrecisionGain = result.precisionGain;
	s.searchForecastPrecisionTargetID=result.forecastPrecisionTargetID;
	s.searchForecastPrecisionAdditionalTargetIDs=result.forecastPrecisionAdditionalTargetIDs;
	s.searchForecastPrecisionIce=result.forecastPrecisionIce;
	s.searchForecastPrecisionAimStartSeconds=result.forecastPrecisionAimStartSeconds;
	s.searchBurstActivations = result.construction.burstActivations; s.searchAuraActivations = result.construction.auraActivations;
	s.searchFormationBaseScore = result.formationBaseScore; s.searchFormationScores = result.formationScores;
	s.searchFormationTested = result.formationTested; s.searchFormationRejected = result.formationRejected;
	s.searchFormationChosenRow = result.formationChosenRow;
	s.searchRouteEvaluated = result.routeEvaluated; s.searchCombinationEvaluated = result.combinationEvaluated;
	s.searchCohortEvaluated=result.cohortEvaluated;
	s.searchUnevenMixEvaluated=result.unevenMixEvaluated; s.searchDuplicatesSkipped=result.duplicatesSkipped;
	s.searchPaidCounterCasts=result.construction.paidCounterCasts;
	s.searchPaidDefensesRetained=result.construction.paidDefensesRetained;
    s.searchVisibleCounterResponse=result.construction.visibleCounterResponse;
	s.searchReinforcementEvaluated=result.reinforcementEvaluated;
	s.searchRefinementEvaluated=result.refinementEvaluated;
	s.searchIncomeEvaluated=result.incomeEvaluated; s.searchPruningEvaluated=result.pruningEvaluated;
	s.searchAssaultEvaluated=result.assaultEvaluated; s.searchProposalEvaluated=result.proposalEvaluated;
	s.searchExperiencedEvaluated=result.experiencedEvaluated; s.searchExperiencedSelected=result.experiencedSelected;
	s.searchExperiencedAshEvaluated=result.experiencedAshEvaluated; s.searchExperiencedAshSelected=result.experiencedAshSelected;
	s.searchCombinationBaseScore = result.combinationBaseScore; s.searchCombinationBestScore = result.combinationBestScore;
	s.searchCombinationBaseBreach = result.combinationBaseBreach; s.searchCombinationBestBreach = result.combinationBestBreach;
	s.searchCombinationBaseBreachSeconds = result.combinationBaseBreachSeconds;
	s.searchCombinationBestBreachSeconds = result.combinationBestBreachSeconds;
	s.searchProductionInputs = result.productionInputs;
	s.formationBlastLoss = result.blastLoss;
	s.predictedProduction = result.features[4]; s.predictedKillIncome = result.features[0];
	for (const auto& action : result.actions) {
		const auto& option = search.options[action.option];
		if(option.device>=0) { TryChangeStationControl(option.device,option.setting,false); continue; }
		if (QueueColdStorageZombie(static_cast<ZombieType>(option.type), option.row, action.delay)) {
			s.commanderFocusRow = option.row;
			if (option.unit.body.economic) ++s.economicFollowups;
		}
	}
	s.commanderSpent = beforeSkill - s.enemyIce; s.commanderReserve = s.enemyIce;
	s.attackDeferred = true; // 队列兑现期间也定期观察；灰烬、前排损失与新收入都会进入下一次快照。
	if (s.pending.size() > paidCount) {

		mCurrentWave = ++s.decisions;
		if(IsWeatherStation()) mMistFuelAssignedThisWave=0;
        s.dispatchQuietSeconds = 0;
		for (size_t i = paidCount; i < s.pending.size(); ++i) s.pending[i].wave = s.decisions;
		if(informationTrial) {
			const bool paidWhole=s.commanderSpent==jointCost && static_cast<int>(s.pending.size()-paidCount)==newTroops;
			const auto recorded=paidWhole ? s.boundedTrials.Commit(result.trialDiagnostics.signature,s.decisions,jointCost,s.elapsed)
				: ColdStorageTrials::Reason::InvalidInput;
			if(recorded!=ColdStorageTrials::Reason::Allowed) {
				// 付款已完成时不能删兵/返冰伪装未发生；异常只关闭后续试探并完整留痕。
				s.boundedTrials.Disable(); ++s.trialBookkeepingFailures;
				s.trialCommitReason="paid_history_failed";
			} else {
				s.stallProbeRounds=std::min(kMaxIce,s.stallProbeRounds+1);
				s.stallProbeSpent=std::min(kMaxIce,s.stallProbeSpent+jointCost);
				s.trialCommitReason="paid";
			}
			// 仅诊断记录本次真实付款前后的完整账本；不以搜索额度代替主线程复验值。
			TestDriver::GetInstance().RecordCommanderCombatEvent(*this,[&] { return nlohmann::json{
				{"event","information_trial_paid"},{"signature",result.trialDiagnostics.signature},
				{"wave",s.decisions},{"bill",jointCost},{"actualPaid",s.commanderSpent},
				{"walletBefore",beforeSkill},{"walletAfter",s.enemyIce},
				{"reserve",ColdStorageState::RecoveryReserveIce},{"currentRisk",currentRisk},
				{"outstandingPaidCapital",outstandingCapital},{"riskCap",s.trialCommitRiskCap},
				{"fallbackMode",result.fallbackMode},{"bookkeeping",ColdStorageTrials::ReasonName(recorded)}}; });
		}
		ShowPaidWavePrompt(mPresentation, s.commanderSpent);
	}
	if(mColdStoragePlanner) {
		const int purchased=static_cast<int>(s.pending.size()-paidCount);
		// 在线后台决策累计有效等待；纯同步数值/训练夹具不暗中启动异步终局复查。
		const bool waiting=s.commanderSpent==0 && result.actions.empty() && result.precisionTargetID<=0
			&& result.followupPolicy.actions.empty() && result.forecastPrecisionTargetID<=0 && !HasColdStorageTroopActivity();
		s.stallWaitDecisions=waiting ? std::min(kStallWaitDecisions,s.stallWaitDecisions+1) : 0;
		// 截止只算完等待时没有审查增援，保留脏事件供下一轮重试；明确非法则已完成拒绝。
		// 条件门槛未满足时本次没有后队可评；正常完整新快照已检查该事件，不重复占用唤醒。
		if(result.assaultDiagnostics.continuationEvaluated>0 || result.assaultDiagnostics.continuationUnavailable>0
			|| (search.assaultIntentRevision>0 && search.assaultContinuation.empty() && result.evaluated>0))
			mColdStoragePlanner->CompleteAssaultReview(search.assaultIntentRevision,purchased>0);
		if(search.assaultIntentRevision>0 && purchased>0) {
			++s.assaultFollowupPurchases; s.assaultFollowupTroops+=purchased;
		}
		// 条件案只在当前整车真实付款成功后立锚；完全评过且胜出的零付款等待可另立一次时间锚。
		// 预测未来付款诊断不是提交凭据，不预扣后队费用或保留名额，重复等待不能续期。
		const bool currentCartPaid=jointCost>0 && s.commanderSpent==jointCost && purchased==newTroops;
		bool armed=false;
		if(result.phasedPlanning.selected && (currentCartPaid || (jointCost==0 && result.phasedPlanning.waitSelected)))
			armed=mColdStoragePlanner->RememberConditionalAssault(s.elapsed,ObserveColdStorageAssault(),search,result,currentCartPaid);
		const bool shortLead=std::all_of(result.actions.begin(),result.actions.end(),[](const auto& a){return a.delay<=3;});
		if(!result.phasedPlanning.selected && ((purchased>0 && purchased<=8 && shortLead) || (!strikeTargets.empty() && purchased<=8))) {
			mColdStoragePlanner->RememberAssault(s.elapsed,ObserveColdStorageAssault(),result.assaultProposals);
			armed=mColdStoragePlanner->AssaultIntent().Active();
		}
		if(armed) ++s.assaultIntentsArmed;
	}
	if(diagnosticCapture) TestDriver::GetInstance().CaptureCommanderPlanAfterPayment(*this,diagnosticCapture,true);
}

ColdStorageSearch::AssaultObservation Board::ObserveColdStorageAssault() const
{
	ColdStorageSearch::AssaultObservation observation;
	observation.signature=1469598103934665603ULL;
	const auto mix=[&](std::uint64_t value){observation.signature=(observation.signature^value)*1099511628211ULL;};
	auto plantIDs=mEntityRegistry.GetAllPlantIDs();
	std::sort(plantIDs.begin(),plantIDs.end());
	for(int id:plantIDs) {
		const auto* cannon=dynamic_cast<const CobCannon*>(mEntityRegistry.GetPlant(id));
		if(!cannon || !cannon->IsActive()) continue;
		++observation.activeSources; observation.readySources+=cannon->IsReady();
		mix(static_cast<std::uint64_t>(id)); mix(static_cast<unsigned>(cannon->GetPhase()));
		mix(cannon->HasLaunchedCurrentShot());
		observation.committedShots+=cannon->GetPhase()==CobCannon::Phase::FIRING && !cannon->HasLaunchedCurrentShot();
	}
	auto bulletIDs=mEntityRegistry.GetAllBulletIDs();
	std::sort(bulletIDs.begin(),bulletIDs.end());
	for(int id:bulletIDs) {
		const auto* bullet=mEntityRegistry.GetBullet(id);
		if(!bullet || !bullet->IsActive() || !bullet->IsCobCannonMotion()) continue;
		// 弹丸与炮体分别拥有身份；来源被精准清除后，这颗弹仍然是危险。
		mix(0xC0B00000ULL+static_cast<std::uint64_t>(id)); ++observation.committedShots;
		observation.latestLaunchedCobID=std::max(observation.latestLaunchedCobID,id);
	}
	mix(static_cast<std::uint64_t>(mColdStorage.strikeTargetID)+1);
	for(int id:mColdStorage.strikeAdditionalTargetIDs) mix(static_cast<std::uint64_t>(id));
	return observation;
}

std::uint64_t Board::ColdStoragePlanningStamp() const
{
	std::uint64_t stamp = 1469598103934665603ULL;
	const auto mix = [&](std::uint64_t value) { stamp = (stamp ^ value)*1099511628211ULL; };
	mix(mColdStorageResponse.Revision());
	// 跨过增援开放边沿后重采候选，不把未开放时的等待方案当成当前完整兵池结论。
	mix(IsColdStorageZombieUnlocked(ZombieType::ZOMBIE_CATAPULT));
	// 即使瞬发植物在领取前已消失，创建序号也留下痕迹。
	mix(mEntityRegistry.GetNextPlantID());
	// 玉米炮 READY 的能力余时含前摇/飞行而大于零，不能用“<=0”辨认开火边沿。
	mix(ObserveColdStorageAssault().signature);
	// 全场费用规则或已承诺的清除目标改变时，后台旧局面不能继续提交。
	mix(mWeatherStation.revision);
    if(IsWeatherStation()) {
        // 放电锁定及黑障切换会改变信息和受伤集合，旧环境方案不能跨此边沿提交。
        mix(static_cast<unsigned>(mNightRoofChargeCycle.Phase()));
        mix(static_cast<std::uint64_t>(mNightRoofHijackerID));
        mix(static_cast<std::uint64_t>(mNightRoofChargeGuideID));
        mix(IsWeatherPanelInterferenceActive());
    }
	mix(mColdStorage.discountRemaining > 0);
	mix(mColdStorage.interferenceRemaining > 0);
	mix(mColdStorage.interferenceCooldownRemaining <= 0);
	mix(mColdStorage.playerIce >= ColdStorageSkillRules::InterferenceIceCost);
	mix(mColdStorage.strikeCooldownRemaining <= 0);
	for (const auto& rift : mPendingAuroraRifts) mix(rift.transactionID);
	mix(static_cast<std::uint64_t>(mColdStorage.strikeTargetID) + 1ULL);
	mix(mColdStorage.strikeAdditionalTargetIDs.size());
	for(int identity:mColdStorage.strikeAdditionalTargetIDs) mix(static_cast<std::uint64_t>(identity)+1ULL);
	for (int id : mEntityRegistry.GetAllPlantIDs()) {
		const Plant* plant = mEntityRegistry.GetPlant(id);
		if (!plant || !plant->IsActive()) continue;
		mix(id); mix(plant->mRow); mix(plant->mColumn); mix(static_cast<unsigned>(plant->GetPlacementType())); mix(plant->GetSleepState());
		mix(plant->GetSimulationAbilityCooldownRemaining() <= 0);
		if (const auto* lamp = dynamic_cast<const Plantern*>(plant)) { mix(static_cast<unsigned>(lamp->GetGear())); mix(lamp->HasUsableLight()); }
		if (const auto* lotus = dynamic_cast<const DawnLotus*>(plant)) mix(lotus->IsReadyToActivate());
        if(const auto* magnet=dynamic_cast<const MagnetShroom*>(plant)) mix(magnet->GetRechargeTimeRemaining()<=0);
        if(const auto* blover=dynamic_cast<const Blover*>(plant)) {mix(blover->HasTriggeredBlow());mix(static_cast<unsigned>(blover->GetBlowDirection()));}
		if (const auto* nut = dynamic_cast<const IceStorageNut*>(plant)) { mix(nut->IsDamageImmune()); mix(nut->IsReadyToActivate()); mix(nut->IsAutomatic()); mix(nut->IsIceSealed()); }
		if (const auto* pineapple = dynamic_cast<const ColdPineapple*>(plant)) {
			mix(pineapple->GetActiveRemaining() > 0); mix(pineapple->IsReadyToActivate()); mix(pineapple->IsAutomatic());
		}
	}
	for (int id : mEntityRegistry.GetAllZombieIDs()) {
		const Zombie* zombie = mEntityRegistry.GetZombie(id);
		if (zombie && zombie->IsActive() && !zombie->IsDying()) {
			// 新能力只记录事务阶段边沿，不按每帧余时变化丢弃仍可用的完整候选。
            if(const auto* jack=dynamic_cast<const JackInTheBoxZombie*>(zombie)) {
                mix(id); mix(static_cast<unsigned>(jack->GetPhase()));
                if(const auto* elite=dynamic_cast<const EliteJackInTheBoxZombie*>(jack)) mix(elite->IsBoxInFlight());
            }
            if(const auto* healer=dynamic_cast<const HealerZombie*>(zombie)) {
                mix(id);mix(static_cast<unsigned>(healer->GetTreatmentState()));mix(static_cast<std::uint64_t>(healer->GetFocusedTargetID()));
            }
            if(const auto* balloon=dynamic_cast<const BalloonZombie*>(zombie)) {mix(id);mix(static_cast<unsigned>(balloon->GetPhase()));}
            if (const auto* adaptive = dynamic_cast<const AdaptiveHelmetZombie*>(zombie)) {
                mix(id); mix(static_cast<unsigned>(adaptive->GetAdaptedOrigin().kind)); mix(static_cast<unsigned>(adaptive->GetAdaptedOrigin().lineage));
			}
			if (const auto* priest = dynamic_cast<const AuroraPriestZombie*>(zombie)) {
				mix(id); mix(static_cast<unsigned>(priest->GetRitualPhase())); mix(priest->GetRitualReleaseCount()); mix(priest->IsOverloaded());
			}
		}
		const auto* guard = dynamic_cast<const ColdChainGuardZombie*>(zombie);
		if (guard && guard->IsActive() && !guard->IsDying()) { mix(id); mix(guard->HasIceShield()); }
		const auto* boiler = dynamic_cast<const BoilerZombie*>(mEntityRegistry.GetZombie(id));
		if (boiler && boiler->IsActive() && !boiler->IsDying()) { mix(id); mix(static_cast<unsigned>(boiler->GetBoilerPhase())); }
	}
	for (int id : mEntityRegistry.GetAllMowerIDs()) {
		const Mower* mower = mEntityRegistry.GetMower(id);
		if (mower && mower->IsActive()) { mix(id); mix(static_cast<unsigned>(mower->mState)); }
	}
	return stamp;
}

/** 尚未派兵的空场才做最终能力复查；出场后由持续无击杀时限判负，保留实时出兵机会。 */
bool Board::CanReviewColdStorageStall() const
{
	const auto& s=mColdStorage;
	if(GameAPP::mDevSpawnPaused || !GameAPP::GetInstance().mEnableMonteCarloAI || !ColdStoragePolicy::Get()
		// 不限时复查会独占规划器数十秒；已启动久守时钟时不能用它阻塞最后的攻势。
		|| s.deployments>0
		|| s.stallSurrendered || s.elapsed<kExhaustionGraceSeconds || s.emptyWaitSeconds<kStallProbeSeconds
		|| s.plantKillIdleSeconds<kExhaustionIdleSeconds || s.stallWaitDecisions<kStallWaitDecisions
		|| HasColdStorageTroopActivity() || s.strikeTargetID>=0 || s.strikeCooldownRemaining>0 || s.assaultIntentActive) return false;
	// 后续兵种尚未开放时继续沿原探路规则推进，不把当前弱兵池判成最终败局。
	if(ColdStoragePolicy::AllUnits()) return true;
	return std::none_of(mSpawnZombieList.begin(),mSpawnZombieList.end(),[&](ZombieType type) {
		if(IsColdStorageZombieUnlocked(type)) return false;
		for(int row=0;row<mRows;++row) if(IsSpawnRowCompatible(type,row)) return true;
		return false;
	});
}

std::uint64_t Board::ColdStorageStallStamp() const
{
	std::uint64_t stamp=ColdStoragePlanningStamp();
	const auto mix=[&](std::uint64_t value){stamp=(stamp^value)*1099511628211ULL;};
	mix(mColdStorage.spent); mix(mColdStorage.decisions); mix(mColdStorage.workerIncome); mix(mColdStorage.killIncome);
	mix(static_cast<unsigned>(mRainIntensity)); mix(static_cast<unsigned>(GetFogWeatherIntensity()));
	mix(static_cast<unsigned>(mTyphoonStrength)); mix(static_cast<unsigned>(mWindDirection));
	mix(static_cast<unsigned>(mWinterClimate.Phase())); mix(static_cast<unsigned>(mPolarNightPhase));
	for(int id:mEntityRegistry.GetAllPlantIDs()) {
		const auto* plant=mEntityRegistry.GetPlant(id);
		if(plant && plant->IsActive()) {mix(id); mix(plant->mPlantHealth); mix(plant->mPlantMaxHealth);}
	}
	return stamp;
}

/** 先领取只读最终复查；旧购物车重新采样评估，普通付款仍保留原来的三秒时效门禁。 */
void Board::PollColdStoragePlan()
{
	if (!mColdStoragePlanner || !mColdStoragePlanner->Busy()) return;
	if (!IsColdStorage() || mBoardState != BoardState::GAME || mTrophySpawned) {
		mColdStoragePlanner->Cancel();
		mColdStorage.planning = false;
		mColdStorage.stallReviewRunning=false;
		return;
	}
	PROFILE_SCOPE("Commander.PollMain");
	PlanningTimer timer{mColdStorage.planningMainMaxMs};
	auto work = mColdStoragePlanner->TakeReady();
	if (!work) return;
	auto& s = mColdStorage;
	s.planning = false;
	s.planningWorkerMs = work->milliseconds;
	s.planningWorkerThreads = work->workerThreads;
	s.planningParallelPlans = work->parallelPlans;
    s.planningBudgetMs=work->budgetMilliseconds;
    s.planningTimeLimited=work->result.timeLimited;
	if(work->snapshot.stallReview) {
		s.stallReviewRunning=false;
		const bool complete=!work->failed && !work->result.timeLimited && work->result.evaluated>1;
		const bool actionable=!work->result.actions.empty() || work->result.precisionTargetID>0
			|| !work->result.followupPolicy.actions.empty() || work->result.forecastPrecisionTargetID>0;
		if(complete) {
			++s.stallReviewsCompleted;
			if(actionable) {
				// 搜索可能花数十秒，旧结果不能直接付款；只携带身份进入下一轮当前局面复核。
				mColdStoragePlanner->RememberStallPlan(work->snapshot,work->result);
			} else if(CanReviewColdStorageStall() && work->snapshot.allowWait
				&& ColdStorageStallStamp()==mColdStorageStallStamp
				&& mSun>=work->snapshot.playerSun && s.playerIce>=work->snapshot.playerIce) {
				// 以启动复查时的库存作最终机会，期间被动补给不能无限续期；不删除或回写钱包。
				s.stallSurrendered=true;
			} else ++s.stallReviewsDiscarded;
		} else ++s.stallReviewsDiscarded;
		s.stallWaitDecisions=0; s.decisionRemaining=0;
		return;
	}
	const float age = s.elapsed-mColdStoragePlanningAt;
	using Discard = ColdStorageSearch::PlanDiscardReason;
	int discardMask = 0;
	const auto reject = [&](Discard reason) { discardMask |= 1 << static_cast<int>(reason); };
	// 分别记录原有门禁的失效原因，保留多原因并发；记录不能放宽已失效的耦合计划。
	if (work->failed) reject(Discard::Failed);
	if (!(age >= 0 && age <= kPlanningMaxAge)) reject(Discard::Age);
	if (!GameAPP::GetInstance().mEnableMonteCarloAI || !ColdStoragePolicy::Get()) reject(Discard::Policy);
	if (s.enemyIce < work->snapshot.budget) reject(Discard::Budget);
	if (ColdStoragePlanningStamp() != mColdStoragePlanningStamp) reject(Discard::WorldChanged);
	// 改过路线的在途友军若已经按旧路线出生，整案重采；不把旧承诺的收益借给新计划。
	for (auto ticket : mColdStoragePlanningTickets)
		if (std::none_of(s.pending.begin(),s.pending.end(),[&](const auto& paid) { return paid.ticket == ticket; })) reject(Discard::PaidArrival);
	float before = 0, now = 0;
	for (const auto& unit : work->snapshot.current) if (unit.id > 0) {
		before += unit.body.health;
		const Zombie* entity = mEntityRegistry.GetZombie(unit.id);
		if (entity && entity->IsActive() && !entity->IsDying() && !entity->IsMindControlled())
			now += std::min(unit.body.health,static_cast<float>(entity->mBodyHealth+entity->mHelmHealth+entity->mShieldHealth));
	}
	if (now < before*kPlanningSurvivingFraction) reject(Discard::EscortLoss);
	s.planningLastAgeMs = age*1000; s.planningLastDiscardMask = discardMask;
	if(s.emptyWaitSeconds>=kStallProbeSeconds && GetColdStorageHostileCount()==0 && s.pending.empty())
		CaptureColdStorageStall(work->snapshot,work->result,work->seed);
	if (discardMask != 0) {
		for (size_t i=0; i<s.planningDiscardReasons.size(); ++i)
			if (discardMask & (1 << i)) ++s.planningDiscardReasons[i];
		++s.planningDiscarded;
		s.decisionRemaining = 0; // 下一个正常更新用新局面重算，不扣冰，也不提前结束战斗。
		return;
	}
    const auto previousSerial=s.searchSerial;
	ApplyColdStoragePlan(work->snapshot,work->result,work->revision,mColdStoragePlanningVersion,age,mColdStoragePlanningTickets,work->seed);
    // 付款前失效没有采纳新案；保留立即重算，不能被下面常规复查间隔覆盖。
    if(s.searchSerial==previousSerial) {++s.planningDiscarded;s.decisionRemaining=0;return;}
	++s.planningApplied;
	s.decisionRemaining = kStagingRecheck;
}

/** 推进经营、订单与正式付费出兵；无尽破产清场结算下一轮，冒险生成奖杯。 */
void Board::UpdateColdStorage(float dt)
{
	if ((!GameAPP::GetInstance().mEnableMonteCarloAI || !ColdStoragePolicy::Get())
		&& (mColdStorageResponseLastTime >= 0 || !mColdStorageResponse.LastObservation().targets.empty()))
		ResetColdStorageResponse();
	if (!IsColdStorage() || mBoardState != BoardState::GAME || mTrophySpawned || DeltaTime::IsPaused() || dt <= 0) return;
	auto& s = mColdStorage;
	s.battleStarted = true;
	s.elapsed += dt;
	// 实际出场计数会随局保存；首次付费僵尸生成后才起表，排队/开局等待不计入，清场后不停表。
	if(!GameAPP::mDevSpawnPaused && s.deployments>0) {
		const float surrenderSeconds=ColdStorageDefenseRules::SurrenderSeconds(s.decisions);
		s.troopNoKillSeconds=std::min(surrenderSeconds,s.troopNoKillSeconds+dt);
		// 先于技能、补给及新出场结算；最后时限不因库存、狙击或未清场而续期。
		if(s.troopNoKillSeconds>=surrenderSeconds) {ConcedeColdStorageDefense();return;}
	}
	UpdateColdStorageSkills(dt);
	UpdateColdStorageResponse();
	s.incomeIdleSeconds = std::min(kExhaustionIdleSeconds, s.incomeIdleSeconds + dt);
	s.plantKillIdleSeconds = std::min(kExhaustionIdleSeconds, s.plantKillIdleSeconds + dt);
	while (!s.incomeWindow.empty() && s.incomeWindow.front().at < s.elapsed - kExhaustionIdleSeconds)
		s.incomeWindow.pop_front();
	s.assaultCooldown = std::max(0.0f, s.assaultCooldown - dt);
	s.dispatchQuietSeconds = std::min(kMaxObserveSeconds + 1.0f, s.dispatchQuietSeconds + dt);
	const bool empty=!HasColdStorageTroopActivity();
	if(!empty) {s.stallWaitDecisions=0; s.stallSurrendered=false;}
	if(GameAPP::mDevSpawnPaused || !GameAPP::GetInstance().mEnableMonteCarloAI || !ColdStoragePolicy::Get())
		s.stallWaitDecisions=0;
	if(s.stallSurrendered && (GameAPP::mDevSpawnPaused || !GameAPP::GetInstance().mEnableMonteCarloAI
		|| !ColdStoragePolicy::Get() || ColdStorageStallStamp()!=mColdStorageStallStamp)) s.stallSurrendered=false;
	if(!GameAPP::mDevSpawnPaused) s.emptyWaitSeconds=empty ? std::min(kStallProbeSeconds,s.emptyWaitSeconds+dt) : 0;
	// 回本、清场或观察超期释放试验窗口，避免存活但无效的兵力永久堵住新试探。
	// 成本、失败签名与历次付费波身份保留，普通增援不能冒充试验自身盈利。
	s.boundedTrials.Settle(!empty,s.elapsed);

	if (s.orderIce > 0) {
		s.orderRemaining = std::max(0.0f, s.orderRemaining - dt);
		if (s.orderRemaining <= 0) { s.playerIce = std::min(kMaxIce, s.playerIce + s.orderIce); s.orderIce = 0; }
	}
	// 清场先于本步补给：最后一只死后已破产就结束，不用新补给复活已结束的战争。
	if (IsColdStorageCleared()) {
		if (mIsSurvival) OnSurvivalRoundClear();
		else CreateTrophy(GetCellCenterPosition(2, 4));
		return;
	}
	s.supplyRemaining -= dt;
	while (s.supplyRemaining <= 0) {
		s.supplyRemaining += kSupplySeconds;
		const int amount = std::min(kSupplyIce, kMaxIce - s.enemyIce);
		s.enemyIce += amount;
		s.supplied = std::min(kMaxIce, s.supplied + amount);
	}
	if (GameAPP::mDevSpawnPaused) {
		// 主动暂停刷怪同样要在诊断里可见；只采样并保存，不绕过开关付款或恢复出兵。
		if(!UsesRandomColdStorageSpawns() && empty && s.plantKillIdleSeconds>=kStallProbeSeconds && !s.stallDiagnosticSaved) {
			ColdStorageSearch::Probe probe; PlanColdStorageAttack(false,&probe);
			CaptureColdStorageStall(probe.snapshot,ColdStorageSearch::Result{},probe.seed);
		}
		return;
	}
	for (auto it = s.pending.begin(); it != s.pending.end();) {
		it->remaining -= dt;
		if (it->remaining > 0) { ++it; continue; }
		PROFILE_SCOPE("Commander.Spawn");
		Zombie* z = CreateResolvedWaveZombie(it->type, it->row, static_cast<float>(SCENE_WIDTH) + 40.0f);
		if (!z) { it->remaining = 1.0f; ++it; continue; }
		// 付费队列绕过普通 CreateOrQueueWaveZombie，也须执行正式波次的雾火分配；通用召唤仍不携带。
		AssignMistFuelReward(z);
		s.refundableCosts.emplace(z->mZombieID, it->cost);
		z->mSpawnWave = it->wave;
		if(GameAPP::mAutoTestMode && TestDriver::GetInstance().CommanderCombatTrace())
			TestDriver::GetInstance().RecordCommanderCombatEvent(*this,[&] { return nlohmann::json{{"event","paid_birth"},
				{"ticket",it->ticket},{"wave",it->wave},{"type",static_cast<int>(it->type)},
				{"zombieID",z->mZombieID},{"row",z->mRow},{"x",z->GetPosition().x},{"y",z->GetPosition().y},{"cost",it->cost}}; });
		++s.deployments;
		++s.deploymentTypes[it->type];
		it = s.pending.erase(it);
		UpdateZombieMetrics();
	}
	// 随机模式只共用上方真实经济与已付事务，不能进入观察、后台搜索或战术复查。
	if (UsesRandomColdStorageSpawns()) {
		UpdateRandomStationControl(dt);
		s.decisionRemaining -= dt;
		if (s.decisionRemaining <= 0 && s.pending.empty()) {
			PlanRandomColdStorageAttack();
			s.decisionRemaining = DecisionInterval(s.elapsed);
		}
		return;
	}
	const auto assault=ObserveColdStorageAssault();
	s.assaultObservationSignature=assault.signature; s.assaultReadyCannons=assault.readySources;
	s.assaultActiveCannons=assault.activeSources; s.assaultCommittedShots=assault.committedShots;
	if(mColdStoragePlanner) {
		if(mColdStoragePlanner->AssaultIntent().Active()
			&& (!GameAPP::GetInstance().mEnableMonteCarloAI || !ColdStoragePolicy::Get())) mColdStoragePlanner->ClearAssault();
		const auto previous=mColdStoragePlanner->AssaultIntent().Revision();
		const bool replan=mColdStoragePlanner->ObserveAssault(s.elapsed,assault);
		s.assaultIntentActive=mColdStoragePlanner->AssaultIntent().Active();
		s.assaultIntentRevision=mColdStoragePlanner->AssaultIntent().Revision();
		if(replan) {
			if(s.assaultIntentRevision!=previous) ++s.assaultEventReplans;
			s.decisionRemaining=0;
		}
	}
	PollColdStoragePlan();
	if(s.stallSurrendered) return;
	s.decisionRemaining -= dt;
	// 学习分支将已付队列作为未来友军重新推演；旧 AI 仍等队列兑现，避免漏算其承诺。
	if (!s.planning && s.decisionRemaining <= 0 && (s.pending.empty()
		|| (GameAPP::GetInstance().mEnableMonteCarloAI && ColdStoragePolicy::Get()))) {
		PlanColdStorageAttack(!GameAPP::mAutoTestMode || TestDriver::GetInstance().BackgroundCommander());
		s.decisionRemaining = s.attackDeferred ? kStagingRecheck : DecisionInterval(s.elapsed, s.commanderStrategy == "short_game");
	}
}

nlohmann::json Board::SaveColdStorage() const
{
	const auto& s = mColdStorage;
	nlohmann::json j{{"randomSpawns",s.randomSpawns},{"randomWeatherRemaining",s.randomWeatherRemaining},
		{"openingBonusMask",s.openingBonusMask},{"openingBonusSelectionComplete",s.openingBonusSelectionComplete},
		{"playerIce",s.playerIce},{"enemyIce",s.enemyIce},{"initialEnemyIce",s.initialEnemyIce},
		{"difficulty",s.difficulty},{"orderIce",s.orderIce},{"orderRemaining",s.orderRemaining},
		{"supplyRemaining",s.supplyRemaining},{"decisionRemaining",s.decisionRemaining},{"elapsed",s.elapsed},
		{"interferenceRemaining",s.interferenceRemaining},{"interferenceCooldownRemaining",s.interferenceCooldownRemaining},
		{"discountRemaining",s.discountRemaining},{"strikeCooldownRemaining",s.strikeCooldownRemaining},
		{"strikeTargetID",s.strikeTargetID},{"strikeAdditionalTargetIDs",s.strikeAdditionalTargetIDs},{"strikeAimRemaining",s.strikeAimRemaining},
		{"incomeIdleSeconds",s.incomeIdleSeconds},
		{"plantKillIdleSeconds",s.plantKillIdleSeconds},{"emptyWaitSeconds",s.emptyWaitSeconds},
		{"troopNoKillSeconds",s.troopNoKillSeconds},
		{"stallProbeRounds",s.stallProbeRounds},{"stallProbeSpent",s.stallProbeSpent},
		{"boundedTrials",ColdStorageTrials::Encode(s.boundedTrials)},
		{"stallStartWorkerIncome",s.stallStartWorkerIncome},{"stallStartKillIncome",s.stallStartKillIncome},
		{"troopPlantKills",s.troopPlantKills},{"stallStartTroopPlantKills",s.stallStartTroopPlantKills},
		{"workerIncome",s.workerIncome},{"playerProductionIncome",s.playerProductionIncome},
		{"spent",s.spent},{"supplied",s.supplied},{"killIncome",s.killIncome},{"playerKillIncome",s.playerKillIncome},{"deployments",s.deployments},
		{"decisions",s.decisions},{"lastAttackRow",s.lastAttackRow},{"battleStarted",s.battleStarted},
		{"habits",s.habits},{"assaultCooldown",s.assaultCooldown},{"dispatchQuietSeconds",s.dispatchQuietSeconds},
		{"pending",nlohmann::json::array()}};
	for (const auto& p : s.pending) j["pending"].push_back({{"type",static_cast<int>(p.type)},
		{"row",p.row},{"cost",p.cost},{"remaining",p.remaining},{"wave",p.wave}});
	j["refundableCosts"] = nlohmann::json::array();
	for (const auto& [id, cost] : s.refundableCosts)
		j["refundableCosts"].push_back({{"id",id},{"cost",cost}});
	j["incomeWindow"] = nlohmann::json::array();
	long long production = 0, spent = 0;
	for (const auto& flow : s.incomeWindow) if (flow.at >= s.elapsed - kExhaustionIdleSeconds) {
		j["incomeWindow"].push_back({{"at",flow.at},{"production",flow.production},{"spent",flow.spent}});
		production += flow.production; spent += flow.spent;
	}
	j["incomeWindowProduction"] = production; j["incomeWindowSpent"] = spent;
	return j;
}

void Board::LoadColdStorage(const nlohmann::json& j)
{
	ResetColdStorageResponse();
	if (!IsColdStorage()) return;
	mColdStorage.spawnModeChosen = true; // 旧档也继续指挥官模式，不在续玩时重新询问。
	// 整个经营对象缺失时也不能退回新局的空风险历史；保留原加载行为，只关闭新的信息试探。
	if (!j.is_object() || j.empty()) {mColdStorage.boundedTrials.Disable();return;}
	mColdStoragePlanner.reset();
	mColdStorage.planning = false;
	mColdStorage.stallReviewRunning=false; mColdStorage.stallSurrendered=false; mColdStorage.stallWaitDecisions=0;
	mColdStorage.defenseSurrendered=false;
	mColdStorage.stallReviewsStarted=mColdStorage.stallReviewsCompleted=mColdStorage.stallReviewsDiscarded=0;
	mColdStorage.assaultIntentActive=false; mColdStorage.assaultContinuationSelected=false;
	mColdStorage.assaultObservationSignature=0; mColdStorage.assaultIntentRevision=0;
	mColdStorage.assaultReadyCannons=0; mColdStorage.assaultActiveCannons=0; mColdStorage.assaultCommittedShots=0;
	mColdStorage.assaultIntentsArmed=0; mColdStorage.assaultEventReplans=0;
	mColdStorage.assaultFollowupPurchases=0; mColdStorage.assaultFollowupTroops=0;
	auto integer = [&](const char* key, int fallback, int low, int high) {
		return std::clamp(j.value(key, fallback), low, high);
	};
	auto seconds = [&](const char* key, float fallback, float high) {
		const float value = j.value(key, fallback);
		return std::isfinite(value) ? std::clamp(value, 0.0f, high) : fallback;
	};
	auto& s = mColdStorage;
	// 旧档沿用无增益与原钱包；新档未选择时才重新打开战前窗口。
	s.openingBonusMask = SupportsColdStorageOpeningBonus() ? integer("openingBonusMask", 0, 0, 7) : 0;
	s.openingBonusSelectionComplete = !SupportsColdStorageOpeningBonus() || j.value("openingBonusSelectionComplete", true);
	// 新局只允许两项；损坏位图不制造三重增益。旧档已完成的单选仍保留，不重新领取。
	if (GetColdStorageOpeningBonusSelectionCount() > 2) s.openingBonusMask = 0;
	if (mBoardState != BoardState::CHOOSE_CARD && !s.openingBonusSelectionComplete) {
		s.openingBonusMask = 0;
		s.openingBonusSelectionComplete = true;
	}
	s.playerIce = integer("playerIce", 200, 0, kMaxIce);
	s.enemyIce = integer("enemyIce", s.enemyIce, 0, kMaxIce);
	s.initialEnemyIce = integer("initialEnemyIce", s.initialEnemyIce, 1, kMaxIce);
	s.difficulty = integer("difficulty", 1, 1, 4);
	s.orderIce = integer("orderIce", 0, 0, 100);
	s.orderRemaining = seconds("orderRemaining", 0, 10);
	s.supplyRemaining = seconds("supplyRemaining", 30, 30);
	s.decisionRemaining = seconds("decisionRemaining", 12, kOpeningPreparationSeconds);
	s.randomSpawns = SupportsColdStorageSpawnChoice() && j.value("randomSpawns", false);
	s.randomWeatherRemaining = seconds("randomWeatherRemaining", kRandomWeatherInterval, kRandomWeatherInterval);
	if (s.randomSpawns) s.commanderStrategy = "random";
	s.elapsed = seconds("elapsed", 0, 10000000);
	s.discountRemaining = seconds("discountRemaining", 0, ColdStorageSkillRules::DiscountDuration);
	s.interferenceRemaining = SupportsTemporalInterference() ? seconds("interferenceRemaining", 0, ColdStorageSkillRules::InterferenceDuration) : 0;
	s.interferenceCooldownRemaining = SupportsTemporalInterference() ? seconds("interferenceCooldownRemaining", 0, ColdStorageSkillRules::InterferenceCooldown) : 0;
	s.strikeCooldownRemaining = seconds("strikeCooldownRemaining", 0, ColdStorageSkillRules::StrikeCooldown);
	s.strikeTargetID = integer("strikeTargetID", -1, -1, std::numeric_limits<int>::max());
	s.strikeAdditionalTargetIDs.clear();
	// 此时植物尚未恢复，保留稳定ID；只做结构约束，不用空注册表误取消已付款的枪。
	if(s.strikeTargetID>=0 && j.contains("strikeAdditionalTargetIDs") && j["strikeAdditionalTargetIDs"].is_array()) {
		for(const auto& entry:j["strikeAdditionalTargetIDs"]) {
			if(s.strikeAdditionalTargetIDs.size()>=ColdStorageSkillRules::StrikeTargetLimit-1) break;
			if(!entry.is_number_integer()) continue;
			const auto value=entry.get<long long>();
			if(value<0 || value>std::numeric_limits<int>::max() || value==s.strikeTargetID) continue;
			const int identity=static_cast<int>(value);
			if(std::find(s.strikeAdditionalTargetIDs.begin(),s.strikeAdditionalTargetIDs.end(),identity)==s.strikeAdditionalTargetIDs.end())
				s.strikeAdditionalTargetIDs.push_back(identity);
		}
	}
	s.strikeAimRemaining = s.strikeTargetID >= 0
		? seconds("strikeAimRemaining", 0, ColdStorageSkillRules::StrikeAimDuration) : 0.0f;
	// 旧档没有可核实的收入时间，给予完整恢复窗口，不能用总对局时间追溯判负。
	s.incomeIdleSeconds = seconds("incomeIdleSeconds", 0, kExhaustionIdleSeconds);
	s.plantKillIdleSeconds = seconds("plantKillIdleSeconds", 0, kExhaustionIdleSeconds);
	s.emptyWaitSeconds=seconds("emptyWaitSeconds",0,kStallProbeSeconds);
	s.stallProbeRounds=std::clamp(j.value("stallProbeRounds",0),0,kMaxIce);
	s.stallProbeSpent=std::clamp(j.value("stallProbeSpent",0),0,kMaxIce);
	s.stallStartWorkerIncome=std::clamp(j.value("stallStartWorkerIncome",s.workerIncome),0,kMaxIce);
	s.stallStartKillIncome=std::clamp(j.value("stallStartKillIncome",s.killIncome),0,kMaxIce);
	// 旧总返冰无法还原来源，缺少字段时从零开始；先加载计数再约束本轮基线。
	s.troopPlantKills=integer("troopPlantKills",0,0,kMaxIce);
	s.stallStartTroopPlantKills=integer("stallStartTroopPlantKills",0,0,s.troopPlantKills);
	s.incomeWindow.clear();
	// 只有完整保存了滚动账本的新档才能沿用判负计时；旧档给予一个完整窗口。
	if (j.contains("incomeWindow") && j["incomeWindow"].is_array()
		&& j["incomeWindow"].size() <= kMaxIncomeWindowRecords) {
		float previousAt = 0;
		for (const auto& entry : j["incomeWindow"]) {
			const float at = entry.value("at", -1.0f);
			const int production = entry.value("production", -1), spent = entry.value("spent", -1);
			if (!std::isfinite(at) || at < previousAt || at > s.elapsed
				|| production < 0 || production > kMaxIce || spent < 0 || spent > kMaxIce) {
				s.incomeWindow.clear(); s.plantKillIdleSeconds = 0; break;
			}
			previousAt = at;
			if (at >= s.elapsed - kExhaustionIdleSeconds) s.incomeWindow.push_back({at,production,spent});
		}
	} else s.plantKillIdleSeconds = 0;
	s.assaultCooldown = seconds("assaultCooldown", 0, kAssaultCooldownSeconds);
	s.dispatchQuietSeconds = seconds("dispatchQuietSeconds", 0, kMaxObserveSeconds + 1.0f);
	s.spent = integer("spent", 0, 0, kMaxIce);
	s.supplied = integer("supplied", 0, 0, kMaxIce);
	s.workerIncome = integer("workerIncome", 0, 0, kMaxIce);
	s.playerProductionIncome = integer("playerProductionIncome", 0, 0, kMaxIce);
	s.killIncome = integer("killIncome", 0, 0, kMaxIce);
	s.playerKillIncome = integer("playerKillIncome", 0, 0, kMaxIce);
	s.deployments = integer("deployments", 0, 0, kMaxIce);
	s.decisions = integer("decisions", 0, 0, kMaxIce);
	// 尚未出兵的旧档可能已有开局等待时间；丢弃这段计时，已出兵的存档仍按原进度恢复。
	s.troopNoKillSeconds=s.deployments>0 ? seconds("troopNoKillSeconds",0,ColdStorageDefenseRules::SurrenderSeconds(s.decisions)) : 0;
	// v31 缺失/损坏的试验历史只关闭继续冒险，不改变真实现金、单位、技能或已付事务。
	// SaveSchema仅迁移v30已知付费波；v29及以前不从旧rounds=3恢复采购权。
	s.boundedTrials=ColdStorageTrials::State{};
	ColdStorageTrials::Decode(j.value("boundedTrials",nlohmann::json{}),s.boundedTrials,
		s.decisions,s.elapsed,s.spent,s.workerIncome);
	mCurrentWave = s.decisions;
	mMaxWave = 0;
	s.lastAttackRow = integer("lastAttackRow", -1, -1, mRows - 1);
	s.battleStarted = j.value("battleStarted", false);
	// 旧档没有付费身份，不能靠品种或波号猜测（召唤物也可能继承波号）。
	// 已在途的付款事务保留，之后入场会正常登记；已有实体不追溯补发。
	s.refundableCosts.clear();
	if (j.contains("refundableCosts") && j["refundableCosts"].is_array())
		for (const auto& record : j["refundableCosts"]) {
			const int id = record.value("id", 0), cost = record.value("cost", 0);
			// 保存的是成交价，不用当前价表或旧最高价截断，保证调价前后读档的返冰一致。
			if (id > 0 && cost > 0 && cost <= kMaxIce) s.refundableCosts.emplace(id, cost);
		}
	if (j.contains("habits") && j["habits"].is_array() && j["habits"].size() == 4)
		for (int i=0; i<4; ++i) { const float v=j["habits"][i].get<float>(); s.habits[i]=std::isfinite(v)?std::clamp(v,0.0f,1.0f):0; }
	s.pending.clear();
	if (j.contains("pending") && j["pending"].is_array()) for (const auto& p : j["pending"]) {
		const int type=p.value("type",-1), row=p.value("row",-1);
		const float remaining=p.value("remaining",0.0f);
		if (type<0 || type>=static_cast<int>(ZombieType::NUM_ZOMBIE_TYPES) || row<0 || row>=mRows
			|| !std::isfinite(remaining) || s.pending.size()>=ColdStorageDeploymentRules::MaximumCapacity) continue;
		s.pending.push_back({static_cast<ZombieType>(type), row, std::clamp(p.value("cost",0),0,kMaxIce),std::clamp(remaining,0.0f,60.0f),
			std::clamp(p.value("wave",s.decisions),0,s.decisions), ++s.nextTicket});
	}
}
