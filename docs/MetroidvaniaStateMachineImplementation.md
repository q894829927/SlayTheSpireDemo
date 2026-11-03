# 平台角色状态机实施记录

日期：2026-11-03。方案基线：`eab3bb3`；代码基线：`fe1cdb7`。
用户已授权：先整理行为入口，再迁移 AnimBP，保留跑跳与近战手感，优先 UE MCP，必要编辑器操作交由用户。
专用合同为 [状态机方案](MetroidvaniaStateMachinePlan.md)。当前状态：**A／B 迁移已实施；跑跳、近战规则及状态图调试 USER_REPORTED_PASS。C 身体协同修正版已交付；攻击观感仍未通过，用户要求先保留现状、下一步再调（USER_DEFERRED）。**

## A：统一行为请求与取消

Character 集中生命周期、取消期间和跨动作准入，新增角色攻击请求；Controller 攻击走角色入口。
保留组件公开请求的兼容性，Melee／Movement 直接调用也先检查 Character，随后由组件检查其原有数值、冷却和资源。
没有另存可变 ActionState、攻击／冲刺布尔真值或重复计时器。

- 攻击期间仍可接收原单槽缓冲；补刀开始前重新检查准入。
- 冲刺期间的跳跃保持原输入缓冲，生效前不消耗跳跃次数；普通移动和跳攻继续并行。
- R、落坑与 EndPlay 共用取消清理；先清输入意图再取消冲刺。R 保留原位置及资源复位，EndPlay 关闭入口而不传送。
- 命中回调同步取消后，不继续旧攻击的后续目标或覆盖新攻击的采样状态。
- 新增断言复用既有 fixture，覆盖组件绕过、冲刺期间跳跃缓冲、同步复位和有效对象结束生命周期后的入口关闭。

### 自动门禁

| 检查 | 当前状态 |
|---|---|
| 规定工程生成／Editor 构建 | PASS，8.97 s／110.71 s；`Saved/Logs/StateAProjectFiles.log`、`StateABuild.log` |
| `SlayTheSpireDemo.Metroidvania` 聚焦套件 | UE MCP 显式执行 11／11 PASS、0 errors，3.2518747 s；[a-automation.json](references/metroidvania/state-machine/a-automation.json) |
| 旧地图、资源与用户改动保护 | SHA 核对通过，包含源模板、独立副本、角色 BP、两张地图、材质、用户 HUD 与 Editor 配置；[a-preservation.json](references/metroidvania/state-machine/a-preservation.json) |

本次 11 项包含既有 Movement 4、Melee 4、Manny 3，用例内部新增断言而未增加套件数量。
实际报告保留 101 条缺少 mesh 时读取 `hand_r` 的警告：故意清空网格用例 100 条、`Melee.BufferAndReset` 1 条；不记为零警告。
开始攻击回调内复位已有运行断言；命中回调取消后的时钟快照保护另有源码审查，不将其宣称为独立用例通过。

A 没有动画或布局变更，不单独新增人工视觉门禁。B 的动画迁移需要用户实际 PIE 验收。
A 已形成独立本地提交 `5f9984c`，随后开始 B 的实现。

## B：可视化 AnimBP 迁移

状态：**实现及建图源码已准备，B 的构建、资产生成与全部执行门禁尚待验证。以下描述实现合同，不将源码检查记为运行通过。**

### 原生数据与真实动画图

目标资产为 `/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/ABP_MVCharacter`，父类为 `UMVAnimInstance`。
原生完整 `FAnimNode` 图、自定义 Proxy 根节点及节点工厂已移除；`UMVAnimInstance` 仅在
`NativeInitializeAnimation`／`NativeUpdateAnimation` 提供游戏线程快照、采样时钟和原有 Root／持剑数学。
真正的状态、转场、序列采样、混合及骨骼节点由 AnimBP 执行并可在编辑器中查看。
原生角色默认优先加载目标 AnimBP 生成类；缺失时回退原生数据类，Gameplay 仍能运行。

