# 多人移动与近战实验场

## 授权与范围

2026-11-15 用户授权修订方案并完成 P0–P3。基线为 `53ae6d3`；原有卡牌、剑士和 CatB 工作区修改不属于本任务。

在现有 UE 5.8 Runtime 模块新增独立 `NetMovement/`，资源归入 `/Game/SlayTheSpireDemo/NetMovement/`，入口为 `Maps/L_NetMovementLab`，由地图覆盖专属 GameMode。保持现有默认入口。角色、移动、战斗均属于独立实时联机领域，不使用卡牌 BattleActionQueue。

首版交付第三人称双人训练场、加速跑、滑铲、一次 Root Motion 近战、受击中断、网络调试和可复现验证。攻击采用服务端确认后执行；攻击预测、GAS、连招和完整动作游戏不在首版范围。

## 打开与操作

1. 使用 UE 5.8 打开本工程，打开 `/Game/SlayTheSpireDemo/NetMovement/Maps/L_NetMovementLab`。
2. 在播放高级设置中选择 **2 个玩家**、**单进程运行**、**新编辑器窗口**。`Play As Client` 创建专用服务器与两个客户端；`Play As Listen Server` 创建主机玩家与一个客户端。
3. 点击玩家窗口获取输入。WASD 移动，鼠标转向，Space 跳跃，按住 Shift 冲刺；达到速度后按住 Ctrl 滑铲，松开退出。低速按住 Ctrl 为蹲姿，低顶内松开也会等离开遮挡后起身。
4. 靠近并朝向另一角色，左键发动蓄力突进，右键取消。命中会扣除目标生命值、打断攻击并使其离地；可在目标玩家窗口查看生命值和受击次数。攻击等服务端确认后起手，延迟会影响起手时刻。
5. 用中央直道观察预测，用侧面的坡道／平台、台阶、低顶通道和墙体检查边界。Shift+F1 释放鼠标，Esc 结束 PIE。

速度单位为 cm/s；HUD 模式 `1/0` 为 Walking，`3/0` 为 Falling，`6/1` 为 Slide。SavedMoves 为拥有者待确认的移动历史；校正距离比较同一移动时间戳的位置，不是网络平滑时网格到胶囊的距离。重新开始 PIE 会清零本局统计。

## 代码入口

| 文件 | 关键职责 |
| --- | --- |
| [NMCharacter](../Source/SlayTheSpireDemo/NetMovement/NMCharacter.cpp) | 角色组件、相机、Enhanced Input；攻击时拒绝跳跃 |
| [NMCharacterMovementComponent](../Source/SlayTheSpireDemo/NetMovement/NMCharacterMovementComponent.cpp) | Walking 冲刺、Custom Slide、碰撞与地面处理、校正埋点 |
| [SavedMove 与客户端预测数据](../Source/SlayTheSpireDemo/NetMovement/NMCharacterMovementComponent.h) | 自定义移动历史、压缩标志、合并边界和重放 |
| [NMCombatComponent](../Source/SlayTheSpireDemo/NetMovement/NMCombatComponent.cpp) | 服务端攻击验证、复制动作状态、Montage、手部命中去重与中断 |
| [NMGameMode／HUD](../Source/SlayTheSpireDemo/NetMovement/NMGameMode.cpp) | 专属出生配置与本地调试数据 |

移动数据流为：输入意图 → SavedMove 的 `FLAG_Custom_0/1` → CMC 移动包 → 服务端 `UpdateFromCompressedFlags` → 同一物理逻辑。发生校正后，`PrepMoveFor` 恢复历史输入，保留服务端给出的移动状态和已确认战斗限制。远端动画从速度、贴地／蹲姿及复制的攻击状态取值。

## 自动复现入口

以下命令在工程根目录运行。构建采用根 `AGENTS.md` 的 UE 5.8 工程生成及 Editor 构建命令。自动取证工具使用本机已有 Python 的 `mcp`／`httpx` 与 ffmpeg；游戏运行本身使用 UE 5.8。

任务编辑器启动时加载 Python 邮箱，再由原生 UE MCP 启停 PIE：

