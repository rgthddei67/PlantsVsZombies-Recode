#pragma once
#include "Game/Board/WeatherStationRules.h"
#include "Game/Zombie/ZombieMovementRules.h"
#include "Game/Zombie/GoldenIceRules.h"
#include "Game/Zombie/DancerRules.h"
#include "Game/Zombie/JackBoxRules.h"
#include "Game/Zombie/HealerRules.h"
#include "Game/Zombie/BalloonRules.h"
#include "Game/Zombie/DiggerRules.h"
#include "Game/Zombie/LadderRules.h"
#include "Game/Plant/ThunderFlowerRules.h"
#include "Game/Plant/MendingCottonRules.h"
#include "Game/Plant/RainBambooRules.h"
#include "Game/Zombie/FloodMortarRules.h"
#include "Game/Zombie/PressureShooterRules.h"
#include "Game/Zombie/PressureGuardRules.h"
#include "Game/Zombie/DisasterEngineerRules.h"
#include "Game/Zombie/HeavyDiverRules.h"
#include "Game/Zombie/SalvageZombieRules.h"
#include "Game/Zombie/SludgeZombieRules.h"
#include "Game/Zombie/LotusParasolRules.h"
#include "Game/Board/WatersideFlood.h"

#include "ColdStorageStrategy.h"
#include "ColdStorageDiagnostics.h"
#include "ColdStorageObservedResponse.h"
#include "ColdStorageBoundedTrials.h"
#include "Game/PlantDamageOrigin.h"
#include "Game/Board/IceProduction.h"
#include "Game/Plant/AttackGrowth.h"
#include "Game/Plant/PlanternRules.h"
#include "Game/Plant/IceStorageNutRules.h"
#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

/** 可训练的编队搜索。仅消费数值快照；预测既不扣款也不使用正式游戏随机数。 */
namespace ColdStorageSearch {
inline constexpr int FeatureCount = 8;
inline constexpr int RawWorldCacheEntryLimit=128; // 单次会话最多保留128份完整原始世界
inline constexpr std::size_t RawWorldCacheByteLimit=16*1024*1024; // 条目及轨迹有效载荷上限16MiB，非进程RSS；满后只重算
inline constexpr int FuelAwarePlanternResponse = 4; // 燃料充足用III挡、低油用II挡的合法玩家应对；不是实际挡位
using Weights = std::array<float, FeatureCount>;
inline constexpr int ContextCount = 8; // 偏置、友军伤势、友军密度、前墙、减速、火力、工人数、后排保护
using ContextWeights = std::array<float, ContextCount>;
inline constexpr int StateFeatureCount = 6; // 库存、预计生产、植物火力、植物经济、可用反制、无击杀时长
using StateFeatures = std::array<float, StateFeatureCount>;
/** 随局势调整收益评分的可训练线性层；零系数不指定任何攒钱门槛或兵种编队。 */
struct StateModel {
	std::array<Weights, StateFeatureCount> coefficients{};
	/** 每项系数须有限且在与基础评分相同的数值域内。 */
	bool IsValid() const;
};
inline constexpr int ProductionFeatureCount = 10; // 产冰预测、现有/新工人、生命、护卫、护卫投入、火力、减速、墙、库存
using ProductionFeatures = std::array<float, ProductionFeatureCount>;
/** 小型实战校准树，只折减简化推演的产冰预期；不生成资源或改变单位。 */
struct ProductionCalibration {
	struct Node { int feature = -1, left = -1, right = -1; float threshold = 0, value = 1; };
	std::vector<Node> nodes;
	/** 加载时检查有界、有限值和无环拓扑。 */
	bool IsValid() const;
	/** 对已通过 IsValid 的只读树推断倍率；不得传入尚未验证的资源。 */
	float Predict(const ProductionFeatures& features) const;
};
// 击杀返冰、削血、突破、存活投资、生产收入、支出、爆区损失、推进；只作训练起点。
inline constexpr Weights InitialWeights{3, 1, 120, 0.4f, 0.25f, -1, -2, 0.5f};

/** 数值化的一次性付费爆发；零范围禁用，阶段不含具体僵尸类型或实体引用。 */
struct PaidBurst {
	enum class Stage { READY, WINDUP, ACTIVE, RECOVERY, SPENT };
	Stage stage = Stage::READY;
	float range = 0, cost = 0, stopHealth = 0;
	float windup = 0, duration = 0, recovery = 0, retry = 0;
	float remaining = 0, retryRemaining = 0;
	float moveMultiplier = 1, biteMultiplier = 1, recoveryMoveMultiplier = 1;
};
/** 可付费修复的一类防具；health 属于总生命，不能沿用二类盾的绕盾/穿透语义。 */
struct ArmorRepair {
	float health = 0, maximum = 0, totalMaximum = 0, stopBodyHealth = 0;
	float remaining = 0, interval = 0, amount = 0, cost = 0;
};
/** 鼓手动作与目标的已提交层分别计时，来源死亡不撤销目标效果。 */
struct Drum {
	bool enabled = false, winding = false;
	float remaining = 0, stopHealth = 0;
};
/** 同行落种反应：装填与前摇独立计时，出膛后的脉冲不再依赖来源存活。 */
struct DeploymentSniper {
	bool enabled = false, aiming = false;
	float remaining = 0, stopHealth = 0;
	int targetID = 0;
	float targetX = 0, damage = 0;
	float muzzleOffset = 0; // 碰撞参考 X 到实际视觉枪口的偏移，像素；Board 转换后提供
};
/** 仪器破坏取消未提交仪式并切换过载；已提交的裂隙由独立队列持有。 */
struct Ritual {
	bool present = false, enabled = false, winding = false;
	float armor = 0, stopHealth = 0, remaining = 0;
	int releases = 0;
};
/** 活车拥有独立铺路来源及无伤计时；来源死亡后只保留 Snapshot 中的非叠加冰道。 */
struct GoldenDrive {
	bool enabled = false;
	float undamaged = 0, trailLeft = (std::numeric_limits<float>::max)(), frontOffset = 0;
};
struct GoldenTrail { float left = 0, remaining = 0; };
/** 钟匠本地准备/前摇/冷却；提交后时间锚独立持有，来源死亡不撤销。 */
struct Clock {
	bool present = false, enabled = false, winding = false;
	float remaining = 0, stopBodyHealth = 0;
};
/** 投篮车停步投射的数值副本；存活回溯不恢复弹药，重新创建的复活单位用出生库存。 */
struct CatapultAttack {
	enum class Phase { WALKING, SHOOTING, RELOADING, PUNCTURED };
	bool present=false, launched=false;
	Phase phase=Phase::WALKING;
	int ammunition=0, targetColumn=-1;
	float release=0, duration=0, releaseRemaining=0, remaining=0, damage=0;
	float animationBase=1; // 品种/词条固有动画倍率；天气、减速、黄金叠层在推演中独立派生
};
/** 冷却按游戏秒，光照只改变前摇；临时标记不进入正式存档。 */
struct FogFerry {
    bool present=false, enabled=false, winding=false;
    float remaining=0, stopBodyHealth=0;
    bool blocksMovement=false, transported=false;
};
/** 换气按游戏秒，抡锚按行动秒；水下减伤不改变普通生命层。 */
struct HeavyDiverForecast {
    bool present=false, inWater=false, breathing=false;
    float airRemaining=HeavyDiverRules::SubmergedSeconds, smashRemaining=HeavyDiverRules::Windup;
    float damage=HeavyDiverRules::SmashDamage;
    int eatingTargetID=0;
};
/** 只锁定一个基座的稳定身份；失钩永久停用，控制取消尚未完成的拉拽。 */
struct SalvageForecast {
    bool present=false, hasHook=true;
    int targetID=0;
    float windup=0, cooldown=0;
};
/** 喷射动作与已离膛泥团分开持有，修复只在提交时结算一次。 */
struct SludgeForecast {
    bool present=false;
    int targetID=0;
    float windup=0, reload=0, muzzleOffset=0;
};
struct Unit {
	ColdStorageStrategy::SplashUnit body;
	float minimumMoveSpeed = 0, maximumMoveSpeed = 0; // 未出生的品种移速范围，px/游戏秒；已有实体为零，沿用实测速度
	float lowerForecastMoveSpeed=0, upperForecastMoveSpeed=0; // 偏慢/偏快的出生分布分位数，不是数学极值
	bool birthMovementKnown = false; // 零移速也可能是合法出生阶段，不能把静止品种当成普通行走
	ZombieMovementRules::PositionCurve movementCurve;
	float movementCurveBase=0, movementCurveReference=0; // 世界基准与采样位置；保持已采样速度倍率，按推进位置更新车速
	bool engineer = false, canisterFull = true, reloadPaid = false;
	float engineerStopHealth = DisasterEngineerRules::Health/3; // 工程师掉头后的停用阈值，实例/新购按缩放后本体最大生命采样
	float reloadRemaining = 0, thunderResistance = 0, paralysisRemaining = 0;
	PaidBurst burst;
	ArmorRepair repair;
	bool pressureGroupPresent = false; // 每次完整推演派生；没有护卫时跳过承伤选人扫描
	bool pressureGuard = false; // 非再生一类盾；同阵营承伤与滚动限额
	bool ashBodyThreshold = false; // Board 为普通化灰品种开启本体阈值；未知合成画像仍按完整耐久扣血
	int pressureProtectorID = 0; // 最近一击首位保护者，所有有效护卫按位置/ID分层承伤
	PressureGuardRules::DamageWindow pressureWindow;
	Drum drum;
	DeploymentSniper sniper;
    bool pressure=false;
    bool floodMortar=false;
    float floodReload=FloodMortarRules::FirstReload;
    float floodStopHealth=FloodMortarRules::Health/3;
    int pressureShot=0; // 下一发在四连发中的序号
    float pressureRemaining=PressureShooterRules::Reload+10/PressureShooterRules::FramesPerSecond;
    float pressureStopHealth=PressureShooterRules::Health/3, pressureMuzzle=-20; // 掉头阈值和碰撞参考点至枪口偏移

