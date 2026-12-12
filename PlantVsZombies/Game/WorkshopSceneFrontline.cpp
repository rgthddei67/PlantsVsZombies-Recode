#include "WorkshopScene.h"
#include "Workshop/WorkshopText.h"
#include "Board/Board.h"
#include "Shovel.h"
#include "Plant/Plant.h"
#include "Plant/GameDataManager.h"
#include "Plant/PlantUpgradeRules.h"
#include "Workshop/WorkshopGuide.h"
#include "../GameApp.h"
#include <algorithm>
#include <format>

namespace {
constexpr int kPlantsPerPage = 10; // 每页五列两行，保留实机图卡尺寸
constexpr int kFrontNoticeRight = 856; // 底栏操作提示与核电告警共用的右边界，右侧留给波次预告，逻辑像素
const glm::vec4 kFrontInk{57, 48, 32, 255}; // 前线说明文字
const glm::vec4 kFrontGreen{52, 102, 49, 255}; // 可种植和选中卡片
const glm::vec4 kFrontRed{172, 47, 38, 255}; // 铲除与不可种植提示
void FrontText(const std::string& text, float x, float y, int size = 15, glm::vec4 color = kFrontInk) {
    GameAPP::GetInstance().DrawText(text, Vector(x, y), color, ResourceKeys::Fonts::FONT_FZCQ, size);
}
Vector PlantCardPosition(size_t index) { return Vector(72 + (index % 5) * 194.0f, 145 + (index / 5) * 190.0f); }
}

std::string WorkshopScene::PlantPictureKey(PlantType type) {
    // 弹簧倭瓜在工坊沿用普通倭瓜的实体 ID，但使用自己的图册与图解插画。
    if (type == PlantType::PLANT_SQUASH) return "IMAGE_SPRINGSQUASH";
    return GameDataManager::GetInstance().GetPlantTextureKey(type);
}

void WorkshopScene::DrawPlantPicture(Graphics* g, PlantType type, float x, float y, float w, float h) {
    const auto* texture = ResourceManager::GetInstance().GetTexture(PlantPictureKey(type), false);
    if (!texture || texture->width <= 0 || texture->height <= 0) return;
    const float scale = std::min(w / texture->width, h / texture->height);
    const float width = texture->width * scale, height = texture->height * scale;
    g->DrawTexture(texture, x + (w - width) / 2, y + (h - height) / 2, width, height);
}

void WorkshopScene::CreateFrontControls() {
    const auto first = mUIManager.GetButtonCount();
    mPlantCatalogButton = MakeButton("　植物 [B]", 216, 48, 140, [this] { OpenPlantCatalog(); }, 31, 16);
    mFrontRemoveButton = MakeButton("　铲除", 364, 48, 90, [this] {
        const bool removing = mFrontTool == FrontTool::Remove; CancelTool();
        if (!removing) mFrontTool = FrontTool::Remove;
    }, 31, 14);
    mRetrofitButton = MakeButton("植物改装", 615, 48, 125, [this] { OpenDesk(Desk::Retrofit); }, 31, 15);
    mFrontUpgradeButton = MakeButton("选中植物升级", 462, 48, 145, [this] { SubmitAction("upgrade"); }, 31, 14);
    mAbilityButton = MakeButton("　修复", 615, 48, 115, [this] { SubmitAction("plant_ability"); }, 31, 14);
    mAutomaticButton = MakeButton("　自动：关", 738, 48, 125, [this] { SubmitAction("plant_auto"); }, 31, 13);
    for (int row = 0; row < Workshop::Rows; ++row)
        MakeButton("弹仓 / 配额", 22, 158 + row * 100.0f, 178, [this, row] { OpenAmmoQuotas(row); }, 28, 14);
    for (size_t i = first; i < mUIManager.GetButtonCount(); ++i) mFrontControls.push_back(mUIManager.GetButton(i));
}

