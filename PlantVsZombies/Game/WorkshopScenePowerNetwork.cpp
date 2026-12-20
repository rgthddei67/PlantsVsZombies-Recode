#include "WorkshopScene.h"
#include "../GameApp.h"
#include <format>
#include <algorithm>
#include <cmath>

namespace {
const glm::vec4 kCable{255, 218, 87, 255}; // 供电线固定黄色，与蓝/橙色信号线区分
const glm::vec4 kNoPower{213, 83, 57, 255}; // 未接电或支路关闭提示
}

bool WorkshopScene::PowerLayerVisible() const {
    if (mTracedWire) return mTracedWire->port < 0;
    return !mFrontView && (mTool == Tool::Power || (mTool == Tool::Inspect && mSelected >= 0
        && (Workshop::IsPowerFacility(World().Cells()[mSelected].type) || World().Cells()[mSelected].type == Workshop::Machine::PowerBox || Workshop::RatedPower(World().Cells()[mSelected].type) > 0)));
}

void WorkshopScene::SelectPowerStation() {
    CancelTool(); mTool = Tool::Power; mWireSource = Workshop::MainPowerSource;
    mNotice = "总站已选：点发电设施、电池或配电箱接线。选中配电箱后可接生产机。";
}

/** 特殊袭击开波前展示与接单相同的已排定兵力。取消后可以回厂调整。 */
void WorkshopScene::RequestWaveStart() {
    const int wave = World().CompletedWaves() + 1;
    const auto forecast = World().AssaultForecast(wave, World().Tasks().ChallengeForWave(wave));
    const bool optional = wave >= 25 && World().BaseDifficulty() == Workshop::Difficulty::Easy;
    if (forecast.find('\n') == std::string::npos && !optional) { ConfirmReactorStart(); return; }
    auto dialog = GameMessageBox::Builder(Vector(550, 290)).Title("袭击预告").Message(forecast);
    dialog.Button("返回准备", Vector(), Vector(135, 44), 17, [] {});
    if (optional) dialog.Button(World().OptionalSiege() ? "关闭围攻" : "参加围攻", Vector(), Vector(145, 44), 17, [this] {
        if (World().SetOptionalSiege(!World().OptionalSiege())) SaveBase();
        RequestWaveStart();
    });
    dialog.Button("开波", Vector(), Vector(135, 44), 17, [this] { ConfirmReactorStart(); });
    mErrorDialog = dialog.Show();
}

/** 全厂脱管合并提示一次；资金或温度阻止启动时优先展示原有的解决入口。 */
void WorkshopScene::ConfirmReactorStart() {
    const auto pipes = World().LooseReactorPipes();
    if (pipes.empty() || World().BlockedReactorStart() >= 0 || World().Energy() < World().ReactorStartTotal()) {
        SubmitAction("start");
        return;
    }
    int machines = 0, previous = -1;
    for (const auto& [index, pipe] : pipes) {
        if (index != previous) ++machines;
        previous = index;
    }
    mErrorDialog = GameMessageBox::Builder(Vector(550, 290)).Title("开波前接回冷却水管？")
        .Message(std::format("{} 台核电站共脱落 {} 根水管。现在可免费接回原井，无需抢修包。", machines, pipes.size()))
        .Button("返回准备", Vector(), Vector(155, 45), 18, [] {})
        .Button("直接开波", Vector(), Vector(155, 45), 18, [this] { SubmitAction("start"); })
        .Button("免费接回并开波", Vector(), Vector(215, 45), 18, [this] { SubmitAction("start", -1, "", 1); }).Show();
}