	Ritual ritual;
	GoldenDrive goldenDrive;
	Clock clock;
    FogFerry ferry;
    HeavyDiverForecast diver;
    SalvageForecast salvage;
    SludgeForecast sludge;
    bool parasol=false;
    float parasolHealth=0; // 独立伞面耐久，不参与本体承伤、普通治疗或采购资产生命比例
	DancerRules::Forecast dance;
	float helmHealth = 0, temporalStopHealth = 0; // 一类防具和本体掉头阈值；零表示当前阶段不掉头，已有实体由 Board 精确采样
	bool headless = false; // 推演受伤后的核心状态；时间锚恢复头部，不由治疗或防具回血重新长头
	float headlessBleedRemainder = 0; // 无头流血尚未结算的亚整数生命；按未减速游戏秒推进
	bool temporalEligible = true, temporalIrreversible = false; // 复合编队/首领及清洁车等不可逆清除不参与回溯
	float blastCredit = 0; // 本单位已计入爆区损失的冰价，回溯恢复生命时撤回对应部分
	std::array<float,9> goldenMoveRatios{1,1,1,1,1,1,1,1,1}; // 各层相对采样速度的常驻能力/天气倍率，鼓舞和减速独立推进
	int goldenStacks = 0; // 每步由活车与残留冰道重算，不永久保留采样覆盖
	float adaptiveHelmet = 0;
	PlantDamageOrigin adaptedOrigin;
	std::vector<std::pair<int,float>> inspiration; // 来源身份与剩余游戏秒，同源刷新
	bool instantVehicleCrush=false; // 冰车压扁普通植物；投篮车射击/装填停步独立预测
	bool vehicleCrush = false; // 碰到抗碾压植物时使用承伤/推退契约，其他车战斗仍沿用原近似
	float productionRemaining = IceProduction::Interval, nextYield = IceProduction::InitialYield, biteDps = 50;
	float mistFuelReward = 0; // 活体已分配雾火；未来随机掉落不冒充确定收入
	float playerRefund = 0; // 只有正式付费单位死亡才返给植物方，免费召唤不计
	float shieldHealth = 0; // body.health 中的二类防具份额；本体/头盔归零时，剩余护盾不能维持存活
	float shieldedHitCap = 0, shieldedAshCap = 0; // 持盾时的单次伤害上限；零表示不封顶
	float fumeMultiplier = 1; // 目标自有的大喷家族倍率，破盾后仍适用
	bool blocksShieldBypass = false, blocksFumePiercing = false; // 只在护盾尚存时生效
	int id = 0; // 已有实体稳定 ID；新增候选以出生序列打破威胁并列
	float productionStopHealth = IceProduction::WorkerHealth / 3; // 对齐 Zombie::TakeBodyDamage 掉头阈值；掉头后不再生产
	float throwHealth = 0, throwAnchorX = 0, throwWindup = 1; // 尚持小鬼的投手：触发生命、半场锚点与预计前摇；零生命阈值禁用
	float impReleaseOffsetX = 0; // 两套动画对齐后的小鬼脱手横距，像素
	bool mowerImmune = false, consumesOtherMowers = false; // 单位自身的清洁车交互能力，不从购买价格猜测
	bool hijackerBoosted=false;
	float chargeControlImmunity=0, sampledOverload=1; // 引雷免控截止秒、快照已烘焙过载倍率
	bool hijacker=false, grounding=false, insulator=false, groundHazard=true, paralysisAllowed=true;
	bool jammer=false, jammerChanneling=false; float jammerRemaining=0, jammerReboot=0, overloadRemaining=0;
    bool ferryPassengerEligible=true; // 活体被缠绕的乘客不参与运输；未来气球/矿工资格由各自阶段判断
	float rawRainMultiplier=1; // 快照中烘焙的雨势，环境推演逐步替换
	CatapultAttack catapult;
	JackBoxRules::Forecast jack;
	HealerRules::Forecast healer;
	BalloonRules::Forecast balloon;
	DiggerRules::Forecast digger; // 地下、出土与折返独立于通用移动；速度由主线程去掉临时叠层后提供
	LadderRules::Builder ladder; // 携梯/放置/卸梯独立状态；活体余帧只在主线程读取
	LadderRules::Climb ladderClimb; // 共享攀梯的资格、阶段和已使用列，不复制建造者收益
	float maximumBody=0, maximumHelm=0, maximumShield=0; // 正式层生命上限；装备被永久移除后其层不再治疗

