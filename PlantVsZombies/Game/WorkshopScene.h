#pragma once
#include "Scene.h"
#include "Workshop/WorkshopRoster.h"
#include "Workshop/WorkshopPractice.h"
#include <memory>
#include <optional>
#include <unordered_map>

class Board;
class Shooter;
class Animator;
class Plant;

/** 独立基地入口。工坊存档、解锁、暂停和败局检查点均不借用冒险状态。 */
class WorkshopScene : public Scene {
public:
    ~WorkshopScene() override;
    void OnEnter() override;
    void OnExit() override;
    void Update() override;
    /** UI 与 AutoTest 共用玩家事务入口；不提供任意设资源或跳进度的生产接口。 */
    bool Act(const std::string& action, int index = -1, const std::string& type = "", int value = 0);
    nlohmann::json Inspect() const;
    /** 写入基地。玩家主动保存时，即使上次也失败，仍提醒本次结果。 */
    bool SaveBase(bool explicitSave = false);
    bool ReloadBase();
    Board* GetBoard() const { return mBoard.get(); }
    std::shared_ptr<Button> GetControlButton(const std::string& action) const;
    std::shared_ptr<Button> GetMachineButton(Workshop::Machine type) const;
    bool IsCatalogOpen() const;
    /** 同一坐标变换供格位绘制、输入与 AutoTest 使用；返回逻辑画布坐标。 */
    Vector CellScreenCenter(int row, int column) const;
    bool IsCellVisible(int row, int column) const { return !mFrontView && FactoryCellAt(CellScreenCenter(row, column)) == Workshop::FactoryIndex(row, column); }

private:
    static constexpr float kGridX = 16, kGridY = 168; // 工厂视口起点，逻辑像素；上方保留工具状态条
    static constexpr float kViewW = 780, kViewH = 410; // 工厂视口尺寸，逻辑像素
    static constexpr float kCellW = 64, kCellH = 64; // 工厂世界格尺寸，像素
    enum class Tool { Inspect, Build, Remove, WireA, WireB, Power, ChooseReactor, Region, Paste, PickBox, ReturnAmmo };
    enum class FrontTool { Inspect, Plant, Remove, Bind };
    enum class Pending { None, Back, Reset, Retry };
    std::unique_ptr<Board> mBoard;
    Workshop::World& World() const;
    Workshop::Machine mBuildType = Workshop::Machine::Grower;
    Tool mTool = Tool::Inspect;
    Pending mPending = Pending::None;
    int mSelected = -1, mDirection = 0, mWireSource = -1;
    int mSelectedShooter = -1; // 稳定前线植物 ID，保留旧诊断字段名
    PlantType mFrontBuildType = PlantType::PLANT_PEASHOOTER;
    FrontTool mFrontTool = FrontTool::Inspect, mFrontPressTool = FrontTool::Inspect;
    Plant* mHeldPlantPreview = nullptr;
    Plant* mCellPlantPreview = nullptr;
    int mPlantPreviewCell = -1;
    float mMapZoom = 1.0f;
    Vector mMapOffset, mDragPoint;
    bool mMapDragging = false;
    bool mLeftPending = false, mLeftPanning = false, mSuppressGridUntilRelease = false;
    Vector mLeftStart, mLeftOffset;
    struct Finger { SDL_FingerID id; Vector point; Uint32 pressedAt; };
    std::vector<Finger> mMapFingers;
    bool mContinuousTouch = false;
    std::shared_ptr<Button> mTouchActionButton;
    int mPressCell = -1;
    Tool mPressTool = Tool::Inspect;
    int mLastMachineClick = -1;
    Uint64 mLastMachineClickAt = 0;
    Vector mLastMachineClickPoint;
    std::array<std::string, Workshop::CellCount> mMaterialWarnings;
    std::string mMaterialNotice;
    Uint64 mMaterialCheckAt = 0, mMaterialNoticeUntil = 0;
    int mMaterialNoticeCount = 0;
    std::array<int, static_cast<size_t>(Workshop::Machine::Count)> mBuildDirections{};
    bool mPaused = false, mDeathShown = false, mLoadFailed = false, mResourcesReady = false;
    std::array<int, 3> mOrderSubmissions{}; // 最近一帧实际提交的军令、铸门与令带数量
    std::array<int, 3> mFoundrySubmissions{}; // 抗寒热浪、落锤目标和喷火目标的实际提交数
    bool mChoosingDifficulty = false;
    bool mFirstVisit = false, mFrontView = false, mSaveFailed = false;
    float mTimeScaleBeforeWorkshop = 1.0f; // 进场前选定的倍速，仅本次工坊会话保留
    float mSaveClock = 0, mVisualTime = 0;
    int mLastBaseHealth = Workshop::BaseMaxHealth;
    Uint64 mBreachNoticeUntil = 0; // 非致命入侵提示的墙钟截止时间，毫秒，切换视图时保留
    std::string mSavePath, mNotice, mLoadError;
    bool mNotifyBaseSaveFailure = false, mNotifyTutorialSaveFailure = false;
    std::weak_ptr<GameMessageBox> mErrorDialog;
    int mHoverKey = -1;
    Uint64 mHoverStarted = 0;
    std::vector<std::string> mTooltipLines;
    Vector mTooltipPosition;
    std::vector<std::shared_ptr<Button>> mMachineButtons;
    std::shared_ptr<Button> mCatalogGuideButton;
    std::vector<std::shared_ptr<Button>> mMachineGuideButtons;
    std::shared_ptr<GameMessageBox> mCatalog;
    std::weak_ptr<GameMessageBox> mDismissibleDialog; // 仅帮助/重开确认可用 Esc 关闭，失败和坏档提示必须明确处理
    std::shared_ptr<Button> mCatalogButton, mCatalogPowerBoxButton;
    std::vector<std::shared_ptr<Button>> mQuickButtons;
    std::vector<Workshop::Machine> mRecentMachines{Workshop::Machine::Grower, Workshop::Machine::Belt, Workshop::Machine::Feeder, Workshop::Machine::Solar};
    int mCatalogCategory = 0, mCatalogPage = 0;
    std::string mCatalogNotice;
    std::vector<std::shared_ptr<Button>> mFactoryControls, mFrontControls;
    std::vector<std::shared_ptr<Button>> mQuotaButtons;
    std::shared_ptr<GameMessageBox> mPlantCatalog, mQuotaDialog;
    std::vector<std::shared_ptr<Button>> mPlantButtons;
    std::vector<std::shared_ptr<Button>> mPlantGuideButtons;
    std::shared_ptr<GameMessageBox> mGuide;
    std::shared_ptr<Button> mCommissionsButton;
    std::shared_ptr<GameMessageBox> mCommissionsDialog;
    std::uint64_t mDisplayedFirstOfferId = 0; // 同批报价一起刷新，用首条委托 ID 识别换批
    std::string mCommissionNotice;
    std::vector<int> mGuideTopics;
    int mGuidePage = 0, mGuideSeenWave = 0, mGuideUnlockWave = -1;
    std::shared_ptr<Button> mPlantCatalogButton, mFrontRemoveButton, mFrontUpgradeButton, mAbilityButton, mAutomaticButton;
    std::string mPlantCatalogNotice;
    int mPlantCatalogPage = 0;
    std::shared_ptr<GameMessageBox> mMachineConfig;
    std::unordered_map<std::string, std::shared_ptr<Button>> mConfigControls;
    int mConfigMachine = -1;
    std::shared_ptr<GameMessageBox> mEnemyPicker, mPipeMap;
    int mPipeMapPump = -1; // 水管图上的待选井，确认后才更改当前管路
    std::string mConfigNotice;
    std::shared_ptr<Button> mFitButton, mZoomInButton, mZoomOutButton, mSidebarConfigButton, mAllQuotasButton;
    std::shared_ptr<GameMessageBox> mCleanupDialog;
    std::shared_ptr<Button> mPauseButton, mStartButton;
    int mDisplayedReactorFee = 0; // 工厂和前线的开波提示共用，单位为阳光
    std::shared_ptr<Button> mGridButton;
    std::shared_ptr<Button> mPowerSourceButton, mPowerWireButton;
    std::shared_ptr<GameMessageBox> mGridDialog;
    bool mPowerGuideSeen = true;
    int mPowerDemoMode = 0;
    std::unique_ptr<Workshop::World> mPowerDemo;
    std::unique_ptr<Workshop::Practice> mPractice;
    std::shared_ptr<GameMessageBox> mPracticeDialog, mReasonDialog, mSignalDemo;
    std::array<bool,2> mDemoInputs{true,false}; // 演示独立于基地的两路输入，不进入存档
    Workshop::Machine mDemoReceiver = Workshop::Machine::Feeder;
    std::unordered_map<std::string, std::shared_ptr<Button>> mPracticeControls;
    std::unordered_map<std::string, Vector> mPracticeControlSizes;
    std::array<bool, Workshop::Practice::LessonCount> mPracticeFinished{};
    Uint64 mPracticeTickAt = 0;
    int mReasonPage = 0;
    std::shared_ptr<Button> mViewButton;
    std::shared_ptr<Slider> mSpeedSlider;
    std::shared_ptr<Button> mInspectButton, mRemoveButton, mWireAButton, mWireBButton;
    std::shared_ptr<Button> mRotateButton, mConfigButton, mDisconnectButton;