Plant* WorkshopScene::SelectedFrontPlant() const {
    auto* plant = mBoard->mEntityRegistry.GetPlant(mSelectedShooter);
    return plant && plant->IsActive() && plant->mPlantHealth > 0 && Workshop::FindPlant(plant->mPlantType) ? plant : nullptr;
}
int WorkshopScene::FrontCellAt(Vector point) const {
    if (point.y < 88 || point.y >= 575) return -1;
    for (int row = 0; row < Workshop::Rows; ++row) for (int col = 0; col < mBoard->mColumns; ++col) {
        const auto center = mBoard->GetCellCenterPosition(row, col);
        if (std::abs(point.x - center.x) < 40 && std::abs(point.y - center.y) < 50) return row * mBoard->mColumns + col;
    }
    return -1;
}
Plant* WorkshopScene::FrontPlantAt(Vector point) const {
    const int cell = FrontCellAt(point);
    return cell >= 0 ? Shovel::TargetAt(*mBoard, cell / mBoard->mColumns, cell % mBoard->mColumns, point) : nullptr;
}
void WorkshopScene::SelectFrontPlant(PlantType type) {
    const auto* definition = Workshop::FindPlant(type);
    if (!definition || !Workshop::PlantUnlocked(World(), *definition)) return;
    CancelTool(); mFrontTool = FrontTool::Plant; mFrontBuildType = type;
    mNotice = std::string("选择格子种植") + definition->name + "。";
}

void WorkshopScene::ClearFrontPreview() {
    if (mHeldPlantPreview) { mHeldPlantPreview->Die(); mHeldPlantPreview = nullptr; }
    if (mCellPlantPreview) { mCellPlantPreview->Die(); mCellPlantPreview = nullptr; }
    mPlantPreviewCell = -1;
}

void WorkshopScene::UpdateFrontPreview(Graphics* g) {
    if (!mFrontView || mLoadFailed || mFrontTool != FrontTool::Plant || mLeftPanning
        || mUIManager.GetTopActiveMessageBox()) { ClearFrontPreview(); return; }
    const auto mouse = WorkshopPointer();
    // 工具栏和底部说明不遮一株手持植物；移回草坪时仍保留所选工具。
    if (mouse.x < 207 || mouse.x >= SCENE_WIDTH || mouse.y < 88 || mouse.y >= 575) {
        ClearFrontPreview(); return;
    }
    if (!mHeldPlantPreview) mHeldPlantPreview = mBoard->CreatePlantingPreview(mFrontBuildType);
    if (mHeldPlantPreview) mHeldPlantPreview->SetPosition(g->LogicalToWorld(mouse.x, mouse.y));
    int cell = FrontCellAt(mouse);
    if (cell >= 0 && !mBoard->WorkshopPlantPlacementReason(mFrontBuildType,
        cell / mBoard->mColumns, cell % mBoard->mColumns).empty()) cell = -1;
    if (cell != mPlantPreviewCell) {
        if (mCellPlantPreview) { mCellPlantPreview->Die(); mCellPlantPreview = nullptr; }
        mPlantPreviewCell = cell;
        if (cell >= 0) mCellPlantPreview = mBoard->CreatePlantingPreview(mFrontBuildType,
            cell / mBoard->mColumns, cell % mBoard->mColumns);
    }
}

/** 前线也在松手后提交点击，拖过多个格子不会误种或误铲。 */
void WorkshopScene::UpdateFrontInput() {
    auto& input = GameAPP::GetInstance().GetInputHandler();
    const auto point = input.GetMousePosition();
    if (input.IsMouseButtonPressed(SDL_BUTTON_LEFT) && FrontCellAt(point) >= 0) {
        BeginGridPress(point);
    }
    if (!mLeftPending) return;
    MoveGridPress(point, 8);
    if (input.IsMouseButtonReleased(SDL_BUTTON_LEFT)) EndGridPress(point);
    else if (!input.IsMouseButtonDown(SDL_BUTTON_LEFT)) CancelMapGesture();
}