| 层次 | B 实现合同 |
|---|---|
| Locomotion 状态机 | `Grounded`、`Jump`、`DoubleJump`、`Fall`、`Land` 五态，20 条定向转场；只读各目标的互斥快照条件 |
| 地面与落地 | Grounded 使用 Idle／Run 混合；Land 使用同一地面采样再按 `LandingAlpha` 叠加落地。普通转场 0.07 s，Land 进出转场为 0，由原 0.14 s 内层衰减完成落地混合 |
| 外层冲刺 | 状态机与 Dash Evaluator 由 `DashBlendAlpha` 混合，保留 `TransitionTime` 的指数平滑；冲刺覆盖期间底层状态与时钟继续更新 |
| 骨骼链 | local→component 后依次应用 19 个 ModifyBone：root 锁定、右上臂／前臂／手、右手 15 个指节，最后 component→local→输出 |
| Root／持剑 | root 平移／旋转使用参考姿势；右臂／手为 component 空间 Replace，指节为 parent-bone 空间 Additive。保持右手剑挂接和原持剑方向数学 |

六个原片段均改用 SequenceEvaluator 和六个可复位快照时钟：`IdleAnimationTime`、`RunAnimationTime`、
`JumpAnimationTime`、`FallAnimationTime`、`LandingAnimationTime`、`DashAnimationTime`。
同一片段在不同状态中的 Evaluator 共享时钟；Grounded／Land 的 Idle 和 Run 相位一致，Jump／DoubleJump 共用跳跃采样。
Idle 以 1 倍推进，Run 以 `RunPlayRate` 推进并各自循环；Run 速率仍按 600 cm/s 基准限制于 0.25～1.8，
`GroundBlendAlpha` 仍按 speed／150 和原指数平滑计算。
Jump／Land／Dash 为有界单次采样，Fall 循环；离开状态后的输出时钟继续推进，供过渡中的姿态采样。

`JumpSerial`／`DashSerial` 只在实际接受跳跃／冲刺的位置记录事实，拒绝的请求不递增。
动画比较序号重启时钟，因而地面缓冲再次起跳即使 `JumpCurrentCount` 仍为 1、或二段跳尚在同一上升状态，也能重新采样。
`ResetVisualAnimation` 清六个时钟、混合和落地余量，并同步序号基线；不更改 Gameplay 状态。
上肢攻击继续读取 `Visual.GetAttackPose` 的冻结视图，保留约 35 ms 命中姿态停顿，不暂停移动、跳跃或世界时间。
没有复制动作准入、独立可变 ActionState、伤害窗口或新的 Gameplay 真值，A 的准入与原数值保持。

### 建图工具与运行依赖

完整状态／转场通过现有 Editor-only Tests 模块内的固定原生 builder 调用 UE Schema 创建，
源码为 [MVAnimBlueprintBuilder.cpp](../Source/SlayTheSpireDemoTests/Private/MVAnimBlueprintBuilder.cpp)。
builder 仅用于编辑器制作和检查，产物使用 Runtime 父类、原生快照和引擎标准动画节点；
运行时资产不得依赖测试模块或制作函数，不新增 helper runtime AnimNode、模块或插件。
资产实际创建、编译保存、重载及依赖检查仍须经过下表门禁；不能只凭 builder 源码宣称真实图已通过。

### B 执行门禁

| 检查 | 通过条件 | 当前状态 |
|---|---|---|
| 规定工程生成／Editor 构建 | 按根规则先生成后构建，原生快照与 Editor-only builder 均可编译 | PASS，首轮 13.63 s／671.52 s；清理工厂节点后 10.25 s／21.23 s；`Saved/Logs/StateBProjectFiles*.log`、`StateBBuild*.log` |
| 实际 AnimBP 生成／编译／保存 | 真实资产父类正确，五态／20 转场与最终姿势链连通，编译保存成功 | PASS，0 errors／warnings；[b-authoring.json](references/metroidvania/state-machine/b-authoring.json) |
| 资产与运行依赖 | 六个本地片段／骨架正确，图只读快照，无测试模块运行依赖；重开后内容保持 | PASS，真实重载、编辑图及烘焙图检查；[b-reload.json](references/metroidvania/state-machine/b-reload.json) |
| 聚焦自动化 | 验证 A 规则回归、成功序号及重播、Reset／空表现退化和实际 AnimBP 装配 | PASS，UE MCP 显式 12／12、0 errors、3.7493181229 s；[b-automation.json](references/metroidvania/state-machine/b-automation.json) |
| 真实原图 PIE | 被控角色使用目标 AnimBP 实例，实例核对后回调退役 | PASS，实际精确 ABP 生成类，无输入注入；[b-pie.json](references/metroidvania/state-machine/b-pie.json) |
| 用户物理 PIE | 按下方清单确认连续动画与原手感 | `USER_REPORTED_FAIL`：攻击身体协同不足，修正后须复验 |