	float magneticBacklash=0; // 目标卸甲反噬磁力菇本体，生命点
	int magneticLayer=0; // 可吸取的当前层：0无、1头甲、2门盾、3工具；小丑失盒另推进
	float boundsY=0, boundsHeight=100; // 碰撞框相对本行中心的垂直偏移与高度，像素
    float responseNominalCapital=0; // 公开行为证据使用的普通兵价；零为未知，不进入付款/投资/返冰账
    float responseObjectYOffset=0; // 实体逻辑对象Y相对当前行地形中心，不从碰撞框猜测
    bool responseObjectYKnown=false; // 只对可由公开几何精确重建的普通运动画像启用Doom机会
    bool responseCobTargetKnown=false,responseCobTargetable=false; // 活体正式炮击资格；缺出生投影时保持未知


};
struct Plant {
    bool diverResisted=false, parasolInterceptable=false; // 由正式攻击种类投影，不按范围/绕盾猜测弹型
    float diverDirectFraction=1; // 混合直击/持续伤害画像中可减免的份额，持续毒素不借水下减伤
    int foundationKind=0; // 0非基座、1睡莲、2花盆；双基座各自保留实体身份
    bool salvageable=false, sludgeTargetable=true; // 基座门禁与喷泥索敌资格分别采样
    float sludgeUntil=0, lobbedCharge=0; // 挂泥到期游戏秒、等效投掷单发进度；攻击与水压取较强减速
    bool aquatic=false, amphibious=false, supportHazard=true;
    int supportHazardKind=0;
    float supportHazardElapsed=0; // 当前救援窗口已过游戏秒；拆基座不立即连杀上层
	int actualType = -1, footprintColumns = 1; // 真实本体类型及普通层横向占格；玉米炮两格仍是一株实体
	bool cobBaseEligible = false; // 仅正式可升级的玉米底材，未变身模仿者不能提前取得资格
	float y=0, boundsX=-40, boundsY=-50, boundsWidth=80, boundsHeight=100; // 实体逻辑位置与实际爆区判定矩形相对量
    float targetValue=0; // 精英盒贪心选点的阳光及产能价值，不计入僵尸资源账本
    bool pumpkin=false, targetsAir=false;
    float magneticPulseRadius=0, magneticPulseParalysis=0; // 金磁消耗装备后的独立脉冲范围及麻痹秒数
    // 冷却为剥离临时挂泥后的游戏秒；推演按 sludgeUntil 独立施加/解除减速。
    float magnetRemaining=0, magnetRecharge=0, magnetRadius=0, magnetEatingRadius=0, magnetRowPenalty=0;
    int magnetRows=0; // 零半径禁用；充能与搜索均采样正式能力参数
    bool catapultTargetable=true; // 选靶跳过地刺，格内仍按正式 overlay/宿主/南瓜/承载层顺序
	bool catapultCrushable=true; // 投篮车自有类型/睡眠资格，不把冰车的目标名单套到投篮车
	int airborneDefenseRadius=-1; // 非负时按自有逻辑格半径拦截篮球；生命/格位由本候选维护
	bool cotton = false;
    bool rainBamboo=false;
    float bambooCharge=0,bambooRate=1,floodSlowUntil=0;
    float cottonRemaining=MendingCottonRules::Interval; // 活体采样当前治疗冷却，未来株从完整周期开始
	bool thunder = false;
	ThunderFlowerRules::AttackForecast thunderAttack; // 射击冷却、索敌等待与已起播头部吐弹分开推进
	float shutdownUntil=0;
	bool grounding=false, lightningPot=false, support=false, plantern=false;
	int executionGroup=-1; bool countsExecution=false, diesExecution=false;
	std::array<float,54> illumination{}; // 当前挡位逐格照明；死亡或燃料耗尽即失效
	PlanternGear lightGear=PlanternGear::OFF;
	float lightFuel=0, lightIntakeLimit=PlanternRules::FuelCapacity;
	std::vector<std::pair<float,float>> lightDeliveries; // 在途雾火的到账秒与预留量，不提前兑现

	bool eliteQuota = false; // 本体和补种画像共享精英同时在场计数
	PlantDamageOrigin damageOrigin;
	float maximumHealth = 0; // 裂隙按最高层原上限选择落点，不随当前残血重排
	int boundaryShards = 0;
	int hostileMirrors = 0; // 冰镜草已成型镜面，逐发拦截敌方直射弹
	float boundaryRecharge = 0, boundaryCharge = 0, boundaryBlockedUntil = 0;
	AttackGrowth growth; // perShot > 0 时按实际射击成长；DPS 不再冻结在采样时刻
	float growthSpeed = 1; // 不含菠萝领域的基础行动倍率，领域在时间线中独立推进
	int row = 0, column = 0, layer = 1;
	float x = 0, health = 0, dps = 0, reward = 0;
	float slowRate = 0, slowDuration = 0, stopDuty = 0;
	float sunPerSecond = 0;
	int rowRadius = 0;
	float range = 10000;
	bool vehicleCrushable=true; // 活体与未来株均由冰车自身的目标资格采样
	bool multiTarget = false, around = false;
	bool echo = false; // 非矿场声波只攻击棋盘内、发射格前方的对象逻辑位置；伤害仍用连续 DPS 近似
	bool ladderTarget=false; // 植物自有SupportsLadderPlacement；放梯完成按当前同格层重取目标
	bool melon = false, edible = true;
	bool deploymentInterceptionOnly = false; // 灰烬充能无敌只放行命中原触发实体的狙击脉冲，不放行普通误伤
	float counterBlastAt = (std::numeric_limits<float>::max)(); // 一次性来源的引爆时刻，游戏秒；晚到弹体不能撤销已发生爆炸
	float hitDamage = 20; // 等效单发伤害，用于将每击上限换算为 DPS；常规小弹丸默认 20
	bool bypassShield = false, fume = false; // 抛物绕盾/大喷穿盾由 Board 解析；西瓜使用 melon 的双层受伤语义
	int id = 0; // 主动能力的来源，推演中被消灭后不能继续释放
	float initialHealth = 0, productionAt = 0; // 削血分母与新生产株首次产出的时刻，游戏秒
	float repairMaximum = 0, repairAmount = 0, repairCost = 0, repairRecharge = 0, repairRemaining = 0;
	float repairBlockedUntil = 0, damageCredit = 0; // 暂停新修复的期限，以及可被回血撤回的削血得分
    float attackAssetCredit=0; // 本完整预测中攻击造成、尚未恢复的资产损失；只供信息试探，不改变伤害或评分
    float attackAssetInitialHealth=0; // 新建消耗来源的资产分母；独立于既有伤害评分的initialHealth
	bool repairAutomatic = false;
	float crushDamage = 0, immuneRemaining = 0, vehicleRetreat = 0;
	bool hasBurstProtection = false;
	IceStorageNutRules::Protection burstProtection; // 自有护体快照；无敌结束才启动冷却，就绪才统计伤害
	float assetValue = 0; // 当前生命对应的卡价折冰估值；终点再按后续剩余生命折价，不直接返给僵尸
	bool troopKillPending=false; // 本预测步的部队击杀见证，消费后清除；不含狙击、自耗或铲除
};
/** 一次释放同时打击各行最高威胁目标；各行共用来源的一个充能周期。 */
struct RowStrike {
	int plantID = 0;
	float ready = 0, recharge = 20, damage = 0, splashDamage = 0, radius = 0;
};
/** 新炮的数值能力；初次就绪不含下令后的前摇/飞行，不使用建造卡冷却替代装填。 */
struct CobConstruction {
	float firstReady = 0, recharge = 0, windup = 0, flightSeconds = 0;
	float damage = 0, radius = 0;
	int rowRadius = 0;
};
/** Board 采样的公共炮击候选点；实际择点仍只使用当前世界的可见目标。 */
struct CobAimPoint { int row = 0; float x = 0; };
/** 当前卡槽的合法建设落点；同 source 共用冷却，不能把每个格位当成独立牌。 */
struct Construction {
	Plant plant;
	RowStrike strike;
	CobConstruction cob;
	int requiredBaseKind = -1; // 非负时只表达双玉米升级，不扩展任意升级树
	std::array<int,2> requiredSupportIDs{}; // 0无需承载；非零必须仍为同格存活承载层，炮按左右格分别检查
	int source = 0, sunCost = 0, iceCost = 0;
	float ready = 0, recharge = 1, firstSunDelay = 0;
	int remainingUses = -1; // 同 source 共用累计剩余次数，-1 表示不限；死亡不返还
	int simultaneousLimit = -1; // 非负时仅在存活精英数低于上限时允许补种
	int quotaGroup = -1; // 非负时跨卡槽共享名额，如本卡与模仿者；缺省按 source
};
/** 一张可循环铲种的返阳光卡；候选格共享卡槽冷却，收益来自真实负阳光价格。 */
struct SunExchange {
	int sunGain = 0, iceCost = 0;
	float ready = 0, recharge = 1;
	std::vector<std::array<int,2>> cells;
};
/** 已在场的临时攻击领域；只有攻击/控制频率受益，生产、技能冷却不加速。 */
struct AttackAura {
	int plantID = 0, row = 0, column = 0;
	float active = 0, cooldown = 0, duration = 0, recharge = 0, bonus = 0;
	int iceCost = 0;
	float blockedUntil = 0; // 当前停机结束前不能新激活，既有领域仍计时
	bool automatic = false;
};
struct ShopOrder { int sunCost = 0, iceGain = 0; float delivery = 0; };
struct Action { int option = 0; float delay = 0; };
/** 未付款后队只保存条件与相对付款的出生延迟；不能作为 Board 的付款凭据。 */
struct FollowupPolicy {
    std::vector<Action> actions;
    float earliestSeconds=0, expirySeconds=30;
    bool requireObservedCobLaunch=false, requireShotsClear=false;
    int maxReadyCobs=-1; // -1 不约束；按存活炮源去重，不按候选落点计数
};
/** 单个完整世界实际兑现的后队账本；未付款单位没有生命、投资、返冰或收入。 */
struct FollowupForecast {
    enum class Status { Disabled, Pending, Purchased, Expired, Invalid };
    Status status=Status::Disabled;
    float observedAt=-1, purchasedAt=-1, spent=0, walletBefore=0, walletAfter=0;
    int observedCobLaunches=0, readyCobs=0, committedShots=0;
    std::vector<Action> realizedActions; // 只有付款成功后才填入，delay 是本次快照的绝对秒
};
/** 同窗完整对照的诊断；未来费用不属于本次购物车。 */
struct PhasedSearchDiagnostics {
    int evaluated=0, incomplete=0, valueRejected=0, capitalRejected=0;
    bool selected=false, waitSelected=false;
    float prefixScore=0, fullScore=0, waitScore=0, deferredScore=0;
    float forecastFutureSpent=0, forecastFuturePurchasedAt=-1;
};
struct ConstructionStats {
    int diverSmashes=0, salvages=0, sludgeShots=0, sludgeHits=0, parasolBlocks=0;
    float sludgeRepaired=0, parasolAbsorbed=0; // 实际兑现的修复和拦截原始伤害，仅用于诊断
    int ferryTransfers=0, ferryPassengers=0; // 仅取证，不凭传送次数赠送评分或资源
    FollowupForecast followup;
    int observedDelaySteps=0; // 本完整行为世界真正延后的未提交付费反制候选步数
    int observedCobLaunches=0; // 当前推演中已实际离膛的公开炮击，不依赖诊断追踪开关

