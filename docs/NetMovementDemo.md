# 多人移动实验场

## 当前范围

2026-11-16 用户要求“收回范围”。当前 Demo 限定为第三人称角色移动、冲刺、滑铲、客户端预测与服务端重演，以及对应的网络调试和回归。移除攻击／取消输入、战斗组件、生命值、命中、伤害、击飞、战斗移动锁及专用攻击素材。原 P2 战斗计划撤回，原 P0–P3 整体完成状态不再适用。

本批开始于 `7119239e`，运行验证时 HEAD 为 `fd4b431a` 加本批范围清理。期间另一批提交只新增 Lyra 素材，未改动本 Demo 或 C++。代码位于 `Source/SlayTheSpireDemo/NetMovement/`，资源位于 `/Game/SlayTheSpireDemo/NetMovement/`，专属地图使用 NMGameMode。卡牌、平台、FPS 等其他模式不属于此次修改。

**滑铲表现待修复**：当前动画是固定低姿态，用户已指出动作不像滑铲且截图中没有位移；截图 HUD 为速度 0、Walking、Slide 意图开启和蹲姿。已有速度门槛使低速 Ctrl 进入蹲姿，达到速度后才进入 Custom Slide。数值与网络检查不能代替动作表现验收。本次范围清理不修订该动作；“滑铲改翻滚”尚未确定，也未实施。

## 打开与操作

1. 使用 UE 5.8 打开本工程，打开 `/Game/SlayTheSpireDemo/NetMovement/Maps/L_NetMovementLab`。
2. 播放高级设置选择 **2 个玩家**、**单进程运行**、**新编辑器窗口**。`Play As Client` 创建专用服务器与两个客户端；`Play As Listen Server` 创建主机玩家与一个客户端。
3. 点击玩家窗口获取输入。WASD 移动，鼠标转向，Space 跳跃；按住 Shift 冲刺，达到 500 cm/s 后按住 Ctrl 滑铲，松开退出。低速 Ctrl 仍为蹲姿；低顶内松开后等空间允许再起身。
4. 中央直道用于观察移动；侧面有坡道、平台、台阶、低顶与墙体。Shift+F1 释放鼠标，Esc 结束 PIE。

HUD 只显示移动信息。速度单位为 cm/s；模式 `1/0` 为 Walking，`3/0` 为 Falling，`6/1` 为 Slide。SavedMoves 为拥有者待确认的移动历史。校正距离比较同一移动时间戳的位置；重新开始 PIE 会清零本局统计。

## 实现与边界

| 文件 | 职责 |
| --- | --- |
| [NMCharacter](../Source/SlayTheSpireDemo/NetMovement/NMCharacter.cpp) | 角色、相机与移动输入 |
| [NMCharacterMovementComponent](../Source/SlayTheSpireDemo/NetMovement/NMCharacterMovementComponent.cpp) | Walking 冲刺、Custom Slide、摩擦／减速、碰撞与状态恢复 |
| [SavedMove 与预测数据](../Source/SlayTheSpireDemo/NetMovement/NMCharacterMovementComponent.h) | 压缩输入标志、合并边界、校正后的输入重放 |
| [NMGameMode／HUD](../Source/SlayTheSpireDemo/NetMovement/NMGameMode.cpp) | 专属出生配置与本地调试信息 |

输入意图 → SavedMove `FLAG_Custom_0/1` → CMC 移动包 → 服务端 `UpdateFromCompressedFlags` → 相同移动逻辑。校正后 `PrepMoveFor` 恢复历史输入；不以动画回调驱动移动模式。额外 NetworkMoveData 仅在出现原生数据不能重建的模拟输入时引入。

冲刺上限为 750 cm/s，正常行走为 420 cm/s；滑铲使用自定义贴地模式，复用原生扫掠、坡面、台阶及离地处理。退出自定义模式时保留真实 Falling，低顶内不能强制站起。动画与 HUD 读取移动状态。

## 自动复现

构建按根 `AGENTS.md` 的工程生成与 Editor 构建命令执行。任务编辑器可加载 Python 邮箱，由原生 UE MCP 控制 PIE：

```powershell
& 'E:\Unreal engine\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe' `
  'E:\UE_DEMO\SlayTheSpireDemo\SlayTheSpireDemo.uproject' `
  /Game/SlayTheSpireDemo/NetMovement/Maps/L_NetMovementLab `
  '-ExecutePythonScript=E:\UE_DEMO\SlayTheSpireDemo\tools\net_movement_editor.py' -NoLiveCoding

py -X utf8 tools/run_net_movement_matrix.py --topology both --profiles 200:3
```

回归脚本从正常出生点注入 Enhanced Input，依次执行冲刺、滑铲、松键、再次冲刺和停止；全程不改写角色位置。报告标记 `scope: movement-only`，保存实际 RTT、位置、速度、校正与状态收敛结果。每端出包延迟为目标 RTT/2、出包丢包率为配置值，结束后恢复临时设置。

默认网络矩阵仍支持 0／100／200 ms、200 ms + 3% 丢包及 500 ms + 10% 丢包。基础组检查移动阶段最大校正小于 10 cm；边界组只检查最终恢复。`--trace` 可采集 Dedicated 200:3 的 CPU／网络 trace。已有 `NMTraceReportCommandlet` 保留为 Editor-only 分析工具，使用 `-run=NMTraceReport -InputTrace=完整路径 -Output=输出路径`。原始历史 trace 包含已撤回的战斗流程，不作为当前版本的性能测量。

## 本次范围收回验收

- 按规定生成工程并构建，运行 `SlayTheSpireDemo.NetMovement` 三项移动 Automation。
- 原生 UE 核对攻击素材引用并删除；重载移动 AnimBP／地图，检查角色组件及输入映射已无攻击。
- Dedicated 与 Listen 各执行一次目标 RTT 200 ms／每端 3% 丢包的移动回归；观察当前 HUD 已去除攻击、血量和鼠标攻击提示。
- 已知固定姿态问题保持待修复，不以本次清理验收签收滑铲手感。

**范围清理已完成，滑铲动作表现仍待修复。**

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
