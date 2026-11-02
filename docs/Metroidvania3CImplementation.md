# 平台人物 3C-A：跳跃、近战与表现实施方案

日期：2026-11-02。起点：`828d31c`。状态：**3C-A 实现与自动状态门禁通过，双实例保存冲突已恢复并通过保存／重载／PIE 检查；物理按键、音效、动画视觉与手感待用户验收，未封板**。

2026-11-03 当前人物已按用户要求改为 UE Manny；本文关节粗模和程序身体动画是历史实现。
近战、移动与镜头合同继续适用；Manny 本批跑跳、持剑、左右地面／空中挥剑和复位清单已获用户“全部正常，通过”回执。
新的模型／动画实现与验收范围见 [Manny 接入记录](MetroidvaniaMannyImplementation.md)，不将此回执追记为旧粗模外观或其余 P2 验收。

## 1. 目标与范围

用户要求以游戏程序员视角设计人物 3C，保证跳跃与近战的操作反馈，并查找或自行实现素材。
本批承接已验收的 P1，交付可直接试玩的角色、控制、相机与近战训练场。
这是 P2 的近战子集，不代表巡逻敌人、玩家受伤／复活、存档点或探索进度已经完成。

- Character：以分节低多边形剑士替代原方块，表现待机、跑动、起跳、空中收腿、落地回弹与挥剑。
- Control：保留 P1 的即时跳跃、长短跳、缓冲／土狼、二段跳与冲刺，左键接入普通近战。
- Camera：保留侧视、死区、前视和运动模糊关闭；仅在伤害提交后增加短小的命中脉冲。
- 练习：独立 `L_MV_3CLab`，复用 P1 路线几何并增加两个可重置训练靶，不改 P1 原地图资产。

不新增通用能力框架、GAS、Niagara 依赖、连招树、全局慢动作或资源导入插件。
不用电脑控制模拟键鼠；代理使用 UE MCP、原生命令行与 UE Python，用户完成物理按键和主观体验验收。

## 2. 手感基线

| 项目 | 本批起点与目的 |
|---|---|
| 跳跃物理 | 保持 P1：600 cm/s、跳速 850、GravityScale 2.4、土狼 0.10 s、缓冲 0.12 s、松键上升速度倍率 0.5 |
| 起跳表现 | 按下后立即起跳；收腿和姿态只作用于模型，不给胶囊加动画前摇 |
| 近战节奏 | 0.08 s 前摇、0.10 s 生效、0.16 s 后摇，共 0.34 s；均暴露为调参属性 |
| 输入缓冲 | 0.12 s 单槽意图，连续点击最多暂存一刀；过期输入不能在之后突然补刀；按住不会自动连发 |
| 朝向 | 开始攻击时捕获朝向；该刀期间可反向移动，但角色与命中方向保持一致，结束后恢复转向 |
| 跳攻 | 允许移动与跳跃同时进行，不重置跳跃／空中冲刺次数，不改变重力或平移胶囊 |
| 冲刺 | 攻击与冲刺双向互斥；冲刺期间的攻击请求拒绝，不暗中暂存 |
| 判定 | 前方盒体扫掠：偏移 100 cm，半尺寸 `(75,65,65)`；只在生效时间区间结算，避免隔墙及背后误伤 |
| 命中反馈 | 已提交伤害后闪色、短回弹、火花、原创命中声及约 3 cm／0.08 s 镜头脉冲；不停止 Gameplay |
| 训练靶 | 显式 SpawnId 101／102、每靶 3 HP，归零后约 1.2 s 重置；不阻挡玩家通行 |

这些数值是本次可调版本的实现基线，是否好用以自动证据与用户试玩共同判断，不能仅凭参数保证手感。

## 3. 权威、顺序与中断

`UMVMeleeComponent` 拥有实时攻击意图、时间窗口与本次命中集合；`UMVHealthComponent` 拥有训练对象的生命。
`AMVCharacter` 与 CharacterMovement 继续拥有移动状态。视觉组件、相机、音效和动画不决定伤害，不推进卡牌队列。

每次 Tick 将上一采样至当前采样的移动段裁剪到生效时间区间；一帧跨过整个生效窗口也必须处理交集。
先按 Pawn／WorldDynamic 收集候选，再按显式 `SpawnId` 排序，拒绝缺失或重复 ID，逐目标检查遮挡。
不用 actor 地址、对象遍历顺序或碰撞结果返回顺序决定提交顺序。同一刀同一生命组件最多成功提交一次。

