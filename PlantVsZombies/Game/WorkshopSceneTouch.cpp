#include "WorkshopScene.h"
#include "Plant/PlantUpgradeRules.h"
#include "../GameApp.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr float kFingerSlop = 14; // 手指轻点允许的抖动，逻辑像素
constexpr Uint32 kQuoteHoldMs = 300; // 原位改造从轻点购买转为只读查价的按住时长，毫秒
constexpr float kMinPinchSpan = 12; // 两指过近时仅跟随中点，避免距离比放大噪声，逻辑像素
}

bool WorkshopScene::TouchControls() const {
    return GameAPP::GetInstance().GetInputHandler().UsesTouchControls();
}

bool WorkshopScene::ContinuousTool() const {
    const auto& input = GameAPP::GetInstance().GetInputHandler();
    return (TouchControls() && mContinuousTouch) || input.IsKeyDown(SDLK_LSHIFT) || input.IsKeyDown(SDLK_RSHIFT);
}

/** 手指抬起后隐藏地图浮签和手持预览；选中框及操作按钮继续保留。 */
Vector WorkshopScene::WorkshopPointer() const {
    const auto& input = GameAPP::GetInstance().GetInputHandler();
    if (!TouchControls()) return input.GetMousePosition();
    return mMapFingers.empty() ? Vector(-100, -100) : mMapFingers.front().point;
}

void WorkshopScene::RefreshTouchViewport() {
    SDL_FRect rect{};
    if (!mLoadFailed && !mChoosingDifficulty && !mUIManager.GetTopActiveMessageBox())
        rect = mFrontView ? SDL_FRect{207, 88, SCENE_WIDTH - 207, 487} : SDL_FRect{kGridX, kGridY, kViewW, kViewH};
    GameAPP::GetInstance().GetInputHandler().SetTouchViewport(rect);
}

void WorkshopScene::BeginGridPress(Vector point) {
    mLeftPending = true; mLeftPanning = false; mLeftStart = point; mLeftOffset = mMapOffset;
    mPressCell = mFrontView ? FrontCellAt(point) : FactoryCellAt(point);
    mPressTool = mTool; mFrontPressTool = mFrontTool;
}

void WorkshopScene::MoveGridPress(Vector point, float threshold) {
    const auto delta = point - mLeftStart;
    if (delta.x * delta.x + delta.y * delta.y >= threshold * threshold) {
        mLeftPanning = true; mLastMachineClick = -1;
    }
    if (mLeftPanning && !mFrontView && mTool != Tool::Region) { mMapOffset = mLeftOffset + delta; ClampFactoryCamera(); }
}

void WorkshopScene::EndGridPress(Vector point) {
    const int cell = mFrontView ? FrontCellAt(point) : FactoryCellAt(point);
    if (!mFrontView && mTool == Tool::Region && mPressTool == Tool::Region && mLeftPending && mPressCell >= 0 && cell >= 0) {
        const int start = mPressCell;
        mLeftPending = mLeftPanning = false; mPressCell = -1;
        if (start != cell || mRegionStart >= 0) CompleteArea(mRegionStart >= 0 ? mRegionStart : start,cell);
        else mRegionStart = start;
        return;
    }
    const bool tap = mLeftPending && !mLeftPanning && cell >= 0 && cell == mPressCell
        && mPressTool == mTool && mFrontPressTool == mFrontTool;
    mLeftPending = mLeftPanning = false; mPressCell = -1;
    if (tap) {
        if (mFrontView) HandleFrontClick(cell, point);
        else HandleGridClick(cell, point);
    }
}

bool WorkshopScene::IsUpgradeQuoteHold(Uint32 now) const {
    return mFrontView && mFrontTool == FrontTool::Plant && IsUpgradePlantType(mFrontBuildType)
        && mLeftPending && !mLeftPanning && mMapFingers.size() == 1
        && now - mMapFingers.front().pressedAt >= kQuoteHoldMs;
}

/** 逐事件处理触点，快速划过再划回也会取消轻点。双指以移动的中点为锚，剩一指后可接着拖。 */
bool WorkshopScene::UpdateViewportTouch() {
    const auto& input = GameAPP::GetInstance().GetInputHandler();
    const auto& events = input.GetViewportTouches();
    if (events.empty()) {
        if (!input.HasViewportTouch() && !mMapFingers.empty()) CancelMapGesture();
        return input.HasViewportTouch();
    }
    for (const auto& event : events) {
        if (mUIManager.GetTopActiveMessageBox()) break;
        if (event.type == SDL_FINGERDOWN) {
            if (event.first) {
                mMapFingers.clear();
                BeginGridPress(event.point);
            } else {
                if (mMapFingers.empty()) continue; // 取消后的余指必须全部松开
                mLeftPanning = true; mLastMachineClick = -1; mPressCell = -1;
            }
            mMapFingers.push_back({event.finger, event.point, event.timestamp});
            continue;
        }
        const auto finger = std::find_if(mMapFingers.begin(), mMapFingers.end(),
            [&](const Finger& f) { return f.id == event.finger; });
        if (finger == mMapFingers.end()) continue;
        if (mMapFingers.size() == 1) {
            finger->point = event.point;
            MoveGridPress(event.point, kFingerSlop);
        } else {
            const auto old = finger->point;
            finger->point = event.point;
            if (!mFrontView && finger - mMapFingers.begin() < 2) {
                const auto other = (finger == mMapFingers.begin() ? mMapFingers[1] : mMapFingers[0]).point;
                const auto before = old - other, after = event.point - other;
                const float from = std::hypot(before.x, before.y), to = std::hypot(after.x, after.y);
                const float ratio = from >= kMinPinchSpan && to >= kMinPinchSpan ? to / from : 1.0f;
                ZoomFactory(mMapZoom * ratio, (old + other) * 0.5f, (event.point - old) * 0.5f);
            }
        }
        if (event.type == SDL_FINGERUP) {
            // 长按只结束本次查价，保留改造工具，下一次轻点才提交。
            if (IsUpgradeQuoteHold(event.timestamp)) {
                CancelMapGesture();
                continue;
            }
            mMapFingers.erase(finger);
            if (mMapFingers.empty()) EndGridPress(event.point);
            else if (mMapFingers.size() == 1) {
                mLeftStart = mMapFingers.front().point; mLeftOffset = mMapOffset;
            }
        }
    }
    return true;
}
