# 视觉验证与卡牌输入

按当前任务读取命中段落，各专项只在对应机制受影响时适用；流程与审批遵循 [技能入口](../SKILL.md) 和 [AGENTS.md](../../../../AGENTS.md)。

## 按改动范围选择验证

### 站位+影子截图校对

（新增植物或改变站位、影子时）：临时脚本把新植物与小喷菇/向日葵种同一行，截图比脚底基线。先从原版实现/画面确认该品种是否有影子；原版不画影子的品种即使是陆生植物也要在 `SetupPlant()` 显式 `RemoveShadow()`，并断言 `hasShadow=false`，不能因落在草地就沿用基类默认影子。需要影子时再校对两套独立坐标：**本体 = gamedata.json 的 offset**（改无需重编译）；**影子 = 代码里 `GetShadow()->SetOffset(...)`**（改要重编译）。C# `DrawShadow` 的 `num2/num3` 是最终局部落点，不是相对本项目阴影默认值的增量：例如花盆为 `Y=51-5=46` 且 1:1，不能误写成 `28-5` 或继续套纵向 0.75 压缩；除状态探针外必须以截图确认肉眼可见。抄同类植物的值大概率不准。

   花盆这类承载植物还要让上层本体与落点预览共同消费一个 5px 视觉抬升常量，逻辑位置/碰撞箱不变；上层存在时暂停花盆 idle，移除或台风换格/读档后按当前 Cell 派生状态恢复。台风必须遍历同格全部活跃层（当前含 `under + normal + pumpkin + overlay`）作为一个组合移动、丢失或受阻，不能只搬顶层。
   植物若有阵风插值、水面浮动等动态位移，收口成**不含品种静态 offset 的公共视觉锚点**：本体=`锚点+gamedata offset`，影子=`锚点+shadow offset`，禁止影子退回裸 `Transform` 而漏掉动态量。专项在同步截图后导出 `ShadowComponent` 最近实际提交的中心，并用**同一绘制帧**的 Animator render base 减 gamedata offset 得到锚点再断言；不要在截图后的下一逻辑帧重算正弦锚点，否则会产生亚像素相位差假失败。最后跨两个动画相位读图确认共同移动。
   屋顶等非水平网格中，阵风换格或其他格间动画必须从源/目标 `Board::GetCellCenterPosition` 插值完整二维视觉锚点，不能只改 X 后继续沿用源格 Y；逻辑 `row/column` 与 `mVisualOffset` 仍分离。格内植物保持离散格中心，横跨多列的火焰/范围视觉则按每个分段 X 单独查询坡面。禁止给通用 `Transform` 自动消费坡面，以免污染飞行物、UI 和其他地图。
   卡槽/选卡卡图由 `Card::DrawPlantImage` 独立绘制，不能为缩卡图去改 gamedata `scale`（那会改草坪本体）。需要品种特例时在通用卡图倍率上追加独立倍率，并从既有卡图矩形中心缩放，避免向左上角漂移；用实际卡槽截图验收。
   卡牌状态与槽下菜单若用比例字体显示可变短标签（如 `0/I/II/III`），必须用 `Graphics::MeasureTextWidth` 按当前字号和 letterbox 口径真实测宽后在各自布局矩形内居中；禁止按字符数分组手调 X，否则同组内不同字形宽度仍会肉眼错位。
   若卡槽本身承载“下一株”的玩法设置（方向、模式等），权威状态直接放在该 `Card`，卡面图标/箭头等提示和预览都实时消费同一状态，种植成功时再复制到实体；之后改卡不能追溯已落地实例。卡片和实体分别保存各自状态，旧档给中性默认。右键切换必须先于通用右键取消选择消费，并允许冷却中的卡修改。AutoTest 连续合成点击时，`click` 完成只代表松开事件已入队；移动鼠标或断言选中前至少留一个真实输入处理帧，否则松开会在新坐标结算而丢失点击。
   图鉴/选卡卡片用 `GetIsInChooseCardUI()` 表示非实战上下文，这些场景可以没有 `CardSlotManager`。实战 Card 在转入卡槽时由 GameScene 独占的 manager 直接绑定非拥有引用，退出/清槽时先解绑；`Card::Draw` 只有在具体实战卡面确实需要 `Board`（当前为活动路灯花状态）且该标志为 false 时才查询 manager。禁止恢复每帧扫描 GameObject/组件表的服务定位。专项从主菜单走真实点击进入植物图鉴并检查捕获 stdout 中目标警告为 0，再切 GameScene 截图确认活动路灯花卡仍显示挡位与燃料。
   冒险卡槽和工坊种植预览共用 `Board::CreatePlantingPreview`：正式植物的原始比例、暂停 idle、无影子，落点另用半透明本体；不要用图鉴贴图模拟草坪幽灵。预览不占格、不扣费、不进入 EntityRegistry 或基地存档，由 GameObjectManager 持有；调用方取消工具或打开模态框时先 `Die()` 并清空引用，重建 Board 前也必须清理，避免原生对象被全量销毁后留下悬垂指针。
   落点透明度用根 Animator 的 `SetCompositeOpacity`：全部身体分件及附加头先按原层级合成，再统一淡化；逐件 `SetAlpha` 会让头颈/背后分件透出来。南瓜背片等独立 Animator 不在根动画的附件树中，预览须由角色完整 `Draw` 包住同一个合成组，并避免根动画重复开组；仅检查根 Animator 会漏掉这些分件。共享卡面外观在 `CardPresentation`，植物卡和我是僵尸卡共用字体、灰态、真实冷却遮罩、选中变黑和点击反馈，不另外复制视觉状态规则。验收见 `smoke_preview_opacity`，并核对默认 Vulkan、`-NoInstance` 与 OpenGL。
   手持植物预览虽以鼠标逻辑坐标为锚点，本体仍是世界层 `GameObject`。开场相机平移或震屏时，必须先确定本帧最终相机，再在 `GameObjectManager` 绘制前只做一次 `LogicalToWorld`；禁止在 `Update` 里直接把逻辑坐标写进 `Transform`，也禁止等 `GameObjects` 已提交后再用晚层 UI 命令补写，否则逻辑帧与绘制帧会交替消费两套坐标，表现为横跳或暂停后持续抖动。AutoTest 应从同一绘制帧 Animator 的实际提交基点扣除静态视觉偏移，再经同一相机投回逻辑坐标，分别覆盖 `READY_SET_PLANT` 过场与震屏中暂停，断言相对鼠标偏移为 `(0,0)`，并按项目 AutoTest 矩阵检查同步截图。
   修改卡槽悬停或点击落格时，预览与种植必须共用同一个“世界坐标 → 唯一 `Cell`”解析入口和相同的边界归属规则。`ColliderComponent::ContainsPoint` 的矩形四边都是闭区间，相邻格边缘会同时命中；禁止预览按行列扫描、点击却依赖 `ClickableComponent` 渲染顺序，否则边缘和四格交点会显示一格却种到另一格。
   可由玩家直接点击的战场植物若需要手型悬停提示，应由现有输入/UI 管理器复用正式点击资格与同一个世界坐标格子解析入口；提示必须同时受“`BoardState::GAME`、无选中卡、无铲子或其他手持物、玩法输入未暂停”等门禁约束。轮间词条/选卡等覆盖战场的模态流程进入时还要清除未提交的 `CursorObjectManager` 手持状态，避免玉米炮准星跨轮残留；卡牌与底层 Cell 点击都必须复用 `CardSlotManager::CanAcceptGameplayInput()`，不能只看 `DeltaTime` 暂停。若正式点击仍由底层 Cell 负责，不要给植物新增会消费事件的 `ClickableComponent`，否则会截断铲除、种植或双格植物另一半的点击链。进入像素落点瞄准后，提交入口必须在场景/UI 管理器接收全战场左键释放，不能继续绑在 `Cell::onClick` 上，否则所有不可种植的可见区域都会成为死区；首次进入瞄准的同一次释放只保护一个逻辑步，以兼容管理器与 Cell 回调的两种更新顺序。屋顶只用点击 X 处的连续坡面推导逻辑行，炮体、在途弹丸和最终爆心仍保存原始点击 X/Y，禁止用格中心或 `GridToPixelY` 写回落点而复刻原版“上界之风”偏移。模态输入专项应走正式状态切换并用真实 `click` 点击被面板覆盖的炮体/草坪，断言既不新建瞄准也不提交炮弹；像素瞄准专项另在无 Cell 区域真实点击，并断言炮体待发目标、在途弹丸与落地效果原点完全一致。
   新增“上次选卡/预设卡组”时只在玩家正式提交后记录，PlayerInfo 保存稳定植物枚举名及点击顺序并随结构变化升级 schema；恢复必须从当前选卡面板已有卡中解析、去重、过滤未知/未注册/未拥有项并遵守槽位上限。`ChooseCardUI` 按钮必须按明确布局语义选择锚点：面板内按钮相对面板并随其过场移动；围绕“一起摇滚吧”这类固定操作按钮的导航，从该按钮矩形派生左右位置和同一垂直中心，禁止把“右侧”偷换为面板右侧中央。一键恢复复用 `Card::SetTargetPosition` 的现有飞行动画，禁止直接写最终坐标。选卡网格分页按稳定拥有顺序和固定页容量派生；已选卡绕过页面隐藏并留在顶部槽位，非当前页未选卡必须同时停止绘制、更新和点击，跨页取消时先立即归回所属页原位。AutoTest 用正式奖励顺序的隔离内存夹具和真实按钮点击，断言页码、实际活动/隐藏植物列表、按钮资源/方向/锚点，并逐页截图；上次选卡专项另回归单页时导航按钮不出现。默认隔离模式只布置内存状态、不写真实 PlayerInfo。
