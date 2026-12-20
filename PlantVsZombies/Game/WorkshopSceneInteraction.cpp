#include "WorkshopScene.h"
#include "../GameApp.h"
#include "../DeltaTime.h"
#include <algorithm>
#include <cmath>
#include <format>

namespace {
constexpr float kDragThreshold = 8; // 左键移动超过此逻辑像素距离才进入拖图，过滤点击抖动
constexpr float kKeyboardPanSpeed = 400; // 方向键平移速度，逻辑像素/秒；暂停时仍可操作视图
const glm::vec4 kRemoveColor{164, 44, 37, 255}; // 拆除模式警示底色
const glm::vec4 kHoverColor{91, 217, 245, 255}; // 鼠标指向的机器；与已选中金框区分
void Label(const std::string& value, float x, float y, int size = 15, glm::vec4 color = glm::vec4(255, 249, 219, 255)) {
    GameAPP::GetInstance().DrawText(value, Vector(x, y), color, ResourceKeys::Fonts::FONT_FZCQ, size);
}

void Cross(Graphics* g, Vector center, float radius, glm::vec4 color) {
    for (int stroke = -1; stroke <= 1; ++stroke) {
        g->DrawLine(center.x - radius, center.y - radius + stroke, center.x + radius, center.y + radius + stroke, color);
        g->DrawLine(center.x - radius, center.y + radius + stroke, center.x + radius, center.y - radius + stroke, color);
    }
}
}

bool WorkshopScene::IsFactoryPointer(Vector point) const {
    return point.x >= kGridX && point.x < kGridX + kViewW && point.y >= kGridY && point.y < kGridY + kViewH;
}
int WorkshopScene::HoveredMachine() const {
    if (mFrontView || mUIManager.GetTopActiveMessageBox() || mMapDragging || mLeftPanning) return -1;
    const int index = World().FootprintOwner(FactoryCellAt(WorkshopPointer()));
    if (mTool == Tool::ChooseReactor && index >= 0 && !World().Cells()[index].IsScheduledReactor()) return -1;
    return index >= 0 && World().Cells()[index].type != Workshop::Machine::Empty ? index : -1;
}
void WorkshopScene::CancelMapGesture() {
    mLastMachineClick = -1;
    mMapDragging = mLeftPending = mLeftPanning = mSuppressGridUntilRelease = false;
    mPressCell = -1; mMapFingers.clear();
}
void WorkshopScene::CancelTool() {
    mTracedWire.reset();
    mLastMachineClick = -1;
    mContinuousTouch = false;
    mBindingMachine = mRegionStart = -1;
    ClearFrontPreview();
    mTool = Tool::Inspect; mWireSource = -1; mSelected = -1;
    mFrontTool = FrontTool::Inspect; mSelectedShooter = -1;
    CancelMapGesture(); mHoverKey = -1; mTooltipLines.clear();
    mNotice = "查看模式：轻点选中机器，双击打开配置。";
}
void WorkshopScene::SelectTool(Tool tool) {
    if ((tool == Tool::WireA || tool == Tool::WireB) && !World().Unlocked(Workshop::Machine::Switch)) return;
    if (mTool == tool || tool == Tool::Inspect) { CancelTool(); return; }
    CancelTool(); mTool = tool;
    mNotice = tool == Tool::Remove ? "拆除会返还费用，机内弹药会丢弃。"
        : "接线模式：先点来源，再点目标。";
}
const char* WorkshopScene::ToolName() const {
    switch (mTool) {
    case Tool::Build: return "建造";
    case Tool::Remove: return "拆除";
    case Tool::WireA: return "接 A 口";
    case Tool::WireB: return "接 B 口";
    case Tool::Power: return "接供电线";
    case Tool::ChooseReactor: return "核电定位";
    case Tool::Region: return "框选";
    case Tool::Paste: return "粘贴";
    case Tool::PickBox: return "接电";
    case Tool::ReturnAmmo: return "退料";
    default: return "查看";
    }
}

