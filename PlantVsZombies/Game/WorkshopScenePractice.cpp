#include "WorkshopScene.h"
#include "Workshop/WorkshopText.h"
#include "Workshop/WorkshopGuide.h"
#include "../GameApp.h"
#include <algorithm>

namespace {
using Workshop::FormatText;
using Workshop::Text;
constexpr float kPracticeX = 72, kPracticeY = 232, kPracticeCell = 72; // 练习网格位置与格宽，逻辑像素
const glm::vec4 kPracticeInk{53, 50, 35, 255}; // 练习正文颜色
const glm::vec4 kPracticeGreen{53, 104, 48, 255}; // 当前步骤与成功状态颜色
const glm::vec4 kPracticeGold{255, 226, 133, 255}; // 交互控件和目标格高亮颜色
void Label(const std::string& text, float x, float y, int size = 16, glm::vec4 color = kPracticeInk) {
    GameAPP::GetInstance().DrawText(text, Vector(x, y), color, ResourceKeys::Fonts::FONT_FZCQ, size);
}
const std::string& ButtonText(const std::string& key) {
    return Text("practice.button." + key);
}
Vector Center(int index) { return Vector(kPracticeX + (Workshop::FactoryColumn(index) + .5f) * kPracticeCell, kPracticeY + (Workshop::FactoryRow(index) + .5f) * kPracticeCell); }
}

void WorkshopScene::ClosePractice() {
    if (mPracticeDialog) mPracticeDialog->Close();
    mPracticeDialog.reset(); mPractice.reset(); mPracticeControls.clear(); mPracticeControlSizes.clear(); mPracticeTickAt = 0;
}

