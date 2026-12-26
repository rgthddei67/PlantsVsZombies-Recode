# AutoTest 验证

指挥官的全兵种实战训练、经营压力陪练、断点续训与策略发布见 [冷藏站指挥官训练](../../autotest/COMMANDER_TRAINING.md)。旧战术专项显式使用 `commander_experiment` 的 `weights: null` 验证回退 AI；正式发布分支另做默认资源加载验收。

普通 AutoTest 默认开启音效、关闭背景音乐。音乐或音效验收可设置脚本根字段 `playMusic: true`，以 50% 音量试听，全静音优先。AI 训练脚本使用根字段 `muteAudio: true` 全静音；含 `commander_episode` 的旧训练脚本也自动全静音。覆盖只在测试进程生效，不写玩家音量偏好；状态 `testAudio` 可验证实际主音量、音效和音乐音量。

[返回项目指南](PROJECT_GUIDE.md) · [全部文档](../README.md)

本页维护可见运行、验证矩阵、测试输出和常用夹具。编译前先读 [构建与调试](BUILD_AND_DEBUG.md)。代码和资产的公共约束见 [架构与资源契约](ARCHITECTURE_AND_RESOURCES.md)。

## 按改动选择证据

- 普通功能验证仍默认 `clang-release` 当前桌面可见运行，检查退出码、日志与相关状态断言。外观、布局、动画、绘制或资源显示改动检查同步截图；纯数值和非视觉逻辑改动不强制补截图。
- 复用足以覆盖改动的既有专项；仅在缺少观测能力或用例时新增。不因技能列出了死亡、睡眠、存档或选择 UI 就全部执行；新增完整角色则覆盖它实际拥有的能力与生命周期。
- 单体数组下标只用于唯一目标夹具。多对象交互按稳定实体 ID、格位或聚合投影选择，运动同步用同状态相对量。
- 相关检查通过后，只有新增变化、失败或未解决疑点才扩大或重复测试。以下各夹具说明用于查找适合本任务的证据，不是每次交付的清单。

### 角色改动与外观验收

植物和僵尸共用以下范围判断，具体夹具由对应技能路由；构建与可见运行按本页及[构建指南](BUILD_AND_DEBUG.md)执行。