/** R 永远优先作用于指向的实体；建造时指向空地才转预览，刚放下的机器可直接旋转。 */
void WorkshopScene::RotateMachine(int target) {
    if (mLeftPending || mMapDragging || mUIManager.GetTopActiveMessageBox()) return;
    if (target < 0 && mTool == Tool::Build) {
        if (Workshop::HasDirectionalOutput(mBuildType)) {
            mDirection = (mDirection + 1) % 4;
            mBuildDirections[static_cast<size_t>(mBuildType)] = mDirection;
        } else mNotice = "此设备没有出料方向，无需旋转。";
        return;
    }
    if (target < 0) target = mSelected;
    if (target < 0 || World().Cells()[target].type == Workshop::Machine::Empty) return;
    mSelected = target;
    if (!Workshop::HasDirectionalOutput(World().Cells()[target].type)) {
        mNotice = "此设备没有出料方向；装填口请设置目标路线。"; return;
    }
    if (SubmitAction("rotate", target)) {
        if (mTool == Tool::Build && World().Cells()[target].type == mBuildType) {
            mDirection = World().Cells()[target].direction;
            mBuildDirections[static_cast<size_t>(mBuildType)] = mDirection;
        }
        mNotice = std::string("已旋转：朝") + Workshop::DirectionName(World().Cells()[target].direction) + "出料。";
        mHoverKey = -1; mTooltipLines.clear();
    }
}

/** 左键松开才提交格位操作；框选拖动只生成选区，其他工具拖动只移镜头。 */
void WorkshopScene::UpdateFactoryInput() {
    auto& input = GameAPP::GetInstance().GetInputHandler();
    const auto point = input.GetMousePosition();
    if (input.IsMouseButtonPressed(SDL_BUTTON_MIDDLE) && IsFactoryPointer(point)) {
        CancelMapGesture(); mMapDragging = true; mSuppressGridUntilRelease = true; mDragPoint = point;
    }
    if (mMapDragging && input.IsMouseButtonDown(SDL_BUTTON_MIDDLE)) {
        mMapOffset = mMapOffset + point - mDragPoint; mDragPoint = point; ClampFactoryCamera();
    } else mMapDragging = false;
    if (!mSuppressGridUntilRelease && input.IsMouseButtonPressed(SDL_BUTTON_LEFT) && IsFactoryPointer(point)) {
        BeginGridPress(point);
    }
    if (mLeftPending && (input.IsMouseButtonDown(SDL_BUTTON_LEFT) || input.IsMouseButtonReleased(SDL_BUTTON_LEFT)))
        MoveGridPress(point, kDragThreshold);
    const auto offsetBefore = mMapOffset;
    const float zoomBefore = mMapZoom;
    if (IsFactoryPointer(point) && input.GetMouseWheel() != 0) ZoomFactory(mMapZoom * std::pow(1.15f, input.GetMouseWheel()), point);
    const float distance = kKeyboardPanSpeed * DeltaTime::GetFixedStep();
    if (input.IsKeyDown(SDLK_LEFT)) mMapOffset.x += distance;
    if (input.IsKeyDown(SDLK_RIGHT)) mMapOffset.x -= distance;
    if (input.IsKeyDown(SDLK_UP)) mMapOffset.y += distance;
    if (input.IsKeyDown(SDLK_DOWN)) mMapOffset.y -= distance;
    ClampFactoryCamera();
    if (mLeftPending && (zoomBefore != mMapZoom || offsetBefore.x != mMapOffset.x || offsetBefore.y != mMapOffset.y)) {
        mLeftPanning = true; mLeftStart = point; mLeftOffset = mMapOffset;
    }
    if (mSuppressGridUntilRelease) {
        if (!input.IsMouseButtonDown(SDL_BUTTON_LEFT) && !input.IsMouseButtonDown(SDL_BUTTON_MIDDLE)) mSuppressGridUntilRelease = false;
        return;
    }
    if (mLeftPending && input.IsMouseButtonReleased(SDL_BUTTON_LEFT)) {
        EndGridPress(point);
    } else if (mLeftPending && !input.IsMouseButtonDown(SDL_BUTTON_LEFT)) {
        // 焦点丢失导致 InputHandler 重置时取消悬而未决的点击，不在回到窗口后补做。
        mLeftPending = mLeftPanning = false; mPressCell = -1;
    }
}

