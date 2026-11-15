# 多人移动与近战实验场

## 授权与范围

2026-11-15 用户授权修订方案并完成 P0–P3。基线为 `53ae6d3`；原有卡牌、剑士和 CatB 工作区修改不属于本任务。

在现有 UE 5.8 Runtime 模块新增独立 `NetMovement/`，资源归入 `/Game/SlayTheSpireDemo/NetMovement/`，入口为 `Maps/L_NetMovementLab`，由地图覆盖专属 GameMode。保持现有默认入口。角色、移动、战斗均属于独立实时联机领域，不使用卡牌 BattleActionQueue。

首版交付第三人称双人训练场、加速跑、滑铲、一次 Root Motion 近战、受击中断、网络调试和可复现验证。攻击采用服务端确认后执行；攻击预测、GAS、连招和完整动作游戏不在首版范围。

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
| P3 | 网络回归、调试数据、Insights、录像和使用说明 | 下列网络条件及实际 RTT；校正统计；可回放证据和问题归因 | 待实施 |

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