	int cobUpgrades = 0, constructedCobShots = 0; // 实际完成的预测升级及新炮已提交炮击，不代表真人一定执行
	float cobTransferredAssets = 0; // 被消费底材的剩余资产转入新炮，既不复制也不产生击杀冰
	float productionAfterWindow=0; // 60秒校准窗口之后、同一战斗时域内真实兑现的预测产冰，不预支采购

	int catapultShots=0, catapultHits=0, catapultBlocks=0;
	std::vector<WorkerForecastTrace> workerTrace;
	std::vector<CounterForecastTrace> counterTrace;
    std::vector<CombatForecastTrace> combatTrace;
    bool combatTraceTruncated=false; // 显式取证达到上限时必须标记，不把截断记录当完整战斗
    int nextCombatAttackID=0; // 本次Evaluate的诊断攻击序号，不参与玩法/评分/付款
	float breachSeconds = -1; // 首次有效进屋的预测游戏秒；-1 表示尚未突破
	float defenseVictorySeconds=-1; // 久守截止实际结束本预测的游戏秒；-1表示尚未发生
	int cratersCreated = 0; // 实际完成爆炸后生成的预测弹坑，不含被提前消灭的灰烬
	int planternResponseGear = -1; // -1沿用当前挡位；0..3固定应对；4随燃料切II/III挡，无雾关灯
	bool counterSpaceReserved = false; // 对手保留空位/资金优先反制，暂不追加建设的独立推演
	int counterShovels = 0; // 为灰烬腾位而主动牺牲的普通层植物数，不计僵尸击杀奖励
	float counterShovelAssets = 0; // 主动腾位损失的植物资产，冰价；用于诊断回本与反制代价
	int paidCounterCasts = 0; // 玩家尚未提交的付费灰烬实际使用次数，已提交爆炸不重复计费
	bool visibleCounterResponse = false; // 本完整世界等待可见炮击见证；不拼接其他响应战果
	bool paidDefensesRetained = false; // 本完整玩家应对保留付费手动反制；既有事务和自动能力仍生效
	int stationDischarges=0, stationJams=0, stationCounters=0, stationFogCounters=0;
	int movementBoundsApplied = 0; // 为经济生存推演采用出生移速边界的单位数，不额外增加候选或推演次数
	int goldenAccelerationSteps = 0, goldenDrumSteps = 0, goldenResidualSteps = 0, goldenMaxStacks = 0; // 实际生效的无伤/鼓舞/残留冰道预测步数及最大来源层数
	int planted = 0, exchanges = 0, orders = 0;
	float abilityIceSpent = 0; // 僵尸未来实际可付的技能费，计入支出，不提高成交返冰价
	int burstActivations = 0, auraActivations = 0, armorRepairs = 0, plantRepairs = 0;
	float armorRepairIce = 0, plantRepairIce = 0;
	int drumBeats = 0, drumRecipients = 0, precisionHits = 0;
	int engineerBlocks = 0, thunderStuns = 0;
	int ladderPlaced=0,ladderClimbs=0,ladderRemoved=0; // 已提交共享梯、真实启动攀爬和实际拆梯次数
	int siegeAccessProgress=0; // 终点仍存在的新共享通路数，仅深化未付款攻城案，不计资源或最终评分
	int healerCasts=0, healerRecipients=0; // 已兑现治疗及受益单位数
	float healerAmount=0, healerRecoveryCredit=0; // 真实恢复生命与撤回的爆区损失折冰
	int jackExplosions=0, jackThrows=0, jackBoxHits=0, magneticExtractions=0; // 已兑现小丑及磁吸事务次数
	int dancerSummons = 0; // 推演中实际提交的免费伴舞，不计采购资产和玩家死亡返冰
	float workerProtectionProgress = 0; // 实际挡灰/回溯/治疗恢复的工人生命折冰值，仅供探索中间态，不计收入或最终评分
	float engineerReloadIce = 0;
	int deploymentShots = 0, deploymentHits = 0;
	int ritualReleases = 0, riftSummons = 0, riftRedirects = 0;
	int interferences = 0; // 玩家实际可支付的时间干扰次数
	int clockAnchors = 0, clockTargets = 0, clockRewinds = 0, clockRevivals = 0, clockRedirects = 0;
	float sunSpent = 0, iceSpent = 0, opponentAssets = 0;
    float plantAssets=0; // 终点存活植物的剩余资产，含未被维修恢复的削血；不含钱包、费用或僵尸资产
    float plantAttackAssets=0; // 攻击实际造成且未被治疗恢复的植物资产损失，不含未建设、铲除或自行消耗
	float exchangeSun = 0, exchangeIce = 0, orderSun = 0, orderIce = 0, pendingIce = 0;
};
struct Mower { int row = 0; float x = 0, width = 60, speed = 230; bool moving = false, active = true; float y=0,height=0; };
struct Option { int type = 0, row = 0, cost = 0; Unit unit; ContextWeights preference{}; float firePreferenceScale = 1; int device=-1, setting=0; };
/** 未付款的跨轮探索提案；仅保存兵种、路线、时序，不携带旧实体、评分、价格或收益。 */
struct ProposalMember { int type=0, row=0, device=-1, setting=0; float delay=0; };
using Proposal = std::vector<ProposalMember>;
/** 已付款但未出生的 current 下标与合法行；只允许改路或提前，不换兵、不退冰。 */
struct CommittedUnit { int unit = 0; std::array<bool, 6> legalRows{}; };
struct QueueRevision {
	int evaluated = 0, changed = 0; float beforeScore = 0, afterScore = 0;
	bool beforeBreach = false, afterBreach = false; // 已购队列也采用突破优先，评分仅用于相同结果
};
/** 同一 source 的格位是同一次反制的备选落点，共用冷却和资源；已提交动作不可改点。 */
struct Counter {