```powershell
& 'E:\Unreal engine\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe' `
  'E:\UE_DEMO\SlayTheSpireDemo\SlayTheSpireDemo.uproject' `
  /Game/SlayTheSpireDemo/NetMovement/Maps/L_NetMovementLab `
  '-ExecutePythonScript=E:\UE_DEMO\SlayTheSpireDemo\tools\net_movement_editor.py' -NoLiveCoding
```

编辑器就绪且没有正在运行的 PIE 时，执行：

```powershell
py -X utf8 tools/run_net_movement_matrix.py --topology both --trace
```

脚本逐个启动独立 PIE 会话，从正常出生开始注入玩家输入，检查结束后恢复播放设置、实体按键和后台节流。`--profiles 200:3` 可只跑目标 RTT 200 ms／每个方向 3% 出包丢包；实际 RTT、校正、帧率和逐帧采样写入 `Saved/NetMovement/p3-*.json`。`--trace` 对 Dedicated 的 200:3 组采集 `cpu,frame,net,bookmark`，路径记在 `p3-trace.json`。

实际动作取证通过 [record_net_movement.py](../tools/record_net_movement.py) 读取指定 PIE 窗口的原生 Slate 渲染画面；`--script` 在首帧之后立即启动验证脚本，避免录制与操作错位。录像保存真实采集时间，不补造动作帧。

Networking Insights 数据导出使用 Editor-only 的 [NMTraceReportCommandlet](../Source/SlayTheSpireDemoTests/Private/NMTraceReportCommandlet.cpp)，直接读取引擎 `INetProfilerProvider` 的包、交付状态与分层事件聚合，不进入 Runtime 模块。指定已完成的 trace 后运行：

```powershell
& 'E:\Unreal engine\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe' `
  'E:\UE_DEMO\SlayTheSpireDemo\SlayTheSpireDemo.uproject' `
  -run=NMTraceReport '-InputTrace=完整的.utrace路径' '-Output=输出.json路径' -unattended -nullrhi
```

CPU 统计由 UnrealInsights.exe 的 `TimingInsights.ExportTimerStatistics` 导出。先从网络报告的 `first_packet_seconds`／`last_packet_seconds` 取得本次连接的时间范围，再指定 `-startTime`／`-endTime`，排除 Trace.File 带入的历史内存缓存。本次归档的导出命令为：

```powershell
$nmTracePath = '完整的.utrace路径'
$nmInsightsArgs = @(
  ('-OpenTraceFile="' + $nmTracePath + '"'), '-AutoQuit', '-NoUI',
  '-ExecOnAnalysisCompleteCmd="TimingInsights.ExportTimerStatistics E:/UE_DEMO/SlayTheSpireDemo/Saved/NetMovement/p3-cpu-bounded.csv -startTime=265.029151 -endTime=291.0990917"')
Start-Process -FilePath 'E:\Unreal engine\UE_5.8\Engine\Binaries\Win64\UnrealInsights.exe' `
  -ArgumentList $nmInsightsArgs -WindowStyle Hidden -Wait
```

重新录制后应使用新报告的时间范围。CSV 时间单位为秒。原始 `.utrace` 也可直接在 Unreal Insights 中打开，选择 Timing Insights 或 Networking Insights 查看。事件的 Inclusive Bits 含子事件，不能跨层相加作为总包大小；总网络流量以 Packet Bytes 为准。模拟丢包配置、已确认丢包和仍未知的交付状态分别记录。

## 修订后的技术契约

