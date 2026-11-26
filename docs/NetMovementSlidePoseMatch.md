# FootOut 退出姿势匹配

范围：只调整滑铲退出的选帧与混合。用户于 2026-11-18 确认接入 UE 自带 Pose Search；C++ 和编译由 agent 完成，编辑器资产由用户配置。CharacterMovement 继续负责位移、碰撞和网络预测。

## 从游戏动画示例确认的行为

只读检查 `E:/UE_DEMO/游戏动画示例` 中的 `SandboxCharacter_Mover_ABP`、`CHT_MoverCharacterAnimations_PoseMatch`、FootOut 通知和源骨骼 Blend Profile，保存了[源配置摘录](references/net-movement/slide-exit-pose-match/sample-settings.json)。这里参考的是示例的 **State Controller → Chooser Pose Match → Blend Stack** 路径；示例还有另一条 Motion Matching 图，不能把两条路径的参数混为一谈。

1. Chooser 根据当前状态选择退出动作；Pose Search 列读取 Pose History，输出匹配帧的时间。Chooser 输出结构里的 `StartTime=0` 是初值，不代表退出总从第 0 秒开始。
2. 站立和蹲姿退出混入 **0.5 秒**，跑动退出 **0.2 秒**；曲线均为 `QuadraticInOut`。
3. `FastFeet_FastRoot` 是 **Time Factor** Blend Profile：root 为 0.5，双腿和脚部 IK 为 0.75，其余骨骼为 1。不同骨骼可以用不同时间接近目标姿势。
4. `PoseSearchExcludeFromDatabase` 排除不用于搜索的帧；`PoseSearchBlockTransition` 阻止把对应帧选为新的进入点，不是禁止离开当前动画。源站立退出可进入区间约为 0.243–0.643 秒，跑动约为 0.174–0.411 秒，蹲姿约为 0.055–0.292 秒。

## Demo 接法

退出时只查询一次相应数据库，用返回的 `SelectedTime` 播放完整 Manny 动画，再正常往后播放。不会每帧重新跳转。现有 DefaultSlot、进入／循环切换、退出归还行走的逻辑继续使用。

数据库未绑定时仍使用 `Slide Exit Start Time` 的手动路径，方便分步配置。绑定数据库后，找不到 Pose History、没有有效候选或选到错误素材会在 Output Log 报错／警告，并明确说明使用手动起播时间；这种结果不算姿势匹配通过。

本 Demo 每个出口只配置一段动画，先使用姿势通道选取起播帧。站立匹配参考源 `PSS_SM_CMC_Idles` 的骨骼位置与权重；跑动也使用这一小型姿势查询。示例跑动 Schema 还包含轨迹，当前不复制它的整套运动预测与多动作选择图。

## 编辑器操作顺序及原因

以下均在 Demo 内操作；保留用户导出的五段完整动画和通知。

1. 打开 `ABP_Unarmed` 的顶层 AnimGraph。在最后的姿势处理节点与 `Output Pose` 之间插入 **Pose History**，让全部最终姿势经过它。选中节点，在 Details 中将 **Tag** 设为 `SlidePoseHistory`。C++ 按此名称寻找历史节点；放在最终输出前，是为了查询实际显示的姿势。
2. Pose Count 设为 **2**，Sampling Interval 为 **0**；Collected Bones 加入 `foot_l`、`foot_r`、`pelvis`、`spine_05`。它记录每帧姿势，供松开 Ctrl 时查询。Compile、Save。
3. 在 `Content/SlayTheSpireDemo/NetMovement/Characters/Manny/FootOut_Learning` 新建 Pose Search Schema，命名 `PSS_NM_SlideExit`。Skeleton 选择该目录所用 Manny 的 `SK_Mannequin`，Sample Rate 为 **30**。必须使用 Demo 自有骨骼，不能保留源 UEFN 骨骼。
4. Schema 的 Channels 只保留一个 **Pose Channel**，Input Query Pose 设为 **Use Character Pose**。Sampled Bones 配置四项：`foot_l`、`foot_r` 的 Weight 为 **1**，`pelvis`、`spine_05` 为 **2**；每项 Flags 只选 **Position**。这组数据比较双脚、骨盆和上身位置；本步骤不需要 Trajectory Channel。
5. 新建三个 Pose Search Database：`PSD_NM_SlideExitStand`、`PSD_NM_SlideExitRun`、`PSD_NM_SlideExitCrouch`。创建时在 Pick Schema 中选择上一步的 Schema；Pose Search Mode 选 **Brute Force**，每个数据库仅加入对应的 Manny 退出动画。UE 5.8 的 Mirror Option 界面名称为 **Original Only**，对应代码枚举 `UnmirroredOnly`。
6. 数据库中这条动画的 Sampling Range 分别设为：Stand **0.25–0.64**、Run **0.18–0.40**、Crouch **0.06–0.29** 秒。它只限制可选起播点，不裁剪动画；播放仍会继续到区间之外。范围依据源通知向内取整，避免选到素材前导或后续已经起身的帧。保存并等待索引完成。
7. 打开 Demo Manny 的 Skeleton，创建名为 `FastFeet_FastRoot` 的 **Blend Profile (Time)**。root 设为 **0.5**；左右 thigh、calf、foot、ball、thigh_twist_01、calf_twist_01、calf_twist_02，以及 `ik_foot_root`、`ik_foot_l`、`ik_foot_r` 设为 **0.75**；其余保持 **1**。这是源配置的骨骼列表，不能把 root 的 0.5 递归应用到整个骨架。
8. 回到 `ABP_Unarmed` → Class Defaults：绑定三个 `Slide Exit ... Database`，`Slide Pose History Name` 为 `SlidePoseHistory`，`Slide Exit Blend Profile Name` 为 `FastFeet_FastRoot`。`Slide Exit Blend In Time` 设 **0.5**，`Slide Exit Run Blend In Time` 设 **0.2**。旧蓝图可能保存了 0.3，需要手动改正。Compile、Save。