首轮生成已编译但未保存：保存前检查识别到引擎工厂自动插入的未连接 `TryGetPawnOwner` 模板调用。
仅清理新资产 EventGraph 的两个模板节点后重新生成，严格的写／调用节点数检查保持为 0；原生更新独立运行。
定向保存新 AnimBP 和角色 BP 的 Anim Class 后，63 个受保护文件保持原 SHA，包含模板／副本、原地图、材质、用户 HUD 和 Editor 配置。
[b-preservation.json](references/metroidvania/state-machine/b-preservation.json) 另记这两个授权资产的哈希。

第一次聚焦套件未完成：新增 R 断言只等待 0.18 s，未覆盖 fixture 从出生点下落及 0.14 s 落地混合，实际仍处于 Land。
另外，既有 Melee 销毁用例在 GC 回收后对 raw Character 调用 `IsValid`，导致 `UObjectArray.h:1083` 断言退出。
修正为等待物理落地及落地混合，并即时断言六个时钟已归零；Melee fixture 改用弱引用，保留销毁后无补刀的原断言。
未关闭 GC、删除测试或改变 Gameplay；修正后规定生成／增量构建 PASS，8.84 s／23.02 s（`StateBProjectFilesTests.log`／`StateBBuildTests.log`）。
中断的套件不记为通过，后续以完整重跑报告为准。

第二轮 11／12，唯一失败为快速 Fall→Grounded 重入：UE 5.8 的新转场默认启用惯性混合回退，
但本方案没有惯性节点。建图工具现显式使用 StandardBlend 并关闭该回退；现有新 AnimBP 的 20 条转场按相同设置定向编译保存。
实际编辑图／烘焙图的惯性回退及非标准混合计数均为 0，[b-transition-fix.json](references/metroidvania/state-machine/b-transition-fix.json)。
修正后规定生成／构建 PASS，11.06 s／20.64 s（`StateBProjectFilesBlend.log`／`StateBBuildBlend.log`）。
MCP 可取得状态图，但其通用节点枚举仅返回 K2 节点；转场制作与本次定向修正均使用已验证 UE 原生接口，无桌面自动操作。

最终 12 项包含 Movement 4、Melee 4、Manny 4。101 条缺网格 `hand_r` 警告实际归属为故障注入 100 条、
`Manny.ResetClearsPresentation` 1 条，不记为零警告。报告在后续攻击表现修正前取得，不自动扩大为修正后证据。

用户对本次人工清单反馈：“攻击动作只有手动，其他部位没动，显得很僵硬”。这是明确的表现未通过；
不能沿用原 Manny 的历史人工 PASS，也不能用本次 12／12 替代。迁移实现先独立本地提交，继续修正攻击身体协同，
伤害窗口、准入、移动参数和胶囊控制保持原合同。状态图调试及其余手感未获单独确认，不推断通过。

### 用户中文验收清单

在原 `/Game/SlayTheSpireDemo/Metroidvania/Maps/L_MV_3CLab` 用物理键鼠验收。
代理优先使用 UE MCP 和原生工具，不使用桌面自动点击或按键替代本清单。

1. 用 A／D 反复启动、停止和转向。预期待机／跑动过渡自然，脚底位置与身体比例保持，剑仍在右手，没有新滑步或瞬间扭曲。
2. 用 Space 检查长短跳、二段跳及落地前再次按跳。预期每次实际跳跃都重新起姿，二段跳和落地缓冲不会沿用上一次快结束的姿态；输入响应保持即时。
3. 在地面和空中按 Shift，并在冲刺末段按跳。预期冲刺平滑覆盖／退出，底层空中姿态继续更新，胶囊位移与冷却规则保持，模型不因 root 轨道漂移。
4. 左右分别检查地面及空中左键挥剑与命中。预期攻向、握剑与刀光衔接保持，上肢命中短停顿不拖住腿部、跳跃或移动，不延迟伤害窗口。
5. 在跑动、跳跃、冲刺或挥剑中按 R，再立即移动／攻击。预期恢复原出生状态，没有旧采样、刀光、火花、僵住姿态或幽灵补刀；落地动画不锁输入。

反馈请说明是否通过、具体操作及异常。静态截图、图结构检查或 C++ Automation 不能替代连续动画与人工手感回执。
B 的自动结果如上；人工未通过，后续修正仍需用户反馈，不扩大为完整 P2 或 packaged-game／Shipping 验收。