void WorkshopScene::HandleFrontClick(int cell, Vector point) {
    const int row = cell / mBoard->mColumns, col = cell % mBoard->mColumns;
    if (mFrontTool == FrontTool::Bind) {
        const auto* chosen = FrontPlantAt(point);
        const int machine = mBindingMachine;
        if (!mBoard->BindWorkshopPlant(machine,row,col,chosen && chosen->mPlantType == PlantType::PLANT_PUMPKINSHELL)) {
            ShowError("补种机需要一株在场植物，控制器需要一株电控改装植物。请点左侧六列。"); return;
        }
        SaveBase(); SetFrontView(false); mSelected = machine; OpenMachineConfig(machine); return;
    }
    if (mFrontTool == FrontTool::Plant) {
        const auto* definition = Workshop::FindPlant(mFrontBuildType);
        if (SubmitAction("plant", row, definition->key, col)) Act("select_shooter", row, definition->key, col);
    } else if (mFrontTool == FrontTool::Remove) {
        const auto* plant = FrontPlantAt(point);
        const auto* info = plant ? Workshop::FindPlant(plant->mPlantType) : nullptr;
        if (info && SubmitAction("remove_plant", row, info->key, col)) {
            if (!ContinuousTool()) CancelTool();
            mNotice = "植物已铲除，不返还阳光。";
        }
    } else if (auto* plant = FrontPlantAt(point)) mSelectedShooter = plant->mPlantID;
    else mSelectedShooter = -1;
    UpdateUpgradeControls();
}

