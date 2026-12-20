#include "WorkshopScene.h"
#include "Workshop/WorkshopText.h"
#include "AudioSystem.h"
#include "SceneManager.h"
#include "AutoTest/TestDriver.h"
#include "../GameApp.h"
#include "../DeltaTime.h"
#include "../FileManager.h"
#include "../Utf8.h"
#include "../GameInfoSaver.h"
#include "Board/Board.h"
#include "Plant/Plant.h"
#include "Plant/Shooter.h"
#include "Plant/EliteScaredyShroom.h"
#include "Plant/IceStorageNut.h"
#include "Plant/MelonPult.h"
#include "Plant/PumpkinShell.h"
#include "Plant/Squash.h"
#include "Zombie/PressureGuardZombie.h"
#include "Zombie/WorkshopZombies.h"
#include "Zombie/Zombie.h"
#include "Bullet/Bullet.h"
#include "../Reanimation/Animator.h"
#include "../UI/GameMessageBox.h"
#include "../Logger.h"
#include "Plant/GameDataManager.h"
#include "Workshop/WorkshopGuide.h"
#include "GameRandom.h"
#include <algorithm>
#include <cmath>
#include <format>

namespace {
#if defined(__ANDROID__)
constexpr Uint32 kWorkshopToolbarCommand = 0x8000; // 与 GameActivity 共用的 SDL 用户命令，参数 1 进入工坊、0 离开
#endif
constexpr float kMinZoom = .26f, kMaxZoom = 2.0f; // 工厂最小倍率须容纳东扩后的完整厂区
constexpr float kFrontY = 88, kFrontRowHeight = 100; // 沿用平地草坪的五行边界，逻辑像素
constexpr float kAutosaveSeconds = 5; // 活跃游玩时自动保存间隔，单位：秒
constexpr Uint64 kBreachNoticeMs = 4500; // 非致命入侵提示的实际显示时长，毫秒
constexpr float kSpeedStep = 0.5f; // 倍速滑条每档增加的运行倍率；1～6 档对应 0.5～3 倍
const glm::vec4 kInk{48, 43, 30, 255}; // 工坊正文颜色
const glm::vec4 kGold{255, 223, 130, 255}; // 选中、等级与提示边框颜色
const glm::vec4 kGreen{66, 107, 51, 255}; // 工坊标题颜色

/** 高波时身体容易被同路尸群遮住；侧栏显示实际装备和动作，不自建倒计时。 */
std::string EliteStatus(const Zombie& zombie) {
    const auto* elite = Workshop::FindElite(zombie.mZombieType);
    if (!elite) return {};
    const float warning = zombie.GetInterruptibleSpecialActionRemaining();
    if (const auto* marshal = dynamic_cast<const LegionMarshalZombie*>(&zombie)) {
        const auto formation = marshal->OrdersCompleted() < marshal->HeavyOrders() ? "重装令" : "轻装令";
        if (warning > 0) return std::format("铸帅 · {} {}人 {:.1f}s", formation, marshal->OrderSize(), warning);
        if (marshal->IsCommanding()) return std::format("铸帅 · {} {}/{}", formation, marshal->Dispatched(), marshal->OrderSize());
    }
    if (warning > 0) return std::format("{} · {} {:.1f}s", elite->name,
        zombie.mZombieType == ZombieType::ZOMBIE_LINE_CUTTER ? "即将截料" : "即将吹号", warning);
    const bool showHP = GameAPP::GetInstance().mShowZombieHP;
    if (zombie.StopsPiercingShots()) return showHP ? std::format("铆盾工 · 盾 {}", zombie.mShieldHealth) : "铆盾工 · 拦截中";
    if (const auto* truck = dynamic_cast<const ArmoredForkliftZombie*>(&zombie)) {
        if (truck->StallRemaining() > 0) return std::format("装甲叉车 · 熄火 {:.1f}s", truck->StallRemaining());
        if (truck->IsCharging()) return "装甲叉车 · 冲锋";
    }
    if (const auto* giant = dynamic_cast<const WallBreakerZombie*>(&zombie); giant && giant->WindingUp())
        return zombie.mZombieType == ZombieType::ZOMBIE_FURNACE_GIANT ? "熔炉巨尸 · 开炉易伤" : "破壁锤手 · 蓄力";
    return showHP ? std::format("{} · 生命 {}", elite->name, zombie.mBodyHealth) : elite->name;
}

/** 展示值直接读取模拟参数；升级预览和 tooltip 不维护第二套数值。 */
std::string MachineEffect(Workshop::Machine type, int level, int completedWaves) {
    using M = Workshop::Machine;
    if (const float period = Workshop::ProductionPeriod(type, level); period > 0) return std::format("{:.2g} 秒/份", period);
    if (type == M::Solar) return std::format("本波额定 {:g} 阳光/s", Workshop::SolarCollectorRate(level, completedWaves));
    if (type == M::Store) return std::to_string(Workshop::Capacity(type, level)) + " 颗容量";
    return {};
}
int FrontPlantCost(const Plant* plant) {
    const auto* info = plant ? Workshop::FindPlant(plant->mPlantType) : nullptr;
    return info ? info->cost : 0;
}

std::string UpgradeLabel(const Workshop::World& world, int baseCost, int level) {
    if (level >= Workshop::MaxUpgradeLevel) return "已满级";
    if (world.CompletedWaves() < Workshop::UpgradeWaves[level])
        return "第 " + std::to_string(Workshop::UpgradeWaves[level]) + " 波解锁";
    return std::string(world.CanBuyUpgrade(baseCost, level) ? "升级 " : "需阳光 ") + std::to_string(Workshop::UpgradeCost(baseCost, level));
}

void Text(const std::string& text, float x, float y, int size = 16, glm::vec4 color = kInk) {
    GameAPP::GetInstance().DrawText(text, Vector(x, y), color, ResourceKeys::Fonts::FONT_FZCQ, size);
}
void Sprite(Graphics* g, const char* key, float x, float y, float w, float h) {
    g->DrawTexture(ResourceManager::GetInstance().GetTexture(key, false), x, y, w, h);
}
/** 图鉴小图含透明留白；机器图标按实际非透明区取样，不再把留白一起缩成小点。 */
void PlantIcon(Graphics* g, bool sunflower, float x, float y, float w, float h) {
    const auto* texture = ResourceManager::GetInstance().GetTexture(sunflower ? "IMAGE_SUNFLOWER" : "IMAGE_PEASHOOTER", false);
    if (sunflower) g->DrawTextureRegion(texture, 27, 25, 65, 73, x, y, w, h);
    else g->DrawTextureRegion(texture, 28, 36, 63, 62, x, y, w, h);
}
void Arrow(Graphics* g, float x, float y, int direction, glm::vec4 color) {
    const float dx = direction == 0 ? 1.0f : direction == 2 ? -1.0f : 0;
    const float dy = direction == 1 ? 1.0f : direction == 3 ? -1.0f : 0;
    for (int offset = -1; offset <= 1; ++offset) {
        g->DrawLine(x - dx * 8 + dy * offset, y - dy * 8 + dx * offset, x + dx * 8 + dy * offset, y + dy * 8 + dx * offset, color);
        g->DrawLine(x + dx * 8, y + dy * 8, x + dx * 2 + dy * 5, y + dy * 2 - dx * 5, color);
        g->DrawLine(x + dx * 8, y + dy * 8, x + dx * 2 - dy * 5, y + dy * 2 + dx * 5, color);
    }
}
}

WorkshopScene::~WorkshopScene() = default;
Workshop::World& WorkshopScene::World() const { return mBoard->GetWorkshop(); }

/** 重建只清理当前场景的正式战斗实体，UI 由 UIManager 独立持有。 */
bool WorkshopScene::RebuildFrontline(const nlohmann::json& document) {
    if (mWireListDialog) mWireListDialog->Close();
    mWireListDialog.reset(); mTracedWire.reset();
    CloseDesk();
    CloseCommissions();
    ClosePractice();
    if (mReasonDialog) mReasonDialog->Close();
    mReasonDialog.reset();
    if (mSignalDemo) mSignalDemo->Close();
    mSignalDemo.reset();
    CloseMachineConfig();
    if (mGridDialog) mGridDialog->Close();
    mGridDialog.reset();
    mMaterialWarnings.fill({}); mMaterialNotice.clear(); mMaterialCheckAt = 0; mMaterialNoticeUntil = 0;
    CloseGuide(false);
    CloseCatalog(false);
    ClosePlantCatalog(false);
    if (mQuotaDialog) mQuotaDialog->Close();
    mQuotaDialog.reset();
    ClearFrontPreview();
    GameObjectManager::GetInstance().DestroyAllGameObjects();
    if (auto* particles = GetParticleSystem()) particles->ClearAll();
    mBoard.reset();
    mBoard = std::make_unique<Board>(nullptr, Background::GROUND_DAY, Workshop::Level);
    if (document.is_null()) {
        // 初次进场和场内重建共用新基地的默认倍速，波前重试沿用当前选择。
        DeltaTime::SetSelectedTimeScale(1.0f);
        if (mSpeedSlider) mSpeedSlider->SetValue(1.0f / kSpeedStep);
        mBoard->StartGame();
        World().SeedBase(static_cast<std::uint32_t>(GameRandom::Range(1, 2147483647)));
    }
    else if (!mBoard->RestoreWorkshopDocument(document, mLoadError)) {
        GameObjectManager::GetInstance().DestroyAllGameObjects();
        mLoadFailed = true; return false;
    }
    mLastBaseHealth = World().Health();
    mBreachNoticeUntil = 0;
    mLoadFailed = false;
    return true;
}
bool WorkshopScene::ShouldPauseWorld() const {
    return mPaused || mLoadFailed || (mDesk && mDesk->IsActive()) || World().State() == Workshop::Phase::Dead || mUIManager.HasActiveStandardDialog();
}

bool WorkshopScene::SimulatesWorld() const {
    // 按钮回调可能在本步打开确认框，此时全局时钟还保有开框前的倍速。
    return mBoard && !ShouldPauseWorld() && !DeltaTime::IsPaused() && World().State() == Workshop::Phase::Assault;
}

void WorkshopScene::UpdateAfterGameObjects() {
    if (!SimulatesWorld()) return;
    const auto before = World().ReactorAlarmCounts();
    mBoard->Update();
    const auto after = World().ReactorAlarmCounts();
    if (after[1] != before[1]) AudioSystem::PlaySound(ResourceKeys::Sounds::SOUND_EXPLOSION, .65f);
    else if (after[0] != before[0]) AudioSystem::PlaySound(ResourceKeys::Sounds::SOUND_CLICKFAILED, .8f);
}
void WorkshopScene::DrawGameObjects(Graphics* g) {
    mOrderSubmissions.fill(0);
    mFoundrySubmissions.fill(0);
    // 与 CardSlotManager 一样，在世界对象提交前使用本帧最终相机定位手持预览。
    UpdateFrontPreview(g);
    if (mFrontView && !mLoadFailed) {
        // 前线特效先于世界粒子绘制，仅覆盖本次调用，离开工坊后普通关卡仍需默认钩子绘制卡槽。
        GameObjectManager::GetInstance().DrawAll(g, [this, g] {
            mBoard->DrawPolarFinaleEffects(g);
            if (World().State() == Workshop::Phase::Assault) {
                // 从真实保护余时和重击锁定的格位绘制。冻结时蓄势标记随动画停住。
                using Effect = Graphics::FoundryEffect;
                const auto blend = g->GetBlendMode();
                g->SetBlendMode(BlendMode::Alpha);
                const auto draw = [&](Effect effect, Vector center, float width, float height, float t, float amount) {
                    if (g->DrawFoundryEffect(effect, center.x - width * .5f, center.y - height * .5f, width, height, t, amount))
                        ++mFoundrySubmissions[static_cast<int>(effect)];
                };
                for (int id : mBoard->mEntityRegistry.GetAllZombieIDs()) {
                    const auto* z = mBoard->mEntityRegistry.GetZombie(id);
                    if (!z || !z->IsActive() || z->IsDying() || z->IsMindControlled() || !Workshop::FindElite(z->mZombieType)) continue;
                    if (const auto* marshal = dynamic_cast<const LegionMarshalZombie*>(z))
                        marshal->DrawOrder(*g, mOrderSubmissions);
                    if (const float heat = z->GetControlImmunityTimeRemaining(ZombieControlEffect::SLOW); heat > 0)
                        draw(Effect::HotSteel, z->GetPosition() + Vector(8, 9), 117, 78, -heat, heat);
                    if (const auto* giant = dynamic_cast<const WallBreakerZombie*>(z); giant && giant->WindingUp()) {
                        const int row = giant->GetActionTargetRow(), column = giant->GetActionTargetColumn();
                        if (row < 0 || column < 0) continue;
                        const bool fire = z->mZombieType == ZombieType::ZOMBIE_FURNACE_GIANT;
                        const int cells = fire && column > 0 ? 2 : 1;
                        const float charge = giant->SmashChargeProgress();
                        const auto center = mBoard->GetCellCenterPosition(row, column) + Vector((1 - cells) * CELL_COLLIDER_SIZE_X * .5f, 29);
                        draw(fire ? Effect::FlameMark : Effect::HammerMark, center, cells * CELL_COLLIDER_SIZE_X, 45, charge * 2, charge);
                    }
                }
                g->SetBlendMode(blend);
            }
            if (auto* particles = GetParticleSystem()) particles->DrawBelow(LAYER_UI);
        });
    }
}

void WorkshopScene::ChooseBaseDifficulty() {
    auto dialog = GameMessageBox::Builder(Vector(550, 290)).Title("选择基地难度")
        .Message("简单 · 自由经营，可主动参加围攻\n普通 · 后期双路围攻\n困难 · 编队快攻、三路围攻与两段攻坚，戴夫委托奖励更高");
    for (const auto& [label, difficulty] : std::array{
        std::pair{"简单", Workshop::Difficulty::Easy}, std::pair{"普通", Workshop::Difficulty::Normal},
        std::pair{"困难", Workshop::Difficulty::Hard}}) {
        dialog.Button(label, Vector(), Vector(140, 46), 18, [this, difficulty] {
            World().SeedBase(static_cast<std::uint32_t>(GameRandom::Range(1, 2147483647)), difficulty);
            mChoosingDifficulty = false;
            SaveBase();
        });
    }
    dialog.Show();
}

void WorkshopScene::OnEnter() {
    Workshop::LoadText(FileManager::LoadFileAsString("./resources/info.txt"));
#if defined(__ANDROID__)
    SDL_AndroidSendMessage(kWorkshopToolbarCommand, 1);
#endif
    GameAPP::GetInstance().GetGraphics().SetCameraPosition(0, 0);
    // 工坊和普通关卡共用时钟，但倍速档位不同。新基地从 1 倍开始，已有基地由 ReloadBase 恢复。
    mTimeScaleBeforeWorkshop = DeltaTime::GetSelectedTimeScale();
    DeltaTime::SetPaused(false);
    RebuildFrontline(nullptr);
    // AutoTest 永远只读写本脚本目录；第一次进场覆盖旧测试副本，不读取真人基地。
    if (GameAPP::mAutoTestMode) {
        mSavePath = FileManager::CombinePath(TestDriver::GetInstance().OutDir(), "workshop.json");
        static std::string sessionPath;
        mFirstVisit = sessionPath != mSavePath;
        if (!mFirstVisit && FileManager::FileExists(mSavePath)) ReloadBase();
        sessionPath = mSavePath;
    } else {
        mSavePath = GameInfoSaver::GetWorkshopSavePath();
        mFirstVisit = !FileManager::FileExists(mSavePath);
        if (!mFirstVisit) ReloadBase();
    }
    mChoosingDifficulty = mFirstVisit && (!GameAPP::mAutoTestMode || TestDriver::GetInstance().WorkshopDifficultyDialog());
    auto& resources = ResourceManager::GetInstance();
    mResourcesReady = resources.HasReanimation(ResourceKeys::Reanimations::REANIM_CRAZY_DAVE)
        && resources.HasReanimation("NormalZombie") && resources.HasReanimation("PeaShooter") && resources.HasReanimation("SnowPeaShooter");
    for (const auto& threat : Workshop::Threats)
        mResourcesReady = resources.HasReanimation(GameDataManager::GetInstance().GetZombieAnimName(threat.type)) && mResourcesReady;
    for (const auto& elite : Workshop::Elites)
        mResourcesReady = resources.HasReanimation(GameDataManager::GetInstance().GetZombieAnimName(elite.type)) && mResourcesReady;
    for (const char* key : {"IMAGE_WS_RIVET_1", "IMAGE_WS_RIVET_2", "IMAGE_WS_RIVET_3",
        "IMAGE_WS_CUTTER", "IMAGE_WS_CUTTER_LIT", "IMAGE_WS_HAMMER",
        "IMAGE_WS_HORN", "IMAGE_WS_FORKS", "IMAGE_WS_HOOD_1", "IMAGE_WS_HOOD_2", "IMAGE_WS_HOOD_3",
        "IMAGE_WS_FLAME", "IMAGE_WS_FAN", "IMAGE_WS_STANDARD"})
        mResourcesReady = resources.GetTexture(key, false) && mResourcesReady;
    for (const char* armor : {"HARDHAT", "RIVET_CAP", "BEACON", "BEACON_LIT", "FURNACE", "FURNACE_OPEN", "CROWN", "CUIRASS"})
        for (const char* suffix : {"", "_2", "_3"})
            mResourcesReady = resources.GetTexture(std::format("IMAGE_WS_{}{}", armor, suffix), false) && mResourcesReady;
    for (const char* role : {"RIVET", "CUTTER", "FOREMAN", "MARSHAL"})
        for (const char* suffix : {"", "_RIGHT"})
            mResourcesReady = resources.GetTexture(std::format("PARTICLE_WORKSHOP{}HEADOFF{}", role, suffix), false) && mResourcesReady;
    // 身体动画注册成功并不代表独立枪头、投掷物和随耐久换图的装备可用。
    mResourcesReady = resources.HasReanimation("PressureShooterHead") && mResourcesReady;
    mResourcesReady = resources.HasReanimation(ResourceKeys::Reanimations::REANIM_FIREPEA)
        && resources.HasReanimation(ResourceKeys::Reanimations::REANIM_JALAPENO_FIRE) && mResourcesReady;
    for (const char* key : {"PARTICLE_WINDSTREAK","PARTICLE_EQUIPMENT_FLASH","PARTICLE_EXPLOSIONCLOUD","PARTICLE_BLASTMARK"})
        mResourcesReady = resources.GetTexture(key,false) && mResourcesReady;
    for (const char* key : {"IMAGE_PRESSURE_TANK", "IMAGE_REANIM_PRESSURE_BARREL", "IMAGE_PRESSURE_PROJECTILE",
        "IMAGE_SLUDGE_GEAR", "IMAGE_SLUDGE_PROJECTILE", "IMAGE_SLUDGE_SPLAT", "IMAGE_CRYSTALHORN_INTACT",
        "IMAGE_CRYSTALHORN_CRACKED", "IMAGE_REANIM_ZOMBIE_ELITEJACKBOX_BOX", "IMAGE_LOTUSPARASOL_INTACT",
        "IMAGE_LOTUSPARASOL_DAMAGED", "IMAGE_LOTUSPARASOL_BROKEN", "IMAGE_PRESSURE_GUARD_EQUIPMENT",
        "IMAGE_PRESSURE_GUARD_EQUIPMENT_DAMAGED1", "IMAGE_PRESSURE_GUARD_EQUIPMENT_DAMAGED2", "IMAGE_PRESSURE_GUARD_EQUIPMENT_SPENT",
        "IMAGE_FLOOD_MORTAR_PACK", "IMAGE_FLOOD_MORTAR_SHELL", "IMAGE_ZOMBIE_SNOWBURROW_OUTERARM_UPPER2",
        "IMAGE_BUNGEETARGET", "IMAGE_BUNGEECORD", "IMAGE_ZOMBIE_AURORA_DEVICE", "IMAGE_ZOMBIE_AURORA_PRISM",
        "IMAGE_FASTZOMBIE_BUCKET1", "IMAGE_FASTZOMBIE_BUCKET2", "IMAGE_FASTZOMBIE_BUCKET3"})
        mResourcesReady = resources.GetTexture(key, false) && mResourcesReady;
    for (const char* key : {"IMAGE_WORKSHOP_POWER_BATTERY", "IMAGE_WORKSHOP_POWER_PV", "IMAGE_WORKSHOP_POWER_REACTOR", "IMAGE_WORKSHOP_POWER_MAST", "IMAGE_WORKSHOP_POWER_ROTOR", "IMAGE_WORKSHOP_POWER_VANE", "IMAGE_BACKGROUND_DAY", "IMAGE_BACKGROUND_WORKSHOP_GARDEN", "IMAGE_PEASHOOTER", "IMAGE_SUNFLOWER", "IMAGE_PROJECTILEPEA", "IMAGE_PROJECTILESNOWPEA", "IMAGE_BUTTONSMALL", "IMAGE_SHOVEL", "IMAGE_REANIM_SUN1"})
        mResourcesReady = resources.GetTexture(key, false) && mResourcesReady;
    for (const auto& definition : Workshop::Plants) {
        const auto& data = GameDataManager::GetInstance();
        mResourcesReady = resources.HasReanimation(data.PlantTypeToAnimName(definition.type))
            && resources.GetTexture(PlantPictureKey(definition.type), false) && mResourcesReady;
    }
    mResourcesReady = resources.GetTexture(GameDataManager::GetInstance().GetPlantTextureKey(PlantType::PLANT_COBCANNON), false) && mResourcesReady;
    for (const char* key : {"IMAGE_PUFFSHROOM_PUFF1", "IMAGE_REANIM_MELONPULT_MELON", "IMAGE_REANIM_WINTERMELON_PROJECTILE", "IMAGE_ZOMBIE_HEAD_GROSSOUT"})
        mResourcesReady = resources.GetTexture(key, false) && mResourcesReady;
    for (const char* key : {"IMAGE_SPRINGSQUASH_BODY", "IMAGE_SPRINGSQUASH_COMPRESSED", "IMAGE_DEEPWINTERMELON_CHARGED",
        "IMAGE_REANIM_DEEPWINTERMELON_HEAD", "IMAGE_REANIM_DEEPWINTERMELON_BASKET", "IMAGE_REANIM_DEEPWINTERMELON_BASKET_OVERLAY",
        "IMAGE_REANIM_DEEPWINTERMELON_BLINK1", "IMAGE_REANIM_DEEPWINTERMELON_BLINK2", "IMAGE_REANIM_DEEPWINTERMELON_EYEBROW"})
        mResourcesReady = resources.GetTexture(key, false) && mResourcesReady;
    if (!mResourcesReady) {
        mLoadFailed = true; mLoadError = "工坊必需的资源未加载，请检查资源注册。";
    }
    Scene::OnEnter();
    CreateControls();
    // 默认以建造尺寸进入；全图按钮承担总览，避免一开始把机器和文字压成小点。
    mMapZoom = 1.25f; mMapOffset = Vector(20, 8); ClampFactoryCamera();
    RefreshTouchViewport();
    mNotice = Workshop::Text("tooltip.planning");
}

