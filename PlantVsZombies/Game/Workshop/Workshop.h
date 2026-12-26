#pragma once
#include "../WeatherTypes.h"
#include <array>
#include <cstdint>
#include <deque>
#include <numeric>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "WorkshopCommissions.h"

/** 工坊的独立模拟；不访问 Board、冒险解锁或玩家存档。时间单位为游戏秒。 */
namespace Workshop {
inline constexpr int Level = -100; // 独立 Board 身份，不占用冒险、生存或小游戏编号
inline constexpr int Rows = 5; // 前线行数，与独立工厂的行数无关
inline constexpr int BaseMaxHealth = 3; // 新基地初始生命，单位：点；越线损失随基地进度保留
inline constexpr int WingColumns = 20; // 原厂区固定跨度，旧档、信号线和图纸的格位编号保持原值
inline constexpr int MaxColumns = 2 * WingColumns; // 东扩后的最大列数
inline constexpr int MaxRows = 20; // 工厂最大行数
inline constexpr int WingCells = WingColumns * MaxRows;
inline constexpr int CellCount = MaxRows * MaxColumns;

/** 厂区连续，编号按 20 列分区追加。跨区相邻、图纸平移均经行列换算，不能直接加减编号。 */
constexpr int FactoryIndex(int row, int column) {
    return column / WingColumns * WingCells + row * WingColumns + column % WingColumns;
}
constexpr int FactoryRow(int index) { return index % WingCells / WingColumns; }
constexpr int FactoryColumn(int index) { return index / WingCells * WingColumns + index % WingColumns; }
constexpr int RightCell(int index) { return FactoryIndex(FactoryRow(index), FactoryColumn(index) + 1); }
inline constexpr int MagazineCapacity = 80; // 每行弹药与维修包共用的总容量
inline constexpr int ShooterCost = 150; // 每株新增射手的阳光费用
inline constexpr int IceShooterCost = 200; // 每株寒冰射手的阳光费用
inline constexpr int ColdUnlockWave = 3; // 守住此波后开放寒冰生产线和寒冰射手
inline constexpr float CoolingEnergy = 2.0f; // 每颗普通豌豆加工为寒冰弹额外消耗的阳光
inline constexpr int FrontColumns = 9; // 前线整块草坪的列数，种植与设备选格共用
inline constexpr int MaxShootersPerLane = FrontColumns; // 旧增援入口也服从同时占格上限
inline constexpr int ExpansionCost = 250; // 每次扩建的阳光费用；宽高各增加两格，达到上限的方向停止
inline constexpr int EastWingWave = 40; // 守住第 40 波后，解锁向东延伸的厂区
inline constexpr int EastWingCost = 1500; // 每向东扩两列的阳光费用
inline constexpr float GrowPeriod = 2.5f; // 基础育豆机制造一颗豌豆的间隔，单位：秒
inline constexpr float GrowEnergy = 1.0f; // 每颗豌豆消耗的阳光能源
inline constexpr float SolarRate = 1.2f; // 基础集光器每秒产生的阳光能源
enum class Difficulty { Easy, Normal, Hard };
/** 守住这一波后提示，下一次新排兵才交给指挥官。 */
constexpr int CommanderUnlockWave(Difficulty difficulty) {
    return difficulty == Difficulty::Hard ? 60 : difficulty == Difficulty::Normal ? 80 : 90;
}

/** 每路实际消耗的攻击弹药和已发射炮数。准备期保留上波报告，不读取接线、库存或待发方案。 */
struct DefenseRecord {
    std::array<int, Rows> shots{}, cold{}, lobbed{}, rail{}, mortar{};
};
using FormationOrders = std::vector<std::array<int, 2>>; // 每组为冻结名单中的主力与配合者序号，均从零开始
inline constexpr float TransportPeriod = 0.25f; // 基础物流与电路节拍，单位：秒
inline constexpr int MaxUpgradeLevel = 3; // 每台机器或每株射手的等级上限
inline constexpr std::array<float, 3> GrowPeriods{GrowPeriod, 2.0f, 1.6f}; // 各级育豆机与冷凝机生产间隔，单位：秒/颗
inline constexpr std::array<float, 3> SolarRates{SolarRate, 1.8f, 2.4f}; // 各级集光器基础产能，单位：阳光/s
inline constexpr int EarlySolarWaves = 8; // 开局采光加成覆盖的波数
inline constexpr int EarlySolarBonusPercent = 50; // 前期各级集光器额定产量的加成百分比
inline constexpr int FullSolarCount = 6; // 全速采光名额，按等级从高到低分配给运行中的集光器
inline constexpr float ExtraSolarRatio = 0.25f; // 超过全速名额的集光器产能比例
inline constexpr std::array<int, 3> StoreCapacities{60, 120, 200}; // 各级弹药仓容量，单位：颗
inline constexpr std::array<float, 3> ShooterCooldowns{1.5f, 1.2f, 0.9f}; // 各级射手基础冷却，单位：秒；索敌与动画同比例提速
inline constexpr std::array<int, 3> UpgradeWaves{0, 2, 5}; // 达到对应等级前必须守住的累计波次
enum class Machine { Empty, Solar, Grower, Belt, Splitter, Store, Feeder,
    Switch, EnemySensor, StockSensor, And, Or, Not, Timer, Latch, Cooler,
    SporeGrower, MelonGrower, SalvagePort, Recycler, Counter, Cannon, PowerBox, RepairAssembler, PressureGrower,
    DelayRelay, Pulse, StockRegulator, Battery, Photovoltaic, Windmill, Reactor, WellPump,
    Proximity, HealthProbe, HeavyProbe, Vacancy, FireWatch, ChargeProbe,
    Overdrive, FieldRepair, CryoStation, Replanter, Barrier, Controller, Railgun, ShockMortar, Xor, Count };
// 弹药与维修包进入前线弹仓，残骸只参与工厂物流；本版存档单独校验。
enum class Ammo { Pea, Ice, Spore, Melon, IceMelon, RepairKit, Scrap, Count };
inline constexpr int AmmoCount = static_cast<int>(Ammo::Scrap);
inline constexpr int ItemCount = static_cast<int>(Ammo::Count);
inline constexpr int ScrapPerWave = 40; // 每波全基地累计残骸掉落上限，召唤物也共用
inline constexpr float ScrapEnergy = 5; // 每份残骸完成回收获得的阳光
inline constexpr std::array<float, 3> SporePeriods{0.6f, 0.45f, 0.35f}; // 孢子培养间隔，秒/份
inline constexpr std::array<float, 3> MelonPeriods{4.0f, 3.2f, 2.5f}; // 瓜果培养间隔，秒/份
inline constexpr std::array<float, 3> RecyclePeriods{1.5f, 1.2f, 1.0f}; // 残骸回收间隔，秒/份
inline constexpr float SporeEnergy = 0.5f; // 每份孢子的阳光成本
inline constexpr float MelonEnergy = 8; // 每颗西瓜的阳光成本
inline constexpr float IceMelonEnergy = 6; // 每颗西瓜冷凝为冰瓜的额外阳光成本
inline constexpr float RepairKitEnergy = 10; // 每份维修包加工消耗的阳光，另需一份残骸
inline constexpr std::array<float, 3> RepairKitPeriods{4, 3.2f, 2.5f}; // 维修机各级生产周期，游戏秒/包
inline constexpr int MainPowerSource = -2; // 固定总站身份，不占工厂格；-1 表示未接电
inline constexpr int StarterPowerBox = FactoryIndex(2, 0); // 开局配电箱格位，位于两台集光器下方
inline constexpr int SaveVersion = 23; // v23 记录各路已展现的火力和本波、重试的编队序号
inline constexpr float SpringSquashRearm = 20.0f; // 弹簧倭瓜领到维修包后重新上弦所需的袭击秒数
inline constexpr int DeepMelonCycle = 4; // 每株深寒冰瓜实际投出几发触发一次强化
inline constexpr float DeepMelonFreeze = 1.5f; // 强化冰瓜命中可冻结目标的定身秒数
inline constexpr double BaseStorage = 1.0, BatteryStorage = 1.5; // 总站和每组接入电池的容量，kWh
inline constexpr float FactoryStep = 1.0f / 60; // 工厂模拟子步上限，亦用于单步供电预估，单位：游戏秒
inline constexpr int ReactorStartCost = 180; // 单台核电每波开机费用，阳光
inline constexpr int ReactorPipeCost = 100; // 新铺或改接一根软管的阳光费用，接回原接头免费
inline constexpr int StartingReactorKits = 4; // 每个基地一次性获赠的核电专用抢修包
inline constexpr int ReactorUnlockWave = 17; // 守住该波后开放井泵、核电和相关委托补给
inline constexpr float ReactorRepairSeconds = 4; // 战中单个接头的抢修时长，游戏秒
struct ReactorState {
    std::array<int, 2> pumps{-1, -1};
    std::array<bool, 2> loose{};
    float water = 100, temperature = 42, power = 0, elapsed = 0, load = 0;
    float faultBudget = 1, baseFaultIn = -1, grace = 0, repairLeft = 0;
    int repairing = -1, waveFault = -1;
    bool boost = false, stopped = false, wreck = false, legacyCooling = false; // 旧档已开始的波次及其重试沿用原机组
    /** 检修保留事故温度，机组须在停机的袭击中冷却后才能再次许可启动。 */
    bool NeedsCooldownBeforeStart() const;
};
void to_json(nlohmann::json& j, const ReactorState& r);
inline constexpr float TailDuration = 20; // 最后一只计划僵尸进场后至携敌收波的秒数
bool IsPowerFacility(Machine type);
bool HasSignalOutput(Machine type);
inline constexpr int LegacyMaxAssaultSpawns = 315; // v14 及更早版本每波累计最多排入的僵尸数
inline constexpr float PressureGrowerRate = 3, PressureGrowerPower = 2; // 相同等级的产能与耗电倍率
inline constexpr int HeavyGatlingCost = 600, BlazeTorchCost = 350; // 蓝图解锁后改造/种植费用，阳光
inline constexpr int HeavyGatlingVolley = 4; // 每轮预留普通弹数与实际发射数
inline constexpr int HeavyGatlingDamageMultiplier = 3, BlazeTorchDamageMultiplier = 3; // 相对于普通豌豆/经过树桩前弹丸的伤害倍率
inline constexpr int HeavyThreepeaterVolley = 3, HeavyThreepeaterDamageMultiplier = 2; // 三线整轮预留弹数、每颗普通豌豆的伤害倍率
inline constexpr float RapidMagnetRecharge = 5; // 强磁菇成功吸取后的冷却，游戏秒
inline constexpr float EmergencyCottonInterval = 2; // 急救棉花两次治疗之间的冷却，游戏秒
inline constexpr int EmergencyCottonHealing = 180; // 每个维修包的单体治疗生命值，不超过目标上限
inline constexpr float CannonChargeSeconds = 12; // 炮台从新建或上一轮齐射起充能的游戏秒数
inline constexpr float CannonShotInterval = .18f; // 一轮三发之间的游戏秒数
inline constexpr int CannonVolleySize = 3; // 每轮预留并发射的对应瓜弹数量
inline constexpr int CannonBufferPerAmmo = 6; // 每种瓜弹的缓存容量，不含已预留的齐射弹药
enum class Phase { Planning, Assault, Dead };
enum class CounterMode { Signal, Produced, Transferred };
enum class CounterOutput { Hold, Toggle };

struct Definition {
    const char* key;
    const char* name;
    const std::string& Description() const;
    int cost;
    int unlockWave;
    int capacity;
    int buildLimit = CellCount; // 全厂同类同时在场台数上限，默认仅受厂区格位限制
};
const Definition& Describe(Machine type);
Machine FindMachine(const std::string& key);
bool IsLogic(Machine type);
/** 共用库存来源与筛选规则的单门槛/双门槛检测设备。 */
bool IsStockSensor(Machine type);
/** 按整游戏秒配置时长的电路设备，配置范围 1～120 秒。 */
bool IsTimedLogic(Machine type);
bool HasDirectionalOutput(Machine type);
/** B 口选择两套方案；是否具有 A 口由 HasSignalInput 独立判断。 */
bool HasSelectionInput(Machine type);
/** 判断真实存在的信号端口；电源端口独立，不与 A/B 互换。 */
bool HasSignalInput(Machine type, int port);
const char* DirectionName(int direction);
bool CanUpgradeMachine(Machine type);
/** 可手动开关的设备；逻辑元件只允许切换开关本体。 */
bool CanSwitchMachine(Machine type);
/** 当前等级升一级的阳光费用；满级或无效等级返回 0。 */
int UpgradeCost(int baseCost, int currentLevel);
int Capacity(Machine type, int level = 1);
const char* AmmoName(int filter);
/** 生产和升级共用的周期，秒；非生产设备返回 0。 */
float ProductionPeriod(Machine type, int level);
/** 单台集光器本波满速产量（阳光/s），计入开局加成，未计全厂名额衰减和委托词条。 */
float SolarCollectorRate(int level, int completedWaves);
Ammo ProducedItem(Machine type);
/** 额定加工功率；集光器、物流、电路与炮台为零，升级后单位产品更省电。 */
float RatedPower(Machine type, int level = 1);
inline constexpr float StandbyPowerRatio = .15f; // 缺料、满仓或缺阳光时的待机功率比例
inline constexpr std::array<int, 6> GridUnlockWaves{0, 2, 5, 8, 14, 22}; // 电网等级的累计守住波次
inline constexpr std::array<float, 6> GridCapacities{12, 16, 24, 36, 48, 60}; // 各级电网同时可提供的加工功率
inline constexpr std::array<int, 6> GridCosts{0, 225, 450, 750, 1125, 1500}; // 购买目标电网等级的阳光费用，首版报价统一提高至 1.5 倍
int UnlockedGridLevel(int completedWaves);
struct PowerInfo {
    float capacity = 0, demand = 0, speed = 1, generation = 0, supplied = 0; // 全部功率为 kW
    float nuclear = 0; // 计入总发电的核电功率，kW
    int reactors = 0, online = 0; // 全厂机组数与实际发电数，准备期显示许可并网数
};
/** 总站账单。加工负载按模拟步积分，支援在实际扣电时入账，间歇耗电不会被瞬时读数漏掉。 */
struct PowerMeter {
    static constexpr int Window = 10; // 观察最近约 10 个游戏秒的储电变化
    double elapsed = 0, peakDemand = 0, shortageSeconds = 0;
    double pulse = 0, peakPulse = 0; // 本秒与单秒最大直接扣电，kWh
    std::map<Machine, double> direct; // 按设备分类的本波直接扣电，kWh
    std::deque<double> balances{0.0}; // 各整秒起点的累计电池净变化，kWh
    bool partial = false; // 旧存档有总额但无分项，不能将旧的支援误算成加工用电
    double DirectKwh() const;
    double SampleSeconds() const;
    void Advance(float dt, const PowerInfo& power, double balance);
    nlohmann::json Save() const;
    void Read(const nlohmann::json& data, double used);
};
struct BranchPower {
    float demand = 0, allocated = 0, speed = 0;
    bool connected = false, enabled = false, priority = false;
};
struct PowerNetwork {
    PowerInfo total;
    std::array<BranchPower, CellCount> branches{};
};

constexpr bool IsProbe(Machine type) { return type >= Machine::Proximity && type <= Machine::ChargeProbe; }
constexpr bool IsArtillery(Machine type) { return type == Machine::Railgun || type == Machine::ShockMortar; }
constexpr bool IsSupport(Machine type) { return (type >= Machine::Overdrive && type <= Machine::Barrier) || IsArtillery(type); }
constexpr bool IsFieldDevice(Machine type) { return IsProbe(type) || IsSupport(type) || type == Machine::Controller; }
constexpr bool UsesPlantSlot(Machine type) {
    return type == Machine::HealthProbe || type == Machine::Vacancy || type == Machine::Replanter || type == Machine::Controller;
}
enum class Retrofit { None, Passive, Wired };
inline constexpr int RetrofitWave = 20; // 开放前线分支改装所需守波数
inline constexpr int RetrofitCost = 1200; // 每次改装或换装花费的阳光
inline constexpr float OverdriveFactor = 1.6f; // 支援站射速倍率
inline constexpr float WiredBurstFactor = 1.5f; // 机枪电控爆发倍率
inline constexpr float ArmorFactor = 1.5f; // 南瓜头与冰仓坚果常规改装生命倍率
inline constexpr float WideSplashFactor = 2.f; // 改装冰瓜的横向溅射宽度倍率
inline constexpr int FieldRepairHealth = 1000; // 紧急维修站每包治疗单株的生命值
inline constexpr int WiredRepairHealth = 1500; // 电控坚果单次电力修复量
inline constexpr double ControlKwh = .15; // 控制器成功触发一次的储电消耗，kWh
inline constexpr float ControlCooldown = 15.f; // 每株电控改装触发冷却，游戏秒
inline constexpr float ControlDuration = 5.f; // 电控超频、护盾持续秒数
struct SupportSpec { double kwh; float cooldown, duration; };
const SupportSpec& Support(Machine type);
inline constexpr int RailgunDamage = 9600; // 磁轨重炮单次基础伤害，仍走目标护甲与单击限伤
inline constexpr int MortarDamage = 760; // 震荡榴炮范围内每名目标的基础伤害
inline constexpr float MortarRadius = 1.5f; // 落点向左右各覆盖的格宽
inline constexpr int MortarMinTargets = 8; // 震荡榴炮默认自动开火门槛，按每次实际覆盖的敌人数
inline constexpr int MortarMaxTargets = 100; // 每发破片最多命中的目标数，同时限制可设的开火门槛
inline constexpr int HeavyEnemies = -1, EliteEnemies = -2, AnyEnemy = -3; // 负值表示目标组，非负值为稳定 ZombieType
struct FieldTarget {
    int column = 5; // 前线列，从 0 起
    bool shell = false;
    int species = -1; // 补种绑定的稳定 PlantType；血量检测可绑定同路某品种
    bool disarmed = false; // 玩家铲除后停用原补种委托
    bool pending = false; // 已按信号补回基础株，后续升级不会因空格警报解除而中断
    bool bound = false; // 控制器在明确指定植物前不发指令
    bool observed = false; // Board 最近一次采样，下一拍由电路读取
    std::array<int, 2> enemies{HeavyEnemies, HeavyEnemies}; // 重型敌情器只读第一项，磁轨重炮由 B 选择方案
};

struct Cell {
    Machine type = Machine::Empty;
    int level = 1;
    int direction = 0;
    int powerSource = -1; // 配电箱只能接总站；耗电机器只能接一个配电箱
    FieldTarget field;
    int stock = 0;
    int iceStock = 0;
    int route = 0;
    int filter = -1; // -1 混合，0 普通，1 寒冰；筛选分流器把匹配弹种送向右侧
    bool iceNext = false; // 保留旧档兼容投影；物流轮询由 nextItem 持有
    std::array<int, ItemCount - 2> extraStock{};
    std::array<int, AmmoCount> returnedStock{}; // 各弹种库存中已配送过的数量，残骸不能退料
    int nextItem = 0, recipe = 0; // recipe: 冷凝机 0 冰豌豆，1 冰瓜
    int plan = 0; // 未连接选择口时使用的手动方案，0/1；冷凝机 recipe 保留当前在制品身份
    int route2 = 0, filter2 = -1; // 装填口/炮台的第二套目标路线与弹种
    bool strictSplit = false, processing = false; // 严格选路；冷凝机当前已有一份正在加工
    int paidCost = 0; // 累计实际建造/升级支出，调价后拆除仍按原支付额退款
    CounterMode counterMode = CounterMode::Signal;
    CounterOutput counterOutput = CounterOutput::Hold;
    std::array<std::uint64_t, ItemCount> producedItems{}, transferredItems{};
    std::uint64_t counterObserved = 0; // 已读取的来源累计量，切来源/筛选或复位时重新对齐
    int volleyRemaining = 0, volleyRoute = 0;
    Ammo volleyAmmo = Ammo::Melon; // 一轮齐射锁定路线与弹种，选择口变化留到下一轮
    float volleyClock = 0;
    int count = 0;
    bool previousInput = false;
    std::array<int, 2> inputs{ -1, -1 };
    int setting = 10;
    int upperSetting = 40; // 库存调节器的停工上限；setting 为开工下限，须严格小于本值
    float clock = 0; // 本机计时，单位游戏秒；支援设备记录剩余冷却，与路线和目标无关
    bool signal = false;
    bool manual = true;
    bool alternate = false;
    float SupportRemaining() const { return IsSupport(type) ? clock : 0.f; }
    /** 开波时只有接入总站且获准启动的核电站才收取费用。 */
    bool IsScheduledReactor() const { return type == Machine::Reactor && manual && powerSource == MainPowerSource; }
    int TotalStock() const { return stock + iceStock + std::accumulate(extraStock.begin(), extraStock.end(), 0); }
    int& Inventory(Ammo type) { return type == Ammo::Pea ? stock : type == Ammo::Ice ? iceStock : extraStock.at(static_cast<int>(type) - 2); }
    int Inventory(Ammo type) const { return type == Ammo::Pea ? stock : type == Ammo::Ice ? iceStock : extraStock.at(static_cast<int>(type) - 2); }
    /** 从已有库存取货，同种物料优先取退料，返回其中已配送的数量。 */
    int TakeStock(Ammo type, int amount);
    /** 调用方已预留容量，退料标记随物流和冷凝加工保留。 */
    void AddStock(Ammo type, int amount, int returned);
};
/** 端口字母表示身份，具体用途随设备而变；正式界面和独立练习共用。 */
std::string PortLabel(const Cell& cell, int port);
/** 接线前显示该输入的含义，未接线时显示设备自身的默认行为。 */
const char* PortAction(const Cell& cell, int port);
const char* UnwiredAction(const Cell& cell, int port);
/** 计量线传递物料数量，不能用来源的布尔输出解释这条线。 */
inline bool ReadsQuantity(const Cell& cell, int port) {
    return port == 0 && (IsStockSensor(cell.type) || (cell.type == Machine::Counter && cell.counterMode != CounterMode::Signal));
}
/** 仅用于布尔信号。电源、自动模式和物料读数各自显示真实状态。 */
const char* SignalName(bool signal);
struct Lane {
    int ammo = 0;
    int iceAmmo = 0;
    int plainQuota = 60; // 总弹仓 80 颗，剩余额度预留给寒冰弹；调额不销毁已有库存
    int shooters = 1;
    int iceQuota = 20;
    std::array<int, AmmoCount - 2> extraAmmo{}, extraQuota{};
    int TotalStock() const { return ammo + iceAmmo + std::accumulate(extraAmmo.begin(), extraAmmo.end(), 0); }
    int& Inventory(Ammo type) { return type == Ammo::Pea ? ammo : type == Ammo::Ice ? iceAmmo : extraAmmo.at(static_cast<int>(type) - 2); }
    int Inventory(Ammo type) const { return type == Ammo::Pea ? ammo : type == Ammo::Ice ? iceAmmo : extraAmmo.at(static_cast<int>(type) - 2); }
    int& Quota(Ammo type) { return type == Ammo::Pea ? plainQuota : type == Ammo::Ice ? iceQuota : extraQuota.at(static_cast<int>(type) - 2); }
    int Quota(Ammo type) const { return type == Ammo::Pea ? plainQuota : type == Ammo::Ice ? iceQuota : extraQuota.at(static_cast<int>(type) - 2); }
};
/** 下一次首发的波次和兵种名称，wave 为 0 表示没有后续首发。 */
struct ThreatPreview { int wave = 0; std::string names; };

/** 当前出料口的只读诊断；ready 表示目标此刻可接收，不预留容量或推进物流。 */
struct OutputInfo {
    int target = -1;
    bool ready = false;
    std::string message;
};

bool ValidField(const Cell& cell);
/** 仅判断信号来源与目标端口是否相容。施工图、手工接线和读档共用，不含当前波次限制。 */
bool SignalCompatible(Machine source, const Cell& target, int port);
/** 施工图只含相对格、机器配置和内部引用；任何物资和运行进度都留在原基地。 */
struct LayoutPart {
    int offset = 0;
    Cell config;
    std::array<int, 2> pumps{-1, -1};
};
struct Layout {
    int width = 0, height = 0;
    std::vector<LayoutPart> parts;
    nlohmann::json Save() const;
    static Layout Read(const nlohmann::json& data);
};
inline constexpr int LayoutSlots = 8; // 玩家施工方案库的槽位数
nlohmann::json ReadLayoutLibrary(const nlohmann::json& document);
enum class Batch { Upgrade, Maximize, Start, Stop, Connect, Remove };
struct Quote {
    int count = 0, skipped = 0, cost = 0, cargo = 0;
    std::string error;
    bool Ready() const { return count > 0 && error.empty(); }
};

class World {
public:
    World();
    /** 全厂已放置的台数，含待机、冷却中的机器。拆除即腾出名额。 */
    int BuiltCount(Machine type) const;
    /** 单建与图纸共用的在场上限检查，空串表示本次数量可放置。 */
    std::string BuildLimitReason(Machine type, int additional = 1) const;
    /** 建造预览与正式事务共用的只读检查，包含格位、占用、方向、解锁、在场上限及阳光资格。 */
    bool CanBuild(int index, Machine type, int direction) const;
    /** 玩家建造事务；拒绝时状态和资源不变。 */
    bool Build(int index, Machine type, int direction);
    bool Remove(int index);
    int RemoveRefund(int index) const;
    /** 升级保留库存、线路和生产周期完成比例；失败不扣费。 */
    bool Upgrade(int index);
    bool CanBuyUpgrade(int baseCost, int currentLevel) const;
    /** 共享的升级付款事务；射手自身拥有并保存等级。 */
    bool BuyUpgrade(int baseCost, int currentLevel);
    bool Rotate(int index);
    /** 框选按两对角格界定，核电站左右格归为一台。只在整笔可提交时写入。 */
    std::vector<int> SelectedMachines(int first, int last) const;
    Layout CaptureLayout(int first, int last) const;
    Quote BatchQuote(int first, int last, Batch action, int box = -1) const;
    bool ApplyBatch(int first, int last, Batch action, int box = -1);
    /** 图纸总价按新基地当前解锁与免费次数估算；指定落点后再检查边界和占用。 */
    Quote LayoutQuote(const Layout& layout) const;
    Quote PasteQuote(const Layout& layout, int origin) const;
    bool Paste(const Layout& layout, int origin);
    /** 按受纳能力退回单一弹种，未退数量继续留在前线；不产生配送或生产业绩。 */
    int ReturnAmmo(int row, Ammo item, int store, bool commit);
    /** 设置前线检测或联动目标；设置不推进电路或补种。 */
    bool SetFieldTarget(int index, int column, bool shell, int species = -1);
    /** 只改变监测/点名目标，不清除已付费设备的冷却。 */
    bool SetEnemyTarget(int index, int plan, int enemy);
    void SampleProbe(int index, bool high);
    void ObserveShot(int row);
    float QuietSeconds(int row) const { return mQuiet.at(row); }
    /** 铲除撤销同格同层委托，人工种植仅取消等待中的逐级升级。 */
    void InterruptReplant(int row, int column, bool shell, bool shovel);
    void ContinueReplant(int index, bool pending);
    bool CanDischarge(double kwh) const;
    bool Discharge(Machine source);
    /** Board 确认支援生效后按工厂格扣电，只启动这台设备的冷却，持续效果留在当时的目标路线。 */
    bool CommitSupport(int index);
    /** 下一台同类设备将接续的冷却秒数，仅查询，不占用记录。 */
    float RebuildCooldown(Machine type) const;
    float OverdriveRemaining(int row) const;
    float BarrierRemaining(int row) const;
    bool PoweredSignal(int index) const;
    bool Connect(int source, int target, int input);
    bool CanConnect(int source, int target, int input) const;
    bool CanConnectPower(int source, int target) const;
    /** 改线/断线均保留缓存与进度，拆除来源时自动断开引用。 */
    bool ConnectPower(int source, int target);
    /** 按本步可用电量配电；预览机器假定满负荷接入普通支路。 */
    PowerNetwork Distribution(float seconds = FactoryStep, Machine preview = Machine::Empty) const;
    /** 总站交易仅在准备期开放；按本次可容纳并可负担的实际电量扣费。 */
    bool BuyElectricity(double requested);
    double Purchasable(double requested) const;
    int ElectricityPrice() const;
    double StorageCapacity() const;
    double StoredElectricity() const { return mStoredKwh; }
    float TailRemaining() const { return mTailRemaining; }
    /** 从 Board 实况或公开预报派生的单位出力；只用于当前模拟或准备期预览。 */
    void SetPowerWeather(RainIntensity rain, TyphoonStrength wind);
    float UnitGeneration(Machine type) const;
    int ReactorStartTotal() const;
    const ReactorState& ReactorAt(int index) const { return mReactors.at(index); }
    /** 返回仍被许可但无法启动的机组格，供开波事务与提示共用；-1 表示可开波。 */
    int BlockedReactorStart() const;
    bool ReactorHeldAtNormal(int index) const;
    float ReactorShockRemaining(int origin) const;
    int ReactorKits() const { return mReactorKits; }
    /** 准备期选择井泵，其中 -1 表示拆管；接回脱落接头用 ServicePipe。 */
    bool ConnectPipe(int index, int pipe, int pump);
    bool ServicePipe(int index, int pipe);
    /** 准备期可免费接回的原接头（机组格、零基管号）；停机机组也需要冷却。 */
    std::vector<std::pair<int, int>> LooseReactorPipes() const;
    bool SetReactorMode(int index, int mode); // 0 常规、1 超载、2 本波紧急停机
    bool RestoreReactor(int index);
    std::string ReactorAlert() const;
    std::array<unsigned, 2> ReactorAlarmCounts() const { return mReactorAlarms; }
    int FootprintOwner(int index) const;
    double WaveConsumption() const { return mUsedKwh; }
    double WaveGeneration() const { return mGeneratedKwh; }
    double WaveSpill() const { return mSpilledKwh; }
    double WaveBalance() const { return mGeneratedKwh - mUsedKwh - mSpilledKwh; }
    double RecentBalance() const { return WaveBalance() - mMeter.balances.front(); }
    const PowerMeter& Meter() const { return mMeter; }
    float MachineSpeed(int index) const;
    /** 修复的资源预检与原子付款；任一资源不足时均不扣除。 */
    bool CanRepair(int row, float sunCost) const;
    bool SpendRepair(int row, float sunCost);
    bool ItemUnlocked(int item) const;
    bool Configure(int index);
    /** plan 为 -1 时编辑当前生效方案，0/1 时明确编辑指定方案。 */
    bool SetRoute(int index, int row, int plan = -1);
    bool SetFilter(int index, int filter, int plan = -1);
    bool SetPlan(int index, int plan);
    bool SetStrictSplit(int index, bool strict);
    /** 计量配置改变会清零并对齐来源累计量；不兼容的 A 来源自动断开，不补算旧产出。 */
    bool SetCounterMode(int index, CounterMode mode);
    bool SetCounterOutput(int index, CounterOutput output);
    bool SetSetting(int index, int setting);
    /** 原子修改库存调节器上限；拒绝小于等于下限的配置，不改变输出保持状态。 */
    bool SetUpperSetting(int index, int setting);
    /** 当前逻辑时刻的控制选择；不推进机器或信号。 */
    int ActivePlan(int index) const;
    int ActiveRoute(int index) const;
    int ActiveFilter(int index) const;
    /** Board 先确认合法目标再预留一轮；手动请求只绕过待机/运行口，不绕过冷却和库存。 */
    bool BeginCannonVolley(int index, bool manualRequest = false);
    bool CannonShotReady(int index) const;
    /** 真实弹丸创建成功后消费一个预留名额，同时登记出库计数。 */
    void CommitCannonShot(int index);
    bool SetQuota(int row, int plainQuota);
    /** 修改一种弹药配额，优先从最大其他配额转移；不销毁既有库存，总配额固定为弹仓容量。 */
    bool SetAmmoQuota(int row, Ammo type, int quota);
    /** 首次部署一种弹药消费者时，若当前配额为零，自动从其他配额拨出空间。 */
    void EnsureAmmoQuota(int row, Ammo type);
    bool SetRecipe(int index, int recipe);
    bool SpendEnergy(double amount);
    void RefundEnergy(double amount);
    /** 真实战斗死亡；同一稳定 ID 在本波只领一次收益，匿名 ID 仅供独立模型夹具。 */
    void RecordKill(int zombieID = -1);
    int PendingScrap() const { return mPendingScrap; }
    int WaveScrap() const { return mWaveScrap; }
    bool AddShooter(int row, bool ice = false);
    int NextExpansionCost() const { return mColumns < WingColumns ? ExpansionCost : EastWingCost; }
    bool CanExpand() const;
    bool Expand();
    /** 启动条件通过后，按玩家选择接回水管，再建立波前检查点和扣费。 */
    bool StartAssault(bool reconnectPipes = false);
    /** 生成重试的准备期文档，保留本波原名单和抽取后的随机状态，直至重新开波。 */
    nlohmann::json RetryDocument() const;
    /** 败局恢复开战前基地；不清空解锁、不重播已经结算的奖励。 */
    bool Retry();
    /** 真实 Board 提交的前线观测，仅用于库存器、敌情器和 UI；不模拟实体。 */
    void ObserveFrontline(const std::array<int, Rows>& enemies, const std::array<int, Rows>& shooters);
    bool ReserveAmmo(int row, Ammo type = Ammo::Pea, int count = 1);
    /** 截断本路后续配送，不扣弹仓和在途库存；再次命中只刷新时长。 */
    void CutSupply(int row);
    float SupplyCutRemaining(int row) const { return mSupplyCut.at(row); }
    void RecordShot(Ammo type = Ammo::Pea) { ++mFired; if (type == Ammo::Ice) ++mIceFired; }
    int NextSpawnRow() const;
    /** 只供正式排兵在 CommitSpawn 前查询；技能召唤和读档不额外应用精英倍率。 */
    float NextEliteHealthMultiplier() const;
    void CommitSpawn();
    void CompleteAssault();
    void RecordBreach();
    int RemainingSpawns() const { return mRemainingSpawns; }
    int Spawned() const { return mSpawned; }
    int NextSpawnType() const { return mSpawned < static_cast<int>(mAssaultTypes.size()) ? mAssaultTypes[mSpawned] : 0; }
    /** 新基地设置独立随机流，恢复档案不调用。 */
    void SeedBase(std::uint32_t seed, Difficulty difficulty = Difficulty::Normal);
    Difficulty BaseDifficulty() const { return mDifficulty; }
    bool SetOptionalSiege(bool enabled);
    /** 从开波前随机状态预报；已排兵的袭击及同条件重试只读取原名单。 */
    EliteSchedule ScheduledElites(int wave, Challenge challenge) const;
    std::string EliteForecast(int wave, Challenge challenge) const;
    /** 准备期预告本波配合者。战中只读已提交的名单，下一波要等本波战况结算后再报。 */
    std::string FormationForecast(int wave, Challenge challenge) const;
    /** 接单和开波预告共用实际排期，含参与路线与两段攻坚的只数。 */
    std::string AssaultForecast(int wave, Challenge challenge) const;
    /** 当前或未来委托返回排期预览，历史委托返回实际记录，缺失的历史返回空值。 */
    std::optional<CommissionAssault> CommissionSchedule(const Commission& commission) const;
    std::string AssaultForecast(int wave, const CommissionAssault& schedule) const;
    bool FocusedLane(int row) const;
    /** 工厂与前线共用的简短波型和当前攻坚段。 */
    std::string AssaultStatus() const;
    bool OptionalSiege() const { return mOptionalSiege; }
    const char* DifficultyName() const;
    /** 推进经营模拟，返回本次是否提交过新的物流/电路采样。 */
    bool Tick(float seconds);
    /** 每台补种机各有一套种植冷却。-1 表示玩家手种，准备期停表并清除种植冷却。 */
    float PlantCooldown(const std::string& key, int replanter = -1) const;
    void StartPlantCooldown(const std::string& key, float seconds, int replanter = -1);
    /** 当前库存或真实上游来料与接收配置不符时的只读说明；不丢料或自动改方案。 */
    std::string MaterialWarning(int index) const;
    /** 预览装填口及其上游运输带/分流器的异种旧料；遇到生产机、仓库即停止追溯。 */
    std::array<int, ItemCount> ObsoleteCargo(int index) const;
    /** 玩家明确确认后丢弃预览范围内的异种旧料；不改方案、生产进度或前线库存。 */
    bool ClearObsoleteCargo(int index);
    /** 当前启用集光器的合计产率，包含全速名额与超额衰减；准备期仅作开波预估。 */
    float SolarProduction() const;
    /** 只读解释当前接线、选择方案及阻塞原因，不推进信号或修改配置。 */
    std::vector<std::string> Explain(int index) const;
    void Reset();
    /** 独立 schema 文档含当前局面和本次袭击前检查点。 */
    nlohmann::json Save() const;
    /** 完整预检后提交；坏档/未来版本返回 false，保持当前对象不变。 */
    bool Load(const nlohmann::json& document, std::string& error);
    nlohmann::json Inspect() const;
    /** 真人试玩每秒采样的基地与波次摘要，跳过工厂格子及完整存档序列化。 */
    nlohmann::json InspectSummary() const;
    std::string Status(int index) const;
    /** 准备阶段也可检查线路；side 仅用于分流器相对右侧的出口。 */
    OutputInfo InspectOutput(int index, bool side = false) const;
    bool Unlocked(Machine type) const;
    int BuildCost(Machine type) const;
    /** 波中接单绑定下一场完整袭击，准备期接单绑定即将开始的袭击。 */
    int NextCommissionWave() const { return mCompletedWaves + (mPhase == Phase::Assault ? 2 : 1); }
    /** 目标波计划新出兵数，不含留场及召唤的僵尸。 */
    int PlannedSpawnCount(int wave, Challenge challenge) const;
    /** 已锁定的本波按实际名单预告，后续波按首发表预告。 */
    ThreatPreview NextThreatPreview() const;
    bool AcceptCommission(int offer);
    bool AbandonCommission(int active);
    bool ClaimCommission(int active);
    Commissions& Tasks() { return mCommissions; }
    const Commissions& Tasks() const { return mCommissions; }
    Challenge WaveChallenge() const { return mWaveChallenge; }
    /** 准备期显示已接下一波效果，开波后只读冻结配置，放弃也不会撤销。 */
    const ChallengeDefinition& ChallengeRules() const {
        return DescribeChallenge(mPhase == Phase::Planning ? mCommissions.ChallengeForWave(mCompletedWaves + 1) : mWaveChallenge);
    }
    bool Enabled(int index) const;
    /** 加工电源开关；与 A 口取 AND，关机保留原料、成品和加工进度。 */
    bool SetMachineRunning(int index, bool running);