R／落坑复位、EndPlay 清除当前攻击和缓冲。训练靶死亡只触发一次重置计时；已经归零的对象拒绝继续扣血。
模型、声音、材质缺失不能延迟攻击结束或改变伤害。视觉顿帧只暂停可视部件，不修改 World／Actor TimeDilation。

## 4. 素材选择与来源

已查找作者一手素材，作为将来替换候选：

| 来源 | 核验结果 | 本批采用情况 |
|---|---|---|
| [Quaternius Universal Animation Library](https://quaternius.itch.io/universal-animation-library) | 作者标注 CC0，有关闭 Root Motion 的版本，UE 导出为 GLB；免费 Standard 与付费版本范围不同 | 已研究，未下载、未导入，不将宣传的完整动作数量当作免费清单 |
| [Kenney Impact Sounds](https://kenney.nl/assets/impact-sounds) | 作者列 130 个音效、CC0 | 已研究，未下载、未导入 |
| 本批低多边形角色 | Engine BasicShapes 组装，肩肘髋膝、剑与刀光由项目 C++ 实现 | 实际采用；没有外部角色包或动画版权依赖 |
| 本批原创音效 | 项目 Python 标准库以固定 seed 合成挥击、命中、起跳、落地，保留生成器和 WAV | 实际采用；无外部录音或音乐 |

代码原生动画先用于本次手感迭代。将来可用骨骼动画替换可视部件，仍由独立 Gameplay 窗口结算命中。
`M_MV3CSurface` 是本批专属材质，使用 `Tint` 与 `Emissive` 参数；四个 SoundWave 位于专属 Audio 目录。
音效生成器为 [generate_metroidvania_3c_audio.py](../tools/generate_metroidvania_3c_audio.py)，
四个 WAV 保留在 `Content/SlayTheSpireDemo/Metroidvania/Audio/Source/`：合计 **59,270 bytes**，
均为单声道、16-bit、44100 Hz PCM，使用固定 seed 生成。源文件峰值 28,835，低于 16-bit 上限，无单文件削波；
源文件检查不等于实际播放听感验收。最终运行时播放音量倍率为 0.35，仍待用户确认音量和混音体验。

## 5. 装配、回退与验证顺序

1. 完成原生实现和聚焦测试，按根 AGENTS 的 UE 5.8 命令生成项目文件及构建。
2. 仅在需要组装资源时，确认同项目只有当前 Editor，且地图与专属输出没有未保存修改，再显式运行 `tools/setup_metroidvania_3c_lab.py`。正常试玩直接打开已保存的 `L_MV_3CLab`，不重放装配脚本。
3. 用 UE MCP 核对新地图、GameMode、训练靶身份／生命与资源，运行 `SlayTheSpireDemo.Metroidvania` 受影响聚焦测试。
4. 在真实 3C 地图用 Action 输入注入检查攻击、HP、恢复与输入生命周期；用户再判断动画、声音和键鼠手感。
5. 记录真实结果，完成独立本地提交，不 push；不能用自动化代替人工验收。

作者脚本在访问装配子系统或修改对象前，先按规范化后的完整 `.uproject` 路径检查唯一 Editor；
发现双实例、无法识别的进程或查询失败时拒绝写入。它还会拒绝未保存地图及已有未保存修改的专属材质／音频。
确认可装配后只重建自身标签的对象，只保存指定地图及专属资源，不保存／丢弃用户修改。
任务临时自动装配及恢复保存 hook 均已退役，崩溃恢复重放旧启动命令也只输出退役提示，
不再自动组装、保存或注册输入验证。
原 P1 地图保持独立，可用于受影响移动回归；需要回退本批时按本地提交回退，绝不通过 Legacy UI 恢复。

## 6. 验收清单

### 自动化门禁

| 项目 | 通过条件 | 状态 |
|---|---|---|
| 构建 | 规定生成与 Editor 构建成功，记录实际日志 | 通过：生成 7.76 s、实现构建 71.08 s；最后纯表现修正构建 13.76 s |
| 既有移动回归 | 受影响的四组 P1 Movement 测试通过，无次数／冲刺退化 | 通过：4／4 Movement，属于本次 8／8 聚焦结果 |
| 攻击窗口 | 前摇／后摇无伤、生效一次、整段跨帧也不漏判；30／60／120 规则一致 | 通过：`Melee.WindowAndDedup`，包含 0.24 s 单步跨过完整生效窗口 |
| 目标与顺序 | 同对象多碰撞组件去重、背后／深度外／隔墙拒绝，显式 ID 排序与无效 ID 拒绝 | 通过：`Melee.TargetingAndStableOrder` |
| 操作组合 | 攻击／冲刺互斥，空中攻击保留跳跃及空冲预算，移动可反向且攻向锁定 | 通过：`Melee.DashAirAndFacing` |
| 缓冲／恢复 | 单槽缓冲只执行一次、过期取消、复位清除意图，销毁后无幽灵命中 | 通过：`Melee.BufferAndReset` |
| 地图资源 | 新地图、两个靶、材质和四个音频真实创建并能载入 | 通过：独立 3C 地图、6 个自身生成 Actor、主材质与 4 个 SoundWave 已保存，清单见第 7 节 |
| 真实地图 Action PIE | 当前 Controller 输入实际触发攻击、空中命中、前摇复位与训练靶自动恢复 | 4／4 通过，实测中位 59.9995 FPS；仅报告当前实测帧率 |
| 保存恢复 | 单 Editor 下完整地图、材质均保存成功；不把中断装配留下的半成品内存地图直接覆盖磁盘 | 通过：地图／材质强制保存均为 true，6 个生成 Actor 与两个靶身份完整，`actors_rebuilt=false` |
| 作者脚本前置检查 | 精确项目路径、双实例拒绝及无法确认所有权时拒绝写入 | 通过：5／5 定向检查；仅执行 AST 抽取的预检，没有导入 Unreal 或执行装配主体 |
| 保存后重载与 PIE | 从磁盘重开地图，资源不脏；能使用原生角色与 GameMode 启动 PIE | 通过：重载后 6 个生成 Actor、map／material 均不脏；PIE 有原生角色、两靶 101／102，启动 0.146 s |

8／8 Automation 与 4／4 Action PIE 均在最终纯表现修正前执行。
最后修改仅涉及可视姿态同步、剑与剑弧角度及音量，不改变上述 Gameplay／物理合同；
按 [ValidationExecutionPolicy.md](ValidationExecutionPolicy.md) 复用有效状态证据，未重复运行，
不表述为最后表现构建后重新跑过的结果。

### 人工 PIE 门禁

状态：**USER ACTION REQUIRED：构建、资源装配与自动状态检查已通过；请在新地图核对物理按键、动画、声音和主观手感**。

验收地图为 `/Game/SlayTheSpireDemo/Metroidvania/Maps/L_MV_3CLab`，使用 `MVGameMode`。
进入正常 PIE 并点击视口取得键鼠焦点后，按下列清单检查。自动注入脚本不作为此阶段的人工操作，
当前没有用户通过反馈，不预填通过；代理不使用电脑控制代替用户的物理按键和主观体验。

| 操作步骤 | 预期现象与通过条件 |
|---|---|
| A/D 跑动，轻点／长按跳跃并使用二段跳 | 人形动作可读，起跳立即响应、长短跳明显；收腿／落地动作不改变已验收路线距离 |
| 靶前单击左键、快速双击、按住左键 | 单击一刀，前摇短而可读；临近后摇点击能顺畅续一刀，按住不无限连发 |
| 移动／跳跃中挥剑，攻击中尝试 Shift，再在冲刺中点左键 | 可移动跳攻，攻向与刀光一致，无意外转身伤害；攻击和冲刺互斥且结束后操作正常 |
| 左右两侧击打训练靶，反复攻击直至归零 | 每刀 HP 只减一次，刀光／闪白／火花／声音同步，靶短回弹后可继续练习 |
| 连续起跳、落地、挥空与命中，观察镜头和文字 | 音量不过载、挥空与命中可区分；镜头反馈短小，墙字保持可读，不明显晕动 |
| 攻击前摇／生效期间按 R 或落坑后再操作 | 动作、特效、缓冲和冷却恢复正常，没有残留剑弧、补刀或永久卡住 |

反馈须注明是否通过、问题操作和具体观察；截图不单独证明声音、连续动作或键鼠手感。

## 7. 实际执行证据

### 7.1 生成与构建

按根 AGENTS 规定的 UE 5.8 bundled .NET 10 项目生成／Editor 构建流程执行：

| 执行范围 | 结果 | 日志 |
|---|---|---|
| 项目文件生成 | 通过，7.76 s | `Saved/Logs/Metroidvania3CProjectFiles.log` |
| 3C-A 原生实现与新增测试构建 | 通过，71.08 s | `Saved/Logs/Metroidvania3CBuild.log` |
| 最后纯表现修正构建 | 通过，13.76 s | `Saved/Logs/Metroidvania3CBuildVisual.log` |

最后表现修正使命中时缓存当前生效姿态，剑与剑弧的生效角度统一为 -60°→-125°，
并将播放音量倍率设为 0.35。它们已构建，视觉同步和听感是否合适仍由第 6 节用户试玩确认。

### 7.2 地图与资产装配

[setup_metroidvania_3c_lab.py](../tools/setup_metroidvania_3c_lab.py) 已实际执行并输出 `MV_3C_LAB_SAVED`。
独立地图 `L_MV_3CLab` 复制 P1 几何，保存本批自身的 **6 个 Actor：2 个训练靶、4 个路标**；
两个靶的 SpawnId 为 101／102、最大生命均为 3。`M_MV3CSurface` 与 Swing／Hit／Jump／Land
四个 SoundWave 均已创建、导入和保存。
清单为 `Saved/Metroidvania3CLabSetup.json`，成功执行日志为 `Saved/Logs/Metroidvania3CEditorFinal.log`。

原 P1 地图 `L_MV_MovementLab` 的 SHA-256 为
`3b139d02128be4c34fbee2436f275b4c14f84e4f9c8c83c6be2a48a505c5231c`，与 Git 中一致，没有修改源地图资产。

首次使用通用资产复制 World 后载入地图，在编辑器垃圾回收阶段触发 `World Memory Leaks` Fatal，
日志保留于 `Saved/Logs/Metroidvania3CEditor-backup-2026.11.02-06.49.46.log`。作者脚本已改用正式关卡接口
`LevelEditorSubsystem.new_level_from_template`；重开编辑器后地图与资源成功创建保存。
这是作者脚本的地图复制路径修正，没有因此修改或重复构建 C++。

### 7.3 聚焦 Automation

本次通过 UE MCP 运行 `SlayTheSpireDemo.Metroidvania` 受影响前缀：**8／8 通过，0 错误、0 警告、0 跳过**，
耗时 1.817153 s。逐项报告为 `Saved/Metroidvania3CAutomation.json`，执行日志为
`Saved/Logs/Metroidvania3CEditorFinal.log`。
范围是四组既有 `Movement` 与四组新增 `Melee`：

| 前缀内后缀 | 结果 |
|---|---|
| `Movement.JumpBudgetAndCoyote` | 通过 |
| `Movement.BufferedJumpAndCut` | 通过 |
| `Movement.DashSweepAndTiming` | 通过 |
| `Movement.AirDashCooldownAndReset` | 通过 |
| `Melee.WindowAndDedup` | 通过 |
| `Melee.TargetingAndStableOrder` | 通过 |
| `Melee.DashAirAndFacing` | 通过 |
| `Melee.BufferAndReset` | 通过 |

### 7.4 真实地图输入与状态

[validate_metroidvania_3c_pie.py](../tools/validate_metroidvania_3c_pie.py) 在新地图真实 PIE 中执行，
通过当前 Controller 的运行时 Enhanced Input Action 注入输入，没有直接调用伤害接口。
仅在起测前定位角色并等待落稳；四个场景 **4／4 通过**、`passed=true`、`error=null`：

| 场景 | 实际状态结果 |
|---|---|
| `held_attack` | 按住 Attack Action 只触发一刀，靶 101 从 3 HP 降到 2 HP，动作正常结束 |
| `air_attack` | Jump 与 Attack Action 触发真实空中命中，靶 102 从 3 HP 降到 2 HP，JumpCount 保持 1 |
| `windup_reset` | 前摇通过 Reset Action 复位，靶 101 保持 2 HP，无幽灵命中或缓冲补刀 |
| `death_timer` | 两次实际攻击使靶 101 从剩余 2 HP 归零，再由真实计时器恢复为 3 HP；实测等待 1.20036 s |

报告为 `Saved/Metroidvania3CPIE.json`，日志为 `Saved/Logs/Metroidvania3CEditorFinal.log`。
本次实测中位 59.9995 FPS，只报告该轮实际采样，不据此证明真实地图 30／60／120 三档均运行过。
脚本结束已通过 Reset Action 返回出生点，后台 CPU 节流已恢复，没有保存配置。

### 7.5 双实例保存冲突与恢复

后续另一个 Editor 用旧启动命令重新运行装配脚本，当时同项目已有试玩实例。
新实例保存 `M_MV3CSurface` 与 `L_MV_3CLab` 时均出现 Windows **Error 32／sharing violation**：
占用文件不能被移动到保存临时目录。实际日志为 `Saved/Logs/Metroidvania3CEditor.log`，
稳定备份为 `Saved/Recovery/Metroidvania3C_20261102_170829/save_failure.log`。
这是双实例下重复装配导致的保存冲突；最新 CrashContext 仍是先前通用 World 复制的 GC Fatal，
不是本次又发生相同崩溃的证据。

中断的脚本在保存材质失败前已移除自身旧 Actor，因此没有在解锁后直接保存该半成品内存地图。
恢复前先在 `Saved/Recovery/Metroidvania3C_20261102_170829/` 备份完整地图
`L_MV_3CLab.complete.umap`、材质 `M_MV3CSurface.complete.uasset`、失败临时文件和日志。
随后收敛为单实例，载入完整的已保存地图，核对对象后再强制保存，没有重建训练 Actor。

| 恢复检查 | 实际结果与证据 |
|---|---|
| 完整地图与资源保存 | `Saved/Metroidvania3CSaveRecovery.json`：地图、材质保存均为 true；SpawnId `[101,102]`、6 个生成 Actor、4 个 SoundWave，`actors_rebuilt=false` |
| 前置检查定向验证 | `Saved/Metroidvania3CAuthoringPreflight.json`：5／5 通过，详见下文；未导入 `unreal`，未执行装配主体，资产写入为 0 |
| 从磁盘重新载入 | UE MCP `load_level` 成功；6 个生成 Actor 齐全，地图与材质 `is_dirty=false`；`Saved/Metroidvania3CSaveRecoveryMCP.json` |
| 恢复后最短 PIE | UE MCP 启动成功、`IsPIERunning=true`；6 个生成 Actor 均在 `UEDPIE_0_L_MV_3CLab`，存在 `MVCharacter_0`，两靶的 SpawnId 为 101／102、MaxHealth 均为 3 |

前置检查的五项实际范围是：`actual_dual_editor_snapshot_rejected`、`normalized_exact_project_path`、
`query_failure_rejected`、`unreadable_process_rejected` 与 `live_single_editor_identified`。
它们验证路径及实例所有权判断，不冒充再次执行完整作者脚本。

恢复日志为 `Saved/Logs/Metroidvania3CSaveRecovery.log`：使用 `MVGameMode`，PIE 启动 0.146 s；
该次日志没有 Error 32、GC Fatal、`LogPython Error` 或 `LogWindows Error`。
曾出现的 MCP 旧会话失效已通过重新初始化连接恢复，不属于资源保存或 Gameplay 故障。
此次只补充保存、重载及最短 PIE 门禁，没有重跑未受影响的 8／8 Automation 或 4／4 Action 状态检查，也无需重建 C++。

`Saved/mv_3c_bootstrap.py` 与本次执行过的 `Saved/mv_3c_recovery_verify.py` 均已替换为无写入的退役提示；
恢复保存脚本的已执行版本保留在上述备份目录的 `mv_3c_recovery_verify.executed.py`。
这样旧装配命令与当前恢复命令在将来被重放时，都不会再次修改或保存项目资产。

地图经 UE 原生重新保存后，SHA-256 为
`6648f39de7ab9f23d2ea616af49f7ff480289dfb73ea4a4c2a17e330729bdd82`，该真实资产变更纳入本次修复提交；
材质字节未变，P1 源地图及既有 Native HUD 用户资产的 SHA 保持。
恢复后保留单实例的干净 PIE 供用户试玩，没有自动装配或输入脚本运行；这一最短运行检查不代替第 6 节音画与手感验收。

### 7.6 证据边界与交付状态

自动状态证据先于最后纯表现修改，按政策有效复用，未在最终表现构建后重复执行。
音效 WAV 格式和峰值、资源载入、C++ Automation 及 Action 注入不证明物理按键路由、
声音质感、动画连续表现或主观手感；这些仍是第 6 节的 `USER ACTION REQUIRED`。
没有 packaged-game／Shipping 验证证据。

本批范围为 **3C-A 近战与人物表现子集**，不是完整 P2，没有实现巡逻敌人、玩家生命／受伤／复活或存档。
人工验收尚待用户反馈，不标记 COMPLETE／SEALED，不自动展开后续玩法；本批以独立本地提交交付，不 push。