    void BuildDrawCommands() override;
    void UpdateAfterGameObjects() override;
    /** 合并手动暂停、标准确认框与终止状态，不把弹窗的临时暂停写入玩家选择。 */
    bool ShouldPauseWorld() const;
    bool SimulatesWorld() const override;
    void DrawGameObjects(Graphics* g) override;
    bool RebuildFrontline(const nlohmann::json& document);
    void CreateControls();
    enum class Desk { Work, Library, StoreLayout, Retrofit, ReturnAmmo, Remove, Unfinished };
    Desk mDeskPage = Desk::Work;
    std::shared_ptr<GameMessageBox> mDesk;
    std::shared_ptr<Button> mWorkshopDeskButton, mRetrofitButton;
    std::map<std::string, std::shared_ptr<Button>> mDeskControls;
    std::shared_ptr<Animator> mDeskDave;
    int mAreaFirst = -1, mAreaLast = -1, mRegionStart = -1;
    int mBindingMachine = -1, mReturnRow = -1, mOverwriteSlot = -1;
    Workshop::Ammo mReturnItem = Workshop::Ammo::Pea;
    Workshop::Layout mClipboard;
    // 方案库打开时只解析一次；施工时按落点和当前余额重新核价。
    struct LayoutPreview { Workshop::Layout plan; Workshop::Quote quote; };
    std::array<LayoutPreview, Workshop::LayoutSlots> mLayoutPreviews;
    Workshop::Batch mUpgradeChoice = Workshop::Batch::Maximize;
    static constexpr int kUpgradeRows = 6; // 未满级明细每页显示的机器数
    std::vector<int> mUnfinishedMachines; // 施工单暂停生产，明细页只保留选区内的工厂格索引
    int mUpgradePage = 0;
    std::string mDeskNotice;
    void OpenDesk(Desk page, bool whole = false);
    void DrawDesk(Graphics* g);
    void CloseDesk();
    void CompleteArea(int start, int end);
    void DrawArea(Graphics* g);
    void DeskAction(const std::string& action);
    void SetUpgradePage(int page);
    void FocusUpgradeMachine(int row);
    void DrawUpgradeList(Graphics* g);
    void SelectLayoutSlot(int slot);
    void SetConstructionTool(Tool tool);
    bool ConstructionClick(int index);
    void OpenEnemyPicker(int plan);
    void DrawArtilleryConfig(Graphics* g);
    void DrawFieldConfig(Graphics* g);
    void ChangeFieldTarget(int kind, int direction);
    void BeginFieldBinding();
    void DrawFieldIndicators(Graphics* g);
    void DrawDevice(Graphics* g, const Workshop::Cell& c, float x, float y, bool details);
    void LayoutWaveToolbar();
    void LocateScheduledReactors();
    void RequestWaveStart();
    void ConfirmReactorStart();
    void ChooseBaseDifficulty();
    std::shared_ptr<Button> MakeButton(const std::string& text, float x, float y, float w,
        std::function<void()> callback, float h = 30, int font = 16);
    void HandleGridClick(int index, Vector point);
    void HandleFrontClick(int cell, Vector point);
    /** 提交界面操作；失败时在当前面板之上说明原因，保留工具与选择。 */
    bool SubmitAction(const std::string& action, int index = -1, const std::string& type = "", int value = 0);
    void ShowError(const std::string& message, const std::string& title = "工坊提示");
    void ConfirmReset();
    bool OfferFieldGuide() const;
    void ShowHelp();
    void OpenPractice(int lesson = 0);
    /** 图解入口固定打开主题对应课程，其余主题明确标为基础练习。 */
    int RecommendedPracticeLesson(int topic) const;
    std::string PracticeEntryLabel(int topic) const;
    /** 指出准备期或暂停中显示的是上次信号结果；正常运行时为空。 */
    std::string PausedSignalHint() const;
    void ClosePractice();
    bool PracticeAction(const std::string& action, int value = -1);
    void UpdatePractice();
    void RefreshPractice();
    void DrawPractice(Graphics* g);
    /** 仅切换示例接收端和输入值，关闭后回到原配置或图解。 */
    void OpenSignalDemo(Workshop::Machine receiver);
    void DrawSignalDemo(Graphics* g);
    void OpenMachineReason(int index);
    void DrawMachineReason(Graphics* g, int index);
    static glm::vec4 SignalWireColor(int port, bool on = true);
    /** 计量线只读数量，用固定亮度和「A量」角标，忽略来源的真假值。 */
    void DrawSignalWire(Graphics* g, Vector from, Vector to, int port, bool on, bool measuring = false);
    void OpenPowerGrid();
    void DrawPowerGrid(Graphics* g);
    std::string WorkshopWeatherText() const;
    float mWindRotorAngle = 0;
    struct WireLink {
        bool operator==(const WireLink&) const = default;
        int source, target, port; // port 为 -1 时是电缆，0/1 为接收端 A/B
    };
    bool PowerLayerVisible() const;
    void OpenWireList();
    void FocusWire(int row);
    void CutWire(WireLink wire);
    void DrawWireList(Graphics* g);
    bool ShowWire(int source, int target, int port) const;
    std::string WireDescription(const WireLink& link) const;
    std::shared_ptr<Button> mTraceButton;
    std::shared_ptr<GameMessageBox> mWireListDialog;
    std::vector<WireLink> mListedWires;
    std::optional<WireLink> mTracedWire;
    int mWirePage = 0;
    std::string mWireNotice;
    void SelectPowerStation();
    void DrawPowerNetwork(Graphics* g);
    void HandlePowerClick(int index);
    void ResetPowerDemo(int mode);
    void DrawPowerDemo(Graphics* g);
    void OpenMachineConfig(int index);
    void CloseMachineConfig();
    void RefreshMachineConfig();
    void DrawMachineConfig(Graphics* g);
    void OpenPipeMap(int pipe);
    void DrawPipeMap(Graphics* g, int pipe);
    /** 在实际井格的左上角标注管号；工厂视图和选井地图共用。 */
    static void DrawWellMarker(Graphics* g, Vector pos, float size, bool firstPipe, bool secondPipe);
    void DrawProfileCards(Graphics* g);
    void UpdateMaterialWarnings();
    void DrawToolbarIcons(Graphics* g);
    void DrawUtilityIcon(Graphics* g, const std::string& action, float x, float y, float size);
    void OpenGuide(int topic = 0, std::vector<int> unlocks = {});
    void OpenCommissions();
    void OpenCommissionDetails(int index, bool active = false);
    void CloseCommissions();
    void RefreshCommissions();
    void DrawCommissions(Graphics* g);
    void CloseGuide(bool acknowledge = true);
    void RefreshGuide();
    void DrawGuide(Graphics* g);
    void CheckGuideUnlocks();
    /** 玩家级提示记录独立于基地重建、波前重试与教程书目录。 */
    bool TutorialSeen(const std::string& key) const;
    void RememberTutorials(const std::vector<std::string>& keys);
    void ImportLegacyTutorials();
    void DrawLockedItem(Graphics* g, float centerX, float top, float size);
    static std::string PlantPictureKey(PlantType type);
    void DrawPlantPicture(Graphics* g, PlantType type, float x, float y, float w, float h);
    void ShowDeath();
    void DrawWorkshop(Graphics* g);
    void DrawBaseHealth(Graphics* g, float x, float y, float width) const;
    void DrawBreachNotice(Graphics* g) const;
    /** 靠底栏右端绘制核电告警，返回左侧操作提示可用区域的右边界（逻辑像素）。 */
    int DrawReactorAlert(Graphics* g, int right) const;
    void DrawMachine(Graphics* g, int index, float x, float y);
    /** 地图实体、建造预览与展板共用机器外观；details 只控制运行标注，不改变造型。 */
    void DrawMachineVisual(Graphics* g, const Workshop::Cell& cell, float x, float y,
        float displayScale, bool enabled, bool details);
    void DrawMachineImage(Graphics* g, Workshop::Machine type, float x, float y, float scale, int direction = 0);
    void OpenCatalog();
    void CloseCatalog(bool cancelTool = true);
    void RefreshCatalog();
    void DrawCatalog(Graphics* g);
    void DrawQuickBuild(Graphics* g);
    void RememberMachine(Workshop::Machine type);
    int BuildPreviewIndex() const;
    std::string BuildPreviewReason(int index) const;
    void DrawFront(Graphics* g);
    void SetFrontView(bool front);
    void UpdateTooltip();
    void DrawTooltip(Graphics* g);
    void SelectBuild(Workshop::Machine type);
    Plant* SelectedFrontPlant() const;
    Plant* FrontPlantAt(Vector point) const;
    int FrontCellAt(Vector point) const;
    void CreateFrontControls();
    void UpdateFrontInput();
    /** 绘制前按最终相机定位原生预览；它们不进入基地存档或战斗注册表。 */
    void UpdateFrontPreview(Graphics* g);
    void ClearFrontPreview();
    void SelectFrontPlant(PlantType type);
    void OpenPlantCatalog();
    /** 翻页只移动命中框与可见按钮，图册索引保持植物表身份。 */
    void RefreshPlantCatalog();
    void ClosePlantCatalog(bool cancel = true);
    void DrawPlantCatalog(Graphics* g);
    void DrawFrontOverlay(Graphics* g);
    void OpenAmmoQuotas(int row);
    void ConfirmCargoCleanup();
    void DrawAmmoQuotas(Graphics* g, int row);
    void DrawItemIcon(Graphics* g, Workshop::Ammo item, float x, float y, float size);
    void UpdateUpgradeControls();
    void FitFactory();
    void ZoomFactory(float zoom, Vector anchor, Vector translation = {});
    void ClampFactoryCamera();
    Vector FactoryPoint(Vector screen) const;
    int FactoryCellAt(Vector screen) const;
    void UpdateFactoryInput();
    void RefreshTouchViewport();
    bool UpdateViewportTouch();
    /** 单指长按原位改造时只查价，按 SDL 毫秒时钟判断，暂停和倍速不改变手势。 */
    bool IsUpgradeQuoteHold(Uint32 now) const;
    void BeginGridPress(Vector point);
    void MoveGridPress(Vector point, float threshold);
    void EndGridPress(Vector point);
    bool TouchControls() const;
    bool ContinuousTool() const;
    Vector WorkshopPointer() const;
    bool IsFactoryPointer(Vector point) const;
    int HoveredMachine() const;
    void SelectTool(Tool tool);
    void CancelTool();
    void CancelMapGesture();
    void RotateMachine(int target);
    const char* ToolName() const;
    std::string WireHint(int index) const;
    void DrawInteraction(Graphics* g);
    void DrawFactoryMap(Graphics* g);
    void DrawFactoryPanel(Graphics* g);
};