std::string WorkshopScene::WireHint(int index) const {
    if (index < 0 || World().Cells()[index].type == Workshop::Machine::Empty) return "请选择一台机器，空地不能接线";
    if (mWireSource < 0) {
        if (mTool == Tool::WireB && !Workshop::HasSignalOutput(World().Cells()[index].type)) return "B 口来源需要逻辑信号";
        if (!Workshop::HasSignalOutput(World().Cells()[index].type)) return "只可作为库存或物料计量来源";
        return "点击设为来源，再点接收机器";
    }
    const int port = mTool == Tool::WireB ? 1 : 0;
    if (World().CanConnect(mWireSource, index, port)) {
        const auto& target = World().Cells()[index];
        return Workshop::PortLabel(target,port) + " · " + Workshop::PortAction(target,port);
    }
    const auto type = World().Cells()[index].type;
    if (!Workshop::HasSignalInput(type,port))
        return port ? "这台机器没有 B 口" : "这台机器没有 A 口";
    if (port == 1 && type == Workshop::Machine::Cooler && World().CompletedWaves() < 8) return "守住第 8 波开放冷凝配方选择口";
    return Workshop::ReadsQuantity(World().Cells()[index], port) ? "来源与计数方式不匹配" : "需要开关、检测器或逻辑信号";
}