## C：攻击身体协同修正与本轮收口

B 实现提交为 `b7d0144`，在记录人工表现失败后独立提交，随后根据用户反馈补充本批。
采用已安装 UE 5.8.1 的 Epic Manny 徒手攻击片段 `MM_Attack_01` 提供全身动势，不迁移模板 Combat Montage、Notify 伤害或角色逻辑。
四个候选经原生 21 点姿态采样比较；选择的 1.0 s 片段具备明显的躯干、骨盆和双臂动作，右手约在 0.4 s 到达前方接触位置。
[来源与实际采样](references/metroidvania/state-machine/c-attack-source.json) 保留源哈希、版权归属及候选信息；这是徒手动作的持剑改编，尚未达到专用剑术动画的观感要求。

新增唯一正式动作资产为 `Manny/Anims/Combat/MM_Attack_01`。原生 Duplicate／ReplaceSkeleton 将它绑定到项目副本骨架，
设置本地 Manny 预览并清理缺失的 LS 编辑源软引用；四个临时候选已移回 `Saved`，原始 29 包保持。
保存及真实重载依赖中只引用本地骨架／网格与既有引擎资源，没有旧角色路径、缺失编辑源或 `TP_ThirdPerson` Gameplay 模块。

姿势链在 Dash 后加入两个同时间的 Attack Evaluator：先按 `AttackFullBodyAlpha` 混合静止地面全身姿势，
再从 `spine_01` 分层混入躯干及双臂。跑动／空中时，全身权重约以 0.05 s 衰减，腿部继续原移动图。
攻击时淡出原右臂及手指硬修饰，收招恢复原 Ready 持剑。RootLock 仍在动作混合后，骨骼不控制胶囊。

采样时间直接来自 `Visual.GetAttackPose` 的冻结阶段／进度：前摇映射源 0～0.4 s、生效段 0.4～0.6 s、后摇 0.6～1.0 s。
权重在前摇升起、后摇回落；没有新增攻击权威计时器或动画结算回调。站立全身姿势可随命中短停顿冻结，跑跳腿部及 Gameplay 继续。
R 清理攻击时间和两种权重。原 0.08／0.10／0.16 s 攻击时序、输入缓冲、移动参数、准入与伤害规则未改。

| 本批门禁 | 实际结果 |
|---|---|
| 规定生成／Editor 构建 | PASS，8.14 s／78.01 s；`AttackBodyProjectFiles.log`／`AttackBodyBuild.log`。构建有 1 条 Editor 作者工具 `GetObjectsWithOuter` 旧重载的 C4996 提示，不记为零警告 |
| 动作副本及攻击图编译保存 | PASS，真实新副本、7 个片段、2 个攻击 Evaluator、1 个分层混合、最终骨骼链；[c-authoring.json](references/metroidvania/state-machine/c-authoring.json) |
| 真实重载与受控 PIE 实例 | PASS，使用目标 AnimBP 生成类；[c-reload.json](references/metroidvania/state-machine/c-reload.json)、[c-pie.json](references/metroidvania/state-machine/c-pie.json) |
| UE MCP 聚焦套件 | 13／13 PASS、0 errors、3.7474827766 s；100 条缺网格故障注入警告；[c-automation.json](references/metroidvania/state-machine/c-automation.json) |
| 原资源保护 | 64 文件原 SHA 保持（含 B 角色 BP）；仅现有 AnimBP 与新增动作包为授权资产变化；[c-preservation.json](references/metroidvania/state-machine/c-preservation.json) |
| 跑跳／冲刺／复位／状态图人工调试 | 用户明确回复“其余操作和图调试都正常”，记为 `USER_REPORTED_PASS` |
| 攻击观感 | 用户回复“仍有问题，先暂时这样吧，下一步再调整”，记为 `USER_DEFERRED`；当前攻击观感未通过，不记为已封板 |

新增 `Manny.FullBodyAttackIntegration` 复用现有世界夹具及同相位无攻击对照，检查真实脊柱／左臂运动，
跑动与空中的双脚输出保留、Root 稳定及 R 后实际 Ready 恢复；没有用快照数值代替骨骼输出。
临时预览钩子已退役，正常镜头的新 PIE 交由用户验收；未完成的一次近景采样不作为视觉通过证据。
用户要求暂停本轮攻击调参，因此本轮停止继续优化；后续再处理专用持剑动作、挥击方向与身体协同观感，不自动展开新连招或受击系统。
