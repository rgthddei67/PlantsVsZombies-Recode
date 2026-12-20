#include "WorkshopScene.h"
#include "Workshop/WorkshopText.h"
#include "Workshop/WorkshopGuide.h"
#include "../GameApp.h"
#include <algorithm>
#include <format>
#include <cmath>

namespace {
const glm::vec4 kPowerInk{58, 52, 35, 255}; // 电网正文颜色
const glm::vec4 kPowerGreen{51, 103, 49, 255}; // 供电充足和当前等级颜色
const glm::vec4 kPowerRed{171, 55, 30, 255}; // 过载提示颜色
void Label(const std::string& text, float x, float y, int size = 16, glm::vec4 color = kPowerInk) {
    GameAPP::GetInstance().DrawText(text, Vector(x, y), color, ResourceKeys::Fonts::FONT_FZCQ, size);
}
}

/** 购电与本波预测共用总站面板；准备期采光和发电都冻结。 */
void WorkshopScene::OpenPowerGrid() {
    if (mLoadFailed || mUIManager.GetTopActiveMessageBox()) return;
    CancelMapGesture(); mTooltipLines.clear();
    auto builder = GameMessageBox::Builder(Vector(550, 300)).Panel(930, 536);
    builder.Button("返回", Vector(889, 49), Vector(95, 34), 16, [] {});
    builder.Button("买电", Vector(414, 488), Vector(245, 36), 16, [this] { SubmitAction("buy_power"); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    builder.Button("看调度演示", Vector(127, 488), Vector(200, 36), 17, [this] { OpenGuide(Workshop::PowerGuide); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    builder.Button("补满电池", Vector(687, 488), Vector(265, 36), 16, [this] { SubmitAction("fill_power"); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    mGridDialog = builder.Show(); mDismissibleDialog = mGridDialog;
    for (int i = 0; i < 4; ++i) {
        mGridDialog->GetButton(i)->SetTextColor(glm::vec4(255, 228, 142, 255));
        mGridDialog->GetButton(i)->SetHoverTextColor(glm::vec4(255, 250, 201, 255));
    }
    mGridDialog->SetCustomDraw([this](Graphics* g) { DrawPowerGrid(g); });
}

void WorkshopScene::DrawPowerGrid(Graphics* g) {
    const auto power = World().Power();
    g->FillRect(85, 32, 930, 536, glm::vec4(235, 225, 184, 255)); g->DrawRect(85, 32, 930, 536, kPowerGreen);
    const auto& world = World();
    const bool preparing = world.State() == Workshop::Phase::Planning;
    const double stored = world.StoredElectricity(), capacity = world.StorageCapacity();
    const auto& meter = world.Meter();
    const auto recent = world.RecentBalance(), balance = world.WaveBalance();
    const bool draining = recent <= -.005;
    const auto paper = glm::vec4(251,244,211,255);
    const auto signedKwh = [](double value) { return std::format("{:+.2f}",std::abs(value) < .005 ? 0. : value); };
    Label("总站 · 储电与发电", 125, 51, 25, kPowerGreen);
    Label(WorkshopWeatherText(), 125, 88, 16);
    Label(std::format("储电  {:.2f} / {:.2f} kWh", stored, capacity), 125, 120, 23, kPowerGreen);
    Label(std::format("核电{}  {}/{} 台    共 {:.0f} kW", preparing ? "许可" : "运行",power.online,power.reactors,power.nuclear), 575, 125, 17);
    g->FillRect(125, 160, 840, 12, glm::vec4(117, 112, 81, 255));
    g->FillRect(125, 160, static_cast<float>(840 * stored / capacity), 12, !preparing && draining ? kPowerRed : kPowerGreen);

    // 左栏只解释连续负载。右栏使用真实电池变化，电控和武器的瞬间用电也能在补回前被看见。
    g->FillRect(125,187,413,97,paper);
    g->FillRect(552,187,413,97,paper);
    Label(std::format("{}发电 {:.1f} kW   加工需求 {:.1f} kW",preparing ? "预估" : "当前",power.generation,power.demand),139,197,16);
    const float surplus = power.generation - power.demand;
    Label(std::format("产线余量  {:+.1f} kW",surplus),139,224,20,surplus < -.001f ? kPowerRed : kPowerGreen);
    Label(preparing ? "只预估当前产线，开波后另计支援用电" : std::format("实际供给产线 {:.1f} kW，不含支援直扣",power.supplied),139,255,15);
    if (world.LegacyAssault()) Label("旧袭击仍沿用原电网，收波后切换。",566,224,16);
    else if (preparing) {
        Label("上波电池变化（不含波后购电）",566,197,16);
        Label(std::format("净变化  {} kWh",signedKwh(balance)),566,224,20,balance < -.005 ? kPowerRed : kPowerGreen);
        Label("支援直接扣储电，发电有余也可能掉电。",566,255,15);
    } else {
        Label(std::format("近 {:.1f} 秒电池变化 · 已含全部直扣",meter.SampleSeconds()),566,197,16);
        Label(std::format("净变化  {} kWh",signedKwh(recent)),566,224,20,draining ? kPowerRed : kPowerGreen);
        const bool shortfall = power.supplied + .001f < power.demand;
        Label(shortfall ? "储电已不足，产线正在降速" : draining && meter.SampleSeconds() >= 2
            ? std::format("按近期净耗，储电约可用 {:.0f} 秒",stored * meter.SampleSeconds() / -recent)
            : "数据按游戏时间更新，包含满储弃电。",566,255,15,shortfall ? kPowerRed : kPowerInk);
    }
    Label(std::format("{}账单  ·  发电 {:.2f}    用电 {:.2f}    弃电 {:.2f}    净存 {} kWh",
        preparing ? "上波" : "本波",world.WaveGeneration(),world.WaveConsumption(),world.WaveSpill(),signedKwh(balance)),
        125,300,18,balance < -.005 ? kPowerRed : kPowerGreen);
    if (meter.partial && preparing) {
        Label("旧存档只记录了总用电量。下次开波后可查看各类设备的用电和峰值。",125,332,16);
    } else {
        Label(std::format("{} {:.2f} kWh    直接扣电 {:.2f} kWh    单秒直扣峰值 {:.2f} kWh",
            meter.partial ? "加工及旧账" : "产线加工",std::max(0.,world.WaveConsumption()-meter.DirectKwh()),meter.DirectKwh(),meter.peakPulse),125,332,16);
        std::string details = meter.partial ? "更新后直扣" : "直扣明细";
        if (meter.direct.empty()) details += "   暂无";
        for (const auto& [type,kwh] : meter.direct) details += std::format("   {} {:.2f}",Workshop::Describe(type).name,kwh);
        const auto font = ResourceKeys::Fonts::FONT_FZCQ;
        g->DrawText(details,font,15,kPowerInk,125,361,std::min(1.f,840.f/std::max(1.f,g->MeasureTextWidth(details,font,15))));
        Label(std::format("加工峰值 {:.1f} kW    缺电降速 {:.1f} 秒",meter.peakDemand,meter.shortageSeconds),125,390,16);
    }
    Label(std::format("本波电价 {} 阳光/度    核电启动 {} 阳光",world.ElectricityPrice(),world.ReactorStartTotal()),565,390,16);
    Label(Workshop::Text("power.storage_hint"),125,422,15);
    Label(Workshop::Text("power.price_hint"),125,448,15);
    for (const int i : {1, 3}) {
        const double amount = world.Purchasable(i == 1 ? .25 : capacity);
        auto button = mGridDialog->GetButton(i);
        button->SetEnabled(amount > 0);
        const std::string caption = !preparing ? "袭击中不可购电" : stored >= capacity - 1e-8 ? "电池已满"
            : amount <= 0 ? "阳光不足" : std::format("{} {:.2f} 度 · {:.1f} 阳光", i == 1 ? "买入" : "补入", amount, amount * world.ElectricityPrice());
        button->SetText(caption);
        if (i == 1 && !button->IsEnabled()) Label(caption, 565, 497, 16);
    }
    for (int i = 0; i < 4; ++i) if (mGridDialog->GetButton(i)->IsEnabled()) mGridDialog->GetButton(i)->Draw(g);
}

/** 三种操作从同一隔离样例开始，走正式 World 生产/接线入口；绝不改动玩家基地。 */
void WorkshopScene::ResetPowerDemo(int mode) {
    using M = Workshop::Machine;
    if (mode == 2 && !World().Unlocked(M::Switch)) return;
    mPowerDemoMode = mode; mPowerDemo = std::make_unique<Workshop::World>();
    auto save = mPowerDemo->Save(); auto& state = save["state"];
    state["completedWaves"] = 3; state["storedKwh"] = 0; state["energy"] = 10000;
    state["lanes"][1]["ammo"] = 60;
    std::string error;
    if (!mPowerDemo->Load(save, error)) { mPowerDemo.reset(); return; }
    for (int i : {8, 28, 48}) {
        mPowerDemo->Build(i, M::Photovoltaic, 0); mPowerDemo->ConnectPower(Workshop::MainPowerSource, i);
    }
    mPowerDemo->Build(41, M::PowerBox, 0); mPowerDemo->ConnectPower(Workshop::MainPowerSource, 41);
    for (int row = 0; row < 10; ++row) {
        const int i = Workshop::FactoryIndex(row, 2);
        mPowerDemo->Build(i, M::Grower, 0); mPowerDemo->Build(i + 1, M::Feeder, 0);
        mPowerDemo->SetRoute(i + 1, row < 4 ? 0 : 1);
        mPowerDemo->ConnectPower(row < 4 ? Workshop::StarterPowerBox : 41, i);
    }
    if (mode == 1) mPowerDemo->SetMachineRunning(41, false);
    // 三案购买相同元件，比较只改变开关或接线，预算与场地完全一致。
    mPowerDemo->Build(5, M::StockSensor, 0); mPowerDemo->SetRoute(5, 1); mPowerDemo->SetSetting(5, 60);
    mPowerDemo->Build(6, M::Not, 0);
    if (mode == 2) {
        mPowerDemo->Connect(5, 6, 0);
        mPowerDemo->Connect(6, 41, 0);
    }
    mPowerDemo->StartAssault(); mPowerDemo->Tick(8);
}

void WorkshopScene::DrawPowerDemo(Graphics* g) {
    if (!mPowerDemo) return;
    g->FillRect(276, 312, 750, 192, glm::vec4(220, 224, 184, 255));
    Label(Workshop::Text("power.demo.setup"), 291, 320, 17, kPowerGreen);
    DrawMachineImage(g, Workshop::Machine::Grower, 298, 358, .95f);
    DrawItemIcon(g, Workshop::Ammo::Pea, 534, 371, 25);
    Label(Workshop::Text("power.demo.primary"), 362, 365, 16);
    Label(std::format("新增 {} 颗", mPowerDemo->Lanes()[0].ammo), 576, 365, 20, kPowerGreen);
    Label(Workshop::Text("power.demo.secondary"), 362, 400, 16);
    Label(Workshop::Text("power.demo.full"), 576, 400, 16);
    Label(mPowerDemoMode == 0 ? Workshop::Text("power.demo.all") : mPowerDemoMode == 1 ? Workshop::Text("power.demo.manual") : Workshop::Text("power.demo.auto"), 291, 441, 15, kPowerGreen);
    Label(Workshop::Text("power.demo.hint"), 291, 477, 13);
}