void WorkshopScene::OnExit() {
#if defined(__ANDROID__)
    SDL_AndroidSendMessage(kWorkshopToolbarCommand, 0);
#endif
    GameAPP::GetInstance().GetInputHandler().SetTouchViewport(std::nullopt);
    CloseDesk(); mWorkshopDeskButton.reset(); mRetrofitButton.reset();
    CloseCommissions(); mCommissionsButton.reset();
    ClosePractice();
    if (mReasonDialog) mReasonDialog->Close();
    mReasonDialog.reset();
    if (mSignalDemo) mSignalDemo->Close();
    mSignalDemo.reset();
    if (!mLoadFailed) SaveBase();
    CloseMachineConfig();
    CloseGuide(false);
    CloseCatalog(); mQuickButtons.clear(); mCatalogButton.reset();
    mMachineButtons.clear(); mFactoryControls.clear(); mFrontControls.clear();
    ClosePlantCatalog(); mQuotaDialog.reset(); mPlantButtons.clear();
    mPlantCatalogButton.reset(); mFrontRemoveButton.reset(); mFrontUpgradeButton.reset(); mAbilityButton.reset(); mAutomaticButton.reset();
    mQuotaButtons.clear(); mAllQuotasButton.reset(); mSidebarConfigButton.reset(); mTraceButton.reset();
    if (mWireListDialog) mWireListDialog->Close();
    mWireListDialog.reset(); mListedWires.clear(); mTracedWire.reset();
    mFitButton.reset(); mZoomInButton.reset(); mZoomOutButton.reset();
    mPowerSourceButton.reset(); mPowerWireButton.reset();
    mPauseButton.reset(); mStartButton.reset(); mViewButton.reset(); mSpeedSlider.reset();
    Scene::OnExit();
    mBoard.reset();
    // SaveBase 必须先记录工坊自己的倍速，暂停退出和坏档返回也走同一恢复路径。
    DeltaTime::SetPaused(false);
    DeltaTime::SetSelectedTimeScale(mTimeScaleBeforeWorkshop);
}

bool WorkshopScene::SaveBase(bool explicitSave) {
    if (mChoosingDifficulty || mLoadFailed || mSavePath.empty()) return false;
    const auto directory = FileManager::GetDirectory(mSavePath);
    auto document = mBoard->SaveWorkshopDocument();
    if (document.is_object()) {
        document["guideSeenWave"] = std::min(mGuideSeenWave, World().CompletedWaves());
        document["powerGuideSeen"] = mPowerGuideSeen;
        document["selectedTimeScale"] = DeltaTime::GetSelectedTimeScale();
        document["recentMachines"] = nlohmann::json::array();
        for (const auto type : mRecentMachines) document["recentMachines"].push_back(Workshop::Describe(type).key);
    }
    const bool result = document.is_object()
        && (FileManager::IsDirectory(directory) || FileManager::CreateDirectory(directory))
        && FileManager::SaveJsonFile(mSavePath, document);
    if (result) mNotifyBaseSaveFailure = false;
    else {
        if (!mSaveFailed || explicitSave) mNotifyBaseSaveFailure = true;
        LOG_ERROR("Workshop") << "保存失败: " << mSavePath;
    }
    mSaveFailed = !result;
    return result;
}
bool WorkshopScene::ReloadBase() {
    nlohmann::json document;
    if (!FileManager::LoadJsonFile(mSavePath, document) || !RebuildFrontline(document)) {
        mLoadFailed = true;
        GameObjectManager::GetInstance().DestroyAllGameObjects();
        DeltaTime::SetPaused(true);
        if (mLoadError.empty()) mLoadError = "无法读取工坊存档。";
        return false;
    }
    mGuideSeenWave = Workshop::ReadGuideSeenWave(document, World().CompletedWaves());
    mPowerGuideSeen = document.contains("powerGuideSeen") && document["powerGuideSeen"].is_boolean()
        ? document["powerGuideSeen"].get<bool>() : document.value("schemaVersion", 0) >= 6;
    ImportLegacyTutorials();
    // 界面偏好是可选元数据，旧档用默认值；无效偏好不影响真实基地恢复。
    float speed = 1;
    if (document.contains("selectedTimeScale") && document["selectedTimeScale"].is_number()) {
        const auto saved = document["selectedTimeScale"].get<double>();
        if (std::isfinite(saved)) speed = std::round(std::clamp(saved, 0.5, 3.0) / kSpeedStep) * kSpeedStep;
    }
    DeltaTime::SetSelectedTimeScale(speed);
    if (mSpeedSlider) mSpeedSlider->SetValue(speed / kSpeedStep);
    mRecentMachines = {Workshop::Machine::Grower, Workshop::Machine::Belt, Workshop::Machine::Feeder, Workshop::Machine::Solar};
    if (document.contains("recentMachines") && document["recentMachines"].is_array()) {
        std::vector<Workshop::Machine> recent;
        for (const auto& key : document["recentMachines"]) {
            if (!key.is_string()) continue;
            const auto type = Workshop::FindMachine(key.get<std::string>());
            if (type <= Workshop::Machine::Empty || type >= Workshop::Machine::Count || !World().Unlocked(type)
                || std::find(recent.begin(), recent.end(), type) != recent.end()) continue;
            recent.push_back(type);
            if (recent.size() == 6) break;
        }
        if (!recent.empty()) mRecentMachines = std::move(recent);
    }
    mLoadFailed = false; mDeathShown = false; CancelTool(); ClampFactoryCamera(); return true;
}

std::shared_ptr<Button> WorkshopScene::MakeButton(const std::string& text, float x, float y, float w,
    std::function<void()> callback, float h, int font) {
    auto button = mUIManager.CreateButton(Vector(x, y), Vector(w, h));
    button->SetAsCheckbox(false);
    button->SetImageKeys(ResourceKeys::Textures::IMAGE_BUTTONSMALL);
    button->SetText(text, ResourceKeys::Fonts::FONT_FZCQ, font);
    button->SetTextColor(kGold); button->SetHoverTextColor(glm::vec4(255, 255, 200, 255));
    button->SetClickCallBack([callback = std::move(callback)](bool) { callback(); });
    return button;
}

Vector WorkshopScene::FactoryPoint(Vector screen) const {
    return Vector((screen.x - kGridX - mMapOffset.x) / mMapZoom, (screen.y - kGridY - mMapOffset.y) / mMapZoom);
}
Vector WorkshopScene::CellScreenCenter(int row, int column) const {
    return Vector(kGridX + mMapOffset.x + (column + 0.5f) * kCellW * mMapZoom,
        kGridY + mMapOffset.y + (row + 0.5f) * kCellH * mMapZoom);
}
int WorkshopScene::FactoryCellAt(Vector screen) const {
    if (!IsFactoryPointer(screen)) return -1;
    const auto point = FactoryPoint(screen);
    const int col = static_cast<int>(std::floor(point.x / kCellW)), row = static_cast<int>(std::floor(point.y / kCellH));
    return col >= 0 && col < World().Columns() && row >= 0 && row < World().FactoryRows() ? Workshop::FactoryIndex(row, col) : -1;
}

/** 视图留出场外装饰余量，限制拖动范围；它不改变格位、线路和真实前线坐标。 */
void WorkshopScene::ClampFactoryCamera() {
    const float visibleX = std::min(128 * mMapZoom, kViewW / 2);
    const float visibleY = std::min(128 * mMapZoom, kViewH / 2);
    // 保留至少两格的可见地面即可；小地图也允许平移，缩放时不强制重新居中。
    mMapOffset.x = std::clamp(mMapOffset.x, visibleX - World().Columns() * kCellW * mMapZoom, kViewW - visibleX);
    mMapOffset.y = std::clamp(mMapOffset.y, visibleY - World().FactoryRows() * kCellH * mMapZoom, kViewH - visibleY);
}
void WorkshopScene::FitFactory() {
    mMapZoom = std::clamp(std::min(kViewW / (World().Columns() * kCellW + 160), kViewH / (World().FactoryRows() * kCellH + 160)), kMinZoom, kMaxZoom);
    mMapOffset = Vector((kViewW - World().Columns() * kCellW * mMapZoom) / 2,
        (kViewH - World().FactoryRows() * kCellH * mMapZoom) / 2);
    mMapDragging = false;
}
/** 将锚点处的世界点映射到锚点加平移量，滚轮和两指缩放共用边界。 */
void WorkshopScene::ZoomFactory(float zoom, Vector anchor, Vector translation) {
    const auto world = FactoryPoint(anchor);
    mMapZoom = std::clamp(zoom, kMinZoom, kMaxZoom);
    mMapOffset = Vector(anchor.x - kGridX - world.x * mMapZoom, anchor.y - kGridY - world.y * mMapZoom) + translation;
    ClampFactoryCamera();
}

void WorkshopScene::CreateControls() {
    mPauseButton = MakeButton("　暂停", 20, 52, 115, [this] { Act("pause"); });
    mStartButton = MakeButton("　开波", 142, 52, 115, [this] { RequestWaveStart(); });
    MakeButton("　扩建 " + std::to_string(Workshop::ExpansionCost), 264, 52, 115, [this] { SubmitAction("expand"); });
    MakeButton("　图解", 508, 52, 115, [this] { ShowHelp(); });
    MakeButton("　重开", 630, 52, 115, [this] { ConfirmReset(); });
    MakeButton("　保存返回", 752, 52, 150, [this] { if (SaveBase(true)) mPending = Pending::Back; });
    mViewButton = MakeButton("　前线", 916, 52, 165, [this] { SetFrontView(!mFrontView); });
    mCommissionsButton = MakeButton("戴夫委托", 624, 52, 114, [this] { OpenCommissions(); }, 35, 15);
    mGridButton = MakeButton("电网", 780, 10, 300, [this] { OpenPowerGrid(); }, 33, 16);
    const size_t firstFactoryControl = mUIManager.GetButtonCount();
    mPowerSourceButton = MakeButton("总站", 580, 132, 100, [this] { SelectPowerStation(); }, 29, 14);
    mPowerWireButton = MakeButton("接电 [P]", 688, 132, 102, [this] { SelectTool(Tool::Power); }, 29, 14);
    mInspectButton = MakeButton("　查看", 20, 92, 75, [this] { SelectTool(Tool::Inspect); });
    mRemoveButton = MakeButton("　拆除", 100, 92, 75, [this] { SelectTool(Tool::Remove); });
    mRotateButton = MakeButton("　旋转 R", 180, 92, 90, [this] { RotateMachine(TouchControls() ? mSelected : HoveredMachine()); });
    mWireAButton = MakeButton("　接 A 口", 275, 92, 90, [this] { SelectTool(Tool::WireA); });
    mWireBButton = MakeButton("　接 B 口", 370, 92, 90, [this] { SelectTool(Tool::WireB); });
    mDisconnectButton = MakeButton("　断线", 465, 92, 100, [this] {
        if (mTracedWire) CutWire(*mTracedWire);
        else OpenWireList();
    });
    mConfigButton = MakeButton("　配置", 570, 92, 90, [this] { OpenMachineConfig(mSelected); });
    mFitButton = MakeButton("　全图", 670, 92, 95, [this] { FitFactory(); });
    mZoomOutButton = MakeButton("－", 775, 92, 45, [this] { ZoomFactory(mMapZoom / 1.2f, Vector(kGridX + kViewW / 2, kGridY + kViewH / 2)); });
    mZoomInButton = MakeButton("＋", 827, 92, 45, [this] { ZoomFactory(mMapZoom * 1.2f, Vector(kGridX + kViewW / 2, kGridY + kViewH / 2)); });
    mCatalogButton = MakeButton("建造图册  [B]", 813, 148, 152, [this] { OpenCatalog(); }, 33, 15);
    mWorkshopDeskButton = MakeButton("区域施工", 967, 148, 111, [this] { OpenDesk(Desk::Work,true); }, 33, 15);
    for (int slot = 0; slot < 6; ++slot) {
        auto button = MakeButton("", 813 + (slot % 3) * 90.0f, 200 + (slot / 3) * 60.0f, 86, [this, slot] {
            if (slot < static_cast<int>(mRecentMachines.size())) SelectBuild(mRecentMachines[slot]);
        }, 56, 12);
        button->SetSkipDraw(true); mQuickButtons.push_back(button);
    }
    mSidebarConfigButton = MakeButton("配置 / 升级", 813, 365, 154, [this] { OpenMachineConfig(mSelected); }, 30, 15);
    mTraceButton = MakeButton("查线", 970, 365, 108, [this] { OpenWireList(); }, 30, 15);
    mAllQuotasButton = MakeButton("全部路线 · 批量调整配额", 813, 397, 265, [this] { OpenAmmoQuotas(-1); }, 30, 14);
    for (int row = 0; row < Workshop::Rows; ++row) {
        auto quota = MakeButton("弹仓配额", 813, 430 + row * 29.0f, 265, [this, row] { OpenAmmoQuotas(row); }, 28, 14);
        mQuotaButtons.push_back(quota);
    }
    for (size_t i = firstFactoryControl; i < mUIManager.GetButtonCount(); ++i)
        mFactoryControls.push_back(mUIManager.GetButton(i));
    CreateFrontControls();
    mTouchActionButton = MakeButton("", 450, 129, 125, [this] {
        if (!mFrontView && mTool == Tool::Build) RotateMachine(-1);
        else mContinuousTouch = !mContinuousTouch;
    }, 33, 15);
    mSpeedSlider = mUIManager.CreateSlider(Vector(960, 102), Vector(115, 8), 1, 6,
        DeltaTime::GetSelectedTimeScale() / kSpeedStep);
    mSpeedSlider->SetIntegerOnly(true);
    mSpeedSlider->SetChangeCallBack([this](float step) { DeltaTime::SetSelectedTimeScale(step * kSpeedStep); mSaveClock = kAutosaveSeconds; });
    DeltaTime::SetSelectedTimeScale(mSpeedSlider->GetValue() * kSpeedStep);
    SetFrontView(World().State() != Workshop::Phase::Planning);
}

void WorkshopScene::SetFrontView(bool front) {
    if (front != mFrontView) CancelTool();
    mFrontView = front;
    if (mTouchActionButton) mTouchActionButton->SetPosition(front ? Vector(462, 48) : Vector(450, 129));
    if (mSpeedSlider) mSpeedSlider->SetPosition(Vector(960, front ? 62.0f : 102.0f));
    mGridButton->SetPosition(front ? Vector(615,48) : Vector(780,10));
    mGridButton->SetSize(front ? Vector(248,31) : Vector(300,33));
    for (const auto& button : mFactoryControls) { button->SetEnabled(!front); button->SetSkipDraw(front); }
    for (const auto& button : mQuickButtons) button->SetSkipDraw(true);
    for (const auto& button : mFrontControls) { button->SetEnabled(front); button->SetSkipDraw(!front); }
    if (mViewButton) mViewButton->SetText(front ? "　工厂" : "　前线");
    mWireSource = -1;
    UpdateUpgradeControls();
}

/** 仅在本波有核电费用时为开波按钮右侧留出提示位，两种视图共用按钮命中范围。 */
void WorkshopScene::LayoutWaveToolbar() {
    struct Slot { float x, width; };
    constexpr std::array<Slot, 8> normal{{
        {20, 86}, {114, 86}, {208, 152}, {368, 152}, {530, 86}, {748, 148}, {906, 174}, {624, 114}
    }};
    constexpr std::array<Slot, 8> withFee{{
        {20, 86}, {114, 86}, {334, 136}, {478, 136}, {622, 76}, {804, 138}, {946, 134}, {702, 98}
    }};
    mDisplayedReactorFee = World().State() == Workshop::Phase::Planning ? World().ReactorStartTotal() : 0;
    const auto& slots = mDisplayedReactorFee > 0 ? withFee : normal;
    for (size_t i = 0; i < slots.size(); ++i) {
        auto button = mUIManager.GetButton(i);
        button->SetPosition(Vector(slots[i].x, mFrontView ? 8.0f : 52.0f));
        button->SetSize(Vector(slots[i].width, 35));
        if (i == 3) button->SetText(OfferFieldGuide() ? "　电路图解" : "　图解",ResourceKeys::Fonts::FONT_FZCQ,16);
    }
}

