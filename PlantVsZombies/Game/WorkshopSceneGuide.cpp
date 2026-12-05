#include "WorkshopScene.h"
#include "Workshop/WorkshopGuide.h"
#include "../GameApp.h"
#include "../Logger.h"
#include <algorithm>
#include <cmath>
#include <format>

namespace {
constexpr int kContentsRows = 8; // 每页目录条目数，避免长目录越出弹窗
const glm::vec4 kPaper{240, 230, 191, 255}; // 图解纸面颜色
const glm::vec4 kInk{62, 54, 36, 255}; // 正文颜色
const glm::vec4 kGreen{59, 102, 47, 255}; // 标题与物料箭头颜色
using M = Workshop::Machine;
int Topic(M type) { return static_cast<int>(type); }
int PlantTopic(PlantType type) {
    for (size_t i = 0; i < Workshop::Plants.size(); ++i) if (Workshop::Plants[i].type == type) return Workshop::PlantGuideBase + static_cast<int>(i);
    return 0;
}
std::string TopicName(int topic) {
    if (topic == Workshop::ReactorServiceGuide) return "核电抢修与换波";
    if (topic == Workshop::PowerGuide) return "电力与手动调度";
    if (topic == Workshop::DispatchGuide) return "电路自动调度";
    if (topic == Workshop::FocusGuide) return "主攻路线预告";
    if (topic == Workshop::CommissionGuide) return "戴夫委托与蓝图";
    if (topic == -1) return "全基地阳光";
    if (topic == -2) return "击杀残骸";
    if (topic == -3) return "电源总站";
    if (topic == 0) return "第一条生产线";
    if (topic >= Workshop::PlantGuideBase) return Workshop::Plants[topic - Workshop::PlantGuideBase].name;
    return Workshop::Describe(static_cast<M>(topic)).name;
}
void Label(const std::string& text, float x, float y, int size = 16, glm::vec4 color = kInk) {
    GameAPP::GetInstance().DrawText(text, Vector(x, y), color, ResourceKeys::Fonts::FONT_FZCQ, size);
}
struct Node { int topic; Vector pos; std::string label{}; };
struct Edge { int from, to; bool wire = false; std::string label{}; };
struct Lesson {
    std::string purpose;
    std::array<std::string, 3> steps;
    std::string tip, example;
    std::vector<Node> nodes;
    std::vector<Edge> edges;
};
/** 示意图表达连接关系，不伪造经营实体；绿色箭头表示物料，蓝/橙线及字母表示端口。 */
void Chain(Lesson& lesson, std::initializer_list<int> topics, bool wires = false) {
    const float step = topics.size() > 1 ? 580.0f / (topics.size() - 1) : 0;
    for (int topic : topics) {
        const int i = static_cast<int>(lesson.nodes.size());
        lesson.nodes.push_back({topic, Vector(355 + step * i, 402), {}});
        if (i) lesson.edges.push_back({i - 1, i, wires, wires ? "接 A 口" : ""});
    }
}
void Gate(Lesson& lesson, M gate, M first, M second) {
    lesson.nodes = {{Topic(first), Vector(355, 366), {}}, {Topic(second), Vector(355, 458), {}},
        {Topic(gate), Vector(635, 411), {}}, {Topic(M::PowerBox), Vector(915, 411), {}}};
    lesson.edges = {{0, 2, true, "A"}, {1, 2, true, "B"}, {2, 3, true, "接 A 口"}};
}
Lesson Explain(int topic, bool circuits) {
    Lesson lesson;
    if (topic == Topic(M::WellPump)) {
        lesson.purpose = "井泵从庭院地下取水。管路越多，共用一口井的流量越紧。";
        lesson.steps = {"1. 建一口井，用配电箱给井泵供电。", "2. 双击核电站选水源，再点管口铺设软管。", "3. 满供电时，一根管可维持常规档，两根可支撑超载。"};
        lesson.tip = "多台机组共用井泵时要分水。水量开始下降时，检查井泵供电和其他支路。";
        lesson.example = "配电箱给井泵送电，井泵经软管给机组供水。";
        Chain(lesson, {Topic(M::PowerBox), topic, Topic(M::Reactor)});
        lesson.edges[0].label = "接电"; lesson.edges[1].label = "软管"; return lesson;
    }
    if (topic == Topic(M::Reactor)) {
        lesson.purpose = "机组横占两格。接入总站，准备期许可开机，每波花180阳光。";
        lesson.steps = {"1. 双击机组接水。常规96 kW，超载可升至160 kW。", "2. 留意水位和温度。持续超载更易脱管，缺水会过热。", "3. 一根好管可维持常规档；危险时急停，本波退出发电。"};
        lesson.tip = "高温信号可接 B 口自动降档。过热炸毁机组会震停周边加工设备，准备期可检修机体。";
        lesson.example = "收波时的水量和温度原值带入下一波。详见「核电抢修与换波」。";
        Chain(lesson, {Topic(M::WellPump), topic}); lesson.edges[0].label = "冷却水"; return lesson;
    }
    if (topic == Workshop::ReactorServiceGuide) {
        lesson.purpose = "全基地共用抢修包。初始4包，之后从标有核电包的委托领取。";
        lesson.steps = {"1. 战中点坏管抢修，耗1个核电包。开关接 A 可自动抢修。", "2. 收波后点脱落接头免费接回，也可留到下波。", "3. 准备期水量、机组温度停在原值，开波后才继续变化。"};
        lesson.tip = "炸炉检修后保留水温。接通井泵，让机组停机一波补水冷却，再许可启动。";
        lesson.example = "例如收波时水量38%、温度76°C，免费接好水管，下波仍从38%、76°C起步。";
        Chain(lesson, {Topic(M::Switch), Topic(M::Reactor)}, true); lesson.edges[0].label = "A 抢修许可"; return lesson;
    }
    if (topic == Workshop::CommissionGuide) {
        lesson.purpose = "经营限时冲刺，或主动强化下一波，赢取蓝图与稀有词条。";
        lesson.steps = {"1. 每守住5波刷新；先点详情看清挑战、奖励与概率。", "2. 最多接2项，其中1条战斗；开波后强化不能撤销。", "3. 困难任务随机出现，可出传奇1%；完成后手动领奖。"};
        lesson.tip = "经营限90/150秒袭击时间；战斗只限下一完整波，三类蓝图概率不变。";
        lesson.example = "普通25% · 史诗4% · 传奇1%，无保底；词条与蓝图只在当前基地有效。";
        return lesson;
    }
    if (topic == Workshop::PowerGuide) {
        lesson.purpose = "准备期用阳光买电；发电先供产线，剩余存进电池。";
        lesson.steps = {"1. 点总站，再点配电箱；选箱后点机器接电。", "2. 超载时把紧缺支路设为优先，或关闭闲线。", "3. 只得到一半所需电力时，产速只剩四分之一。"};
        lesson.tip = "储电按 kWh 跨波保留，负载按 kW 计。准备期停机，袭击中不能买电。";
        return lesson;
    }
    if (topic == Workshop::DispatchGuide) {
        lesson.purpose = "把手动关闲线的操作，交给电路持续执行。";
        lesson.steps = {"1. 库存器看第1路，门槛20，弹种选普通。", "2. 库存器接非门 A，非门接配电箱 A。", "3. 少于20就开工，达到20就断电，把电让给别路。"};
        lesson.tip = "进阶：敌情器与缺弹信号接与门，控制额外增援线；保留基础补给应付转火。";
        lesson.example = "自动补货：够用就断电，库存下降后再开";
        Chain(lesson, {Topic(M::StockSensor), Topic(M::Not), Topic(M::PowerBox)}, true);
        return lesson;
    }
    if (topic == Workshop::FocusGuide) {
        lesson.purpose = "每波分三段主攻，火力和产能都要跟着需求变。";
        lesson.steps = {"1. 开波前查看主攻预告，给紧缺路线备弹。", "2. 敌情器接装填口 B，在两套送货路线间切换。", "3. 其他路线仍有骚扰，留少量储备，别全部断供。"};
        lesson.tip = "主攻转移不搬走已有僵尸；敌情器检测实际敌人，能继续照顾未清完的旧路线。";
        lesson.example = "共享产线给两路：有敌切第2路，无敌补第1路";
        Chain(lesson, {Topic(M::EnemySensor), Topic(M::Feeder)}, true); lesson.edges[0].label = "接 B 口";
        return lesson;
    }
    if (topic > 0 && topic < static_cast<int>(M::Count) && Workshop::IsPowerFacility(static_cast<M>(topic))) {
        const auto type = static_cast<M>(topic);
        lesson.purpose = Workshop::Describe(type).description;
        lesson.steps = {"1. 在工厂空地建造设备，核电需横向两格。", "2. 点总站接线，再点设备并网。", "3. 点电网看实际发电、耗电和剩余电量。"};
        lesson.tip = type == M::Battery ? "接入新电池只增加容量；电量过多时需先用电再拆除。" : "发电设施拆除返还设备款的一半；核电要在开波前许可启动。";
        lesson.example = "从总站给配电箱接电，再把优先产线接入箱子。";
        Chain(lesson, {topic, Topic(M::PowerBox), Topic(M::Grower)});
        return lesson;
    }
    if (topic >= Workshop::PlantGuideBase) {
        const auto& plant = Workshop::Plants[topic - Workshop::PlantGuideBase];
        lesson.purpose = plant.role;
        if (plant.type == PlantType::PLANT_MAGNETSHROOM) {
            lesson.steps = {"1. 委托取得强磁菇蓝图，首株免费。", "2. 部署在金属敌人的行进路线附近；工坊内常醒。", std::format("3. 每次吸取后冷却{:g}秒，不消耗弹药。", Workshop::RapidMagnetRecharge)};
            lesson.tip = "范围沿用冒险磁力菇；仅可吸磁性装备，不能吸钟匠星盘等非磁性装置。";
            lesson.example = "用更快拆装备支援多条路线，仍需射手击杀本体";
            Chain(lesson, {topic, PlantTopic(PlantType::PLANT_GATLINGPEA)}); lesson.edges.clear();
            return lesson;
        }
        if (plant.type == PlantType::PLANT_MENDINGCOTTON) {
            lesson.steps = {"1. 委托获得急救棉花，种在需要保护的阵地旁。", "2. 维修包生产机加工残骸，装填口把维修包送到棉花所在路。", std::format("3. 每{:g}秒选八邻格最低生命比例的伤员，1包恢复{}血。", Workshop::EmergencyCottonInterval, Workshop::EmergencyCottonHealing)};
            lesson.tip = "无伤员不消耗；缺包时等待。不能治疗自身，不能复活已死亡植物。";
            lesson.example = "残骸转成持续治疗，让前排和火力点跨波保留下来";
            Chain(lesson, {Topic(M::SalvagePort), Topic(M::RepairAssembler), Topic(M::Feeder), topic});
            return lesson;
        }
        if (plant.type == PlantType::PLANT_TORCHWOOD) {
            lesson.steps = {std::format("1. 守住第{}波后，委托可能奖励炽焰树桩蓝图。", plant.unlockWave), "2. 种在射手前方，让同路豌豆经过树桩。", std::format("3. 普通与重装弹伤害乘{}，重装穿透保持不变。", Workshop::BlazeTorchDamageMultiplier)};
            lesson.tip = std::format("同颗弹不叠加增幅；寒冰先融冰。首株免费，之后每株{}阳光。", plant.cost);
            lesson.example = "树桩通过独立委托获得；普通豌豆也能受益";
            Chain(lesson, {PlantTopic(PlantType::PLANT_GATLINGPEA), topic});
            return lesson;
        }
        lesson.example = "供弹示例：装填口送到植物所在路线";
        if (plant.ammo == Workshop::Ammo::Count) {
            lesson.steps = {"1. 从植物图册选择，再点前线左侧六列空格。", "2. 放在输出植物前面，替后排承受啃食。", "3. 防御植物不耗弹药，身后的射手仍需要供弹。"};
            lesson.tip = "摆法示意：左边靠房屋，右边迎敌；同格只放一株主植物。";
            lesson.example = "前线摆法：后排输出，前排阻挡";
            Chain(lesson, {PlantTopic(PlantType::PLANT_PEASHOOTER), topic});
            lesson.edges.clear();
            if (plant.type == PlantType::PLANT_ICESTORAGENUT) {
                lesson.steps[2] = "3. 修复需本路1维修包＋100阳光，可设自动修复。";
                lesson.tip = "装填口选维修包并送本路；每次回1000血，冷却10秒。";
            } else if (plant.type == PlantType::PLANT_TALLNUT) lesson.tip = "高耐久阻挡，但仍要给后排留输出空间；不能代替火力。";
        } else {
            lesson.steps = {"1. 建好对应生产线，运输带接入装填口。", "2. 装填口的目标路线设为这株植物所在路。", "3. 左侧弹仓按钮可分配弹种配额；缺弹会停火。"};
            lesson.tip = "同一路植物共用弹仓；增加输出植物时，也要增加产能与配额。";
            if (plant.ammo == Workshop::Ammo::Pea) Chain(lesson, {Topic(M::Grower), Topic(M::Belt), Topic(M::Feeder), topic});
            if (plant.type == PlantType::PLANT_GATLINGPEA) {
                lesson.steps = {"1. 委托取得蓝图后，点普通射手原位改造。", "2. 一轮先扣4颗普通弹；不足时整轮等待。", "3. 每发双倍伤害，穿透的第二名敌人承受半伤。"};
                lesson.tip = std::format("首株改造免费，之后{}阳光；继承等级与血量比例，可继续升级。", plant.cost);
            }
            if (plant.type == PlantType::PLANT_THREEPEATER) {
                lesson.steps = {"1. 委托获得蓝图后直接种在空格，首株免费。", "2. 每轮从自身所在路预留3颗普通弹，不足则等待。", "3. 三个方向同时发射双倍伤害豌豆；边界外的弹道补到本行。"};
                lesson.tip = std::format("可购买三级攻速，间隔{:g}/{:g}/{:g}秒；炽焰树桩仍可继续增幅。", Workshop::ShooterCooldowns[0], Workshop::ShooterCooldowns[1], Workshop::ShooterCooldowns[2]);
            }
            if (plant.ammo == Workshop::Ammo::Ice) Chain(lesson, {Topic(M::Grower), Topic(M::Cooler), Topic(M::Feeder), topic});
            if (plant.ammo == Workshop::Ammo::Spore) {
                Chain(lesson, {Topic(M::SporeGrower), Topic(M::Belt), Topic(M::Feeder), topic});
                lesson.tip = "精英菇放后排：持续射击会成长，受惊清零；跨波或缺弹保留成长。";
            }
            if (plant.ammo == Workshop::Ammo::Melon) Chain(lesson, {Topic(M::MelonGrower), Topic(M::Belt), Topic(M::Feeder), topic});
            if (plant.ammo == Workshop::Ammo::IceMelon) {
                Chain(lesson, {Topic(M::MelonGrower), Topic(M::Cooler), Topic(M::Feeder), topic});
                lesson.steps[0] = "1. 先种西瓜，再选冰瓜点原株升级。";
                lesson.steps[1] = "2. 冷凝机选方案2，或向 B 口输入开（高）信号。";
                lesson.tip = "冰瓜消耗冰瓜弹药；升级继承西瓜的攻速等级和剩余血量比例。";
            }
            if (!lesson.edges.empty()) lesson.edges.back().label = "本路弹仓";
        }
        return lesson;
    }
    switch (static_cast<M>(topic)) {
    case M::Empty:
        lesson.purpose = "工厂造弹药，弹仓收货，前线植物取弹攻击。";
        lesson.steps = {"1. 育豆机、运输带、装填口相邻放，箭头朝右。", "2. 点总站接配电箱，再从配电箱接育豆机。", "3. 装填口设射手所在路；各路供弹接好再开波。"};
        lesson.tip = "工厂第几行不决定送哪路，装填口的目标路线才决定。";
        lesson.example = "最小供弹线：先给一条前线供货，再照着搭其他路";
        Chain(lesson, {Topic(M::Grower), Topic(M::Belt), Topic(M::Feeder), PlantTopic(PlantType::PLANT_PEASHOOTER)});
        lesson.edges.back().label = "第 1 路弹仓";
        break;
    case M::PowerBox:
        lesson.purpose = "把总站的电送给一组机器，统一开关并分配优先级。";
        lesson.steps = {"1. 点地图上方总站，再点配电箱，接通主电源。", "2. 点接电、点配电箱，再逐个点加工机器。", "3. 双击箱子，可手动开关，或切换普通／优先。"};
        lesson.tip = circuits ? "蓝A控制整箱通断；橙B低=普通、高=优先；同级按需求比例分电。"
            : "每台机器只接一个箱，箱子不能串接；交叉的电线不会相连。";
        lesson.example = "黄色线供电；物流仍需相邻设备，不能靠电线送货";
        Chain(lesson, {-3, topic, Topic(M::Grower)}, true);
        for (auto& edge : lesson.edges) edge.label = "接电";
        break;
    case M::RepairAssembler:
        lesson.purpose = "把残骸加工成维修包，为冰仓坚果提供持续修复补给。";
        lesson.steps = {"1. 回收入口送残骸，生产机接配电箱。", "2. 1残骸＋10阳光制1包；装填口选维修包和路线。", "3. 冰仓坚果每次修复再消耗本路1包＋100阳光。"};
        lesson.tip = "维修包和弹药共用本路80容量，要分配配额；无包时不扣阳光，不修复。";
        lesson.example = "击杀残骸 → 加工 → 配送到坚果所在路线";
        Chain(lesson, {Topic(M::SalvagePort), topic, Topic(M::Feeder), PlantTopic(PlantType::PLANT_ICESTORAGENUT)});
        lesson.edges.back().label = "本路维修包";
        break;
    case M::Solar:
        lesson.purpose = "开战后采集阳光，供全基地建造和生产使用。";
        lesson.steps = {"1. 选空格建造，不需要接运输带。", "2. 开始袭击后，阳光自动进入顶部总数。", "3. 等级最高的6台全速，其余只增加25%产能。"};
        lesson.tip = "顶部显示有效采光产率；集光器不增加电力，准备期和暂停时停产。";
        lesson.example = "阳光是全基地共享资源，不用运输带搬运";
        Chain(lesson, {topic, -1, Topic(M::Grower)});
        lesson.edges[0].label = "自动入账"; lesson.edges[1].label = "花阳光生产";
        break;
    case M::Grower:
    case M::PressureGrower:
    case M::SporeGrower:
    case M::MelonGrower: {
        const auto machine = static_cast<M>(topic);
        const bool pea = machine == M::Grower || machine == M::PressureGrower;
        const auto plant = pea ? PlantType::PLANT_PEASHOOTER : machine == M::SporeGrower ? PlantType::PLANT_ELITE_SCAREDYSHROOM : PlantType::PLANT_MELONPULT;
        lesson.purpose = pea ? "把阳光变成普通豌豆，供豌豆射手使用。" : machine == M::SporeGrower ? "把阳光变成孢子，供精英胆小菇使用。" : "把阳光变成西瓜，供西瓜投手使用。";
        lesson.steps = {"1. 建在运输带旁边，箭头朝向运输带。", "2. 用运输带送到装填口，再指定目标路线。", "3. 从已接总站的配电箱接电，开波后才会生产。"};
        lesson.tip = "只有产能还不够：弹种、装填口路线和弹仓配额都要对应。";
        if (machine == M::PressureGrower) lesson.tip = std::format("委托蓝图：同级{:g}倍产能、{:g}倍耗电；每颗{:g}阳光，首台免费。", Workshop::PressureGrowerRate, Workshop::PressureGrowerPower, Workshop::GrowEnergy);
        lesson.example = "一台生产机器如何给前线供货";
        Chain(lesson, {topic, Topic(M::Belt), Topic(M::Feeder), PlantTopic(plant)});
        lesson.edges.back().label = "本路弹仓";
        break;
    }
    case M::Belt:
        lesson.purpose = "把物料沿箭头送给相邻格里的接收设备。";
        lesson.steps = {"1. 放在产出机器与接收设备之间，不留空格。", "2. 选中运输带，点旋转按钮；箭头指向出料格。", "3. 转弯也要逐格相连；到前线前需经过装填口。"};
        lesson.tip = "运输带不隔空送货；它和远程控制用的电线是两回事。";
        lesson.example = "物料走实线箭头，相邻设备才能收货";
        Chain(lesson, {Topic(M::Grower), topic, Topic(M::Feeder), PlantTopic(PlantType::PLANT_PEASHOOTER)});
        lesson.edges.back().label = "本路弹仓";
        break;
    case M::Feeder:
        lesson.purpose = circuits ? "从同一缓存供货，B 信号切换两套路线与弹种。" : "把工厂弹药送到指定路线，供这一路的植物使用。";
        lesson.steps = {"1. 用运输带送货，再打开装填口配置。", "2. 两套方案分别设置路线和弹种筛选。", "3. B 关选方案1，开选方案2；A 控制送不送。"};
        if (!circuits) lesson.steps[2] = "3. 点击方案卡选择送货路线；五路都需检查供弹。";
        lesson.tip = "切换不清库存；同一路仍共用弹仓容量，筛选不匹配的物料会留在缓存。";
        lesson.example = "工厂与前线的桥梁：跨区域送入本路弹仓";
        Chain(lesson, {Topic(M::Grower), Topic(M::Belt), topic, PlantTopic(PlantType::PLANT_PEASHOOTER)});
        lesson.edges.back().label = "目标第 1 路";
        break;
    case M::Store:
        lesson.purpose = "先存下暂时用不完的物料，缓冲供需起伏。";
        lesson.steps = {"1. 把弹药仓插在生产机器与装填口之间。", "2. 箭头朝出口，弹种筛选可限定接收的物料。", "3. 上游有剩余时入库，下游有空位时再出库。"};
        lesson.tip = "仓库不会提高生产速度；满仓会堵住上游，内部物料拆除后丢失。";
        lesson.example = "先缓存，再补给前线";
        Chain(lesson, {Topic(M::Grower), topic, Topic(M::Feeder), PlantTopic(PlantType::PLANT_PEASHOOTER)});
        lesson.edges.back().label = "本路弹仓";
        break;
    case M::Splitter:
        lesson.purpose = "把一条物料线分给正前方和右侧两个出口。";
        lesson.steps = {"1. 放在产出机器后面，正前方和右侧都接设备。", "2. 保持混合且不接线：轮流分配，堵住会换另路。", "3. 若筛选弹种：该弹种固定走右侧，其余走前方。"};
        if (!circuits) lesson.steps[1] = "2. 保持普通模式与混合筛选：轮流分配，堵住换路。";
        lesson.tip = circuits ? "严格模式：B关只走前方，开只走右侧，堵住不换路；A可停机。"
            : "严格模式只送手动选中的出口，堵住时等待；打开配置即可切换。";
        lesson.example = "箭头朝右：正前方在右，右侧出口在下；旋转后一起转";
        lesson.nodes = {{Topic(M::Grower), Vector(355, 365), {}}, {topic, Vector(625, 365), {}},
            {Topic(M::Feeder), Vector(915, 365), {}}, {Topic(M::Store), Vector(625, 461), {}}};
        lesson.edges = {{0, 1}, {1, 2, false, "正前方"}, {1, 3, false, "右侧"}};
        break;
    case M::SalvagePort:
    case M::Recycler:
        lesson.purpose = topic == Topic(M::SalvagePort) ? "把击杀掉落的残骸提取到工厂物流中。" : "消耗残骸，回收阳光，给工厂补充能源。";
        lesson.steps = {"1. 前线真正击杀僵尸后，残骸进入共享队列。", "2. 回收入口接运输带，再接回收机。", "3. 回收机每加工一份残骸，获得 5 阳光。"};
        lesson.tip = "回收机需接配电箱；每波最多40份残骸，越线不算击杀，准备期停机。";
        lesson.example = "击杀 → 提取 → 运输 → 加工 → 阳光";
        Chain(lesson, {-2, Topic(M::SalvagePort), Topic(M::Belt), Topic(M::Recycler), -1});
        break;
    case M::Cooler:
        lesson.purpose = "给普通弹药降温，做出寒冰射手需要的寒冰弹。";
        lesson.steps = {"1. 育豆机向冷凝机送普通豌豆，选方案1。", "2. 成品送装填口，目标选寒冰射手所在路。", "3. 第8波后方案2开放，B信号可自动切配方。"};
        lesson.tip = "冷凝机也需接配电箱；切配方先做完在制品，余料与成品保留。";
        lesson.example = "进普通豌豆，出寒冰弹";
        Chain(lesson, {Topic(M::Grower), topic, Topic(M::Feeder), PlantTopic(PlantType::PLANT_SNOWPEA)});
        lesson.edges.back().label = "本路弹仓";
        break;
    case M::Switch:
        lesson.purpose = "手动发出开或关的指令，远程控制机器。";
        lesson.steps = {"1. 点接 A 口，再点开关，最后点配电箱。", "2. 选中开关，点配置所选来切换开与关。", "3. 信号亮时机器运行，暗时机器停机。"};
        lesson.tip = "高=开，低=关，不是电力大小；蓝A、橙B只传信号，不运输弹药。";
        lesson.example = "一个开关控制整箱机器";
        Chain(lesson, {topic, Topic(M::PowerBox)}, true);
        break;
    case M::EnemySensor:
        lesson.purpose = "看指定路线的僵尸数量，满足条件才发出开启信号。";
        lesson.steps = {"1. 选中敌情器，目标路线设为要监视的路线。", "2. 配置所选调整数量门槛；设 1 就是有敌人。", "3. 接 A 口：先点敌情器，再点配电箱。"};
        lesson.tip = "看的是指定前线路线，不是它在工厂里的行号；多余资源可留给别路。";
        lesson.example = "第 1 路有敌人，就开机生产";
        Chain(lesson, {topic, Topic(M::PowerBox)}, true);
        break;
    case M::StockSensor:
    case M::Not:
        lesson.purpose = topic == Topic(M::StockSensor) ? "库存达到设定数量时亮起，供其他元件做判断。" : "把开变关、关变开，让条件反过来使用。";
        lesson.steps = {"1. 库存器选第 1 路，配置门槛为 20。", "2. 接 A 口：库存器 → 非门，再非门 → 配电箱。", "3. 库存不足就生产，达到 20 就暂停生产。"};
        lesson.tip = "库存器 A 口不接线时看该路弹仓；接到某台机器时改看那台机器库存。";
        lesson.example = "够了就断电，不够再开：把加工能力留给紧缺产线";
        Chain(lesson, {Topic(M::StockSensor), Topic(M::Not), Topic(M::PowerBox)}, true);
        break;
    case M::And:
        lesson.purpose = "有敌人而且缺弹时，才把共享产线转供这一路。";
        lesson.steps = {"1. 装填口方案1送第1路，方案2送第3路。", "2. 第3路敌情器接 A；库存器经非门接 B。", "3. 与门输出接装填口 B，满足条件就转供第3路。"};
        lesson.tip = "库存器按对应弹种设补给目标；缺弹请求也可送或门，控制共享生产线开工。";
        lesson.example = "第3路有敌 + 第3路缺弹 → 装填口切换至方案2";
        Gate(lesson, M::And, M::EnemySensor, M::Not);
        lesson.nodes[0].label = "第3路敌情器"; lesson.nodes[1].label = "库存器 → 非门";
        lesson.nodes[3].topic = Topic(M::Feeder); lesson.edges[2].label = "接 B 口";
        break;
    case M::Or:
        lesson.purpose = "两个条件有一个成立，就发出开启信号。";
        lesson.steps = {"1. 两路库存器分别接非门，得到两路缺弹请求。", "2. 两个请求分别接或门的 A 口和 B 口。", "3. 或门接配电箱 A，任一路缺弹就开工。"};
        lesson.tip = "装填口 B 决定送谁；配电箱 A 决定开不开；两台加工机接同一个箱即可。";
        lesson.example = "两路共享产能：任一路缺弹就开工，都够用才断电";
        Gate(lesson, M::Or, M::Not, M::Not);
        lesson.nodes[0].label = "第1路库存器 → 非门"; lesson.nodes[1].label = "第3路库存器 → 非门";
        break;
    case M::Timer:
        lesson.purpose = "周期性地关一会、开一会，让机器间歇运行。";
        lesson.steps = {"1. 选中定时器，配置所选设为 4 秒。", "2. 接 A 口：定时器 → 配电箱。", "3. 每轮先关 2 秒，再开 2 秒，然后重复。"};
        lesson.tip = "定时器 A 口可以再接开关；没接线时自动计时，准备阶段冻结。";
        lesson.example = "用节奏控制生产，不必反复手点开关";
        Chain(lesson, {topic, Topic(M::PowerBox)}, true);
        break;
    case M::Latch:
        lesson.purpose = "收到一次开启指令后保持开启，直到收到关闭指令。";
        lesson.steps = {"1. 库存器门槛10，接非门，再接记忆器 A。", "2. 另一库存器门槛30，直接接记忆器 B。", "3. 输出接配电箱 A：低于10开工，补到30再停。"};
        lesson.tip = "两个库存器看同一路、同弹种；避免门槛附近反复开关，B 停机优先。";
        lesson.example = "批量补仓：低库存启动，补足后释放电力";
        Gate(lesson, M::Latch, M::Not, M::StockSensor);
        lesson.nodes[0].label = "库存<10（库存器接非门）"; lesson.nodes[1].label = "库存≥30";
        break;
    case M::DelayRelay:
        lesson.purpose = "条件持续成立一段时间才投入增援产线。";
        lesson.steps = {"1. 敌情器或逻辑门的输出接延时继电器 A。", "2. 双击设置等待秒数，再把输出接配电箱 A。", "3. 条件中途关闭就立即复位；再次开启从零等待。"};
        lesson.tip = "A未接不触发；准备与暂停冻结计时，读档保留已等待时间。";
        lesson.example = "敌情持续2秒才开增援线，减少短暂波动";
        Chain(lesson, {Topic(M::EnemySensor), topic, Topic(M::PowerBox)}, true);
        break;
    case M::Pulse:
        lesson.purpose = "把一次条件变化变成固定长度的开启信号。";
        lesson.steps = {"1. 敌情器或开关输出接单脉冲器 A。", "2. 双击设置输出秒数，再接配电箱或物流 A。", "3. A从关变开触发；持续开启不重发，脉冲内的新触发也忽略。"};
        lesson.tip = "修改时长或重新接线取消当前脉冲；读档续接剩余秒数，不补触发。";
        lesson.example = "首次来敌时短时开启增援，随后自动停止";
        Chain(lesson, {Topic(M::EnemySensor), topic, Topic(M::PowerBox)}, true);
        break;
    case M::StockRegulator:
        lesson.purpose = "库存设两个门槛，自动补货时避免频繁启停。";
        lesson.steps = {"1. 双击选择路线、弹种、开工下限和停工上限。", "2. 输出直接接配电箱 A；A可接仓库来改为读取机器库存。", "3. 低于下限输出开，达到上限输出关，中间保持原状态。"};
        lesson.tip = "默认低于10开、达到40停；下限必须小于上限，上限应符合对应弹仓配额。";
        lesson.example = "库存从9补到40才停，消耗到9才重新开工";
        Chain(lesson, {topic, Topic(M::PowerBox)}, true);
        break;
    case M::Counter:
        lesson.purpose = "数实际物料，按批次切换工厂的工作方式。";
        lesson.steps = {"1. 装填口方案1送第1路，方案2送第2路。", "2. 计数器设出库、10份、每批完成翻转。", "3. 装填口接计数器A，计数器接装填口B。"};
        lesson.tip = "图中两端是同一台装填口：每送10份切一路；也可选择原来的信号计数。";
        lesson.example = "按真正送出的份数轮换，缺料时不会空数";
        Chain(lesson, {Topic(M::Feeder), topic, Topic(M::Feeder)}, true);
        lesson.nodes[0].label = "装填口 · 统计出库"; lesson.nodes[2].label = "同一装填口 · 切方案";
        lesson.edges[0].label = "计量 A"; lesson.edges[1].label = "选择 B";
        break;
    case M::Cannon:
        lesson.purpose = "工厂直接为前线提供可调度的三连发瓜弹。";
        lesson.steps = {"1. 用物流送入瓜弹，两方案分别选路线和弹种。", "2. A 许可开火；B关选方案1，开选方案2。", "3. 充能12秒后消耗3瓜连射；无目标不扣弹。"};
        lesson.tip = "不限台数，新建从零充能；第8波后可选冰瓜，已开始的一轮会完整发完。";
        lesson.example = "先生产与备弹，再让电路决定火力投向";
        Chain(lesson, {Topic(M::MelonGrower), Topic(M::Belt), topic});
        break;
    default: break;
    }
    return lesson;
}
}