    int GridLevel() const { return mGridLevel; }
    bool LegacyAssault() const { return mLegacyAssault; }
    /** 准备期按当前布局预估开波后的供需；旧袭击沿用已购电网容量。 */
    PowerInfo Power() const;
    PowerInfo PowerAfterBuild(Machine type) const;
    float MachinePower(int index) const;
    /** 新波第三波起分三段主攻；返回 0-based 路线，均匀波或旧袭击返回 -1。 */
    int FocusRoute(int stage) const;
    int AssaultStage() const;
    int StageSpawnEnd(int stage) const;
    const std::vector<Cell>& Cells() const { return mCells; }
    const std::array<Lane, Rows>& Lanes() const { return mLanes; }
    const std::array<int, Rows>& EnemyCounts() const { return mEnemyCounts; }
    Phase State() const { return mPhase; }
    int CompletedWaves() const { return mCompletedWaves; }
    int Columns() const { return mColumns; }
    int FactoryRows() const { return mRows; }
    /** 未东扩时只访问原厂区，存档也保持原有长度。 */
    int FactorySlots() const { return mColumns <= WingColumns ? WingCells : CellCount; }
    int Health() const { return mHealth; }
    double Energy() const { return mEnergy; }
    int Produced() const { return mProduced; }
    int Fired() const { return mFired; }
    /** 首次送达前线的累计件数，退料回填只增加设备的实际输送量。 */
    int Delivered() const { return mDelivered; }

private:
    std::vector<int> CargoCleanupCells(int index) const;
    std::array<float, Rows> mOverdrive{}, mBarrier{}, mQuiet{}, mSupplyCut{};
    using PlantTimers = std::map<std::string, float>;
    struct RemovedSupport {
        float remaining = 0; // 机身剩余冷却，游戏秒
        PlantTimers plants; // 拆除补种机时连同其各品种余时一起保留
    };
    std::map<Machine, std::vector<RemovedSupport>> mRemovedSupport;
    void TickCooldowns(float seconds, bool endWave = false);
    std::vector<Cell> mCells; // 固定 CellCount 格，避免大厂区及读档候选对象占用 Windows 线程栈
    std::array<Lane, Rows> mLanes{};
    std::array<int, Rows> mEnemyCounts{};
    PlantTimers mPlantCooldowns; // 手动种植按品种共享
    std::map<int, PlantTimers> mReplantCooldowns; // 仅记录仍有种植冷却的机器，不随绑定目标或图纸复制
    std::map<int, ReactorState> mReactors;
    std::map<int, float> mReactorShocks; // 事故左格及剩余游戏秒，独立于地块上当前的设备
    int mReactorKits = StartingReactorKits;
    std::uint32_t mReactorRandom = 1;
    std::array<unsigned, 2> mReactorAlarms{}; // 本地演出边沿：高温预警、炸炉；读档不重放
    float ReactorRandom();
    void StartReactors();
    void TickReactors(float dt, const PowerNetwork& network);
    void SaveReactors(nlohmann::json& cells) const;
    void ReadReactors(const nlohmann::json& cells);
    bool Shocked(int index) const;
    std::set<int> mRewardedZombieIDs; // 本波已结算击杀收益的实体，时间锚复活不返还奖励资格
    Difficulty mDifficulty = Difficulty::Normal;
    bool mOldSchedule = false; // 迁移时保留已开始袭击及波前重试的编成和时序
    bool mOptionalSiege = false; // 简单基地仅本波主动选择围攻
    Commissions mCommissions;
    Challenge mWaveChallenge = Challenge::None;
    Phase mPhase = Phase::Planning;
    int mColumns = 10, mRows = 10, mHealth = BaseMaxHealth, mCompletedWaves = 0;
    int mRemainingSpawns = 0, mSpawned = 0;
    std::uint32_t mSpawnRandom = 0xA341316Cu;
    std::vector<int> mAssaultTypes;
    DefenseRecord mDefense;
    /** 按已消耗的攻击弹药及其锁定路线记录本波火力。 */
    void RecordAttackAmmo(int row, Ammo type, int count);
    FormationOrders mFormations;
    struct AssaultRoster {
        Challenge challenge;
        bool optionalSiege;
        std::uint32_t randomAfter;
        std::vector<int> types;
        FormationOrders formations;
    };
    std::optional<AssaultRoster> mRetryRoster;
    mutable std::optional<AssaultRoster> mPreviewRoster; // 只缓存同一准备期的最后一份预告，正式开波时移交名单
    void PrepareRoster(Challenge challenge) const;
    bool CanReuseRoster(Challenge challenge) const;
    int mGridLevel = 1; // 历史已购电网等级折算为总站的永久储电扩容
    PowerMeter mMeter;
    double mStoredKwh = BaseStorage, mUsedKwh = 0, mGeneratedKwh = 0, mSpilledKwh = 0;
    float mSolarKw = 24, mWindKw = 6; // Board 天气的只读派生缓存，不单独存档
    float mTailRemaining = TailDuration;
    bool mLegacyAssault = false; // 旧档未结束的一波及其重试保留原产速/出怪，首次结算后取消
    int mProduced = 0, mFired = 0, mDelivered = 0;
    int mProcessed = 0, mIceFired = 0;
    int mPendingScrap = 0, mWaveScrap = 0, mRecycled = 0;
    double mEnergy = 300;
    float mTransportClock = 0, mSpawnClock = 0;
    nlohmann::json mCheckpoint;
    bool Valid(int index) const;
    bool CanProcess(int index) const;
    int Neighbor(int index, int direction) const;
    void TransportStep();
    bool Accepts(const Cell& cell, Ammo type) const;
    bool CanCountSource(int source, CounterMode mode) const;
    int SelectedPlan(const Cell& cell) const;
    std::uint64_t CounterSourceTotal(const Cell& counter) const;
    void ResetCounterObservation(Cell& counter);
    nlohmann::json SaveState() const;
    void ReadState(const nlohmann::json& state);
};
}
