# 平台角色 Manny：原生动画接入

日期：2026-11-03。状态：**本批 COMPLETE／VALIDATED；实现提交 `f45cb96`。生成／构建、资源载入、11／11 聚焦自动化及 4／4 Action PIE 通过，用户确认完整 Manny 清单“全部正常，通过”，人工验收记为 `USER_REPORTED_PASS`。**

## 1. 目标与边界

用户停止自制猫草模及 Tripo 修整后，改找免费现成角色；本批采用已安装 UE 5.8 的 Manny 模板资源，
替换平台关节粗模，接入待机、跑动、空中、落地和冲刺表现，并将现有剑接到右手。
Manny 是本批可试玩人物，不代表已制作猫外形、两套服装、换装系统或完整 P2。

保留 `AMVCharacter`／CharacterMovement 的移动、跳跃、冲刺、胶囊和相机，保留 `UMVMeleeComponent` 的
0.08／0.10／0.16 s 攻击时序、命中集合与稳定顺序。动画、剑、刀光、声音或素材缺失不能延迟 Gameplay，
不从 Animation Notify 结算伤害，不用 Root Motion 驱动胶囊。
既有 `/Game/SlayTheSpireDemo/Metroidvania/Maps/L_MV_3CLab` 继续使用，不重建训练靶或路线 Actor，
不修改 P1 原图、默认入口、现有输入或 Native HUD 用户资产。

## 2. 资源与实现合同

模板根为 `/Game/Characters/Mannequins`，原生包路径保持，来源清单见
[template-assets.json](references/metroidvania/manny/template-assets.json)。
资源按原字节从本机 UE 5.8 模板复制，保留 Epic Games 原版权及适用引擎条款；不将它们标为 CC0 或重新许可。
29 个原字节模板包已通过 UE 原生载入及依赖检查，实际结果见第 5 节。

| 用途 | 资源／接口 |
|---|---|
| 身体与骨架 | `Meshes/SKM_Manny_Simple`、`Meshes/SK_Mannequin` |
| 待机／跑步 | `Anims/Unarmed/MM_Idle`、`Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd` |
| 起跳／下落／落地／冲刺 | `Anims/Unarmed/Jump/MM_Jump`、`MM_Fall_Loop`、`MM_Land`、`MM_Dash` |
| 动画类 | `UMVAnimInstance` 与自建原生代理图；只读移动／近战快照，动画资源须有 GC 强引用 |
| 持剑／挥剑 | `MVSword` 附到身体 `hand_r`；局部右臂／手指修饰叠加在移动姿态上，骨盆与腿保留模板动作 |
| 命中与复位 | 保留刀光／火花／短音；R、落坑或退出清理表现缓存，后续攻击不等待动画完成回调 |

自建图使用 standalone sequence player、混合及 local／component 空间转换；节点在代理初始化前完成连线，
登记需要的节点生命周期。`PreUpdate` 在游戏线程取得快照，工作线程只消费快照及节点数据。
动画模式为 `IgnoreRootMotion`，骨骼网格与所有纯表现几何不参与移动／命中碰撞。
自建图另在 component 空间将 `root` 的平移／旋转锁回实际参考姿势，抑制模板 root 轨道引起的视觉漂移；
不修改共享序列资源，胶囊仍由 CharacterMovement 推进。左右挥击及下落的运行态快照中，根骨 component 平移为零、旋转为单位四元数；
这证明已采样姿态符合锁定目标；连续动作、右手握点、挥剑方向、脚底及过渡的本批观感由第 4 节用户试玩回执确认。

## 3. 自动门禁与执行顺序

| 顺序 | 操作与通过条件 | 当前状态 |
|---|---|---|
| 1 | 按根规则使用 UE 5.8 捆绑 .NET 先生成工程，再构建 `SlayTheSpireDemoEditor Win64 Development` | 项目生成 9.64 s 通过；修正后构建 7.78 s 通过 |
| 2 | UE 原生载入角色／动画类及真实模板资源，核对依赖、骨架和动画可用，无载入错误 | `ExecutePythonScript` 实际验证通过；29 包可载入，无缺失的 `/Game` 硬依赖 |
| 3 | 载入原 `L_MV_3CLab`，核对现有地图与训练靶，确认原生角色呈现 Manny；不重新运行装配生成脚本 | 原图／靶核对及 4／4 Action PIE 通过；静态姿态已观察，用户观感验收通过 |
| 4 | 执行 `SlayTheSpireDemo.Metroidvania` 聚焦套件，覆盖既有四组 Movement、四组 Melee 与新增 Manny 接入测试 | 11／11 Success、0 错误；101 条缺网格 `hand_r` 警告详见第 5 节 |
| 5 | 用户用物理键鼠在原图检查跑跳、持剑、左右挥击与复位 | `USER_REPORTED_PASS`，2026-11-03 回执“全部正常，通过” |
| 6 | 以独立本地提交交付，不 push | 原实现提交为 `f45cb96`；本次仅补人工验收文档，不将后续文档提交误记为实现提交 |

新增 [MetroidvaniaMannyTests.cpp](../Source/SlayTheSpireDemoTests/Private/MetroidvaniaMannyTests.cpp) 只验证新增合同：
真实 mesh／skeleton 与原生动画实例、无碰撞／Root Motion 权限、右手剑挂接及旧体块移除，
表现缺失后的 Gameplay 退化，以及命中表现中复位后可继续攻击。
不复制既有八组能力规则，也不以自动化参数断言代替动画质量验收。

## 4. 用户 PIE 验收回执

状态：**`USER_REPORTED_PASS`**。2026-11-03，用户对完整 Manny 清单明确回复：**“全部正常，通过”**。
该回执对应实现 `f45cb96`，覆盖 A／D 移动、长短跳／二段跳、Shift 冲刺、左右地面／空中挥剑、
挥剑时按 R 后再次攻击，以及脚底、握剑、衔接、方向和手感。以下三项人工清单均据此关闭。

