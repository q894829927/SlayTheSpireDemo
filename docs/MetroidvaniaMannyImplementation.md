# 平台角色 Manny：原生动画接入

日期：2026-11-03。原 Manny 接入状态：**COMPLETE／VALIDATED；实现提交 `f45cb96`。生成／构建、资源载入、11／11 聚焦自动化及 4／4 Action PIE 通过，用户确认完整 Manny 清单“全部正常，通过”，人工验收记为 `USER_REPORTED_PASS`。**

当前后续路线已迁移到真实 AnimBP，原生类只保留快照／时钟和姿态数学，见 [状态机实施记录](MetroidvaniaStateMachineImplementation.md)。
B 的人工 `USER_REPORTED_FAIL` 历史保留；后续 C 已接入 `Combat/MM_Attack_01`，提供站立全身协同和移动／空中上身攻击。
C 最终自动化 13／13 通过、0 错误、100 条故障注入警告，真实制作／重载及精确 AnimBP 受控 Pawn 核验通过。
用户确认“其余操作和图调试都正常”，记为 `USER_REPORTED_PASS`；攻击反馈“仍有问题，先暂时这样吧，下一步再调整”，
记为 **`USER_DEFERRED`，攻击未通过**。本轮停止追加视觉调参并收口，攻击优化留待后续安排。
本文原生代理图和此前通过回执均保留其当时范围，不能替代后续攻击表现验收，也不将 C 记为全面人工通过。

随后用户追加的 Metroidvania 目录副本批次已完成：29 包复制／重映射、路径切换、构建、真实项目重载与 NativeAssembly 单项通过，见第 6 节。
第 3～5 节保留原实现的有效历史证据；该目录副本批次沿用未受影响的行为及用户手感验收，当时没有新增人工待验项目。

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

当前 Runtime 资源根为 `/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny`，下表路径均相对此根。
模板来源保留在原 `/Game/Characters/Mannequins`，最初 29 个包按原字节从本机 UE 5.8 模板复制，来源清单见
[template-assets.json](references/metroidvania/manny/template-assets.json)。
原模板目录保留，当前副本经 UE 原生复制与包引用重映射，副本字节变化有各自哈希记录；
两处均保留 Epic Games 原版权及适用引擎条款，不将它们标为 CC0 或重新许可。
原模板资源载入证据见第 5 节，本次独立副本的检查另记于第 6 节。

| 用途 | 资源／接口 |
|---|---|
| 身体与骨架 | `Meshes/SKM_Manny_Simple`、`Meshes/SK_Mannequin` |
| 待机／跑步 | `Anims/Unarmed/MM_Idle`、`Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd` |
| 起跳／下落／落地／冲刺 | `Anims/Unarmed/Jump/MM_Jump`、`MM_Fall_Loop`、`MM_Land`、`MM_Dash` |
| 动画类 | 该批当时为 `UMVAnimInstance` 与自建原生代理图；只读移动／近战快照，动画资源须有 GC 强引用 |
| 持剑／挥剑 | `MVSword` 附到身体 `hand_r`；局部右臂／手指修饰叠加在移动姿态上，骨盆与腿保留模板动作 |
| 命中与复位 | 保留刀光／火花／短音；R、落坑或退出清理表现缓存，后续攻击不等待动画完成回调 |

该批当时的自建图使用 standalone sequence player、混合及 local／component 空间转换；节点在代理初始化前完成连线，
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
原人工验收收口仅更新文档，当时沿用未受影响的生成／构建、资源、Automation 与 Action PIE 证据，未重新运行 UE 检查。

## 6. Metroidvania 目录独立副本

状态：**COMPLETE／VALIDATED**，当前原生角色使用第 2 节的独立副本目录。

用户随后要求将角色复制到 Metroidvania 目录，保留原模板源包。
本次通过 UE 原生 `AdvancedCopy` 复制 29 个包，再重映射副本内部的序列化软路径；没有移动、重命名或合并原源资产。
为避开实际项目 Runtime CDO 强持有源资源所造成的 RootSet 引用替换限制，复制在无 Runtime 模块的隔离临时 UE 工程中执行，
临时工程使用相同源包字节与包路径；完成原生保存后，再将副本按相同目标路径转回真实项目并核对哈希。
实现脚本见 [copy_metroidvania_manny_assets.py](../tools/copy_metroidvania_manny_assets.py)。

| 项目 | 实际状态／证据 |
|---|---|
| 原生复制及副本依赖 | 29 包成功，网格／动画使用副本骨架；AssetRegistry 的 hard／soft 包依赖不再引用旧模板目录，无缺失 `/Game` 依赖；[local-copy-staging.json](references/metroidvania/manny/local-copy-staging.json) |
| 转入真实项目 | 29 个目标文件保持隔离工程的目标路径与哈希；[local-copy-transfer.json](references/metroidvania/manny/local-copy-transfer.json) |
| 源与地图保护 | 原 29 包、两张原地图、3C 材质与 Native HUD 用户资产 SHA 均保持；未保存地图或重建 Actor |
| 原生路径切换 | `MVCharacter.cpp` 1 处、`MVAnimInstance.cpp` 6 处、`MetroidvaniaMannyTests.cpp` 8 处，共 15 处字面路径替换；行为逻辑未改 |
| 规定项目生成 | PASS，5.96 s |
| 副本切换后 Editor 构建 | PASS，13.76 s；`Saved/Logs/MannyLocalBuild.log` |
| 真实项目只读重载 | PASS，29 包，`native_defaults_use_local_copy=true`、`error=null`；29 个目标 SHA 与隔离工程报告逐项相等；[local-copy-reload.json](references/metroidvania/manny/local-copy-reload.json) |
| Manny 聚焦装配测试 | MCP 显式 `RunTests` 执行 `SlayTheSpireDemo.Metroidvania.Manny.NativeAssembly`，1／1 Success、0 错误、0 警告，0.0903087 s；[local-copy-assembly.json](references/metroidvania/manny/local-copy-assembly.json) |

