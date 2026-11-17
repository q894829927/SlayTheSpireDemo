# 多人移动实验场

## 当前范围

2026-11-16 用户要求“收回范围”。当前 Demo 限定为第三人称角色移动、冲刺、滑铲、客户端预测与服务端重演，以及对应的网络调试和回归。移除攻击／取消输入、战斗组件、生命值、命中、伤害、击飞、战斗移动锁及专用攻击素材。原 P2 战斗计划撤回，原 P0–P3 整体完成状态不再适用。

FootOut 批次基线为 `6890aa3e`。代码位于 `Source/SlayTheSpireDemo/NetMovement/`，资源位于 `/Game/SlayTheSpireDemo/NetMovement/`，专属地图使用 NMGameMode。此次只修改滑铲及其验证，卡牌、平台、FPS 等其他模式不属于此次修改。

滑铲已替换为 Game Animation Sample 的 FootOut，使用 Manny 重定向后的完整进入、循环与退出动画。用户确认“只有下蹲”的操作是原地或普通走路时按 Ctrl：旧实现要求 500 cm/s，普通走路上限仅 420 cm/s。本批取消这个触发门槛，地面按 Ctrl 直接进入有实际位移的 Custom Slide。

2026-11-18 已完成[退出姿势匹配的 C++ 接入](NetMovementSlidePoseMatch.md)：只读核对游戏动画示例的 Chooser、Pose Search 与骨骼混合配置后，经用户确认启用 Pose Search。规定工程生成与 Editor 构建成功，移动 Automation **7／7 通过，0 错误、0 警告**。实际地图通过现有配置的移动／退出检查；动画图、Manny 数据库和 Blend Profile 由用户分步配置，生产资产的姿势匹配和最终观感仍待验。

## 打开与操作

1. 使用 UE 5.8 打开本工程，打开 `/Game/SlayTheSpireDemo/NetMovement/Maps/L_NetMovementLab`。
2. 播放高级设置选择 **2 个玩家**、**单进程运行**、**新编辑器窗口**。`Play As Client` 创建专用服务器与两个客户端；`Play As Listen Server` 创建主机玩家与一个客户端。
3. 点击玩家窗口获取输入。WASD 移动，鼠标转向，Space 跳跃，按住 Shift 冲刺。原地、走路或冲刺时按住 Ctrl 均可滑铲；原地沿角色朝向起滑，移动中沿现有移动方向起滑。松开 Ctrl 提前退出，或减速至阈值自动退出；长按不会重复起滑，需松开再按。低顶内保持蹲姿，离开后自动站起。
4. 中央直道用于观察移动；侧面有坡道、平台、台阶、低顶与墙体。Shift+F1 释放鼠标，Esc 结束 PIE。

HUD 只显示移动信息。速度单位为 cm/s；模式 `1/0` 为 Walking，`3/0` 为 Falling，`6/1` 为 Slide。SavedMoves 为拥有者待确认的移动历史。校正距离比较同一移动时间戳的位置；重新开始 PIE 会清零本局统计。

## 实现与边界

| 文件 | 职责 |
| --- | --- |
| [NMCharacter](../Source/SlayTheSpireDemo/NetMovement/NMCharacter.cpp) | 角色、相机与移动输入 |
| [NMCharacterMovementComponent](../Source/SlayTheSpireDemo/NetMovement/NMCharacterMovementComponent.cpp) | Walking 冲刺、Custom Slide、摩擦／减速、碰撞与状态恢复 |
| [SavedMove 与预测数据](../Source/SlayTheSpireDemo/NetMovement/NMCharacterMovementComponent.h) | 压缩输入标志、合并边界、校正后的输入重放 |
| [NMAnimInstance](../Source/SlayTheSpireDemo/NetMovement/NMAnimInstance.cpp) | 从真实移动状态播放 FootOut，处理正常退出、低顶与离地中断 |
| [NMGameMode／HUD](../Source/SlayTheSpireDemo/NetMovement/NMGameMode.cpp) | 专属出生配置与本地调试信息 |

输入意图 → SavedMove `FLAG_Custom_0/1` → CMC 移动包 → 服务端 `UpdateFromCompressedFlags` → 相同移动逻辑。SavedMove 同时保存上一移动帧的滑铲按键状态，禁止首次按下与持续按住合并，校正后恢复按键历史，避免重演时再次加速。输入边界帧使用原生 `bForceNoCombine`，其前一帧列为重要旧移动参与重发，使起滑首包丢失时仍保留输入切换前的时间戳。这些状态由已有输入序列重建，不增加自定义网络载荷；不以动画回调驱动移动模式。

输入驱动的进入／退出只在拥有者预测与服务端执行。Simulated Proxy 使用复制来的移动模式、蹲姿与速度，不用自身空输入退出滑铲，也不自行执行速度阈值退出。这修复了旁观客户端收到 Slide 模式后立即将其改回 Walking、漏播 FootOut 的旧问题。

冲刺上限为 750 cm/s，正常行走为 420 cm/s；滑铲使用自定义贴地模式，复用原生扫掠、坡面、台阶及离地处理。退出自定义模式时保留真实 Falling，低顶内不能强制站起。动画与 HUD 读取移动状态。

每次地面新按下 Ctrl，将水平速度提高至至少 750 cm/s，再施加一次 100 cm/s 起滑增量。摩擦与减速保持原配置，约两秒减速至 200 cm/s 后退出。自然结束时立即尝试恢复胶囊高度，使退出动画读取到真实的低顶检测结果。碰墙、松键和离地均可提前结束滑行。

## FootOut 素材与播放

现有五个运行时 `AS_NMFootOut_*` 资产来自 `E:\UE_DEMO\游戏动画示例` 的 `/Game/Characters/UEFN_Mannequin/Animations/Slide/M_Relaxed_Slide_FootOut_*`。上一批通过该工程原生 `RTG_UEFN_to_UE5_Mannequin` 的临时副本重定向到 Manny，再以原生 FBX 导出／导入绑定本 Demo 的 `SK_Mannequin`。该制作批次未改动源动画及原重定向资产；临时副本未保存到源工程。

FootOut 临时重定向副本将 `Blend to Source` 中 `LeftLeg`／`RightLeg` 的 `TranslationPerAxisAlpha` 设为 `(0, 0, 1)`：水平脚位随 Manny 的比例重定向，只从源动画匹配接触高度。原配置将双脚拉向未缩放的源 XY，而 Root 链使用 `GloballyScaled`，长距离根轨迹会逐渐拉歪双腿。不要直接套用原配置导出整段 FootOut。