自动输入 bridge 已退役，后台 CPU 节流已恢复为 true；已通过 MCP 重开干净 PIE 供用户试玩。

1. 在 `L_MV_3CLab` 开始 PIE，用 A／D、Space 和 Shift 跑动、长短跳、二段跳与冲刺。预期脚底接近地面、过渡可读，胶囊响应即时，模型无明显漂移或异常扭曲。
2. 朝左右分别移动、地面／空中点击左键。预期剑握在右手，挥剑与攻向一致，原生动作和局部右臂衔接可读，每刀命中节奏保持。
3. 在挥剑或命中时按 R，再次移动和攻击。预期没有残留刀光、火花或僵住姿态，角色能立即继续操作。

上述人工通过来自用户试玩回执；静态截图和 Action 注入仍只证明各自记录的范围。
本批不要求 packaged-game／Shipping，也没有此类证据；不将本批完成写成整个 P2 完成。

## 5. 实际证据

| 已执行检查 | 实际结果／证据 |
|---|---|
| 规定项目生成 | PASS，9.64 s；`Saved/Logs/MetroidvaniaMannyProjectFiles.log` |
| Editor 构建 | 首次 89.94 s 构建因局部 `Skeleton` 名遮蔽的 C4458 失败；修正命名后增量构建 PASS，7.78 s，`Saved/Logs/MetroidvaniaMannyBuildFixed.log` |
| 模板包及依赖 | 29／29 真实 UObject 可载入、SHA 与原模板一致，缺失的 `/Game` 硬依赖为 0；[assets-validation.json](references/metroidvania/manny/assets-validation.json) |
| 动画／原生类 | 六个序列同一 `SK_Mannequin` 且有有效时长；`MVCharacter`／`MVAnimInstance` 可载入，角色 CDO 使用 `SKM_Manny_Simple` |
| 原图与现场保护 | 原 `L_MV_3CLab` 可载入，靶 101／102 的 MaxHealth 均为 3；`actors_rebuilt=false`、`assets_saved=false`；两张原地图、专属材质与 Native HUD 用户资产 SHA 均保持 |
| MCP 聚焦 Automation | 11／11 Success、0 错误、总计 3.200039 s；[automation.json](references/metroidvania/manny/automation.json)。真实运行含 101 条无网格 `hand_r` 警告，见下文 |
| 真实地图 Action PIE | `held_attack`、`air_attack`、`windup_reset`、`death_timer` 四项全部通过，`passed=true`、`error=null`、复位返回出生点；[action-pie.json](references/metroidvania/manny/action-pie.json) |
| 原生截图与运行态姿态 | UE MCP `CaptureEditorImage` 取得四张静态图，另保留左右回收／下落的真实骨骼快照；具体链接见下文 |
| 用户物理键鼠与观感 | 2026-11-03 对第 4 节完整 Manny 清单回复“全部正常，通过”；`USER_REPORTED_PASS`，对应原实现 `f45cb96` |

以上资源检查由 UE 原生启动参数 `ExecutePythonScript` 执行，脚本完成后正常退出。
复制来源及哈希见来源清单，运行载入结果见 `assets-validation.json`；没有重存模板资源或重建旧训练场。
原模板 Root Motion 设置并不统一：Jog 与 Dash 启用提取，Fall／Jump／Land 有强制 root 锁定，Idle 无此标记；
因此使用 `IgnoreRootMotion` 配合原生图的参考 root 锁定，不静默修改共享动画包。

11 项 Automation 包含既有 Movement 4＋Melee 4＋新增 Manny 3，不将它们全部记为新增测试。
缺失表现的定向用例主动清空人物网格；报告保留 101 条 `GetSocketInfoByName(hand_r): No SkeletalMesh` 警告，
其中 100 条归入 `Manny.MissingPresentationCannotGateGameplay`，1 条记录在 `Melee.BufferAndReset`。
没有错误或失败，不将该次结果写为零警告。

Action PIE 使用当前 Controller 的 Enhanced Input Action 注入，覆盖按住只出一刀、空中攻击、前摇复位及靶归零后恢复。
实测中位 59.9995208 FPS，只报告本次采样，不证明 30／60／120 三档通过。
首次在已运行的旧 PIE 中因靶初始 HP 非 3 未满足前置条件而停止，未注入输入；
通过 MCP 重开干净 PIE 后四项通过，没有为此修改代码。
脚本结束返回出生点并恢复临时后台节流，报告原件 `Saved/MetroidvaniaMannyActionPIE.json` 按原字节保留为项目内证据。

静态图为 [持剑待机](references/metroidvania/manny/idle-editor.png)、
[向右挥击回收](references/metroidvania/manny/recovery-right-editor.png)、
[向左挥击回收](references/metroidvania/manny/recovery-left-editor.png)、
[下落](references/metroidvania/manny/fall-editor.png)。对应
[右向快照](references/metroidvania/manny/pose-recovery-right.json)、
[左向快照](references/metroidvania/manny/pose-recovery-left.json) 与
[下落快照](references/metroidvania/manny/pose-fall.json) 中的 `root` 均为 component 平移 `(0,0,0)`、单位旋转。
这些证据只覆盖已观察的静态姿态和采样状态，不能证明连续过渡、物理按键、音效或用户手感。
本批人工门禁已由第 4 节用户回执关闭，Manny 接入为 COMPLETE／VALIDATED，不扩大为完整 P2 完成。
本次仅更新验收文档，沿用未受影响的生成／构建、资源、Automation 与 Action PIE 证据，未重新运行 UE 检查。