void WorkshopScene::DrawLockedItem(Graphics* g, float centerX, float top, float size) {
    const auto metal = glm::vec4(112, 112, 99, 255);
    g->FillCircle(centerX, top + size * .31f, size * .27f, metal);
    g->FillCircle(centerX, top + size * .31f, size * .17f, glm::vec4(216, 211, 183, 255));
    g->FillRect(centerX - size * .37f + 2, top + size * .38f + 3, size * .74f, size * .56f, glm::vec4(78, 70, 46, 160));
    g->FillRect(centerX - size * .37f, top + size * .38f, size * .74f, size * .56f, glm::vec4(167, 144, 72, 255));
    g->FillRect(centerX - size * .33f, top + size * .42f, size * .66f, size * .06f, glm::vec4(224, 205, 135, 255));
    g->FillCircle(centerX, top + size * .64f, size * .08f, kInk);
    g->FillRect(centerX - size * .035f, top + size * .66f, size * .07f, size * .14f, kInk);
}

bool WorkshopScene::TutorialSeen(const std::string& key) const {
    const auto& seen = GameAPP::GetInstance().mWorkshopTutorialsSeen;
    return std::find(seen.begin(), seen.end(), key) != seen.end();
}

void WorkshopScene::RememberTutorials(const std::vector<std::string>& keys) {
    auto& app = GameAPP::GetInstance();
    bool changed = false;
    for (const auto& key : keys) if (!key.empty() && !TutorialSeen(key)) {
        app.mWorkshopTutorialsSeen.push_back(key); changed = true;
    }
    if (!changed) return;
    std::sort(app.mWorkshopTutorialsSeen.begin(), app.mWorkshopTutorialsSeen.end());
    mNotifyTutorialSaveFailure = !app.mGameInfoSaver.SavePlayerInfo();
    if (mNotifyTutorialSaveFailure) {
        LOG_ERROR("Workshop") << "无法立即保存工坊教程记录。";
    }
}