### AutoTest 冒烟

`autotest/scripts/smoke_<name>.json`，按稳定实体 ID 或格位断言目标状态；只有保证唯一目标时才使用 `plants.0.track`，多株交互不得依赖 unordered_map 下标；`plantDefinitions.<TYPE>.sunCost/cooldownMs` 可直接锁定基础 gamedata 数值，`simulationBaseHealth/simulationAttackDpsOn100/simulationAttackRowRadius/simulationSunPerSecondOn100/simulationFirstSunDelayMs/simulationPersistent/simulationSupportOnly` 用来锁定轻量推演画像。几何验收先按稳定身份选择 `animatedObjectsByTag.Plant` 目标，再读最终世界包围盒与相对 collider 投影，禁止把 C# 绝对坐标写成期望值。时序估算用僵尸判定矩形 `[x±25]×[y-65,y+35]`、步速 23~45px/s；验证帧事件时，等待值必须越过理论触发时刻至少一个逻辑步，不能把断言卡在“刚好到帧”的浮点边界。若脚本等待到关卡 20 秒以后又要精确断言碰撞目标或僵尸数量，除非本来就在测自然波，否则进入 `GAME` 后立即 `set_spawn_paused=true`，避免首波污染专项计数。**exit 0 ≠ 通过**：核对相关状态断言；本次涉及视觉时，读取对应同步截图以排除假绿。