/** 单台直接进入配置；多台切到全图，让玩家点选本波计费的机组。 */
void WorkshopScene::LocateScheduledReactors() {
    SetFrontView(false);
    CancelTool();
    const auto& cells = World().Cells();
    const auto first = std::ranges::find_if(cells, &Workshop::Cell::IsScheduledReactor);
    if (first == cells.end()) return;
    if (std::ranges::find_if(first + 1, cells.end(), &Workshop::Cell::IsScheduledReactor) != cells.end()) {
        FitFactory();
        mTool = Tool::ChooseReactor;
        mNotice = "点选高亮的核电站，调整本波启动许可。";
        return;
    }
    mSelected = static_cast<int>(first - cells.begin());
    const int row = Workshop::FactoryRow(mSelected), col = Workshop::FactoryColumn(mSelected);
    if (!IsCellVisible(row, col) || !IsCellVisible(row, col + 1)) {
        mMapOffset = Vector(kViewW / 2 - (col + 1) * kCellW * mMapZoom, kViewH / 2 - (row + .5f) * kCellH * mMapZoom);
        ClampFactoryCamera();
    }
    OpenMachineConfig(mSelected);
}

/** 接好箱后保留来源，允许连续点多台机器；点另一箱切换来源，不创建箱间串联。 */
void WorkshopScene::HandlePowerClick(int index) {
    const auto type = World().Cells()[index].type;
    if (Workshop::IsPowerFacility(type)) {
        if (mWireSource != Workshop::MainPowerSource) ShowError("先选总站，再点电池或发电设施。");
        else if (SubmitAction("wire_power", index, "", Workshop::MainPowerSource)) mNotice = "已接入总站。";
        mSelected = index;
    } else if (type == Workshop::Machine::PowerBox) {
        if (mWireSource == Workshop::MainPowerSource && !SubmitAction("wire_power", index, "", Workshop::MainPowerSource)) return;
        mWireSource = mSelected = index;
        mNotice = "配电箱已选：继续点击耗电机器，或点另一配电箱换支路。点查看结束。";
    } else if (World().CanConnectPower(mWireSource, index) && mWireSource >= 0) {
        if (!SubmitAction("wire_power", index, "", mWireSource)) return;
        mSelected = index;
        mNotice = "已接入支路；可继续点击其他机器，点查看结束。";
    } else ShowError("先点总站接配电箱，再从配电箱给生产机接电。物流和逻辑元件无需供电。");
}