void WorkshopScene::OpenPractice(int lesson) {
    if (mLoadFailed || lesson < 0 || lesson >= Workshop::Practice::LessonCount || World().CompletedWaves() < Workshop::Practice::UnlockWave(lesson)) return;
    if (mPracticeDialog && mPracticeDialog->IsActive()) {
        mPractice->Reset(lesson); mPracticeTickAt = SDL_GetTicks64(); RefreshPractice(); return;
    }
    CancelMapGesture(); ClearFrontPreview(); mTooltipLines.clear();
    mPractice = std::make_unique<Workshop::Practice>(); mPractice->Reset(lesson); mPracticeTickAt = SDL_GetTicks64();
    auto builder = GameMessageBox::Builder(Vector(550, 300)).Panel(1020, 560);
    std::vector<std::string> keys;
    auto button = [&](const std::string& key, const std::string& label, float x, float y, float width, std::function<void()> action, float height = 32) {
        keys.push_back("practice_" + key);
        mPracticeControlSizes["practice_" + key] = Vector(width, height);
        builder.Button(label, Vector(x, y), Vector(width, height), 15, std::move(action), ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    };
    button("close", ButtonText("close"), 912, 37, 120, [this] { ClosePractice(); });
    // 正式战斗可在练习期间解锁课程；固定按钮身份，再按当前波次开放。
    for (int i = 0; i < Workshop::Practice::LessonCount; ++i)
        button("lesson_" + std::to_string(i), Workshop::Practice::Name(i), 72 + i * 194.0f, 88, 184, [this, i] { OpenPractice(i); });
    const std::array<std::string, 8> tools{"inspect", "station", "wire_power", "belt", "feeder", "wire_a", "wire_b", "disconnect"};
    for (int i = 0; i < 8; ++i) button(tools[i], ButtonText(tools[i]), 72 + i * 82.0f, 182, 76, [this, key = tools[i]] { PracticeAction(key); });
    button("run", ButtonText("run"), 754, 182, 130, [this] { PracticeAction("run"); });
    button("tick", ButtonText("tick"), 896, 182, 136, [this] { PracticeAction("tick"); });
    for (int row = 0; row < 3; ++row) for (int col = 0; col < 8; ++col) {
        const int index = Workshop::FactoryIndex(row, col);
        button("cell_" + std::to_string(index), "", kPracticeX + col * kPracticeCell, kPracticeY + row * kPracticeCell, kPracticeCell - 2,
            [this, index] { PracticeAction("cell", index); }, kPracticeCell - 2);
    }
    button("route", ButtonText("route"), 675, 272, 170, [this] { PracticeAction("route"); });
    button("route2", ButtonText("route2"), 857, 272, 175, [this] { PracticeAction("route2"); });
    button("filter", ButtonText("filter"), 675, 315, 170, [this] { PracticeAction("filter"); });
    button("setting_minus", ButtonText("setting_minus"), 857, 315, 82, [this] { PracticeAction("setting", -1); });
    button("setting_plus", ButtonText("setting_plus"), 951, 315, 81, [this] { PracticeAction("setting", 1); });
    button("power", ButtonText("power"), 675, 358, 170, [this] { PracticeAction("power"); });
    button("priority", ButtonText("priority"), 857, 358, 175, [this] { PracticeAction("priority"); });
    button("enemy_minus", ButtonText("enemy_minus"), 857, 405, 82, [this] { if (mPractice) PracticeAction("enemy", mPractice->EnemyCount() - 1); });
    button("enemy_plus", ButtonText("enemy_plus"), 951, 405, 81, [this] { if (mPractice) PracticeAction("enemy", mPractice->EnemyCount() + 1); });
    button("stock_empty", ButtonText("stock_empty"), 857, 405, 82, [this] { PracticeAction("stock", 0); });
    button("stock_full", ButtonText("stock_full"), 951, 405, 81, [this] { PracticeAction("stock", 5); });
    button("reset", ButtonText("reset"), 682, 530, 130, [this] { if (mPractice) OpenPractice(mPractice->Lesson()); });
    button("next", ButtonText("next"), 830, 530, 202, [this] {
        if (!mPractice || !mPractice->Complete()) return;
        if (mPractice->Lesson() == Workshop::Practice::LessonCount - 1 || World().CompletedWaves() < Workshop::Practice::UnlockWave(mPractice->Lesson() + 1)) ClosePractice();
        else OpenPractice(mPractice->Lesson() + 1);
    });
    button("verify", ButtonText("verify"), 830, 530, 202, [this] { PracticeAction("verify"); });
    mPracticeDialog = builder.Show();
    if (lesson == 0) RememberTutorials({"practice:intro"});
    for (size_t i = 0; i < keys.size(); ++i) {
        auto control = mPracticeDialog->GetButton(i); control->SetTextColor(kPracticeGold);
        control->SetHoverTextColor(glm::vec4(255, 252, 210, 255)); mPracticeControls.emplace(keys[i], control);
    }
    mPracticeDialog->SetCustomDraw([this](Graphics* g) { DrawPractice(g); });
    RefreshPractice();
}

/** 入口按所读主题固定指向课程，避免同一个按钮因已完成进度跳到无关内容。 */
int WorkshopScene::RecommendedPracticeLesson(int topic) const {
    using M = Workshop::Machine;
    const bool circuits = World().Unlocked(M::Switch);
    if (topic == Workshop::PowerGuide || topic == static_cast<int>(M::PowerBox)) return 1;
    if (circuits && (topic == Workshop::FocusGuide || topic == Workshop::CommanderGuide || topic == static_cast<int>(M::EnemySensor))) return 2;
    if (circuits && (topic == Workshop::DispatchGuide || topic == static_cast<int>(M::StockSensor) || topic == static_cast<int>(M::Not))) return 3;
    return 0;
}

std::string WorkshopScene::PracticeEntryLabel(int topic) const {
    switch (RecommendedPracticeLesson(topic)) {
    case 1: return Text("practice.entry.priority");
    case 2: return Text("practice.entry.enemy");
    case 3: return Text("practice.entry.stock");
    default: return Text("practice.entry.supply");
    }
}

bool WorkshopScene::PracticeAction(const std::string& action, int value) {
    if (!mPractice || !mPracticeDialog || !mPracticeDialog->IsActive()) return false;
    const bool result = mPractice->Act(action, value); RefreshPractice(); return result;
}

void WorkshopScene::UpdatePractice() {
    if (!mPractice || !mPracticeDialog || !mPracticeDialog->IsActive()) return;
    const auto now = SDL_GetTicks64();
    const float elapsed = std::min(.1f, static_cast<float>(now - mPracticeTickAt) / 1000); mPracticeTickAt = now;
    if (mPractice->Running() && mUIManager.GetTopActiveMessageBox() == mPracticeDialog) mPractice->Advance(elapsed);
    RefreshPractice();
}

void WorkshopScene::RefreshPractice() {
    if (!mPractice || !mPracticeDialog) return;
    if (mPractice->Complete()) mPracticeFinished[mPractice->Lesson()] = true;
    auto set = [&](const std::string& key, const std::string& text, bool enabled = true) {
        auto& control = mPracticeControls.at("practice_" + key);
        int fontSize = 14;
        if (key.starts_with("lesson_")) {
            // 按钮纹理的两端有透明留白和凸边，课程完成后的前缀也要放在按钮面内。
            const float width = control->GetDrawBounds().w * 0.84f;
            const auto& graphics = GameAPP::GetInstance().GetGraphics();
            while (fontSize > 10 && graphics.MeasureTextWidth(text, ResourceKeys::Fonts::FONT_FZCQ, fontSize) > width)
                --fontSize;
        }
        control->SetText(text, ResourceKeys::Fonts::FONT_FZCQ, fontSize);
        // 验收运行时锁住设置；查看、暂停和重做仍然可用。
        if (mPractice->Verifying() && (key == "station" || key == "wire_power" || key == "wire_a" || key == "wire_b"
            || key == "disconnect" || key == "route" || key == "route2" || key == "filter" || key.starts_with("setting_")
            || key == "power" || key == "priority" || key.starts_with("stock_"))) enabled = false;
        control->SetEnabled(enabled);
    };
    const int lesson = mPractice->Lesson(), selected = mPractice->Selected();
    const Workshop::Cell* c = selected >= 0 ? &mPractice->Model().Cells()[selected] : nullptr;
    for (int i = 0; i < Workshop::Practice::LessonCount; ++i)
        set("lesson_" + std::to_string(i), mPracticeFinished[i] ? FormatText("practice.status.lesson_done", Workshop::Practice::Name(i)) : Workshop::Practice::Name(i),
            World().CompletedWaves() >= Workshop::Practice::UnlockWave(i));
    set("belt", ButtonText("belt"), lesson == 0); set("feeder", ButtonText("feeder"), lesson == 0);
    set("wire_a", ButtonText("wire_a"), lesson >= 2); set("wire_b", ButtonText("wire_b"), lesson >= 2);
    mPracticeControls.at("practice_wire_a")->SetTextColor(SignalWireColor(0));
    mPracticeControls.at("practice_wire_b")->SetTextColor(SignalWireColor(1));
    set("disconnect", ButtonText("disconnect"), c && (c->inputs[0] >= 0 || c->inputs[1] >= 0));
    const bool route = c && (c->type == Workshop::Machine::Feeder || c->type == Workshop::Machine::EnemySensor || c->type == Workshop::Machine::StockSensor);
    set("route", route ? FormatText(c->type == Workshop::Machine::Feeder ? "practice.button.route_first" : "practice.button.route_monitor", c->route + 1) : ButtonText("select_machine"), route);
    set("route2", c && c->type == Workshop::Machine::Feeder ? FormatText("practice.button.route_second", c->route2 + 1) : ButtonText("route2"), lesson == 2 && c && c->type == Workshop::Machine::Feeder);
    set("filter", c ? FormatText("practice.button.filter_ammo", Workshop::AmmoName(c->filter)) : ButtonText("filter"), lesson >= 3 && c && c->type == Workshop::Machine::StockSensor);
    const bool setting = c && c->type == Workshop::Machine::StockSensor;
    set("setting_minus", ButtonText("setting_minus"), setting && c->setting > 1); set("setting_plus", ButtonText("setting_plus"), setting && c->setting < 10);
    set("power", c ? ButtonText(c->manual ? "power_on" : "power_off") : ButtonText("power_manual"), c && (Workshop::RatedPower(c->type, c->level) > 0 || c->type == Workshop::Machine::PowerBox));
    set("priority", c && c->plan == 1 ? ButtonText("priority_on") : ButtonText("priority_off"), c && c->type == Workshop::Machine::PowerBox && c->inputs[1] < 0);
    set("enemy_minus", ButtonText("enemy_minus"), lesson == 2 && mPractice->EnemyCount() > 0); set("enemy_plus", ButtonText("enemy_plus"), lesson == 2 && mPractice->EnemyCount() < 6);
    set("stock_empty", ButtonText("stock_empty"), lesson >= 3); set("stock_full", ButtonText("stock_full"), lesson >= 3);
    set("run", mPractice->Running() ? ButtonText("pause") : ButtonText("run"));
    const bool last = lesson == Workshop::Practice::LessonCount - 1 || World().CompletedWaves() < Workshop::Practice::UnlockWave(lesson + 1);
    set("verify", ButtonText("verify"), mPractice->IsChallenge() && !mPractice->Complete() && !mPractice->Verifying());
    set("next", mPractice->Complete() ? (last ? ButtonText("finish") : ButtonText("next_lesson")) : ButtonText("next"), mPractice->Complete());
}

void WorkshopScene::DrawPractice(Graphics* g) {
    if (!mPractice || !mPracticeDialog || !mPracticeDialog->IsActive()) return;
    const auto& model = mPractice->Model(); const int lesson = mPractice->Lesson();
    g->FillRect(40, 20, 1020, 560, glm::vec4(235, 225, 184, 255)); g->DrawRect(40, 20, 1020, 560, kPracticeGreen);
    Label(Text("practice.panel.title"), 72, 40, 25, kPracticeGreen);
    Label(Text(lesson == 1 || lesson == 2 ? "practice.panel.solar_intro" : "practice.panel.intro"), 340, 49, 15);
    Label(mPractice->Complete() ? Text("practice.status.complete") : mPractice->IsChallenge() ? FormatText("practice.status.check_progress", mPractice->Step()) : FormatText("practice.status.progress", mPractice->Step() + 1, mPractice->StepCount()), 72, 136, 18, kPracticeGreen);
    Label(mPractice->Instruction(), 220, 136, 17);
    const bool connecting = mPractice->SelectedTool() == Workshop::Practice::Tool::WireA || mPractice->SelectedTool() == Workshop::Practice::Tool::WireB;
    if (connecting) Label((mPractice->Source() < 0 ? Text("practice.panel.wire_source") : Text("practice.panel.wire_target"))
        + (!mPractice->Running() ? Text("practice.panel.wire_paused") : ""), 72, 162, 13, kPracticeGreen);
    else if (lesson >= 2 && !mPractice->Running())
        Label(Text("practice.panel.signal_paused"), 72, 162, 13, kPracticeGreen);
    else Label(lesson >= 2 ? Text("practice.panel.signal")
        : Text("practice.panel.production"), 72, 162, 13);
    for (int row = 0; row < 3; ++row) for (int col = 0; col < 8; ++col) {
        const int index = Workshop::FactoryIndex(row, col); const auto center = Center(index);
        const auto& cell = model.Cells()[index];
        g->FillRect(center.x - 36, center.y - 36, 70, 70, glm::vec4(150, 170, 100, 255));
        g->DrawRect(center.x - 36, center.y - 36, 70, 70, glm::vec4(100, 123, 65, 255));
        if (cell.type != Workshop::Machine::Empty) {
            auto visual = cell; visual.plan = model.ActivePlan(index); visual.inputs[1] = -1;
            DrawMachineVisual(g, visual, center.x - 28, center.y - 29, 1, model.Enabled(index), true);
        }
        if (index == mPractice->Selected() || index == mPractice->HighlightCell() || index == mPractice->Source())
            for (int edge = 0; edge < 3; ++edge) g->DrawRect(center.x - 35 + edge, center.y - 35 + edge, 68 - edge * 2, 68 - edge * 2, index == mPractice->HighlightCell() ? kPracticeGold : glm::vec4(75, 206, 225, 255));
    }
    for (int i = 0; i < Workshop::FactoryIndex(3, 0); ++i) if (Workshop::FactoryColumn(i) < 8 && model.Cells()[i].powerSource != -1) {
        const int source = model.Cells()[i].powerSource;
        const auto from = source == Workshop::MainPowerSource ? mPracticeControls.at("practice_station")->GetCenter() : Center(source);
        const auto to = Center(i);
        for (int d = 0; d < 2; ++d) g->DrawLine(from.x, from.y + (source == Workshop::MainPowerSource ? 0 : 24) + d, to.x, to.y + 24 + d, kPracticeGold);
    }
    for (int i = 0; i < Workshop::FactoryIndex(3, 0); ++i) if (Workshop::FactoryColumn(i) < 8) {
        const auto& c = model.Cells()[i];
        for (int port = 0; port < 2; ++port) if (c.inputs[port] >= 0) {
            const auto from = Center(c.inputs[port]), to = Center(i);
            DrawSignalWire(g, Vector(from.x, from.y - 24), Vector(to.x + (port ? 17 : -17), to.y - 24),
                port, model.Cells()[c.inputs[port]].signal, Workshop::ReadsQuantity(c, port));
        }
    }
    const int selected = mPractice->Selected();
    if (selected >= 0) {
        const auto& c = model.Cells()[selected];
        Label(Workshop::Describe(c.type).name, 675, 234, 20, kPracticeGreen);
        if (Workshop::IsLogic(c.type)) Label(FormatText("practice.status.output", Workshop::SignalName(c.signal)), 830, 239, 14);
        if (c.type == Workshop::Machine::StockSensor) Label(FormatText("practice.status.threshold", c.setting), 857, 365, 16);
        if (c.type == Workshop::Machine::Feeder) {
            Label(lesson < 2 ? Text("practice.status.feeder_manual") : c.inputs[1] < 0 ? Text("practice.status.unwired_plan") : FormatText("practice.status.plan_signal", Workshop::SignalName(model.Cells()[c.inputs[1]].signal)), 675, 328, 16);
            Label(FormatText("practice.status.active_route", model.ActivePlan(selected) + 1, model.ActiveRoute(selected) + 1), 675, 365, 16, kPracticeGreen);
        }
        if (Workshop::RatedPower(c.type, c.level) > 0) {
            Label(c.powerSource < 0 ? Text("practice.status.machine_disconnected") : Text("practice.status.machine_connected"), 675, 280, 15);
            Label(FormatText("practice.status.machine_speed", model.MachineSpeed(selected) * 100), 675, 322, 16, kPracticeGreen);
        }
        if (c.type == Workshop::Machine::PowerBox) {
            const auto b = model.Distribution().branches[selected];
            Label(b.connected ? Text("practice.status.box_connected") : Text("practice.status.box_disconnected"), 675, 280, 16);
            Label(FormatText("practice.status.allocation", b.demand, b.allocated), 675, 309, 15);
            Label(b.demand > 0 ? FormatText("practice.status.supply_speed", b.allocated / b.demand * 100, b.speed * 100)
                : b.connected && !b.enabled ? Text("practice.status.branch_off") : Text("practice.status.no_demand"), 675, 334, 15, kPracticeGreen);
            if (c.inputs[1] >= 0) Label(b.priority ? Text("practice.status.signal_priority") : Text("practice.status.signal_normal"), 857, 368, 15, kPracticeGreen);
        }
    } else Label(mPractice->IsChallenge() ? Text("practice.status.inspect_machine") : Text("practice.status.follow_step"), 675, 239, 18, kPracticeGreen);
    if (lesson == 2) Label(FormatText("practice.status.enemy_count", mPractice->EnemyCount()), 675, 413, 17);
    if (lesson >= 3) Label(FormatText("practice.status.stock", model.Lanes()[2].ammo), 675, 413, 17);
    const auto power = model.Power();
    Label(FormatText("practice.status.power", power.generation, power.demand, power.supplied), 675, 440, 15,
        power.speed < .99f ? glm::vec4(177, 62, 28, 255) : kPracticeGreen);
    Label(FormatText("practice.status.reserve", model.StoredElectricity(), model.StorageCapacity(), power.speed * 100), 675, 466, 15);
    Label(FormatText("practice.status.lane_stock", model.Lanes()[1].ammo, model.Lanes()[2].ammo), 675, 492, 15);
    g->PushClipRect(72, 464, 576, 58);
    // 课程提示按中文字符分行；主指令始终独占顶部一行。
    std::string line; float y = 469;
    const auto hint = mPractice->Hint();
    for (size_t p = 0; p < hint.size();) {
        const unsigned char byte = hint[p]; const size_t length = byte < 128 ? 1 : byte < 224 ? 2 : byte < 240 ? 3 : 4;
        const auto next = hint.substr(p, length);
        if (g->MeasureTextWidth(line + next, ResourceKeys::Fonts::FONT_FZCQ, 14) > 565) { Label(line, 72, y, 14); y += 21; line.clear(); }
        line += next; p += length;
    }
    Label(line, 72, y, 14); g->PopClipRect();
    g->PushClipRect(72, 529, 596, 34); Label(mPractice->Notice(), 72, 537, 14, kPracticeGreen); g->PopClipRect();
    const std::string highlighted = "practice_" + mPractice->HighlightControl();
    for (const auto& [key, control] : mPracticeControls) {
        if (key.starts_with("practice_cell_") || !control->IsEnabled()) continue;
        const auto type = selected < 0 ? Workshop::Machine::Empty : model.Cells()[selected].type;
        if ((key == "practice_belt" || key == "practice_feeder") && lesson != 0) continue;
        if ((key == "practice_wire_a" || key == "practice_wire_b" || key == "practice_disconnect") && lesson < 2) continue;
        if (key == "practice_route" && type != Workshop::Machine::Feeder && type != Workshop::Machine::EnemySensor && type != Workshop::Machine::StockSensor) continue;
        if (key == "practice_route2" && (lesson != 2 || type != Workshop::Machine::Feeder)) continue;
        if ((key == "practice_filter" || key == "practice_setting_minus" || key == "practice_setting_plus") && (lesson < 3 || type != Workshop::Machine::StockSensor)) continue;
        if (key == "practice_power" && (selected < 0 || (Workshop::RatedPower(model.Cells()[selected].type, model.Cells()[selected].level) == 0 && type != Workshop::Machine::PowerBox))) continue;
        if (key == "practice_priority" && type != Workshop::Machine::PowerBox) continue;
        if ((key == "practice_stock_empty" || key == "practice_stock_full") && lesson < 3) continue;
        if ((key == "practice_enemy_minus" || key == "practice_enemy_plus") && lesson != 2) continue;
        control->Draw(g);
        if (key == highlighted) {
            const auto center = control->GetCenter(); const auto size = mPracticeControlSizes.at(key);
            for (int edge = 0; edge < 2; ++edge) g->DrawRect(center.x - size.x / 2 - edge, center.y - size.y / 2 - edge, size.x + edge * 2, size.y + edge * 2, kPracticeGreen);
        }
    }
}