| Demo 动画（`Characters/Manny/Anims/Slide/`） | 原始后缀 | 完整时长 | 用途 |
| --- | --- | ---: | --- |
| AS_NMFootOut_Enter | Into_Sprint_Lfoot | 7.367 秒 | 进入滑铲 |
| AS_NMFootOut_Loop | Loop | 12.500 秒 | 持续滑行 |
| AS_NMFootOut_ExitStand | Out_Idle_Stand | 3.767 秒 | 停止后站起 |
| AS_NMFootOut_ExitRun | Out_Moving_Run | 3.767 秒 | 接回移动 |
| AS_NMFootOut_ExitCrouch | Out_Idle_Crouch | 7.500 秒 | 低顶内退出 |

按用户要求保留全部动画帧和资产时长。进入、循环及退出均按原速播放；进入段可在 `ABP_Unarmed` 的 Class Defaults → Slide 中配置 `Slide Enter Start Time`（默认源时间 0.9 秒）及 `Slide Enter Blend In Time`（默认 0.3 秒）。进入段仍到源时间 1.7 秒、手脚收稳后衔接 Loop，因此默认进入播放约 0.8 秒。循环从第 0 秒开始，混入 0.2 秒。

退出在绑定数据库后由 Pose Match 选择起播点；尚未配置时，站立／跑步继续使用 `Slide Exit Start Time`（默认 0.15 秒），蹲姿从第 0 秒开始。站立／蹲姿使用 `Slide Exit Blend In Time`（默认 0.5 秒），跑步使用 `Slide Exit Run Blend In Time`（默认 0.2 秒），采用 `QuadraticInOut` 与本 Manny 骨骼上配置的 `FastFeet_FastRoot`。站立／跑步到源时间 1.1 秒后，用 0.15 秒混回当前移动姿势，避免静止尾段覆盖行走；低顶使用蹲姿退出，空间恢复后可中断。使用现有 `DefaultSlot`；进入段在开始俯身或完成混入前松键直接混回普通移动，离地时中断滑铲。动画衔接不驱动物理模式，CMC 与 SavedMove 保持独立。

### 滑行接起身的衔接

以下保留手动起播版本的验证记录。当前退出参数及姿势匹配接入状态以上方说明和专门接入文档为准。

用户确认不流畅发生于“刚松开 Ctrl、开始起身”。基线 `8d92e806` 的实际 PIE 中，站立退出开始后撑地手从约 4.7 cm 抬到约 16 cm，又在约 0.2 秒时回落到约 7 cm，随后才继续起身；同阶段 Root 高度稳定，未发现胶囊恢复造成的根位置跳变。原退出素材包含这次抬手／重新撑地的准备动作。代码将站立／跑步退出的起播位置和混入时长独立开放给编辑器调整，默认 0.15／0.3 秒；低顶蹲姿退出、已有进入参数和起身后的交接点保持原设置。

规定工程生成与 Development Editor 构建通过，移动 Automation **6／6 通过、0 错误**，有 1 条无关的外部联网探测超时警告。`SlideTransitionPlayback` 在 30／60／120 FPS 下检查退出起播位置、混入时长及站立起身初段的撑地手回落。实际单人 PIE 中，站立退出前 0.35 秒的撑地手最大回落由 **9.44 cm 降至 0.08 cm**；另覆盖完整 Loop 接跑步退出，最终恢复正常移动并清除滑铲状态。已观察连续采样画面，录像、逐帧数据位于 `Saved/NetMovement/SlideExitBlend/`；[验证记录](references/net-movement/slide-exit-blend/validation.json)保留明细。测试输入、镜头、帧率和后台节流已恢复，PIE 停止。动画资产与 AnimBP 未修改；编辑器调节及最终观感仍待用户反馈。

### 进入起播位置与混入参数

2026-11-17，用户要求 agent 修改、编译代码，编辑器中的资产配置由用户操作。新增上述两个 `EditDefaultsOnly` 参数，参考示例的非零起播位置和 0.3 秒混合时长。快速松键取消阈值同时考虑混入时长，避免从 0.9 秒起播后越过旧 0.65 秒阈值、短按也强制播放退出段。`SlideTransitionPlayback` 覆盖 0／0.9 秒起播、0.2／0.3 秒混入及 30／60／120 FPS；连按用例允许进入段正常衔接 Loop，同时禁止松键间隙重建当前动作。

规定工程生成与 Development Editor 构建通过。原生 MCP 执行移动 Automation **6／6 通过，0 错误、0 警告**；实际单人 PIE 确认进入从源时间 **0.9 秒**开始，经过 **0.80021 秒**衔接 Loop，原地起滑位移 **1009.23 cm**，退出后动画状态清除。已观察进入段连续采样画面，完整录像与逐帧数据位于 `Saved/NetMovement/SlideEntrySettings/`；[验证记录](references/net-movement/slide-entry-settings/validation.json)保留测试明细。PIE 已停止，临时输入、镜头、帧率和后台节流恢复。编辑器资产未修改或代为提交；用户对进入动作观感及编辑器参数调整仍待反馈。

### 手臂摆动与姿势衔接复核

2026-11-17，用户指出刚蹲低和起身时手部仍明显晃动，上一批的整体速度检查未覆盖进入→循环的局部突变。基线 `159ba213`。逐帧对照真实 PIE 与单独动画采样：满权重、过渡结束后的手部最大差小于 0.08 cm，未发现额外第三段动作；FootOut 素材本身有摆臂和撑地。原切换点 1.05 秒只满足骨盆降低，右手离 Loop 首姿仍约 31.5 cm，0.1 秒内混合会突然甩动；退出 2 倍速进一步放大摆臂。

本次只调整播放代码：进入→循环延后到 1.7 秒，此处两手距 Loop 首姿约 6.2／7.2 cm；混入改为 0.2 秒，退出恢复 1 倍速。继续在实际起身完成后释放 Slot，保留素材中的自然动作和全部帧。原地、走路起滑及退出中继续前进的真实单人 PIE 已录制并核对：进入→循环的撑地手峰值速度由 **460.25 降至 74.98 cm/s**，退出阶段两手峰值由约 **884／868 降至 514／446 cm/s**；原地滑铲位移 **1007.34 cm**。起身恢复原速后，该复现流程从重新前进到 Slot 释放约 **1.10 秒**，角色完成起身后接回步态，不继续播放静止尾段。