void WorkshopScene::DrawPowerNetwork(Graphics* g) {
    if (mFrontView || mUIManager.GetTopActiveMessageBox()) return;
    const auto network = World().Distribution();
    if (mSelected >= 0 && (World().Cells()[mSelected].type == Workshop::Machine::WellPump || World().Cells()[mSelected].type == Workshop::Machine::Reactor)) {
        g->PushClipRect(kGridX, kGridY, kViewW, kViewH);
        for (int i = 0; i < Workshop::CellCount; ++i) if (World().Cells()[i].type == Workshop::Machine::Reactor) {
            const auto& r = World().ReactorAt(i);
            for (int p = 0; p < 2; ++p) {
                const int well = r.pumps[p];
                if (well < 0 || (i != mSelected && well != mSelected)) continue;
                const auto offset = Vector(0, (p ? -10.f : -16.f) * mMapZoom);
                const auto from = CellScreenCenter(Workshop::FactoryRow(well), Workshop::FactoryColumn(well)) + offset;
                const auto to = CellScreenCenter(Workshop::FactoryRow(i), Workshop::FactoryColumn(i)) + offset;
                g->DrawLine(from.x, from.y, to.x, to.y, r.loose[p] ? glm::vec4(198,98,48,255) : glm::vec4(48,153,164,255));
            }
        }
        g->PopClipRect();
    }
    if (PowerLayerVisible()) {
        g->PushClipRect(kGridX, kGridY, kViewW, kViewH);
        int selectedBox = mWireSource >= 0 ? mWireSource : mSelected;
        if (selectedBox >= 0 && World().Cells()[selectedBox].type != Workshop::Machine::PowerBox)
            selectedBox = World().Cells()[selectedBox].powerSource;
        for (int i = 0; i < Workshop::CellCount; ++i) {
            const auto& c = World().Cells()[i];
            if (c.powerSource == -1 || !ShowWire(c.powerSource, i, -1)) continue;
            const auto end = CellScreenCenter(Workshop::FactoryRow(i), Workshop::FactoryColumn(i)) + Vector(0, 23 * mMapZoom);
            const auto start = c.powerSource == Workshop::MainPowerSource ? mPowerSourceButton->GetCenter()
                : CellScreenCenter(Workshop::FactoryRow(c.powerSource), Workshop::FactoryColumn(c.powerSource)) + Vector(0, 23 * mMapZoom);
            const bool focus = mTracedWire.has_value() || mTool == Tool::Power || i == selectedBox || c.powerSource == selectedBox;
            if (mTracedWire) {
                for (int offset = -2; offset <= 2; ++offset)
                    g->DrawLine(start.x, start.y + offset, end.x, end.y + offset, glm::vec4(66, 53, 29, 255));
            }
            const auto color = focus ? kCable : glm::vec4(166, 146, 77, 125);
            for (int stroke = -1; stroke <= (focus ? 1 : -1); ++stroke)
                g->DrawLine(start.x, start.y + stroke, end.x, end.y + stroke, color);
        }
        g->PopClipRect();
    }
    // 查线时用屏幕像素绘制端口和虚线，缩小大工厂仍能看清 A/B。
    if (mTracedWire && mTracedWire->port >= 0) {
        const auto& wire = *mTracedWire;
        const auto center = [&](int i) { return CellScreenCenter(Workshop::FactoryRow(i), Workshop::FactoryColumn(i)); };
        const auto from = center(wire.source) + Vector(0, -20 * mMapZoom);
        const auto to = center(wire.target) + Vector((-14 + 28 * wire.port) * mMapZoom, -20 * mMapZoom);
        g->PushClipRect(kGridX, kGridY, kViewW, kViewH);
        g->DrawLine(from.x, from.y - 1, to.x, to.y - 1, glm::vec4(46, 40, 33, 255));
        const bool measuring = Workshop::ReadsQuantity(World().Cells()[wire.target], wire.port);
        const bool on = World().Cells()[wire.source].signal;
        DrawSignalWire(g, from, to, wire.port, on, measuring);
        g->FillCircle(from.x, from.y, 4, SignalWireColor(wire.port, measuring || on));
        g->PopClipRect();
    }
    // 接口固定在下沿中央，信号口仍在上沿；未接电时始终显示醒目标记。
    g->PushClipRect(kGridX, kGridY, kViewW, kViewH);
    for (int i = 0; i < Workshop::CellCount; ++i) {
        const auto& c = World().Cells()[i];
        if (!Workshop::IsPowerFacility(c.type) && c.type != Workshop::Machine::PowerBox && Workshop::RatedPower(c.type) == 0) continue;
        bool powered = c.powerSource == Workshop::MainPowerSource;
        if (c.type == Workshop::Machine::PowerBox) powered = network.branches[i].enabled;
        else if (Workshop::RatedPower(c.type) > 0)
            powered = c.powerSource >= 0 && network.branches[c.powerSource].enabled && network.branches[c.powerSource].speed > 0;
        if (mTracedWire && (mTracedWire->port >= 0 || (i != mTracedWire->target && i != mTracedWire->source))) continue;
        if (powered && !PowerLayerVisible()) continue;
        const auto p = CellScreenCenter(Workshop::FactoryRow(i), Workshop::FactoryColumn(i)) + Vector(0, 23 * mMapZoom);
        g->FillRect(p.x - 9, p.y - 8, 18, 16, powered ? glm::vec4(51, 68, 43, 255) : kNoPower);
        g->DrawRect(p.x - 9, p.y - 8, 18, 16, kCable);
        DrawUtilityIcon(g, "power", p.x - 6, p.y - 6, 12);
    }
    if (mTool == Tool::Inspect && !mTracedWire && mSelected >= 0 && World().Cells()[mSelected].type == Workshop::Machine::Reactor) {
        const auto& pumps = World().ReactorAt(mSelected).pumps;
        const float size = kCellW * mMapZoom;
        for (int p = 0; p < 2; ++p) {
            const int well = pumps[p];
            if (well < 0 || (p == 1 && well == pumps[0])) continue;
            const auto center = CellScreenCenter(Workshop::FactoryRow(well), Workshop::FactoryColumn(well));
            DrawWellMarker(g, center - Vector(size / 2, size / 2), size, well == pumps[0], well == pumps[1]);
        }
    }
    g->PopClipRect();
}