| 实际改动 | 追加的相关证据 |
|---|---|
| 动画、动作或死亡 | 验证事件实际触发、动作结束与对象消失；帧号遵循[动画帧事件约定](ARCHITECTURE_AND_RESOURCES.md#动画帧事件约定) |
| 持久状态 | 验证存读档往返及恢复边沿，已提交效果不重播 |
| 外观、分件或反馈 | 检查同步截图与实机尺度的可读性、锚点及完整表现，不留下未完成占位符 |
| 新增完整角色 | 覆盖其实际具有的能力、资源、生命周期和表现 |

原有简洁图形若已经是完整设计，不因图元种类而强制重画。未改渲染后端、后端兼容路径或跨后端提交时不追加兼容矩阵。交付与文档维护遵循 [AGENTS.md](../../AGENTS.md#git-与交付)：说明本次变化和相关证据；完整角色提供关键调参入口，小改动不附全量参数或逐项审计表。

`python autotest/verify_zombie_identity_expansion.py --generate` 在 `build/clang-release/autotest/generated/` 生成八种服装的两组正反向专项、啃食/图鉴、真实能力反馈及防灾安全帽贴合专项。依次可见运行生成的 `smoke_identity_expansion_*` 和 `smoke_identity_hat_fit` 后，不带参数运行校验器；它同时核对原版时间轴未变、资源、同源头臂、破甲碎片、镜像染色和读档不重播。装备与离体图由 `scripts/generate_zombie_identity_assets.ps1` 同源导出；头饰偏移须与 `ZombieIdentityVisuals.cpp` 一致。

冷却罐五档液位与真实就绪状态可单跑 `smoke_identity_expansion_canister`，再用上述校验器的 `--canister-only` 复核。`tests/test_identity_asset_generators.py` 需要 Pillow 和 `pwsh`，会在临时目录实际运行旧生成器，确认它们不再覆盖已迁移装备，并验证液位递增且外壳不变。旧生成器保留植物、墙体和参考骨架；绝缘胸甲旧入口转到统一服装生成器，装备输出与哈希只在后者维护。

`smoke_zombie_equipment_polish` 在正式攻击、换气和脱落边沿同步截图。比较三张 `anchor_splash_*` 的状态中的粒子数和绘制范围，可以核对同一落锚点的随机变化。`scripts/generate_zombie_equipment_polish.py` 用 Pillow 从透明母图导出装备、带装备离体头与水花分件；覆核母图或安装偏移的改动后用 `--update-lock` 更新哈希。水花的纹理抽样和发射参数以运行 XML 为准。

## 工坊电网与调度

`python autotest/verify_workshop_continuity.py --generate` 生成 `smoke_workshop_continuity`。可见运行后去掉 `--generate` 核对舞王和伴舞的双向 ID、蹦极离场后的坚果修复、吊起期间的升级拒付、同路自动冷冻及暂停拆建。检查 `released.png` 的原格坚果和 `rebuilt.png` 的本机冷却。

运行 `python autotest/verify_workshop_automation.py --generate`，依次在可见窗口运行生成的 `smoke_workshop_construction`、`smoke_workshop_handoff`、`smoke_workshop_field_devices`、`smoke_workshop_replant`、`smoke_workshop_retrofit`、`smoke_workshop_retrofit_impacts`，再无参数执行校验器。`workshop_layout_history` 的 save、clear、load 只对测试输出目录里的图纸做隔离往返。库存和计时按格、层、路线或设备类型断言，施工单和配置页优先使用命名控件。

运行 `python autotest/verify_workshop_pumpkin.py --generate` 生成 `smoke_workshop_pumpkin`，在桌面可见运行后再无参数执行校验器。覆盖领取委托蓝图、套壳与空壳补种、内层升级、鼠标和触屏分层铲除、整行双层存读档、补种冷却、精英胆小菇近身对照和急救棉花跨路修壳。

`smoke_workshop_reactor` 与 `verify_workshop_reactor.py` 覆盖双管供水、抢修跨波、检修后的启动保护与停机冷却、断电井泵提示、B 口锁档，以及旧基地补提示后重载不重复。工坊 CTest 另从满水冷机自然运行到事故，检查 v12 的震停迁移、拆除残骸后读档与计时到期、冷却后重新收费发电。

`smoke_workshop_electricity` 覆盖购电按钮、波中禁购、发电出力、错误预报、台风资格、双向阵风中阵型固定与旧版存档迁移。同一专项从工厂与前线检查开波费用，经资金不足弹窗定位单台或多台机组，并验证取消许可后按余额开波。运行 `python autotest/verify_workshop_electricity.py` 比较波中、留敌准备期和核电运行期间的完整存读档快照。另用 `smoke_workshop_wire_trace` 实际点击密集支路的第二页及同一来源的 B 口，核对可见线路数、截图和追踪前后的基地快照。

`verify_workshop_challenges.py --generate` 生成挑战与词条专项，运行可见脚本后以同文件校验原生倍率、快照、限制和奖励；纯逻辑 `WorkshopCommissionTests.cpp` 检查随机分布及旧任务承诺。详情按钮使用 `commission_details_N`，奖池入口使用 `commission_traits`，避免依赖弹窗按钮序号。

`verify_workshop_review_fixes.py --generate` 生成工坊回溯与教程专项；可见运行后以同文件校验稳定实体 ID 下的普通、1.5 倍和 2 倍血甲，覆盖完全死亡、濒死壳移交、存活回溯及前后读档。教程覆盖同波新电路合并提示和旧基地补提示。后期精锐权重增益由 `WorkshopCommissionTests.cpp` 对照多个阶段、多个随机种子的出兵比例。

`smoke_workshop_tutorial_history` 显式开启根字段 `workshopTutorials: true`，验证首次自动练习、跳过后重建不再弹出、旧解锁批次跨重建/重进场不重复、新解锁仍提示及手动教程书/练习入口。`workshop_tutorial_history` 只把教程字段保存/恢复到本脚本目录，不触碰真人 `PlayerInfo.json`；旧玩家 schema 迁移由 `save-schema` CTest 覆盖，损坏记录过滤由 `workshop` CTest 覆盖。

`python autotest/verify_workshop_commissions.py --generate` 与 `python autotest/verify_workshop_spawn_pool.py --generate` 在 `build/clang-release/autotest/generated/` 生成可见专项；按正常方式运行对应 JSON 后，不带参数运行各自的 Python 校验器。前者覆盖任务板真实接取与领奖、蓝图免费机会、重装连发/穿透/点燃、前摇和在途存读档以及对象池复用。后者覆盖扩展兵种首发（含第34波双首发）、普通僵尸保留、原生出兵顺序与已抽名单恢复，并在困难第100波核对多只荷伞、承压护卫与三枚时间锚的存读档。概率、期限、过期、放弃、非法文档、旧版蓝图哨兵迁移、三档首发、鎏金冰车的每波累计上限及三种新电路的计时/库存保持由 `workshop` CTest 覆盖。新内容实机验收还须检查两类图册翻页、强磁冷却、三线三弹预留与双倍伤害、棉花实际扣包治疗、钟匠回溯及鎏金冰道；编译不替代这些运行证据。

`smoke_workshop_maintenance` 配合 `verify_workshop_maintenance.py` 验证装填口旧料清理的确认/取消、配置内升级、五路不同配额的批量增减、真实保存返回再进入后的倍速和最近机器，以及旧档/无效界面偏好的兼容。清理只逆向穿过运输带和分流器，遇生产机或仓库停止；分支、回路和正确弹药保留由 `WorkshopMaintenanceTests.cpp` 覆盖。该纯逻辑测试同时核对采光衰减的等级优先级、准备期冻结与实际产量。`workshop_snapshot` 保存的是 Board 战斗文档，不含界面偏好；偏好恢复必须通过 `SaveBase` 与真实重进场验证。

`workshop` CTest 包含 `WorkshopPowerTests.cpp`：电网阶段上限、优先支路分配与平方减速、待机/手动/配电箱 A 口、准备期冻结、升级效率与分段主攻。对照夹具让相同预算与布局从满弹仓开始，跨十波保留库存，比较常开、库存启停、共享产线切线；它是供需压力代理，不能作为原生战斗胜率或最终平衡结论。

`smoke_workshop_power_network` 配合 `verify_workshop_power_network.py` 替代旧供电/练习专项，覆盖四课真实点击、配电优先级与存读档、教学不改正式基地、维修包手动/自动修复和旧档确认后备份重建。电路课程仅守住第2波后开放。暂停窗口用 `wait_frames`，不能用按游戏时间累计的 `wait_seconds`；原生实体数组按稳定 ID 归一后比较。


`smoke_workshop_teaching_clarity` / `verify_workshop_teaching_clarity.py` 覆盖配电箱快捷入口、按主题固定的练习入口、暂停信号说明、独立分组验收真实点击及正式基地不变。错误门槛、误停另一支路、手动关机和检验中篡改配置由 `WorkshopPracticeTests.cpp` 检查。

电网参数集中在 `Workshop.h` 与 `WorkshopPower.cpp`。工坊自 v9 起保留 v8 已存在委托的期限/奖励，并接受 v7 基地的原袭击编成、补入委托；v7 以前仍明确拒绝。拒绝旧档时必须由玩家确认后才按原始字节备份并建立新版基地，空档和非法 JSON 同样保留。普通读取、返回和拒绝加载不应覆盖旧档。供需对照夹具跨波保留库存，禁止用清空库存制造电网压力；独立教学验收会明确告知并只重置练习副本的测试物料。

工坊连续守波用 `wait_workshop_wave`（字段 `wave`）等待真实结算，基地生命归零立即报告失败。仅观察实战结果时可加 `allowDefeat: true`，随后导出状态区分守成与失守。预算随实战变化的开局回放可用 `try_workshop_purchase` 尝试普通购买、接线或配置，拒绝会写入日志；必须成功的操作继续用 `workshop` 断言。

`smoke_workshop_recovery` 使用 `workshop_snapshot` 的 `rawContent` 只损坏本脚本隔离档，覆盖取消、确认、空档/截断/内嵌 NUL 原字节备份和编号避让。保存失败段用 `workshop` 动作 `test_block_save` 暂将隔离存档指向文件 `run.log` 的子路径，验证保存返回失败后留场、持续自动保存失败只提示一次，以及恢复写入后能保存退出并重进。

`smoke_workshop_healer` 在同一 Board 上让两名急救员分别治疗两次，防止工坊提前返回跳过共享决策冷却。两者由 `verify_workshop_regressions.py` 校验。工坊生产夹具必须显式连接配电箱；初始格位与机器数以 `World::Reset` 为准。

## 框架阶段与 Board 子域

`smoke_sun_collection_resume/commit` 覆盖大小阳光在途领取与入账同一步的存档边界；`set_auto_collect` 只切换测试进程的自动收集偏好，以验证手动点击后的恢复。`smoke_entity_id_rejection/legacy` 覆盖重复身份拒绝、失败场景恢复和显式/自动 ID 混合旧档的编号。纯文档的身份边界与阳光迁移分别由 `board-domain-state`、`save-schema` CTest 验证。

`smoke_framework_pipeline` 还覆盖 Start 前取消创建（包括较早对象在 Start 中取消后续对象），以及串行/worker 路径中宿主失活后丢弃旧事件。`file-manager` CTest 验证原子替换、原始字节/UTF-8/JSON 往返和失败保留旧档；Windows 上用允许读写但禁止替换的真实句柄触发提交失败。

`expected_failure_vulkan_begin/end/submit` 是预期失败脚本：用 `-Renderer=vulkan` 运行，分别在命令缓冲开始、结束和帧提交阶段注入错误。应及时退出且返回非零，`status.json` 为 `failed`，`detail` 包含对应 API 的 `render failure`；超时、退出零或仍为 running 都算回归。普通渲染回归仍使用 `smoke_renderer_vulkan`、`smoke_renderer_vulkan_noinstance` 和 `smoke_renderer_opengl`。故障注入仅由显式 AutoTest 命令启用。

`smoke_framework_pipeline` 在真实 GOM 中分别运行小场景和足量活动对象，核实实际线程路径、动画预推进/提交/玩法阶段顺序，以及改变绘制排序不重排逻辑更新、同一步复用槽位不接收旧事件。`smoke_framework_shooter_resume` 自建射击前摇快照，覆盖低/高对象数下续播一次并返回待机；`smoke_framework_wave_counts` 专门覆盖狙击教程/复合关配额与往返，不依赖旧战斗数值脚本。`smoke_framework_fog_device` 覆盖气象站接管雾势后自然时钟停用，以及开雾/关雾存档往返。`board-domain-state` CTest 不启动资源系统，覆盖径流阶段、雾势预报与驱散、RNG 调用次序、旧存档字段、波次统一清零及教程/无尽恢复例外。运行中对象交互和视觉仍用对应 AutoTest 验证。

`smoke_framework_load_rejection` 在已运行场景中通过正式加载入口注入后段环境字段、第二株植物、僵尸和卡牌的坏类型，逐次比较完整快照、读档标记和对象数，随后验证正常往返。`smoke_framework_station_charge` 使用无开场锁定的气象站关卡，验证设备启动、雷荷命中和放电存档恢复。`smoke_framework_board_transitions` 走正式轮清、词条放弃和选卡恢复，验证跨读档保留植物与阳光。`board-domain-state` 同时覆盖寒潮固定开幕不消费 RNG、温度曲线恢复、雷荷余电与一次性阶段边沿，以及结构预检的缺字段/坏类型；可传实际旧快照路径补充兼容检查。

`smoke_framework_load_recovery` 使用 `reload_level_snapshot` 的可选 JSON Patch 损坏输出目录内的副本，分别覆盖公共字段预检、第二株植物 `extraData` 和卡槽恢复后的失败；`expectedSuccess: false` 配合 `errorContains` 核实失败阶段，并通过正式场景更新完成销毁重建。同时直接调用保存/删除入口，确认失败实例被拒绝；重建后走选卡、种植、新档往返，再加载保留的好档，验证一次性跳过读档不会污染后续恢复。原快照和坏档副本均校验不被加载改写；`save-migration` CTest 另验证拒绝档原始字节备份、重名保留及备份失败。`smoke_weather_station_interactions` 的主动设备交互使用 11-3，11-9 场景单独验证当前浓雾开幕及保护期拒绝切档。

## AutoTest 测试套件

`smoke_animation_filters` 用实际资源的线性扫描对拍共享同名轨道索引，并检查重复名顺序、
空名/大小写、首个有效帧、实例隔离和附件广播。固定截图覆盖两档滤镜、batch/instance、
worker、透明边缘、染色与淡出；在 Vulkan、`-NoInstance`、OpenGL SSBO 和 `-OpenGL33`
分别运行。新旧 shader 使用同一 EXE、同一脚本截图对拍，不能用战斗中运动对象的截图作逐像素基线。
`verify_animation_filters.ps1 -Before <旧输出目录> -After <新输出目录>` 检查每通道至多一个色阶的误差。

### 指挥官经济预测诊断

`compare_commander_search` 可用 `budgetsMs` 指定同局面搜索预算（0 为不限时，空数组只诊断显式案），并用 `candidatePlans` 对照未购买的购物车。每案的 `actions` 包含 `type`、`row`、可选 `count`/`delay`；`trace: true` 导出工人轨迹。显式案默认 `searchVersion: 2`，报告保留实际阶段；小队阶段与完整阶段必须分别比较各自的等待基线，不能混用分数。不可用兵种或超钱包/容量的案标记 `legal: false`，不会补开兵种或强制购买。相关入口为 `smoke_commander_plan_diagnosis.json` 与 `verify_commander_plan_diagnosis.py`；同局面诊断不推进游戏或提交采购，不能代替正常对战证据。

诊断中的 `boardUnchanged` 对钱包、实体、队列及正式决策统计严格比较；音乐解码和原后台任务的只读 `planningComputing` 标志可按墙钟自然完成，后者另导出前后值，不领取或取消任务。

`smoke_commander_catapult_forecast.json` 与 `verify_commander_catapult_forecast.py` 核对出生/活体投篮画像、已离膛篮球、宿主与南瓜层序以及叶子伞实际拦截。显式案报告 `catapultShots` / `catapultHits` / `catapultBlocks`；逐秒活体记录另含射击阶段、弹药与阶段余时。手动布置和隔离权重只验证能力契约，正常对战结论仍须来自正式资源与自由搜索。

根字段 `commanderForecastTrace: true` 导出最终选中推演的 `coldStorage.searchWorkerTrace`（工人 ID、行、预测秒、位置、血量及单次产冰）和 `searchCounterTrace`（实际发生的预测爆炸时刻及来源格）。工人每两秒记录状态，另逐笔记录产冰；生产校准输入与 `rawProduction` 只汇总前 60 秒；扩展战斗时域内真正完成的后续产冰另记并加入最终评分，同样应用保守校准，不能用于初始采购。普通对局和训练默认关闭轨迹。

根字段 `commanderCombatTrace: true` 独立记录真实小丑投盒/落地/取消、玉米炮锁定/离膛/命中及付费出生。`commanderCombatCapture` 可用 `minimumEliteJacks`、`minimumCost`、`maxCaptures` 有界捕获真正付款前的关卡副本、原选中预测和行动→票据→实体映射；逐原快照响应诊断会额外占用墙钟，不当作强度样本。默认关闭，记录错误不改变交易或伤害。存档不含完整随机源，重载诊断不是历史精确重放；`requestedVersion`、实际 `snapshotSearchVersion` 和 `expandedForecast` 须分别解释。专项为 `smoke_commander_combat_trace` 及其 verifier。

经济单位取证可改用 `minimumEconomicUnits`，按正式画像的 `body.economic` 过滤，并要求根字段 `commanderForecastTrace: true`。该模式直接导出已选原始世界的工人/反制轨迹及玩家经济画像，不额外运行小丑消融；设置多个门槛时同时满足才捕获。真实辣椒逐实体结算记录为独立的 `jalapeno_impact`，保留除冰和灰烬原顺序，植物 ID 不复用小丑来源命名空间。额外存档只是事后检查入口，不视为完整随机重放。

显式 `candidatePlans` 可用 `combatTrace: true` 导出预测逐击事件；`visibleCounterResponse: false` 只用于关闭新增可见目标炮击世界的对照。`diagnosticJackTargetMode` 的1/2分别是独立贪心并列采样/直接边际伤害代理，均非实体完整MC，正式默认0；单独比较择点时还须固定 `visibleCounterResponse`，不要混成两个变量。`diagnosticVisibleCounterWitness: true` 仅给该完整世界增加屏内目标见证，不改变既有炮弹或场外连带承伤。`responseMatrix` 是显式、有限、只读的完整响应列表；其特征标为原始值，不能冒充已经过生产校准的正式分数。

`commander_episode.traceUnits: true` 在对战结果的 `trace` 中逐游戏秒附加真实 `units`，用稳定 ID、同行相对位置、分层掉血与工人 `iceBatches` 核对前排是否实际掩护生产；默认仍每十秒只记录聚合状态。`python autotest/verify_commander_frontline.py <输出目录> --require-frontline` 检查账本并要求至少一段前排掉血、后方工人血量不变且完成生产的记录，结果不代表胜率。`ice_bunker_temporal` 是独立陪练，在可见工人群有钟匠且真实资金/冷却允许时先执行时间干扰再交灰烬，其他动作沿用 `ice_bunker`。比较真人与脚本时还须核对战前支援：快速卡槽恢复会缩短真实灰烬空窗，不能仅凭卡组或关卡相同判断威胁等价。`battle_commander_temporal_96.json` 使用正常资金与正式后台搜索，不强制僵尸组合。

`ice_bunker_mixed` 为精英胆小菇与雷鸣花同时建设的独立陪练，仍通过正式卡槽、资金、累计配额和冷却逐步成阵，并保留坚果修复、灰烬与时间干扰。精英菇累计配额耗尽后，空出的后排用雷鸣花按真实费用/冷却补种，专项为 `smoke_commander_mixed_replacement` 及同名 verifier。入口为 `battle_commander_mixed_96.json`，`verify_commander_mixed.py` 核对两种真实输出同场存在及资源账本；旧陪练不受影响。

混合陪练每半个游戏秒通过正式卡槽提交一次种植，保留支援补种格与金盏花周转格，并在已有坚果仍能拦截时避免逐次观察重复筑墙。`smoke_commander_mixed_sustain.json` 与 `verify_commander_mixed_sustain.py` 用正常开局资金验证经济扩建、输出位和曙光莲死亡后的补种；其中推迟指挥官决策的夹具只证明陪练合法性，不证明对战强度。混合陪练还按真实就绪卡槽与费用保留一张灰烬，遇可见工人集中、后排救险或公开无油产冰警报才释放；其余购买与时间干扰不能花掉该牌的费用。关雷荷走正式付款、预警和保护期。`smoke_commander_reserved_ash.json` 与同名 verifier 核对关雷荷、保留/释放以及干扰共用钱包，不代表胜率。陪练修正前的胜局仍是旧课程成绩，新旧课程不能合并成同一胜率。

长局 `commander_episode` 可显式指定 `snapshotName` 和相对本段的 `snapshotAtSeconds`，在仍正常对战时调用正式序列化保存一次 `snapshots/<name>.json`；`snapshotProductionThreshold>0` 改为在已提交预测的原始产冰达到阈值时保存，发生在本次陪练动作之前。提前终局不强行保存，结果的 `snapshotSaved` 表示是否实际完成。默认不保存，不改变资金、搜索或胜负。当前阳光存档未保留 collected/回 HUD 运动阶段，因此重载局面不能当成这些资源到账时刻的精确复盘。超时只表示观察窗口结束，不能作为正式败局。

`searchCapitalInputs` 与对战决策的 `cashScaleInputs` 导出现金估值的实际钱包、名额、当前兵价及现钱包可资助的解锁兵价，验证器据此独立复算。`smoke_commander_opening_capital` 及同名 verifier 核对正常开局资本估值、真实付费波次与锁定兵种资格；`smoke_commander_unique_replacement` 及同名 verifier 核对活体唯一支援的死亡补种画像与真实第二株门禁。只读 `compare_commander_search` 另导出资源、反制牌、主动打击、工人画像；候选 `trace:true` 的 `counterTrace` 记录实际模拟爆炸，须与 `workerTrace` 联合判断，不能用施法次数代替命中证据。

逐秒取证另记录 `engineerProtectionEvents`：Board 在同次灰烬冻结免伤名单时保存来源和工人的稳定 ID，即使工程师随后被该次爆炸杀死也保留证据。活体 `engineerProtectionUses` 的观测和不代表全部使用次数。`smoke_commander_protection_trace.json` 与同名 verifier 检查同次来源死亡及重叠保护去重；其手动布置只证明取证契约，不是自由经营或胜率证据。

根字段 `commanderFuelAwareLamp: false` 仅供关闭随燃料切挡响应的消融；正式 AI 默认启用。`commander_forecast_options` 可在不推进时间时修改 `fuelAwareLamp` 和 `preservePaidQueue`；后者也支持根字段 `commanderPreservePaidQueue`，只用于同步 `plan_ice_attack`，跳过已付款队列的重排，不冻结真实出场。做同局面对照时须同时核对活体、资源与待出兵队列一致，避免把重新选路误当预测差异；冻结钱包或暂停决策的隔离夹具不能用作正常对局强度结论。

`start_precision_strike` 保留单目标写法，并支持 `targets` 数组（每项用稳定 `plantID` 或 `row/col/layer`），走正式完整名单校验和原子付款。`smoke_commander_multi_precision` 及同名 verifier 验证费用、共用瞄准/冷却、移动与丢失目标后的保存加载、旧单目标兼容及技能消耗资本后的部署容量；该隔离夹具不代表正常对战胜率。

`smoke_commander_precision_unlock` 与同名 verifier 检查解锁前的付费买兵反事实：预测的未来狙击费用只进入评分，当前钱包只支付真实兵力；下一轮重新搜索并按实际目标收费。夹具使用有限卡池和预摆阵地，验证交易与时间单位，不作为正常经营或胜率证据。后台预算是1倍速基准除以实际倍速；预测换回游戏秒时倍率抵消，不能再乘一次。

`searchWidestComposition` 与对战决策 `widestComposition` 记录实际评估过的单次新购物车最大兵种数，设备与既有部队不计；需和 `largestPlan`、真实付款及防线损害一起看，不能用大队人数代替混编覆盖。`compare_commander_search` 同样导出该字段。

`compare_commander_search.experiencedPlansWith` 可指定僵尸枚举名（例如 `ZOMBIE_PRESSURE_GUARD`），从正式经验生成器取包含该兵种的完整配方，连同真实成员和延迟写入 `candidatePlans` 并只读评分。该诊断按快照钱包、完整容量和完整预测时域枚举，报告的 `experiencedPlanScope` 保留这些边界；不代表限时搜索每轮都评估了全部候选，也不提交采购。可用 `budgetsMs: []` 仅检查配方。

`smoke_station_catapult_reinforcement` 与同名 verifier 验证冒险投篮增援的时间/波次双门槛、暂停及存读档连续性，并检查相邻关卡原兵池规则。`coldStorage.purchaseUnlocked` 只投影本关兵池成员的正式时间与波次资格，不代表钱包、行或容量足够；`availableUnits` 仍表示本关完整兵池。AI 候选、观察与付款共用 `Board::IsColdStorageZombieUnlocked`，未来解锁探路不能把游戏时间当作可花钱跳过的波次。

`smoke_commander_ladder_forecast` 与同名 verifier 验证当前资源的出生放梯时长、实际共享攀爬绕过仍完好的南瓜/冰坚果，以及正常付费辣椒整行拆梯。显式候选另导出 `ladderPlaced` / `ladderClimbs` / `ladderRemoved` 和只用于中间态探索的 `siegeAccessProgress`，不计收入或最终评分。该夹具不证明自主破阵；用真人布局复建的高库存残局也须注明准备期、预算、倍速、卡组与状态近似，不能与正常开局胜率混计。

混合陪练金盏周转先尝试原首选格，已被阵型占用时再使用卡槽报告的其他合法空格；普通卡和模仿者各自冷却/付款，不能因固定格位堵塞而意外停掉双金盏经济。专项为 `smoke_commander_mixed_exchange_space` 与同名 verifier，检查原首选株未被铲、两个实际槽位使用及灰烬资金保留。修正前残局作为旧课程诊断保留，不与修正后成绩混计。

### 交互试玩信箱

真人游玩可用 `human_cold_storage_10_1.json`：`interactive: true` 配合 `humanObservation: true` 让场景正常连续推进，停在选卡页交给主人操作。信箱只接受观察、截图和退出，拒绝 `advance` 与代玩操作；每秒及决策/胜负变化时，向该会话的 `observations.jsonl` 追加局面、收支、卡牌和预测记录。普通步进信箱行为不变。记录写盘失败会标记 `humanRecordingFailed` 并停止采样，不关闭主人的游戏。真人运行不指定启动种子，音效沿用普通 AutoTest 默认值；玩家存档仍不写入。

冷藏站／大混战战前支援专项显式设置根字段 `coldStorageBonusSelection: true`，真人观察默认开启；普通专项及未显式覆盖的训练自动选择无增益。单场 `goto_level.coldStorageBonusSelection` 可覆盖根字段，下一场未指定时恢复脚本默认值；`pine_elite` 陪练用它合法选择增益，其他陪练基线不变。`cold_storage_bonus_pick` 的 `choice=0..3` 与正式按钮共用三选二提交入口（0放弃所有支援，第一项不生效，第二项完成后一起生效），可用 `expectedSuccess=false` 验证重复领取被拒绝；UI 验收仍走真实 `click`。`coldStorage.openingBonusMask`、`coldStorage.openingBonusSelectionComplete`、`coldStorageBonusSelectActive`、`eliteScaredyShroomPlantLimit` 和 `plantCardRechargeMultiplier` 导出已选效果、模态状态、累计上限与真实卡槽计时速度，专项入口为 `smoke_cold_storage_opening_bonus.json`。

`human_observation_contract.json` 配合 `python autotest/verify_human_observation.py` 验证无需 advance 即自然推进、信箱不能代玩以及记录留存。

`smoke_cold_storage_player_recovery` 配合 `python autotest/verify_cold_storage_player_recovery.py` 验证名额支援的同时上限/累计补种、模仿者、正常付款及存档，以及商店时间干扰的资格、扣款、禁锚、死者记录取消与冷却恢复。批量和普通步进信箱均接受 `temporal_interference`，走正式 Board 付款入口；真人观察信箱仍只读。`eliteScaredyShroomPlantLimit` 是同时上限，`eliteScaredyShroomTotalPlantLimit` 是累计上限，`activeEliteScaredyShrooms` 包含未变身模仿者。干扰状态位于 `coldStorage.interference*`。

正式游戏与真人日志使用 Board 独占的后台指挥官：主线程采集快照、领取完整结果并提交付款，工作线程只计算自有数值/模型副本。暂停不提交结果；读档/切关取消旧任务；关键局面变化或快照过期会重采。普通批量训练默认同步，避免机器墙钟速度改变配对种子的动作时刻；性能/在线行为夹具可用根字段 `backgroundCommander: true` 走正式后台路径。`plan_ice_attack` 的 `background: true` 只启动任务，`await_ice_attack` 等待并领取结果（包括开发者暂停出怪的隔离夹具）。`smoke_commander_background` 验证未付款、单次提交、过期丢弃和生命周期；`stress_commander_background` 从存档场景对照同步/后台耗时。`coldStorage.planningMainMaxMs` 是主线程决策入口最大耗时，`planningWorkerMs` 是最近完成的后台耗时，均不等于整帧时间；配合 `-Profile` 的 `Commander.PlanMain/PollMain/Commit/Spawn` 判断尖峰，不能只看平均 FPS。

计算中退出/局势变化后的自动恢复专项：先运行 `python autotest/verify_commander_lifecycle.py --generate`，它复用密集场景 setup，在 `build/clang-release/autotest/generated/lifecycle/` 生成四个生命周期脚本和 `smoke_commander_worker_throughput.json`（仍从 `build/clang-release/` 作为工作目录运行）。`coldStorage.planningComputing` 只读当前任务的原子完成标记，区分仍在计算和结果等待领取；`quit.requireCommanderComputing: true` 在退出边沿再次确认任务未完成，然后走正常退出清理。退出脚本用种子 42/7/111 各跑一次，分别将输出 `status.json`、`run.log`、`before.json` 保留为 `status-seed-N.json`、`run-seed-N.log`、`before-seed-N.json`；其他脚本各跑一次后运行同一 Python 文件（不带参数）验证。三种恢复夹具拒绝旧方案后只解除出怪暂停，必须由正常 Board 更新自动重算、提交并继续推进对局。计算量脚本使用 `compare_commander_search.workerComparison: true`，同一只读快照/配对种子下交替比较单线程与双线程的相同墙钟预算；`repeats` 有界为 1–10，缺省 5。不提交采购，断言棋盘未改变；候选数比值是当前机器/供电条件下的搜索量，不能当作胜率或固定倍速。

`smoke_cold_storage_exhaustion.json` 验证低库存经营失败收尾、盈利/活动及在途兵力保护、收支窗口与计时读档、低库存重组。`coldStorage.plantKillIdleSeconds` 只由消灭植物重置；滚动窗口 `incomeWindowProduction` / `incomeWindowSpent` 只统计实际制冰和付费出兵，补给不计入。`incomeIdleSeconds` 仍供诊断，但少量产冰不再单独延长败局。`commanderMode: regroup` 表示低库存候选收益不足而继续积累恢复资本，实际购买以 `commanderSpent` 和 `pending` 为准。

`smoke_cold_storage_defense_victory.json` 与 `verify_cold_storage_defense_victory.py` 验证独立的久守胜利规则：`troopNoKillSeconds` 仅由部队击杀清零，暂停/开发者暂停出怪不推进；`finalAssaultActive`、`finalAssaultRemainingMs` 与 HUD 共用 `ColdStorageDefenseRules`。达到时限后 `defenseSurrendered` 标记撤军，取消后台、付费队列、狙击、裂隙/复活与场上敌兵，经正式奖杯或无尽换轮入口结束，不产生撤军击杀奖励。专项覆盖暂停、存读档、狙击不续期、部队击杀、产冰与活体/在途事务；时钟边界由夹具设置，不作为实战强度证据。`smoke_cold_storage_defense_survival.json` 另验无尽撤军换轮、玩家资源保留与新轮时钟清零。`compare_commander_search` 的候选报告另导出 `defenseVictorySeconds`，可核对 AI 是否停止计算认输后的收入与残军资产。

脚本根对象加 `"interactive": true` 后，原 `commands` 作为开局脚本执行；结束时进入等待，不退出。

工坊试玩可同时使用 `humanObservation: true`，经正常恢复入口载入隔离副本，再把准备期交给玩家。首个交互回包的 `state.workshop` 包含难度、生命、余额、已守波数和当前预告。

相同的工坊摘要也写入每秒的 `observations.jsonl`，阶段、守波数或生命变化时立即采样。可见启动 `human_workshop_observation_contract.json` 后运行 `python autotest/verify_human_observation.py --workshop`，校验器核对连续采样及完整回包，并关闭试玩。

`interactive_shader_gallery.json` 打开纯视觉材质演示：同一张已注册的坚果图片展示能量护盾、冰晶蔓延、燃烧溶解；点击左侧护盾改变冲击落点，空格暂停演示时钟，R 重播。玩法在交互等待期间冻结，演示使用独立墙钟，不创建单位或修改存档。`shader_gallery` 可用 `time` 固定取证时刻，`on:false` 撤销当前场景的展示命令。`smoke_shader_gallery.json`、`smoke_shader_gallery_controls.json` 与 `verify_shader_gallery.py` 检查三个效果的颜色/可见源图、时间变化、暂停/重播/点击输入和撤销后正常场景；共享 pool shader 改动需覆盖 Vulkan、`-NoInstance`、OpenGL，并回归普通泳池/洪水仪表。

`smoke_polar_spell_visuals.json` 与 `verify_polar_spell_visuals.py` 覆盖正式祭司/钟匠的连续施法图形、裂隙到场、移动目标钟印、时间回溯光痕、暂停、打断与待兑现事务的快照重载。同步截图后的 `polarFinaleVisuals` 统计真实 shader 提交，不能以粒子对象数量替代主体外观验收；光屑仍检查注册键。共享 shader 改动沿用上述渲染矩阵，并用 `smoke_area8_finale_contract.json` 回归原有结算与资源契约。
普通游戏和没有此字段的 AutoTest 不启用信箱。示例 `autotest/scripts/interactive_play_8_8.json` 使用正常开局和卡组，内部关卡 71 对应 8-8；不修改阳光、冷却或出怪。
仍按下方可见启动命令运行 `-AutoTest <脚本绝对路径> -Seed 42`。AutoTest 原有禁止玩家存档写入规则继续生效。

用 Python 标准库客户端发送一批命令（PowerShell 从仓库根目录执行）：

```powershell
python autotest/live.py build/clang-release/autotest/out/interactive_play_8_8
python autotest/live.py build/clang-release/autotest/out/interactive_play_8_8 '[{"op":"player_plant","slot":0,"row":2,"col":0},{"op":"advance","steps":120}]'
python autotest/live.py build/clang-release/autotest/out/interactive_play_8_8 '[{"op":"screenshot","name":"live.png"}]'
python autotest/live.py build/clang-release/autotest/out/interactive_play_8_8 '[{"op":"quit"}]'
```

- `slot/row/col` 全部从 **0** 开始。`player_plant` 使用实际卡槽，经过正式落种、费用、冷却、地形和暂停门禁；失败返回原因且不收费。搬搬藤的两阶段搬运暂不支持。交互指令不接受 `plant`、`set_sun` 等夹具作弊命令。
- `player_shovel` 用 `row/col` 点击格子中心，复用正式铲子命中、分层、冰封限制与归位逻辑；同样服从 gameplay input 门禁，不是按实体 ID 强制删除。
- `collect_sun` 用导出阳光的实体 `id` 触发正常收集，飞回阳光栏后才增加余额；重复收集返回 `sun_unavailable`。
- `advance` 接收 `steps=0..3600`，每步沿用正常固定逻辑步及当前倍速。预算耗尽后跳过整个场景 Update 和游戏时钟推进，避免按帧技能在等待中漂移；绘制、SDL 事件与窗口关闭继续运行。玩家的暂停没有解除时返回 `player_paused`。
- 每批结束自动返回精简状态、每项操作结果和 `simulationSteps`。无参数即 `observe`；`--full-state` 返回原完整诊断投影；`--file commands.json` 从文件读取命令数组。截图沿用原渲染器捕获屏障，不推进战斗；输出在脚本目录中。
- 同一游戏只用一个客户端控制。`status.json` 给出本次唯一 `session`、`liveDir`、`lastRequestId`；请求为该目录下严格递增的 `request_N.json`，包含 `session/id/commands`，先写临时文件再改名。响应 `response_N.json` 同样原子发布，旧请求/响应保留作记录。
- 超时只代表结果未知，使用**原指令和原 `--id N`** 重试。旧序号不会再次执行；新进程创建新会话目录，不重放旧请求。参数或玩法拒绝记录到结果并继续本批后续命令，不自动重试；渲染器/状态导出失败仍按 AutoTest 故障退出。
- 验证：可见启动 `interactive_contract.json`，随后运行 `python autotest/verify_interactive.py build/clang-release/autotest/out/interactive_contract`。检查其验证 JSON、退出码、`run.log` 和同步截图；普通卡槽/暂停路径回归用 `smoke_advanced_pause.json`。

- 冷藏站指挥官：`smoke_cold_storage_commander.json` 与 `verify_cold_storage_commander.py` 验证实际付款队伍、反制牌可用性、支援前锋、总攻冷却读档及有限观望。`coldStorage` 下的 `commanderMode`、`commanderBudget`、`commanderSpent`、`commanderReserve`、`commanderFocusRow` 和 `responseWindowMs` 只解释最近一次计划，不是独立资源；每波名额是上限，不能再断言指挥官必须填满。完整平衡体验使用 `interactive_marigold_10_1_doom.json` 与 `play_cold_storage_marigold.py --focused-fire --deny-income`，`--until` 限定本段游戏时间，便于以 1 倍速观察和调整操作。

`smoke_mixed_geometry_order.json` 用串行参照与同一 worker 切片中的交错 instance/batch 绘制，验证无发光、Add 分段及恢复 Alpha 后的遮挡顺序。运行 `python autotest/verify_mixed_geometry_order.py <输出目录>` 比较两列像素与前景颜色；后端回归覆盖默认 Vulkan、`-NoInstance` 和强制 OpenGL。worker 新增 batch 写入口必须先走 `PrepareSliceBatch`，不能只依赖混合模式变化记录顺序边界。

`smoke_primitive_aa.json` 检查普通线段/圆/矩形的解析抗锯齿，包含串行与 worker 对照、奇数旧分段数、亚像素小圆、非等比缩放/镜像/旋转、裁剪、混合及全屏显示，并复用 mixed geometry 顺序夹具。运行 `python autotest/verify_primitive_aa.py <输出目录...>`，检查可见覆盖面积、细线亮度、边缘中间色与两路径一致性；矩形另检查像素对齐的硬边、亚像素移动、相机偏移、负/零尺寸、斜切和半透明方角不重复叠色。修改 batch 图元编码或共用覆盖率函数时覆盖 Vulkan、`-NoInstance`、OpenGL SSBO 和 `-Renderer=opengl -OpenGL33`；截图检查不能用单纯增加圆的分段数替代。

`smoke_glyph_atlas_rebuild.json` 在同帧按血量串逐步扩充字形图集，并交错 Add 绘制；
`glyph_atlas_rebuild_probe` 后必须立即截图，后续帧会掩盖旧纹理提前释放问题。
运行 `python autotest/verify_glyph_atlas_rebuild.py <输出目录>`，比较重建帧与稳定帧的左右同串像素和绿色墨迹。
后端回归覆盖 Vulkan、`-NoInstance`、OpenGL SSBO 及 `-Renderer=opengl -OpenGL33` CPU 路径。

启动参数 `-AutoTest <script.json>` 会通过 JSON 脚本自动驱动游戏（进入关卡、选卡、种植、生成僵尸、截图、导出状态，然后退出）。Codex 可以独立完成“修改代码 → 构建 → 运行脚本 → 读取截图验证”的完整闭环，无需主人手动提供游戏截图。

- **验证矩阵按改动面分流：** 新增或修改植物、僵尸、粒子、出怪池、数值、逻辑或普通资源时，默认只跑 `clang-release` 的当前桌面可见用例与实际影响范围内的状态/资源/截图断言，不因“是新内容”就机械加跑 `-NoInstance` 或强制 OpenGL。只有实际改动渲染后端、后端兼容路径或跨后端提交实现（如 Vulkan instance/batch、`-NoInstance` CPU 矩阵路径、OpenGL CPU batch/shader/texture 生命周期）时，才要在默认 Vulkan 之外加跑 `-NoInstance` 和强制 OpenGL 兼容回归。

- **资格拒绝断言：** `set_typhoon` 可传 `expectedSuccess=false`，用正式设置入口验证当前地图或天气拒绝台风；缺省仍要求设置成功，保持旧脚本语义。

- **整组搬运夹具：** `relocate_plant_group` 用 `fromRow/fromCol` 选择来源、`row/col` 指定落点，调用正式 Board 入口；`expectedSuccess` 默认 true。卡费与冷却仍须用真实三段 `click` 验证。运行 `smoke_carry_vine` 后执行 `python autotest/verify_carry_vine.py`，比较稳定 ID、生命、生产/装填状态与多格别名；存档截图屏障只允许正常固定步推进。

- **脚本位置：** `autotest/scripts/*.json`（纯数据，不属于编译目标；修改脚本无需重新编译）。
- **启动时的渲染器提示**可通过根字段 `rendererStartupNotice: true` 验收。确认后的检测结果保存在脚本输出目录的 `renderer-notice-seen.txt`。使用新脚本名模拟首次启动，复用同名脚本可验证相同结果跳过提示，再用 `-Renderer=opengl` 等参数切换渲染路径以验证变化提示。正文由 `gameMessageBox.message` 导出。
- **音乐：** AutoTest 默认将音乐音量设为 0，音效为 50%，音频验收可用根字段 `playMusic: true`；这是本次测试进程的初始值，不写回普通游玩偏好。状态投影 `adaptiveMusic.volumePct` 可校验菜单、换关与快照往返后的音乐音量。
- **矿道版本夹具：** 根字段或单条 `goto_level.mineLayoutRevision` 可显式设为 `0`，用于旧拓扑下的施工、转弯、回声和存档机制专项；缺省为正式新局版本 `2`；`1` 保留初版多线布局，用于旧档及该版对照。历史专项固定旧版本不代表新关卡已验收。当前九关用 `smoke_mine_strategy` 与 `verify_mine_strategy.py` 核对布局、预报、编队和读档；`summon_next_wave.clearPrevious=true` 只供波次专项释放上一波实体，保留已承诺预报，不作为实战难度证明。`probe_mine_strategy_defenses` / `verify_mine_strategy_defenses.py` 比较相同四株精英胆小菇集中两路和分布三路的成型阵地，不模拟开局经济。
- **开墙对照夹具：** `complete_mine_dig` 按 `row/col` 通过正式地形提交入口立即打开一块可挖岩壁，不收费、不推进施工时间；只用于从同一快照比较开墙后的战斗结果。玩家费用、工期和工兵施工风险仍须用 `mine_dig` 或真实开凿僵尸验证，不能用此夹具替代。
  `probe_mine_wall_choices.json` 交换上下路的经济植物与回声菇，选墙前先生成实际跟进队伍，再从同一阵容快照对比不拆墙、拆上路和拆下路；`python autotest/verify_mine_wall_choices.py [输出目录...]` 核对初始阵容一致、植物感知选墙、静音与战斗结果，并在每个输出目录写入 `comparison.json`。真实工兵的放弃/重试和施工结果另由 `smoke_excavator_tactics.json` 对比孤身工兵与红眼队伍；运行 python autotest/verify_excavator_tactics.py 核对提交边沿和后续破阵，不能只凭瞬间开墙探针断言施工可完成。
- **运行方式（工作目录必须是 exe 所在的 `build\<preset>\`）：** Codex 默认必须让窗口显示在主人当前桌面。GUI 启动属于沙箱外桌面操作，调用 shell 时使用 `sandbox_permissions="require_escalated"`；仅写 `-WindowStyle Normal` 而不提升权限，进程仍可能落入隔离会话、主人看不到。推荐命令：

  ```powershell
  Push-Location build\clang-release   # 默认构建、迭代诊断与交付回归
  $exe = (Resolve-Path '.\PlantsVsZombies.exe').Path
  $script = (Resolve-Path '..\..\autotest\scripts\demo_peashooter.json').Path
  $process = Start-Process -FilePath $exe `
    -ArgumentList @('-AutoTest', "`"$script`"", '-Seed', '42') `
    -WorkingDirectory (Get-Location).Path -WindowStyle Normal -PassThru
  $process.WaitForExit()
  $exitCode = $process.ExitCode   # 0=成功；1=命令失败/超时；100=脚本解析失败
  Pop-Location
  exit $exitCode
  ```

  启动后可用桌面窗口枚举确认出现 `PlantsVsZombies.exe` / “植物大战僵尸中文版”；主人报告未显示时，先核对提升权限和工作目录，不要重复普通 shell 启动。AutoTest 自动退出；需要主人亲自操作时改为同方案启动不带 `-AutoTest` 的普通游戏，或在测试脚本中加入明确观察停留时间。

- **产物：** 位于 `build\<preset>\autotest\out\<script-name>\`，包括 PNG、`status.json`、状态转储和 `run.log`。Release 会裁掉 Logger INFO，因此 `run.log` 是权威命令执行记录；首帧会记录 requested/selected Renderer、`-NoInstance`、SDL video driver，并按实际后端记录 Vulkan API/dynamic rendering/sync 路径，或 OpenGL Vendor/Renderer/Version/GLSL/framebuffer/VSync 及进程中是否已有 Vulkan loader。auto 回退另记录失败阶段和原始错误，防止测试只传参数却未命中目标分支。
- **离机归档：** `scripts/upload_autotest_artifacts.ps1 -TestName <script-name>` 可把单次输出打包上传到已配置的 SSH 备份节点；默认仍是 `clang-release`，其他预设必须显式传 `-Preset`。工具要求 `run.log` 与 `status.json`，记录提交、工作区脏状态、测试状态和逐文件 SHA-256；失败用例也允许归档，没有 PNG 时只警告。离机副本不改变当前桌面可见运行、退出码、日志、状态断言和截图均须现场检查的验收合同。部署与恢复见 `docs/operations/pvz-backup-node.md`。
- **西瓜投手夹具：** `set_melonpult_shoot_cycle` 按 `row/col` 固定当前活动西瓜家族植物的已累计时间与本轮间隔；紫卡升级同帧内会过滤已失活但尚未移除的基础株。`spawn_bullet` 名称表开放 `BULLET_MELON` 与 `BULLET_WINTERMELON`，可与抛物线参数组合覆盖溅射、落空、减速和对象池复用。
- **投手锁墙夹具：** `spawn_bullet` 的解析抛物线参数可加 `targetsIceWall=true`，显式锁定同行冰墙；状态 bullet 条目导出同名布尔值，供断言在途弹跳过墙后僵尸、落点复核墙体、快照往返与对象池复位。未给该字段时保持普通抛射语义。
- **BulletPool 压力夹具：** `spawn_bullet` 可用 `count=1..512` 批量创建同型弹丸，并用 `xStep/yStep` 给每发位置递增；缺省仍只创建一发。状态根节点导出 `bulletPoolStorageCount/ActiveCount/PeakCount/HitCount/MissCount/HitRateOn1000/ActiveSlotsValid`，其中 hit 只表示复用空闲对象，miss 表示必须新建。`stress_bullet_pool_active_slots.json` 以 256 发新建→全部回收→64 发复用锁定稠密活跃表、统计和阴影表现；性能取证加 `-Profile` 并读取 `5a.Draw_bulletShadows`，不能只凭结构变化声称帧率提升。
- **蓄洪齐射尖峰：** `stress_flood_mortar_targeting` 配合 `verify_flood_mortar_targeting.py` 核对同步就绪的多只蓄洪僵尸都能发射、保留蒙特卡洛选点并按固定逻辑步分摊计算。加 `-Profile` 对比 `MC.FloodMortar.Total/Snapshot/Rollouts` 的单次最大耗时及 `GOM_Update` 峰值；平均 FPS 不能代替齐射边沿证据。抽样上限只作用于蓄洪选点，其他决策族不共用该预算。 `stress_flood_mortar_fairness` 使用保护伞保留靶场，配合同一 verifier 的 `--fairness` 检查高倍速重装填竞争下所有就绪炮手均能领到名额，不能只检查第一只。
- **忧郁菇夹具：** `set_gloomshroom_shoot_cycle` 按 `row/col` 把已累计攻击周期固定为 `elapsed` 秒并清理未完成攻击；状态投影导出攻击内时间及下一云雾/伤害序号，供四段原版时间点和中途读档续播做确定性断言。
- **台风偏好夹具：** `set_typhoon_weather_enabled` 在进程内切换默认开启的台风天气总资格；关闭时所有地图的台风概率、pending、active 与强制入口统一失效。`set_opening_typhoon_protection` 只切换默认开启的前 5 波保护；它仅在总开关开启时有玩法意义，普通冒险保护开局第 1～5 波，无尽只保护第一轮第 1～5 波。两条命令都不触碰真实 `PlayerInfo.json`。
- **控制台悬停说明状态：** `MainMenuScene` 的状态根节点导出 `consoleTooltipVisible/Text/X/Y`。控制台每项复选框使用独立整行命中区；Tooltip 随逻辑鼠标移动，屏幕边缘自动换侧并夹紧，移出选项后清空。`smoke_mainmenu_console` 用真实 `move_mouse`、整行文字点击和截图覆盖四项说明及条件项隐藏。
- **默认对话框夹具：** `show_test_message_box` 在当前场景以 `title/message/scale` 构造默认 `GameMessageBox`；状态根节点的 `gameMessageBox` 导出自适应尺寸、居中点和正文行数，`dialogSkinResources` 断言原版十分件皮肤的运行时加载闭环。
- **命令集：** `goto_level` / `choose_cards` / `wait_state` / `set_sun` / `set_weather` / `set_opening_typhoon_protection` / `set_roof_runoff` / `set_typhoon` / `roll_typhoon` / `reroll_typhoon_direction` / `trigger_typhoon_gust` / `set_weather_forecast` / `show_image_prompt` / `show_crazy_dave_dialog` / `advance_crazy_dave_dialog` / `skip_crazy_dave_dialog` / `roll_weather_forecast` / `advance_weather_phase` / `trigger_lightning` / `set_adventure_level` / `force_trophy` / `add_crater` / `force_survival_round` / `force_survival_round_clear` / `summon_next_wave` / `plant` / `assert_can_plant` / `set_plantern_gear` / `set_plantern_fuel` / `award_plantern_fuel` / `toggle_plantern_menu` / `assert_can_target` / `spawn_bullet` / `set_starfruit_shoot_cycle` / `set_cabbagepult_shoot_cycle` / `set_kernelpult_shoot_cycle` / `set_furnace_core_state` / `spawn_zombie` / `attempt_ice_execution` / `apply_zombie_control` / `make_gargantuar_smash_ready` / `set_jack_pop_countdown` / `set_elite_jack_throw_countdown` / `spawn_wave_zombie` / `set_zombie_mist_fuel_reward` / `kill_zombie` / `damage_plant` / `squish_plant` / `damage_zombie` / `add_perk` / `survival_perk_open` / `survival_perk_pick` / `survival_perk_refresh` / `show_plant_hp` / `show_zombie_hp` / `wait_seconds` / `wait_frames` / `set_timescale` / `reset_test_state` / `set_last_selected_cards` / `save_level_snapshot` / `reload_level_snapshot` / `charm_zombie` / `move_mouse` / `click` / `key` / `screenshot` / `dump_state` / `assert_state` / `quit`。等待类命令接受 `timeout`（默认 15 秒）。`click target=main_menu_survival` 从当前 `MainMenuScene` 的真实生存按钮中心解析坐标，避免斜石碑矩形命中区重叠造成硬编码点击漂移；其余命令与参数契约见下文各专项说明。`set_opening_typhoon_protection` 只在进程内切换默认开启的前 5 波台风保护，不触碰真实 `PlayerInfo.json`；专项用它覆盖高难度玩家关闭保护后的原概率路径。`set_last_selected_cards` 只在进程内布置稳定植物枚举名数组，不触碰真实 `PlayerInfo.json`，供选卡恢复按钮和失效名称过滤专项使用。`plant` 对 `PLANT_BLOVER` 可选 `bloverDirection=HOUSE/FRONT`，用于固定实例方向；`assert_can_plant` 用 `type/row/col/expected` 直接断言正式 `Board::CanPlantAt`，适合覆盖睡莲承载层、水路禁种与弹坑等网格规则。`add_crater` 用 `row/col` 在当前棋盘直接创建弹坑，可选 `timeLeft` 固定剩余秒数，专用于验证不同格子地形和寿命阶段的绘制资源。`set_plantern_gear`、`set_plantern_fuel`、`award_plantern_fuel` 与 `toggle_plantern_menu` 固定路灯花玩法/UI 状态；`assert_can_target` 直接断言统一雾中索敌许可；`set_zombie_mist_fuel_reward` + `kill_zombie` 用确定性奖励走正式死亡发起入口，先断言 `pendingFuelTenths`、再等待飞行结束断言实际到账，避免用概率用例验证到账/丢弃边界。`set_roof_runoff` 对昼夜屋顶生效，用 `phase=IDLE/WARNING/FLOWING`、`charge`、活动阶段非空 `rows` 数组和可选 `remaining/retainedCharge` 固定径流状态；旧脚本的单个 `row` 仍兼容。`set_weather_forecast` 固定公开预报、真实天气和揭晓倒计时，只用于天气 UI/失败提示的确定性测试；当 `actual=HEAVY` 时可用 `typhoonStrength=NONE/TYPHOON/SEVERE/SUPER` 与 `promptVariant=0..2` 固定待生效台风和同级预警文案。`show_image_prompt` 用 `image=HUGE_WAVE/FINAL_WAVE` 显示既有图片提示，供多提示并存与绘制顺序测试。`show_crazy_dave_dialog` 按当前关卡显式打开戴夫闲聊（`force` 默认 true），`advance_crazy_dave_dialog` 与 `skip_crazy_dave_dialog` 分别推进或完成对话；状态根节点 `crazyDave` 导出触发、页码、台词、轨道和最终几何，`crazyDaveResources` 锁定 reanim 与全部部件资源。`roll_weather_forecast` 只在晴天用 1-based `weatherRoll` 走正式动态权重与弱天气保底，再发布必定准确的锁定预报，可用 `revealIn` 固定揭晓倒计时。`set_typhoon` 只在大雨中生效，用 `strength=NONE/TYPHOON/SEVERE/SUPER`、`direction=NONE/HOUSE/FRONT` 固定台风状态；可选 `gustIn`、`directionIn`、`gustsRemaining` 和 `decayIn` 固定阵风、转向、预算与衰减计时，`roll_typhoon` 用 1-based `chanceRoll`/`strengthRoll` 和固定方向走正式概率、连续落空保底与动态强度边界。`reroll_typhoon_direction` 用 `directionRoll=1..2` 走正式风向二选一重抽，确定性覆盖继续同向与切换方向。`trigger_typhoon_gust` 启动一次不消费自动预算的正式阵风，可用 `plantMoveIn` 固定阵风开始后多少游戏秒结算植物（默认 0 保持旧脚本的立即结算），活动期间仍会连续吹动僵尸。`force_survival_round` 直接定位测试轮次、重建出怪池并刷新轮次派生的天气速度；`force_survival_round_clear` 走正式轮清入口。`summon_next_wave` 直接走正式 `Board::SummonNextWave()`，可用 `count=1..100` 连续推进并验证波次派生状态；`spawn_zombie` 可加 `frozen=true` 让新目标立即走正式冻结入口；`set_jack_pop_countdown` 按 `row/index/value` 只覆盖 RUNNING 普通小丑的剩余开盒秒数；`set_elite_jack_throw_countdown` 按 `row/index/value` 选择精英小丑，可用 `targetRow/targetColumn` 固定下一只盒子的地图合法落点，供飞行、边界行、伤害与存档做确定性验证；`spawn_wave_zombie` 额外要求 `mutationRoll=1..100`，以正式天气变异解析器创建波次候选，用于确定性测试条件变异和每波上限；候选超过上限时命令成功但不创建回退类型，与正式挑选循环的 `continue` 一致。`spawn_bullet` 直接创建对象池子弹，可固定 `velocityX/velocityY/damage` 以及投掷物的 `lobTargetX/lobTargetY/lobDuration/lobApexHeight`，用于断言风力、伤害、解析抛物线与对象池复位；名称表同时开放豌豆系、孢子、尖刺、星弹、卷心菜、玉米粒和黄油。`set_starfruit_shoot_cycle`、`set_cabbagepult_shoot_cycle` 与 `set_kernelpult_shoot_cycle` 都按 `row/col` 固定植物已累计时间与本轮间隔，只布置正式射击周期，不直接触发动画或发弹；玉米投手命令另可用 `butter=true/false` 固定下一发。`damage_plant` 按 `row/col/index`、`damage_zombie` 按 `row/index` 选目标并走正式 `TakeDamage` 链；两者的 `source` 可取 `PLANT/ZOMBIE/OTHER`（默认 `OTHER`），后者另可选 `penetrateShield`，用于来源词条、护盾、断肢和死亡动画测试。`squish_plant` 按 `row/col/index` 调用植物基类正式压扁入口，供绕过巨人/冰车/投篮车攻击时序独立验证植物侧表现。`show_plant_hp` 与 `show_zombie_hp` 用可选 `on` 布置同层血量文字，供截图验证组合实体布局。`set_adventure_level` 与 `force_trophy` 仅用于冒险进度结算测试；`survival_perk_refresh` 消耗本轮共享的一次刷新额度并重抽当前全部词条候选。植物/僵尸类型直接使用枚举标识符（例如 `PLANT_PEASHOOTER`、`ZOMBIE_FASTPAPER`），新增类型需要在 `Game/AutoTest/TestDriver.cpp` 的名称表中添加一行。
- **炉芯花与冰封阻断夹具：** `set_furnace_core_state` 按 `row/col` 设置炉芯花的 `cores=0..2` 与 `progress=0..10`，只布置权威资源状态且不重播声光；`attempt_ice_execution` 按稳定 ID 选择指定行/序号的处刑者与目标格植物并调用正式封存入口。专项必须断言成功保护时目标从未进入冰封、来源能力进入 `SPENT`，并覆盖重叠提供者顺序、资源耗尽回退、自身排除和存档。
- **冰裂钻机夹具：** `set_ice_crack_drill_state` 按 `row/index` 布置 `MOVING/CHARGING/SPENT`、剩余蓄力秒数与能力消费态；`interrupt_zombie_special_action` 走品种通用的未提交动作中断入口；`apply_winter_corrosion_to_zombie` 只对目标仍存在的冰制装备层施加独立腐蚀，并可用 `expectedChanged` 断言是否实际结算。三者均不直接生成地裂或伪造音效，专项应继续从正式更新边沿验证提交。
- **天气预报夹具补充：** 上述命令集中的 `actual=HEAVY` 限制是旧口径；当前只要公开预报或真实下一天气涉及 `HEAVY`，`set_weather_forecast` 就可用 `typhoonStrength=NONE/TYPHOON/SEVERE/SUPER` 与 `promptVariant=0..2` 固定公开警报/新大雨待生效等级。当前已是大雨且预报同档续期时，`typhoonStrength` 只固定公开预报，当前 Board 台风是揭晓实况；两者不同也会激活失败提示。`weather.forecastDisplayText`、`weather.failedForecastTyphoonStrength/actualForecastTyphoonStrength` 导出公开文案及失败卡片两边的台风等级，`weather.panelHeight` 与 `weather.nightRoofCharge.executionLineVisible` 用于锁定动态详情行。
- **完整选卡夹具：** `set_all_owned_cards` 只在进程内按正式冒险奖励顺序布置当前全部已实装卡，供完整选卡面板专项使用，不改冒险进度或真实 `PlayerInfo.json`。选卡状态投影导出当前页、总页数、实际活动/隐藏植物列表及分页按钮的资源、角度和相对锚点；`click target=choose_card_page` 在执行时解析当前分页按钮中心并走真实输入路径。
- **巨人锤击测试夹具：** `make_gargantuar_smash_ready` 按 `row/index` 选择处于 `SMASHING` 且尚未结算命中的巨人，把正式 `anim_smash` 推进到既有第 93 帧事件前；后续等待逻辑帧仍走目标快照、植物分层反应和命中音画的正式路径。
- **巨人投掷测试夹具：** `make_gargantuar_throw_ready` 按 `row/index` 选择处于 `THROWING` 且尚未脱手的巨人，把正式 `anim_throw` 推进到既有第 131 帧事件前；后续等待逻辑帧仍走生成、阵营继承、视觉锚点对齐和音画的正式路径。
- **急救员测试夹具：** `set_difficulty` 用 `value=1..4` 设置当前进程测试难度；`make_healer_ready` 只把活动急救员的冷却与重试归零，仍走正式选疗、前摇和结算，传 `all=true` 时在同一命令边沿同步放开全部匹配行的急救员，专用于动作边沿性能压力测试。`damage_zombie` 可选 `type` 先筛僵尸品种，再按稳定实体 ID 应用 `index`，适合同场多种防具的确定性修复验证。
- **植物伤害测试参数：** `damage_plant` 按 `row/col` 选择目标，可选 `type` 先筛植物品种，再用 `index` 打破并列；用于同格多层植物的确定性外伤验证。
- **麻痹测试参数：** `spawn_zombie` 可用 `paralyzedFor` 设置通过正式入口施加的麻痹秒数；用于验证中立控制与品种状态机的并行计时，非法时长或免疫目标会让命令失败。
- **植物生命夹具：** `set_plant_health` 按 `row/col` 选取该格顶层植物，并将 `value` 设置为不超过最大生命的当前生命值，只用于稳定覆盖指定反噬致死边界。
- **黄油状态夹具：** `butter_zombie` 按 `row/index` 调用目标的正式 `ApplyButter()` 虚入口，并用 `expectedApplied` 断言施加或免疫结果，供品种抗连控与存档边界做确定性验证。
- **通用僵尸控制夹具：** `apply_zombie_control` 按稳定 ID 顺序用可选 `row/index` 选择目标，`effect=SLOW/FROZEN/BUTTER/PARALYSIS`，`duration` 控制减速/麻痹时长，`expectedApplied` 断言正式入口是否接受；状态投影导出四类临时免疫余时、合并永久免疫后的 `controlImmunityMask` 和三类硬控状态。冻结返回 false 仍可能按正式寒冰菇语义造成 20 点伤害并保留未免疫的减速尾巴，脚本须分开断言伤害与控制。
- **黑夜屋顶雷荷命令：** `set_night_roof_charge` 仅对 `NIGHT_ROOF` 生效，用 `phase=CHARGING/WARNING/DISCHARGING`、`charge`、活动阶段的 `row` 和可选 `remaining/overcharge` 固定雷荷状态；只有实际跨越 `WARNING -> DISCHARGING` 才会结算一次实体效果，直接恢复/设置 `DISCHARGING` 不重复命中。`overcharge` 只在活动阶段生效，封顶25并在放电结束兑现为下一轮主电荷。自然满电时普通行与有效引雷实体统一选路；`dump_state.weather.nightRoofCharge` 导出 `guided/guideID/guideCandidateCount`、路线是否使用蒙特卡洛、耗时微秒、rollout/候选/样本数、最佳分和既有积累/阶段字段；植物另导出 `shutdown/shutdownTimerMs`，僵尸导出 `paralyzed/paralysisTimerMs/canBeParalyzed/groundHazardEligible`，异品种测试靶可从 `zombiesByType.<枚举名>` 稳定读取。
- **极夜雪原夹具：** `set_polar_environment` 用 `temperature/humidity/wind/direction/phase` 固定三仪表和白毛风阶段；`set_snow_hole` 用 `row/col/phase` 固定形成中或活动洞口，`seal_snow_hole` 走正式清穴语义。`weather.polarNight` 导出锁定计划、三实数/目标/阈值、趋势、强风方向、阶段余时、雪穴和待提交出生事务。

- **地图覆盖夹具：** `goto_level` 可选 `background=GROUND_DAY/GROUND_NIGHT/WATER_POOL/NIGHT_WATER_POOL/ROOF/NIGHT_ROOF/WINTER_GARDEN/POLAR_NIGHT_SNOWFIELD`，只在 AutoTest 场景创建时覆盖正式关卡背景；字段缺省时始终使用 `GameAPP::GetBackgroundID`。当前 5-9 正式使用白天 `ROOF`，6-1～6-9（内部 46～54）正式使用 `NIGHT_ROOF`；显式背景覆盖只用于隔离测试，禁止接入正常玩家入口。
- **扶梯测试夹具：** `add_ladder` 用 `row/col` 经正式 `Board::AddLadder` 在当前棋盘创建唯一扶梯，供攀爬、植物死亡、磁吸、台风换格与存档边界做确定性验证；`set_elite_ladder_scan_countdown` 用 `row/index/value=0..5` 只缩短目标精英扶梯的一次性行扫描倒计时，不直接结算能力；`ladders[]` 同时导出样式/贴图键、宿主存在性、二维换格视觉偏移及附件—宿主偏移误差的千分整数投影。
- **同步截图与测试状态：** `screenshot` 是等待型屏障：渲染器只有在 `IMG_SavePNG` 成功后才发布 ticket 成功，TestDriver 随后校验 PNG 存在且非空并写 `done`；脚本无需在截图后人为等待即可直接切场景。`reset_test_state` 显式恢复 `timeScale=1`、`devNoCooldown=false`、`devFreePlant=false`、`devSpawnPaused=false`、`monteCarloAIEnabled=true`、`advancedPauseEnabled=false`；`goto_level` 可传 `"resetTestState":true` 在切场景前复用同一复位函数，字段缺省时保持旧语义。状态 JSON 用 `timeScaleOn1000` 做倍速整数断言。
- **轻量蒙特卡洛 AI 测试：** `set_monte_carlo_ai` 用 `value=true/false` 切换 `GameAPP::mEnableMonteCarloAI`；`reset_test_state` 和带复位的 `goto_level` 都恢复为默认开启。状态 JSON 的 `monteCarloAIEnabled` 锁定总开关；蹦极与精英小丑导出各自的 targeting mode 和 rollout/候选/僵尸/卡槽计数，蹦极另导出详细植物数与压缩支撑数，急救员导出 `healerDecisionMode`、`healerDecisionAction`、`healerStrategicWaitMs` 及同组推演统计，黑夜屋顶满雷路线另导出 `route*` 统计。四类决策共用每次 rollout 最多 16 只僵尸的硬上限；详细植物上限 128，普通花盆/睡莲由 `simulation.supportOnly` 进入独立 64 格支撑数组。`smoke_zombie_monte_carlo_cap.json` 用 16 只实体锁定运行时入口，`smoke_monte_carlo_support_compression.json` 锁定支撑层不占详细容量且避雷花盆仍保留完整画像，纯数值 `plant-defense-monte-carlo` 测试锁定延迟候选、劫持者处决效用和同格阻挡层级。`stress_healer_monte_carlo.json` 用 `make_healer_ready all=true` 同步放开 10 名急救员并等待 ID 顺序的三固定逻辑步间隔预算全部完成；性能取证需加 `-Profile`，读取 `MC.Healer.Snapshot/Rollouts/Total` 的调用次数、单次平均/最大耗时，并结合 `GOM_Update` 与 `SceneUpdate_total` 最大值判断动作边沿尖峰，不能只看 60 帧平均 FPS。关闭开关后调用者必须保留原随机或确定性回退。`MainMenuScene` 也允许 `assert_state` / `dump_state` 读取这些 GameAPP 级根字段，供主菜单控制台走真实 CheckBox 点击路径验证。
- **高级暂停测试：** `set_advanced_pause` 用 `value=true/false` 切换 `GameAPP::mAdvancedPauseEnabled`；默认及 `reset_test_state` 均为关闭。状态 JSON 的 `advancedPauseEnabled` 锁定设置，`pauseGameplayInputBlocked` 锁定卡槽/草坪玩法输入是否被屏蔽：普通空格暂停且未启用高级暂停时为 true，`CHOOSE_CARD` 等非 `GAME` 状态也恒为 true。控制台测试必须走主菜单真实 CheckBox；Esc 完整菜单不承载此设置。
- **蹦极僵尸测试命令：** `set_bungee_altitude` 按 `row/index/value` 强制目标蹦极进入当前下降/上升阶段的指定离地高度；`set_bungee_bottom_countdown` 按 `row/index/value` 固定落地等待秒数，用于不新增动画帧事件地确定性覆盖落地、抓取、快速上升与离场。
- **迷雾测试命令：** `set_fog_weather` 用 `intensity=DEFAULT/SMALL/NORMAL/DENSE` 与 `duration` 固定当前合格迷雾关卡的基础雾、小雾、普通迷雾或大雾；`set_fog_forecast` 用同一组四档 `forecast/actual` 和 `revealIn` 固定独立雾势预报；`set_fog_dispersal` 用 `value=0..1` 固定台风驱散进度。`dump_state.fog` 导出档位、渲染层数、基础/有效左边界、逐列最大 alpha、可见雾格数、驱散百分比、有符号风向位移、预报、贴图分片加载数与动态大雾概率。通用雾场仍由 `NIGHT_WATER_POOL` 背景提供；固定复用完整迷雾的冒险关集中登记在 `AdventureProgression::HasLevelSpecificFogMechanics()`，当前仅 6-9 的 `NIGHT_ROOF`。迷雾脚本必须同时覆盖非资格关卡 no-op、6-8/6-9 边界、四档覆盖距离与层数、双向风偏移、完全吹散、停风回流、预报和关卡快照往返。
- **最终绘制坐标取证：** AutoTest 模式会采集 Animator 默认实例化与 `-NoInstance` 慢路径实际提交的世界四边形；所有 `AnimatedObject`（植物、僵尸、动画子弹与动画特效）按 tag 导出到 `animatedObjectsByTag`，包含 `renderProbeReady`、`renderPath`、`worldBounds`、相对视觉原点投影以及最近植物/僵尸 collider 关系。粒子按效果名导出到 `particleEffectsByName`，包含裁剪前实际粒子包围盒、相对发射原点投影、`clipRightXInt` 与最近实体关系。新增内容只把 C# 800×600 坐标当行为语义参考；稳定断言使用当前项目的格子/collider/最终几何相对量整数投影，并配合同步截图。修改 Animator 世界变换时还须让默认与 `-NoInstance` 同一静止用例的整数 `worldBounds` 一致。
- **僵尸分层受击观测：** `zombies.N.hitFlashMask` 与 `renderedHitGlowMask` 均以 bit0 表示本体/头盔/飞行额外生命、bit1 表示二类护盾；前者证明伤害层计时器，后者证明 Animator 实际轨道高亮。普通正面子弹命中持盾目标应为 `2`，大喷穿透同时伤盾与后层应为 `3`，等待白光结束后回到 `0`。
- **隔离关卡快照：** `save_level_snapshot` / `reload_level_snapshot` 的 `name` 只允许 ASCII 字母、数字、`_`、`-`，文件固定在当前脚本的 `autotest/out/<script>/snapshots/<name>.json`。保存复用正式序列化；重载先销毁旧 `GameScene`，再让同关卡的新场景在正常加载阶段用正式反序列化读取一次性路径。bullet 状态额外导出只读 `fromPool` / `poolType`，用于确认动画变种读档后仍归属原对象池槽位。
- **长时序隔离：** `set_spawn_paused` 以 `value=true/false` 暂停或恢复自然出波，不影响 `spawn_zombie`、`summon_next_wave` 等显式命令，适合成长、恢复和长计时测试；脚本离开隔离段前应显式恢复 `false`。
- **静止测试靶：** `spawn_zombie` 可加 `stationary=true` 把该实例的基础 Animator 速度设为 0，从而停止 `_ground` 位移；它不伪造冻结/减速状态，适合长时间射击成长与承伤验证。
- **合成输入（所有场景共用真实 click/key 路径）：** 现有 `plant`、`spawn_zombie` 等操作直接调用游戏逻辑，只覆盖 GameScene。驱动图鉴等非 GameScene UI 时使用 `click` / `key`；它们通过 `SDL_PushEvent` 注入合成事件，走与真实输入相同的路径（在下一帧 poll 时消费，并使用同一套 letterbox 坐标逆变换）。正常游戏没有运行时开销，因为非 AutoTest 模式下 `TestDriver::Update` 第一行就会返回。
  - `move_mouse`：`{ "op":"move_mouse", "x":440, "y":298 }`，只注入鼠标移动事件而不按键，适合截取悬停预览和 hover 状态。
  - `click`：`{ "op":"click", "x":570, "y":490 }`，可选 `"button"`（`left`，默认 / `right` / `middle`）和 `"hold_frames"`（默认 1，即按下到释放之间保持的帧数）。`x,y` 是**逻辑坐标**，与 UI 布局和 `dump_state` 的 x/y 使用同一坐标系；`target=trophy`、`target=restore_last_cards`、`target=choose_card_page`、`target=zombie_almanac_previous_page` 与 `target=zombie_almanac_next_page` 可分别在执行时解析奖杯、选卡按钮或僵尸图鉴翻页按钮中心。关卡选择页另提供 `target=game_select_previous_page`、`target=game_select_next_page`，以及带内部关卡号 `level` 的 `target=game_select_level`；后者只允许点击当前页实际创建且可用的入口，未解锁或其他页关卡会令脚本失败。冒险入口默认定位当前可挑战关所在页；生存入口只有在对应大关全部通关后才创建。状态投影的 `gameSelectSurvivalUnlockAreas` 锁定集中定义表中的解锁大关顺序。一次 click 会跨帧完成（按下沿 → 保持 → 释放沿）；若下一条命令要观察释放回调产生的状态，至少再等待两个 `wait_frames` 计数，让释放事件经过一个真实输入处理帧。
  - `assert_state`：`{ "op":"assert_state", "path":"perks.stacks.PLANT_DAMAGE_UP", "equals":3 }`，断言对象与 `dump_state` 写出的状态 JSON 相同。`path` 使用点分段；纯数字段用于索引数组（如 `zombies.0.type`）。数值字段也可用 `atLeast` / `atMost`（可同时给出）做闭区间断言。不匹配或路径缺失会失败并返回 exit 1。不要对浮点字段（如 `zombieHealthMult`）使用 `equals`，因为它执行 JSON 精确比较；优先断言整数投影字段（如 `plantDamageOn100`）。
    `ZombieAlmanacScene` 也支持这两条命令，导出 `scene`、`adventureLevel`、`encounteredEliteDancer`、完整的 `zombieAlmanacEntries` / `zombieAlmanacEntryCount`、当前页 `zombieAlmanacPageIndex` / `Number` / `Count`、`zombieAlmanacVisibleEntries` / `EntryCount`、前后翻页按钮状态，以及 `zombieAlmanacSelected` 和右侧详情 `zombieAlmanacPreview`。这些字段用于断言图鉴随冒险进度解锁、当前关不提前泄露、分页和详情动画状态；`encounteredEliteDancer` 是 PlayerInfo 的永久遭遇标记，但 AutoTest 只验证同一进程内的内存状态，不会读写真实玩家存档。
  - `key`：`{ "op":"key", "name":"space" }`，可选 `"action"`（`press`，默认，完整点击 / `down`，仅按下沿 / `up`，仅释放沿）。`name` 是键名字符串：`a`–`z`、`0`–`9`、`space` / `enter` / `escape` / `tab` / `backspace`、方向键 `up` / `down` / `left` / `right`、`f1`–`f12` 等；新增键名需要在 `TestDriver.cpp` 的 `kKeyNames` 中添加一行。
- **隔离性：** AutoTest 模式默认短路所有玩家存档读写（不读取或写入 `saves/`）；每次进入关卡都是确定性的全新关卡；`-Seed N` 固定随机种子。只有必须复现真实关卡存档问题时才显式加 `-AutoTestLoadSave`：此参数允许 `LoadLevelData` 从当前构建目录的 `./saves/` 读取关卡存档，但玩家设置仍用 AutoTest 默认值，且保存和删除入口继续短路，因此是严格只读模式。脚本快照是唯一显式写入例外，只能写当前脚本输出目录；禁止临时关闭 `GameAPP::mAutoTestMode` 绕过保护，否则可能触发真实存档写入、删除或迁移。
- **植物状态观测：** `dump_state` 根节点提供 `plantCount`、`bulletCount`、`repeatingShootingHeadCount`；Shooter 植物条目另含 `headTrack`、`headAnimPlaying`、`headAnimPlayState`，可配合 `assert_state` 验证附加头部 Animator。`scaredyShroomsByCell.<row_col>.fearState` 按格稳定导出胆小菇四态，不受同格南瓜成为 `topPlantsByCell` 的影响。
- **累计种植次数：** `plant` 可传 `expectedSuccess=false`，断言正式创建入口拒绝且不生成实体；默认仍要求成功。`eliteScaredyShroomsPlanted` 导出本关累计次数，`loadRestoreActive` 导出读档生命周期是否尚未结束。`smoke_elite_scaredyshroom_quota` 覆盖轮间选卡读档、新局、模仿者预占/变身以及死亡和铲除不返还。
- **示例：** `autotest/scripts/demo_peashooter.json`（验收脚本）以及各子系统的 `smoke_*.json`。

- **冬季地面冲击夹具：** `resolve_winter_ground_impact` 按 `row/col` 选择当前战斗顶层植物，以 `kind=COLLISION/GROUND_CRACK` 调用植物通用冬季冲击语义；`expectedIntercepted`、`expectedContainsScatter` 与 `expectedDownstreamMultiplierOn1000` 直接断言原子响应。该命令只替代尚未实现威胁的动作提交，不施加伤害或伪造雪橇落点。
- **寒潮预报依赖夹具：** `disrupt_cold_wave_forecast` 只调用 Board 正式干扰入口；`set_melt_snow_pult_shoot_cycle` 与 `set_melt_snow_pult_salt_state` 分别固定融雪投手本次出手和库存/蓄力状态。`meltSnowPultsByCell` 导出库存、蓄力与观测预报状态，bullet 条目的 `winterCorrosionDamage` 只投影盐晶携带的独立目标层腐蚀值；脚本仍须断言普通目标只承受基础 20 点本体伤害，并覆盖干扰前已离手盐晶的存档往返。

### 矿场9-3/9-4专项

`smoke_mine_pair*` 覆盖第二组地形、正式波次、雾潮、声波、晶角冲撞与跨品种交互。
`set_mine_fog` 在 `SupportsMineFog()` 允许的关卡设置雾潮已过游戏秒（`elapsed=-1`为无雾）和下一波，用于隔离伤害与视觉；正式首次/重复触发由 waves 脚本验证。第三组使用 `smoke_mine_third*` 和 `autotest/verify_mine_third.py` 检查实际波次、经济账本与合法召唤。
`wait_value` 与 `assert_state` 使用同一状态投影和点路径，但等待 `equals` 状态出现才继续，不直接提交能力；适用于冲撞开始/结束边沿、时间锚结算和声波已发射，仍受命令 `timeout` 保护。
`mine` 投影增加岩壁数量、雾强度/计时/下一波和晶角当波计数；`echoWaves` 导出冻结路图、已命中ID及冰墙标志。`plant` 是直接创建夹具，不扣卡费；成本验证须走真实卡槽/草坪点击。

### 全局模态与图鉴往返

`smoke_mainmenu_skip_second_area` 和 `smoke_adventure_entry_continue` 用根字段 `adventureEntryNotices: true` 验收正式入场提示与自动戴夫流程，覆盖 1-1 两种一次性选择、补齐奖励、主菜单旧按钮移除，以及 10-1 戴夫看完/跳过、11-1 战前支援与戴夫结束后的模式选择和新局重复询问。`smoke_cold_storage_spawn_choice` 另覆盖随机出兵付款、真实重开、两种模式读档不询问、设备付费/保护/预算及指挥官技能禁用；`smoke_cold_storage_random_economy` 验证自然随机波次、工人收益与雾/雷荷操作不重置出兵节奏。普通专项默认关闭此字段并选择原指挥官，避免提示阻塞既有夹具，仍不读写真实玩家存档。`click target=message_box_button` 用可选 `index`（从 0 开始）定位顶层弹窗创建顺序中的按钮，点击仍走 SDL 输入路径。

`smoke_plant_reward_almanac` 覆盖真实奖杯结算后的新植物奖励页、无奖励/重打/已有卡跳过，
以及下一关选卡和返回首页两条导航。植物图鉴与奖励页共享 `plantAlmanacReward/Selected/Name/DescriptionLineCount/PreviewReady`
投影；截图与 dump 必须使用不同文件名（例如 `.png` 与 `.json`），避免后者覆盖截图。

`smoke_modal_navigation` 覆盖三层弹窗、背景按钮/滑块隔离、逐层取消与图鉴返回；`activeMessageBoxCount` 导出当前活动层数，图鉴索引/植物页的 `almanacReturnLevel` 为游戏来源关卡，首页来源为 -1。往返前后的 dump 与正式 snapshot 用于比较阳光、卡槽、对象和 Board 状态；不要把场景跳转成功当成原局恢复的充分证据。

植物图鉴分页使用 `click target=plant_almanac_previous_page/plant_almanac_next_page` 走真实按钮输入；
`plantAlmanacPageIndex/PageCount/EntryCount/VisibleEntries/VisibleEntryCount` 与前后按钮状态检查实际活动卡片和导航。
`smoke_plant_almanac_pagination` 覆盖完整卡池、隐藏卡片不响应点击、重进首页以及空页/满页/刚溢出的边界；
`smoke_plant_almanac_three_pages` 用 `set_owned_cards.cards` 在隔离内存中重复现有卡片，模拟未来超过两页的目录。
该夹具只接受已注册植物，允许空列表，不读写真实玩家存档；正常完整卡池仍使用 `set_all_owned_cards`。

### 小游戏专项

`smoke_minigame_last_savings.json` 从 `click target=main_menu_minigames` 进入独立选关页，以一次真实卡槽/草坪点击验证扣费，再用总成本 2875 阳光的固定阵型夹具与 125 余款验证卡池限制、无阳光掉落、快照往返、自然十波与奖杯返回；固定阵型夹具不代表完整卡槽布阵操作已被验证。输入阶段用正常倍速，只有等待战斗时加速；可见执行期间保持玩家输入与脚本分开，避免真实操作改变预算。`miniGame` 根投影由关卡号派生，沿用 `sun/normalSunCount/smallSunCount/nextWaveCountdownMs` 等现有权威投影。`smoke_minigame_navigation.json` 覆盖零预算不能落种、失败重开与冒险上次选卡隔离。


- **可见点击诊断：** `click` 命令可选 `trace=true`，在按下后与释放前将实际鼠标位置、目标矩形内按钮的 pressed/hovered 状态写入 `run.log`；仅增加日志，不绕过 SDL 输入和模态命中。`smoke_adventure_skip` 保留此取证，并覆盖满页选关确认框的最终绘制层级。


### 模仿者目标分页

`smoke_imitater_pagination` 使用 `click target=imitater_previous_page/imitater_next_page` 走真实翻页按钮，
`imitaterPagination` 导出独立页码、页数、实际活动候选及导航显隐/可用/纹理状态；完整候选仍在
`chooseCardImitaterDialogOptions`。`set_all_owned_cards` 可指定 `maxCards` 截取正式奖励前缀，验证早期单页卡池；
省略该字段仍包含全部已实装奖励，夹具只修改AutoTest内存。


### 水岸洪水

`smoke_engineering_ship_pressure` 从正式最终波验证多轮增援、同时上限与腾位补兵、半血双连炮的逐发预警、追击重新锁格、两发各自的打断和存档往返，以及有植物行的换位选择。运行后执行 `python autotest/verify_engineering_ship_pressure.py`，用稳定 ID 检查读档不补兵和半血护卫构成；`--generate` 重建脚本。既有 `smoke_engineering_ship_progression/combat/controls/edges/targeting` 配合 `verify_engineering_ship.py` 验证关卡入口、无巨人护卫、承伤、控制和品种配额；连续换位另用 `smoke_engineering_ship_relocation` 与同名 Python 验证器。

`smoke_lotus_pult`、`smoke_salvage_zombie`、`smoke_waterside_second_progression`、`smoke_waterside_second_edges` 分别覆盖两栖与独立分裂弹、打捞与控制中断、12-2 奖励与双重出怪上限、命中粒子及重潜/锚藕交互。运行后执行 `python autotest/verify_waterside_second.py`，以稳定目标 ID 检查分裂去重、逐只伤害和在途恢复，以上层植物 ID 检查拆基座前后的保留。`--generate` 重新生成这四份脚本；资源验证同时核对实际 reanim、纹理键与粒子提交，不以 manifest 代替加载证据。

`smoke_waterside_overflow` 用真实降雨越过满水边界，覆盖溢流环、锁定预警、临时补盆、目标替换、读档及退水；`smoke_waterside_foundation` 覆盖整组台风/搬运、双格原子移动、真实铲子和巨人五层砸击。运行后执行 `python autotest/verify_waterside_overflow.py`；用稳定 ID 核对保留和迁移，不能只看同格类型。修改溢流环 shader 时用同一脚本另存诊断副本，分别配 `-NoInstance` 和 `-Renderer=opengl -OpenGL33`，保留独立输出与同步截图。

`smoke_waterside_flood` 覆盖双底座救援、多格承载、溺亡与缺盆宽限、静止快照和禁水品种的真实波次；`smoke_waterside_flood_weather` 覆盖 12-2 门禁、五倍晴天排水时长、暴雨与台风、连续水面及天气快照。运行后执行 `python autotest/verify_waterside_flood.py`。`set_waterside_water` 只供固定边界夹具，不能替代自然雨水累积验证；`set_wave_spawn_list` 只改变本夹具候选名单，仍用正式选型/选行/预算生成。

水面 shader 或仪表提交改动用三个 `smoke_waterside_flood_shader*` 场景：基本版用默认 Vulkan，`_noinstance` 配 `-NoInstance`，`_opengl` 配 `-Renderer=opengl -OpenGL33`。核对涨水、全图水面、圆盘边缘和原始泳池截图，并检查所选后端与资源警告。

`smoke_waterside_flood_world` 覆盖四周场外水域、待机推车浮沉/触发/存档、满水不创建雨花、旧冰道清除及暴雨预报误报的台风元数据往返；`smoke_waterside_flood_zombies` 覆盖普通/精英海豚入水中退潮、车辆、出土矿工/潜雪、破气球、雪橇散队和涨退水期间投篮动作。`smoke_waterside_flood_pogo` 在固定起落相位检查普通/精英跳跳的水中裁剪、无阴影、退水与存档。用稳定 ID 核对保存前后整组实体；雪橇散队进入原池的成员在退潮后仍应处于水中，不能要求全部成员统一变干。