规定工程生成和 Editor 构建通过；移动 Automation **6／6 通过，0 错误、0 警告**。`SlideTransitionPlayback` 增加进入→循环期间撑地手速度检查，覆盖 30／60／120 FPS；复用现有连按、提前松键、低顶、离地和 SavedMove 用例。[验证数据](references/net-movement/slide-blend/validation.json)、[测试结果](references/net-movement/slide-blend/automation.json)、[修改前录像](references/net-movement/slide-blend/baseline.mp4)和[修改后录像](references/net-movement/slide-blend/after.mp4)保留证据；[素材原速预览](references/net-movement/slide-blend/raw-preview.mp4)在片段间硬切，只用于区分素材动作与运行时混合。临时配置、镜头及输入已恢复，PIE 停止，编辑器留在实验场。动画资产、AnimBP 和移动预测代码未修改；本批未重跑联网矩阵。

### 学习接入后的过渡修复

以下保留首次时序调整的测量记录；用户后续指出的局部手部突变及当前参数以上方复核为准。

2026-11-17，基线 `4aab2fb5` 加本批播放代码。用户已将 `ABP_Unarmed` 的五个引用换成自己导出的 `Characters/Manny/FootOut_Learning/M_Relaxed_Slide_FootOut_*_Manny`。验证使用这些已保存的工作区资产；本次只调整 C++ 播放时序，不覆盖或代为提交学习资产。

单人真实 PIE 复现：原 4.5 倍速进入段在约 60 FPS 下出现约 41.5 cm 的手部单帧位移；退出中重新输入移动，角色已经以 420 cm/s 前进，但站立退出动画仍占据 Slot 约 1.7 秒。现已移除进入段的整体加速，并在滑行姿势形成／起身完成后主动衔接，不再依赖动画长尾或自动淡出触发下一阶段。进入、循环和退出的素材文件均不裁剪，网络移动逻辑不变。

规定工程生成和 Development Editor 构建通过，`SlayTheSpireDemo.NetMovement` **6／6 通过**，0 错误；有 1 条无关的联网探测超时警告。新增 `SlideTransitionPlayback` 覆盖 30／60／120 FPS 的进入手部速度、滑行姿势衔接和退出期间恢复移动。

原生 MCP 在真实 `L_NetMovementLab` 单人浮动 PIE 中通过 Enhanced Input 注入操作，并录制连续画面。修复前后帧间隔中位数分别约 16.89／16.69 ms：原地和走路起滑前 0.6 秒内的手部最大单帧位移由 41.53 cm 降至 18.95 cm；退出期间重新输入前进，到 Slot 完全释放的时间由 **1.713 秒降至 0.550 秒**，连续帧确认起身后步态恢复。原地滑铲实际位移 **1007.41 cm**。另检查提前松键、低位重按及起身中重按，最终速度归零、滑铲动画和蹲姿均解除。

[验证数据及阶段记录](references/net-movement/slide-transition/validation.json)、[Automation 原始结果](references/net-movement/slide-transition/automation.json)、[修复前录像](references/net-movement/slide-transition/before.mp4)、[修复后录像](references/net-movement/slide-transition/after.mp4)及[中断／重按录像](references/net-movement/slide-transition/repeat.mp4)保留本批证据。完整逐帧数据位于 `Saved/NetMovement/SlideTransition/`。测试回调、输入映射、镜头、帧率与后台节流已恢复，PIE 已停止，编辑器留在实验场且无未保存资产。本批未重跑联网矩阵，已知高延迟连按校正精度问题保持待处理。

五段动画关闭 Root Motion，并将根骨强制锁到零点。原素材进入／退出的首帧有数米根骨偏移，不能锁到首帧位置。全部胶囊位移由 CMC 负责，滑铲播放期间关闭脚部 IK，退出后恢复。原 `AS_NMSlidePose` 固定姿势已解除引用并通过 UE 删除。

连续按 Ctrl 的动画切换保留 0.12 秒短松键窗口，窗口内重新按下会接续正在播放的进入／滑行段；CMC 的松键退出仍然立即执行。退出时若 Manny 的骨盆仍低于 60 cm，再次滑铲接回 Loop，避免强行回到 Enter 的站姿首帧；已站起则正常播放 Enter。脚部 IK 要等待蒙太奇混出权重归零再恢复。相机支点跟随 Mesh 组件，利用 ACharacter 已有的蹲姿高度补偿，避免胶囊中心缩放引起约 44 cm 镜头跳动。

AnimBP 的固定蹲姿由 `bUseCrouchPose = bIsCrouched && !IsSliding()` 控制，供低顶内移动使用。滑铲胶囊虽变矮，进入段混入时仍以普通移动为底层姿势，避免先蹲下又被 Enter 拉回站姿。默认相机 SocketOffset 高度调整为 25 cm，使贴地滑行时双脚完整入镜。

上述五个运行时资产的复现工具为 `tools/retarget_net_movement_footout.py`（源工程运行）、`tools/install_net_movement_footout.py`（Demo 工程运行）；导出的临时 FBX 位于 `Saved/NetMovement/FootOutSourceFBX/`。这五个 `AS_NMFootOut_*` 资产只引用 Demo 的 Manny 骨架和引擎依赖。

全段检查使用 `tools/validate_net_movement_footout_pose.py`：在源工程重定向后运行一次，再在 Demo 导入后运行一次。对所有采样帧比较源脚位、原生重定向腿骨与导入腿骨，额外检查 Loop 首尾；不能用两秒左右的游戏滑铲代替完整 12.5 秒 Loop 检查。

### 原始素材迁移（2026-11-17）

用户改为在本项目内亲手学习重定向，并明确选择“原样保留通知，连同全部示例依赖一起迁移”。本批通过 UE 原生 `AssetTools.migrate_packages` 迁入 10 段候选动作及完整依赖，共 1,303 个资源包、1,447,955,820 字节；保持源目录结构，遇到目标已有同路径资源时跳过。迁移附带的其他动画、蓝图和音效属于源素材依赖，未接入当前 Demo 的游戏流程。

原始动作位于 `/Game/Characters/UEFN_Mannequin/Animations/Slide/`，统一前缀为 `M_Relaxed_Slide_FootOut_`。本次选片后缀为：`Into_Lfoot`、`Into_Rfoot`、`Into_Sprint_Lfoot`、`Into_Sprint_Rfoot`、`Loop`、`Out_Idle_Stand`、`Out_Moving_Walk`、`Out_Moving_Run`、`Out_Moving_Sprint`、`Out_Idle_Crouch`。

