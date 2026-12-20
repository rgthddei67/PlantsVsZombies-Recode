#include "WorkshopScene.h"
#include "Workshop/WorkshopText.h"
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
using Workshop::Text;
using Workshop::FormatText;
int Topic(M type) { return Workshop::MachineTopic(type); }
int PlantTopic(PlantType type) {
    for (size_t i = 0; i < Workshop::Plants.size(); ++i) if (Workshop::Plants[i].type == type) return Workshop::PlantGuideBase + static_cast<int>(i);
    return 0;
}
std::string TopicName(int topic) {
    if (topic == Workshop::ReactorServiceGuide) return Text("guide.reactor_service.title");
    if (topic == Workshop::PowerGuide) return Text("guide.power.title");
    if (topic == Workshop::DispatchGuide) return Text("guide.dispatch.title");
    if (topic == Workshop::FocusGuide) return Text("guide.focus.title");
    if (topic == Workshop::CommissionGuide) return Text("guide.commission.title");
    if (topic == Workshop::CommanderGuide) return Text("guide.commander.title");
    if (topic == -1) return Text("guide.sunlight.title");
    if (topic == -2) return Text("guide.scrap.title");
    if (topic == -3) return Text("guide.station.title");
    if (topic == 0) return Text("guide.production.title");
    if (topic >= Workshop::PlantGuideBase) return Workshop::Plants[topic - Workshop::PlantGuideBase].name;
    return Workshop::Describe(Workshop::TopicMachine(topic)).name;
}
void Label(const std::string& text, float x, float y, int size = 16, glm::vec4 color = kInk) {
    GameAPP::GetInstance().DrawText(text, Vector(x, y), color, ResourceKeys::Fonts::FONT_FZCQ, size);
}
/** 单行图解按实绘字宽缩放，保留左侧插图和右侧纸边的留白。 */
void DrawGuideLine(Graphics* g, const std::string& text, float x, float y, float right, int size, glm::vec4 color = kInk) {
    if (text.empty()) return;
    const auto& font = ResourceKeys::Fonts::FONT_FZCQ;
    const float width = g->MeasureTextWidth(text, font, size);
    const float scale = width > right - x ? (right - x) / width : 1.0f;
    g->DrawText(text, font, size, color, x, y, scale);
}
struct Node { int topic; Vector pos; std::string label{}; };
enum class Link { Material, Power, SignalA, SignalB, MeasureA };
struct Edge { int from, to; Link kind = Link::Material; std::string label{}; };
struct Lesson {
    std::string purpose;
    std::array<std::string, 3> steps;
    std::string tip, example;
    std::vector<Node> nodes;
    std::vector<Edge> edges;
};
/** 每页图解沿用三个固定步骤，资源键与目录排序无关。 */
std::array<std::string, 3> GuideSteps(const std::string& page) {
    return {Text(page + ".step1"), Text(page + ".step2"), Text(page + ".step3")};
}
Lesson ReadLesson(const std::string& page) {
    return {Text(page + ".purpose"), GuideSteps(page), Text(page + ".tip"), Text(page + ".example"), {}, {}};
}
/** 示意图表达连接关系，不伪造经营实体；绿色箭头表示物料，蓝/橙线及字母表示端口。 */
void Chain(Lesson& lesson, std::initializer_list<int> topics, Link kind = Link::Material) {
    const float step = topics.size() > 1 ? 580.0f / (topics.size() - 1) : 0;
    std::string caption;
    switch (kind) {
    case Link::SignalA: caption = Text("diagram.input_a"); break;
    case Link::MeasureA: caption = Text("diagram.measure_a"); break;
    case Link::SignalB: caption = Text("diagram.input_b"); break;
    case Link::Power: caption = Text("diagram.power"); break;
    case Link::Material: break;
    }
    for (int topic : topics) {
        const int i = static_cast<int>(lesson.nodes.size());
        lesson.nodes.push_back({topic, Vector(355 + step * i, 402), {}});
        if (i) lesson.edges.push_back({i - 1, i, kind, caption});
    }
}
void Gate(Lesson& lesson, M gate, M first, M second) {
    lesson.nodes = {{Topic(first), Vector(355, 366), {}}, {Topic(second), Vector(355, 458), {}},
        {Topic(gate), Vector(635, 411), {}}, {Topic(M::PowerBox), Vector(915, 411), {}}};
    lesson.edges = {{0, 2, Link::SignalA, "A"}, {1, 2, Link::SignalB, "B"}, {2, 3, Link::SignalA, Text("diagram.input_a")}};
}
Lesson Explain(int topic, bool circuits) {
    Lesson lesson;
    const auto fieldType = Workshop::TopicMachine(topic);
    if (Workshop::IsFieldDevice(fieldType)) {
        const auto& def = Workshop::Describe(fieldType);
        const std::string key = std::string("guide.") + def.key;
        lesson.purpose = def.Description();
        lesson.steps = GuideSteps(key);
        lesson.tip = fieldType == M::ShockMortar ? FormatText(key + ".tip", Workshop::MortarMaxTargets) : Text(key + ".tip");
        lesson.example = Text(key + ".example");
        if (Workshop::IsProbe(fieldType)) {
            if (fieldType == M::ChargeProbe) Chain(lesson, {topic, Topic(M::Not), Topic(M::PowerBox)}, Link::SignalA);
            else if (fieldType == M::HeavyProbe) {
                Gate(lesson, M::And, M::HeavyProbe, M::EnemySensor);
                lesson.nodes[3].topic = Topic(M::Feeder);
            }
            else Chain(lesson, {topic, Topic(M::Feeder)}, Link::SignalB);
        } else if (fieldType == M::Railgun) {
            Gate(lesson,M::Or,M::HeavyProbe,M::HeavyProbe);
            lesson.nodes[0].label = "2 路 · 叉车";
            lesson.nodes[1].label = "3 路 · 铸帅";
            lesson.nodes[2].pos = Vector(635,367);
            lesson.nodes[3].pos = Vector(915,436);
            lesson.nodes[3].topic = topic;
            lesson.edges.push_back({1,3,Link::SignalB,"B"});
        } else if (fieldType == M::ShockMortar) {
            lesson.nodes = {{Topic(M::Switch),Vector(355,366),{}},{Topic(M::EnemySensor),Vector(355,458),{}},
                {topic,Vector(853,411),{}}};
            lesson.edges = {{0,2,Link::SignalA,"A"},{1,2,Link::SignalB,"B"}};
        } else {
            const auto trigger = fieldType == M::FieldRepair ? M::HealthProbe : fieldType == M::Overdrive ? M::HeavyProbe
                : fieldType == M::Replanter ? M::Vacancy : M::Proximity;
            Chain(lesson, {Topic(trigger), topic}, Link::SignalA);
        }
        return lesson;
    }
    if (fieldType == M::Xor) {
        lesson = ReadLesson("guide.xor");
        Gate(lesson,M::Xor,M::EnemySensor,M::EnemySensor);
        return lesson;
    }
    if (topic == Topic(M::WellPump)) {
        lesson = ReadLesson("guide.well_pump");
        Chain(lesson, {Topic(M::PowerBox), topic, Topic(M::Reactor)});
        lesson.edges[0].kind = Link::Power;
        lesson.edges[0].label = Text("diagram.power");
        lesson.edges[1].label = Text("diagram.hose");
        return lesson;
    }
    if (topic == Topic(M::Reactor)) {
        lesson = ReadLesson("guide.reactor");
        Chain(lesson, {Topic(M::WellPump), topic}); lesson.edges[0].label = Text("diagram.coolant"); return lesson;
    }
    if (topic == Workshop::ReactorServiceGuide) {
        lesson = ReadLesson("guide.reactor_service");
        Chain(lesson, {Topic(M::Switch), Topic(M::Reactor)}, Link::SignalA); lesson.edges[0].label = Text("diagram.repair"); return lesson;
    }
    if (topic == Workshop::CommanderGuide) {
        lesson = ReadLesson("guide.commander");
        Gate(lesson, M::And, M::HeavyProbe, M::EnemySensor);
        lesson.nodes[0].label = "3 路 · 巨人";
        lesson.nodes[1].label = "3 路 · 至少 8 只";
        lesson.nodes[3].topic = Topic(M::Overdrive);
        lesson.nodes[3].label = "3 路 · 火力超频站";
        return lesson;
    }
    if (topic == Workshop::CommissionGuide) return ReadLesson("guide.commission");
    if (topic == Workshop::PowerGuide) {
        lesson.purpose = Text("guide.power.purpose");
        lesson.steps = GuideSteps("guide.power");
        lesson.tip = Text("guide.power.tip");
        return lesson;
    }
    if (topic == Workshop::DispatchGuide) {
        lesson = ReadLesson("guide.dispatch");
        Chain(lesson, {Topic(M::StockSensor), Topic(M::Not), Topic(M::PowerBox)}, Link::SignalA);
        return lesson;
    }
    if (topic == Workshop::FocusGuide) {
        lesson = ReadLesson("guide.focus");
        Chain(lesson, {Topic(M::EnemySensor), Topic(M::Feeder)}, Link::SignalB);
        return lesson;
    }
    if (topic > 0 && topic < static_cast<int>(M::Count) && Workshop::IsPowerFacility(static_cast<M>(topic))) {
        const auto type = static_cast<M>(topic);
        lesson.purpose = Workshop::Describe(type).Description();
        lesson.steps = GuideSteps("guide.power_facility");
        lesson.tip = type == M::Battery ? Text("guide.battery.tip") : Text("guide.power_facility.tip");
        lesson.example = Text("guide.power_facility.example");
        Chain(lesson, {topic, Topic(M::PowerBox), Topic(M::Grower)});
        return lesson;
    }
    if (topic >= Workshop::PlantGuideBase) {
        const auto& plant = Workshop::Plants[topic - Workshop::PlantGuideBase];
        lesson.purpose = plant.Role();
        if (plant.type == PlantType::PLANT_PUMPKINSHELL) {
            lesson.steps = {FormatText("guide.pumpkin.step1", plant.cost), Text("guide.pumpkin.step2"), Text("guide.pumpkin.step3")};
            lesson.tip = Text("guide.pumpkin.tip");
            lesson.example = Text("guide.pumpkin.example");
            Chain(lesson, {Topic(M::SporeGrower), Topic(M::Feeder), PlantTopic(PlantType::PLANT_ELITE_SCAREDYSHROOM), topic});
            lesson.edges.pop_back(); // 孢子供给内层，南瓜只与它同格，不消耗物料。
            lesson.nodes.back().label = Text("guide.pumpkin.shell");
            return lesson;
        }
        if (plant.type == PlantType::PLANT_UMBRELLA) {
            lesson.steps = GuideSteps("guide.umbrella");
            lesson.tip = Text("guide.umbrella.tip");
            lesson.example = Text("guide.umbrella.example");
            lesson.nodes = {{PlantTopic(PlantType::PLANT_PEASHOOTER), Vector(565, 370)}, {topic, Vector(650, 410)},
                {PlantTopic(PlantType::PLANT_MELONPULT), Vector(735, 450)}};
            return lesson;
        }
        if (plant.type == PlantType::PLANT_SQUASH) {
            lesson.steps = {Text("guide.spring_squash.step1"), Text("guide.spring_squash.step2"),
                FormatText("guide.spring_squash.step3", Workshop::SpringSquashRearm)};
            lesson.tip = Text("guide.spring_squash.tip");
            lesson.example = Text("guide.spring_squash.example");
            Chain(lesson, {Topic(M::RepairAssembler), Topic(M::Feeder), topic});
            return lesson;
        }
        if (plant.type == PlantType::PLANT_DEEPWINTERMELON) {
            lesson.steps = {Text("guide.deep_wintermelon.step1"), Text("guide.deep_wintermelon.step2"),
                FormatText("guide.deep_wintermelon.step3", Workshop::DeepMelonCycle, Workshop::DeepMelonFreeze)};
            lesson.tip = Text("guide.deep_wintermelon.tip");
            lesson.example = Text("guide.deep_wintermelon.example");
            Chain(lesson, {Topic(M::MelonGrower), Topic(M::Cooler), Topic(M::Feeder), topic});
            return lesson;
        }
        if (plant.type == PlantType::PLANT_MAGNETSHROOM) {
            lesson.steps = {Text("guide.rapid_magnet.step1"), Text("guide.rapid_magnet.step2"), FormatText("guide.rapid_magnet.step3", Workshop::RapidMagnetRecharge)};
            lesson.tip = Text("guide.rapid_magnet.tip");
            lesson.example = Text("guide.rapid_magnet.example");
            Chain(lesson, {topic, PlantTopic(PlantType::PLANT_GATLINGPEA)}); lesson.edges.clear();
            return lesson;
        }
        if (plant.type == PlantType::PLANT_MENDINGCOTTON) {
            lesson.steps = {Text("guide.emergency_cotton.step1"), Text("guide.emergency_cotton.step2"), FormatText("guide.emergency_cotton.step3", Workshop::EmergencyCottonInterval, Workshop::EmergencyCottonHealing)};
            lesson.tip = Text("guide.emergency_cotton.tip");
            lesson.example = Text("guide.emergency_cotton.example");
            Chain(lesson, {Topic(M::SalvagePort), Topic(M::RepairAssembler), Topic(M::Feeder), topic});
            return lesson;
        }
        if (plant.type == PlantType::PLANT_TORCHWOOD) {
            lesson.steps = {FormatText("guide.blaze_torch.step1", plant.unlockWave), Text("guide.blaze_torch.step2"), FormatText("guide.blaze_torch.step3", Workshop::BlazeTorchDamageMultiplier)};
            lesson.tip = FormatText("guide.blaze_torch.tip", plant.cost);
            lesson.example = Text("guide.blaze_torch.example");
            Chain(lesson, {PlantTopic(PlantType::PLANT_GATLINGPEA), topic});
            return lesson;
        }
        lesson.example = Text("guide.plant.example");
        if (plant.ammo == Workshop::Ammo::Count) {
            lesson.steps = GuideSteps("guide.defense");
            lesson.tip = Text("guide.defense.tip");
            lesson.example = Text("guide.defense.example");
            Chain(lesson, {PlantTopic(PlantType::PLANT_PEASHOOTER), topic});
            lesson.edges.clear();
            if (plant.type == PlantType::PLANT_ICESTORAGENUT) {
                lesson.steps[2] = Text("guide.ice_nut.step3");
                lesson.tip = Text("guide.ice_nut.tip");
            } else if (plant.type == PlantType::PLANT_TALLNUT) lesson.tip = Text("guide.tallnut.tip");
        } else {
            lesson.steps = GuideSteps("guide.shooter");
            lesson.tip = Text("guide.shooter.tip");
            if (plant.ammo == Workshop::Ammo::Pea) Chain(lesson, {Topic(M::Grower), Topic(M::Belt), Topic(M::Feeder), topic});
            if (plant.type == PlantType::PLANT_GATLINGPEA) {
                lesson.steps = GuideSteps("guide.heavy_gatling");
                lesson.tip = FormatText("guide.heavy_gatling.tip", plant.cost);
            }
            if (plant.type == PlantType::PLANT_THREEPEATER) {
                lesson.steps = GuideSteps("guide.heavy_threepeater");
                lesson.tip = FormatText("guide.heavy_threepeater.tip", Workshop::ShooterCooldowns[0], Workshop::ShooterCooldowns[1], Workshop::ShooterCooldowns[2]);
            }
            if (plant.ammo == Workshop::Ammo::Ice) Chain(lesson, {Topic(M::Grower), Topic(M::Cooler), Topic(M::Feeder), topic});
            if (plant.ammo == Workshop::Ammo::Spore) {
                Chain(lesson, {Topic(M::SporeGrower), Topic(M::Belt), Topic(M::Feeder), topic});
                lesson.tip = Text("guide.elite_scaredy.tip");
            }
            if (plant.ammo == Workshop::Ammo::Melon) Chain(lesson, {Topic(M::MelonGrower), Topic(M::Belt), Topic(M::Feeder), topic});
            if (plant.ammo == Workshop::Ammo::IceMelon) {
                Chain(lesson, {Topic(M::MelonGrower), Topic(M::Cooler), Topic(M::Feeder), topic});
                lesson.steps[0] = Text("guide.wintermelon.step1");
                lesson.steps[1] = Text("guide.wintermelon.step2");
                lesson.tip = Text("guide.wintermelon.tip");
            }
            if (!lesson.edges.empty()) lesson.edges.back().label = Text("diagram.local_stock");
        }
        return lesson;
    }
    switch (static_cast<M>(topic)) {
    case M::Empty:
        lesson = ReadLesson("guide.production");
        Chain(lesson, {Topic(M::Grower), Topic(M::Belt), Topic(M::Feeder), PlantTopic(PlantType::PLANT_PEASHOOTER)});
        lesson.edges.back().label = Text("diagram.lane_one_stock");
        break;
    case M::PowerBox:
        lesson.purpose = Text("guide.power_box.purpose");
        lesson.steps = GuideSteps("guide.power_box");
        lesson.tip = circuits ? Text("guide.power_box.tip_circuits")
            : Text("guide.power_box.tip");
        lesson.example = Text("guide.power_box.example");
        Chain(lesson, {-3, topic, Topic(M::Grower)}, Link::Power);
        break;
    case M::RepairAssembler:
        lesson = ReadLesson("guide.repair_assembler");
        Chain(lesson, {Topic(M::SalvagePort), topic, Topic(M::Feeder), PlantTopic(PlantType::PLANT_ICESTORAGENUT)});
        lesson.edges.back().label = Text("diagram.local_kits");
        break;
    case M::Solar:
        lesson = ReadLesson("guide.solar");
        Chain(lesson, {topic, -1, Topic(M::Grower)});
        lesson.edges[0].label = Text("diagram.credit"); lesson.edges[1].label = Text("diagram.spend_sun");
        break;
    case M::Grower:
    case M::PressureGrower:
    case M::SporeGrower:
    case M::MelonGrower: {
        const auto machine = static_cast<M>(topic);
        const bool pea = machine == M::Grower || machine == M::PressureGrower;
        const auto plant = pea ? PlantType::PLANT_PEASHOOTER : machine == M::SporeGrower ? PlantType::PLANT_ELITE_SCAREDYSHROOM : PlantType::PLANT_MELONPULT;
        lesson.purpose = pea ? Text("guide.grower.purpose") : machine == M::SporeGrower ? Text("guide.spore_grower.purpose") : Text("guide.melon_grower.purpose");
        lesson.steps = GuideSteps("guide.grower");
        lesson.tip = Text("guide.grower.tip");
        if (machine == M::PressureGrower) lesson.tip = FormatText("guide.pressure_grower.tip", Workshop::PressureGrowerRate, Workshop::PressureGrowerPower, Workshop::GrowEnergy);
        lesson.example = Text("guide.grower.example");
        Chain(lesson, {topic, Topic(M::Belt), Topic(M::Feeder), PlantTopic(plant)});
        lesson.edges.back().label = Text("diagram.local_stock");
        break;
    }
    case M::Belt:
        lesson = ReadLesson("guide.belt");
        Chain(lesson, {Topic(M::Grower), topic, Topic(M::Feeder), PlantTopic(PlantType::PLANT_PEASHOOTER)});
        lesson.edges.back().label = Text("diagram.local_stock");
        break;
    case M::Feeder:
        lesson.purpose = circuits ? Text("guide.feeder.purpose_circuits") : Text("guide.feeder.purpose");
        lesson.steps = GuideSteps("guide.feeder");
        if (!circuits) lesson.steps[2] = Text("guide.feeder.step3_manual");
        lesson.tip = Text("guide.feeder.tip");
        lesson.example = Text("guide.feeder.example");
        Chain(lesson, {Topic(M::Grower), Topic(M::Belt), topic, PlantTopic(PlantType::PLANT_PEASHOOTER)});
        lesson.edges.back().label = Text("diagram.target_lane_one");
        break;
    case M::Store:
        lesson = ReadLesson("guide.store");
        Chain(lesson, {Topic(M::Grower), topic, Topic(M::Feeder), PlantTopic(PlantType::PLANT_PEASHOOTER)});
        lesson.edges.back().label = Text("diagram.local_stock");
        break;
    case M::Splitter:
        lesson.purpose = Text("guide.splitter.purpose");
        lesson.steps = GuideSteps("guide.splitter");
        if (!circuits) lesson.steps[1] = Text("guide.splitter.step2_manual");
        lesson.tip = circuits ? Text("guide.splitter.tip_circuits")
            : Text("guide.splitter.tip");
        lesson.example = Text("guide.splitter.example");
        lesson.nodes = {{Topic(M::Grower), Vector(355, 365), {}}, {topic, Vector(625, 365), {}},
            {Topic(M::Feeder), Vector(915, 365), {}}, {Topic(M::Store), Vector(625, 461), {}}};
        lesson.edges = {{0, 1}, {1, 2, Link::Material, Text("diagram.forward")}, {1, 3, Link::Material, Text("diagram.right")}};
        break;
    case M::SalvagePort:
    case M::Recycler:
        lesson.purpose = topic == Topic(M::SalvagePort) ? Text("guide.salvage_port.purpose") : Text("guide.recycler.purpose");
        lesson.steps = GuideSteps("guide.recycler");
        lesson.tip = Text("guide.recycler.tip");
        lesson.example = Text("guide.recycler.example");
        Chain(lesson, {-2, Topic(M::SalvagePort), Topic(M::Belt), Topic(M::Recycler), -1});
        break;
    case M::Cooler:
        lesson = ReadLesson("guide.cooler");
        Chain(lesson, {Topic(M::Grower), topic, Topic(M::Feeder), PlantTopic(PlantType::PLANT_SNOWPEA)});
        lesson.edges.back().label = Text("diagram.local_stock");
        break;
    case M::Switch:
        lesson = ReadLesson("guide.switch");
        Chain(lesson, {topic, Topic(M::PowerBox)}, Link::SignalA);
        break;
    case M::EnemySensor:
        lesson = ReadLesson("guide.enemy_sensor");
        Chain(lesson, {topic, Topic(M::PowerBox)}, Link::SignalA);
        break;
    case M::StockSensor:
    case M::Not:
        lesson.purpose = topic == Topic(M::StockSensor) ? Text("guide.stock_sensor.purpose") : Text("guide.not.purpose");
        lesson.steps = GuideSteps("guide.stock_control");
        lesson.tip = Text("guide.stock_control.tip");
        lesson.example = Text("guide.stock_control.example");
        Chain(lesson, {Topic(M::StockSensor), Topic(M::Not), Topic(M::PowerBox)}, Link::SignalA);
        break;
    case M::And:
        lesson = ReadLesson("guide.and");
        Gate(lesson, M::And, M::EnemySensor, M::Not);
        lesson.nodes[0].label = Text("diagram.enemy_lane_three"); lesson.nodes[1].label = Text("diagram.stock_inverted");
        lesson.nodes[3].topic = Topic(M::Feeder); lesson.edges[2].kind = Link::SignalB; lesson.edges[2].label = Text("diagram.input_b");
        break;
    case M::Or:
        lesson = ReadLesson("guide.or");
        Gate(lesson, M::Or, M::Not, M::Not);
        lesson.nodes[0].label = Text("diagram.stock_one_inverted"); lesson.nodes[1].label = Text("diagram.stock_three_inverted");
        break;
    case M::Timer:
        lesson = ReadLesson("guide.timer");
        Chain(lesson, {topic, Topic(M::PowerBox)}, Link::SignalA);
        break;
    case M::Latch:
        lesson = ReadLesson("guide.latch");
        Gate(lesson, M::Latch, M::Not, M::StockSensor);
        lesson.nodes[0].label = Text("diagram.low_stock"); lesson.nodes[1].label = Text("diagram.high_stock");
        break;
    case M::DelayRelay:
        lesson = ReadLesson("guide.delay_relay");
        Chain(lesson, {Topic(M::EnemySensor), topic, Topic(M::PowerBox)}, Link::SignalA);
        break;
    case M::Pulse:
        lesson = ReadLesson("guide.pulse");
        Chain(lesson, {Topic(M::EnemySensor), topic, Topic(M::PowerBox)}, Link::SignalA);
        break;
    case M::StockRegulator:
        lesson = ReadLesson("guide.stock_regulator");
        Chain(lesson, {topic, Topic(M::PowerBox)}, Link::SignalA);
        break;
    case M::Counter:
        lesson = ReadLesson("guide.counter");
        Chain(lesson, {Topic(M::Feeder), topic, Topic(M::Feeder)}, Link::MeasureA);
        lesson.nodes[0].label = Text("diagram.feeder_count"); lesson.nodes[2].label = Text("diagram.feeder_select");
        lesson.edges[1].kind = Link::SignalB; lesson.edges[1].label = Text("diagram.select_b");
        break;
    case M::Cannon:
        lesson = ReadLesson("guide.cannon");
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
    for (const int topic : Workshop::GuideTopics(mGuideSeenWave, -1, World().BaseDifficulty())) {
        if (topic == Workshop::CommanderGuide) continue;
        if (topic == Workshop::CommissionGuide || topic == Workshop::ReactorServiceGuide || topic == static_cast<int>(M::PressureGrower)
            || (topic >= static_cast<int>(M::DelayRelay) && topic <= static_cast<int>(M::WellPump))
            || Workshop::IsFieldDevice(Workshop::TopicMachine(topic)) || topic == Topic(M::Xor)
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
    builder.Button("", Vector(689, 43), Vector(217, 34), 15, [this] { OpenPractice(RecommendedPracticeLesson(mGuideTopics[mGuidePage])); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    builder.Button("A/B 接线演示", Vector(486, 43), Vector(188, 34), 16, [this] {
        OpenSignalDemo(Workshop::TopicMachine(mGuideTopics[mGuidePage]));
    }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    mGuide = builder.Show();
    mGuide->GetButton(17)->SetEnabled(World().Unlocked(M::Switch));
    if (newUnlocks) {
        std::vector<std::string> keys;
        for (int id : mGuideTopics) keys.push_back(Workshop::GuideKey(id));
        RememberTutorials(keys);
    }
    for (int i = 0; i < 10 + kContentsRows; ++i) {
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
    // 已过解锁波次的基地合并补看新火控。旧探头保持原重型规则，选兵种的用法见重炮页。
    if (mGuideSeenWave >= Workshop::Describe(M::ShockMortar).unlockWave)
        for (const auto type : {M::ShockMortar, M::Railgun, M::Xor})
            if (mGuideSeenWave >= Workshop::Describe(type).unlockWave && World().Unlocked(type)) topics.push_back(Topic(type));
    const int umbrella = PlantTopic(PlantType::PLANT_UMBRELLA);
    if (mGuideSeenWave >= Workshop::GuideUnlockWave(umbrella) && !TutorialSeen(Workshop::GuideKey(umbrella)))
        topics.push_back(umbrella);
    // 已经过第17波的基地也要在准备期看到新增水路和检修规则。两页合并提示一次。
    if (mGuideSeenWave >= Workshop::ReactorUnlockWave) {
        for (int id : {static_cast<int>(M::WellPump), Workshop::ReactorServiceGuide})
            if (!TutorialSeen(Workshop::GuideKey(id))) topics.push_back(id);
    }
    // 旧档的阅读进度可能早已超过门槛，仍需补提示。放在同批首项，避免被其他补充图解盖住。
    if (World().CompletedWaves() >= Workshop::CommanderUnlockWave(World().BaseDifficulty())
        && !TutorialSeen(Workshop::GuideKey(Workshop::CommanderGuide))) {
        std::erase(topics, Workshop::CommanderGuide);
        topics.insert(topics.begin(), Workshop::CommanderGuide);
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
    Label(mGuideUnlockWave < 0 ? "戴夫的图解指南" : mGuideTopics[mGuidePage] == Workshop::CommanderGuide
        ? std::format("{}基地 · 敌方指挥官已上阵", World().DifficultyName()) : mGuideUnlockWave <= mGuideSeenWave ? "已解锁设备 · 补充图解"
        : "守住第 " + std::to_string(mGuideUnlockWave) + " 波 · 新内容已解锁", 76, 49, 24, kGreen);
    Label(mGuideUnlockWave >= 0 ? "这次解锁" : "已解锁目录", 88, 101, 17, kGreen);
    const int topic = mGuideTopics[mGuidePage]; const auto lesson = Explain(topic, World().Unlocked(M::Switch));
    auto picture = [this, g](int id, float x, float y, float size) {
        if (id == Workshop::ReactorServiceGuide) id = Topic(M::Reactor);
        if (id == Workshop::CommanderGuide) id = Topic(M::HeavyProbe);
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
        else DrawMachineImage(g, Workshop::TopicMachine(id), x, y, size / 57);
    };
    Label(TopicName(topic), 280, 93, 25, kGreen);
    picture(topic, 288, 144, 100);
    DrawGuideLine(g, lesson.purpose, 408, 137, 1026, 17);
    for (int i = 0; i < 3; ++i) DrawGuideLine(g, lesson.steps[i], 408, 175 + i * 29.0f, 1026, 16);
    if (topic == 0) Label(TouchControls() ? Text("guide.controls.touch") : Text("guide.controls.desktop"), 280, 261, 13);
    if (topic != Workshop::PowerGuide) DrawGuideLine(g, lesson.tip, 280, 282, 1026, 14, kGreen);
    g->FillRect(276, 312, 750, 192, glm::vec4(220, 224, 184, 255));
    DrawGuideLine(g, lesson.example, 291, 319, 1011, 16, kGreen);
    for (const auto& edge : lesson.edges) {
        const auto source = lesson.nodes[edge.from].pos;
        auto target = lesson.nodes[edge.to].pos;
        const int port = edge.kind == Link::SignalB ? 1 : 0;
        const bool measuring = edge.kind == Link::MeasureA;
        const bool signal = measuring || edge.kind == Link::SignalA || edge.kind == Link::SignalB;
        // 同一台设备的 A、B 口分上下两排，让相近斜率的连线也能各自落在完整的角标上。
        if (signal && std::ranges::any_of(lesson.edges, [&](const Edge& other) {
            return other.to == edge.to && other.kind == (port ? Link::SignalA : Link::SignalB);
        })) target.y += port ? 12.f : -12.f;
        auto direction = target - source;
        const float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
        direction = direction * (1.0f / length);
        // 分流器向下出料时，连线须避开节点图标下方的名称。
        const auto inset = [&](float down) {
            if (down <= .8f) return 34.0f;
            return (27.0f + g->MeasureTextSize("Mg", ResourceKeys::Fonts::FONT_FZCQ, 13).y + 3.0f) / down;
        };
        const auto start = source + direction * inset(direction.y);
        const auto end = target - direction * (inset(-direction.y) + (measuring ? 6.f : 0.f));
        const bool powerWire = edge.kind == Link::Power;
        const auto color = powerWire ? glm::vec4(177, 128, 20, 255) : signal ? SignalWireColor(port, false) : kGreen;
        if (signal) DrawSignalWire(g, start, end, port, true, measuring);
        else g->DrawLine(start.x, start.y, end.x, end.y, color);
        const Vector normal(-direction.y, direction.x);
        const auto tip = signal ? end - direction * (measuring ? 14.f : 9.f) : end;
        const auto a = tip - direction * 8 + normal * 4, b = tip - direction * 8 - normal * 4;
        g->DrawLine(a.x, a.y, tip.x, tip.y, color); g->DrawLine(b.x, b.y, tip.x, tip.y, color);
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
    } else if (topic == Topic(M::PowerBox)) Label(Text("guide.legend.power"), 280, 508, 12);
    else Label(std::any_of(lesson.edges.begin(), lesson.edges.end(), [](const Edge& edge) { return edge.kind == Link::SignalA || edge.kind == Link::SignalB || edge.kind == Link::MeasureA; })
        ? Text("guide.legend.signal")
        : Text("guide.legend.material"), 280, 508, 12);
    Label(std::to_string(mGuidePage + 1) + " / " + std::to_string(mGuideTopics.size()) + "  " + Text("guide.footer"), 280, 542, 13);
    for (int i = 0; i < 5; ++i) mGuide->GetButton(i)->Draw(g);
    mGuide->GetButton(16)->Draw(g);
    if (mGuide->GetButton(17)->IsEnabled()) mGuide->GetButton(17)->Draw(g);
    const int first = mGuidePage / kContentsRows * kContentsRows;
    for (int row = 0; row < kContentsRows && first + row < static_cast<int>(mGuideTopics.size()); ++row) mGuide->GetButton(5 + row)->Draw(g);
}