std::shared_ptr<Button> WorkshopScene::GetControlButton(const std::string& action) const {
    if (action == "construction") return mWorkshopDeskButton;
    if (action == "retrofit") return mRetrofitButton;
    if (auto it = mDeskControls.find(action); it != mDeskControls.end() && mDesk && mDesk->IsActive()) return it->second;
    if (action == "commissions") return mCommissionsButton;
    if (mCommissionsDialog && mCommissionsDialog->IsActive()) {
        if (action == "commission_close") return mCommissionsDialog->GetButton(0);
        if (action == "commission_traits") return mCommissionsDialog->GetButton(19);
        for (int i = 0; i < Workshop::CommissionOfferCount; ++i) {
            if (action == "commission_accept_" + std::to_string(i)) return mCommissionsDialog->GetButton(1 + i);
            if (action == "commission_details_" + std::to_string(i)) return mCommissionsDialog->GetButton(11 + i);
        }
        for (int i = 0; i < Workshop::CommissionActiveLimit; ++i) {
            if (action == "commission_claim_" + std::to_string(i)) return mCommissionsDialog->GetButton(7 + i * 2);
            if (action == "commission_abandon_" + std::to_string(i)) return mCommissionsDialog->GetButton(8 + i * 2);
            if (action == "commission_active_details_" + std::to_string(i)) return mCommissionsDialog->GetButton(17 + i);
        }
    }
    if (auto found = mPracticeControls.find(action); found != mPracticeControls.end()) return found->second;
    if (mSignalDemo && mSignalDemo->IsActive()) {
        constexpr std::array demoButtons{"demo_close","demo_a","demo_b","demo_feeder","demo_box","demo_rail"};
        for (size_t i = 0; i < demoButtons.size(); ++i)
            if (action == demoButtons[i]) return mSignalDemo->GetButton(i);
    }
    if (action == "signal_demo") return mGuide && mGuide->IsActive() ? mGuide->GetButton(17) : nullptr;
    if (action == "practice") return mGuide && mGuide->IsActive() ? mGuide->GetButton(16) : nullptr;
    if (action == "grid") return mGridButton;
    if (action == "power_station") return mPowerSourceButton;
    if (action == "power_tool") return mPowerWireButton;
    if (action == "wire_list") return mTraceButton;
    if (mWireListDialog && mWireListDialog->IsActive()) {
        if (action == "wire_list_close") return mWireListDialog->GetButton(0);
        if (action == "wire_prev") return mWireListDialog->GetButton(1);
        if (action == "wire_next") return mWireListDialog->GetButton(2);
        for (int row = 0; row < 8; ++row) {
            if (action == "wire_row_" + std::to_string(row)) return mWireListDialog->GetButton(3 + row);
            if (action == "wire_cut_" + std::to_string(row)) return mWireListDialog->GetButton(11 + row);
        }
    }
    if (action == "grid_close") return mGridDialog && mGridDialog->IsActive() ? mGridDialog->GetButton(0) : nullptr;
    if (action == "fill_power") return mGridDialog && mGridDialog->IsActive() ? mGridDialog->GetButton(3) : nullptr;
    if (action == "buy_power") return mGridDialog && mGridDialog->IsActive() ? mGridDialog->GetButton(1) : nullptr;
    if (action == "grid_guide") return mGridDialog && mGridDialog->IsActive() ? mGridDialog->GetButton(2) : nullptr;
    for (int i = 0; i < 3; ++i) if (action == "power_demo_" + std::to_string(i)) return mGuide && mGuide->IsActive() ? mGuide->GetButton(13 + i) : nullptr;
    if (mEnemyPicker && mEnemyPicker->IsActive()) {
        for (size_t i = 0; i < Workshop::EnemyChoices.size(); ++i)
            if (action == "enemy_pick_" + std::to_string(Workshop::EnemyChoices[i].id)) return mEnemyPicker->GetButton(i+1);
    }
    if (auto found = mConfigControls.find(action); found != mConfigControls.end()) return found->second;
    for (size_t i = 0; i < mMachineGuideButtons.size(); ++i)
        if (action == "machine_guide_" + std::to_string(i + 1)) return mMachineGuideButtons[i];
    for (size_t i = 0; i < mPlantGuideButtons.size(); ++i)
        if (action == std::string("plant_guide_") + Workshop::Plants[i].key) return mPlantGuideButtons[i];
    if (action == "plant_catalog") return mPlantCatalogButton;
    if (action == "front_remove") return mFrontRemoveButton;
    if (action == "front_ability") return mAbilityButton;
    if (action == "front_auto") return mAutomaticButton;
    if (action == "touch_action") return mTouchActionButton;
    if (action == "inspect") return mInspectButton;
    if (action == "remove_tool") return mRemoveButton;
    if (action == "wire_a_tool") return mWireAButton;
    if (action == "wire_b_tool") return mWireBButton;
    if (action == "rotate_tool") return mRotateButton;
    if (action == "configure_tool") return mConfigButton;
    if (action == "disconnect_tool") return mDisconnectButton;
    if (action == "catalog") return mCatalogButton;
    if (action == "catalog_power_box") return mCatalogPowerBoxButton;
    if (action == "catalog_guide") return IsCatalogOpen() ? mCatalogGuideButton : nullptr;
    if (action == "catalog_close") return IsCatalogOpen() ? mCatalog->GetButton(0) : nullptr;
    constexpr std::array categories{"catalog_production", "catalog_logistics", "catalog_logic", "catalog_probes", "catalog_support"};
    for (size_t i = 0; i < categories.size(); ++i)
        if (action == categories[i]) return IsCatalogOpen() ? mCatalog->GetButton(i + 1) : nullptr;
    for (size_t i = 0; i < mQuickButtons.size(); ++i)
        if (action == "recent_" + std::to_string(i)) return mQuickButtons[i];
    if (action == "fit") return mFitButton;
    if (action == "zoom_in") return mZoomInButton;
    if (action == "zoom_out") return mZoomOutButton;
    if (action == "sidebar_config") return mSidebarConfigButton;
    if (action == "quota_return" && mQuotaDialog && mQuotaDialog->IsActive()) return mQuotaDialog->GetButton(2 + Workshop::AmmoCount * 2);
    if (action == "quota_all") return mAllQuotasButton;
    for (size_t row = 0; row < mQuotaButtons.size(); ++row)
        if (action == "quota_" + std::to_string(row)) return mQuotaButtons[row];
    if (action == "cleanup_confirm") return mCleanupDialog && mCleanupDialog->IsActive() ? mCleanupDialog->GetButton(1) : nullptr;
    if (action == "upgrade") {
        if (!mFrontView) return GetControlButton("cfg_upgrade");
        return mFrontUpgradeButton;
    }
    constexpr std::array<const char*, 7> actions{"pause", "start", "expand", "help", "reset", "back", "view"};
    for (size_t i = 0; i < actions.size(); ++i) if (action == actions[i]) return mUIManager.GetButton(i);
    return nullptr;
}

std::shared_ptr<Button> WorkshopScene::GetMachineButton(Workshop::Machine type) const {
    if (type <= Workshop::Machine::Empty || type >= Workshop::Machine::Count) return nullptr;
    if (IsCatalogOpen()) return mMachineButtons[static_cast<int>(type) - 1];
    const auto found = std::find(mRecentMachines.begin(), mRecentMachines.end(), type);
    return found != mRecentMachines.end() ? mQuickButtons[found - mRecentMachines.begin()] : nullptr;
}

/** 每帧从当前选择、波次和阳光派生按钮，切换视图时也立即撤销旧选择的操作资格。 */
void WorkshopScene::UpdateUpgradeControls() {
    LayoutWaveToolbar();
    using M = Workshop::Machine;
    for (auto button : {mPowerSourceButton, mPowerWireButton}) if (button) { button->SetSkipDraw(true); button->SetEnabled(!mFrontView); }
    if (mCatalogButton) mCatalogButton->SetText(TouchControls() ? "建造图册" : "建造图册  [B]");
    if (mPlantCatalogButton) mPlantCatalogButton->SetText(TouchControls() ? "　植物图册" : "　植物 [B]");
    if (mPowerWireButton) mPowerWireButton->SetText(TouchControls() ? (mTool == Tool::Power ? "接电中" : "接电") : (mTool == Tool::Power ? "接电中 [P]" : "接电 [P]"), ResourceKeys::Fonts::FONT_FZCQ, 14);
    if (mGridButton) {
        const bool live = World().State() == Workshop::Phase::Assault && !World().LegacyAssault();
        const auto delta = World().RecentBalance();
        const auto label = live && std::abs(delta) >= .005
            ? std::format("储电 {:.2f} · {} {:.2f} 度", World().StoredElectricity(), delta < 0 ? "净耗" : "回充", std::abs(delta))
            : std::format("总站  {:.2f} / {:.2f} kWh", World().StoredElectricity(), World().StorageCapacity());
        mGridButton->SetText(label,ResourceKeys::Fonts::FONT_FZCQ,mFrontView ? 14 : 16);
        mGridButton->SetTextColor(World().StoredElectricity() < .1 || (live && delta <= -.005) ? glm::vec4(255, 161, 106, 255) : kGold);
    }
    const auto* selected = mSelected >= 0 ? &World().Cells()[mSelected] : nullptr;
    if (mRemoveButton) mRemoveButton->SetText(mTool == Tool::Remove ? "　拆除中" : "　拆除", ResourceKeys::Fonts::FONT_FZCQ, 14);
    if (mWireAButton) mWireAButton->SetText(mTool == Tool::WireA ? "　接 A 中" : "　接 A 口", ResourceKeys::Fonts::FONT_FZCQ, 14);
    if (mWireBButton) mWireBButton->SetText(mTool == Tool::WireB ? "　接 B 中" : "　接 B 口", ResourceKeys::Fonts::FONT_FZCQ, 14);
    if (mWireAButton) mWireAButton->SetTextColor(glm::vec4(144, 220, 255, 255));
    if (mWireBButton) mWireBButton->SetTextColor(glm::vec4(255, 196, 108, 255));
    const bool circuits = World().Unlocked(M::Switch);
    for (const auto& button : {mWireAButton, mWireBButton}) if (button) {
        button->SetSkipDraw(mFrontView || !circuits); button->SetEnabled(!mFrontView && circuits);
    }
    if (mRotateButton) {
        const bool rotatePreview = !TouchControls() && mTool == Tool::Build;
        mRotateButton->SetEnabled(!mFrontView && (rotatePreview ? Workshop::HasDirectionalOutput(mBuildType)
            : selected && Workshop::HasDirectionalOutput(selected->type)));
        mRotateButton->SetText(TouchControls() ? "　转机器" : "　旋转 R", ResourceKeys::Fonts::FONT_FZCQ, 15);
    }
    if (mTouchActionButton) {
        const bool preview = !mFrontView && mTool == Tool::Build && Workshop::HasDirectionalOutput(mBuildType);
        const bool repeat = mFrontView ? mFrontTool == FrontTool::Remove
            : mTool == Tool::Remove || mTool == Tool::WireA || mTool == Tool::WireB;
        mTouchActionButton->SetEnabled(TouchControls() && (preview || repeat));
        mTouchActionButton->SetSkipDraw(true); // 随当前视图画在状态条之上
        if (preview) mTouchActionButton->SetText(std::string("转待建 · ") + Workshop::DirectionName(mDirection));
        else if (repeat) mTouchActionButton->SetText(mContinuousTouch ? "连续：开" : "连续：关");
    }
    if (mConfigButton) mConfigButton->SetEnabled(!mFrontView && selected && selected->type != M::Empty);
    if (mDisconnectButton) {
        mDisconnectButton->SetText(mTracedWire ? "　断开此线" : "　断线", ResourceKeys::Fonts::FONT_FZCQ, mTracedWire ? 13 : 15);
        mDisconnectButton->SetEnabled(!mFrontView);
    }
    for (size_t i = 0; i < mQuickButtons.size(); ++i)
        mQuickButtons[i]->SetEnabled(!mFrontView && i < mRecentMachines.size() && World().Unlocked(mRecentMachines[i]));
    if (mSidebarConfigButton) mSidebarConfigButton->SetEnabled(!mFrontView && selected && selected->type != M::Empty);
    const auto* plant = SelectedFrontPlant();
    const auto* definition = plant ? Workshop::FindPlant(plant->mPlantType) : nullptr;
    if (mFrontUpgradeButton) {
        const bool supported = definition && definition->upgrades && plant->CanModifyInWorkshop();
        mFrontUpgradeButton->SetText(supported ? UpgradeLabel(World(), definition->cost, plant->GetWorkshopUpgradeLevel()) : "选中植物升级");
        mFrontUpgradeButton->SetEnabled(mFrontView && supported && World().CanBuyUpgrade(definition->cost, plant->GetWorkshopUpgradeLevel()));
    }
    if (mFrontRemoveButton) mFrontRemoveButton->SetText(mFrontTool == FrontTool::Remove ? "　铲除中" : "　铲除", ResourceKeys::Fonts::FONT_FZCQ, 14);
    if (mRetrofitButton) {
        const bool shown = mFrontView && plant && plant->CanModifyInWorkshop()
            && Workshop::CanRetrofit(plant->mPlantType) && World().CompletedWaves() >= Workshop::RetrofitWave;
        mRetrofitButton->SetEnabled(shown); mRetrofitButton->SetSkipDraw(!shown);
        mRetrofitButton->SetPosition(Vector(plant && plant->mPlantType == PlantType::PLANT_ICESTORAGENUT ? 462 : 615, 48));
    }
    const auto* nut = dynamic_cast<const IceStorageNut*>(plant);
    if (mAbilityButton) { mAbilityButton->SetText("　修复"); mAbilityButton->SetEnabled(mFrontView && nut && nut->IsReadyToActivate() && nut->CanAffordActivation()); }
    if (mAutomaticButton) { mAutomaticButton->SetText(nut && nut->IsAutomatic() ? "　自动：开" : "　自动：关"); mAutomaticButton->SetEnabled(mFrontView && nut); }
    // 前线空闲时可直接查看掉电原因；选中有改装或技能的植物时让出位置。
    const bool gridVisible = !mFrontView || (!mRetrofitButton->IsEnabled() && !mAutomaticButton->IsEnabled() && !mAbilityButton->IsEnabled());
    mGridButton->SetEnabled(gridVisible);
    mGridButton->SetSkipDraw(!gridVisible);
    // 无适用目标的操作不占据界面；保留工具自身位置，避免按钮随选择跳动。
    for (const auto& button : {mRotateButton, mConfigButton, mDisconnectButton, mSidebarConfigButton,
        mFrontUpgradeButton, mAbilityButton, mAutomaticButton}) if (button) button->SetSkipDraw(!button->IsEnabled());
    mStartButton->SetEnabled(World().State() == Workshop::Phase::Planning);
    mStartButton->SetSkipDraw(!mStartButton->IsEnabled());
    auto expand = GetControlButton("expand");
    expand->SetText(std::format("　{} {}", World().Columns() < Workshop::WingColumns ? "扩建" : "东扩", World().NextExpansionCost()));
    expand->SetEnabled(World().CanExpand());
    expand->SetSkipDraw(!expand->IsEnabled());
    for (size_t row = 0; row < mQuotaButtons.size(); ++row) {
        mQuotaButtons[row]->SetText(std::format("　{}路弹仓 {}/80 · 调整配额", row + 1, World().Lanes()[row].TotalStock()), ResourceKeys::Fonts::FONT_FZCQ, 14);
    }
}

void WorkshopScene::SelectBuild(Workshop::Machine type) {
    if (!World().Unlocked(type)) {
        ShowError("守住第 " + std::to_string(Workshop::Describe(type).unlockWave) + " 波后解锁该机器。"); return;
    }
    mContinuousTouch = false;
    mTracedWire.reset();
    mBuildType = type; mTool = Tool::Build; mWireSource = -1; mSelected = -1;
    CancelMapGesture(); mDirection = mBuildDirections[static_cast<size_t>(type)];
    RememberMachine(type);
    mNotice = Workshop::Describe(type).Description();
}