### 睡眠与唤醒改动

蘑菇夜测用 level 10-18（九关制的 2-1..2-9）；白天睡觉同时断言 `anim_sleep`、睡眠 `Z` 的资源/显示/相对锚点，醒后断言移除，并逐张检查同步截图；魅惑僵尸清场用 `charm_zombie`（不触发输局）。
   只能种水路的蘑菇改用夜间泳池 level 28+ 验活跃态，并另在日间泳池 level 19+ 验 `anim_sleep`。

复用 `Shroom`/蘑菇升级链不等于品种一定是夜间植物；先按 C# 原版分类或主人规格确认。白天仍工作的升级品种必须拒绝 Setup、紫卡替换继承和存档恢复三条路径写入睡眠，轻量推演的 `daytimeDormant` 同步为 false，并在日间用“不带咖啡豆的卡组”断言能力直接结算。

紫卡升级同帧内，旧基础株已失活但可能尚未从实体表移除；所有按格布置状态的 AutoTest 夹具必须过滤 `IsActive()`，断言优先用 `normalPlantsByCell/topPlantsByCell.<row>_<col>`，不能让 `plants.N` 或实体枚举顺序选中旧株。

模仿者目标窗使用独立临时 Card 和独立页码，按过滤后的候选顺序每页 9×5 张，底部留导航；翻页同时关闭隐藏目标的绘制、更新和输入，提交入口也拒绝隐藏或不属于该窗的 Card。总候选列表与实际活动列表分别导出，不能以“全部候选存在”替代可见性验证。`smoke_imitater_pagination` 覆盖两页往返、边界、空白处不命中隐藏卡、末页选定、取消重开归首页及主面板页码保留；`set_all_owned_cards.maxCards` 可截取正式奖励前缀验证单页，不写玩家存档。

### 工坊补种与配置图卡

原位改造时，`Workshop::PlantCost` 只给出图册基础价。预览和扣款都从 `Board::WorkshopPlantPlacementReason` 成功返回的 `totalCost` 取含等级补差的总价。即使总价大于零也可能用掉蓝图首免，创建成功后才消耗。触屏长按查价与松手判定共用 `WorkshopScene::IsUpgradeQuoteHold`，即使暂停也能查价，轻点才购买。用 `verify_workshop_frontline_payments.py` 对照两种升级顺序，并比较余额不足或长按松手前后的完整快照。

自动补种复用 `Board::WorkshopPlantPlacementReason / PlaceWorkshopPlant`。新增原位改造时核对 `Board::UpgradeBasePlantType` 的完整前置链。空位信号在基础株落地后就会消失，后续步骤由补种机保存的 `pending` 接续。主动铲除撤销同格同层委托，阵亡后的新株不继承购买的等级和改装。用 `autotest/verify_workshop_automation.py --generate` 检查中途读档、分层选格和人工接管。

前线和冒险共用 `Shovel::TargetAt`，按格内落点区分主植物与南瓜头。触屏抬指后指针可能已消失，提交须传入释放坐标。工坊 `nativePlantsByCell` 只投影主植物，外壳用 `nativePumpkinsByCell`，同格两层分开验证；旧档 `lanes[].shooters` 只计主植物占位。专项见 `verify_workshop_pumpkin.py`。

工坊种植资格和成功提交都走 BoardWorkshop.cpp；同植物 key 的补种冷却由 Workshop::World 持有，读取现有卡牌冷却时长，与植物自身攻击/升级冷却分开。准备期无冷却，袭击中成功种植后计时，暂停/存档/失败重试按基地状态处理；不要只在 UI 禁用按钮而漏掉其他购买入口。多区域方案卡应在 GameMessageBox 内注册互不重叠的点击区域，避开内部编辑按钮；Scene::Update 后场景鼠标已经被模态门禁屏蔽，不能用场景鼠标轮询补做弹窗点击。专项入口：smoke_workshop_usability。