- 输入：WASD 移动、鼠标转向、Space 跳跃、按住 Shift 冲刺、Ctrl 滑铲、左键攻击、右键取消自身攻击。
- 冲刺沿用 Walking，由可预测的输入意图调整速度；滑铲使用 Custom Movement Mode，处理摩擦、坡面、碰撞、低顶和离地。
- `UNMCharacterMovementComponent` 拥有移动模式。输入意图与战斗状态分别保存，不合并成万能状态枚举。
- `FSavedMove_NM` 保存移动输入并支持校正后重放；自定义压缩标志传递冲刺／滑铲意图，跨意图变化不合并。仅存在无法从已有移动数据重建的模拟参数时，才扩展 NetworkMoveData 和 New／Pending／Old Container。
- 攻击序号、攻击请求和去重命中集合属于 `UNMCombatComponent`。服务端验证请求、执行命中和中断，复制可恢复的动作状态；动画启动不能只依赖一次临时广播。
- Root Motion 使用 Montages Only；攻击起止与输入限制仍须与 CMC 的实际模拟一致。首版接受服务端确认带来的启动延迟，记录实际表现，不声称实现攻击预测回滚。
- 攻击前退出滑铲；正常结束、取消、受击中断都解除动作限制，保留真实 Falling，地面时按最新输入恢复 Walking／Sprint。低顶下保持蹲姿直到可以站起。
- GameMode 管理服务端出生与规则；本地 HUD 读取当前客户端状态。首版复用标准 GameState 的服务端时间，不为本地调试新增共享 GameState 子类。
- 专用服务器上按实际需求推进骨骼姿态和根运动。P0 先验证根位移、手部 Socket 更新及碰撞查询；P2 再验证正式攻击同步和命中。
- 使用已安装 Epic 模板资源的独立副本。缺少动作时先核实素材和实际根轨迹，不用虚构的动画或工具成功返回作为验收依据。

## 批次与门槛

| 批次 | 交付 | 必须取得的证据 | 状态 |
| --- | --- | --- | --- |
| P0 | 专属角色／地图／输入／AnimBP／HUD，素材核查 | Listen Server + Client，Dedicated Server + 两客户端；根运动及骨骼更新探针；地图保存重载 | COMPLETE／VALIDATED |
| P1 | 冲刺、滑铲、SavedMove、状态恢复 | 聚焦 Automation；平地、坡面、墙、低顶、落差；实际网络预测及校正后恢复 | COMPLETE／VALIDATED |
| P2 | 服务端权威 Root Motion 攻击、命中、取消和中断 | 两种拓扑下动作与位移同步；攻击输入约束；一次攻击一次命中；结束／取消／受击／落地恢复 | COMPLETE／VALIDATED |
| P3 | 网络回归、调试数据、Insights、录像和使用说明 | 下列网络条件及实际 RTT；校正统计；可回放证据和问题归因 | COMPLETE／VALIDATED |

每批执行项目要求的工程生成、Editor 构建和必要聚焦测试，取得实际地图证据后更新本文并单独本地提交。有效证据复用，不 push。

## 验证设计

基础网络条件：无附加延迟、目标 RTT 100 ms、200 ms、200 ms + 3% 丢包。另做 500 ms + 10% 丢包边界检查，要求最终恢复、无永久状态残留；边界条件不按低延迟手感验收。记录模拟施加方向、实际 RTT、帧率和测试版本。

调试面板显示角色网络身份、速度、加速度、MovementMode／CustomMovementMode、冲刺／滑铲意图、客户端待确认 SavedMove 数、校正次数／距离、Root Motion 和攻击序号。仅本地拥有者展示其预测历史。校正埋点与网格平滑分开；距离测量必须对应同一移动时间戳，不能将正常历史回退距离误计为预测误差。

固定操作：前进→冲刺→滑铲→松键→攻击→取消，另覆盖坡面、撞墙、低顶、离地和被另一玩家攻击。检查真实客户端输入、服务端结果和远端表现；自动化测试不能替代三端可见结果。

Unreal Insights 检查移动计算耗时；Networking Insights 检查移动 RPC／属性的数据量和收发。网络模拟配置、实际 RTT 与客户端校正统计共同记录，不把采集 trace 等同于完成分析。

PIE 优先通过现有 UE MCP 控制、注入输入并取证。仅工具无法完成的具体门槛按 `ValidationExecutionPolicy.md` 提交中文 `USER ACTION REQUIRED`；未验证项不得记为完成。

## 实施证据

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

功能展示另见 P2 的双人命中／中断录像。输入映射、播放配置、后台节流已恢复，任务编辑器已退出。P0–P3 交付门槛完成，验证范围为 UE 5.8 Editor／PIE；尚未执行打包版本验收。