bool WorkshopScene::Act(const std::string& action, int index, const std::string& type, int value) {
    if (mLoadFailed && action != "reset") return false;
    if (action == "test_block_save" && GameAPP::mAutoTestMode) {
        // run.log 已由 TestDriver 打开为文件，不能作为目录；复用真实写盘失败路径，原隔离档可继续恢复。
        const auto& directory = TestDriver::GetInstance().OutDir();
        mSavePath = FileManager::CombinePath(directory, value ? "run.log/workshop.json" : "workshop.json");
        return true;
    }
    if (action == "practice_open") { const int lesson = std::max(0, index); OpenPractice(lesson); return mPracticeDialog && mPracticeDialog->IsActive() && mPractice->Lesson() == lesson; }
    if (action == "practice_close") { ClosePractice(); return true; }
    if (action == "practice_action") return PracticeAction(type, value);
    if (action == "reason_open") { OpenMachineReason(index); return mReasonDialog && mReasonDialog->IsActive(); }
    if (action == "grid_open") { OpenPowerGrid(); return mGridDialog && mGridDialog->IsActive(); }
    if (action == "config_open") { OpenMachineConfig(index); return mMachineConfig && mMachineConfig->IsActive(); }
    if (action == "commissions") { OpenCommissions(); return mCommissionsDialog && mCommissionsDialog->IsActive(); }
    if (action == "commission_accept" || action == "commission_claim" || action == "commission_abandon") {
        std::string claimed;
        if (action == "commission_claim" && index >= 0 && index < static_cast<int>(World().Tasks().Active().size())) {
            const auto& task = World().Tasks().Active()[index];
            claimed = std::format("已领取{}阳光", task.sunReward);
            if (task.reactorKits) claimed += std::format(" · 核电抢修包×{}", task.reactorKits);
            if (task.blueprint != Workshop::Blueprint::Count) claimed += std::string(" · ") + Workshop::BlueprintName(task.blueprint) + "蓝图＋免费机会";
            if (task.trait != Workshop::Trait::Count) {
                const auto& trait = Workshop::DescribeTrait(task.trait);
                claimed += std::string(" · ") + Workshop::TraitRarityName(trait.rarity) + "词条：" + trait.name;
            }
        }
        const bool success = action == "commission_accept" ? World().AcceptCommission(index)
            : action == "commission_claim" ? mBoard->ClaimWorkshopCommission(index) : World().AbandonCommission(index);
        if (success) {
            mCommissionNotice = action == "commission_accept" ? "已接取；接取后才累计目标，袭击时开始计时。"
                : action == "commission_claim" ? claimed : "已放弃此委托，本次不能重新接取；已开波的强化仍持续到结束。";
            SaveBase();
        }
        RefreshCommissions(); return success;
    }
    if (action == "guide") { OpenGuide(std::max(0, index)); return mGuide && mGuide->IsActive(); }
    if (action == "guide_close") { CloseGuide(); return true; }
    bool result = false;
    if (action == "build") result = World().Build(index, Workshop::FindMachine(type), value);
    else if (action == "buy_power" || action == "fill_power") result = World().BuyElectricity(action == "buy_power" ? .25 : World().StorageCapacity());
    else if (action == "machine_running") result = World().SetMachineRunning(index, value != 0);
    else if (action == "reactor_pipe1" || action == "reactor_pipe2") result = World().ConnectPipe(index, action == "reactor_pipe2", value);
    else if (action == "reactor_mode") result = World().SetReactorMode(index, value);
    else if (action == "reactor_service") result = World().ServicePipe(index, value);
    else if (action == "reactor_restore") result = World().RestoreReactor(index);
    else if (action == "select_machine") {
        if (index < 0 || index >= Workshop::CellCount) return false;
        mTracedWire.reset(); mSelected = index; mTool = Tool::Inspect; UpdateUpgradeControls(); return true;
    }
    else if (action == "select_shooter" || action == "remove_plant") {
        // 指定植物时精确命中对应层；旧的按格操作优先选主植物，空壳可单独操作。
        const auto* info = Workshop::FindPlant(type);
        auto* plant = info && info->type == PlantType::PLANT_PUMPKINSHELL
            ? mBoard->GetPumpkinAt(index, value) : mBoard->GetNormalPlantAt(index, value);
        if (!plant && type.empty()) plant = mBoard->GetPumpkinAt(index, value);
        if (!plant || (!type.empty() && (!info || info->type != plant->mPlantType))) return false;
        if (action == "select_shooter") {
            mSelectedShooter = plant->mPlantID; UpdateUpgradeControls(); return SelectedFrontPlant() != nullptr;
        }
        result = mBoard->RemoveWorkshopPlant(plant->mPlantID);
    }
    else if (action == "upgrade_machine") result = World().Upgrade(index);
    else if (action == "clear_cargo") result = World().ClearObsoleteCargo(index);
    else if (action == "upgrade") {
        if (mFrontView) { if (auto* plant = SelectedFrontPlant()) result = plant->TryUpgradeWorkshop(); }
        else result = World().Upgrade(mSelected);
    }
    else if (action == "remove") result = World().Remove(index);
    else if (action == "rotate") result = World().Rotate(index);
    else if (action == "configure") result = World().Configure(index);
    else if (action == "recipe") result = World().SetRecipe(index, value);
    else if (action == "plan") result = World().SetPlan(index, value);
    else if (action == "enemy0" || action == "enemy1") result = World().SetEnemyTarget(index,action == "enemy1",value);
    else if (action == "strict_split") result = World().SetStrictSplit(index, value != 0);
    else if (action == "setting") result = World().SetSetting(index, value);
    else if (action == "upper_setting") result = World().SetUpperSetting(index, value);
    else if (action == "counter_mode") result = World().SetCounterMode(index, static_cast<Workshop::CounterMode>(value));
    else if (action == "counter_output") result = World().SetCounterOutput(index, static_cast<Workshop::CounterOutput>(value));
    else if (action == "counter_reset" && index >= 0 && index < Workshop::CellCount) result = World().SetCounterMode(index, World().Cells()[index].counterMode);
    else if (action == "fire_cannon") result = mBoard->FireWorkshopCannon(index);
    else if (action == "plant") { const auto* info = Workshop::FindPlant(type); result = info && mBoard->PlaceWorkshopPlant(info->type, index, value); }
    else if (action == "plant_ability") { if (auto* plant = SelectedFrontPlant()) result = plant->TryActivateManualAbility(); }
    else if (action == "plant_auto") { if (auto* plant = SelectedFrontPlant(); plant && plant->HasManualAbility()) { plant->SetAbilityAutomatic(!plant->IsAbilityAutomatic()); result = true; } }
    else if (action == "ammo_quota") {
        int item = -1; for (int a = 0; a < Workshop::AmmoCount; ++a) if (type == Workshop::AmmoName(a)) item = a;
        result = item >= 0 && World().SetAmmoQuota(index, static_cast<Workshop::Ammo>(item), value);
    }
    else if (action == "route") result = World().SetRoute(index, value);
    else if (action == "filter") result = World().SetFilter(index, value);
    else if (action == "route0" || action == "route1") result = World().SetRoute(index, value, action == "route1" ? 1 : 0);
    else if (action == "filter0" || action == "filter1") result = World().SetFilter(index, value, action == "filter1" ? 1 : 0);
    else if (action == "quota") result = World().SetQuota(index, value);
    else if (action == "wire_power") result = World().ConnectPower(value, index);
    else if (action == "disconnect_power") result = World().ConnectPower(-1, index);
    else if (action == "wire_a" || action == "wire_b") result = World().Connect(value, index, action == "wire_b" ? 1 : 0);
    else if (action == "disconnect") {
        result = World().Connect(-1, index, 0);
        result = World().Connect(-1, index, 1) || result;
    }
    else if (action == "disconnect_a" || action == "disconnect_b") result = World().Connect(-1, index, action == "disconnect_b" ? 1 : 0);
    else if (action == "shooter") result = mBoard->AddWorkshopShooter(index);
    else if (action == "ice_shooter") result = mBoard->AddWorkshopShooter(index, true);
    else if (action == "expand") { result = World().Expand(); if (result) FitFactory(); }
    else if (action == "fit") { FitFactory(); return true; }
    else if (action == "zoom") { ZoomFactory(static_cast<float>(value) / 100, Vector(kGridX + kViewW / 2, kGridY + kViewH / 2)); return true; }
    else if (action == "start") { result = mBoard->BeginWorkshopAssault(value != 0); if (result) SetFrontView(true); }
    else if (action == "view_front") { SetFrontView(true); return true; }
    else if (action == "view_factory") { SetFrontView(false); return true; }
    else if (action == "pause") {
        if (mUIManager.HasActiveStandardDialog()) return false;
        mPaused = !mPaused;
        DeltaTime::SetPaused(ShouldPauseWorld());
        return true;
    }
    else if (action == "retry") { CancelTool(); const auto retry = mBoard->WorkshopRetryDocument(); result = !retry.is_null() && RebuildFrontline(retry); mDeathShown = false; mPaused = false; mSelectedShooter = -1; SetFrontView(false); FitFactory(); DeltaTime::SetPaused(false); }
    else if (action == "reset") {
        if (mLoadFailed && FileManager::FileExists(mSavePath)) {
            std::string backup = mSavePath + ".before-power.json";
            for (int suffix = 1; FileManager::FileExists(backup); ++suffix) backup = mSavePath + ".before-power-" + std::to_string(suffix) + ".json";
            // 坏档可能为空或不是合法 JSON；按原始字节备份，读取/写入失败仍保留原档并拒绝重建。
            std::error_code error;
            if (!std::filesystem::copy_file(Utf8::ToPath(mSavePath), Utf8::ToPath(backup), error)) {
                mLoadError = "原存档备份失败，请检查磁盘空间和存档目录权限。";
                return false;
            }
        }
        CancelTool(); result = RebuildFrontline(nullptr); mDeathShown = false; mPaused = false;
        mSelected = -1; mSelectedShooter = -1; mGuideSeenWave = 0; mPowerGuideSeen = true; mFirstVisit = true;
        mChoosingDifficulty = !GameAPP::mAutoTestMode || TestDriver::GetInstance().WorkshopDifficultyDialog();
        mRecentMachines = {Workshop::Machine::Grower, Workshop::Machine::Belt, Workshop::Machine::Feeder, Workshop::Machine::Solar};
        SetFrontView(false); FitFactory(); DeltaTime::SetPaused(false);
    }
    else if (action == "save") return SaveBase();
    else if (action == "reload") return ReloadBase();
    if (result) {
        mNotice = action == "start" ? "袭击开始！库存和生产线继续运行，可随时暂停调整。"
            : action == "retry" ? "已恢复本次袭击开始前的基地；调整后可重新挑战。"
            : action == "upgrade" || action == "upgrade_machine" ? "升级完成，已保存。" : "已保存基地。";
        if (!SaveBase()) mNotice.clear();
        if (mMachineConfig && mMachineConfig->IsActive()) { mConfigNotice = mNotice; RefreshMachineConfig(); }
    }
    UpdateUpgradeControls();
    return result;
}

void WorkshopScene::ShowError(const std::string& message, const std::string& title) {
    mErrorDialog = GameMessageBox::Builder(Vector(550, 290)).Title(title).Message(message)
        .Button("知道了", Vector(0, 0), Vector(180, 45), 20, [] {}).Show();
}

bool WorkshopScene::SubmitAction(const std::string& action, int index, const std::string& type, int value) {
    if (Act(action, index, type, value)) return true;
    if (mLoadFailed) return false; // 读档及备份错误由带恢复选项的专用窗口接管。
    const auto machine = index >= 0 && index < Workshop::CellCount ? World().Cells()[index].type : Workshop::Machine::Empty;
    if (const int blocked = action == "start" ? World().BlockedReactorStart() : -1; blocked >= 0) {
        ShowError(std::format("请关闭核电站（{}行{}列）的启动许可，接通井泵，再开波停机冷却。本次未扣启动费。",
            Workshop::FactoryRow(blocked) + 1, Workshop::FactoryColumn(blocked) + 1), "核电站无法启动");
    } else if (action == "start" && World().Energy() < World().ReactorStartTotal()) {
        const int cost = World().ReactorStartTotal(), available = static_cast<int>(World().Energy());
        mErrorDialog = GameMessageBox::Builder(Vector(550, 290)).Title("核电站启动资金不足")
            .Message(std::format("本波启动需要 {} 阳光，现有 {}，还差 {}。\n可在核电站配置中关闭部分机组，再次开波。", cost, available, cost - available))
            .Button("知道了", Vector(0, 0), Vector(145, 45), 18, [] {})
            .Button("查看核电站", Vector(0, 0), Vector(180, 45), 18, [this] {
                if (auto box = mErrorDialog.lock()) box->Close();
                LocateScheduledReactors();
            }).Show();
    } else if (action == "build") ShowError(BuildPreviewReason(index), "无法建造");
    else if (action == "plant") {
        const auto reason = mBoard->WorkshopPlantPlacementReason(mFrontBuildType, index, value);
        ShowError(reason.empty() ? "无法在此格创建植物。" : reason, "无法种植");
    } else if ((action == "remove" || action == "disconnect_power") && machine == Workshop::Machine::Battery)
        ShowError("当前储电超过移除这块电池后的容量。请先用掉部分储电，再拆除或断开电池。");
    else if ((action == "wire_power" || action == "disconnect_power") && machine == Workshop::Machine::Reactor)
        ShowError("只能在准备阶段更改核电站的供电接线。");
    else if (action == "fire_cannon")
        ShowError(std::format("开波并完成充能后，炮台需要 {} 颗对应瓜弹和本路可攻击的目标。", Workshop::CannonVolleySize), "无法开火");
    else if (action == "expand")
        ShowError(std::format("守住第 3 波后可扩建。守住第 {} 波后可向东扩至 {}×{} 格。本次需 {} 阳光。",
            Workshop::EastWingWave, Workshop::MaxColumns, Workshop::MaxRows, World().NextExpansionCost()), "无法扩建");
    else if (action == "buy_power" || action == "fill_power")
        ShowError("请在准备阶段购电，并确认有可用阳光和空余储电容量。", "无法购电");
    else if (action.starts_with("commission_"))
        ShowError("请检查委托名额和任务进度。同时最多接取一条战斗委托。", "委托操作未完成");
    else if (action == "start") ShowError("无法保存开波前的基地状态，请重新尝试。", "未能开波");
    else ShowError("操作未完成，请检查所需资源和目标设备的配置。");
    return false;
}

std::string WorkshopScene::WorkshopWeatherText() const {
    constexpr std::array<const char*, 5> rains{"晴", "小雨", "中雨", "大雨", "暴雨"};
    constexpr std::array<const char*, 4> winds{"", " · 台风", " · 强台风", " · 超强台风"};
    const bool preparing = World().State() == Workshop::Phase::Planning;
    const bool forecast = mBoard->HasWeatherForecast();
    const auto rain = preparing && forecast ? mBoard->GetForecastRainIntensity() : mBoard->GetRainIntensity();
    const auto wind = preparing && forecast ? (IsHeavyRainIntensity(rain) ? mBoard->GetPendingHeavyTyphoonStrength() : TyphoonStrength::NONE) : mBoard->GetTyphoonStrength();
    std::string line = std::string(preparing ? "开波预报 " : "实况 ") + rains.at(static_cast<int>(rain)) + winds.at(static_cast<int>(wind));
    if (!preparing && wind != TyphoonStrength::NONE) line += mBoard->GetWindDirection() == WindDirection::TOWARD_HOUSE ? " ←向屋" : " →向前";
    if (!preparing && mBoard->IsTyphoonGustWarning()) line += " · 阵风将至";
    else if (preparing) line += std::format(" · 预报准确率 {}%", mBoard->GetCurrentWeatherForecastAccuracyPercent());
    if (!preparing && World().RemainingSpawns() == 0) line += std::format(" · 收波 {:.0f} s", std::ceil(World().TailRemaining()));
    if (preparing) {
        const auto& enemies = World().EnemyCounts();
        const int carried = std::accumulate(enemies.begin(), enemies.end(), 0);
        if (carried) line += std::format(" · 留场 {} 只", carried);
    }
    return line;
}

void WorkshopScene::HandleGridClick(int index, Vector point) {
    if (ConstructionClick(index)) return;
    index = World().FootprintOwner(index);
    if (index < 0) return;
    mTracedWire.reset();
    const bool occupied = World().Cells()[index].type != Workshop::Machine::Empty;
    const bool continuous = ContinuousTool();
    if (mTool == Tool::ChooseReactor) {
        if (World().Cells()[index].IsScheduledReactor()) {
            CancelTool(); mSelected = index; OpenMachineConfig(index);
        }
        return;
    }
    if (occupied && (mTool == Tool::Inspect || mTool == Tool::Build)) {
        const Uint64 now = SDL_GetTicks64();
        const auto delta = point - mLastMachineClickPoint;
        constexpr Uint64 kDoubleClickMilliseconds = 400; // 双击配置的墙钟间隔，暂停/倍速不影响手感
        if (mLastMachineClick == index && now - mLastMachineClickAt <= kDoubleClickMilliseconds
            && delta.x * delta.x + delta.y * delta.y <= (TouchControls() ? 24 * 24 : 8 * 8)) {
            CancelTool(); mSelected = index; OpenMachineConfig(index); UpdateUpgradeControls(); return;
        }
        mLastMachineClick = index; mLastMachineClickAt = now; mLastMachineClickPoint = point;
    } else mLastMachineClick = -1;
    if (mTool == Tool::Power) { HandlePowerClick(index); UpdateUpgradeControls(); return; }
    if (mTool == Tool::Build) {
        if (occupied) { mSelected = index; mNotice = "已选中机器，可旋转或配置；点空地继续建造。"; }
        else if (SubmitAction("build", index, Workshop::Describe(mBuildType).key, mDirection)) mSelected = index;
    } else if (mTool == Tool::Remove) {
        const float remaining = World().Cells()[index].SupportRemaining();
        if (occupied && SubmitAction("remove", index)) {
            mSelected = -1;
            if (!continuous) CancelTool();
            mNotice = remaining > 0 ? "已退款，重建同类设备会接续冷却。" : "已拆除并退还设备款。";
        }
    } else if (mTool == Tool::WireA || mTool == Tool::WireB) {
        if (mWireSource < 0) {
            if (!occupied || (mTool == Tool::WireB && !Workshop::HasSignalOutput(World().Cells()[index].type))) {
                ShowError(WireHint(index)); return;
            }
            mWireSource = index; mSelected = index; mNotice = "来源已选，请点目标机器。";
        } else if (World().CanConnect(mWireSource, index, mTool == Tool::WireB ? 1 : 0)) {
            if (SubmitAction(mTool == Tool::WireA ? "wire_a" : "wire_b", index, "", mWireSource)) {
                if (!continuous) CancelTool();
                mNotice = "接线完成。";
            }
        } else ShowError(WireHint(index));
    } else {
        mSelected = index;
        mNotice = occupied ? Workshop::Describe(World().Cells()[index].type).Description() : "空地：打开建造图册选择机器。";
    }
    UpdateUpgradeControls();
}

void WorkshopScene::ConfirmReset() {
    CancelMapGesture();
    mDismissibleDialog = GameMessageBox::Builder(Vector(550, 290)).Title("重新经营一座基地？")
        .Message("将清空工坊的布局、资源、解锁和袭击进度。冒险及其他模式不受影响。")
        .Button("取消", Vector(0, 0), Vector(200, 50), 20, [] {})
        .Button("重开基地", Vector(0, 0), Vector(200, 50), 20, [this] { mPending = Pending::Reset; }).Show();
}
bool WorkshopScene::OfferFieldGuide() const {
    return !mFrontView && mSelected < 0 && mGuideSeenWave >= Workshop::Describe(Workshop::Machine::Proximity).unlockWave
        && !TutorialSeen(Workshop::GuideKey(Workshop::MachineTopic(Workshop::Machine::Proximity)));
}
void WorkshopScene::ShowHelp() {
    if (mFrontView) {
        if (const auto* plant = SelectedFrontPlant()) {
            for (size_t i = 0; i < Workshop::Plants.size(); ++i) if (Workshop::Plants[i].type == plant->mPlantType) {
                OpenGuide(Workshop::PlantGuideBase + static_cast<int>(i)); return;
            }
        }
    } else if (mSelected >= 0 && World().Cells()[mSelected].type != Workshop::Machine::Empty) {
        OpenGuide(Workshop::MachineTopic(World().Cells()[mSelected].type)); return;
    }
    OpenGuide(OfferFieldGuide() ? Workshop::MachineTopic(Workshop::Machine::Proximity) : 0);
}
void WorkshopScene::ShowDeath() {
    // 战斗可在嵌套面板内结束，失败后应立即接管输入。
    while (auto box = mUIManager.GetTopActiveMessageBox()) box->Close();
    CancelTool();
    mDeathShown = true;
    GameMessageBox::Builder(Vector(550, 290)).Title(Workshop::Text("base.defeated"))
        .Message("基地档案仍然保留。继续将恢复到本次袭击开始前，可调整生产线再战；重开会清空本模式的经营进度。")
        .Button("继续经营", Vector(0, 0), Vector(200, 50), 20, [this] { mPending = Pending::Retry; })
        .Button("重开基地", Vector(0, 0), Vector(200, 50), 20, [this] { ConfirmReset(); }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false)
        .Button("保存返回", Vector(0, 0), Vector(200, 50), 20, [this] { if (SaveBase(true)) mPending = Pending::Back; }, ResourceKeys::Textures::IMAGE_BUTTONSMALL, false).Show();
}