void WorkshopScene::ImportLegacyTutorials() {
    // 仅在玩家还没有任何工坊记录时继承；以后新增主题不能被旧基地的波次水位误标为已提示。
    if (!GameAPP::GetInstance().mWorkshopTutorialsSeen.empty()) return;
    std::vector<std::string> keys{"practice:intro"};
    for (const int topic : Workshop::GuideTopics(mGuideSeenWave)) {
        if (topic == Workshop::CommissionGuide || topic == Workshop::ReactorServiceGuide || topic == static_cast<int>(M::PressureGrower)
            || (topic >= static_cast<int>(M::DelayRelay) && topic < static_cast<int>(M::Count))
            || topic >= Workshop::PlantGuideBase + 8) continue;
        if (topic != Workshop::PowerGuide || mPowerGuideSeen) keys.push_back(Workshop::GuideKey(topic));
    }
    RememberTutorials(keys);
}

/** 新解锁在准备阶段合并提示；显示即记入玩家档，手动教程书始终保留全部已解锁目录。 */
void WorkshopScene::OpenGuide(int topic, std::vector<int> unlocks) {
    if (mLoadFailed || (mGuide && mGuide->IsActive())) return;
    const bool newUnlocks = !unlocks.empty();
    auto topics = newUnlocks ? std::move(unlocks) : Workshop::AvailableGuideTopics(World());
    if (topics.empty()) return;
    if (!newUnlocks && std::find(topics.begin(), topics.end(), topic) == topics.end()) return;
    mGuideTopics = std::move(topics);
    mGuidePage = newUnlocks ? 0 : static_cast<int>(std::find(mGuideTopics.begin(), mGuideTopics.end(), topic) - mGuideTopics.begin());
    mGuideUnlockWave = newUnlocks ? World().CompletedWaves() : -1;
    CancelMapGesture(); ClearFrontPreview(); mTooltipLines.clear(); mHoverKey = -1;
    auto builder = GameMessageBox::Builder(Vector(550, 300)).Panel(1012, 552);
    builder.Button(newUnlocks ? "稍后查看" : "返回", Vector(922, 43), Vector(114, 34), 15, [this] { CloseGuide(); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    builder.Button("上一项", Vector(736, 523), Vector(126, 34), 15, [this] { --mGuidePage; RefreshGuide(); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    builder.Button("下一项", Vector(878, 523), Vector(140, 34), 15, [this] {
        if (mGuidePage + 1 == static_cast<int>(mGuideTopics.size())) CloseGuide();
        else { ++mGuidePage; RefreshGuide(); }
    }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    builder.Button("上页", Vector(76, 516), Vector(76, 31), 14, [this] { mGuidePage = (mGuidePage / kContentsRows - 1) * kContentsRows; RefreshGuide(); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    builder.Button("下页", Vector(163, 516), Vector(76, 31), 14, [this] { mGuidePage = (mGuidePage / kContentsRows + 1) * kContentsRows; RefreshGuide(); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    for (int row = 0; row < kContentsRows; ++row)
        builder.Button("", Vector(76, 131 + row * 43.0f), Vector(163, 37), 13, [this, row] {
            mGuidePage = mGuidePage / kContentsRows * kContentsRows + row; RefreshGuide();
        }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    for (int mode = 0; mode < 3; ++mode)
        builder.Button(std::array<const char*, 3>{"1 全部开启", "2 手动关闲线", "3 电路自动关"}[mode], Vector(286 + mode * 224.0f, 264), Vector(214, 34), 15,
            [this, mode] { ResetPowerDemo(mode); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    builder.Button("动手练习", Vector(689, 43), Vector(217, 34), 15, [this] { OpenPractice(RecommendedPracticeLesson(mGuideTopics[mGuidePage])); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    mGuide = builder.Show();
    if (newUnlocks) {
        std::vector<std::string> keys;
        for (int id : mGuideTopics) keys.push_back(Workshop::GuideKey(id));
        RememberTutorials(keys);
    }
    for (int i = 0; i < 9 + kContentsRows; ++i) {
        mGuide->GetButton(i)->SetTextColor(glm::vec4(255, 228, 142, 255));
        mGuide->GetButton(i)->SetHoverTextColor(glm::vec4(255, 250, 201, 255));
    }
    mGuide->SetCustomDraw([this](Graphics* g) { DrawGuide(g); });
    RefreshGuide();
}

void WorkshopScene::CloseGuide(bool acknowledge) {
    if (acknowledge && std::find(mGuideTopics.begin(), mGuideTopics.end(), Workshop::PowerGuide) != mGuideTopics.end()) {
        mPowerGuideSeen = true; SaveBase();
    }
    if (mGuide) mGuide->Close();
    mGuide.reset(); mGuideTopics.clear();
    mPowerDemo.reset();
    // 独立指南返回后退出拆除/接线等工具；嵌套指南只退回原配置或图册。
    if (acknowledge && !mUIManager.GetTopActiveMessageBox()) CancelTool();
    if (acknowledge && mGuideUnlockWave >= 0) {
        mGuideSeenWave = std::max(mGuideSeenWave, mGuideUnlockWave); SaveBase();
    }
    mGuideUnlockWave = -1;
}

void WorkshopScene::RefreshGuide() {
    if (!mGuide || mGuideTopics.empty()) return;
    mGuidePage = std::clamp(mGuidePage, 0, static_cast<int>(mGuideTopics.size()) - 1);
    RememberTutorials({Workshop::GuideKey(mGuideTopics[mGuidePage])});
    mGuide->GetButton(16)->SetText(PracticeEntryLabel(mGuideTopics[mGuidePage]), ResourceKeys::Fonts::FONT_FZCQ, 14);
    const bool powerLesson = mGuideTopics[mGuidePage] == Workshop::PowerGuide;
    for (int i = 0; i < 3; ++i) mGuide->GetButton(13 + i)->SetEnabled(powerLesson && (i < 2 || World().Unlocked(M::Switch)));
    if (powerLesson && !mPowerDemo) ResetPowerDemo(0);
    if (!powerLesson) mPowerDemo.reset();
    mGuide->GetButton(1)->SetEnabled(mGuidePage > 0);
    mGuide->GetButton(2)->SetText(mGuidePage + 1 == static_cast<int>(mGuideTopics.size()) ? "看完了" : "下一项");
    const int first = mGuidePage / kContentsRows * kContentsRows;
    mGuide->GetButton(3)->SetEnabled(first > 0);
    mGuide->GetButton(4)->SetEnabled(first + kContentsRows < static_cast<int>(mGuideTopics.size()));
    for (int row = 0; row < kContentsRows; ++row) {
        const int index = first + row; auto button = mGuide->GetButton(5 + row);
        button->SetEnabled(index < static_cast<int>(mGuideTopics.size()));
        button->SetText(index < static_cast<int>(mGuideTopics.size()) ? TopicName(mGuideTopics[index]) : "");
        button->SetTextColor(index == mGuidePage ? glm::vec4(255, 241, 129, 255) : glm::vec4(219, 218, 189, 255));
    }
}

void WorkshopScene::CheckGuideUnlocks() {
    if (!mLoadFailed && World().State() == Workshop::Phase::Planning && !mUIManager.GetTopActiveMessageBox()) {
        std::vector<int> rewardTopics{Workshop::CommissionGuide, static_cast<int>(M::PressureGrower)};
        // 新波解锁交给下方批量提示；仅对已经读过该阶段的旧基地补新电路教程。
        if (World().CompletedWaves() <= mGuideSeenWave)
            for (const auto type : {M::DelayRelay, M::Pulse, M::StockRegulator}) rewardTopics.push_back(static_cast<int>(type));
        for (size_t i = 0; i < Workshop::Plants.size(); ++i)
            if (Workshop::Plants[i].blueprint != Workshop::Blueprint::Count) rewardTopics.push_back(Workshop::PlantGuideBase + static_cast<int>(i));
        for (int topic : rewardTopics) {
            const bool unlocked = topic == Workshop::CommissionGuide ? World().CompletedWaves() >= 1 && World().CompletedWaves() <= mGuideSeenWave
                : topic < Workshop::PlantGuideBase ? World().Unlocked(static_cast<M>(topic))
                : Workshop::PlantUnlocked(World(), Workshop::Plants[topic - Workshop::PlantGuideBase]);
            if (unlocked && !TutorialSeen(Workshop::GuideKey(topic))) { OpenGuide(topic); return; }
        }
    }
    if (!mLoadFailed && !mPowerGuideSeen && !TutorialSeen(Workshop::GuideKey(Workshop::PowerGuide)) && !World().LegacyAssault() && World().State() == Workshop::Phase::Planning && !mUIManager.GetTopActiveMessageBox()) {
        OpenGuide(Workshop::PowerGuide); return;
    }
    if (mLoadFailed || World().State() != Workshop::Phase::Planning || mUIManager.GetTopActiveMessageBox()) return;
    std::vector<int> topics;
    if (World().CompletedWaves() > mGuideSeenWave)
        topics = Workshop::AvailableGuideTopics(World(), mGuideSeenWave);
    // 已经过第17波的基地也要在准备期看到新增水路和检修规则。两页合并提示一次。
    if (mGuideSeenWave >= Workshop::ReactorUnlockWave) {
        for (int id : {static_cast<int>(M::WellPump), Workshop::ReactorServiceGuide})
            if (!TutorialSeen(Workshop::GuideKey(id))) topics.push_back(id);
    }
    std::erase_if(topics, [this](int id) { return TutorialSeen(Workshop::GuideKey(id)); });
    if (!topics.empty()) OpenGuide(0, std::move(topics));
    else if (World().CompletedWaves() > mGuideSeenWave) {
        mGuideSeenWave = World().CompletedWaves(); SaveBase();
    }
}

void WorkshopScene::DrawGuide(Graphics* g) {
    if (!mGuide || !mGuide->IsActive() || mGuideTopics.empty()) return;
    g->FillRect(44, 24, 1012, 552, glm::vec4(93, 68, 40, 255));
    g->FillRect(52, 32, 996, 536, kPaper);
    g->FillRect(65, 89, 185, 467, glm::vec4(215, 210, 169, 255));
    Label(mGuideUnlockWave < 0 ? "戴夫的图解指南" : mGuideUnlockWave <= mGuideSeenWave ? "已解锁设备 · 补充图解"
        : "守住第 " + std::to_string(mGuideUnlockWave) + " 波 · 新内容已解锁", 76, 49, 24, kGreen);
    Label(mGuideUnlockWave >= 0 ? "这次解锁" : "已解锁目录", 88, 101, 17, kGreen);
    const int topic = mGuideTopics[mGuidePage]; const auto lesson = Explain(topic, World().Unlocked(M::Switch));
    auto picture = [this, g](int id, float x, float y, float size) {
        if (id == Workshop::ReactorServiceGuide) id = Topic(M::Reactor);
        if (id == Workshop::CommissionGuide) {
            DrawMachineImage(g, M::Store, x, y, size / 50.0f); return;
        }
        else if (id == Workshop::PowerGuide || id == Workshop::DispatchGuide || id == Workshop::FocusGuide) {
            g->FillRect(x, y, size, size, glm::vec4(60, 85, 51, 255));
            DrawUtilityIcon(g, "wire_a_tool", x + size * .15f, y + size * .15f, size * .7f); return;
        }
        if (id == 0) id = Topic(M::Grower);
        if (id == -3) DrawUtilityIcon(g, "power", x, y, size);
        else if (id == -2) DrawItemIcon(g, Workshop::Ammo::Scrap, x, y, size);
        else if (id == -1) g->DrawTexture(ResourceManager::GetInstance().GetTexture("IMAGE_REANIM_SUN1", false), x, y, size, size);
        else if (id >= Workshop::PlantGuideBase) DrawPlantPicture(g, Workshop::Plants[id - Workshop::PlantGuideBase].type, x, y, size, size);
        else DrawMachineImage(g, static_cast<M>(id), x, y, size / 57);
    };
    Label(TopicName(topic), 280, 93, 25, kGreen);
    picture(topic, 288, 144, 100);
    Label(lesson.purpose, 408, 137, 17);
    for (int i = 0; i < 3; ++i) Label(lesson.steps[i], 408, 175 + i * 29.0f, 16);
    if (topic == 0) Label(TouchControls() ? "轻点选中 · 双击配置 · 单指拖图 · 双指捏合缩放" : "操作：B 图册 · R 旋转 · Esc 取消 · 长按左键拖图 · 滚轮缩放", 280, 261, 13);
    if (topic != Workshop::PowerGuide) Label(lesson.tip, 280, 282, 14, kGreen);
    g->FillRect(276, 312, 750, 192, glm::vec4(220, 224, 184, 255));
    Label(lesson.example, 291, 319, 16, kGreen);
    for (const auto& edge : lesson.edges) {
        const auto source = lesson.nodes[edge.from].pos, target = lesson.nodes[edge.to].pos;
        auto direction = target - source;
        const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
        direction = direction * (1.0f / length);
        const auto start = source + direction * 34, end = target - direction * 34;
        const int port = edge.label.find('B') != std::string::npos ? 1 : 0;
        const bool powerWire = edge.label == "接电";
        const auto color = powerWire ? glm::vec4(177, 128, 20, 255) : edge.wire ? SignalWireColor(port, false) : kGreen;
        if (edge.wire && !powerWire) DrawSignalWire(g, start, end, port, true);
        else g->DrawLine(start.x, start.y, end.x, end.y, color);
        const Vector normal(-direction.y, direction.x);
        const auto a = end - direction * 8 + normal * 4, b = end - direction * 8 - normal * 4;
        g->DrawLine(a.x, a.y, end.x, end.y, color); g->DrawLine(b.x, b.y, end.x, end.y, color);
        const auto middle = (source + target) * .5f;
        Label(edge.label, middle.x + (std::abs(direction.y) > .8f ? 45 : -34), middle.y - 19, 12, color);
    }
    for (const auto& node : lesson.nodes) {
        picture(node.topic, node.pos.x - 25, node.pos.y - 25, 50);
        const auto name = node.label.empty() ? TopicName(node.topic) : node.label;
        const float width = g->MeasureTextWidth(name, ResourceKeys::Fonts::FONT_FZCQ, 13);
        Label(name, node.pos.x - width / 2, node.pos.y + 27, 13);
    }
    if (topic == Workshop::PowerGuide) {
        DrawPowerDemo(g);
        Label(lesson.tip, 280, 508, 12);
        for (int i = 0; i < (World().Unlocked(M::Switch) ? 3 : 2); ++i) mGuide->GetButton(13 + i)->Draw(g);
    } else if (topic == Topic(M::PowerBox)) Label("黄色线：供电；运输带：相邻搬运物料。供电接线不消耗阳光。", 280, 508, 12);
    else Label(std::any_of(lesson.edges.begin(), lesson.edges.end(), [](const Edge& edge) { return edge.wire; })
        ? "绿色箭头：物料 · 蓝实线 A / 橙虚线 B：控制或计量 · 高=开，低=关"
        : "绿色箭头：物料或资源去向；工厂行号不决定前线的送货路线。", 280, 508, 12);
    Label(std::to_string(mGuidePage + 1) + " / " + std::to_string(mGuideTopics.size()) + "  ·  教程仅自动提示一次，可随时在教程书重看", 280, 542, 13);
    for (int i = 0; i < 5; ++i) mGuide->GetButton(i)->Draw(g);
    mGuide->GetButton(16)->Draw(g);
    const int first = mGuidePage / kContentsRows * kContentsRows;
    for (int row = 0; row < kContentsRows && first + row < static_cast<int>(mGuideTopics.size()); ++row) mGuide->GetButton(5 + row)->Draw(g);
}