完整依赖需要启用 UE 内置 `Mover`、`MovieSceneAnimMixer`、`CurveExpression`、`DrawDebugLibrary` 插件，其余所需插件随依赖启用；音效通知使用的 Foley 标签保存在 `Config/Tags/FootOutSourceTags.ini`。保存并重开编辑器后，新插件配置生效。用户已迁入的 `RTG_FootOut_Learning` 和原有运行时动画、AnimBP、移动代码未在本批修改。

迁移验证已完成：10 个目标动画文件与源文件逐字节一致，保留全部帧、曲线和通知；在本 Demo 的独立 UE 5.8 验证进程中加载 10 段动画及源／目标模型、IK Rig，核对帧数和时长一致，51 个通知实例的类均成功加载，最终进程退出码为 0、错误和警告均为 0。[验证记录](references/net-movement/footout-source-migration/validation.json)保留了资产路径和逐段结果。本批不含新的 Manny 重定向、动画接入或视觉／PIE 验收。

### 迁移后的 PIE 崩溃修复（2026-11-17）

启用 `MovieSceneAnimMixer` 后，原有 `ABP_Unarmed` 的 Slot 节点在 PIE 首帧进入插件的姿势计算，但旧蓝图没有 `FAnimSubsystem_SequencerMixer`，触发 `AnimInstance.h:937` 的断言。崩溃包中的 `AnimationContext.txt` 确认对象为本 Demo 的 `SKM_Manny_Simple`／`ABP_Unarmed_C_0`。前一批素材加载验证未覆盖这一运行时兼容问题。

刷新 `/Game/SlayTheSpireDemo/NetMovement/Characters/Manny/Anims/Unarmed/ABP_Unarmed` 的编译扩展并重新编译、保存，使其包含 `AnimBlueprintExtension_SequencerMixerTarget` 及对应的实例子系统数据。刷新通过 UE 的属性变更通知触发，编译前恢复原属性值；动画图节点保持不变。

冷启动复验进一步发现，`ANMCharacter` 的默认对象构造时直接加载 AnimBP，早于 `MovieSceneAnimMixer`／`MovieSceneAnimMixerEditor` 模块加载，日志报告 `Unknown structure`，随后 PIE 仍会断言。角色现在用 `UPROPERTY` 软类引用保留资产依赖，在 `PostInitializeComponents` 中加载并设置动画类，避开模块初始化阶段。保留已迁入的原始动画、通知及插件依赖；未修改重定向器、滑铲物理参数或引擎源码。

验证通过：按项目命令重新生成工程并完成 Editor 构建；新启动的完整编辑器直接加载保存后的资源，未再次手动编译蓝图，原生 MCP 启动 `L_NetMovementLab` 的单人 PIE。9 秒回归通过 Enhanced Input 动作注入覆盖走路、滑铲进入／循环／退出及恢复站立，滑铲阶段位移 1,010.38 cm；实际画面确认正确 Manny 已显示并移动。启动日志未再出现缺失结构、动画子系统断言；现有 `SlayTheSpireDemo.NetMovement` 5 项 Automation 全部通过，0 错误、0 警告。[验证记录](references/net-movement/mixer-startup-fix/validation.json)包含测试配置、动画阶段和逐项结果。本次只验收启动兼容与既有移动回归，不更新高延迟位置修正门槛或用户对滑铲观感的验收状态。

## 自动复现

构建按根 `AGENTS.md` 的工程生成与 Editor 构建命令执行。任务编辑器可加载 Python 邮箱，由原生 UE MCP 控制 PIE：

```powershell
& 'E:\Unreal engine\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe' `
  'E:\UE_DEMO\SlayTheSpireDemo\SlayTheSpireDemo.uproject' `
  /Game/SlayTheSpireDemo/NetMovement/Maps/L_NetMovementLab `
  '-ExecutePythonScript=E:\UE_DEMO\SlayTheSpireDemo\tools\net_movement_editor.py' -NoLiveCoding