void WorkshopScene::Update() {
    const auto before = World().State(); const int waves = World().CompletedWaves();
    // 按钮回调和 Esc 都可能关框；本步的其余输入仍归原来的模态层。
    const auto inputDialog = mUIManager.GetTopActiveMessageBox();
    const bool hadStandardDialog = mUIManager.HasActiveStandardDialog();
    Scene::Update();
    // 暂停时游戏和非缩放 dt 都为零。头像每个 UI 逻辑步只推进一次，不派发战斗事件。
    if (mDeskDave && mDesk && mDesk->IsActive()) {
        const auto& data = *mDeskDave->GetReanimation();
        const auto [begin,end] = data.GetTrackFrameRange(mDeskDave->GetCurrentTrackName());
        const float frame = mDeskDave->GetCurrentFrame() + data.mFPS * DeltaTime::GetFixedStep();
        if (frame >= end && mDeskDave->GetCurrentTrackName() == "anim_idle") mDeskDave->SetCurrentFrame(static_cast<float>(begin));
        else if (frame >= end) mDeskDave->PlayTrack("anim_idle",1,0);
        else mDeskDave->SetCurrentFrame(std::max(frame,static_cast<float>(begin)));
    }
    const int health = World().Health();
    if (health < mLastBaseHealth && health > 0) {
        mBreachNoticeUntil = SDL_GetTicks64() + kBreachNoticeMs;
        AudioSystem::PlaySound(ResourceKeys::Sounds::SOUND_BONK, 0.6f);
    }
    mLastBaseHealth = health;
    if (mPending == Pending::Back) { SceneManager::GetInstance().SwitchTo("MainMenuScene"); return; }
    if (mPending == Pending::Reset || mPending == Pending::Retry) {
        const auto pending = mPending; mPending = Pending::None;
        if (auto box = mUIManager.GetTopActiveMessageBox()) box->Close();
        SubmitAction(pending == Pending::Reset ? "reset" : "retry");
    }
    if (mLoadFailed) {
        DeltaTime::SetPaused(true);
        if (!mUIManager.GetTopActiveMessageBox()) {
            auto builder = GameMessageBox::Builder(Vector(550, 290)).Title("工坊暂时无法载入")
                .Message(mLoadError + "\n原档不会自动覆盖；选择新建时会先备份原档。");
            if (mResourcesReady) builder.Button("新建新版基地", Vector(0, 0), Vector(220, 50), 20, [this] { ConfirmReset(); });
            builder.Button("返回主菜单", Vector(0, 0), Vector(200, 50), 20, [this] { mPending = Pending::Back; }).Show();
        }
        RefreshTouchViewport();
        return;
    }
    if (mChoosingDifficulty) {
        if (!mUIManager.GetTopActiveMessageBox()) ChooseBaseDifficulty();
        RefreshTouchViewport();
        return;
    }
    if (mFirstVisit) {
        mFirstVisit = false;
        if (!TutorialSeen("practice:intro") && (!GameAPP::mAutoTestMode || TestDriver::GetInstance().WorkshopTutorials())) OpenPractice();
    }
    auto& catalogInput = GameAPP::GetInstance().GetInputHandler();
    if (catalogInput.IsKeyPressed(SDLK_ESCAPE) && inputDialog && inputDialog == mUIManager.GetTopActiveMessageBox()) {
        if (inputDialog == mErrorDialog.lock()) inputDialog->Close();
        else if (inputDialog == mCommissionsDialog) CloseCommissions();
        else if (inputDialog == mReasonDialog || inputDialog == mSignalDemo) inputDialog->Close();
        else if (inputDialog == mPracticeDialog) ClosePractice();
        else if (inputDialog == mGuide) CloseGuide();
        else if (inputDialog == mCleanupDialog) mCleanupDialog->Close();
        else if (inputDialog == mPipeMap || inputDialog == mEnemyPicker) inputDialog->Close();
        else if (inputDialog == mDesk) {
            if (mDeskPage == Desk::Unfinished) OpenDesk(Desk::Work);
            else CloseDesk();
        }
        else if (inputDialog == mMachineConfig) CloseMachineConfig();
        else if (inputDialog == mCatalog) CloseCatalog();
        else if (inputDialog == mPlantCatalog) ClosePlantCatalog();
        else if (inputDialog == mDismissibleDialog.lock()) {
            inputDialog->Close(); mDismissibleDialog.reset(); CancelTool();
        }
    }
    if (catalogInput.IsKeyPressed(SDLK_b) && !inputDialog && !mUIManager.GetTopActiveMessageBox()) { if (mFrontView) OpenPlantCatalog(); else OpenCatalog(); }
    const bool modal = inputDialog || mUIManager.GetTopActiveMessageBox();
    UpdatePractice();
    UpdateMaterialWarnings();
    if (modal) { CancelMapGesture(); ClearFrontPreview(); }
    if (catalogInput.IsKeyPressed(SDLK_SPACE) && !hadStandardDialog && World().State() != Workshop::Phase::Dead) Act("pause");
    if (!modal) {
        auto& input = GameAPP::GetInstance().GetInputHandler();
        if (input.IsKeyPressed(SDLK_ESCAPE) || input.IsMouseButtonPressed(SDL_BUTTON_RIGHT)) CancelTool();
        if (!mFrontView && input.IsKeyPressed(SDLK_g)) { OpenDesk(Desk::Work,true); return; }
        if (!mFrontView && input.IsKeyPressed(SDLK_p)) SelectTool(Tool::Power);
        if (!mFrontView && input.IsKeyPressed(SDLK_r)) RotateMachine(HoveredMachine());
        if (!UpdateViewportTouch()) {
            if (mFrontView) UpdateFrontInput();
            else UpdateFactoryInput();
        }
    }
    if (!ShouldPauseWorld()) {
        const float dt = DeltaTime::GetDeltaTime();
        if (World().State() == Workshop::Phase::Assault) {
            mVisualTime += dt;
            mWindRotorAngle = std::fmod(mWindRotorAngle + dt * (40 + World().UnitGeneration(Workshop::Machine::Windmill) * 6), 360.f);
        }
        mSaveClock += dt;
        if (mSaveClock >= kAutosaveSeconds) { mSaveClock = 0; SaveBase(); }
    }
    if (before != World().State()) SaveBase();
    if (waves != World().CompletedWaves()) mNotice = std::format("第 {} 波结束，留场 {} 只敌人，下波继续。", World().CompletedWaves(), std::accumulate(World().EnemyCounts().begin(), World().EnemyCounts().end(), 0));
    if (waves != World().CompletedWaves()) {
        if (IsCatalogOpen()) RefreshCatalog();
        if (mPlantCatalog && mPlantCatalog->IsActive()) RefreshPlantCatalog();
    }
    if (mMachineConfig && mMachineConfig->IsActive()) RefreshMachineConfig();
    RefreshCommissions();
    if (World().State() == Workshop::Phase::Dead && !mDeathShown) ShowDeath();
    CheckGuideUnlocks();
    // 入场迁移可能先于场景注册，保存失败统一等场景接管 UI 后再显示。
    if (mNotifyBaseSaveFailure || mNotifyTutorialSaveFailure) {
        if (const auto error = mErrorDialog.lock(); !error || !error->IsActive()) {
            std::string message = mNotifyBaseSaveFailure ? "基地保存失败。" : "";
            if (mNotifyTutorialSaveFailure) message += "教程记录保存失败。";
            ShowError(message + "请保留游戏窗口，检查磁盘空间和存档目录权限。", "保存失败");
            mNotifyBaseSaveFailure = mNotifyTutorialSaveFailure = false;
        }
    }
    RefreshTouchViewport();
    DeltaTime::SetPaused(ShouldPauseWorld());
    mPauseButton->SetText(mPaused ? "　继续" : "　暂停");
    mStartButton->SetEnabled(World().State() == Workshop::Phase::Planning);
    UpdateUpgradeControls();
    UpdateTooltip();
}

void WorkshopScene::BuildDrawCommands() {
    Scene::BuildDrawCommands();
    RegisterDrawCommand("WorkshopBackground", [this](Graphics* g) {
        if (mFrontView) Sprite(g, "IMAGE_BACKGROUND_DAY", -250, -50, 1880, 720);
    }, LAYER_BACKGROUND - 1);
    RegisterDrawCommand("WorkshopIceTrails", [this](Graphics* g) {
        if (mFrontView && !mLoadFailed) mBoard->DrawIceTrails(g);
    }, LAYER_BACKGROUND + 1);
    RegisterDrawCommand("ParticleSystem", [this](Graphics* g) {
        if (auto* particles = GetParticleSystem(); mFrontView && particles) particles->DrawFrom(LAYER_UI);
    }, LAYER_EFFECTS);
    RegisterDrawCommand("Workshop", [this](Graphics* g) { DrawWorkshop(g); }, LAYER_UI - 1);
    RegisterDrawCommand("WorkshopInteraction", [this](Graphics* g) { DrawInteraction(g); DrawFrontOverlay(g); DrawToolbarIcons(g); DrawBreachNotice(g); }, LAYER_UI + 4000);
    RegisterDrawCommand("WorkshopTooltip", [this](Graphics* g) { if (!IsCatalogOpen()) DrawTooltip(g); }, LAYER_UI + 5000);
}

/** 使用墙钟延迟显示：暂停施工时仍可阅读功能，状态内容从正式模型实时生成。 */
void WorkshopScene::UpdateTooltip() {
    const bool fingerInspect = TouchControls() && mMapFingers.size() == 1 && mLeftPending
        && !mLeftPanning && mTool == Tool::Inspect && mFrontTool == FrontTool::Inspect;
    if (TouchControls() && !fingerInspect) { mTooltipLines.clear(); mHoverKey = -1; return; }
    if ((mGuide && mGuide->IsActive()) || (mMachineConfig && mMachineConfig->IsActive())) { mTooltipLines.clear(); mHoverKey = -1; return; }
    if (!IsCatalogOpen() && ((mLeftPending && !fingerInspect) || mMapDragging || mFrontTool != FrontTool::Inspect
        || mTool == Tool::Remove || mTool == Tool::WireA || mTool == Tool::WireB || mTool == Tool::Power)) {
        mTooltipLines.clear(); mHoverKey = -1; return;
    }
    int key = -1, index = -1;
    auto type = Workshop::Machine::Empty;
    const auto mouse = WorkshopPointer();
    const auto* hoveredShooter = mFrontView && !mUIManager.GetTopActiveMessageBox() ? FrontPlantAt(mouse) : nullptr;
    if (hoveredShooter) key = 1000 + hoveredShooter->mPlantID;
    if (IsCatalogOpen()) {
        for (size_t i = 0; i < mMachineButtons.size(); ++i) if (mMachineButtons[i]->IsHovered()) {
            type = static_cast<Workshop::Machine>(i + 1); key = 500 + static_cast<int>(i); break;
        }
    }
    if (!mFrontView && !mUIManager.GetTopActiveMessageBox()) {
        for (size_t i = 0; !fingerInspect && i < mRecentMachines.size(); ++i) if (mQuickButtons[i]->IsHovered()) {
            type = mRecentMachines[i]; key = 500 + static_cast<int>(type); break;
        }
        index = World().FootprintOwner(FactoryCellAt(mouse));
        if (index >= 0) {
            type = World().Cells()[index].type;
            if (type != Workshop::Machine::Empty) key = index;
        }
    }
    mTooltipLines.clear();
    if (type != Workshop::Machine::Empty && !World().Unlocked(type)) { mHoverKey = -1; return; }
    if (key != mHoverKey) { mHoverKey = key; mHoverStarted = SDL_GetTicks64(); }
    if (key < 0 || SDL_GetTicks64() - mHoverStarted < 300) return;
    const auto& info = Workshop::Describe(type);
    const int level = hoveredShooter ? hoveredShooter->GetWorkshopUpgradeLevel() : index >= 0 ? World().Cells()[index].level : 1;
    const int baseCost = hoveredShooter ? FrontPlantCost(hoveredShooter) : info.cost;
    std::vector<std::string> lines;
    if (hoveredShooter) {
        const auto* definition = Workshop::FindPlant(hoveredShooter->mPlantType);
        lines = {definition ? definition->name : "前线植物", definition ? definition->Role() : "",
            std::format("生命 {}/{} · 格位 {},{}", hoveredShooter->mPlantHealth, hoveredShooter->mPlantMaxHealth, hoveredShooter->mRow + 1, hoveredShooter->mColumn + 1)};
        if (definition && definition->type == PlantType::PLANT_THREEPEATER)
            lines.push_back(Workshop::Text("tooltip.heavy_threepeater"));
        else if (definition && definition->type == PlantType::PLANT_GATLINGPEA)
            lines.push_back(Workshop::Text("tooltip.heavy_gatling"));
        else if (definition && definition->type == PlantType::PLANT_MENDINGCOTTON)
            lines.push_back(Workshop::Text("tooltip.emergency_cotton"));
        else if (const auto* squash = dynamic_cast<const Squash*>(hoveredShooter)) {
            const std::string_view state = squash->GetSquashStateName();
            if (state == "WAITING_FOR_KIT") lines.push_back(Workshop::Text("tooltip.spring_squash.wait"));
            else if (state == "REARMING") lines.push_back(Workshop::FormatText("tooltip.spring_squash.rearm", squash->GetRearmSeconds()));
        }
        else if (definition && definition->type == PlantType::PLANT_DEEPWINTERMELON)
            lines.push_back(Workshop::FormatText("tooltip.deep_wintermelon", static_cast<const MelonPult*>(hoveredShooter)->GetDeepMelonCharge() + 1, Workshop::DeepMelonCycle));
        else if (definition && definition->ammo != Workshop::Ammo::Count)
            lines.push_back(Workshop::FormatText("tooltip.ammo_cost", Workshop::AmmoName(static_cast<int>(definition->ammo))));
        if (definition && definition->upgrades) {
            const auto* melon = dynamic_cast<const MelonPult*>(hoveredShooter);
            const float baseInterval = melon ? melon->GetShootInterval() : Workshop::ShooterCooldowns[0];
            lines.push_back(std::format("Lv.{} · 约 {:.1f} 秒/次 · 点击选中升级", level,
                baseInterval * Workshop::ShooterCooldowns[level - 1] / Workshop::ShooterCooldowns[0]));
            if (level < Workshop::MaxUpgradeLevel) lines.push_back(std::format("下一级：约 {:.1f} 秒/次",
                baseInterval * Workshop::ShooterCooldowns[level] / Workshop::ShooterCooldowns[0]));
        }
        if (const auto* elite = dynamic_cast<const EliteScaredyShroom*>(hoveredShooter)) {
            lines.push_back(std::format("当前伤害 {} · 间隔 {:.2f} 秒", elite->GetCurrentPuffDamage(), elite->GetShootIntervalMilliseconds() / 1000.0f));
            lines.push_back(Workshop::Text("tooltip.elite_scaredy"));
        }
        if (const auto* nut = dynamic_cast<const IceStorageNut*>(hoveredShooter)) {
            lines.push_back(nut->GetManualAbilityDescription()); lines.push_back(Workshop::Text("tooltip.ice_nut"));
        }
    } else {
        lines = {std::string(info.name) + (Workshop::CanUpgradeMachine(type) ? " · Lv." + std::to_string(level) : "")
            + " · 建造 " + std::to_string(World().BuildCost(type)) + " 阳光", info.Description()};
        if (type == Workshop::Machine::Solar)
            lines.push_back(Workshop::FormatText("tooltip.solar", World().SolarProduction()));
        if (Workshop::IsArtillery(type)) {
            const auto& spec = Workshop::Support(type);
            const bool rail = type == Workshop::Machine::Railgun;
            lines.push_back(std::format("全厂同时在场 {} / {} 台",World().BuiltCount(type),info.buildLimit));
            lines.push_back(std::format("基础伤害 {}{} · {:.2f} kWh · 每台冷却 {:.0f} 秒",
                rail ? Workshop::RailgunDamage : Workshop::MortarDamage,rail ? "" : " / 只",spec.kwh,spec.cooldown));
        }
        if (type == Workshop::Machine::Grower)
            lines.push_back("产速：" + MachineEffect(type, level, World().CompletedWaves()) + std::format("；消耗：{:.0f} 阳光/颗", Workshop::GrowEnergy));
        else if (type == Workshop::Machine::Cooler) {
            lines.push_back("加工：" + MachineEffect(type, level, World().CompletedWaves()));
            lines.push_back(World().CompletedWaves() >= 8 ? Workshop::Text("tooltip.cooler.melon") : Workshop::Text("tooltip.cooler.pea"));
        } else if (type == Workshop::Machine::SporeGrower || type == Workshop::Machine::MelonGrower)
            lines.push_back("产速：" + MachineEffect(type, level, World().CompletedWaves()) + std::format("；每份消耗 {:g} 阳光", type == Workshop::Machine::SporeGrower ? Workshop::SporeEnergy : Workshop::MelonEnergy));
        else if (type == Workshop::Machine::Recycler) lines.push_back("加工：" + MachineEffect(type, level, World().CompletedWaves()) + "；每份残骸获得5阳光");
        else if (type == Workshop::Machine::Solar) lines.push_back("产能：" + MachineEffect(type, level, World().CompletedWaves()) + "；全基地共享");
        else if (info.capacity > 0) lines.push_back(std::format("输送：每 {:.2f} 秒至多 1 颗", Workshop::TransportPeriod));
        if (info.capacity > 0) lines.push_back("内部容量：" + std::to_string(Workshop::Capacity(type, level)) + " 颗");
        if (const float watts = Workshop::RatedPower(type, level); watts > 0) {
            lines.push_back(std::format("加工用电 {:.1f} · 待机 {:.1f} · ", watts, watts * Workshop::StandbyPowerRatio)
                + (World().Unlocked(Workshop::Machine::Switch) ? "手动或配电箱关闭为0" : "手动关闭为0"));
            if (index >= 0) lines.push_back(std::format("此刻需求 {:.1f} · 本机加工速度 {:.0f}%", World().MachinePower(index), World().MachineSpeed(index) * 100));
            else lines.push_back(std::format("接普通支路满负荷时，全厂预估产速 {:.0f}%", World().PowerAfterBuild(type).speed * 100));
        }
        if (index >= 0) {
            lines.push_back("状态：" + World().Status(index));
            if (Workshop::HasDirectionalOutput(type)) {
                lines.push_back(std::string("出料方向：") + Workshop::DirectionName(World().Cells()[index].direction));
                lines.push_back(World().InspectOutput(index).message);
                if (type == Workshop::Machine::Splitter) lines.push_back("分支：" + World().InspectOutput(index, true).message);
                lines.push_back(Workshop::Text("tooltip.rotate"));
            }
            const auto& cell = World().Cells()[index];
            const auto warning = World().MaterialWarning(index);
            if (!warning.empty()) lines.push_back(warning);
            if (info.capacity > 0) {
                std::string inventory = "库存：";
                for (int a = 0; a < Workshop::ItemCount; ++a) if (cell.Inventory(static_cast<Workshop::Ammo>(a)) > 0)
                    inventory += std::string(Workshop::AmmoName(a)) + " " + std::to_string(cell.Inventory(static_cast<Workshop::Ammo>(a))) + "  ";
                lines.push_back(cell.TotalStock() > 0 ? inventory : "库存：空");
            }
            if (type == Workshop::Machine::Counter) lines.push_back(std::string("计量：")
                + std::array<const char*, 3>{"A 口从假变真", "来源机器的实际产出", "来源机器的实际出库/发射"}[static_cast<int>(cell.counterMode)] + "，B 口为真时清零");
            if (Workshop::IsFieldDevice(type)) {
                if (type != Workshop::Machine::ChargeProbe) {
                    std::string target = std::format("第 {} 路",World().ActiveRoute(index)+1);
                    if (type == Workshop::Machine::HeavyProbe || type == Workshop::Machine::Railgun)
                        target += std::string(" · ") + Workshop::EnemyName(cell.field.enemies[World().ActivePlan(index)]);
                    if (type == Workshop::Machine::ShockMortar) target += std::format(" · 至少覆盖 {} 只",cell.setting);
                    if (Workshop::UsesPlantSlot(type) || type == Workshop::Machine::Proximity) {
                        const auto* plant = Workshop::FindPlant(static_cast<PlantType>(cell.field.species));
                        if (!plant || type != Workshop::Machine::HealthProbe) target += std::format(" · 第 {} 列",cell.field.column+1);
                        if (plant) target += std::string(" · ")+plant->name;
                        else if (Workshop::UsesPlantSlot(type)) target += cell.field.shell ? " · 南瓜" : " · 内层";
                    }
                    lines.push_back(target);
                }
                if (Workshop::IsSupport(type) && !Workshop::IsArtillery(type)) {
                    const auto& spec = Workshop::Support(type);
                    lines.push_back(std::format("每次 {:.2f} kWh · 单台冷却 {:.0f} 秒",spec.kwh,spec.cooldown));
                }
            }
            if (type == Workshop::Machine::EnemySensor) lines.push_back(std::format("监视路线敌人达到 {} 只时输出真", cell.setting));
            if (type == Workshop::Machine::Cooler) lines.push_back(cell.recipe == 1 ? "当前配方：冰瓜" : "当前配方：寒冰豌豆");
            if (type == Workshop::Machine::SalvagePort || type == Workshop::Machine::Recycler)
                lines.push_back(std::format("待提取残骸 {}；本波掉落 {}/40", World().PendingScrap(), World().WaveScrap()));
            if (type == Workshop::Machine::Feeder || type == Workshop::Machine::Cannon || type == Workshop::Machine::EnemySensor || Workshop::IsStockSensor(type))
                lines.push_back(std::string(type == Workshop::Machine::EnemySensor || Workshop::IsStockSensor(type) ? "监视路线：第 " : "目标路线：第 ") + std::to_string(World().ActiveRoute(index) + 1) + " 路");
            if (type == Workshop::Machine::Store || type == Workshop::Machine::Feeder || type == Workshop::Machine::Cannon || type == Workshop::Machine::Counter || Workshop::IsStockSensor(type) || type == Workshop::Machine::Splitter)
                lines.push_back(std::string(Workshop::IsStockSensor(type) ? "检测弹种：" : type == Workshop::Machine::Counter ? "计量弹种：" : type == Workshop::Machine::Splitter ? "右侧筛选：" : "弹种筛选：") + Workshop::AmmoName(World().ActiveFilter(index)));
            if ((Workshop::IsLogic(type) || Workshop::HasSignalInput(type, 0) || Workshop::HasSignalInput(type, 1)) && !PausedSignalHint().empty()) lines.push_back(PausedSignalHint());
            if (Workshop::HasSelectionInput(type)) lines.push_back((World().Unlocked(Workshop::Machine::Switch) ? Workshop::PortLabel(cell, 1) + "；" : std::string()) + "当前方案 " + std::to_string(World().ActivePlan(index) + 1) + "，双击打开配置。" );
            if (type == Workshop::Machine::Splitter) lines.push_back(cell.strictSplit ? Workshop::Text("tooltip.splitter.strict") : World().Unlocked(Workshop::Machine::Switch) ? Workshop::Text("tooltip.splitter.circuits") : Workshop::Text("tooltip.splitter.normal"));
            if (type == Workshop::Machine::Counter) lines.push_back(std::format("当前批次 {} / {}；{}", cell.count, cell.setting, cell.counterOutput == Workshop::CounterOutput::Hold ? "达标保持" : "每批翻转"));
            if (type == Workshop::Machine::Cannon) lines.push_back(std::format("充能 {:.1f}/12秒 · 每轮3发 · 不限台数", cell.clock));
        } else if (!World().Unlocked(type)) lines.push_back("解锁：守住第 " + std::to_string(info.unlockWave) + " 波");
        if (Workshop::CanUpgradeMachine(type) && level < Workshop::MaxUpgradeLevel)
            lines.push_back("下一级：" + MachineEffect(type, level + 1, World().CompletedWaves()));
    }
    if ((hoveredShooter && Workshop::FindPlant(hoveredShooter->mPlantType) && Workshop::FindPlant(hoveredShooter->mPlantType)->upgrades) || (!hoveredShooter && Workshop::CanUpgradeMachine(type))) {
        if (level < Workshop::MaxUpgradeLevel)
            lines.push_back(std::format("升级需 {} 阳光，守住第 {} 波开放", Workshop::UpgradeCost(baseCost, level), Workshop::UpgradeWaves[level]));
        else lines.push_back("已满级（3 级）");
    }
    auto& graphics = GameAPP::GetInstance().GetGraphics();
    for (const auto& text : lines) {
        std::string line;
        for (size_t pos = 0; pos < text.size();) {
            const auto first = static_cast<unsigned char>(text[pos]);
            const size_t length = first < 128 ? 1 : first < 224 ? 2 : first < 240 ? 3 : 4;
            const auto next = text.substr(pos, length);
            if (!line.empty() && graphics.MeasureTextWidth(line + next, ResourceKeys::Fonts::FONT_FZCQ, 16) > 350) {
                mTooltipLines.push_back(line); line.clear();
            }
            line += next; pos += length;
        }
        if (!line.empty()) mTooltipLines.push_back(line);
    }
    const float height = 22.0f * static_cast<float>(mTooltipLines.size()) + 20;
    mTooltipPosition.x = mouse.x + 390 < SCENE_WIDTH ? mouse.x + 16 : mouse.x - 386;
    mTooltipPosition.y = mouse.y + height + 20 < SCENE_HEIGHT ? mouse.y + 18 : mouse.y - height - 12;
    mTooltipPosition.x = std::clamp(mTooltipPosition.x, 8.0f, 722.0f);
    mTooltipPosition.y = std::max(8.0f, mTooltipPosition.y);
}

