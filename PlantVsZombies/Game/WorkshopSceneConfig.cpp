#include "Workshop/WorkshopGuide.h"
#include "WorkshopScene.h"
#include "Board/Board.h"
#include "Workshop/WorkshopText.h"
#include "../GameApp.h"
#include <algorithm>
#include <format>

namespace {
using M = Workshop::Machine;
const glm::vec4 kConfigInk{58, 52, 35, 255}; // 配置正文颜色
const glm::vec4 kConfigGreen{51, 103, 49, 255}; // 当前方案和状态标题颜色
const glm::vec4 kConfigGold{255, 229, 144, 255}; // 按钮文字颜色
void Label(const std::string& text, float x, float y, int size = 16, glm::vec4 color = kConfigInk) {
    GameAPP::GetInstance().DrawText(text, Vector(x, y), color, ResourceKeys::Fonts::FONT_FZCQ, size);
}

}

void WorkshopScene::CloseMachineConfig() {
    if (mEnemyPicker) mEnemyPicker->Close();
    mEnemyPicker.reset();
    if (mPipeMap) mPipeMap->Close();
    mPipeMap.reset();
    if (mCleanupDialog) mCleanupDialog->Close();
    mCleanupDialog.reset();
    if (mMachineConfig) mMachineConfig->Close();
    mMachineConfig.reset(); mConfigControls.clear(); mConfigMachine = -1; mConfigNotice.clear();
}

