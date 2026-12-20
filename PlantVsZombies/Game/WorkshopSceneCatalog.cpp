#include "Workshop/WorkshopGuide.h"
#include "WorkshopScene.h"
#include "Workshop/WorkshopText.h"
#include "../GameApp.h"
#include <algorithm>
#include <cmath>
#include <format>

namespace {
using Workshop::Text;
using Workshop::FormatText;
constexpr int kRecentLimit = 6; // 侧栏最近选择的机器种类上限，不限制建造数量
constexpr int kMachinesPerPage = 9; // 每类图册每页三列三行，增加电路不挤小图卡
constexpr float kCardGap = 14; // 图册卡片间距，逻辑像素
constexpr float kCardsWidth = 956; // 卡片区域总宽度，逻辑像素
const glm::vec4 kCatalogInk{66, 54, 35, 255}; // 图册正文颜色
const glm::vec4 kCatalogGreen{62, 103, 48, 255}; // 分类与可建造提示颜色
const glm::vec4 kCatalogRed{150, 53, 37, 255}; // 锁定及阳光不足提示颜色

constexpr std::array kTabs{"生产", "物流 / 战术", "电路", "检测", "支援"};
constexpr int kGuideIndex = 1 + static_cast<int>(kTabs.size());
constexpr int kMachineCount = static_cast<int>(Workshop::Machine::Count) - 1;
constexpr int kBoxIndex = kGuideIndex + 1 + 2*kMachineCount;

int Category(Workshop::Machine type) {
    using M = Workshop::Machine;
    if (Workshop::IsProbe(type)) return 3;
    if (Workshop::IsSupport(type) || type == M::Controller) return 4;
    if (type == M::WellPump) return 0;
    if (Workshop::IsPowerFacility(type) || type == M::Solar || type == M::Grower || type == M::PressureGrower || type == M::Cooler || type == M::SporeGrower || type == M::MelonGrower || type == M::Recycler || type == M::RepairAssembler) return 0;
    return Workshop::IsLogic(type) ? 2 : 1;
}
struct CardLayout { Vector pos, size; };
/** 命中框和绘制共用布局；统一三列三行，新增维修机和配电箱也不裁出图册。 */
CardLayout Layout(int, int slot) {
    const int columns = 3;
    const float width = (kCardsWidth - (columns - 1) * kCardGap) / columns;
    return {Vector(72 + (slot % columns) * (width + kCardGap), 147 + (slot / columns) * 123.0f),
        Vector(width, 112)};
}
void Label(const std::string& value, float x, float y, int size = 16, glm::vec4 color = kCatalogInk) {
    GameAPP::GetInstance().DrawText(value, Vector(x, y), color, ResourceKeys::Fonts::FONT_FZCQ, size);
}
std::array<std::string, 2> Summary(Workshop::Machine type, int completedWaves) {
    using M = Workshop::Machine;
    const std::string card = std::string("catalog.") + Workshop::Describe(type).key;
    const auto first = card + ".line1", second = card + ".line2";
    switch (type) {
    case M::Solar: return {Text(first), FormatText(second, Workshop::SolarCollectorRate(1, completedWaves))};
    case M::Grower: return {FormatText(first, Workshop::GrowEnergy), FormatText(second, Workshop::GrowPeriod)};
    case M::SporeGrower: return {Text(first), FormatText(second, Workshop::SporePeriods[0])};
    case M::MelonGrower: return {Text(first), FormatText(second, Workshop::MelonPeriods[0])};
    case M::Cooler: return {Text(completedWaves >= 8 ? first + "_ice_melon" : first), Text(second)};
    case M::Feeder: return {Text(first), Text(completedWaves >= Workshop::Describe(M::Switch).unlockWave ? second + "_circuits" : second)};
    default: return {Text(first), Text(second)};
    }
}
}

bool WorkshopScene::IsCatalogOpen() const { return mCatalog && mCatalog->IsActive(); }