void WorkshopScene::DrawTooltip(Graphics* g) {
    if (mTooltipLines.empty() || (mUIManager.GetTopActiveMessageBox() && !IsCatalogOpen())) return;
    const float x = mTooltipPosition.x, y = mTooltipPosition.y;
    const float height = 22.0f * static_cast<float>(mTooltipLines.size()) + 20;
    g->FillRect(x + 4, y + 4, 370, height, glm::vec4(0, 0, 0, 105));
    g->FillRect(x, y, 370, height, glm::vec4(38, 43, 32, 245));
    g->DrawRect(x, y, 370, height, kGold);
    for (size_t i = 0; i < mTooltipLines.size(); ++i)
        Text(mTooltipLines[i], x + 10, y + 10 + static_cast<float>(i) * 22, 16, i == 0 ? kGold : glm::vec4(239, 235, 204, 255));
}

void WorkshopScene::DrawMachine(Graphics* g, int index, float x, float y) {
    const bool running = World().Cells()[index].type == Workshop::Machine::Reactor ? World().ReactorAt(index).power > 0 : World().Enabled(index);
    DrawMachineVisual(g, World().Cells()[index], x, y, mMapZoom, running, true);
    if (World().Cells()[index].type != Workshop::Machine::Reactor) return;
    const auto& r = World().ReactorAt(index);
    if (r.wreck) {
        g->DrawTexture(ResourceManager::GetInstance().GetTexture(ResourceKeys::Particles::PARTICLE_BLASTMARK, false),
            x+6, y+9, 91, 46, 0, glm::vec4(76,69,59,230));
        if (const float remaining = World().ReactorShockRemaining(index); remaining > 2.5f) {
            const float t = (4.f-remaining)/1.5f, size = 40.f+75.f*t;
            g->DrawTexture(ResourceManager::GetInstance().GetTexture(ResourceKeys::Particles::PARTICLE_EXPLOSIONCLOUD, false),
                x+50-size/2, y+18-size*.65f, size, size, 0, glm::vec4(255,215-56*t,145,255*(1-t)));
        }
    }
}

void WorkshopScene::DrawMachineVisual(Graphics* g, const Workshop::Cell& cell, float x, float y,
    float displayScale, bool enabled, bool details) {
    if (cell.type == Workshop::Machine::Empty) return;
    // 按最终屏幕字号生成字形，避免先生成小字再随地图放大；总览省略难读的细项。
    const auto label = [g, displayScale](const std::string& value, float px, float py, int size) {
        g->PushTransform(); g->Translate(px, py); g->Scale(1 / displayScale, 1 / displayScale);
        Text(value, 0, 0, std::max(10, static_cast<int>(std::lround(size * displayScale))), kGold);
        g->PopTransform();
    };
    using M = Workshop::Machine;
    if (Workshop::IsPowerFacility(cell.type)) {
        auto sprite = [&](const char* key, float dx, float dy, float width, float height, float angle = 0.f, float light = 255.f) {
            g->DrawTexture(ResourceManager::GetInstance().GetTexture(key, false), x + dx, y + dy,
                width, height, angle, glm::vec4(light, light, light, 255));
        };
        const bool running = details && enabled && cell.powerSource == Workshop::MainPowerSource && cell.manual && World().State() == Workshop::Phase::Assault;
        if (cell.type == M::Battery) {
            sprite("IMAGE_WORKSHOP_POWER_BATTERY", -3, 3, 57, 49);
            const float fill = details && cell.powerSource == Workshop::MainPowerSource ? static_cast<float>(World().StoredElectricity() / World().StorageCapacity()) : 0;
            g->FillRect(x + 26, y + 35 - 12 * fill, 4, 12 * fill, glm::vec4(255, 183, 44, 255));
        } else if (cell.type == M::Photovoltaic) {
            sprite("IMAGE_WORKSHOP_POWER_PV", -5, 10, 61, 36, 0, running ? 170 + 85 * World().UnitGeneration(cell.type) / 24 : 255);
        } else if (cell.type == M::Windmill) {
            sprite("IMAGE_WORKSHOP_POWER_MAST", 10, 14, 29, 40);
            const bool left = mBoard->GetWindDirection() == WindDirection::TOWARD_HOUSE;
            sprite("IMAGE_WORKSHOP_POWER_VANE", left ? 4.f : 27.f, 14, 19, 13, left ? 180.f : 0.f);
            sprite("IMAGE_WORKSHOP_POWER_ROTOR", 3, -3, 44, 44, running ? mWindRotorAngle : 0);
        } else {
            sprite("IMAGE_WORKSHOP_POWER_REACTOR", -2, 1, 113, 55);
            if (running) for (int i = 0; i < 3; ++i) {
                const float t = std::fmod(mVisualTime * .65f + i / 3.f, 1.f);
                g->FillCircle(x + 32 + 4 * t, y + 6 - 9 * t, 1.2f + t * 3, glm::vec4(244, 241, 211, 110 * (1 - t)));
            }
        }
        return;
    }
    const bool logic = Workshop::IsLogic(cell.type);
    const glm::vec4 metal = logic ? glm::vec4(57, 78, 77, 255) : glm::vec4(106, 116, 91, 255);
    g->FillRect(x + 4, y + 5, 47, 48, glm::vec4(34, 43, 30, 200));
    g->FillRect(x + 2, y + 2, 47, 48, metal);
    g->DrawRect(x + 3, y + 3, 45, 46, glm::vec4(179, 188, 141, 255));
    for (float dx : {6.0f, 44.0f}) for (float dy : {6.0f, 45.0f})
        g->FillCircle(x + dx, y + dy, 1.5f, glm::vec4(211, 211, 169, 255));
    if (Workshop::IsFieldDevice(cell.type)) { DrawDevice(g,cell,x,y,details); return; }
    if (cell.type == M::WellPump) {
        const glm::vec4 iron(49,81,86,255), aqua(111,205,203,255);
        g->FillRect(x+7,y+37,37,6,iron); g->FillRect(x+14,y+17,13,21,iron);
        g->FillCircle(x+20,y+16,8,iron); g->FillCircle(x+20,y+16,3,aqua);
        g->FillRect(x+25,y+21,14,5,iron); g->FillRect(x+35,y+22,4,9,iron);
        g->DrawLine(x+8,y+9,x+36,y+16,aqua); g->FillCircle(x+37,y+34,2,aqua);
    } else if (cell.type == M::Solar) PlantIcon(g, true, x + 10, y + 7, 29, 34);
    else if (cell.type == M::PowerBox) {
        g->FillRect(x + 9, y + 9, 32, 30, glm::vec4(55, 69, 86, 255));
        g->DrawRect(x + 9, y + 9, 32, 30, kGold);
        DrawUtilityIcon(g, "power", x + 17, y + 12, 20);
        for (int n = 0; n < 3; ++n) g->DrawLine(x + 12, y + 34 + n * 2, x + 38, y + 34 + n * 2, kGold);
    }
    else if (cell.type == M::Grower || cell.type == M::PressureGrower || cell.type == M::SporeGrower || cell.type == M::MelonGrower || cell.type == M::RepairAssembler) {
        g->FillRect(x + 10, y + 11, 30, 25, glm::vec4(63, 64, 35, 255));
        if (cell.type == M::PressureGrower) {
            g->DrawRect(x + 8, y + 9, 34, 29, glm::vec4(255, 177, 66, 255));
            for (int pipe = 0; pipe < 3; ++pipe) g->FillRect(x + 11 + pipe * 12, y + 3, 5, 8, glm::vec4(166, 115, 60, 255));
        }
        DrawItemIcon(g, Workshop::ProducedItem(cell.type), x + 15, y + 15, 20);
        g->FillRect(x + 9, y + 38, 32 * std::min(1.0f, cell.clock / Workshop::ProductionPeriod(cell.type, cell.level)), 3, kGold);
    } else if (cell.type == M::Cooler) {
        g->FillRect(x + 8, y + 10, 34, 28, glm::vec4(68, 126, 142, 255));
        g->DrawRect(x + 8, y + 10, 34, 28, glm::vec4(173, 231, 239, 255));
        DrawItemIcon(g, cell.recipe == 1 ? Workshop::Ammo::IceMelon : Workshop::Ammo::Ice, x + 16, y + 13, 19);
        g->FillRect(x + 9, y + 36, 32 * std::min(1.0f, cell.clock / Workshop::ProductionPeriod(cell.type, cell.level)), 3, glm::vec4(150, 234, 255, 255));
    } else if (cell.type == M::Belt || cell.type == M::Splitter) {
        g->FillRect(x + 8, y + 9, 34, 30, glm::vec4(43, 46, 38, 255));
        for (int n = 0; n < 5; ++n) {
            const float offset = std::fmod(n * 7.0f + mVisualTime * (enabled ? 13 : 0), 34.0f);
            if (cell.direction % 2 == 0) g->DrawLine(x + 8 + offset, y + 10, x + 8 + offset, y + 37, metal);
            else g->DrawLine(x + 9, y + 9 + offset * 0.85f, x + 40, y + 9 + offset * 0.85f, metal);
        }
        Arrow(g, x + 25, y + 23, cell.direction, kGold);
        if (cell.type == M::Splitter) Arrow(g, x + 35, y + 33, (cell.direction + 1) % 4, kGold);
    } else if (cell.type == M::Store) {
        g->FillRect(x + 10, y + 11, 30, 27, glm::vec4(149, 108, 53, 255));
        for (int n = 0; n < 4; ++n) g->DrawLine(x + 11, y + 12 + n * 8, x + 39, y + 12 + n * 8, kInk);
        g->DrawRect(x + 10, y + 11, 30, 27, kGold);
    } else if (cell.type == M::SalvagePort || cell.type == M::Recycler) {
        g->FillRect(x + 9, y + 10, 32, 27, glm::vec4(92, 72, 56, 255));
        DrawItemIcon(g, Workshop::Ammo::Scrap, x + 14, y + 12, 23);
        if (cell.type == M::Recycler) label("+5", x + 13, y + 28, 11);
        else Arrow(g, x + 37, y + 27, cell.direction, kGold);
    } else if (cell.type == M::Feeder) {
        DrawUtilityIcon(g, "magazine", x + 12, y + 9, 28);
        Arrow(g, x + 9, y + 19, 0, kGold);
        const int plan = cell.inputs[1] >= 0 ? static_cast<int>(World().Cells()[cell.inputs[1]].signal) : cell.plan;
        if (details && displayScale >= 0.85f) label(std::to_string((plan ? cell.route2 : cell.route) + 1) + "路", x + 14, y + 30, 12);
    } else if (cell.type == M::Cannon) {
        const float recoil = cell.volleyRemaining > 0 && cell.volleyClock > .1f ? 2.0f : 0;
        DrawPlantPicture(g, PlantType::PLANT_COBCANNON, x + 6 - recoil, y + 7, 39, 29);
        const int plan = cell.inputs[1] >= 0 ? static_cast<int>(World().Cells()[cell.inputs[1]].signal) : cell.plan;
        DrawItemIcon(g, (plan ? cell.filter2 : cell.filter) == static_cast<int>(Workshop::Ammo::IceMelon) ? Workshop::Ammo::IceMelon : Workshop::Ammo::Melon, x + 32, y + 8, 13);
        g->FillRect(x + 8, y + 43, 34 * cell.clock / Workshop::CannonChargeSeconds, 3, kGold);
    } else {
        const char* glyph = cell.type == M::And ? "&" : cell.type == M::Or ? "OR" : cell.type == M::Xor ? "!=" : cell.type == M::Not ? "!"
            : cell.type == M::Latch ? "M" : cell.type == M::Timer ? "T" : cell.type == M::EnemySensor ? "Z"
            : cell.type == M::StockSensor ? "#" : cell.type == M::Counter ? "N"
            : cell.type == M::DelayRelay ? "D" : cell.type == M::Pulse ? "P" : cell.type == M::StockRegulator ? "H" : "I/O";
        label(glyph, x + 13, y + 12, 21);
        if (cell.type == M::Counter && details && displayScale >= 0.85f) label(std::to_string(cell.count), x + 13, y + 34, 10);
        g->FillCircle(x + 40, y + 11, 4, cell.signal ? glm::vec4(131, 255, 93, 255) : glm::vec4(32, 43, 36, 255));
    }
    if (!logic && cell.type != M::Solar) {
        int icon = 0;
        for (int a = 0; a < Workshop::ItemCount && icon < 2; ++a) if (cell.Inventory(static_cast<Workshop::Ammo>(a)) > 0)
            DrawItemIcon(g, static_cast<Workshop::Ammo>(a), x + 3 + icon++ * 12, y + 37, 11);
        if (details && displayScale >= 0.85f) label(std::to_string(cell.TotalStock()), x + 28, y + 37, 11);
        if (Workshop::HasDirectionalOutput(cell.type)) {
            Arrow(g, x + 42, y + 54, cell.direction, glm::vec4(24, 37, 24, 255));
            Arrow(g, x + 42, y + 52, cell.direction, kGold);
        }
    }
    if (!logic && !enabled && cell.type != M::Splitter)
        g->FillCircle(x + 41, y + 12, 4, glm::vec4(225, 92, 70, 255));
    if (details && Workshop::CanUpgradeMachine(cell.type) && displayScale >= 0.85f) {
        g->FillRect(x + 26, y + 2, 23, 14, glm::vec4(42, 49, 32, 235));
        label("L" + std::to_string(cell.level), x + 29, y + 3, 11);
    }
}

void WorkshopScene::DrawFront(Graphics* g) {
    for (int row = 0; row < Workshop::Rows; ++row) {
        const auto& lane = World().Lanes()[row];
        const int enemies = World().EnemyCounts()[row];
        if (!mFrontView) {
            continue; // 工厂视图由整行弹仓按钮显示库存，扩大点击面积。
        }
        const float y = kFrontY + row * kFrontRowHeight;
        g->FillRect(12, y + 4, 195, 98, glm::vec4(232, 220, 168, 238));
        Text(std::format("第{}路 · 敌{} · 仓{}/80", row + 1, enemies, lane.TotalStock()), 25, y + 8, 13);
        Text(std::format("普{} 冰{} 孢{} 瓜{} 冻{} 修{}", lane.ammo, lane.iceAmmo, lane.Inventory(Workshop::Ammo::Spore), lane.Inventory(Workshop::Ammo::Melon), lane.Inventory(Workshop::Ammo::IceMelon), lane.Inventory(Workshop::Ammo::RepairKit)), 25, y + 27, 10, kGreen);
        const auto* selected = SelectedFrontPlant();
        const Zombie* elite = nullptr;
        if (World().CompletedWaves() + 1 >= Workshop::EliteContractWave && enemies > 0) {
            const auto priority = [](const Zombie* z) {
                return std::pair{z->GetInterruptibleSpecialActionRemaining() <= 0, z->GetPosition().x};
            };
            mBoard->mEntityRegistry.ForEachZombieInRow(row, [&](Zombie* z) {
                if (z->IsMindControlled() || !Workshop::FindElite(z->mZombieType)) return;
                // 即将发动的工具优先于常规生命条，同状态下优先靠近房屋的一只。
                if (!elite || priority(z) < priority(elite)) elite = z;
            });
        }
        if (const float cut = World().SupplyCutRemaining(row); cut > 0) {
            Text(std::format("停补 {:.1f}s · 仍可用库存", cut), 25, y + 43, 12, glm::vec4(165, 42, 20, 255));
        } else if (elite && (!selected || selected->mRow != row || elite->GetInterruptibleSpecialActionRemaining() > 0)) {
            const auto red = glm::vec4(154, 46, 23, 255);
            Text(EliteStatus(*elite), 25, y + 43, 12, red);
            if (GameAPP::GetInstance().mShowZombieHP) {
                const float health = static_cast<float>(elite->mBodyHealth + elite->mShieldHealth)
                    / std::max(1, elite->mBodyMaxHealth + elite->mShieldMaxHealth);
                g->FillRect(25, y + 60, 166, 4, glm::vec4(110, 89, 60, 130));
                g->FillRect(25, y + 60, 166 * health, 4, red);
            }
        } else if (selected && selected->mRow == row) {
            const auto* info = Workshop::FindPlant(selected->mPlantType);
            Text(info ? info->name : "植物", 25, y + 42, 13, kGreen);
            Text(std::format("HP {}", selected->mPlantHealth), 123, y + 44, 10);
        } else Text(World().FocusedLane(row) ? "主攻路线 · 优先补弹" : "点击格子种植 / 选择", 25, y + 43, 12,
            World().FocusedLane(row) ? glm::vec4(171, 61, 29, 255) : kGreen);
        if (World().FocusedLane(row)) g->DrawRect(12, y + 4, 195, 98, glm::vec4(197, 76, 32, 255));

    }
}