	ColdStorageStrategy::BlastThreat blast;
	int source = 0, sunCost = 0, iceCost = 0;
	float recharge = 10000, windup = 1;
	bool targeted = false; // 倭瓜先在种植格附近索敌，再在目标附近结算窄范围伤害
	int cellRow = -1, cellColumn = -1; // 新种灰烬的原落点；-1 表示无需空格的已有能力
	bool shovelAllowed = false; // Board 已验证可腾出普通层；推演仍受当前占位、资源与反制择时约束
	int plantID = 0; // 已有反制能力的稳定来源；死亡停止后续释放，不按格位替换目标
	bool consumesPlant = true; // 一次性灰烬爆炸后消耗宿主；玉米炮保持可受击并继续装填
	float flightSeconds = 0; // 爆炸前独立飞行时间，游戏秒；离膛后不再依赖来源，零保持宿主绑定
	int sharedSource = -1; // 额外共享的触发卡冷却，如多株预存毁灭共用咖啡；-1 表示无需第二张牌
	float sharedReady = 0, sharedRecharge = 0;
	float vulnerableSeconds = 0; // 从提交到清醒无敌的等待，游戏秒；已经清醒时为零
	bool stored = false; // 预存反制额外比较长期蓄爆，不假设小股诱饵一定能骗掉它
	float deploymentHealth = 0, deploymentReward = 0, deploymentAssetValue = 0; // 新种灰烬的实体画像；零生命保持无落种事件的能力
	bool clearsCell = false; // 毁灭引爆会清除同格各层；樱桃/辣椒只消耗自身
	int ladderClearRow=-1,ladderClearRadius=-1; bool clearsLadderRow=false; // 正式灰烬额外拆梯形状；不依赖命中僵尸
	float craterSeconds = 0; // 爆炸后禁止该格新种植的游戏秒数，由正式弹坑寿命提供
    int observedSourceKey=0; // Board 投影的公开卡槽/种类键；不参与真实 source 冷却或交易身份
};
/** 已提交的裂隙，即使来源死亡也必须进入预测。 */
struct Rift { Unit unit; int column = 0; float remaining = 0; };
/** 只拥有数值副本与稳定 current 下标；资源、返款资格和不可逆提交不随核心状态倒放。 */
struct TemporalTarget {
	int unit = -1;
	Unit saved;
	bool restoreHelm = true, restoreShield = true, restoreAbility = true;
};
struct TemporalAnchor {
	int ownerID = 0;
	float at = 0;
	std::vector<TemporalTarget> targets;
};
/** 已发射雷种只有数值位置与来源；不借用弹丸或植物对象。 */
struct ThunderRay { float x = 0; int row = 0; PlantDamageOrigin origin; };
/** 已离膛篮球只保存落格与到达秒，来源死亡或下一轮重排不取消。 */
struct BasketballFlight { int row=0, column=-1; float at=0, damage=0; };
/** 泥团剩余距离与发射秒独立于来源；来源死亡后仍按扫掠碰撞命中当前最外层。 */
struct SludgeRay { int row=0; float x=0, launchedAt=0, remaining=0, damage=SludgeZombieRules::Damage; };
/** 已离手精英盒冻结落点和阵营；死亡动画仍飞行，但载体被灰烬直接移除会取消，回溯不复制。 */
struct JackBoxFlight { float x=0, y=0, at=0; bool charmed=false; int ownerID=0; int traceID=0; };
/** 三叶草卡共享一份真实冷却，已有演出锁定来源；吹飞不属于灰烬。 */
struct WindCounter { Plant deployment; std::vector<std::array<int,2>> cells; bool committed=false; int source=0, plantID=0, row=-1, column=-1, sunCost=0, iceCost=0; float ready=0,recharge=0,windup=0,nextReady=0; bool house=false; };
/** 已出膛气弹独立于来源存活；入场新兵和活体共用弹道。 */
struct BambooRay { float x=0;int row=0;PlantDamageOrigin origin;std::vector<int> hitIDs; };
struct FloodShot { int row=0,column=0;float at=0,damage=0; };
struct PressureRay { int row=0; float x=0, launchedAt=0, damage=PressureShooterRules::Damage; };
class RawWorldCache;
/** 仅一次同步搜索借用缓存；普通快照复制自动断开，只有已审核的同源变体可以显式继承。 */
class RawWorldBinding {
public:
    RawWorldBinding()=default;
    RawWorldBinding(const RawWorldBinding&) {}
    RawWorldBinding& operator=(const RawWorldBinding&) {mCache=nullptr;mFreshPaidAreaOmitted=false;return *this;}
    RawWorldBinding(RawWorldBinding&& other) noexcept : mCache(std::exchange(other.mCache,nullptr)),
        mFreshPaidAreaOmitted(std::exchange(other.mFreshPaidAreaOmitted,false)) {}
    RawWorldBinding& operator=(RawWorldBinding&& other) noexcept {mCache=std::exchange(other.mCache,nullptr);
        mFreshPaidAreaOmitted=std::exchange(other.mFreshPaidAreaOmitted,false);return *this;}
    bool Attached() const {return mCache!=nullptr;}
private:
    RawWorldCache* mCache=nullptr;
    bool mFreshPaidAreaOmitted=false; // 本会话内唯一窄反事实域，防止删反制后的结果命中原世界
    friend class RawWorldCache;
};
struct Snapshot {
    std::array<bool,54> waterCells{}; // 当前逐格水面；不猜测尚未建模的未来洪水涨退
    std::array<bool,54> potCells{}; // 需要花盆的石地/屋顶；石地淹水后仍保留花盆自身免灾资格
    bool watersideHazards=false;
    std::vector<SludgeRay> sludgeRays;
    bool stallReview=false; // 长期空场的最终完整后台复查；不是付款或认输凭据
    Proposal stallProposal; // 完整复查留下的未付款案，下一快照必须重新定价和评估
    std::vector<int> stallPrecisionTargets;
    bool informationalTrials=false; // Board仅在准备后的普通决策武装；既有活体照常计本金和同军团等待，没有超时规则
    ColdStorageTrials::State trialHistory; // 持久真实成本/生产的只读值副本，不制造对手画像

    bool observedRiskEnabled=true; // 仅显式AutoTest消融关闭，正式局使用公开证据有界风险
    const ColdStorageResponse::Profile* observedProfile=nullptr; // 仅同步独立行为世界借用，不存档或跨后台任务
    ColdStorageResponse::Forecast observedResponse; // 仅包含公开证据的不可变值副本；硬风险仍用原完整响应

    bool assaultContinuationRelativeTiming=false; // 条件后队保留成员相对出生间隔；旧观察提案仍比较立即增援
    std::vector<Proposal> assaultContinuation; // 已观测真实反制后的未付款增援构成；必须按本快照重新定价和完整评价
    std::uint64_t assaultIntentRevision=0; // 本次重新评价对应的公开事件代数，不属于付款凭据
    std::uint32_t searchRound=0; // 同一Planner的候选类别轮转；不读取正式随机数或改变预算
    std::vector<PressureRay> pressureRays;

	std::vector<LadderRules::Cell> ladders; // Board已存在的共享梯，与来源死亡及未付款方案无关
	std::vector<Proposal> proposals; // 同一Planner的未完成探索，必须按当前资格/钱包重新映射并完整评价

    std::vector<WindCounter> windCounters;
	std::vector<JackBoxFlight> jackBoxes;
	std::array<float,6> rowY{}; // Board采样的各出生行Y；纯数值夹具可用行高兜底
	std::array<float,54> cellY{}; // 当前网格中心Y，含屋顶坡度