void WorkshopScene::OpenPlantCatalog() {
    if (!mFrontView || mLoadFailed || mUIManager.GetTopActiveMessageBox()) return;
    CancelMapGesture(); mPlantCatalogNotice.clear(); mTooltipLines.clear();
    auto builder = GameMessageBox::Builder(Vector(550, 300)).Panel(1012, 552);
    builder.Button("返回", Vector(973, 47), Vector(64, 34), 16, [this] { ClosePlantCatalog(); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    builder.Button("图解指南", Vector(810, 47), Vector(140, 34), 16, [this] { OpenGuide(); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    for (size_t i = 0; i < Workshop::Plants.size(); ++i) {
        const auto type = Workshop::Plants[i].type;
        builder.Button("", PlantCardPosition(i), Vector(184, 143), 12, [this, type] {
            const auto& info = *Workshop::FindPlant(type);
            if (!Workshop::PlantUnlocked(World(), info)) { mPlantCatalogNotice = World().CompletedWaves() < info.unlockWave ? "守住第 " + std::to_string(info.unlockWave) + " 波后开放" : "需要在戴夫委托中获得本基地蓝图"; return; }
            SelectFrontPlant(type); ClosePlantCatalog(false);
        }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    }
    for (size_t i = 0; i < Workshop::Plants.size(); ++i) {
        const auto pos = PlantCardPosition(i);
        builder.Button("图解", pos + Vector(123, 145), Vector(51, 25), 13,
            [this, i] { OpenGuide(Workshop::PlantGuideBase + static_cast<int>(i)); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    }
    builder.Button("上一页", Vector(620, 47), Vector(80, 34), 14, [this] { --mPlantCatalogPage; RefreshPlantCatalog(); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    builder.Button("下一页", Vector(712, 47), Vector(80, 34), 14, [this] { ++mPlantCatalogPage; RefreshPlantCatalog(); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    mPlantCatalog = builder.Show(); mPlantButtons.clear(); mPlantGuideButtons.clear();
    mPlantCatalog->GetButton(1)->SetTextColor(glm::vec4(255, 228, 142, 255));
    mPlantCatalog->GetButton(1)->SetHoverTextColor(glm::vec4(255, 250, 201, 255));
    for (size_t i = 0; i < Workshop::Plants.size(); ++i) {
        auto button = mPlantCatalog->GetButton(i + 2); button->SetSkipDraw(true); mPlantButtons.push_back(button);
        auto guide = mPlantCatalog->GetButton(i + 2 + Workshop::Plants.size());
        guide->SetTextColor(glm::vec4(255, 228, 142, 255)); guide->SetHoverTextColor(glm::vec4(255, 250, 201, 255));
        guide->SetEnabled(Workshop::PlantUnlocked(World(), Workshop::Plants[i])); mPlantGuideButtons.push_back(guide);
    }
    mPlantCatalog->SetCustomDraw([this](Graphics* g) { DrawPlantCatalog(g); });
    RefreshPlantCatalog();
}

void WorkshopScene::RefreshPlantCatalog() {
    if (!mPlantCatalog) return;
    const int pages = (static_cast<int>(Workshop::Plants.size()) + kPlantsPerPage - 1) / kPlantsPerPage;
    mPlantCatalogPage = std::clamp(mPlantCatalogPage, 0, pages - 1);
    mPlantCatalogNotice.clear(); mTooltipLines.clear(); mHoverKey = -1;
    for (size_t i = 0; i < mPlantButtons.size(); ++i) {
        const bool visible = static_cast<int>(i) / kPlantsPerPage == mPlantCatalogPage;
        const auto pos = visible ? PlantCardPosition(i % kPlantsPerPage) : Vector(-2000, -2000);
        auto& button = mPlantButtons[i]; auto& guide = mPlantGuideButtons[i];
        button->ForceResetHoverState(); button->ResetFrameState(); button->SetEnabled(visible); button->SetPosition(pos);
        guide->ForceResetHoverState(); guide->ResetFrameState();
        guide->SetEnabled(visible && Workshop::PlantUnlocked(World(), Workshop::Plants[i]));
        guide->SetPosition(pos + Vector(123, 145));
    }
    mPlantCatalog->GetButton(2 + 2 * Workshop::Plants.size())->SetEnabled(mPlantCatalogPage > 0);
    mPlantCatalog->GetButton(3 + 2 * Workshop::Plants.size())->SetEnabled(mPlantCatalogPage + 1 < pages);
}
void WorkshopScene::ClosePlantCatalog(bool cancel) {
    if (cancel) CancelTool();
    if (mPlantCatalog) mPlantCatalog->Close();
    mPlantCatalog.reset(); mPlantButtons.clear(); mPlantGuideButtons.clear(); mTooltipLines.clear(); mHoverKey = -1;
}
void WorkshopScene::DrawPlantCatalog(Graphics* g) {
    g->FillRect(44, 24, 1012, 552, glm::vec4(232, 220, 168, 255));
    g->DrawRect(44, 24, 1012, 552, kFrontGreen);
    FrontText("前线植物图册", 72, 49, 28, kFrontGreen);
    FrontText(Workshop::Text("frontline.planting"), 72, 101, 17);
    mPlantCatalog->GetButton(0)->Draw(g);
    mPlantCatalog->GetButton(1)->Draw(g);
    for (size_t i : {2 + 2 * Workshop::Plants.size(), 3 + 2 * Workshop::Plants.size()})
        if (mPlantCatalog->GetButton(i)->IsEnabled()) mPlantCatalog->GetButton(i)->Draw(g);
    FrontText(std::format("第 {} / {} 页", mPlantCatalogPage + 1, (Workshop::Plants.size() + kPlantsPerPage - 1) / kPlantsPerPage), 455, 57, 16);
    for (size_t i = 0; i < Workshop::Plants.size(); ++i) {
        if (static_cast<int>(i) / kPlantsPerPage != mPlantCatalogPage) continue;
        const auto& info = Workshop::Plants[i]; const auto pos = PlantCardPosition(i % kPlantsPerPage);
        const bool unlocked = Workshop::PlantUnlocked(World(), info), hover = mPlantButtons[i]->IsHovered();
        g->FillRect(pos.x, pos.y, 184, 176, hover ? glm::vec4(252, 239, 190, 255) : glm::vec4(216, 211, 168, 255));
        g->DrawRect(pos.x, pos.y, 184, 176, hover ? kFrontGreen : glm::vec4(145, 127, 78, 255));
        if (!unlocked) {
            DrawLockedItem(g, pos.x + 92, pos.y + 25, 60);
            FrontText("尚未解锁", pos.x + 56, pos.y + 101, 17);
            FrontText(World().CompletedWaves() < info.unlockWave ? "守住第 " + std::to_string(info.unlockWave) + " 波后开放" : "通过委托获得蓝图", pos.x + 16, pos.y + 140, 13);
            continue;
        }
        FrontText(info.name, pos.x + 12, pos.y + 10, 17, unlocked ? kFrontGreen : kFrontInk);
        const int cost = Workshop::PlantCost(World(), info);
        const auto* base = Workshop::FindPlant(mBoard->UpgradeBasePlantType(info.type));
        const bool variablePrice = base && base->cost < info.cost;
        const std::string price = cost == 0 ? (variablePrice ? "免改造费" : "免费") : std::to_string(cost) + (variablePrice ? "起" : "");
        FrontText(price, pos.x + 174 - g->MeasureTextWidth(price, ResourceKeys::Fonts::FONT_FZCQ, 12),
            pos.y + 14, 12, World().Energy() >= cost ? kFrontInk : kFrontRed);
        DrawPlantPicture(g, info.type, pos.x + 32, pos.y + 38, 120, 78);
        FrontText(info.Role(), pos.x + 9, pos.y + 120, 10);
        const float remaining = World().PlantCooldown(info.key);
        if (remaining > 0) {
            g->FillRect(pos.x + 8, pos.y + 111, 168 * std::clamp(remaining / GameDataManager::GetInstance().GetPlantCooldown(info.type), 0.0f, 1.0f), 5, kFrontRed);
            FrontText(std::format("补种还需 {:.1f} 秒", remaining), pos.x + 10, pos.y + 151, 12, kFrontRed);
        } else FrontText(World().State() == Workshop::Phase::Planning ? "准备期可种植" : "点击种植", pos.x + 10, pos.y + 151, 12, kFrontGreen);
        mPlantGuideButtons[i]->Draw(g);
    }
    FrontText(mPlantCatalogNotice.empty() ? Workshop::Text("frontline.replant") : mPlantCatalogNotice, 72, 541, 15);
}

/** row=-1 为五路批量编辑；每路从自己的配额出发增减，保留各自差异与已有库存。 */
void WorkshopScene::OpenAmmoQuotas(int row) {
    if (row < -1 || row >= Workshop::Rows || mUIManager.GetTopActiveMessageBox()) return;
    CancelMapGesture();
    auto builder = GameMessageBox::Builder(Vector(550, 300)).Panel(700, 450);
    builder.Button("返回", Vector(795, 95), Vector(76, 30), 15, [] {});
    for (int a = 0; a < Workshop::AmmoCount; ++a) for (int sign : {-1, 1}) {
        builder.Button(sign < 0 ? "－5" : "＋5", Vector(sign < 0 ? 675 : 770, 160 + a * 52.0f), Vector(80, 34), 16,
            [this, row, a, sign] {
                const auto item = static_cast<Workshop::Ammo>(a);
                for (int r = 0; r < Workshop::Rows; ++r) if (row < 0 || row == r)
                    World().SetAmmoQuota(r, item, std::clamp(World().Lanes()[r].Quota(item) + sign * 5, 0, Workshop::MagazineCapacity));
                SaveBase();
            }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    }
    if (row >= 0) builder.Button("调整全部路线", Vector(610, 95), Vector(175, 30), 14, [this] {
        mQuotaDialog->Close(); OpenAmmoQuotas(-1);
    }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    if (row >= 0) builder.Button("退回仓库", Vector(460, 95), Vector(135, 30), 14, [this,row] {
        mQuotaDialog->Close(); mReturnRow = row; OpenDesk(Desk::ReturnAmmo);
    }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false);
    mQuotaDialog = builder.Show(); mDismissibleDialog = mQuotaDialog;
    for (size_t i=0; auto button = mQuotaDialog->GetButton(i); ++i) {
        button->SetTextColor(glm::vec4(255,229,144,255));
        button->SetHoverTextColor(glm::vec4(255,250,211,255));
    }
    mQuotaDialog->SetCustomDraw([this, row](Graphics* g) { DrawAmmoQuotas(g, row); });
}
void WorkshopScene::DrawAmmoQuotas(Graphics* g, int row) {
    const bool all = row < 0;
    g->FillRect(200, 75, 700, 450, glm::vec4(232, 220, 168, 255)); g->DrawRect(200, 75, 700, 450, kFrontGreen);
    FrontText(all ? "全部路线 · 弹仓配额" : "第 " + std::to_string(row + 1) + " 路弹仓", 230, 97, 24, kFrontGreen);
    int stock = 0;
    for (int r = 0; r < Workshop::Rows; ++r) if (all || row == r) stock += World().Lanes()[r].TotalStock();
    FrontText(std::format("总库存 {}/{} · {}", stock, all ? 400 : 80, all ? "每路分别增减5，单路上限80" : "所有弹种配额合计80"), 230, 137, 15);
    std::array<bool, Workshop::AmmoCount> used{};
    for (int id : mBoard->mEntityRegistry.GetAllPlantIDs()) {
        const auto* plant = mBoard->mEntityRegistry.GetPlant(id);
        if (!plant || !plant->IsActive() || plant->mPlantHealth <= 0 || (!all && plant->mRow != row)) continue;
        if (const auto* info = Workshop::FindPlant(plant->mPlantType); info && info->ammo != Workshop::Ammo::Count) used[static_cast<int>(info->ammo)] = true;
        if (plant->mPlantType == PlantType::PLANT_ICESTORAGENUT) used[static_cast<int>(Workshop::Ammo::RepairKit)] = true;
    }
    mQuotaDialog->GetButton(0)->Draw(g);
    if (!all) {
        mQuotaDialog->GetButton(1 + Workshop::AmmoCount * 2)->Draw(g);
        mQuotaDialog->GetButton(2 + Workshop::AmmoCount * 2)->Draw(g);
    }
    for (int a = 0; a < Workshop::AmmoCount; ++a) {
        if (!World().ItemUnlocked(a)) {
            mQuotaDialog->GetButton(1 + a * 2)->SetEnabled(false); mQuotaDialog->GetButton(2 + a * 2)->SetEnabled(false); continue;
        }
        const auto item = static_cast<Workshop::Ammo>(a); const float y = 164 + a * 52.0f;
        int minimum = Workshop::MagazineCapacity, maximum = 0, count = 0;
        for (int r = 0; r < Workshop::Rows; ++r) if (all || row == r) {
            const auto& lane = World().Lanes()[r];
            minimum = std::min(minimum, lane.Quota(item)); maximum = std::max(maximum, lane.Quota(item)); count += lane.Inventory(item);
        }
        DrawItemIcon(g, item, 230, y, 28);
        FrontText(Workshop::AmmoName(a), 275, y + 4, 17);
        FrontText(std::format("库存 {} / 配额 {}", count, minimum == maximum ? std::to_string(minimum) : std::format("{}～{}（不同）", minimum, maximum)), 402, y + 4, 15);
        FrontText(used[a] ? (all ? "前线有植物使用此弹种" : "本路有植物使用此弹种") : (all ? "前线暂无植物使用此弹种" : "本路暂无植物使用此弹种"), 275, y + 27, 12, used[a] ? kFrontGreen : kFrontInk);
        for (int sign = 0; sign < 2; ++sign) {
            auto button = mQuotaDialog->GetButton(1 + a * 2 + sign);
            const bool enabled = World().State() != Workshop::Phase::Dead && (sign ? minimum < Workshop::MagazineCapacity : maximum > 0);
            button->SetEnabled(enabled);
            if (enabled) button->Draw(g);
        }
    }
    FrontText(all ? Workshop::Text("frontline.quota.all") : Workshop::Text("frontline.quota.one"), 230, 490, 13);
    FrontText(Workshop::Text("frontline.quota.capacity"), 230, 509, 12);
}

void WorkshopScene::DrawFrontOverlay(Graphics* g) {
    if (!mFrontView || mLoadFailed) return;
    DrawFieldIndicators(g);
    if (mTouchActionButton->IsEnabled()) mTouchActionButton->Draw(g);
    if (mUIManager.GetTopActiveMessageBox()) {
        DrawReactorAlert(g, kFrontNoticeRight);
        return;
    }
    const auto mouse = WorkshopPointer();
    const int cell = FrontCellAt(mouse);
    const auto* selected = SelectedFrontPlant();
    if (mFrontTool == FrontTool::Remove) {
        for (int row = 0; row < Workshop::Rows; ++row) for (int col = 0; col < mBoard->mColumns; ++col) {
            const auto center = mBoard->GetCellCenterPosition(row, col);
            g->DrawRect(center.x - 40, center.y - 50, 80, 100, glm::vec4(240, 232, 152, 110));
        }
    }
    if (selected && mFrontTool != FrontTool::Plant) {
        const auto center = mBoard->GetCellCenterPosition(selected->mRow, selected->mColumn);
        g->DrawRect(center.x - 39, center.y - 49, 78, 98, glm::vec4(255, 227, 113, 255));
    }
    if (cell >= 0 && !mLeftPanning && mFrontTool != FrontTool::Plant) {
        const int row = cell / mBoard->mColumns, col = cell % mBoard->mColumns;
        const auto center = mBoard->GetCellCenterPosition(row, col);
        const auto* plant = FrontPlantAt(mouse);
        const bool remove = mFrontTool == FrontTool::Remove;
        const auto color = remove ? kFrontRed : kFrontGreen;
        g->DrawRect(center.x - 38, center.y - 48, 76, 96, color);
        if (remove && plant) {
            g->DrawLine(center.x - 30, center.y - 35, center.x + 30, center.y + 35, kFrontRed);
            g->DrawLine(center.x - 30, center.y + 35, center.x + 30, center.y - 35, kFrontRed);
        }
        if (remove) {
            const float x = std::clamp(mouse.x + 16, 210.0f, 780.0f), y = std::clamp(mouse.y + 25, 90.0f, 540.0f);
            const auto* info = plant ? Workshop::FindPlant(plant->mPlantType) : nullptr;
            g->FillRect(x, y, 305, 31, color);
            FrontText(std::format("铲除{} · 不返还阳光", info ? info->name : "植物"), x + 9, y + 7, 15, glm::vec4(255, 247, 217, 255));
        }
    }
    const char* cancel = TouchControls() ? " · 点取消收起" : " · Esc / 右键取消";
    std::string status = mFrontTool == FrontTool::Remove ? (TouchControls() ? "点植物铲除 · 再点铲除收起" : "铲除中 · 点一株后退出，Shift 连铲 · Esc / 右键取消")
        : mFrontTool == FrontTool::Plant ? std::string("种植中：") + Workshop::FindPlant(mFrontBuildType)->name + " · 选格放置" + cancel
        : "打开植物图册 · 点植物查看升级与能力 · 左侧按钮配置本路弹药";
    if (mFrontTool != FrontTool::Plant && cell >= 0 && mBoard->GetPumpkinAt(cell / mBoard->mColumns, cell % mBoard->mColumns)
        && mBoard->GetNormalPlantAt(cell / mBoard->mColumns, cell % mBoard->mColumns)) {
        status = mFrontTool == FrontTool::Remove ? "铲除中 · 点中心铲内层，点外圈铲南瓜头" + std::string(cancel)
            : "点中心选中内层植物，点外圈查看南瓜头";
    }
    if (mFrontTool == FrontTool::Plant) {
        const auto& info = *Workshop::FindPlant(mFrontBuildType);
        const bool upgrade = IsUpgradePlantType(mFrontBuildType);
        const bool quoting = IsUpgradeQuoteHold(SDL_GetTicks());
        const bool showTarget = cell >= 0 && (!upgrade || !TouchControls() || quoting);
        const char* hint = quoting ? " · 松手收起报价" : cancel;
        int total = 0;
        const auto reason = showTarget ? mBoard->WorkshopPlantPlacementReason(
            mFrontBuildType, cell / mBoard->mColumns, cell % mBoard->mColumns, &total) : std::string{};
        if (!reason.empty()) status = reason + hint;
        else if (upgrade) {
            const int cost = Workshop::PlantCost(World(), info);
            if (!showTarget) status = std::string(info.name) + (TouchControls() ? " · 轻点改造，长按原株查看总价" : " · 指向原株查看改造总价") + cancel;
            else if (total == cost) status = std::format("{} · 共 {} 阳光 · 保留等级，无需补差", info.name, total) + hint;
            else status = std::format("{} · 共 {} 阳光（改造 {} + 等级补差 {}）", info.name, total, cost, total - cost) + hint;
        }
    }
    if (mFrontTool == FrontTool::Bind) status = "指定前线目标 · 点中心选内层，点外圈选南瓜头 · 点工厂取消";
    if (mFrontTool == FrontTool::Inspect && World().ChallengeRules().mechanisms > 0)
        status = std::string("本波委托：") + World().ChallengeRules().name + " · 全部效果见戴夫委托详情";
    g->FillRect(216, 575, 872, 25, mFrontTool == FrontTool::Remove ? kFrontRed : glm::vec4(232, 220, 168, 245));
    const int noticeRight = DrawReactorAlert(g, kFrontNoticeRight);
    g->PushClipRect(216, 575, noticeRight - 216, 25);
    FrontText(status, 225, 580, 13, mFrontTool == FrontTool::Remove ? glm::vec4(255, 247, 217, 255) : kFrontInk);
    g->PopClipRect();
    if (const auto preview = World().NextThreatPreview(); preview.wave)
        FrontText("第" + std::to_string(preview.wave) + "波：" + preview.names, 864, 581, 12, kFrontRed);
}

/** 物料在机器、弹仓与预览中使用同一原版资源身份。 */
void WorkshopScene::DrawItemIcon(Graphics* g, Workshop::Ammo item, float x, float y, float size) {
    if (item == Workshop::Ammo::RepairKit) {
        g->FillRect(x + size*.06f, y + size*.22f, size*.88f, size*.66f, glm::vec4(81, 71, 49, 255));
        g->FillRect(x, y + size*.18f, size*.86f, size*.64f, glm::vec4(238, 225, 176, 255));
        g->DrawRect(x, y + size*.18f, size*.86f, size*.64f, glm::vec4(128, 104, 63, 255));
        g->DrawRect(x + size*.26f, y, size*.34f, size*.18f, glm::vec4(83, 79, 49, 255));
        g->FillRect(x + size*.35f, y + size*.29f, size*.16f, size*.42f, kFrontRed);
        g->FillRect(x + size*.22f, y + size*.42f, size*.42f, size*.16f, kFrontRed); return;
    }
    constexpr std::array<const char*, Workshop::ItemCount> keys{
        "IMAGE_PROJECTILEPEA", "IMAGE_PROJECTILESNOWPEA", "IMAGE_PUFFSHROOM_PUFF1",
        "IMAGE_REANIM_MELONPULT_MELON", "IMAGE_REANIM_WINTERMELON_PROJECTILE", "", "IMAGE_ZOMBIE_HEAD_GROSSOUT"};
    const auto* texture = ResourceManager::GetInstance().GetTexture(keys.at(static_cast<int>(item)), false);
    if (texture) g->DrawTexture(texture, x, y, size, size);
}