本次只变更资源归属路径与原生资源引用；原实现的 Gameplay 和用户手感验收保持，
真实项目重载确认角色／动画 CDO 使用独立副本，单项装配测试覆盖实际网格、骨架、六个序列和原生实例。
最初 `StartsWith` 精确叶过滤器返回 `No tests matched`，没有执行测试；随后改用显式名称单次运行成功。
没有重跑另外两项 Manny 行为测试、历史 11 项套件或旧 Action PIE，未把第 5 节报告写成本次副本重跑；
依验证政策沿用未受影响的行为及人工通过证据，无新增人工待验。目录副本以独立本地提交交付，不 push。

## 7. 角色蓝图补齐

状态：**COMPLETE／VALIDATED**。角色 BP 创建／编译保存、生成／构建、真实重载、扩展装配测试及原图 PIE 受控 Pawn 核验均通过。

用户在 Metroidvania 目录中未找到角色 BP；上一批仅交付模型、骨架、动作和材质副本。
本次通过实际 UE MCP `BlueprintTools.create` 创建
`/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/BP_MVCharacter`，父类为 `/Script/SlayTheSpireDemo.MVCharacter`。
内容浏览器中可打开 [BP_MVCharacter.uasset](../Content/SlayTheSpireDemo/Metroidvania/Characters/Manny/BP_MVCharacter.uasset)。

该资产是可在编辑器中查看和放置的 **Character Blueprint**。该 BP 补齐批次当时的动画仍使用原生 `UMVAnimInstance` 自建图，
当时没有新增 AnimBP、动画状态机或 Blueprint Gameplay 行为；后续迁移见本文顶部交叉链接。
UE MCP 实际 `read_graph_dsl` 确认 ConstructionScript 为空函数，EventGraph 仅有默认 BeginPlay／Overlap／Tick 入口且没有执行链，
移动、攻击及表现继续继承原生实现。

原生 `MVGameMode` 现在优先加载 `BP_MVCharacter.BP_MVCharacter_C` 作为 `DefaultPawnClass`；
加载失败时回退 `AMVCharacter`，保证角色蓝图缺失时仍可启动。
既有 `Manny.NativeAssembly` 增加生成类／直接父类、GameMode CDO 默认 Pawn 检查，并在原 Lab.World 的独立位置生成 BP 实例，
Tick 后验证实际 Manny 副本网格与 `UMVAnimInstance`；原生角色 fixture 保持。

| 检查 | 实际状态／证据 |
|---|---|
| 创建／编译／保存 | UE MCP 创建成功；`compile_blueprint` 使用 `warnings_as_errors=true` 通过；`save_assets` 只保存此 BP，返回 true；[bp-creation.json](references/metroidvania/manny/bp-creation.json) |
| Blueprint 图检查 | MCP 实际 DSL 检查通过，未新增执行链 |
| 规定项目生成 | PASS，5.97 s；`Saved/Logs/MannyBPProjectFiles.log` |
| Editor 构建 | PASS，28.42 s；`Saved/Logs/MannyBPBuild.log` |
| 真实项目 BP／CDO 重载 | PASS，`BS_UP_TO_DATE`、直接父类为 `MVCharacter`，GameMode 默认 Pawn 为 `BP_MVCharacter_C`；默认网格／动画类正确，网格变换与原生 CDO 完全相同；[bp-pie.json](references/metroidvania/manny/bp-pie.json) |
| 扩展 NativeAssembly | MCP 显式 `RunTests`：1／1 Success、0 错误、0 警告，0.61097753 s；[bp-assembly.json](references/metroidvania/manny/bp-assembly.json)，与第 6 节旧单项报告分开记录 |
| 原图真实 PIE | `L_MV_3CLab` 中实际玩家类为 `BP_MVCharacter_C`，由 `MVPlayerController` 控制；使用 Manny 副本网格并初始化 `UMVAnimInstance`；`input_injected=false`、`assets_saved=false`、`map_modified=false`、`callback_retired=true`；[bp-pie.json](references/metroidvania/manny/bp-pie.json) |
| 资源只读复核 | PASS，原 29 个副本 SHA 保持，新增资源仅 `BP_MVCharacter`；[bp-resource-reload.json](references/metroidvania/manny/bp-resource-reload.json) |

两次只读 Python 检查曾因 API 名称与 UE 5.8 实际 getter 不符而停止，改用实际 getter 后通过；没有为此修改 BP 或 C++。
PIE 核验完成后已通过 MCP 停止运行，选择并打开角色 BP，实际界面见 [bp-editor.png](references/metroidvania/manny/bp-editor.png)。
该截图显示数据蓝图的默认值页面；如需查看组件及空图，可点击顶部 `Open Full Blueprint Editor`。
该批展示的是角色 BP，当时动画继续使用原生 `UMVAnimInstance`，尚未将动画图或状态机迁入 AnimBP。

只读核验脚本为 [validate_metroidvania_character_bp.py](../tools/validate_metroidvania_character_bp.py)，
启动检查不保存地图、不注入输入，一次性 PIE 装配检查结束后已退役回调；该证据不扩大为重复的物理操作或手感验收。
本次补齐编辑器角色资产与 GameMode 默认生成类，原 Manny Gameplay 及人工通过范围保持，无新增人工待验，不扩大完整 P2。