/** 显式配置两套方案与计量方式；查看时保留手动暂停状态。 */
void WorkshopScene::OpenMachineConfig(int index) {
    if (mLoadFailed || index < 0 || index >= Workshop::CellCount || World().Cells()[index].type == M::Empty
        || mUIManager.GetTopActiveMessageBox()) return;
    mConfigMachine = index; mConfigNotice.clear(); CancelMapGesture(); ClearFrontPreview(); mTooltipLines.clear(); mHoverKey = -1;
    const auto type = World().Cells()[index].type;
    auto builder = GameMessageBox::Builder(Vector(550, 300)).Panel(900, 540);
    std::vector<std::string> keys;
    auto add = [&](const std::string& key, const std::string& text, float x, float y, float width, std::function<void()> callback) {
        keys.push_back(key);
        builder.Button(text, Vector(x, y), Vector(width, 31), 14, std::move(callback), ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    };
    auto action = [this](const std::string& name, int value = 0) { SubmitAction(name, mConfigMachine, "", value); };
    add("cfg_close", "返回", 888, 48, 88, [this] { CloseMachineConfig(); });
    add("cfg_reason", "看原因", 665, 48, 105, [this] { OpenMachineReason(mConfigMachine); });
    add("cfg_guide", "图解", 785, 48, 88, [this, type] { OpenGuide(Workshop::MachineTopic(type)); });
    if (World().Unlocked(M::Switch) && !Workshop::CanUpgradeMachine(type)
        && (Workshop::HasSignalInput(type,0) || Workshop::HasSignalOutput(type)))
        add("cfg_demo", "A/B 接线演示", 480, 48, 170, [this,type] { OpenSignalDemo(type); });
    if (Workshop::CanUpgradeMachine(type))
        add("cfg_upgrade", "升级", 480, 48, 170, [action] { action("upgrade_machine"); });
    if (type == M::PowerBox || Workshop::IsPowerFacility(type) || Workshop::RatedPower(type) > 0)
        add("cfg_disconnect_power", "断开供电", 140, 173, 165, [action] { action("disconnect_power"); });
    if (type == M::Feeder) {
        // 方案卡下方左侧保留两行配送说明，右侧两项操作各自占一行。
        add("cfg_enabled", "手动开关", 755, 433, 190, [action] { action("configure"); });
        add("cfg_cleanup", "清理旧料…", 755, 473, 190, [this] { ConfirmCargoCleanup(); });
    }
    if (World().Unlocked(M::Switch)) {
        add("cfg_disconnect_a", "断开 A", 699, 124, 120, [action] { action("disconnect_a"); });
        add("cfg_disconnect_b", "断开 B", 835, 124, 120, [action] { action("disconnect_b"); });
    }
    if (Workshop::IsFieldDevice(type)) {
        if (Workshop::IsArtillery(type)) {
            for (int plan = 0; plan < 2; ++plan) {
                const float x = plan ? 575.f : 143.f;
                const auto suffix = std::to_string(plan);
                add("cfg_plan"+suffix,"切换方案",x+211,177,164,[action,plan] { action("plan",plan); });
                add("cfg_route"+suffix,"选择路线",x,221,154,[this,action,plan] {
                    const auto& c = World().Cells()[mConfigMachine];
                    action(plan ? "route1" : "route0",((plan ? c.route2 : c.route)+1) % Workshop::Rows);
                });
                if (type == M::Railgun) add("cfg_enemy"+suffix,"选择目标",x+164,221,211,[this,plan] { OpenEnemyPicker(plan); });
            }
        } else if (type != M::ChargeProbe && type != M::Controller && type != M::Replanter)
            add("cfg_route0","选择路线",143,192,169,[this,action] { action("route0",(World().Cells()[mConfigMachine].route + 1) % Workshop::Rows); });
        if (type == M::HeavyProbe) add("cfg_enemy0","选择目标",332,192,236,[this] { OpenEnemyPicker(0); });
        if (type == M::Proximity || type == M::HealthProbe || type == M::Vacancy)
            add("cfg_column","切换列",327,192,130,[this] { ChangeFieldTarget(0,1); });
        if (type == M::HealthProbe || type == M::Vacancy)
            add("cfg_layer","选择层",470,192,137,[this] { ChangeFieldTarget(1,1); });
        if (type == M::HealthProbe)
            add("cfg_species","按品种",143,245,273,[this] { ChangeFieldTarget(2,1); });
        if (Workshop::UsesPlantSlot(type)) add("cfg_bind",type == M::Replanter ? "去前线记住" : "去前线指定",
            724,192,208,[this] { BeginFieldBinding(); });
        if (type == M::HealthProbe || type == M::FireWatch || type == M::ChargeProbe || type == M::ShockMortar) {
            for (int i=0; i<4; ++i) {
                const int delta = std::array{-5,-1,1,5}[i];
                add("cfg_setting"+std::to_string(i),delta < 0 ? std::to_string(delta) : "+"+std::to_string(delta),
                    481+i*114.f,type == M::ShockMortar ? 274.f : 302.f,101,[this,action,type,delta] {
                        const int limit = type == M::ShockMortar ? Workshop::MortarMaxTargets : type == M::FireWatch ? 30 : 100;
                        action("setting",std::clamp(World().Cells()[mConfigMachine].setting+delta,1,limit));
                    });
            }
        }
        if (!Workshop::IsProbe(type)) {
            add("cfg_manual","自动 / 待机",143,404,208,[action] { action("configure"); });
            add("cfg_activate","手动启动",727,404,205,[this] {
                mConfigNotice = mBoard->ActivateWorkshopDevice(mConfigMachine);
                if (mConfigNotice.empty()) { mConfigNotice = "已启动，已扣除本次用电。"; SaveBase(); }
            });
        }
    }
    if (Workshop::HasSelectionInput(type) && !Workshop::IsArtillery(type)) {
        add("cfg_plan0", "手动方案 1", (type == M::Splitter || type == M::PowerBox ? 140.0f : 235.0f), (type == M::Splitter ? 172.0f : type == M::PowerBox ? 253.0f : 382.0f), 190, [action] { action("plan", 0); });
        add("cfg_plan1", "手动方案 2", (type == M::Splitter || type == M::PowerBox ? 345.0f : 665.0f), (type == M::Splitter ? 172.0f : type == M::PowerBox ? 253.0f : 382.0f), 190, [action] { action("plan", 1); });
    }
    if (type == M::Feeder || type == M::Cannon) {
        for (int plan = 0; plan < 2; ++plan) {
            const float x = plan ? 573.0f : 143.0f;
            add("cfg_route" + std::to_string(plan), "目标路线", x, 322, 155, [this, action, plan] {
                const auto& c = World().Cells()[mConfigMachine];
                action(plan ? "route1" : "route0", ((plan ? c.route2 : c.route) + 1) % Workshop::Rows);
            });
            add("cfg_filter" + std::to_string(plan), "弹种", x + 168, 322, 210, [this, action, plan, type] {
                const auto& c = World().Cells()[mConfigMachine]; const int current = plan ? c.filter2 : c.filter;
                int next = type == M::Cannon ? (current == static_cast<int>(Workshop::Ammo::Melon) && World().CompletedWaves() >= 8
                    ? static_cast<int>(Workshop::Ammo::IceMelon) : static_cast<int>(Workshop::Ammo::Melon))
                    : current >= Workshop::AmmoCount - 1 ? -1 : current + 1;
                while (next >= 0 && !World().ItemUnlocked(next)) next = next >= Workshop::AmmoCount - 1 ? -1 : next + 1;
                action(plan ? "filter1" : "filter0", next);
            });
        }
    }
    if (type == M::Splitter) {
        add("cfg_split_normal", "轮流 / 筛选 / 优先", 140, 233, 220, [action] { action("strict_split", 0); });
        add("cfg_split_strict", "严格按方案选路", 378, 233, 220, [action] { action("strict_split", 1); });
    }
    if (type == M::Counter) {
        add("cfg_counter_mode", "计数来源", 140, 176, 260, [this, action] { action("counter_mode", (static_cast<int>(World().Cells()[mConfigMachine].counterMode) + 1) % 3); });
        add("cfg_counter_output", "输出方式", 420, 176, 300, [this, action] { action("counter_output", 1 - static_cast<int>(World().Cells()[mConfigMachine].counterOutput)); });
        add("cfg_counter_reset", "计数清零", 760, 330, 180, [action] { action("counter_reset"); });
    }
    if (Workshop::IsStockSensor(type) || type == M::EnemySensor) {
        add("cfg_route0", "目标路线", 140, 176, 200, [this, action] { action("route0", (World().Cells()[mConfigMachine].route + 1) % Workshop::Rows); });
    }
    if (type == M::Counter || Workshop::IsStockSensor(type) || type == M::Store || type == M::Splitter) {
        add("cfg_filter0", "筛选", 140, type == M::Splitter ? 282.0f : 230.0f, 260, [this, action] {
            const int current = World().Cells()[mConfigMachine].filter;
            int next = current >= Workshop::ItemCount - 1 ? -1 : current + 1;
            while (next >= 0 && !World().ItemUnlocked(next)) next = next >= Workshop::ItemCount - 1 ? -1 : next + 1;
            action("filter0", next);
        });
    }
    if (Workshop::IsTimedLogic(type) || Workshop::IsStockSensor(type) || type == M::EnemySensor || type == M::Counter) {
        for (int i = 0; i < 4; ++i) {
            const int delta = std::array<int, 4>{-5, -1, 1, 5}[i];
            add("cfg_setting" + std::to_string(i), delta < 0 ? std::to_string(delta) : "+" + std::to_string(delta), 140 + i * 125.0f, 330, 110,
                [this, action, delta, type] {
                    const auto& c = World().Cells()[mConfigMachine];
                    action("setting", std::clamp(c.setting + delta, 1, Workshop::IsTimedLogic(type) ? 120 : type == M::StockRegulator ? c.upperSetting - 1 : 1000000));
                });
        }
    }
    if (type == M::StockRegulator) for (int i = 0; i < 4; ++i) {
        const int delta = std::array<int, 4>{-5, -1, 1, 5}[i];
        add("cfg_upper" + std::to_string(i), delta < 0 ? std::to_string(delta) : "+" + std::to_string(delta), 140 + i * 125.0f, 430, 110,
            [this, action, delta] {
                const auto& c = World().Cells()[mConfigMachine];
                action("upper_setting", std::clamp(c.upperSetting + delta, c.setting + 1, 1000000));
            });
    }
    if (Workshop::CanSwitchMachine(type) && !Workshop::IsFieldDevice(type) && type != M::Switch && type != M::PowerBox
        && type != M::Feeder && type != M::Cannon && type != M::Reactor && Workshop::RatedPower(type) == 0)
        add("cfg_enabled","手动开关",140,455,190,[action] { action("configure"); });
    if (type == M::Switch || type == M::Cannon || type == M::PowerBox)
        add("cfg_manual", "自动 / 待机", type == M::Cannon ? 628.0f : type == M::PowerBox ? 565.0f : 140.0f, type == M::Cannon ? 458.0f : type == M::PowerBox ? 253.0f : 190.0f, 150, [action] { action("configure"); });
    if (Workshop::RatedPower(type) > 0 || type == M::Reactor)
        add("cfg_power", "加工电源", 140, 458, 190, [this, action] { action("machine_running", !World().Cells()[mConfigMachine].manual); });
    if (type == M::Cannon) add("cfg_fire", "手动齐射", 798, 458, 150, [action] { action("fire_cannon"); });
    if (type == M::Reactor) {
        for (int p = 0; p < 2; ++p) {
            const float x = 140 + 420.f * p;
            add("cfg_map" + std::to_string(p), "水源地图", x, 397, 205, [this, p] { OpenPipeMap(p); });
            add("cfg_pipe" + std::to_string(p), "接回水管", x + 218, 397, 160, [action, p] { action("reactor_service", p); });
        }
        add("cfg_normal", "常规档", 345, 458, 135, [action] { action("reactor_mode", 0); });
        add("cfg_boost", "超载档", 490, 458, 135, [action] { action("reactor_mode", 1); });
        add("cfg_stop", "紧急停机", 635, 458, 135, [action] { action("reactor_mode", 2); });
        add("cfg_rebuild", "检修机组", 780, 458, 170, [action] { action("reactor_restore"); });
    }
    if (type == M::Cooler || type == M::Feeder || type == M::Cannon) {
        // 空白区拆成互不重叠的命中块，复用模态按钮输入；不能遮住路线/弹种按钮。
        for (int plan = 0; plan < 2; ++plan) {
            const float x = 125 + 430.0f * plan;
            int region = 0;
            auto area = [&](float dx, float y, float w, float h) {
                keys.push_back("cfg_card" + std::to_string(plan) + "_" + std::to_string(region++));
                builder.Button("", Vector(x + dx, y), Vector(w, h), 12, [this, action, plan] {
                    if (World().Cells()[mConfigMachine].type == M::Cooler && plan == 1 && World().CompletedWaves() < 8) mConfigNotice = "守住第 8 波后开放冰瓜配方。";
                    else if (World().Cells()[mConfigMachine].inputs[1] >= 0) mConfigNotice = "电路正在选择方案；手动切换前请先断开 B。";
                    else action("plan", plan);
                }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
            };
            if (type == M::Cooler) area(0, 210, 420, 172);
            else {
                area(0, 210, 420, 112); area(0, 353, 420, 29);
                area(0, 322, 18, 31); area(173, 322, 13, 31); area(396, 322, 24, 31);
            }
            area(0, 382, 110, 31); area(300, 382, 120, 31); area(0, 413, 420, 9);
        }
    }
    mMachineConfig = builder.Show(); mConfigControls.clear();
    for (size_t i = 0; i < keys.size(); ++i) {
        auto button = mMachineConfig->GetButton(i);
        button->SetTextColor(kConfigGold); button->SetHoverTextColor(glm::vec4(255, 251, 210, 255));
        mConfigControls.emplace(keys[i], button);
    }
    mMachineConfig->SetCustomDraw([this](Graphics* g) { DrawMachineConfig(g); });
    RefreshMachineConfig();
}

void WorkshopScene::RefreshMachineConfig() {
    if (!mMachineConfig || mConfigMachine < 0) return;
    const auto& c = World().Cells()[mConfigMachine];
    auto set = [&](const std::string& key, const std::string& text, bool enabled = true) {
        if (auto it = mConfigControls.find(key); it != mConfigControls.end()) {
            it->second->SetText(text, ResourceKeys::Fonts::FONT_FZCQ, 14); it->second->SetEnabled(enabled);
        }
    };
    set("cfg_disconnect_power", "断开供电", c.powerSource != -1);
    set("cfg_disconnect_a", "断开 A", c.inputs[0] >= 0);
    if (c.type == M::Reactor) {
        const auto& r = World().ReactorAt(mConfigMachine);
        const bool prep = World().State() == Workshop::Phase::Planning;
        for (int p = 0; p < 2; ++p) {
            set("cfg_map" + std::to_string(p), prep ? "地图选井" : "查看水源地图");
            set("cfg_pipe" + std::to_string(p), prep ? "免费接回" : "抢修 1 包",
                r.loose[p] && (prep || (!r.wreck && r.repairing < 0 && World().ReactorKits() > 0)));
        }
        const bool run = World().State() == Workshop::Phase::Assault && !r.stopped && !r.wreck && c.IsScheduledReactor();
        set("cfg_normal", "常规档", run && r.boost);
        set("cfg_boost", "超载档", run && !r.boost && !r.legacyCooling && !World().ReactorHeldAtNormal(mConfigMachine));
        set("cfg_power", c.manual ? "本波核电：启动" : "本波核电：停机",
            prep && (c.manual || (!r.wreck && !r.NeedsCooldownBeforeStart())));
        set("cfg_stop", "紧急停机", run);
        set("cfg_rebuild", std::format("检修 {} 阳光", Workshop::Describe(c.type).cost / 4), prep && r.wreck && World().Energy() >= Workshop::Describe(c.type).cost / 4);
    }
    set("cfg_disconnect_b", "断开 B", c.inputs[1] >= 0);
    set("cfg_upgrade", std::format("升级 Lv.{} · {} 阳光", c.level + 1, Workshop::UpgradeCost(Workshop::Describe(c.type).cost, c.level)),
        World().CanBuyUpgrade(Workshop::Describe(c.type).cost, c.level));
    const auto obsolete = World().ObsoleteCargo(mConfigMachine);
    set("cfg_cleanup", "清理旧料…", std::accumulate(obsolete.begin(), obsolete.end(), 0) > 0);
    set("cfg_plan0", c.type == M::PowerBox ? "方案1：普通供电" : c.type == M::Splitter ? "正前方" : c.inputs[1] >= 0 ? "由电路选择" : World().ActivePlan(mConfigMachine) == 0 ? "正在使用" : "点击使用此方案", c.inputs[1] < 0);
    set("cfg_plan1", c.type == M::PowerBox ? "方案2：优先供电" : c.type == M::Splitter ? "右侧" : c.inputs[1] >= 0 ? "由电路选择" : World().ActivePlan(mConfigMachine) == 1 ? "正在使用" : "点击使用此方案", c.inputs[1] < 0 && (c.type != M::Cooler || World().CompletedWaves() >= 8));
    for (int plan = 0; plan < 2; ++plan) {
        const bool sensor = Workshop::IsStockSensor(c.type) || c.type == M::EnemySensor;
        set("cfg_route" + std::to_string(plan), std::string(sensor ? "监视：第 " : "送往：第 ") + std::to_string((plan ? c.route2 : c.route) + 1) + " 路");
        const int filter = plan ? c.filter2 : c.filter;
        set("cfg_filter" + std::to_string(plan), std::string(Workshop::IsStockSensor(c.type) ? "检测：" : c.type == M::Counter ? "计量：" : "接收：") + (filter == 0 ? "普通豌豆" : filter == 1 ? "寒冰豌豆" : Workshop::AmmoName(filter)),
            !(c.type == M::Counter && c.counterMode == Workshop::CounterMode::Signal) && !(c.type == M::Splitter && c.strictSplit));
    }
    if (Workshop::IsFieldDevice(c.type)) {
        const auto* def = Workshop::FindPlant(static_cast<PlantType>(c.field.species));
        set("cfg_route0",std::format("第 {} 路  ·  切换",c.route+1));
        if (Workshop::IsArtillery(c.type)) set("cfg_route1",std::format("第 {} 路  ·  切换",c.route2+1));
        if (c.type == M::HeavyProbe || c.type == M::Railgun)
            for (int plan = 0; plan < 2; ++plan)
                set("cfg_enemy"+std::to_string(plan),std::string("目标 · ")+Workshop::EnemyName(c.field.enemies[plan]));
        set("cfg_column",std::format("第 {} 列",c.field.column+1),!def);
        set("cfg_layer",c.field.shell ? "外层南瓜" : "内层植物",!def);
        set("cfg_species",def ? std::string("整路查找  ·  ")+def->name : "只看单格  ·  点此改查品种");
    }
    set("cfg_counter_mode", std::string("计数：") + std::array<const char*, 3>{"A 口从假变真", "来源机器产出", "来源机器出库 / 发射"}[static_cast<int>(c.counterMode)]);
    set("cfg_counter_output", c.counterOutput == Workshop::CounterOutput::Hold ? "输出：达标后保持真" : "输出：每批完成切换真假");
    set("cfg_enabled", c.manual ? "机器开启 · 点此关闭" : "机器关闭 · 点此开启");
    set("cfg_manual", (c.type == M::Switch || c.type == M::PowerBox) ? (c.manual ? "开关：开" : "开关：关") : (c.manual ? "自动：开" : "自动：待机"));
    if (c.type != M::Reactor) set("cfg_power", c.manual ? "加工电源：开" : "加工电源：关");
    set("cfg_fire", "手动齐射", c.type == M::Cannon && World().State() == Workshop::Phase::Assault && c.volleyRemaining == 0 && c.clock >= Workshop::CannonChargeSeconds
        && c.Inventory(static_cast<Workshop::Ammo>(World().ActiveFilter(mConfigMachine))) >= Workshop::CannonVolleySize);
    for (int i = 0; i < 4; ++i) if (auto it = mConfigControls.find("cfg_setting" + std::to_string(i)); it != mConfigControls.end()) {
        const int delta = std::array<int, 4>{-5, -1, 1, 5}[i];
        it->second->SetEnabled(std::clamp(c.setting + delta, 1, c.type == M::FireWatch ? 30 : c.type == M::ShockMortar ? Workshop::MortarMaxTargets : Workshop::IsProbe(c.type) ? 100 : Workshop::IsTimedLogic(c.type) ? 120 : c.type == M::StockRegulator ? c.upperSetting - 1 : 1000000) != c.setting);
    }
    for (int i = 0; i < 4; ++i) if (auto it = mConfigControls.find("cfg_upper" + std::to_string(i)); it != mConfigControls.end()) {
        const int delta = std::array<int, 4>{-5, -1, 1, 5}[i];
        it->second->SetEnabled(std::clamp(c.upperSetting + delta, c.setting + 1, 1000000) != c.upperSetting);
    }
    set("cfg_counter_reset", "计数清零", c.count != 0 || c.signal);
    for (const auto& [key, button] : mConfigControls) if (key.starts_with("cfg_card"))
        button->SetEnabled(c.inputs[1] < 0 && !(key.starts_with("cfg_card1") && c.type == M::Cooler && World().CompletedWaves() < 8));
}

void WorkshopScene::DrawMachineConfig(Graphics* g) {
    if (!mMachineConfig || !mMachineConfig->IsActive() || mConfigMachine < 0) return;
    const auto& c = World().Cells()[mConfigMachine]; const auto type = c.type;
    g->FillRect(100, 30, 900, 540, glm::vec4(234, 224, 182, 255));
    g->DrawRect(100, 30, 900, 540, kConfigGreen);
    Label(std::string(Workshop::Describe(type).name) + " · 运行配置", 130, 55, 25, kConfigGreen);
    if (Workshop::CanUpgradeMachine(type)) {
        const auto cost = Workshop::UpgradeCost(Workshop::Describe(type).cost, c.level);
        Label(c.level == Workshop::MaxUpgradeLevel ? "已满级" : World().CompletedWaves() < Workshop::UpgradeWaves[c.level]
            ? std::format("守住第 {} 波后可升级", Workshop::UpgradeWaves[c.level]) : std::format("升级需 {} 阳光", cost), 480, 82, 12);
    }
    const auto& intro = Workshop::IsFieldDevice(type) ? Workshop::Describe(type).Description()
        : Workshop::Text(type == M::Feeder ? "config.feeder_intro" : "config.intro");
    const auto font = ResourceKeys::Fonts::FONT_FZCQ;
    g->DrawText(intro,font,15,kConfigInk,130,96,std::min(1.f,840.f/std::max(1.f,g->MeasureTextWidth(intro,font,15))));
    auto connection = [&](int port) {
        const int source = c.inputs[port];
        const auto label = Workshop::PortLabel(c,port) + " · ";
        if (source < 0) return label + "未接，" + Workshop::UnwiredAction(c,port);
        const auto& input = World().Cells()[source];
        return label + Workshop::Describe(input.type).name + " " +
            (Workshop::ReadsQuantity(c,port) ? "（读数量）" : Workshop::SignalName(input.signal));
    };
    const bool circuits = World().Unlocked(M::Switch);
    for (int port = 0; circuits && port < 2; ++port) if (Workshop::HasSignalInput(type,port)) {
        const auto text = connection(port);
        g->DrawText(text,font,14,SignalWireColor(port,false),140+port*275.f,133,
            std::min(1.f,265.f/std::max(1.f,g->MeasureTextWidth(text,font,14))));
    }
    if (Workshop::RatedPower(type) > 0 || type == M::PowerBox) {
        const auto source = c.powerSource;
        Label(source == Workshop::MainPowerSource ? "供电来源：总站" : source < 0 ? (type == M::PowerBox || Workshop::IsPowerFacility(type) ? "未接总站：点总站，再点本机" : "未接电：按P先点配电箱，再点机器") : std::format("供电来源：配电箱 ({},{})", Workshop::FactoryRow(source) + 1, Workshop::FactoryColumn(source) + 1), 325, 183, 15, kConfigGreen);
    }
    if (type == M::Splitter) {
        const bool wired = circuits && c.inputs[1] >= 0;
        const auto rule = wired ? Workshop::PortAction(c,1) : Workshop::UnwiredAction(c,1);
        std::string status = std::string(wired ? "B 口 · " : "") + rule;
        if (c.strictSplit || (wired && c.filter < 0)) {
            status += c.strictSplit ? " · 当前只走" : " · 当前优先走";
            status += World().ActivePlan(mConfigMachine) ? "右侧" : "正前方";
        }
        Label(status, 548, 180, 15, kConfigGreen);
    }
    if (Workshop::IsFieldDevice(type)) {
        DrawFieldConfig(g);
    } else if (type == M::Feeder || type == M::Cannon || type == M::Cooler) {
        DrawProfileCards(g);
    } else if (type == M::PowerBox) {
        const auto b = World().Distribution().branches[mConfigMachine];
        Label(std::format("当前：{} · 需求 {:.1f} / 分到 {:.1f} kW", b.priority ? "优先供电" : "普通供电", b.demand, b.allocated), 140, 325, 18, kConfigGreen);
        Label(b.demand > 0 ? std::format("供电率 {:.0f}% → 本支路加工速度 {:.0f}%", b.allocated / b.demand * 100, b.speed * 100)
            : b.connected && !b.enabled ? "支路已关闭 · 不占电力" : "暂无用电需求", 140, 361, 18, kConfigGreen);
        Label(Workshop::Text("config.power_box.allocation"), 140, 400, 15);
        Label(Workshop::Text("config.power_box.speed"), 140, 430, 15);
        Label(circuits ? Workshop::Text("config.power_box.circuits") : Workshop::Text("config.power_box.manual"), 140, 475, 15);
    } else if (type == M::Reactor) {
        const auto& r = World().ReactorAt(mConfigMachine);
        Label(std::format("{} · 核电抢修包 × {}", World().Status(mConfigMachine), World().ReactorKits()), 340, 183, 17);
        if (World().State() == Workshop::Phase::Assault && World().ReactorHeldAtNormal(mConfigMachine))
            Label("B 口锁定常规档", 490, 464, 15, kConfigGreen);
        auto& resources = ResourceManager::GetInstance();
        g->DrawTexture(resources.GetTexture("IMAGE_WORKSHOP_REACTOR_DIAL", false), 140, 218, 330, 145);
        // 表盘绘制坐标为 330×145，轴心 (165,99)，96 kW 对齐两色弧带的交界。
        g->PushTransform(); g->Translate(305, 317);
        g->Rotate(std::clamp(r.power / 160.f, 0.f, 1.f) * 180.f - 90.f);
        g->DrawTexture(resources.GetTexture("IMAGE_WORKSHOP_REACTOR_NEEDLE", false), -5, -72, 10, 73);
        g->PopTransform(); g->FillCircle(305, 317, 7, glm::vec4(64,75,66,255));
        Label("P  输出功率", 214, 337, 14);
        Label(std::format("{:.0f}", r.power), 298, 328, 27);
        Label("kW", 359, 337, 15);
        auto meter = [&](int y, const std::string& title, float fill, glm::vec4 color) {
            Label(title, 500, y, 18); g->FillRect(500, y + 27, 423, 14, glm::vec4(167,161,131,255));
            g->FillRect(500, y + 27, 423 * std::clamp(fill, 0.f, 1.f), 14, color);
        };
        meter(221, std::format("水量    {:.0f}%", r.water), r.water / 100, glm::vec4(57,145,155,255));
        meter(281, std::format("温度    {:.0f} °C", r.temperature), (r.temperature - 20) / 92,
            r.temperature >= 82 ? glm::vec4(194,67,37,255) : glm::vec4(190,139,67,255));
        g->FillRect(500 + 423 * 62.f/92, 306, 2, 19, kConfigInk);
        for (int p = 0; p < 2; ++p) {
            const int i = r.pumps[p];
            const float x = 140 + p * 420.f;
            const auto status = r.repairing == p ? " · 抢修中" : r.loose[p] ? " · 脱管" : "";
            Label(std::format("{}号管  {}{}", p + 1, i < 0 ? "未接水源" : std::format("井({},{})", Workshop::FactoryRow(i) + 1, Workshop::FactoryColumn(i) + 1), status), x, 369, 16);
            g->FillRect(x+220, 378, 150, 6, i < 0 ? kConfigInk : glm::vec4(57,145,155,255));
            if (r.loose[p]) g->FillRect(x+275, 375, 23, 12, glm::vec4(213,111,55,255));
            if (r.repairing == p) g->FillRect(x+275, 375, 23*(1-r.repairLeft/Workshop::ReactorRepairSeconds), 12, kConfigGreen);
        }
    } else if (Workshop::IsPowerFacility(type)) {
        Label(c.powerSource == Workshop::MainPowerSource ? "已接入总站" : "未接电 · 点总站再点本机接线", 140, 259, 20, kConfigGreen);
        Label(Workshop::Describe(type).Description(), 140, 312, 17);
        if (type != M::Battery) Label(std::format("当前天气出力 {:.1f} kW · 拆除可退 {} 阳光", World().UnitGeneration(type), World().RemoveRefund(mConfigMachine)), 140, 357, 17);
    } else if (type == M::Splitter) {
        Label(c.strictSplit ? Workshop::Text("config.splitter.strict") : Workshop::Text("config.splitter.normal"), 140, 330, 17, kConfigGreen);
        Label(circuits ? Workshop::Text("config.splitter.circuits") : Workshop::Text("config.splitter.manual"), 140, 371, 16);
        Label(Workshop::Text("config.splitter.filter"), 140, 410, 14);
    } else if (type == M::Counter || Workshop::IsStockSensor(type) || type == M::EnemySensor || Workshop::IsTimedLogic(type)) {
        Label(std::string(type == M::Timer ? "周期（秒）：" : Workshop::IsTimedLogic(type) ? "时长（秒）：" : type == M::StockRegulator ? "开工下限：" : type == M::Counter ? "每批 / 门槛：" : "触发门槛：") + std::to_string(c.setting), 140, 290, 22, kConfigGreen);
        if (type == M::Counter) {
            Label(std::format("本批 {} · 输出 {}", c.count, Workshop::SignalName(c.signal)), 140, 383, 20, kConfigGreen);
            Label(Workshop::Text("config.counter.measure"), 140, 421, 14);
            Label(Workshop::Text("config.counter.reset"), 140, 453, 14);
        } else if (type == M::StockRegulator) {
            Label(std::format("停工上限：{} · 当前输出{}", c.upperSetting, Workshop::SignalName(c.signal)), 140, 390, 22, kConfigGreen);
            Label(Workshop::Text("config.stock_regulator.thresholds"), 140, 478, 14);
        } else if (Workshop::IsStockSensor(type)) Label(Workshop::Text("config.stock_sensor.source"), 140, 400, 16);
        else if (type == M::EnemySensor) Label(Workshop::Text("config.enemy_sensor.threshold"), 140, 400, 16);
        else if (type == M::DelayRelay || type == M::Pulse) {
            Label(Workshop::Describe(type).Description(), 140, 400, 16);
            Label(std::format("计时 {:.2f} 秒 · 输出{} · A 未接时不触发", c.clock, Workshop::SignalName(c.signal)), 140, 440, 16, kConfigGreen);
        }
        else Label(Workshop::Text("config.timer.cycle"), 140, 400, 16);
    } else {
        Label(Workshop::Describe(type).Description(), 140, 285, 17, kConfigGreen);
        if (type == M::Solar) {
            Label(std::format("本波单台额定 {:.2f} 阳光/s · 全基地有效 {:.2f} 阳光/s", Workshop::SolarCollectorRate(c.level, World().CompletedWaves()), World().SolarProduction()), 140, 320, 17);
            Label(Workshop::Text("config.solar.priority"), 140, 355, 15);
            Label(Workshop::FormatText("config.solar.early_waves",
                Workshop::EarlySolarWaves, Workshop::EarlySolarBonusPercent, Workshop::EarlySolarWaves + 1), 140, 390, 15);
        } else if (type == M::WellPump) Label(World().Status(mConfigMachine), 140, 390, 17, kConfigGreen);
        else Label(circuits ? Workshop::Text("config.guide_circuits") : Workshop::Text("config.guide_manual"), 140, 390, 15);
    }
    if (Workshop::IsLogic(type) && !Workshop::IsProbe(type) && type != M::Counter
        && type != M::StockRegulator && type != M::DelayRelay && type != M::Pulse) {
        Label(std::string("信号输出  ") + Workshop::SignalName(c.signal), 140,
            type == M::Timer || type == M::EnemySensor || type == M::StockSensor ? 440 : 335, 18, c.signal ? kConfigGreen : kConfigInk);
    }
    if (Workshop::RatedPower(type, c.level) > 0) {
        Label(std::format("需求 {:.1f} / 额定 {:.1f} kW · 待机 {:.0f}% · 加工速度 {:.0f}%", World().MachinePower(mConfigMachine),
            Workshop::RatedPower(type, c.level), Workshop::StandbyPowerRatio * 100, World().MachineSpeed(mConfigMachine) * 100), 350, 464, 14, kConfigGreen);
        Label(Workshop::Text("config.machine_power"), 140, 495, 13);
    }
    g->PushClipRect(125, 509, 846, 46);
    const auto warning = World().MaterialWarning(mConfigMachine);
    Label(!warning.empty() ? warning : mConfigNotice.empty() ? PausedSignalHint() : mConfigNotice, 140, 521, 14, warning.empty() ? kConfigInk : glm::vec4(163, 53, 33, 255));
    g->PopClipRect();
    for (const auto& entry : mConfigControls) if (!entry.first.starts_with("cfg_card") && entry.second->IsEnabled()) entry.second->Draw(g);
}

/** 确认框暂停正式基地，提交清理前再核对玩家确认的丢弃数量。 */
void WorkshopScene::ConfirmCargoCleanup() {
    if (mConfigMachine < 0) return;
    const auto items = World().ObsoleteCargo(mConfigMachine);
    if (std::accumulate(items.begin(), items.end(), 0) == 0) return;
    std::string list;
    for (int a = 0; a < Workshop::ItemCount; ++a) if (items[a])
        list += std::format("{} × {}  ", Workshop::AmmoName(a), items[a]);
    const int index = mConfigMachine;
    mCleanupDialog = GameMessageBox::Builder(Vector(550, 300)).Title("确认丢弃旧料")
        .Message("将丢弃：" + list + "。范围仅含本装填口和连入它的上游运输带、分流器；生产机、仓库及前线弹仓不变。共享支路也会受影响。")
        .Button("取消", Vector(0, 0), Vector(200, 45), 18, [] {})
        .Button("确认丢弃", Vector(0, 0), Vector(200, 45), 18, [this, index, items] {
            if (World().ObsoleteCargo(index) != items) {
                ShowError("旧料数量已变化，请重新查看后确认。");
                return;
            }
            if (SubmitAction("clear_cargo", index)) mConfigNotice = "旧料已清理，可继续接收当前弹种。";
        }).Show();
}