/** 状态使用文字、工具按钮描边、目标轮廓和光标标签共同表达，不能只依靠底部颜色。 */
void WorkshopScene::DrawInteraction(Graphics* g) {
    if (mFrontView || mLoadFailed) return;
    const bool removing = mTool == Tool::Remove, wiring = mTool == Tool::WireA || mTool == Tool::WireB, power = mTool == Tool::Power;
    const auto color = removing ? kRemoveColor : power ? glm::vec4(111, 87, 32, 255) : wiring ? SignalWireColor(mTool == Tool::WireB ? 1 : 0, false) : glm::vec4(45, 91, 63, 255);
    g->FillRect(kGridX, 128, kViewW, 34, color);
    Label(std::string(ToolName()) + (mTool == Tool::Inspect ? "模式" : "中"), 27, 135, 19);
    std::string instruction = removing ? "点一台后退出 · Shift 连拆 · Esc / 右键取消"
        : wiring ? (mWireSource < 0 ? "先点信号来源，再点接收机器 · 蓝实线接 A，橙虚线接 B" : "点接收机器 · Shift 连续接线 · Esc 取消")
        : mTool == Tool::Build ? std::string(Workshop::Describe(mBuildType).name) + " · R 旋转指向的机器 / 空地预览 · Esc 结束"
        : "R 旋转 · 单击选择 / 双击配置 · 按住左键拖图";
    if (power) instruction = "点总站接配电箱，再从配电箱接机器";
    if (TouchControls()) {
        if (removing) instruction = "点机器拆除，再点拆除退出";
        else if (wiring) instruction = mWireSource < 0 ? "先点来源，再点接收机器" : "点接收机器连线，点查看结束";
        else if (mTool == Tool::Build) instruction = "点空地建造，点机器选中";
        else if (!power) instruction = "轻点选择 · 单指拖图 · 双指缩放";
    }
    if (mTool == Tool::ChooseReactor) instruction = "点选高亮的机组，打开本波启动配置";
    if (mTool == Tool::Region) instruction = mRegionStart >= 0 ? "点对角格结束框选" : "拖出矩形，或依次点两个对角格";
    if (mTool == Tool::Paste) instruction = "点左上角放置 · 可连续施工 · 点查看结束";
    if (mTool == Tool::PickBox) instruction = "点一只配电箱，把选区里的耗电机器接过去";
    if (mTool == Tool::ReturnAmmo) instruction = "点接收旧料的弹药仓，装不下的留在前线";
    const auto signalHint = PausedSignalHint();
    const auto selectedType = mSelected >= 0 ? World().Cells()[mSelected].type : Workshop::Machine::Empty;
    const bool signalView = wiring || (mTool == Tool::Inspect && (Workshop::IsLogic(selectedType)
        || Workshop::HasSignalInput(selectedType, 0) || Workshop::HasSignalInput(selectedType, 1)));
    const bool showSignalPause = signalView && !signalHint.empty();
    // 右侧留给总站和接电按钮；暂停说明与接线步骤在左侧分两行，不能相互遮盖。
    g->PushClipRect(130, 129, mTouchActionButton->IsEnabled() ? 315 : 440, 33);
    Label(instruction, 132, showSignalPause ? 130 : 138, showSignalPause ? 12 : 14);
    if (showSignalPause) Label(signalHint, 132, 147, 11, glm::vec4(255, 228, 142, 255));
    g->PopClipRect();
    if (mTool == Tool::Inspect || removing || wiring || power) {
        const auto button = power ? mPowerWireButton : removing ? mRemoveButton : mTool == Tool::WireA ? mWireAButton : mTool == Tool::WireB ? mWireBButton : mInspectButton;
        const float width = power ? 102 : wiring ? 90 : 75;
        if (button) {
            const auto center = button->GetCenter();
            for (int edge = 0; edge < 3; ++edge) g->DrawRect(center.x - width / 2 - edge, center.y - 15 - edge, width + edge * 2, 30 + edge * 2, color);
        }
    }
    // 供电线先绘制，鼠标说明最后盖上，避免跨格线路压住操作提示。
    DrawPowerNetwork(g);
    if (mPowerSourceButton) mPowerSourceButton->Draw(g);
    if (mPowerWireButton) mPowerWireButton->Draw(g);
    if (mTouchActionButton->IsEnabled()) mTouchActionButton->Draw(g);
    if (mUIManager.GetTopActiveMessageBox()) return;
    const auto mouse = WorkshopPointer();
    const bool panning = mMapDragging || mLeftPanning;
    const int hover = HoveredMachine();
    g->PushClipRect(static_cast<int>(kGridX), static_cast<int>(kGridY), static_cast<int>(kViewW), static_cast<int>(kViewH));
    if (removing) for (int edge = 0; edge < 3; ++edge) g->DrawRect(kGridX + edge, kGridY + edge, kViewW - edge * 2, kViewH - edge * 2, kRemoveColor);
    if (!panning && hover >= 0) {
        const auto center = CellScreenCenter(Workshop::FactoryRow(hover), Workshop::FactoryColumn(hover));
        const float size = kCellW * mMapZoom;
        const float width = World().Cells()[hover].type == Workshop::Machine::Reactor ? 2 * size : size;
        const auto outline = removing ? glm::vec4(255, 94, 71, 255) : kHoverColor;
        for (int edge = 0; edge < 2; ++edge) g->DrawRect(center.x - size / 2 + edge, center.y - size / 2 + edge, width - edge * 2, size - edge * 2, outline);
        if (removing) Cross(g, center + Vector((width - size) / 2, 0), size * 0.32f, outline);
        else if (!wiring && !power && Workshop::HasDirectionalOutput(World().Cells()[hover].type)) {
            for (int port = 0; port < (World().Cells()[hover].type == Workshop::Machine::Splitter ? 2 : 1); ++port) {
                const auto output = World().InspectOutput(hover, port == 1);
                const int direction = (World().Cells()[hover].direction + port) % 4;
                const Vector step(direction == 0 ? size : direction == 2 ? -size : 0, direction == 1 ? size : direction == 3 ? -size : 0);
                const auto end = center + step;
                const auto routeColor = output.ready ? glm::vec4(101, 237, 137, 255) : glm::vec4(255, 172, 55, 255);
                for (int stroke = -1; stroke <= 1; ++stroke) g->DrawLine(center.x, center.y + stroke, end.x, end.y + stroke, routeColor);
                g->DrawRect(end.x - size / 2 + 3, end.y - size / 2 + 3, size - 6, size - 6, routeColor);
                if (!output.ready) Cross(g, end, 8, routeColor);
                Label("出料", center.x + step.x * 0.5f - 14, center.y + step.y * 0.5f - 17, 12, routeColor);
            }
        }
    }
    if (wiring && mWireSource >= 0 && !panning && (!TouchControls() || IsFactoryPointer(mouse))) {
        const auto source = CellScreenCenter(Workshop::FactoryRow(mWireSource), Workshop::FactoryColumn(mWireSource));
        const int port = mTool == Tool::WireB ? 1 : 0;
        DrawSignalWire(g, source, mouse, port, World().Cells()[mWireSource].signal,
            hover >= 0 && Workshop::ReadsQuantity(World().Cells()[hover], port));
        g->FillCircle(source.x, source.y, 5, glm::vec4(241, 221, 255, 255));
    }
    if (power && mWireSource != -1 && !panning && (!TouchControls() || IsFactoryPointer(mouse))) {
        const auto source = mWireSource == Workshop::MainPowerSource ? mPowerSourceButton->GetCenter()
            : CellScreenCenter(Workshop::FactoryRow(mWireSource), Workshop::FactoryColumn(mWireSource)) + Vector(0, 23 * mMapZoom);
        g->DrawLine(source.x, source.y, mouse.x, mouse.y, glm::vec4(255, 218, 87, 255));
    }
    g->PopClipRect();
    if (TouchControls() || !IsFactoryPointer(mouse)) return;
    std::string title, detail;
    auto badgeColor = color;
    if (panning) { title = "拖动地图"; detail = "松手结束，本次不会施工"; badgeColor = glm::vec4(43, 65, 78, 245); }
    else if (removing) {
        title = hover >= 0 ? std::string("拆除：") + Workshop::Describe(World().Cells()[hover].type).name : "拆除模式";
        detail = hover >= 0 ? std::format("最多退 {} 阳光，丢弃 {} 颗弹药", World().RemoveRefund(hover), World().Cells()[hover].TotalStock()) : "点机器拆除 · Esc 取消";
    } else if (power) {
        title = mWireSource == Workshop::MainPowerSource ? "供电：选择配电箱" : mWireSource >= 0 ? "供电：选择加工机器" : "供电：先选择配电箱";
        detail = mWireSource != -1 && World().CanConnectPower(mWireSource, hover) ? "点击接电 · 可继续连接多台机器"
            : hover >= 0 && World().Cells()[hover].type == Workshop::Machine::PowerBox ? "点击选择此箱 · 点总站可重新接入"
            : "总站接配电箱；配电箱接加工机器";
    } else if (wiring) { title = mWireSource < 0 ? "先点信号来源" : (mTool == Tool::WireB ? "接到这台机器的 B 口" : "接到这台机器的 A 口"); detail = WireHint(hover); }
    else if (mTooltipLines.empty() && hover >= 0 && Workshop::HasDirectionalOutput(World().Cells()[hover].type)) {
        title = std::string("R 旋转这台 · 朝") + Workshop::DirectionName(World().Cells()[hover].direction) + "出料";
        detail = World().InspectOutput(hover).message;
    }
    if (title.empty()) return;
    const float x = std::clamp(mouse.x + 18, 18.0f, 805.0f), y = std::clamp(mouse.y + 22, 170.0f, 530.0f);
    g->FillRect(x, y, 277, 53, badgeColor); g->DrawRect(x, y, 277, 53, glm::vec4(255, 232, 178, 255));
    Label(title, x + 9, y + 6, 15);
    const auto font = ResourceKeys::Fonts::FONT_FZCQ;
    g->DrawText(detail,font,13,glm::vec4(255,255,255,255),x+9,y+30,
        std::min(1.f,259.f/std::max(1.f,g->MeasureTextWidth(detail,font,13))));
}