/** 原画中央 x=16..84%、y=20..88% 为净空地面；九片映射保持外围木棚与花盆的比例。 */
void WorkshopScene::DrawFactoryMap(Graphics* g) {
    g->FillRect(kGridX, kGridY, kViewW, kViewH, glm::vec4(90, 110, 57, 255));
    g->PushClipRect(static_cast<int>(kGridX), static_cast<int>(kGridY), static_cast<int>(kViewW), static_cast<int>(kViewH));
    g->PushTransform();
    g->Translate(kGridX + mMapOffset.x, kGridY + mMapOffset.y);
    g->Scale(mMapZoom, mMapZoom);
    const auto* texture = ResourceManager::GetInstance().GetTexture(ResourceKeys::Textures::IMAGE_BACKGROUND_WORKSHOP_GARDEN, false);
    const float width = World().Columns() * kCellW, height = World().FactoryRows() * kCellH;
    const float scale = 640.0f / (texture->width * 0.68f);
    const float sx[]{0, texture->width * 0.16f, texture->width * 0.84f, static_cast<float>(texture->width)};
    const float sy[]{0, texture->height * 0.20f, texture->height * 0.88f, static_cast<float>(texture->height)};
    const float dx[]{-sx[1] * scale, 0, width, width + (sx[3] - sx[2]) * scale};
    const float dy[]{-sy[1] * scale, 0, height, height + (sy[3] - sy[2]) * scale};
    for (int row = 0; row < 3; ++row) for (int col = 0; col < 3; ++col)
        g->DrawTextureRegion(texture, sx[col], sy[row], sx[col + 1] - sx[col], sy[row + 1] - sy[row],
            dx[col], dy[row], dx[col + 1] - dx[col], dy[row + 1] - dy[row]);
    const int hover = mMapDragging || mLeftPanning || mUIManager.GetTopActiveMessageBox() ? -1
        : World().FootprintOwner(FactoryCellAt(WorkshopPointer()));
    for (int row = 0; row < World().FactoryRows(); ++row) for (int col = 0; col < World().Columns(); ++col) {
        const int index = Workshop::FactoryIndex(row, col);
        const float x = col * kCellW, y = row * kCellH;
        if ((row + col) % 2) g->FillRect(x, y, kCellW, kCellH, glm::vec4(40, 55, 24, 18));
        const int owner = World().FootprintOwner(index);
        const bool dimmed = mTool == Tool::ChooseReactor && !World().Cells()[owner].IsScheduledReactor();
        if (!dimmed && owner == hover) g->FillRect(x, y, kCellW, kCellH, glm::vec4(255, 242, 153, 65));
        DrawMachine(g, index, x + 7, y + 3);
        if (dimmed) g->FillRect(x, y, kCellW, kCellH, glm::vec4(28, 39, 35, 112));
    }
    for (int row = 0; row <= World().FactoryRows(); ++row)
        g->DrawLine(0, row * kCellH, width, row * kCellH, glm::vec4(40, 55, 24, 170));
    for (int col = 0; col <= World().Columns(); ++col)
        g->DrawLine(col * kCellW, 0, col * kCellW, height, glm::vec4(40, 55, 24, 170));
    if (!mTracedWire && (mTool == Tool::WireA || mTool == Tool::WireB || (mTool == Tool::Inspect && !PowerLayerVisible())))
        for (int i = 0; i < Workshop::CellCount; ++i) for (int port = 0; port < 2; ++port) {
            const int source = World().Cells()[i].inputs[port]; if (source < 0 || !ShowWire(source, i, port)) continue;
            const float x = Workshop::FactoryColumn(i) * kCellW + 18 + port * 28;
            const float y = Workshop::FactoryRow(i) * kCellH + 12;
            DrawSignalWire(g, Vector(Workshop::FactoryColumn(source) * kCellW + 32, Workshop::FactoryRow(source) * kCellH + 12),
                Vector(x, y), port, World().Cells()[source].signal, Workshop::ReadsQuantity(World().Cells()[i], port));
        }
    for (int index : {mSelected, mWireSource}) if (index >= 0) {
        const float x = Workshop::FactoryColumn(index) * kCellW, y = Workshop::FactoryRow(index) * kCellH;
        const float footprint = World().Cells()[index].type == Workshop::Machine::Reactor ? 2 * kCellW : kCellW;
        g->DrawRect(x + 1 / mMapZoom, y + 1 / mMapZoom, footprint - 2 / mMapZoom, kCellH - 2 / mMapZoom, kGold);
    }
    if (mTool == Tool::ChooseReactor) {
        const float pixel = 1 / mMapZoom;
        for (int i = 0; i < Workshop::CellCount; ++i) {
            if (!World().Cells()[i].IsScheduledReactor()) continue;
            const float x = (Workshop::FactoryColumn(i)) * kCellW, y = (Workshop::FactoryRow(i)) * kCellH;
            g->FillRect(x, y, 2 * kCellW, kCellH, glm::vec4(255, 210, 68, 55));
            g->DrawRect(x, y, 2 * kCellW, kCellH, kInk);
            for (int edge = 1; edge <= 3; ++edge) {
                const float inset = edge * pixel;
                g->DrawRect(x + inset, y + inset, 2 * kCellW - 2 * inset, kCellH - 2 * inset, kGold);
            }
        }
    }
    const int preview = BuildPreviewIndex();
    if (preview >= 0) {
        const float x = Workshop::FactoryColumn(preview) * kCellW, y = Workshop::FactoryRow(preview) * kCellH;
        const bool valid = World().CanBuild(preview, mBuildType, mDirection);
        if (World().FootprintOwner(preview) == preview && World().Cells()[preview].type == Workshop::Machine::Empty) {
            Workshop::Cell ghost; ghost.type = mBuildType; ghost.direction = mDirection;
            DrawMachineVisual(g, ghost, x + 7, y + 3, mMapZoom, true, false);
        }
        const auto color = valid ? glm::vec4(106, 225, 98, 255) : glm::vec4(244, 88, 65, 255);
        const float footprint = mBuildType == Workshop::Machine::Reactor ? 2 * kCellW : kCellW;
        g->FillRect(x, y, footprint, kCellH, glm::vec4(color.r, color.g, color.b, 42));
        for (int edge = 0; edge < 3; ++edge)
            g->DrawRect(x + edge / mMapZoom, y + edge / mMapZoom, footprint - edge * 2 / mMapZoom, kCellH - edge * 2 / mMapZoom, color);
    }
    g->PopTransform(); g->PopClipRect();
}

void WorkshopScene::DrawFactoryPanel(Graphics* g) {
    g->FillRect(803, 128, 284, 450, glm::vec4(232, 220, 168, 255));
    Text("建造与控制", 815, 129, 16, kGreen);
    Text(std::format("{}×{} · {:.0f}%", World().Columns(), World().FactoryRows(), mMapZoom * 100), 942, 131, 13, kGreen);
    DrawQuickBuild(g);
    if (mSelected >= 0) {
        const auto& cell = World().Cells()[mSelected];
        Text(std::string(Workshop::Describe(cell.type).name) + (Workshop::CanUpgradeMachine(cell.type) ? " Lv." + std::to_string(cell.level) : ""), 815, 320, 16, kGreen);
        const auto warning = World().MaterialWarning(mSelected);
        g->PushClipRect(813, 342, 265, 20);
        Text(warning.empty() ? World().Status(mSelected) : "来料/设置不匹配 · 双击查看", 815, 342, 13, warning.empty() ? kInk : glm::vec4(170,57,27,255));
        g->PopClipRect();
    } else {
        Text("单击选择 · 双击配置", 815, 323, 16, kGreen);
        Text(TouchControls() ? "长按看详情 · 单指拖图 · 双指缩放" : "R 旋转 · 按住左键拖图", 815, 347, 13);
    }
    DrawFront(g);
}

int WorkshopScene::DrawReactorAlert(Graphics* g, int right) const {
    const auto alert = World().ReactorAlert();
    if (alert.empty()) return right;
    const int width = static_cast<int>(std::ceil(g->MeasureTextWidth(alert, ResourceKeys::Fonts::FONT_FZCQ, 15))) + 16;
    const int left = right - width;
    g->FillRect(left, 576, width, 23, glm::vec4(104, 51, 32, 255));
    Text(alert, left + 8, 578, 15, kGold);
    return left - 4;
}

/** 两个视图都常驻展示基地生命。剩余格数和数字在色觉差异下仍可辨认。 */
void WorkshopScene::DrawBaseHealth(Graphics* g, float x, float y, float width) const {
    const int health = World().Health();
    const glm::vec4 panel = health <= 1 ? glm::vec4(127, 39, 34, 255) : glm::vec4(69, 60, 42, 255);
    const glm::vec4 filled = health <= 1 ? glm::vec4(255, 198, 122, 255) : glm::vec4(153, 215, 129, 255);
    g->FillRect(x, y, width, 24, panel);
    Text(Workshop::FormatText("base.health", health, Workshop::BaseMaxHealth), x + 6, y + 2, 16, glm::vec4(255, 246, 215, 255));
    for (int i = 0; i < Workshop::BaseMaxHealth; ++i) {
        const float left = x + width - 6 - 12 * (Workshop::BaseMaxHealth - i);
        g->DrawRect(left, y + 7, 9, 10, glm::vec4(222, 209, 173, 255));
        if (i < health) g->FillRect(left + 1, y + 8, 7, 8, filled);
    }
}

/** 入侵发生后短暂提示原因，打开图册时使用弹窗上方的窄边。 */
void WorkshopScene::DrawBreachNotice(Graphics* g) const {
    if (mLoadFailed || World().Health() == 0 || SDL_GetTicks64() >= mBreachNoticeUntil) return;
    const bool modal = mUIManager.GetTopActiveMessageBox() != nullptr;
    const float y = modal ? 0.0f : (mFrontView ? 106.0f : kGridY + 6);
    const float height = modal ? 24.0f : 51.0f;
    const auto title = Workshop::FormatText("base.breach", World().Health(), Workshop::BaseMaxHealth);
    const auto& detail = Workshop::Text(World().Health() == 1 ? "base.critical" : "base.rule");
    const float width = std::max(g->MeasureTextWidth(title, ResourceKeys::Fonts::FONT_FZCQ, modal ? 16 : 20),
        g->MeasureTextWidth(detail, ResourceKeys::Fonts::FONT_FZCQ, 15)) + 34;
    const float x = (SCENE_WIDTH - width) / 2;
    g->FillRect(x, y, width, height, glm::vec4(118, 42, 30, 248));
    g->FillRect(x, y, 5, height, kGold);
    Text(title, x + 15, y + 2, modal ? 16 : 20, glm::vec4(255, 246, 215, 255));
    if (!modal) Text(detail, x + 15, y + 29, 15, kGold);
}

void WorkshopScene::DrawWorkshop(Graphics* g) {
    if (!mResourcesReady) return;
    if (!mFrontView) g->FillRect(0, 0, SCENE_WIDTH, SCENE_HEIGHT, glm::vec4(232, 220, 168, 255));
    g->FillRect(0, 0, 1100, mFrontView ? 44.0f : 124.0f, glm::vec4(232, 220, 168, 245));
    if (mDisplayedReactorFee > 0) {
        const float y = mStartButton->GetDrawBounds().y;
        const int shortfall = static_cast<int>(std::max(0.0, mDisplayedReactorFee - std::floor(World().Energy())));
        Text(std::format("核电需 {} 阳光", mDisplayedReactorFee), 208, y + 1, 14);
        Text(shortfall > 0 ? std::format("还缺 {} 阳光", shortfall) : "已备齐", 208, y + 18, 14,
            shortfall > 0 ? glm::vec4(152, 49, 26, 255) : kGreen);
    }
    if (mGridButton->IsEnabled()) {
        const float fill = static_cast<float>(World().StoredElectricity() / World().StorageCapacity());
        const auto bounds = mGridButton->GetDrawBounds();
        const float barY = bounds.y + bounds.h;
        const bool draining = World().State() == Workshop::Phase::Assault && World().RecentBalance() <= -.005;
        g->FillRect(bounds.x, barY, bounds.w, 3, glm::vec4(89, 84, 64, 255));
        g->FillRect(bounds.x, barY, bounds.w * fill, 3, fill < .1f || draining ? glm::vec4(196, 81, 42, 255) : kGreen);
    }
    const int wave = World().CompletedWaves() + 1;
    const int eliteCount = World().State() == Workshop::Phase::Planning
        ? World().ScheduledElites(wave, World().Tasks().ChallengeForWave(wave)).count : 0;
    if (mFrontView) {
        auto weather = WorkshopWeatherText() + " · " + World().AssaultStatus();
        if (eliteCount) weather += std::format(" · 精英{}只", eliteCount);
        g->FillRect(216, 81, 13 + g->MeasureTextWidth(weather, ResourceKeys::Fonts::FONT_FZCQ, 14), 22, glm::vec4(232, 220, 168, 235));
        Text(weather, 222, 83, 14, kGreen);
        g->FillRect(867, 44, 233, 44, glm::vec4(232, 220, 168, 238));
        Text(std::format("倍速 ×{:.1f}", DeltaTime::GetSelectedTimeScale()), 877, 59, 13, kGreen);
        g->FillRect(12, 46, 195, 44, glm::vec4(232, 220, 168, 238));
        DrawBaseHealth(g, 12, 46, 195);
        const char* status = World().State() == Workshop::Phase::Dead ? "已失守"
            : mSaveFailed ? "保存失败" : mPaused ? "暂停" : World().State() == Workshop::Phase::Assault ? "袭击中" : "准备中";
        Text(std::format("阳光 {} · 第{}波 {}", Workshop::CompactSun(World().Energy()), World().CompletedWaves() + 1,
            status), 18, 71, 13, kGreen);
        DrawFront(g); return;
    }
    Text(mChoosingDifficulty ? "戴夫工坊" : std::format("工坊 · {}", World().DifficultyName()), 20, 14, 25, kGreen);
    Text("阳光 " + Workshop::CompactSun(World().Energy()), 185, 19, 19);
    Text(std::format("采光 {:.1f}/秒 · 超6台×25%", World().SolarProduction()), 185, 40, 11, kGreen);
    DrawBaseHealth(g, 321, 5, 145);
    Text(Workshop::Text("base.rule_short"), 325, 32, 12, kInk);
    const auto phase = World().State();
    Text("第 " + std::to_string(World().CompletedWaves() + 1) + " 波 · "
        + (phase == Workshop::Phase::Assault ? "袭击中" : phase == Workshop::Phase::Dead ? "防线失守" : "准备中"), 475, 7, 17);
    Text(World().AssaultStatus(), 475, 30, 13, kGreen);
    Text(std::format("倍速 ×{:.1f}", DeltaTime::GetSelectedTimeScale()), 877, 99, 13, kGreen);
    if (const auto preview = World().NextThreatPreview(); preview.wave || eliteCount) {
        Text(eliteCount ? std::format("本波精英 {} 只", eliteCount) : std::format("第{}波预告", preview.wave), 655, 7, 12, kGreen);
        Text(!preview.wave ? "开波查看路线" : eliteCount ? std::format("{}波 {}", preview.wave, preview.names) : preview.names, 655, 27, 13, kGreen);
    }
    DrawFactoryMap(g);
    DrawArea(g);
    DrawFactoryPanel(g);
    const auto weather = WorkshopWeatherText();
    g->FillRect(17, 550, 12 + g->MeasureTextWidth(weather, ResourceKeys::Fonts::FONT_FZCQ, 13), 21, glm::vec4(241, 232, 193, 225));
    Text(weather, 22, 552, 13, kGreen);
    const int noticeRight = DrawReactorAlert(g, 796);
    g->PushClipRect(16, 580, noticeRight - 16, 20);
    const char* directions[]{"右", "下", "左", "上"};
    if (mTool == Tool::Build)
        Text(std::string("建造：") + Workshop::Describe(mBuildType).name + " · 朝" + directions[mDirection] + " · " + BuildPreviewReason(BuildPreviewIndex()), 20, 582, 13);
    else if (mTracedWire) {
        // 开关切换时保存提示会刷新 mNotice，查线两端和当前值必须始终留在画面上。
        const auto& wire = *mTracedWire;
        std::string line;
        if (wire.port >= 0 && !Workshop::ReadsQuantity(World().Cells()[wire.target], wire.port))
            line = std::string(Workshop::SignalName(World().Cells()[wire.source].signal)) + " · ";
        Text(line + WireDescription(wire) + " · " + mNotice, 20, 582, 13);
    }
    else Text(mNotice, 20, 582, 13);
    g->PopClipRect();
}