	Unit dancerBackup; // 已采样的普通伴舞出生画像；无实体或资源引用
	float danceBeatSeconds = 0; // Board 当前全局舞拍在一圈内的位置，游戏秒
	std::vector<BasketballFlight> basketballs;
	std::vector<ThunderRay> thunderRays;
    std::vector<BambooRay> bambooRays;
    std::vector<FloodShot> floodShots;
    bool traceCombat = false; // 独立显式战斗取证；正式对局默认关闭，不新增候选或响应
    bool visibleCounterResponse = true; // 给等待和所有候选同样补充短暂留炮的完整响应；显式消融可关闭
    int diagnosticJackTargetMode = 0; // 仅显式候选消融：0原贪心，1独立并列采样，2边际伤害代理；均非完整MC
    bool diagnosticVisibleCounterWitness = false; // 本完整世界的屏内炮击见证；正式附加响应与显式消融共用，不改变场外承伤
	bool traceEconomy = false; // 仅显式诊断采集预测轨迹；正式对局与批量训练默认不分配轨迹
	bool fuelAwarePlantern = true; // 仅诊断消融可关闭动态挡位应对，正式搜索始终启用
    bool timeLimitedSearch=false; // 仅实时后台按墙钟截止；同步训练维持完整、可重复的搜索次数
    std::chrono::steady_clock::time_point searchDeadline{};
	bool weatherStation=false;
    int fogLeftColumn=9; // 非气象站的实际天气雾边界；照明洞不改变落点
	WeatherStationRules::State station;
	std::array<float,54> stationFogAlpha{};
	std::array<float,4> rainZombie{1,1,1,1}, rainPlant{1,1,1,1};
	float sampledRainPlant=1, sampledRainZombie=1, stationCharge=0, stationOvercharge=0, stationWarning=0, stationJammed=0;
	int stationChargePhase=0, stationRow=-1, stationHijackerID=-1, stationGuideID=-1;
	bool stationSelectionAttempted=false, stationGuided=false;

	const std::atomic<bool>* cancellation = nullptr; // 仅后台任务自有的取消令牌；同步训练缺省为空，不改变评估结果
	int searchVersion = 1; // 1 小队无预测增量收益时升级到 2；2 直接使用整队搜索与长时域预测
	bool netEconomy = false; // 新策略按统一冰价评价收入、残存投资和支出；旧配置保持原评分
	bool experiencedFormations = true; // 混合候选默认开启；纯数值/只读诊断可消融，不改变正式卡池或付款规则
	bool anticipateEconomy = false; // 显式考虑玩家循环经济卡与后续付费订冰，旧策略缺省关闭
	float opponentWeight = 0, sunIceValue = 0; // 对方终点资产差的可训练价值、商店阳光折冰率；权重零保持旧评分
	const ProductionCalibration* productionCalibration = nullptr;
	const StateModel* stateModel = nullptr;
	float noProgressSeconds = 0; // Board 已记录的连续无植物击杀时间，仅作模型输入
	float troopNoKillSeconds=-1; // 正式久守计时；负数仅供未启用该规则的独立数值夹具
	int defenseWave=0; // 当前已付款波次；采购新部队时按下一波比较久守时限
	int budget = 0, capacity = 0;
	std::int64_t deploymentCapital = -1; // 实际库存+活体/在途原成交价；-1表示纯夹具使用固定capacity
	int deploymentOccupied = 0; // 实际敌对活体和已付款队列数；技能/设备扣资本后重新核对剩余名额
	int recoveryReserve = 0; // 正式 Board 指定的低库存重组门槛，零表示不启用
	int fundableUnlockTroopCost = 0; // 当前钱包可支付解锁路径的后续兵种最高单价，只参与现金估值，不开放采购
	float capitalRiskAllowance = (std::numeric_limits<float>::max)(); // 累计净亏损后的剩余风险额度，冰；未提供实际账本的夹具不启用
	bool allowWait = true; // 默认允许等待；Board 仅为可支付的后续兵种解锁路径请求出兵
	int fallbackProbeBudget=0; // 旧快照兼容字段，搜索忽略，不授予试探权限
	bool fallbackAllIn=false; // 旧快照兼容字段，搜索忽略；不再提供孤注一掷采购路径
	int playerSun = 0, playerIce = 0, incomingIce = 0;
	int playerSunLimit = (std::numeric_limits<int>::max)(), playerIceLimit = (std::numeric_limits<int>::max)(); // Board 提供正式容量；纯数值夹具可不设上限
	float incomingIceAt = 0;
	float supplyRemaining = 0, supplyInterval = 0, supplyIce = 0; // 技能钱包的真实补给时序；不作为经营得分
	int pumpkinProtectionCells=1; // 正式范围爆炸的南瓜保护格半径
	float pumpkinDamageMultiplier=5; // 南瓜拦截范围伤害的基础伤害倍率
	float houseX = 160, rightEdge = 1100;
	float goldenRightX = 1100, goldenLeftLimit = GoldenIceRules::LeftLimit;
	std::array<bool,6> goldenAllowedRows{true,true,true,true,true,true}; // Board 排除水路，屋顶左缘由当前几何采样
	std::array<GoldenTrail,6> goldenTrails{};
	float gridLeft = 160, cellWidth = 80, cellHeight = 100;
	int rows = 5, columns = 9;
	bool resumePortfolio = false; // 上次已扩展到完整编队且仍在等待，下一次直接继续同类搜索
	int stationWave = 0; // 第30波采购新兵将进入第31波，候选与等待采用各自真实耗油阶段
	float discountRemaining = 0; // 已激活优惠的真实余时，届满后恢复原价
	bool interferenceAvailable = false; // 商店资格，不假定玩家已按按钮
	float interferenceRemaining = 0, interferenceReady = 0; // 已生效禁锚余时和独立冷却余时，秒
	bool precisionReady = false;
	bool precisionUnlockAfterPurchase = false; // Board确认距技能解锁一波；只预测付费出兵后下一决策的技能，不提前提交
	float precisionUnlockAimStartSeconds = 0; // 下一正式决策与后台计算等待后的预计瞄准开始时刻，游戏秒；不含 StrikeAimDuration 瞄准时长
	int precisionTargetID = 0; // 本候选立即购买的技能；零表示保留资金
	std::vector<int> precisionAdditionalTargetIDs; // 同次付费的其余独立目标，最多两株，与首目标共用瞄准/冷却
	int precisionTargetLimit = 1; // 调用方开放的目标数，1..3；旧数值夹具默认保持单株行为
	int pendingPrecisionID = 0; // 已支付技能只结算原目标，不再次收费
	std::vector<int> pendingPrecisionAdditionalIDs; // 已付款的其余目标，按原身份同时结算，不另找替补
	float pendingPrecisionRemaining = 0;
	float impWalkSpeed=20; // Board 从小鬼实际出生画像采样，纯数值夹具保留缺省值
	bool roofThrow = false; // 屋顶对半场门槛后的投掷距离另作修正
	std::array<Unit,5> ritualSummons{};
	std::vector<Rift> rifts;
	std::vector<TemporalAnchor> temporalAnchors;
	std::vector<std::array<int,2>> riftCells; // 主线程给出的合法落点，不在后台查询 Board
	bool ritualWhiteout = false;
	std::vector<Unit> current;
	std::vector<CommittedUnit> committed;
	std::vector<Plant> plants;
	std::vector<Option> options;
	std::vector<Counter> counters;
	std::vector<RowStrike> rowStrikes;
	std::vector<AttackAura> attackAuras;
	std::vector<Construction> construction;
	std::vector<CobAimPoint> cobAimPoints;
	std::vector<SunExchange> exchanges;
	std::vector<ShopOrder> shop;
	std::vector<Mower> mowers;
	std::array<ContextWeights, 6> context{};
    bool reuseRawWorlds=true; // 仅数值缓存消融，不改变世界、候选、响应或截止规则
    RawWorldBinding rawWorldBinding; // 不存档，不跨任务继承；移动仅转移原借用生命周期
};
struct Result {
    TrialDiagnostics trialDiagnostics;
    ObservedDecisionDiagnostics observedDecision;
    FollowupPolicy followupPolicy;
    PhasedSearchDiagnostics phasedPlanning;
    int followupWorldsEvaluated=0, followupWorldsPurchased=0;
    int observedDelayedWorlds=0; // 所有完整响应姿态中的实际延期计数，不改变被选世界的特征或收益
    int rawWorldEvaluations=0, rawWorldCacheHits=0; // 本次同步Search/诊断完整积分次数与精确命中次数，含辅助线程
    int rawWorldCacheEntries=0;std::size_t rawWorldCacheBytes=0; // 已保留条目/载荷；上限见RawWorldCacheEntryLimit/ByteLimit