py -X utf8 tools/run_net_movement_matrix.py --topology both --profiles 200:3
```

回归脚本从正常出生点注入 Enhanced Input，依次执行原地滑铲与持续按住、冲刺滑铲、松键、再次冲刺和停止；全程不改写角色位置。同时检查拥有者与可视远端副本的 FootOut 三阶段。报告标记 `scope: movement-only`，保存实际 RTT、位置、速度、校正与状态收敛结果。每端出包延迟为目标 RTT/2、出包丢包率为配置值，结束后恢复临时设置和帧率上限。

单人动画回归在新的 Standalone PIE 中设置 `unreal.nm_footout_scenario` 为 `rest/walk/hold/early/ceiling/fall/full` 之一，然后运行 `tools/validate_net_movement_footout.py`。除低顶／平台用例的初始场景摆放外，所有测量区间只通过 Enhanced Input 产生移动。`full` 临时使用侧后方镜头，其余用例使用玩家默认镜头。

连续按键回归设置 `unreal.nm_repeat_case` 为 `fast/exit/walk`，然后运行 `tools/validate_net_movement_repeat_input.py`。各场景连续按键十次，检查短松键接续、退出中重新起滑、真实位移、镜头高度及释放后的恢复，再播放一次正常滑铲；结合连续录像检查动作过渡。

默认网络矩阵仍支持 0／100／200 ms、200 ms + 3% 丢包及 500 ms + 10% 丢包。基础组检查移动阶段最大校正小于 10 cm；边界组只检查最终恢复。`--trace` 可采集 Dedicated 200:3 的 CPU／网络 trace。已有 `NMTraceReportCommandlet` 保留为 Editor-only 分析工具，使用 `-run=NMTraceReport -InputTrace=完整路径 -Output=输出路径`。原始历史 trace 包含已撤回的战斗流程，不作为当前版本的性能测量。

`--drop-entry` 使用 CMC 的原生测试开关，定向丢弃起滑首包及其后约 50 ms 移动包，复现输入边界丢失的问题；单独输出 `*-entry-loss.json`，结束时恢复开关。常规矩阵不启用此项。

## FootOut 实施验收

### 首次进入与连续 Ctrl 修复

基线 `62440cef` 加本批改动。复现了三个问题：短松键导致 Enter／Exit 反复重建；胶囊缩放导致镜头单次跳变 44.85 cm；首次进入时固定蹲姿混入，骨盆在前 0.15 秒内下降后反弹 16.25 cm。本批只修改滑铲表现、对应 AnimBP 与验证工具，五段完整动画、CMC 和 SavedMove 保持。

- 规定工程生成与 Editor 构建通过；移动 Automation **5／5**、零错误／警告。新增用例覆盖 30／60／120 FPS 的首次进入、短松键接续、退出重入、IK 混出条件和相机高度。
- 原生 MCP Standalone PIE：快速连按、退出中连按、移动中连按各十次，共 **30 项通过**；提前松键、正常进出、低顶和离地共 **32 项通过**。进入段反弹降至 **1.79–2.17 cm**，镜头单帧变化最大 **0.85 cm**（地面贴合），每轮连按只启动一次 Enter，最终恢复站姿。连续录像及进入逐帧画面已核对，双脚完整入镜。
- Dedicated 双客户端、目标 RTT 200 ms／每端出包丢包 3%：拥有者和远端动画、最终恢复 **11 项通过**，实际平均 RTT **243.89 ms**。此新增连按样本最大位置校正 **25.78 cm**，**未达到基础矩阵的 10 cm 精度门槛**；该联网精度问题仍待处理，不能将本条记为联网整体通过。本批没有修改移动预测逻辑。

原始数据、构建记录、状态恢复与录像保存在 [本批证据](references/net-movement/footout-repeat-input/summary.json)。主要录像：[首次进入与快速连按](references/net-movement/footout-repeat-input/fast.mp4)、[退出中连按](references/net-movement/footout-repeat-input/exit.mp4)、[移动中连按](references/net-movement/footout-repeat-input/walk.mp4)、[低顶恢复](references/net-movement/footout-repeat-input/ceiling.mp4)。测试结束后恢复单人／单进程／1280×720、帧率上限 0 和后台节流，清理临时输入与测试回调。

### 全段重定向修复

基线 `2984c52b`。用户指出 Loop 约 12.1 秒处扭腿；该缺陷撤回上一批“完整动画外观通过”的结论。原素材姿势正常，FBX 前的原生重定向结果已变形：源根轨迹 Y 为 4356 cm，Manny 根轨迹为 4499.967 cm，但双脚仍追随源 XY，差值约 143.97 cm。[根轨迹](references/net-movement/footout-retarget-fix/root-comparison.json)、[同一时刻的腿骨对比](references/net-movement/footout-retarget-fix/diagnosis-12-1.json)及[原配置](references/net-movement/footout-retarget-fix/retarget-ops.json)记录了这个不一致。

已按上述脚位设置重新导出、导入五段完整动画。[全帧检查](references/net-movement/footout-retarget-fix/full-pose-validation.json) **16 项通过**，覆盖五段共 **1052 个采样时刻**：帧数／时长与源文件一致，腿骨导入误差最大约 0.00014 cm，双脚相对源根骨的水平偏差最大 4.802 cm，Loop 首尾腿骨位置差最大 1.946 cm。

已观察完整 12.5 秒、1 倍速的 [Loop 连续播放](references/net-movement/footout-retarget-fix/loop-full-playback.mp4)与 [12.1 秒修复后画面](references/net-movement/footout-retarget-fix/loop-12-1.png)；该录像单独预览动画姿势，[采集记录](references/net-movement/footout-retarget-fix/capture.json)说明了截图对应时刻。另在真实实验场通过 Enhanced Input 复验[原地起滑](references/net-movement/footout-retarget-fix/pie-rest.json)、[接回跑步](references/net-movement/footout-retarget-fix/pie-full.json)、[低顶退出](references/net-movement/footout-retarget-fix/pie-ceiling.json)，共 **27 项通过**；原地位移 988.78 cm，新的[正常滑铲录像](references/net-movement/footout-retarget-fix/gameplay.mp4)覆盖进入、位移、退出和恢复。

本批只更新滑铲动画数据、制作／验证脚本与相关文档；C++、动画播放时序和移动网络逻辑未变，复用此前有效的构建、移动 Automation 与联网证据。AnimBP 编译正常，临时预览地图和测试回调已清理，帧率与节流恢复；[最终编辑器状态](references/net-movement/footout-retarget-fix/final-state.json)无未保存资产。测试编辑器关闭，用户自行打开的编辑器保留，重新打开工程可载入新动画。

### 首次接入记录

以下保留首次接入的移动与短时播放证据；其动画外观检查未覆盖长循环末段，完整姿势结果以上方修复批次为准。

验证版本为 `6890aa3e` 加本批滑铲代码、Manny 动画及测试。验证地图为 `/Game/SlayTheSpireDemo/NetMovement/Maps/L_NetMovementLab`，使用 UE 5.8 原生 MCP 启动真实浮动 PIE，通过 Enhanced Input 操作。

- 规定[工程生成](references/net-movement/footout/projectfiles.txt)与 [Development Editor 构建](references/net-movement/footout/build.txt)通过；最终增量构建 6.65 秒。[移动 Automation](references/net-movement/footout/automation.json) **4／4 通过**，零错误／警告，覆盖 30／60／120 FPS 的起滑、减速、低顶、碰撞、离地与 SavedMove 重放。
- [资产装配](references/net-movement/footout/assets.json)、[引用检查](references/net-movement/footout/dependencies.json)通过；五段保留完整帧数与时长，绑定自有 Manny 骨架，未引入 Sample Gameplay。[旧固定姿势](references/net-movement/footout/old-pose-delete.json)已经原生删除。
- Standalone PIE 七个场景共 **59 项通过**：[原地](references/net-movement/footout/pie-rest.json)、[普通走路](references/net-movement/footout/pie-walk.json)、[持续按住](references/net-movement/footout/pie-hold.json)、[提前松键](references/net-movement/footout/pie-early.json)、[低顶](references/net-movement/footout/pie-ceiling.json)、[离地](references/net-movement/footout/pie-fall.json)、[冲刺后接回跑步](references/net-movement/footout/pie-full.json)。原地滑铲实际前移 **987.40 cm**，走路起滑 **994.36 cm**；长按自然结束后站起，未重复起滑。
- 已观察覆盖进入、滑行、站起／接回移动的连续画面：[默认镜头原地起滑](references/net-movement/footout/rest.mp4)、[完整滑铲接回跑步](references/net-movement/footout/full.mp4)、[持续按住自然结束](references/net-movement/footout/hold.mp4)。[录制参数](references/net-movement/footout/capture.json)保留实际帧率；画面来自真实 PIE 窗口。全程胶囊真实移动，网格根骨未脱离胶囊，未叠加 Root Motion。

Dedicated 与 Listen 各验证无附加延迟及目标 RTT 200 ms／每端出包 3% 丢包，共 **4 组、60 项通过**。逐个 PIE 世界核对拥有者与可视远端副本均播放 Enter／Loop／Exit，整段测量不写角色位置。结果见[网络汇总](references/net-movement/footout/p3-matrix-both.json)：

| 拓扑 | 目标 RTT／出包丢包 | 实测平均 RTT（ms） | 校正次数 | 最大校正（cm） | 最终位置差（cm） |
| --- | --- | ---: | ---: | ---: | ---: |
| [Dedicated](references/net-movement/footout/p3-dedicated-0-0.json) | 0／0% | 15.19 | 0 | 0 | 0.005 |
| [Dedicated](references/net-movement/footout/p3-dedicated-200-3.json) | 200／3% | 238.95 | 0 | 0 | 0.859 |
| [Listen](references/net-movement/footout/p3-listen-0-0.json) | 0／0% | 15.38 | 0 | 0 | 0.004 |
| [Listen](references/net-movement/footout/p3-listen-200-3.json) | 200／3% | 237.17 | 3 | 1.785 | 0.372 |

网络补验修复了远端副本自行退出滑铲，以及起滑前时间戳丢失引发约 14 cm 校正的问题。增加的[起滑定向丢包场景](references/net-movement/footout/p3-dedicated-200-3-entry-loss.json)在 200 ms／3% 基础上强制丢弃起滑时约 50 ms 移动包，**15 项通过**；[引擎日志](references/net-movement/footout/entry-loss-log.txt)确认实际丢弃 ServerMove，零校正，最终位置差 0.085 cm。原地滑行约 10.11 米，双方完整播放三阶段。

最终[原生重载检查](references/net-movement/footout/native-check.json)确认 AnimBP 正常、完整序列根骨锁零、旧姿势不存在、无未保存资产或遗留测试回调；[播放设置](references/net-movement/footout/play-settings.json)、帧率上限与后台节流已恢复，PIE 已停止，编辑器保留在实验场。此次完成滑铲范围的 Editor／PIE 验证，不延用旧战斗 P0–P3 的整体完成结论。

## 本次范围收回验收

- 按规定生成工程并构建，运行 `SlayTheSpireDemo.NetMovement` 三项移动 Automation。
- 原生 UE 核对攻击素材引用并删除；重载移动 AnimBP／地图，检查角色组件及输入映射已无攻击。
- Dedicated 与 Listen 各执行一次目标 RTT 200 ms／每端 3% 丢包的移动回归；观察当前 HUD 已去除攻击、血量和鼠标攻击提示。
- 已知固定姿态问题保持待修复，不以本次清理验收签收滑铲手感。

**该批只完成范围清理；当时的固定滑铲姿态待修复，后续 FootOut 替换见本文顶部。**

- [工程生成](references/net-movement/scope-reduction/scope-projectfiles.txt)与 [Editor 构建](references/net-movement/scope-reduction/scope-build.txt)通过；[移动 Automation](references/net-movement/scope-reduction/automation.json) **3／3 通过**，零错误／警告。
- 五个攻击专用资产已清除；UE 引用核对、删除后注册表扫描均完成，现有资产对它们的引用为零，移动 AnimBP 为 `BS_UP_TO_DATE`。[资产记录](references/net-movement/scope-reduction/assets.json)保留 UE 删除接口未清除磁盘文件及后续定向清理的实际过程。
- 原生 UE MCP 在真实地图启动 PIE，核对 [角色组件与输入映射](references/net-movement/scope-reduction/runtime.json)已无战斗组件／攻击输入；[实际 HUD](references/net-movement/scope-reduction/hud.png)已去除攻击、生命值和鼠标攻击提示。
- 目标 RTT 200 ms、每端出包 3% 丢包：[Dedicated](references/net-movement/scope-reduction/p3-dedicated-200-3.json)与 [Listen](references/net-movement/scope-reduction/p3-listen-200-3.json)各 **11 项通过**，包含滑铲实际位移超过 200 cm、减速、站起、再次冲刺和最终位置收敛。最终副本位置差分别为 **1.22／0.00 cm**。
- 本轮实测平均 RTT 为 **303.73／281.28 ms**，游戏帧率为 **23.07／29.57 FPS**。Listen 在最后松键期间出现 **20.35 cm** 校正，随后收敛；本轮通过范围清理与功能恢复门槛，不签收“无回弹”或 60 FPS 性能。[汇总](references/net-movement/scope-reduction/p3-matrix-both.json)。

临时输入、播放设置和后台节流均已恢复，PIE 已停止；编辑器保持打开，当前地图及内容没有未保存改动。历史 Root Motion 战斗用例已退役，现行网络回归只操作移动。

## 实施证据

以下 P0–P3 为 **2026-11-16 收回范围之前的历史记录**。旧战斗用例、录像和 trace 留作版本历史；当前行为以上方范围和本次验收为准。历史截图与姿态读数不证明滑铲动作达到用户要求。


### P0（2026-11-16）

验证版本：`53ae6d3` 加本批 NetMovement 文件。专属地图保存重载，Map Check 0 错误／0 警告。

- [规定工程生成](references/net-movement/p0/p0-projectfiles-final.txt)与 [Editor 构建](references/net-movement/p0/p0-build-final.txt)通过，最终构建 8.95 秒。
- 53 个 Epic 模板包经隔离工程原生复制／引用重映射；补齐 FootIK／Procedural Rig，清除副本中模板未提供的编辑源 LevelSequence 链接。[资源来源](references/net-movement/p0/template-copy.json)。
- [实际根轨迹](references/net-movement/p0/animation-inspection.json)：MM_ChargedAttack 时长 1.8333 秒，根位移 150 cm。自有 AM_NMLunge 和 AnimBP 使用 Montages Only。
- [58 个资产验证](references/net-movement/p0/p0-assets.json)：58 VALID，0 无法验证／错误／警告；[地图生成记录](references/net-movement/p0/map.json)。
- MCP 真实浮动 PIE： [Dedicated Server + 两客户端 12 项](references/net-movement/p0/p0-dedicated.json)、[Listen Server + Client 11 项](references/net-movement/p0/p0-listen.json)通过。覆盖 Enhanced Input 前进／跳跃、服务端与远端位置收敛、三端 Montage 播放、实际根位移及服务端手部骨骼更新。[实际画面](references/net-movement/p0/p0-ready_0.png)。
- [服务端手部位置碰撞查询](references/net-movement/p0/p0-socket-query.json)命中地面。P0 直接在所有角色副本启动 Montage，证明运行支撑；正式攻击请求／复制／Sweep 命中属于 P2，尚未验收。
- 初次停止 Dedicated PIE 时发现 LocalPlayer 输入子系统先销毁导致 EndPlay 崩溃。修复输入映射清理边界后，[Listen 停止](references/net-movement/p0/p0-listen-stop.json)和 [Dedicated 重启／停止](references/net-movement/p0/p0-dedicated-recheck-stop.json)均通过，编辑器继续响应。

P0 未增加 Automation：本批门槛为实际资源装配、原生移动通道和多人生命周期。项目已有其他未提交修改保持；临时播放设置与节流恢复，任务编辑器退出。本批不证明攻击预测、正式近战或打包版本验收。

### P1（2026-11-16）

验证版本：`77e53a7f` 加本批移动代码、输入、AnimBP 和测试。Walking 冲刺上限 750 cm/s；Custom Slide 使用原生 PhysWalking 的扫掠、坡面、台阶和离地处理，并独立计算摩擦／减速和有限横向转向。胶囊半高从 92 降至 48 cm，低顶下松键仍保持蹲姿，空间允许后起身。

- [工程生成](references/net-movement/p1/p1-projectfiles-final.txt)与 [Editor 构建](references/net-movement/p1/p1-build-final.txt)通过，最终增量构建 5.87 秒。
- [聚焦 Automation](references/net-movement/p1/automation.json)：3 个用例通过，覆盖 30／60／120 FPS 减速与起身、撞墙与离地、移动压缩标志和校正后的输入恢复。SavedMove 用例复用本批首次通过证据，其余两项在物理修复后重跑通过。
- [Dedicated 无附加延迟](references/net-movement/p1/p1-dedicated-0.json)与 [目标 RTT 200 ms](references/net-movement/p1/p1-dedicated-200.json)各 38 项通过。通过 Enhanced Input 执行平地、墙、低顶、坡面、台阶和校正恢复；后者每端出包延迟 100 ms，稳态实测 RTT 约 230 ms。
- 校正场景在服务端横移 80 cm，拥有者收到真实校正并重放，最终三端位置差小于 8 cm，松键状态保持。报告中的累计校正还包含场景放置产生的校正，不能作为自然移动误差统计；P3 单独采集无放置干扰的区间。
- [动画编译](references/net-movement/p1/p1-animation.json)、[两个变更资产验证](references/net-movement/p1/p1-assets.json)通过。[三端姿态读数](references/net-movement/p1/p1-pose-verified.json)一致，头部离地约 78 cm；[拥有者画面](references/net-movement/p1/p1-fixed-pose_0.png)、[远端画面](references/net-movement/p1/p1-remote-pose_0.png)已观察。滑铲使用锁根的低姿态副本，动画不额外推动胶囊。

本批修复两处实际问题：UE 的 IsWalking 会经虚函数把自定义贴地模式视作行走，改用明确的 MOVE_Walking 判断，避免滑铲重复加速；最初复用的 Dash 中段带有腾空与根偏移，改为独立锁根副本的起跳前姿态。移动预测和素材检查完成后，下一批实现服务端权威攻击。

### P2（2026-11-16）

验证版本：`f474c3fa` 加本批 CombatComponent、移动约束、输入、HUD 和测试。攻击通过所属角色的可靠 Server RPC 请求；服务端拒绝重复、空中和低顶无法站起的攻击。复制动作序号、开始时间、活动状态及结束原因，副本按服务端时钟启动 Montage。命中窗口为动作 1.00–1.45 秒，服务端在当帧骨骼刷新后对右手做半径 35 cm 的 Sweep，按目标与本次序号去重，每次扣 10 点生命值并施加离地反应。训练场生命值最低为 0，角色仍可继续练习。

- [工程生成](references/net-movement/p2/p2-projectfiles-final.txt)与 [Editor 构建](references/net-movement/p2/p2-build-final.txt)通过，最终增量构建 10.36 秒。
- [3 项聚焦 Automation](references/net-movement/p2/automation.json)通过：移动历史重放不覆盖战斗限制；滑铲转攻击、根运动期间移动／跳跃限制、正常结束和空中取消；低顶拒绝；实际手部 Sweep 伤害去重、打断、击飞及落地。新增无控制器目标在测试夹具中显式初始化 Walking 后通过。
- [Dedicated Server + 两客户端](references/net-movement/p2/p2-dedicated.json)与 [Listen Server + Client](references/net-movement/p2/p2-listen.json)各 32 项通过，覆盖完整攻击、滑铲转攻击、蓄力取消、互相攻击导致的受击中断、平台边缘取消。双方最后静止样本也核对了各副本位置收敛。
- [实际动作录像](references/net-movement/p2/p2-final-video.mp4)覆盖上述操作；[采集参数](references/net-movement/p2/p2-final-video.capture.json)记录原生 UE MCP Slate 画面约 7.9 fps，按真实采集时间编码。已观察蓄力、出拳突进、命中离地、取消和恢复；[突进帧](references/net-movement/p2/attack.png)、[命中帧](references/net-movement/p2/hit.png)。
- 自动回归期间临时移除实体按键映射，仍由 Enhanced Input 注入动作，结束后恢复，避免当前窗口的额外按键干扰。播放设置和编辑器节流已恢复。

普通结束和所有中断路径均释放移动限制；解除限制不主动写入 Walking，受击和落差形成的 Falling 由原生移动处理。攻击阶段保留最新 Sprint／Slide 输入意图，Root Motion 负责攻击位移。下一批完成分档延迟／丢包回归与实际 Insights 分析。

### P3（2026-11-16）

验证版本：Runtime 为 `aba375f6`；本批新增 Editor-only 网络 trace 导出 Commandlet、网络矩阵脚本和交付文档，没有修改运行时移动／战斗实现。[工程生成](references/net-movement/p3/p3-projectfiles.txt)与 [Editor 构建](references/net-movement/p3/p3-build.txt)通过，构建 342.18 秒；新增 Commandlet 实际读取 trace 并导出成功。P0–P2 的有效功能与 Automation 证据沿用。

#### 网络回归

每组重新创建 PIE，从出生点开始，预热 8 秒后清零校正统计；通过 Enhanced Input 完成冲刺、滑铲、停止、完整攻击、取消和恢复。整个测量区间不写角色位置，不录屏；每个世界仅对出包施加 RTT/2 延迟和对应丢包率。所有收敛检查通过之后才关闭模拟。两种拓扑共 **10 组、156 项检查通过**，帧率为 59.92–59.99 FPS。

| 拓扑 | 目标 RTT／每端出包丢包 | 实际平均 RTT（ms） | 校正次数 | 最大校正（cm） | SavedMove 峰值 | 最终位置差（cm） |
| --- | --- | ---: | ---: | ---: | ---: | ---: |
| Dedicated | 0／0% | 15.38 | 1 | 1.99 | 6 | 0.003 |
| Dedicated | 100／0% | 136.88 | 2 | 1.99 | 15 | 0.004 |
| Dedicated | 200／0% | 236.97 | 6 | 6.66 | 21 | 0.003 |
| Dedicated | 200／3% | 237.98 | 9 | 3.53 | 26 | 0.001 |
| Dedicated | 500／10% | 536.85 | 9 | 5.97 | 50 | 0.621 |
| Listen | 0／0% | 15.40 | 1 | 1.99 | 6 | 0.002 |
| Listen | 100／0% | 134.62 | 5 | 5.49 | 15 | 0.000 |
| Listen | 200／0% | 234.66 | 5 | 6.66 | 21 | 0.000 |
| Listen | 200／3% | 236.90 | 4 | 2.52 | 24 | 0.569 |
| Listen | 500／10% | 536.58 | 9 | 45.67 | 49 | 0.569 |

[完整统计表](references/net-movement/p3/matrix.csv)及同目录十份 `p3-{topology}-{rtt}-{loss}.json` 保存逐阶段输入结果、实际 RTT、采样和校正事件。校正次数包括零距离的状态／Root Motion 对齐；不能把每次回调都当作可见的位置跳变。每个采样间隔最多发生一次校正，未丢失中间的距离读数。

基础条件下，冲刺／滑铲及松键阶段最大校正 **1.91 cm**，低于预定 10 cm 门槛；全流程最大 6.66 cm。Listen 的 500 ms／10% 边界组在攻击阶段收到 **45.67 cm** 校正，随后最终位置差 0.57 cm，动作序号、取消结果、输入和移动限制均恢复。阶段记录能定位到 Root Motion 攻击期间，尚不足以把该次误差归因到某个具体丢包；该边界组通过的是最终恢复门槛，仍有可见回弹的手感限制。

#### Insights 分析

对 Dedicated 200 ms／3% 组采集 `cpu,frame,net,bookmark`。原始 [trace 压缩包](references/net-movement/p3/p3-insights-trace.zip)解压后可直接打开。原始 session 长 291.43 秒，含此前内存缓存；统计限定在本轮连接 **265.029151–291.099092 秒**，约 26.07 秒，包括连接建立与预热。

| CPU 范围 | 调用数 | 平均耗时（μs） | 最大耗时（μs） | 累计耗时（ms） |
| --- | ---: | ---: | ---: | ---: |
| UCharacterMovementComponent_TickComponent | 9,266 | 37 | 948 | 343.943 |
| NM_PhysSlide | 155 | 35 | 176 | 5.484 |
| NM_ServerMeleeSweep | 138 | 5 | 44 | 0.757 |

[原始 CPU 表](references/net-movement/p3/p3-cpu-bounded.csv)中计时为秒，以上换算并取近似值。`NM_ServerMeleeSweep` 埋点覆盖整个服务端攻击 Tick，含命中窗口外的骨骼采样；不是单次碰撞查询的独立耗时。所有角色副本的移动计时合并统计，本次小型场景未出现滑铲或近战计算热点。

[Networking Insights 原生数据](references/net-movement/p3/p3-network-insights.json)包含 3 个 GameInstance、4 条端侧连接、8 条收发方向记录。只合计出包，避免收发重复计数：5,695 包、160,642 字节，约 6.16 kB/s；其中 5,555 包标记已交付、140 包标记丢弃、0 包未知。2.46% 是本次采样的交付统计，模拟配置仍为每端出包 3%。

- 活动客户端发出 `ServerMovePacked` 1,509 次，Inclusive 231,094 bit，平均约 19.1 字节／调用；服务端解析到 1,475 次，移动意图仍通过原生 CMC 通道传输。其余封包／通道开销体现在 Packet Bytes 中。
- 服务端向该拥有者发出 `ClientMoveResponsePacked` 243 次，Inclusive 17,938 bit，其中既有确认也有校正，不能将 243 当作校正次数。
- `ServerRequestAttack` 2 次、`ServerRequestCancel` 1 次在发送端和服务端记录一致；两条服务端出站连接均记录 `NMCombatComponent` 复制及 `Sequence`、`bActive`、`ServerStartTime`、`EndReason` 属性。移动和战斗数据边界与方案一致。

[汇总](references/net-movement/p3/insights-summary.json)、[CPU 分析日志](references/net-movement/p3/p3-insights-bounded.txt)、[网络分析日志](references/net-movement/p3/p3-network-analysis.txt)一并保留。分析器报告了渲染计时元数据／GPU 顺序警告，以及 4 条连接更新或关闭时的生命周期缺失警告；目标 CPU 埋点和上述连接／RPC 均可解析。网络数值表示已解析记录，不据此推断 trace 包记录绝对完整。

#### 画面与交付

[网络条件下的实际录像](references/net-movement/p3/p3-network-demo.mp4)已观察滑铲、站起、完整攻击、取消和恢复；[滑铲帧](references/net-movement/p3/slide.png)显示自定义模式、输入意图及 RTT。[采集参数](references/net-movement/p3/p3-network-demo.capture.json)为 165 帧、28.89 秒，原生 Slate 采集约 5.68 fps，按实际时间编码。同步截图会占用编辑器执行时间，该录像轮游戏约 28 FPS、最大校正 14.79 cm，其 [独立回归记录](references/net-movement/p3/p3-dedicated-200-3-video.json)通过，未混入上述 60 FPS 矩阵。

功能展示另见 P2 的双人命中／中断录像。输入映射、播放配置、后台节流已恢复，任务编辑器已退出。该轮记录曾将 P0–P3 标为完成；后续用户否定滑铲动作表现，且已撤回战斗范围。上述记录仅保留旧版本的技术验证事实，不能代表当前功能范围或滑铲体验已通过。验证范围为 UE 5.8 Editor／PIE，未执行打包版本验收。