## 验证状态

2026-11-18，用户将第 7 步的骨骼数值填写交给 agent。已在用户当前编辑器中，通过原生 UE MCP 的 Skeleton Tree 编辑并保存 Demo 自有 `SK_Mannequin` 的 `FastFeet_FastRoot`。UE 导出配置核对为 `TimeFactor`，root 为 0.5、上述 17 个指定骨骼为 0.75，没有其他骨骼覆盖值（默认 1）；保存日志成功，包的 dirty 状态为 false。只读核对 `ABP_Unarmed.SlideExitBlendProfileName` 已为 `FastFeet_FastRoot`。本次未改变 C++、动画图或数据库，也未执行新的 PIE；生产姿势匹配和衔接观感仍需完成绑定后的验证。

基线 `d0b11cf2` 加本批代码；2026-11-18 规定的 UE 5.8 工程生成与 Development Editor 构建成功。首次构建发现测试夹具的两处 API 用法问题，修正后构建通过。原生 MCP 运行移动 Automation **7／7 通过，0 错误、0 警告**；新用例在临时 AnimBP 中添加 Pose History、建立 Manny 临时索引，实际选中站立 **0.267 秒**和跑动 **0.200 秒**，分别以 **0.5／0.2 秒**混入，并验证后续连续播放与恢复行走。测试没有保存用户资产。

原生 MCP 在单人浮动 PIE 的 `L_NetMovementLab` 通过 Enhanced Input 注入走路、起滑、松键退出和停止；288 帧采样，帧间隔中位数约 16.65 ms，滑铲位移 **816.24 cm**，最终滑铲／蹲姿／动画状态清除、速度为零。已录制连续画面并检查退出采样帧。此时正式 ABP 的数据库仍为空、骨骼尚无混合配置，PIE 使用手动起播 **0.15 秒**；该检查只证明当前配置的运行，不能证明生产姿势匹配或最终起身观感已通过。

[验证记录](references/net-movement/slide-exit-pose-match/validation.json)保留实际范围；原始构建／测试／逐帧／录像位于 `Saved/NetMovement/SourceExitStudy/`。PIE 已停止，输入回调已注销，镜头／帧率／后台节流恢复，未保存资产为空。编辑器留在 `ABP_Unarmed`，接下来由用户配置 Pose History。

2026-11-26，基线 `de661e3c` 加用户已保存、尚未提交的 ABP／FootOut_Learning 资产，在当前编辑器中只读核对了实际配置：Pose History 位于最终输出前，Tag 和四个采样骨骼正确；Schema 使用 Demo Manny 骨骼；三个数据库各包含对应退出动画，起播候选区间与上述步骤一致；正式 ABP 已绑定三个数据库和混合配置。本次没有修改或保存生产资产。

通过原生 UE MCP 在实际 `L_NetMovementLab` 执行单人浮动 PIE，Enhanced Input 驱动以下四种情况并录制连续画面：

| 情况 | 首次观察到的退出源时间 | 混入时间 | 结果 |
| --- | --- | --- | --- |
| 原地起滑后松开 | 0.267 秒 | 0.5 秒 | 进入、循环、退出后清除动画状态，可重新行走 |
| 移动起滑后松开 | 0.200 秒 | 0.2 秒 | 起身后继续行走 |
| 退出中重按 Ctrl | 两次退出均为 0.200 秒 | 0.2 秒 | 从退出接回循环，没有重播进入段，最终恢复行走 |
| 低顶退出 | 0.067 秒 | 0.5 秒 | 顶下保持蹲姿，离开后恢复站立行走 |