/** 图册只是 UI 模态层，不改玩家手动暂停标志，也不创建或扣费任何机器。 */
void WorkshopScene::OpenCatalog() {
    if (mLoadFailed || mFrontView || IsCatalogOpen() || mUIManager.GetTopActiveMessageBox()) return;
    mCatalogNotice.clear(); CancelMapGesture(); mTooltipLines.clear(); mHoverKey = -1;
    auto builder = GameMessageBox::Builder(Vector(550, 300)).Panel(1012, 552);
    builder.Button("返回", Vector(973, 47), Vector(64, 34), 16, [this] { CloseCatalog(); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    for (int category = 0; category < static_cast<int>(kTabs.size()); ++category)
        builder.Button(kTabs[category], Vector(72 + category * 103.0f, 99), Vector(102, 34), 15,
            [this, category] { mCatalogCategory = category; mCatalogPage = 0; mCatalogNotice.clear(); RefreshCatalog(); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    builder.Button("图解指南", Vector(602, 99), Vector(140, 34), 16, [this] { OpenGuide(); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    for (int i = 1; i < static_cast<int>(Workshop::Machine::Count); ++i) {
        const auto type = static_cast<Workshop::Machine>(i);
        builder.Button("", Vector(-2000, -2000), Vector(1, 1), 12, [this, type] {
            if (!World().Unlocked(type)) {
                mCatalogNotice = type == Workshop::Machine::PressureGrower && World().CompletedWaves() >= 6 ? "需要在戴夫委托中获得高压育豆机蓝图。" : "守住第 " + std::to_string(Workshop::Describe(type).unlockWave) + " 波后解锁，届时会介绍用途与接法。";
                return;
            }
            mCatalogNotice = World().BuildLimitReason(type);
            if (!mCatalogNotice.empty()) return;
            SelectBuild(type); CloseCatalog(false);
        }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    }
    for (int i = 1; i < static_cast<int>(Workshop::Machine::Count); ++i)
        builder.Button("图解", Vector(-2000, -2000), Vector(64, 23), 13, [this, i] { OpenGuide(Workshop::MachineTopic(static_cast<Workshop::Machine>(i))); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    builder.Button("建造配电箱", Vector(790, 99), Vector(235, 34), 16, [this] {
        SelectBuild(Workshop::Machine::PowerBox); CloseCatalog(false);
    }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    builder.Button("上一页", Vector(555, 47), Vector(80, 34), 14, [this] { --mCatalogPage; RefreshCatalog(); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    builder.Button("下一页", Vector(647, 47), Vector(80, 34), 14, [this] { ++mCatalogPage; RefreshCatalog(); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    mCatalog = builder.Show();
    mCatalogPowerBoxButton = mCatalog->GetButton(kBoxIndex);
    mCatalogPowerBoxButton->SetText("　建造配电箱 · " + std::to_string(Workshop::Describe(Workshop::Machine::PowerBox).cost) + " 阳光", ResourceKeys::Fonts::FONT_FZCQ, 16);
    mCatalogPowerBoxButton->SetTextColor(glm::vec4(255, 228, 142, 255));
    mCatalog->SetCustomDraw([this](Graphics* g) { DrawCatalog(g); });
    mCatalogGuideButton = mCatalog->GetButton(kGuideIndex);
    mCatalogGuideButton->SetTextColor(glm::vec4(255, 228, 142, 255));
    mCatalogGuideButton->SetHoverTextColor(glm::vec4(255, 250, 201, 255));
    mMachineButtons.clear(); mMachineGuideButtons.clear();
    for (int i = 1; i < static_cast<int>(Workshop::Machine::Count); ++i) {
        mMachineButtons.push_back(mCatalog->GetButton(i + kGuideIndex));
        mMachineGuideButtons.push_back(mCatalog->GetButton(i + kGuideIndex + kMachineCount));
        mMachineGuideButtons.back()->SetTextColor(glm::vec4(255, 228, 142, 255));
        mMachineGuideButtons.back()->SetHoverTextColor(glm::vec4(255, 250, 201, 255));
    }
    RefreshCatalog();
}

void WorkshopScene::CloseCatalog(bool cancelTool) {
    if (cancelTool) CancelTool();
    if (mCatalog) mCatalog->Close();
    mCatalog.reset(); mCatalogPowerBoxButton.reset(); mCatalogGuideButton.reset(); mMachineButtons.clear(); mMachineGuideButtons.clear(); mCatalogNotice.clear();
    mHoverKey = -1; mTooltipLines.clear();
}

void WorkshopScene::RefreshCatalog() {
    if (!IsCatalogOpen()) return;
    mCatalogNotice.clear(); mTooltipLines.clear(); mHoverKey = -1;
    int slot = 0;
    for (size_t i = 0; i < mMachineButtons.size(); ++i) {
        auto& button = mMachineButtons[i];
        const bool category = Category(static_cast<Workshop::Machine>(i + 1)) == mCatalogCategory;
        const int index = category ? slot++ : -1;
        const bool visible = category && index / kMachinesPerPage == mCatalogPage;
        auto& guide = mMachineGuideButtons[i];
        button->ForceResetHoverState(); button->ResetFrameState(); button->SetEnabled(visible);
        guide->ForceResetHoverState(); guide->ResetFrameState(); guide->SetEnabled(visible && World().Unlocked(static_cast<Workshop::Machine>(i + 1)));
        if (visible) {
            const auto card = Layout(mCatalogCategory, index % kMachinesPerPage);
            button->SetPosition(card.pos); button->SetSize(Vector(card.size.x, card.size.y - 31));
            guide->SetPosition(card.pos + Vector(card.size.x - 80, card.size.y - 28));
        } else { button->SetPosition(Vector(-2000, -2000)); guide->SetPosition(Vector(-2000, -2000)); }
    }
    for (int category = 0; category < static_cast<int>(kTabs.size()); ++category)
        mCatalog->GetButton(category + 1)->SetTextColor(category == mCatalogCategory ? glm::vec4(255, 225, 135, 255) : glm::vec4(225, 225, 192, 255));
    const int pager = kBoxIndex + 1;
    mCatalog->GetButton(pager)->SetEnabled(mCatalogPage > 0);
    mCatalog->GetButton(pager + 1)->SetEnabled((mCatalogPage + 1) * kMachinesPerPage < slot);
}

void WorkshopScene::RememberMachine(Workshop::Machine type) {
    std::erase(mRecentMachines, type);
    mRecentMachines.insert(mRecentMachines.begin(), type);
    if (mRecentMachines.size() > kRecentLimit) mRecentMachines.resize(kRecentLimit);
}

/** 直接复用机器图形绘制，不生成小尺寸截图再放大；虚拟 Cell 只用于外观，不加入模拟。 */
void WorkshopScene::DrawMachineImage(Graphics* g, Workshop::Machine type, float x, float y, float scale, int direction) {
    if (type == Workshop::Machine::Reactor) scale *= .55f;
    Workshop::Cell cell; cell.type = type; cell.direction = direction;
    g->PushTransform(); g->Translate(x, y); g->Scale(scale, scale);
    DrawMachineVisual(g, cell, 0, 0, scale, true, false);
    g->PopTransform();
}

void WorkshopScene::DrawCatalog(Graphics* g) {
    if (!IsCatalogOpen()) return;
    g->FillRect(0, 0, SCENE_WIDTH, SCENE_HEIGHT, glm::vec4(17, 25, 18, 175));
    g->FillRect(50, 30, 1012, 552, glm::vec4(19, 23, 12, 125));
    g->FillRect(44, 24, 1012, 552, glm::vec4(88, 57, 32, 255));
    g->FillRect(51, 31, 998, 538, glm::vec4(148, 105, 53, 255));
    for (int line = 0; line < 8; ++line)
        g->DrawLine(57, 36 + line * 75.0f, 1043, 32 + line * 75.0f, glm::vec4(106, 73, 34, 150));
    g->FillRect(61, 41, 978, 518, glm::vec4(236, 224, 181, 255));
    for (float x : {52.0f, 1048.0f}) for (float y : {32.0f, 568.0f}) {
        g->FillCircle(x, y, 4, glm::vec4(56, 48, 32, 255));
        g->FillCircle(x - 1, y - 1, 2, glm::vec4(198, 183, 133, 255));
    }
    Label("戴夫的施工图册", 75, 49, 27, kCatalogGreen);
    Label("阳光 " + Workshop::CompactSun(World().Energy()), 770, 55, 18);
    Label(std::format("第 {} 页", mCatalogPage + 1), 380, 59, 16);
    for (int i = 0; i <= kGuideIndex; ++i) mCatalog->GetButton(i)->Draw(g);
    mCatalogPowerBoxButton->Draw(g);
    const int pager = kBoxIndex + 1;
    for (int i : {pager, pager + 1}) if (mCatalog->GetButton(i)->IsEnabled()) mCatalog->GetButton(i)->Draw(g);
    DrawMachineImage(g, Workshop::Machine::PowerBox, 800, 104, .42f);
    int slot = 0;
    std::string detail = mCatalogNotice;
    for (size_t i = 0; i < mMachineButtons.size(); ++i) {
        const auto type = static_cast<Workshop::Machine>(i + 1);
        if (!mMachineButtons[i]->IsEnabled()) continue;
        const auto card = Layout(mCatalogCategory, slot++);
        const float x = card.pos.x, y = card.pos.y, w = card.size.x, h = card.size.y;
        const auto& info = Workshop::Describe(type);
        const bool unlocked = World().Unlocked(type), affordable = World().Energy() >= World().BuildCost(type);
        const bool hover = mMachineButtons[i]->IsHovered();
        g->FillRect(x + 3, y + 4, w, h, glm::vec4(74, 64, 35, 90));
        g->FillRect(x, y, w, h, unlocked ? glm::vec4(252, 243, 211, 255) : glm::vec4(220, 215, 194, 255));
        g->FillRect(x, y, w, 4, hover ? glm::vec4(226, 173, 60, 255) : glm::vec4(108, 136, 69, 255));
        g->DrawRect(x, y, w, h, hover ? glm::vec4(180, 123, 30, 255) : glm::vec4(167, 149, 96, 255));
        if (!unlocked) {
            DrawLockedItem(g, x + w / 2, y + 10, 38);
            Label((type == Workshop::Machine::PressureGrower && World().CompletedWaves() >= info.unlockWave ? "委托蓝图尚未获得" : "守住第 " + std::to_string(info.unlockWave) + " 波后解锁"), x + (w - 172) / 2, y + h - 32, 16);
            if (hover && mCatalogNotice.empty()) detail = "尚未解锁：守住第 " + std::to_string(info.unlockWave) + " 波后会展示用途与示例。";
            continue;
        }
        Label(info.name, x + 14, y + 13, 20, unlocked ? kCatalogGreen : kCatalogInk);
        Label(World().BuildCost(type) == 0 ? "免费1次" : std::to_string(info.cost) + " 阳光", x + w - 91, y + 17, 15, affordable ? kCatalogInk : kCatalogRed);
        const float scale = 0.86f;
        const float imageX = x + 14;
        const float imageY = y + 34;
        g->FillRect(imageX - 3, imageY - 3, 53 * scale, 57 * scale, glm::vec4(209, 222, 180, 255));
        DrawMachineImage(g, type, imageX, imageY, scale);
        const auto summary = Summary(type, World().CompletedWaves());
        for (int line = 0; line < 2; ++line)
            Label(summary[line], x + 74, y + 38 + line * 24.0f, 13);
        const bool limited = info.buildLimit < Workshop::CellCount;
        const int built = limited ? World().BuiltCount(type) : 0;
        const bool full = built >= info.buildLimit;
        if (limited) Label(std::format("在场 {}/{}",built,info.buildLimit),x + 123,y + 17,14,full ? kCatalogRed : kCatalogGreen);
        const std::string status = full ? "已达上限 · 拆除可换位" : affordable ? "点击图卡选择建造" : "阳光不足 · 可先选中";
        g->FillRect(x + 9, y + h - 29, w - 18, 23, !full && affordable ? glm::vec4(221, 232, 190, 255) : glm::vec4(209, 201, 179, 255));
        Label(status, x + 16, y + h - 25, 13, !full && affordable ? kCatalogGreen : kCatalogRed);
        mMachineGuideButtons[i]->Draw(g);
        if (hover && mCatalogNotice.empty()) detail = info.Description();
    }
    // 示例只能占用空卡位。支援设备已排到第三行，保留最后一格画接线，不覆盖可点击的设备。
    if (slot == 8 && mCatalogCategory == 4 && World().Unlocked(Workshop::Machine::Overdrive)) {
        using M = Workshop::Machine;
        const auto pos = Layout(mCatalogCategory,slot).pos;
        const float x = pos.x, y = pos.y;
        const bool rail = World().Unlocked(M::Railgun);
        const bool cold = !rail && World().Unlocked(M::CryoStation);
        const auto target = rail ? M::Railgun : cold ? M::CryoStation : M::Overdrive;
        g->FillRect(x,y,309,112,glm::vec4(219,227,184,255));
        Label(rail ? "点名集火" : cold ? "越线就冷冻" : "重敌来袭就加速",x+12,y+10,17,kCatalogGreen);
        DrawMachineImage(g,cold ? M::Proximity : M::HeavyProbe,x+20,y+36,.95f);
        DrawMachineImage(g,target,x+224,y+36,.95f);
        const auto wire = SignalWireColor(0,false);
        g->DrawLine(x+81,y+63,x+213,y+63,wire);
        g->DrawLine(x+206,y+57,x+213,y+63,wire);
        g->DrawLine(x+206,y+69,x+213,y+63,wire);
        Label("接 A",x+128,y+39,15,kCatalogInk);
        Label(rail ? "探头和重炮选同一路、同一兵种。" : "同一路，A 为真时请求启动。",x+12,y+86,14,kCatalogGreen);
    }
    if (slot <= 6 && mCatalogCategory == 3 && World().Unlocked(Workshop::Machine::FireWatch)) {
        const auto source = Workshop::Machine::FireWatch, target = Workshop::Machine::Feeder;
        g->FillRect(72,401,956,99,glm::vec4(219,227,184,255));
        DrawMachineImage(g,source,91,423,1.f);
        const auto wire = SignalWireColor(1,false);
        g->DrawLine(151,447,230,447,wire); g->DrawLine(223,440,230,447,wire); g->DrawLine(223,454,230,447,wire);
        Label("接 B",170,419,16,kCatalogInk);
        DrawMachineImage(g,target,241,423,1.f);
        Label("缺弹就调度",333,414,19,kCatalogGreen);
        Label("把装填口的方案 2 设为缺弹路线。先点「接 B 口」，再依次点火力检测器和装填口。",333,445,15);
        Label("双击检测器设定条件。灯亮表示真（条件成立），灯灭表示假（条件不成立）。",333,472,14,kCatalogGreen);
    }
    Label(detail.empty() ? Text("catalog.build_hint") : detail, 75, 532, 15,
        mCatalogNotice.empty() ? kCatalogInk : kCatalogRed);
    DrawTooltip(g);
}

void WorkshopScene::DrawQuickBuild(Graphics* g) {
    Label("常用 / 最近选择", 815, 185, 12, kCatalogGreen);
    for (size_t i = 0; i < mRecentMachines.size(); ++i) {
        const auto [x, y, w, h] = mQuickButtons[i]->GetDrawBounds();
        const float center = x + w / 2;
        const auto type = mRecentMachines[i];
        const bool unlocked = World().Unlocked(type), hover = mQuickButtons[i]->IsHovered();
        g->FillRect(x, y, w, h, hover ? glm::vec4(253, 242, 199, 255) : glm::vec4(216, 210, 164, 255));
        g->DrawRect(x, y, w, h, glm::vec4(139, 126, 77, 255));
        // 双格核电站在 DrawMachineImage 内已缩放一次，这里保留它的宽高比和单格机器的图标高度。
        if (!unlocked) DrawLockedItem(g, center, y + 3, 25);
        else if (type == Workshop::Machine::Reactor) DrawMachineImage(g, type, center - 30, y + 2, 1.f);
        else DrawMachineImage(g, type, center - 14, y + 2, .55f);
        const auto& info = Workshop::Describe(type);
        const std::string caption = unlocked ? info.name : std::to_string(info.unlockWave) + " 波解锁";
        int size = unlocked ? 13 : 12;
        auto width = g->MeasureTextWidth(caption, ResourceKeys::Fonts::FONT_FZCQ, size);
        while (width > w - 6 && size > 10)
            width = g->MeasureTextWidth(caption, ResourceKeys::Fonts::FONT_FZCQ, --size);
        Label(caption, center - width / 2.f, y + 36, size, unlocked ? kCatalogGreen : kCatalogInk);
    }
}

int WorkshopScene::BuildPreviewIndex() const {
    return !mFrontView && !mMapDragging && !mLeftPanning && !mUIManager.GetTopActiveMessageBox() && mTool == Tool::Build
        ? FactoryCellAt(WorkshopPointer()) : -1;
}
std::string WorkshopScene::BuildPreviewReason(int index) const {
    // 触屏选完机器后尚无指向格，也应在下一次轻点付款前看到将接续的余时。
    if (auto limit = World().BuildLimitReason(mBuildType); !limit.empty()) return limit;
    const float cooldown = World().RebuildCooldown(mBuildType);
    if (index < 0 && cooldown > 0) return std::format("点空地重建 · 接续冷却 {:.1f} 秒",cooldown);
    if (index < 0) return "点空地放置机器";
    if (World().State() == Workshop::Phase::Dead) return "基地失守，暂时不能施工";
    if (World().FootprintOwner(index) != index || World().Cells()[index].type != Workshop::Machine::Empty) return "此格已有机器 · 点选可配置";
    if (!World().Unlocked(mBuildType)) return "该机器尚未解锁";
    if (World().Energy() < World().BuildCost(mBuildType)) return "阳光不足，放置不会扣费";
    if (cooldown > 0) return std::format("可重建 · 接续冷却 {:.1f} 秒",cooldown);
    if (mBuildType == Workshop::Machine::Reactor && !World().CanBuild(index, mBuildType, mDirection)) return "核电站需要横向相邻两格空地";
    if (Workshop::IsPowerFacility(mBuildType)) return "建成后用电缆接总站";
    if (Workshop::RatedPower(mBuildType) > 0) return std::format("接普通支路 · 额定 {:.0f} kW · 全厂预估产速 {:.0f}%",
        Workshop::RatedPower(mBuildType), World().PowerAfterBuild(mBuildType).speed * 100);
    return "可放置 · 点击后扣费";
}