	std::vector<Proposal> assaultProposals; // 本轮完整评过的至多两份大队构成，仅供实际小队付款后短期观察
	bool assaultContinuationSelected=false; // 最终直接采用已按当前棋盘重评的增援原案
	AssaultSearchDiagnostics assaultDiagnostics;
	int fallbackMode=0; // 0正常评分、1有界信息试探；2不再生成，试探保留完整保守负分
	int experiencedEvaluated=0; // 经验编队在统一预测中实际积分的数量，不含被去重或资金不足的配方
	bool experiencedSelected=false; // 最终直接选中经验原案；自由变异后的方案仍按自由搜索记录
	int experiencedAshEvaluated=0; // 实际评完的双路灰烬封顶护卫加钟匠/部署热狙经验案，不含生成或去重次数
	bool experiencedAshSelected=false; // 最终仍是上述经验原案；删减、变异或其他整案替换即撤销
	CapitalUtilityInputs capitalUtilityInputs; // 实际评分使用的现金快照输入，仅诊断，不保存或预支资金
	std::vector<Proposal> proposals; // 有界未付款中间态；可供下一轮探索，不属于可执行购物车
	int proposalEvaluated=0; // 跨轮提案在当前局面真正重新评估的数量

	std::vector<Action> investmentPruningActions; // 未购买的经营中间态，只供同预算删冗员对照，不提交或存档
    bool timeLimited=false; // 搜索停止继续扩展，已返回的候选仍经过完整时间线和反制对照
	std::vector<CandidateStats> candidates; // 最终编队搜索阶段的候选统计；不含精准清除探测
	int precisionTargetID = 0, precisionEvaluated = 0;
	std::vector<int> precisionAdditionalTargetIDs; // 必须与首目标、完整付款及同编队反事实一起提交
	float precisionGain = 0; // 相对保留技能资金的增量评分；突破优先时可为负，以 features[2] 判断胜利
	int forecastPrecisionTargetID = 0, forecastPrecisionIce = 0; // 未付款的解锁后预测；当下提交目标必须为零，费用只留在预测账本
	std::vector<int> forecastPrecisionAdditionalTargetIDs;
	float forecastPrecisionAimStartSeconds = 0; // 仅供预测诊断，下一轮仍重新选靶，不保存承诺
	bool expandedForecast = false; // 小队无增量收益后是否采用完整 v2 预测；避免混比两个时域的分数
	std::vector<Action> actions;
	Weights features{}, baselineFeatures{};
	float baselineBreachSeconds=-1; // 同一完整等待世界的首次进屋秒，仅供本次搜索复用，不跨快照或存档
	float baselineDefenseVictorySeconds=-1; // 同一等待世界的久守撤军秒；复用技能基线时不能遗漏失败结果
	Weights effectiveWeights{};
	StateFeatures stateInputs{};
	float score = 0, blastLoss = 0, preferenceScore = 0;
	float rawPreferenceScore = 0; // 有界处理前的兵种先验，仅诊断
	float opponentAssets = 0, baselineOpponentAssets = 0, opponentScore = 0; // 与不增援基线比较，避免奖励本来就会发生的消耗
	int evaluated = 0;
	int capitalRejected = 0; // 资金充足时因大额亏损/清场风险被排除的候选数
	int routeEvaluated = 0, combinationEvaluated = 0; // 路线覆盖数含重复案复用；组合数仅计实际积分，升级时合计两阶段
	int cohortEvaluated = 0; // combinationEvaluated 中的通用成批规模对照数，不增加该阶段预算
	int unevenMixEvaluated = 0, duplicatesSkipped = 0; // 实际积分的非等量混编数、同次搜索复用的重复案数
	int reinforcementEvaluated = 0; // 组合比较中向已有候选编队加入任意类型的次数，不代表实际购买
	int refinementEvaluated = 0; // 围绕完整优案替换少量成员的实际比较数，不按能力限定兵种
	int incomeEvaluated = 0, pruningEvaluated = 0; // 经营分支和最终成员/等待删除对照数，仅诊断，不增加采购或总时间预算
	int assaultEvaluated = 0; // 未付款攻城中间态的实际深化数，与经济分支共享原预算，不授予购买偏好
	int spreadCohortEvaluated = 0; // 完整协作复制到多路后实际积分的次数，不包含被去重/预算拒绝的提案
	float combinationBaseScore = 0, combinationBestScore = 0; // 最终阶段的组合探索前后评分
	bool combinationBaseBreach = false, combinationBestBreach = false; // 突破优先，因此胜出案评分可能下降
	float combinationBaseBreachSeconds = -1, combinationBestBreachSeconds = -1; // 同为突破时先比较首次进屋游戏秒，-1 表示未突破
	int largestPlan = 0; // 实际评估过的最大付费编队，不是强制出兵数量
	int widestComposition=0; // 实际评估的新购案最大兵种数，不包含设备或既有部队
	bool regrouping = false; // 没有可接受的低库存增援；继续积累恢复资本
	ConstructionStats construction;
	float rawProduction = 0; // 前60秒未校准的产冰预期，供实际回报拟合；不含评分用的后续兑现
	float counterHoldSeconds = 0; // 本次保守评估采用的玩家清场/主动打击等待习惯，游戏秒；不是僵尸出兵间隔
	ProductionFeatures productionInputs{};
	float formationBaseScore = 0; // 逐行对比前的最优自由编队评分
	std::array<float, 6> formationScores{}; // 同兵种/费用/时序整体投向各行的评分，按 tested 位掩码读取
	int formationTested = 0, formationRejected = 0, formationChosenRow = -1; // 拒绝位表示低库存收益不足；-1 保留自由编队
};

/** 只识别未来新种、已公开选出的付费范围灰烬，不含已提交/存储/免费炮/其他能力。 */
bool IsFreshKnownPaidAreaCounter(const Counter& counter);
/** 新购或现存单位若可能持续自动扣冰，不进入只登记一次采购费的信息试探。 */
bool HasInformationalTrialAutomaticFees(const Unit& unit);
/** 按能力构成、相对路线/时序和粗粒度公开防线签名；忽略时间、实体ID、细粒度冷却和兵种编号。 */
std::uint64_t InformationalTrialSignature(const Snapshot& state,const std::vector<Action>& actions);

/** 验证参数尺寸以外的数值域，非法参数必须回退旧 AI。 */
bool ValidWeights(const Weights& weights);
/** 提取只读局势；baseline 的生产仍使用统一的未来 60 秒窗口。 */
StateFeatures DescribeState(const Snapshot& state, const Weights& baseline);
/** 只读诊断的一次采样；仅在调用线程内使用，模型借用当前策略，不能跨重载保留。 */
struct Probe {
	Snapshot snapshot;
	Weights weights{};
	std::uint32_t seed = 0;
	bool captured = false;
};
/** 在固定数值域内计算当前局势的评分权重；无模型时原样返回基础权重。 */
Weights ConditionWeights(const Weights& base, const StateFeatures& inputs, const StateModel* model);
/** 将经济项换成同一冰价的净收益；utilityScale 同时缩放现金增减及残存投资的价值。
 * 保留击杀的战术成分；支出系数不可独立变异为奖励，残存投资至多按原价计。
 */
Weights AccountForIce(const Weights& conditioned,float utilityScale=1);
/** 投影当前合法兵价及已资金覆盖的解锁兵价；只读现金，不读取预计收入，不改变兵种资格。 */
CapitalUtilityInputs DescribeCapitalUtility(const Snapshot& state);
/** 钱包覆盖一次完整投入和恢复储备后降低现金边际评分；包括已资金覆盖的解锁兵价，不预支收入。 */
float CapitalUtilityScale(const Snapshot& state);
/** 护盾能减少的本体火力比例；Board 用它修正持盾单位的火力偏好上下文，保留无盾单位原语义。 */
float ShieldProtectionFraction(const Unit& unit, const Plant& plant);
/** 低于重组储备且兵力/技能投资没有足够增量收益时暂缓付款；已有部队收益不能为新支出背书。 */
bool ShouldRegroup(const Result& result, int budget, int reserve);
/** 用已注入资本及当前现金/付费兵力资产计算剩余试错额度，不把对方损失当作己方资本。 */
float RemainingCapitalRisk(float fundedCapital, float currentCapital);
/** 兵力与纯技能采购共用资本检查；对方相对等待的额外资产损失可抵扣本案风险，不能补钱包。 */
bool ShouldConserveCapital(const Result& result, int budget, int reserve,
	float riskAllowance = (std::numeric_limits<float>::max)());
/** 有限步位置推演；planternResponseGear=-1沿用当前挡位，0..3固定挡位，4随燃料切挡，无雾关灯。
 * clearFogWhenReady 在共享预算内按真实设备时序尝试关雾；reserveCounterSpace 暂缓未来补阵，
 * 但显式照明响应仍可合法补灯，不增加资源或清空现有植物。hold 只延迟未提交且非救险的反制，
 * storedHoldSeconds 适用于预存灰烬及可重复炮，rowStrikeHoldSeconds 适用于主动打击。
 * preserveManualAuras 保留尚未开启的手动攻击领域，不撤销已激活或自动释放。
 * shovelCounterSpace 允许付出单格普通层植物的资产与功能损失后腾位反制，不授予击杀奖励。
 * preservePaidDefenses 保留付费手动灰烬、领域、维修及商店反制，既有事务和自动能力仍生效。
 * interferenceBeforeAsh 在已选灰烬前取消受威胁的锚，仍共用钱包和时间干扰冷却。 */
Weights Evaluate(const Snapshot& state, const std::vector<Action>& plan, ConstructionStats* construction = nullptr,
	float counterHoldSeconds = 0, float storedHoldSeconds = 0, float rowStrikeHoldSeconds = 0, bool reserveCounterSpace = false, bool clearFogWhenReady = false, int planternResponseGear = -1,
	bool preserveManualAuras = false, bool shovelCounterSpace = false, bool preservePaidDefenses = false,
	bool interferenceBeforeAsh = false, const FollowupPolicy* followup = nullptr);
/** 仅接纳可在未来原子激活的出生画像；复杂独立来源/召唤能力暂不进入后队。 */
bool CanForecastFollowup(const Option& option);
/** 同快照的独立原始世界批量诊断；有序动作、响应及未付款政策逐项完整执行，不作评分或采购。 */
struct RawWorldRequest {
    std::vector<Action> actions;
    FollowupPolicy followup;
    bool enableFollowup=false;
    float counterHoldSeconds=0,storedHoldSeconds=0,rowStrikeHoldSeconds=0;
    bool reserveCounterSpace=false,clearFogWhenReady=false;
    int planternResponseGear=-1;
    bool preserveManualAuras=false,shovelCounterSpace=false,preservePaidDefenses=false,interferenceBeforeAsh=false;
    int observedProfile=-1; // -1完整普通世界；非负下标引用本次不可变公开证据
    int searchVersion=0; // 0沿用快照，1/2为明确的预测时域变体
    bool visibleCounterWitness=false;
    int precisionTargetID=-1; // -1沿用快照；非负值显式替换本案尚未付款的精准意图
    std::vector<int> precisionAdditionalTargetIDs;
};
struct RawWorldOutcome {
    Weights features{};
    ConstructionStats construction;
    bool complete=false;
};
struct RawWorldCounts {int evaluations=0,hits=0,entries=0;std::size_t bytes=0;};
/** 拥有一次同步诊断/搜索的不可变快照；不能跨实战采样复用，模型/取消令牌仍须活到本会话结束。 */
class RawWorldSession {
public:
    explicit RawWorldSession(const Snapshot& state);
    ~RawWorldSession();
    RawWorldSession(const RawWorldSession&)=delete;
    RawWorldSession& operator=(const RawWorldSession&)=delete;
    const Snapshot& State() const;
    RawWorldCounts Counts() const;
    /** 完整原始世界诊断；命中也检查取消，截止后complete=false，不作评分或采购。 */
    RawWorldOutcome Evaluate(const RawWorldRequest& request);
private:
    struct Impl;
    std::unique_ptr<Impl> mImpl;
};
class PlanEvaluator;
/** 只读诊断购物车，复用条件权重、等待基线及玩家应对；动态资本快照按整案费用修案。
 * 解锁后技能仅导出forecast诊断，不生成当下可提交的打击；不消费真实钱包或修改快照。 */
Result EvaluateCandidate(const Snapshot& state, const Weights& weights, const std::vector<Action>& plan);
/** 一个响应域内的完整购物车/同军团等待对照；材料差只用真实推演收入和未恢复攻击损失。 */
struct PaidAreaResponsePair {
    Result cart, wait;
    float cash=0, plantAttackAssets=0;
    bool breach=false, complete=false;
};
/** 反制项数量是能力快照清单，类别可重叠；不把备用落点数量当成真实炮数。 */
struct PaidAreaCounterInventory {
    int total=0, freshPaidArea=0, free=0, committed=0, stored=0, reusable=0, other=0;
};
/** 四案使用同一扩展快照、权重和响应包络；结果仅供诊断，不授予试探资格或采购标记。 */
struct PaidAreaResponseComparison {
    PaidAreaResponsePair robust, potential;
    int requestedSearchVersion=0, effectiveSearchVersion=0, bill=0, removedCounterCount=0;
    std::vector<int> removedSourceKeys;
    float horizonSeconds=0, productionWindowSeconds=0;
    float responseEnvelopeSeconds=0, storedResponseEnvelopeSeconds=0, patientResponseHoldSeconds=0;
    bool expandedForecast=false, matchesRequested=false, complete=false;
    PaidAreaCounterInventory robustCounters, potentialCounters;
    RawWorldCounts rawWorldCounts;
};
/** 复用信息试探的四案完整评估；只撤未来新付费范围灰烬，保留免费/已提交反制与同一既有军团。
 * 调用者提供完整合法购物车；不修案、不检查试探历史/64冰上限、不生成未付技能或后续政策。
 * 默认按当前资本扩展时域；expandToFullForecast 对齐调用者已经完成的 v2 搜索。
 * 保留截止及取消；只有显式诊断调用者可以自行关闭墙钟限制，不修改输入快照或真实交易。
 */
PaidAreaResponseComparison ComparePaidAreaResponse(const Snapshot& state, const Weights& weights,
    const std::vector<Action>& actions, bool expandToFullForecast=false);
/** 按合法兵种自由变异、配对及扩展后逐行比较；突破优先，同结果比较净收益，不迁移已有实体。
 * 仅差一波解锁的技能可以比较付费出兵后的未来收益，返回当下购物车和未付款forecast，不提前施法。
 * evaluator 由后台任务独占，函数返回前领完其结果；缺省为空，离线搜索保持同步随机顺序。
 */
Result Search(const Snapshot& state, const Weights& weights, std::uint32_t seed, PlanEvaluator* evaluator = nullptr);
/** 以原队列为保底比较合法重排；仅修改标记的未来单位，出生时间不晚于传入期限。 */
QueueRevision ReplanCommitted(Snapshot& state, const Weights& weights, std::uint32_t seed);
}