四组实际 Montage 均使用 `QuadraticInOut` 和 Demo 骨骼的 `FastFeet_FastRoot`；未出现姿势匹配失败／缺少历史节点的日志。原地与移动两组滑行位移约 816 cm，Root Motion 均未开启，最终滑铲、蹲姿和动画状态清除。逐帧采样与退出画面抽查已完成；低顶录像受相机碰撞影响，四肢全貌不可持续观察，不能据此签收低顶视觉质量。低顶期间头部采样点最高 Z 为 108.77 cm，低于顶棚下沿 120 cm。

本次无需重编 C++ 或重跑未受影响的 Automation。原始证据位于 `Saved/NetMovement/SourceExitStudy/Production20261126/`；[验证记录](references/net-movement/slide-exit-pose-match/validation.json) 中的 `production_pie` 为本次结果，旧 `pie` 保留历史配置。测试结束后 PIE、输入回调、Python mailbox 和 Slate 观察器均已停止，临时相机／帧率／后台节流已恢复，未保存资产为空。

## 起身末尾双脚复位问题

2026-11-26，用户反馈站立、移动两种退出末尾均出现双脚从并排突然恢复前后站姿。检查正式 AnimGraph 发现：`NOT bSlideAnimationActive` 仅参与 `ShouldDoIKTrace`，Control Rig 的 Alpha 仍固定为 1。关闭地面检测没有关闭腿部求解；导出的 FootOut 动画里 `foot_l/r` 正常运动，但 `ik_foot_l/r` 保留参考位置，求解器因此把脚拉回固定位置。

原始 PIE 在退出源时间约 1.1 秒时，双脚前后坐标都约为 -1 cm；同一跑动退出动画原始左脚此时在 -79.66 cm。通过原生 MCP 重新运行两种退出，仅临时设置 `ControlRig.DisableExecutionInAnimNode=1`，运行时左脚恢复到约 -79.26 cm，站立退出也恢复素材脚位。已记录逐帧数据、连续录像并检查采样帧，证据位于 `Saved/NetMovement/SourceExitStudy/Handoff20261126/`。该实验确认了 Control Rig 对动画脚位的覆盖；正式资产尚未修改，不能将实验结果当作最终接线修复完成。

代码中的源时间 1.1 秒／0.15 秒混出暂时保留，先修复实际覆盖脚位的节点。按用户分工，下一步由用户调整 `ABP_Unarmed` 顶层 AnimGraph：

1. 选择 `DefaultSlot` 后、`Pose History` 前的 `CR_Mannequin_FootIK` Control Rig 节点，在 Details 将 **Alpha Input Type** 改为 **Bool**。
2. 将现有 `Slide Animation Active → NOT` 的输出接到该节点的 **bEnabled**。保留原有 `Should Do IK Trace` 连线。这样滑铲及其混出期间关闭整个节点，而不仅关闭地面检测。
3. 将该节点 **Blend Settings** 下 **Blend In Time／Blend Out Time** 都设为 **0.1 秒**，曲线使用 Linear，让脚部修正平滑关闭和恢复。这是 Control Rig 权重混合，不是 Class Defaults 中的退出动画混合时间。
4. Compile、Save；由 agent 读回并验证正式配置下的退出过程。该步骤不需要改 C++ 或重新导出动画。

USER ACTION REQUIRED — 编辑器接线与主观衔接评价

- 未完成原因：已通过原生 UE MCP、原始骨骼采样及临时绕过 Control Rig 的真实 PIE 确认覆盖脚位问题。遵照用户“编辑器由我修改”的分工，正式接线由用户完成；完成后 agent 再验证，最终观感由用户评价。
- 验证版本：诊断基线 `df11da9f` 加用户已保存的 ABP／FootOut_Learning 工作区资产；地图 `/Game/SlayTheSpireDemo/NetMovement/Maps/L_NetMovementLab`，单人 PIE。先完成上面的四项编辑器操作，其他参数保持不变。
- 步骤 1：按住 Ctrl 约 1.4 秒后松开，不按方向键；预期从滑行连贯起身。
- 步骤 2：按住 W，再按住 Ctrl 约 1.4 秒，松开 Ctrl，继续按 W；预期从滑行起身接回跑步，位移持续。
- 步骤 3：停止 PIE。通过条件为两种退出均无突兀的手脚跳动、额外摆臂和起身后停住行走动画；回复哪一步仍不流畅，必要时提供覆盖松键前后的短录像。