/** 追踪一个接收端及其上游电缆。信号 A、B 即使有同一个来源也可分别定位。 */
bool WorkshopScene::ShowWire(int source, int target, int port) const {
    if (mTracedWire) {
        const auto& wire = *mTracedWire;
        if (wire.source == source && wire.target == target && wire.port == port) return true;
        return port < 0 && wire.port < 0 && source == Workshop::MainPowerSource && target == wire.source;
    }
    if (mTool == Tool::Power && mWireSource != -1)
        return source == mWireSource || target == mWireSource;
    if ((mTool == Tool::WireA || mTool == Tool::WireB) && mWireSource >= 0)
        return source == mWireSource || target == mWireSource;
    if (mTool != Tool::Inspect || mSelected < 0) return true;
    return source == mSelected || target == mSelected
        || (port < 0 && source == Workshop::MainPowerSource && World().Cells()[mSelected].powerSource == target);
}

std::string WorkshopScene::WireDescription(const WireLink& wire) const {
    const auto name = [&](int cell) -> std::string {
        if (cell == Workshop::MainPowerSource) return "总站";
        return std::format("{} ({}行{}列)", Workshop::Describe(World().Cells()[cell].type).name,
            Workshop::FactoryRow(cell) + 1, Workshop::FactoryColumn(cell) + 1);
    };
    if (wire.port >= 0) {
        const auto& target = World().Cells()[wire.target];
        return std::format("{}　{} → {} · {}", Workshop::ReadsQuantity(target,wire.port) ? "计量" : "信号",
            name(wire.source),name(wire.target),Workshop::PortLabel(target,wire.port));
    }
    const auto type = World().Cells()[wire.target].type;
    if (Workshop::IsPowerFacility(type)) return std::format("并网　{} {} 总站", name(wire.target), type == Workshop::Machine::Battery ? "↔" : "→");
    return std::format("供电　{} → {}", name(wire.source), name(wire.target));
}