nlohmann::json WorkshopScene::Inspect() const {
    auto j = World().Inspect(); j["paused"] = mPaused; j["resourcesReady"] = mResourcesReady;
    j["orderSubmissions"] = mOrderSubmissions;
    j["foundrySubmissions"] = mFoundrySubmissions;
    j["breachNotice"] = !mLoadFailed && World().Health() > 0 && SDL_GetTicks64() < mBreachNoticeUntil;
    j["reactorAlert"] = World().ReactorAlert();
    j["displayedReactorFee"] = mDisplayedReactorFee;
    j["reactorAccidentTextures"] = ResourceManager::GetInstance().GetTexture(ResourceKeys::Particles::PARTICLE_EXPLOSIONCLOUD, false)
        && ResourceManager::GetInstance().GetTexture(ResourceKeys::Particles::PARTICLE_BLASTMARK, false);
    j["reactorDialTextures"] = ResourceManager::GetInstance().GetTexture("IMAGE_WORKSHOP_REACTOR_DIAL", false)
        && ResourceManager::GetInstance().GetTexture("IMAGE_WORKSHOP_REACTOR_NEEDLE", false);
    j["saveProtected"] = mLoadFailed; j["selected"] = mSelected;
    j["wireListOpen"] = mWireListDialog && mWireListDialog->IsActive();
    j["wireListSize"] = mListedWires.size(); j["wireListPage"] = mWirePage;
    if (mTracedWire) {
        j["wireTrace"] = {{"source", mTracedWire->source}, {"target", mTracedWire->target}, {"port", mTracedWire->port}};
        int visible = 0;
        for (int i = 0; i < Workshop::CellCount; ++i) {
            const auto& cell = World().Cells()[i];
            if (cell.powerSource != -1 && ShowWire(cell.powerSource, i, -1)) ++visible;
            for (int p = 0; p < 2; ++p) if (cell.inputs[p] >= 0 && ShowWire(cell.inputs[p], i, p)) ++visible;
        }
        j["wireTrace"]["visibleLinks"] = visible;
    }
    j["weatherText"] = WorkshopWeatherText();
    j["rain"] = static_cast<int>(mBoard->GetRainIntensity());
    j["typhoon"] = static_cast<int>(mBoard->GetTyphoonStrength());
    j["gridX"] = kGridX; j["gridY"] = kGridY; j["cellWidth"] = kCellW; j["cellHeight"] = kCellH;
    const auto probe = CellScreenCenter(4, 4);
    j["camera"] = {{"zoom", mMapZoom}, {"x", mMapOffset.x}, {"y", mMapOffset.y}, {"probeX", probe.x}, {"probeY", probe.y},
        {"probeCell", FactoryCellAt(probe)}, {"viewportX", kGridX}, {"viewportY", kGridY}, {"viewportWidth", kViewW}, {"viewportHeight", kViewH}};
    j["factoryTextureReady"] = ResourceManager::GetInstance().GetTexture(ResourceKeys::Textures::IMAGE_BACKGROUND_WORKSHOP_GARDEN, false) != nullptr;
    j["savePath"] = mSavePath;
    j["frontView"] = mFrontView;
    j["deskOpen"] = mDesk && mDesk->IsActive(); j["deskPage"] = static_cast<int>(mDeskPage);
    j["areaFirst"] = mAreaFirst; j["areaLast"] = mAreaLast;
    j["layoutSlots"] = GameAPP::GetInstance().mWorkshopLayouts;
    j["deskNotice"] = mDeskNotice;
    j["configNotice"] = mConfigNotice;
    j["bindingMachine"] = mBindingMachine;
    if (mDesk && mDesk->IsActive() && mDeskPage == Desk::Work) {
        const auto quote = World().BatchQuote(mAreaFirst,mAreaLast,mUpgradeChoice);
        j["quote"] = {{"cost",quote.cost},{"count",quote.count},{"skipped",quote.skipped},{"error",quote.error}};
    }
    if (mDesk && mDesk->IsActive() && mDeskPage == Desk::Unfinished) {
        j["unfinished"] = {{"count",mUnfinishedMachines.size()},{"page",mUpgradePage},{"visible",nlohmann::json::array()}};
        for (int row = 0; row < kUpgradeRows; ++row)
            if (mDeskControls.at("desk_locate_"+std::to_string(row))->IsEnabled())
                j["unfinished"]["visible"].push_back(mUnfinishedMachines.at(mUpgradePage*kUpgradeRows+row));
    }
    if (!mFrontView && mSelected >= 0)
        j["selectedVisible"] = IsCellVisible(Workshop::FactoryRow(mSelected), Workshop::FactoryColumn(mSelected));
    j["frontTool"] = static_cast<int>(mFrontTool); j["frontBuildType"] = static_cast<int>(mFrontBuildType);
    j["plantCatalogOpen"] = mPlantCatalog && mPlantCatalog->IsActive();
    j["guideOpen"] = mGuide && mGuide->IsActive(); j["guideSeenWave"] = mGuideSeenWave;
    j["commissionsOpen"] = mCommissionsDialog && mCommissionsDialog->IsActive();
    j["tutorialsSeen"] = GameAPP::GetInstance().mWorkshopTutorialsSeen;
    j["gridOpen"] = mGridDialog && mGridDialog->IsActive(); j["powerGuideSeen"] = mPowerGuideSeen;
    j["signalDemoOpen"] = mSignalDemo && mSignalDemo->IsActive();
    if (mSignalDemo && mSignalDemo->IsActive())
        j["signalDemo"] = {{"a",mDemoInputs[0]},{"b",mDemoInputs[1]},{"receiver",Workshop::Describe(mDemoReceiver).key}};
    j["practiceOpen"] = mPracticeDialog && mPracticeDialog->IsActive();
    j["practiceLessons"] = nlohmann::json::array();
    for (int i = 0; i < Workshop::Practice::LessonCount; ++i) if (World().CompletedWaves() >= Workshop::Practice::UnlockWave(i)) j["practiceLessons"].push_back(i);
    j["practice"] = mPractice ? mPractice->Inspect() : nlohmann::json(nullptr);
    j["pausedSignalHint"] = PausedSignalHint();
    if (mGuide && mGuide->IsActive() && !mGuideTopics.empty()) {
        j["practiceEntryLabel"] = PracticeEntryLabel(mGuideTopics[mGuidePage]);
        j["recommendedPractice"] = RecommendedPracticeLesson(mGuideTopics[mGuidePage]);
    }
    j["reasonOpen"] = mReasonDialog && mReasonDialog->IsActive();
    if (mSelected >= 0) j["selectedReasons"] = World().Explain(mSelected);
    j["powerDemo"] = mPowerDemo ? mPowerDemo->Inspect() : nlohmann::json(nullptr);
    j["guideTopics"] = mGuideTopics; j["guidePage"] = mGuidePage; j["guideUnlockWave"] = mGuideUnlockWave;
    j["guideTopic"] = mGuideTopics.empty() ? -1 : mGuideTopics[mGuidePage];
    j["materialWarnings"] = mMaterialWarnings; j["materialNoticeCount"] = mMaterialNoticeCount;
    j["solarProduction"] = World().SolarProduction();
    j["visibleControls"] = nlohmann::json::array();
    for (const auto* key : {"start", "expand", "rotate_tool", "configure_tool", "disconnect_tool", "sidebar_config", "front_ability", "front_auto"})
        if (auto button = GetControlButton(key); button && !button->IsSkipDraw()) j["visibleControls"].push_back(key);
    j["configControls"] = nlohmann::json::array();
    for (const auto& [key, button] : mConfigControls) if (button->IsEnabled()) j["configControls"].push_back(key);
    j["configOpen"] = mMachineConfig && mMachineConfig->IsActive(); j["configMachine"] = mConfigMachine;
    j["enemyPicker"] = mEnemyPicker && mEnemyPicker->IsActive();
    if (mPipeMap && mPipeMap->IsActive()) j["pipeMapPump"] = mPipeMapPump;
    j["wireToolsVisible"] = mWireAButton && !mWireAButton->IsSkipDraw();
    j["frontColumns"] = Workshop::FrontColumns;
    j["threats"] = nlohmann::json::array();
    for (const auto& threat : Workshop::Threats) j["threats"].push_back({{"wave", threat.wave}, {"name", threat.name}});
    for (const auto& elite : Workshop::Elites) if (elite.debut) j["threats"].push_back({{"wave", elite.debut}, {"name", elite.name}});
    j["tool"] = static_cast<int>(mTool); j["toolName"] = ToolName();
    j["touchControls"] = TouchControls(); j["continuousTouch"] = mContinuousTouch;
    j["draggingMap"] = mMapDragging || mLeftPanning; j["leftGesturePending"] = mLeftPending;
    j["hoveredMachine"] = HoveredMachine(); j["wireSource"] = mWireSource;
    if (const int hovered = HoveredMachine(); hovered >= 0) {
        const auto output = World().InspectOutput(hovered);
        j["hoverOutput"] = {{"target", output.target}, {"ready", output.ready}, {"message", output.message}};
    } else j["hoverOutput"] = nullptr;
    j["catalogOpen"] = IsCatalogOpen(); j["catalogCategory"] = mCatalogCategory;
    j["catalogPage"] = mCatalogPage; j["plantCatalogPage"] = mPlantCatalogPage;
    j["modalOpen"] = mUIManager.GetTopActiveMessageBox() != nullptr;
    j["effectivePaused"] = DeltaTime::IsPaused();
    if (mDeskDave && mDesk && mDesk->IsActive()) {
        j["deskDaveTrack"] = mDeskDave->GetCurrentTrackName();
        j["deskDaveFrame"] = mDeskDave->GetCurrentFrame();
    }
    j["selectedTimeScale"] = DeltaTime::GetSelectedTimeScale();
    j["uiButtonCount"] = mUIManager.GetButtonCount();
    j["buildType"] = mTool == Tool::Build ? Workshop::Describe(mBuildType).key : "empty";
    j["recentMachines"] = nlohmann::json::array();
    for (const auto type : mRecentMachines) j["recentMachines"].push_back(Workshop::Describe(type).key);
    const int preview = BuildPreviewIndex();
    j["buildPreview"] = {{"index", preview}, {"valid", preview >= 0 && World().CanBuild(preview, mBuildType, mDirection)},
        {"direction", mDirection}, {"reason", BuildPreviewReason(preview)}};
    j["nativeFrontline"] = true;
    j["nativePlants"] = nlohmann::json::array();
    j["nativePlantsByCell"] = nlohmann::json::object();
    j["nativePumpkinsByCell"] = nlohmann::json::object();
    j["selectedShooter"] = SelectedFrontPlant() ? mSelectedShooter : -1;
    j["upgradeEnabled"] = GetControlButton("upgrade") && GetControlButton("upgrade")->IsEnabled();
    j["nativeZombies"] = nlohmann::json::array();
    j["nativeZombiesByID"] = nlohmann::json::object();
    j["temporalAnchorCount"] = mBoard->GetTemporalAnchorCount();
    j["temporalAnchorTargetCount"] = mBoard->GetTemporalAnchorTargetCount();
    j["hasShootingAnimation"] = false;
    j["hasEatingZombie"] = false;
    j["hasDyingZombie"] = false;
    auto* particleSystem = GetParticleSystem();
    j["hasPeaHitParticles"] = particleSystem && particleSystem->GetEffectActiveParticleCount("PeaBulletHit") > 0;
    j["hasIceHitParticles"] = particleSystem && particleSystem->GetEffectActiveParticleCount("SnowPeaBulletHit") > 0;
    // 仅导出实绘结果。发射记录不能证明强制贴图已注册、命中特效已落到战场上。
    int fireQuads = 0;
    for (const auto& obj : GameObjectManager::GetInstance().GetAllGameObjects()) {
        if (!obj || !obj->IsActive() || obj->GetTag() != "FireballImpact") continue;
        const auto* effect = dynamic_cast<const AnimatedObject*>(obj.get());
        if (const auto anim = effect ? effect->GetAnimatorInternal() : nullptr) fireQuads += anim->GetLastRenderProbe().quadCount;
    }
    j["fireImpactQuads"] = fireQuads;
    for (const char* key : {"WorkshopRailImpact","WorkshopMortarBurst"}) {
        int count = 0, quads = 0;
        float width = 0, height = 0;
        if (particleSystem) for (const auto& effect : particleSystem->GetEffectsForTesting()) {
            if (!effect || effect->GetName() != key || !effect->GetActiveParticleCount()) continue;
            ++count;
            const auto probe = effect->GetLastRenderProbe();
            quads += probe.quadCount;
            width = std::max(width,probe.maxX - probe.minX);
            height = std::max(height,probe.maxY - probe.minY);
        }
        j["artilleryEffects"][key] = {{"count",count},{"quads",quads},{"width",width},{"height",height}};
    }
    if (mConfigMachine >= 0 && Workshop::IsArtillery(World().Cells()[mConfigMachine].type))
        j["artilleryCoverage"] = mBoard->WorkshopArtilleryCoverage(mConfigMachine);
    j["hasChilledZombie"] = false;
    for (int id : mBoard->mEntityRegistry.GetAllPlantIDs()) {
        const auto* p = mBoard->mEntityRegistry.GetPlant(id);
        if (p && p->IsActive()) {
            const auto* shooter = dynamic_cast<const Shooter*>(p);
            const std::string headTrack = shooter && shooter->GetHeadAnimator() ? shooter->GetHeadAnimator()->GetCurrentTrackName() : "";
            if (headTrack.starts_with("anim_shooting")) j["hasShootingAnimation"] = true;
            const int level = p->GetWorkshopUpgradeLevel();
            nlohmann::json plant{{"id", id}, {"row", p->mRow}, {"column", p->mColumn}, {"hp", p->mPlantHealth}, {"maxHp", p->mPlantMaxHealth}, {"shadow", p->GetShadow() != nullptr}, {"headTrack", headTrack},
                {"level", level}, {"type", static_cast<int>(p->mPlantType)}, {"ice", p->mPlantType == PlantType::PLANT_SNOWPEA}, {"baseCooldown", Workshop::ShooterCooldowns[level - 1]}};
            if (const auto* shell = dynamic_cast<const PumpkinShell*>(p)) plant["damageStage"] = shell->GetDamageStage();
            if (p->mPlantType == PlantType::PLANT_GATLINGPEA) {
                nlohmann::json extra; p->SaveExtraData(extra);
                plant["reservedShots"] = extra.value("workshopReservedShots", 0);
            }
            if (const auto* elite = dynamic_cast<const EliteScaredyShroom*>(p)) {
                plant["fearState"] = elite->GetFearStateName();
                plant["growthProgressTenths"] = elite->GetGrowthProgressTenths();
            }
            if (const auto* squash = dynamic_cast<const Squash*>(p)) {
                plant["springState"] = squash->GetSquashStateName();
                const auto* body = p->GetAnimatorInternal()->GetTrackImageOverride("Squash_body");
                plant["springExtended"] = body && body == ResourceManager::GetInstance().GetTexture("IMAGE_SPRINGSQUASH_BODY", false);
                plant["springCompressed"] = body && body == ResourceManager::GetInstance().GetTexture("IMAGE_SPRINGSQUASH_COMPRESSED", false);
            }
            if (p->mPlantType == PlantType::PLANT_DEEPWINTERMELON) {
                plant["deepMelonCharge"] = static_cast<const MelonPult*>(p)->GetDeepMelonCharge();
                const auto* payload = p->GetAnimatorInternal()->GetTrackImageOverride("Melonpult_mellon");
                plant["crystalPayload"] = payload && payload == ResourceManager::GetInstance().GetTexture("IMAGE_DEEPWINTERMELON_CHARGED", false);
            }
            if (p->mPlantType == PlantType::PLANT_THREEPEATER || p->mPlantType == PlantType::PLANT_MAGNETSHROOM || p->mPlantType == PlantType::PLANT_MENDINGCOTTON) {
                nlohmann::json extra; p->SaveExtraData(extra); plant["extra"] = std::move(extra);
            }
            plant["attackMultiplier"] = p->GetAttackSpeedMultiplier();
            plant["retrofit"] = static_cast<int>(p->GetRetrofit());
            plant["controlRemaining"] = p->ControlRemaining();
            plant["controlCooldown"] = p->ControlCooldownLeft();
            j["nativePlants"].push_back(plant);
            const auto layer = p->mPlantType == PlantType::PLANT_PUMPKINSHELL ? "nativePumpkinsByCell" : "nativePlantsByCell";
            j[layer][std::to_string(p->mRow) + "_" + std::to_string(p->mColumn)] = plant;
        }
    }
    for (int id : mBoard->mEntityRegistry.GetAllZombieIDs()) {
        const auto* z = mBoard->mEntityRegistry.GetZombie(id);
        if (z && z->IsActive()) {
            if (z->IsEating()) j["hasEatingZombie"] = true;
            if (z->IsDying()) j["hasDyingZombie"] = true;
            if (z->GetCooldownTimer() > 0) j["hasChilledZombie"] = true;
            const auto animator = z->GetAnimatorInternal();
            nlohmann::json zombie{{"id", id}, {"type", static_cast<int>(z->mZombieType)}, {"row", z->mRow}, {"hp", z->mBodyHealth}, {"maxHp", z->mBodyMaxHealth}, {"helmetHp", z->mHelmHealth}, {"helmetMaxHp", z->mHelmMaxHealth}, {"shieldHp", z->mShieldHealth}, {"shieldMaxHp", z->mShieldMaxHealth}, {"moveSpeed", z->GetCurrentHorizontalMoveSpeed()}, {"chilled", z->GetCooldownTimer() > 0}, {"eating", z->IsEating()}, {"dying", z->IsDying()}, {"shadow", z->GetShadow() != nullptr},
                {"track", animator ? animator->GetCurrentTrackName() : ""}, {"tongue", animator && animator->GetTrackVisible("anim_tongue")}};
            zombie["frozenSeconds"] = z->GetFrozenTimer();
            zombie["buttered"] = z->IsButtered();
            zombie["drumStacks"] = z->GetDrumInspirationStacks();
            if (Workshop::FindElite(z->mZombieType)) {
                zombie["eliteStatus"] = EliteStatus(*z);
                zombie["animMultiplier"] = animator->GetExtraSpeedMultiplier();
                zombie["toolWarning"] = z->GetInterruptibleSpecialActionRemaining();
                zombie["toolVisible"] = animator->GetTrackFollowerVisible("anim_innerarm3", "workshop_tool");
                zombie["forksVisible"] = animator->GetTrackFollowerVisible("Zombie_zamboni_1", "forks");
                zombie["flameVisible"] = animator->GetTrackFollowerVisible("Zombie_gargantua_body1", "furnace_fire");
                const auto* giant = dynamic_cast<const WallBreakerZombie*>(z);
                const auto* truck = dynamic_cast<const ArmoredForkliftZombie*>(z);
                zombie["wear"] = giant ? giant->GetDamageStage() : truck ? truck->GetDamageStage() : WorkshopWorkerWear(*z);
                zombie["heat"] = z->GetControlImmunityTimeRemaining(ZombieControlEffect::SLOW);
                zombie["cap"] = animator->GetTrackFollowerVisible("anim_head1", "workshop_helmet");
                if (const auto* marshal = dynamic_cast<const LegionMarshalZombie*>(z)) {
                    zombie["banner"] = animator->GetTrackFollowerVisible("Zombie_body", "standard");
                    zombie["armor"] = animator->GetTrackFollowerVisible("Zombie_body", "cuirass");
                    zombie["order"] = static_cast<int>(marshal->Phase());
                    zombie["orderProgress"] = marshal->OrderProgress();
                    zombie["size"] = marshal->OrderSize();
                    zombie["dispatched"] = marshal->Dispatched();
                    zombie["orders"] = marshal->OrdersCompleted();
                }
            }
            if (const auto* guard = dynamic_cast<const PressureGuardZombie*>(z))
                zombie["pressureRangeVisible"] = guard->IsPressureRangeVisible();
            j["nativeZombies"].push_back(zombie);
            j["nativeZombiesByID"][std::to_string(id)] = std::move(zombie);
        }
    }
    j["nativeBulletCount"] = mBoard->mEntityRegistry.GetAllBulletIDs().size();
    j["nativeBullets"] = nlohmann::json::array();
    for (int id : mBoard->mEntityRegistry.GetAllBulletIDs()) if (const auto* bullet = mBoard->mEntityRegistry.GetBullet(id); bullet && bullet->IsActive())
        j["nativeBullets"].push_back({{"id", id}, {"row", bullet->mRow}, {"damage", bullet->GetBulletDamage()},
            {"enhanced",bullet->EnhancedWorkshopShot()}, {"heavy", bullet->IsWorkshopHeavyShot()}, {"flamed", bullet->IsWorkshopFlamedShot()}, {"deepFreeze", bullet->IsDeepFreezeShot()}, {"hitIDs", bullet->GetWorkshopHitZombieIDs()}});
    j["saveFailed"] = mSaveFailed;
    j["tooltipVisible"] = !mTooltipLines.empty();
    j["tooltipLines"] = mTooltipLines;
    return j;
}