void WorkshopScene::OpenWireList() {
    if (mFrontView || mLoadFailed || mUIManager.GetTopActiveMessageBox()) return;
    const int anchor = mSelected < 0 ? Workshop::MainPowerSource : mSelected;
    mWirePage = 0; mListedWires.clear(); mWireNotice.clear(); CancelMapGesture();
    for (int i = 0; i < Workshop::CellCount; ++i) {
        const auto& c = World().Cells()[i];
        if (c.powerSource != -1 && (i == anchor || c.powerSource == anchor)) mListedWires.push_back({c.powerSource, i, -1});
        for (int port = 0; port < 2; ++port)
            if (c.inputs[port] >= 0 && (i == anchor || c.inputs[port] == anchor)) mListedWires.push_back({c.inputs[port], i, port});
    }
    auto builder = GameMessageBox::Builder(Vector(550, 300)).Panel(900, 530);
    builder.Button("返回", Vector(880, 52), Vector(90, 32), 15, [] {});
    builder.Button("上一页", Vector(708, 509), Vector(115, 34), 15, [this] { --mWirePage; }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    builder.Button("下一页", Vector(845, 509), Vector(115, 34), 15, [this] { ++mWirePage; }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    for (int row = 0; row < 8; ++row)
        builder.Button("", Vector(135, 131 + row * 45.f), Vector(680, 37), 16, [this, row] { FocusWire(row); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    for (int row = 0; row < 8; ++row)
        builder.Button("断开", Vector(832, 131 + row * 45.f), Vector(130, 37), 16, [this, row] {
            const int index = mWirePage * 8 + row;
            if (index >= 0 && index < static_cast<int>(mListedWires.size())) CutWire(mListedWires[index]);
        }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    mWireListDialog = builder.Show(); mDismissibleDialog = mWireListDialog;
    mWireListDialog->SetCustomDraw([this](Graphics* g) { DrawWireList(g); });
}

/** 按接收端和端口断开单条线路，同源的另一信号口和同箱支路保持原接法。 */
void WorkshopScene::CutWire(WireLink wire) {
    const auto& target = World().Cells()[wire.target];
    if ((wire.port < 0 ? target.powerSource : target.inputs[wire.port]) != wire.source) return;
    const std::string description = WireDescription(wire);
    if (SubmitAction(wire.port < 0 ? "disconnect_power" : wire.port == 0 ? "disconnect_a" : "disconnect_b", wire.target)) {
        std::erase_if(mListedWires, [&](const WireLink& listed) { return listed == wire; });
        if (mTracedWire == wire) mTracedWire.reset();
        mWirePage = std::min(mWirePage, std::max(0, static_cast<int>(mListedWires.size()) - 1) / 8);
        mWireNotice = mNotice = "已断开：" + description;
    }
}

void WorkshopScene::FocusWire(int row) {
    const int index = mWirePage * 8 + row;
    if (index < 0 || index >= static_cast<int>(mListedWires.size())) return;
    mTracedWire = mListedWires[index];
    mTool = Tool::Inspect; mWireSource = -1;
    const auto visible = [this](int i) { return i < 0 || IsCellVisible(Workshop::FactoryRow(i), Workshop::FactoryColumn(i)); };
    if (!visible(mTracedWire->source) || !visible(mTracedWire->target)) {
        const int end = mTracedWire->target, start = mTracedWire->source >= 0 ? mTracedWire->source : end;
        const Vector a((Workshop::FactoryColumn(start) + .5f) * kCellW, (Workshop::FactoryRow(start) + .5f) * kCellH);
        const Vector b((Workshop::FactoryColumn(end) + .5f) * kCellW, (Workshop::FactoryRow(end) + .5f) * kCellH);
        mMapZoom = std::min({mMapZoom, kViewW / (std::abs(b.x - a.x) + 2 * kCellW), kViewH / (std::abs(b.y - a.y) + 2 * kCellH)});
        mMapOffset = Vector(kViewW * .5f, kViewH * .5f) - (a + b) * (.5f * mMapZoom);
        ClampFactoryCamera();
    }
    mNotice = "点「断开此线」拆线，点其他格结束查线";
    mWireListDialog->Close();
}

void WorkshopScene::DrawWireList(Graphics* g) {
    const auto label = [](const std::string& value, float x, float y, int size) {
        GameAPP::GetInstance().DrawText(value, Vector(x, y), glm::vec4(57, 74, 42, 255), ResourceKeys::Fonts::FONT_FZCQ, size);
    };
    g->FillRect(100, 35, 900, 530, glm::vec4(235, 225, 184, 255));
    g->DrawRect(100, 35, 900, 530, glm::vec4(64, 95, 45, 255));
    const auto title = mSelected < 0 ? std::string("总站") : std::format("{} · {}行{}列", Workshop::Describe(World().Cells()[mSelected].type).name,
        Workshop::FactoryRow(mSelected) + 1, Workshop::FactoryColumn(mSelected) + 1);
    label("查线 · " + title, 132, 53, 23);
    label(!mWireNotice.empty() ? mWireNotice : mListedWires.empty() ? "这台设备尚未接线。" : "点线路查看两端，点右侧断开这条连接。", 134, 97, 15);
    const int count = static_cast<int>(mListedWires.size()), pages = std::max(1, (count + 7) / 8);
    mWirePage = std::clamp(mWirePage, 0, pages - 1);
    label(std::format("{} 条连接     {}/{} 页", count, mWirePage + 1, pages), 139, 515, 16);
    mWireListDialog->GetButton(1)->SetEnabled(mWirePage > 0);
    mWireListDialog->GetButton(2)->SetEnabled(mWirePage + 1 < pages);
    for (int row = 0; row < 8; ++row) {
        auto button = mWireListDialog->GetButton(3 + row);
        const int index = mWirePage * 8 + row;
        button->SetEnabled(index < count);
        mWireListDialog->GetButton(11 + row)->SetEnabled(index < count);
        if (index < count) button->SetText(WireDescription(mListedWires[index]), ResourceKeys::Fonts::FONT_FZCQ, 16);
    }
    for (int i = 0; i < 19; ++i) {
        auto button = mWireListDialog->GetButton(i);
        if (button->IsEnabled()) { button->SetTextColor(i < 11 ? glm::vec4(255, 228, 142, 255) : glm::vec4(255, 183, 140, 255)); button->Draw(g); }
    }
}
