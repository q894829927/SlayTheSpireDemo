# Checkpoint — Wave 1C-C1 Warcry closure

## 当前继续点：G9 与已封板 C1 收口均已合入本地主分支

2026-10-10，原 G9 合并前／合并后代码 HEAD 均为 `3a6c894`；本地 main 已从
`15920e7` 快进，无冲突，未 push。C1 分支
`codex/wave1c-c1-warcry-closure`，起点 `3a6c894`。已核对当前 Effect 和显式
Selection 边界，旧 Outer 查找已被后续重构取代；补足升级后实际选择数量
的执行测试，再规定生成／构建和聚焦 C1 Automation、独立 Base／Upgraded
Native PIE。范围和当前中文清单见 `CardExpansionWave1CC1Closure.md`。

约定提交 `dbe6f9d`，最终测试提交／本次 PIE 验证 HEAD `a2c314a`，证据提交
`3091762`，本封板批次为其文档后继；运行时代码仍 `50b7e24`。
用户已保存并关闭 69844；升级真实执行／canonical
顺序新用例已完成。规定生成／Editor 构建 9.83／419.70 秒成功，一次
聚焦 C1 8 项＋共享边界 2 项，10/10 成功，无警告／失败／未运行；日志
和报告见 C1 收口文档。验证时 `dbe6f9d` 加该唯一测试修改，运行时未改。
在 `a2c314a` 完成生产 Native Base／Upgraded PIE，B／D1／D2 默认 true。
正常 HUD 与现有真实 Upgrade／Draw Action 证明抽牌后选择、明确确认、
置顶、自身消耗和准确抽回：Base 9、Upgraded 1；升级后正常防御也完成，
Idle／解锁、能量 3、弃牌 2、消耗 1，无残留 job。临时工具两次路由／
观测错误如实保留在日志，不是运行时代码修复；实际按钮时间线成功。
自有编辑器 57232 正常关闭。2026-10-10 用户审核证据结果后明确回复
“C1 验收通过，封板”，关闭原 Warcry 计划第 15 节最终回执门槛。
C1 COMPLETE／VALIDATED／SEALED，无剩余 C1 待办。本批只补文档封板，
未重复构建／Automation／PIE；G9 仍 SEALED，无新 G9 验收。
随后用户要求合并到主分支，本地 main 已由 `3a6c894` 快进至 C1 封板
`b9e1b5e`，四个收口提交完整保留，无冲突。本检查点批次是合并后的文档
回执，当前工作分支 main；Source／Content／Config／Plugins 与封板分支
完全一致，复用上述有效验证，未新增构建／Automation／PIE，未 push。
下一步由用户指定新目标，无阻塞；不自动进入 Wave 1D 或其他独立范围。
外部 HUD SHA256 保持，
唯一无关资产变更保留并排除提交；Saved／生成文件不提交，每批独立本地
commit，不 push，不展开其他卡牌或多敌人。以下为执行历史。

## 当前继续点：G9 A–F 完成并封板

2026-10-10，封板 HEAD `b0fc8c8`，本检查点交付为其文档后继；F 审查起点
`b7570aa`，运行时代码 `50b7e24`。本次只补交付编号，不重跑有效证据。
F 批次核对证据并统一设计、
英文／中文架构、项目阶段及 Validation，没有新代码／资产或 UE 运行。
A–E 各阶段有效构建、受影响自动化、代理 PIE 与用户人工反馈已闭合；
同名旧 G9A 报告排除，早期失败与后续同名成功匹配，重叠报告不相加。
最新运行时验证仍为 E 的 90 项及最后单项修正，范围／限制见
`SelectionPresentationG9FSeal.md`。

G9 COMPLETE／VALIDATED／SEALED，F COMPLETE／VALIDATED，Native B／
D1／D2 默认 true，关闭及 Blocking 回退保留，无剩余 G9 人工待办。
下一步由用户选择新的开发目标；不自动开展独立卡牌、角色动画、Legacy
或其他阶段。无阻塞。E 的自有编辑器已关闭，F 不重新启动。
外部 Native HUD SHA256 保持，唯一无关资产变更保留并排除提交；Saved、
生成文件不提交，不 push。以下为执行历史，旧“未封板”不表示当前状态。

## 当前继续点：E 实施和验收完成，下一阶段 F 尚未开始

2026-10-10，当前代码 HEAD `50b7e24`（E 实现及验收），本检查点交付为
其文档后继。验证时 `e82595b` 加最终工作区全部收进 `50b7e24`；本次只补
提交编号，不修改运行时或重跑有效证据。同步输入退役、模型／Controller
替换与重入隔离、精确 Blocking 完成及 IncomingHandAttachment 唯一持有
已完成。规定构建通过，受影响自动化 90 项零失败；最终空所有者检查
仅补跑 1 项成功。首轮未受影响 HandInteraction／G5 等成功日志复用，
范围和初次失败／GC 夹具修正见 `SelectionPresentationG9EExecution.md`。

生产 Native PIE 关闭 D2、Skip、DamageNumber 共存、Blocking 抽牌／战吼
强制选择与恢复已观察通过，E 无剩余人工门槛；旧 D2 缩放通过复用。
E COMPLETE／VALIDATED，B／D1／D2 默认 true，F 未开始，G9 NOT SEALED。
下一步在用户开始 F 后汇总最终证据与封板文档；不自动开始 F 或重跑
已通过验收。PIE 已停止，自有编辑器 21352 已关闭，无资产保存。
外部 Native HUD SHA256 保持，仅该无关资产工作区改动保留并排除提交；
不 push，不提交 Saved／生成文件。以下为历史状态。

## 当前继续点：E 契约就绪，开始输入／替换与重复状态收敛

2026-10-09，起点 `3922055`，代码 `a6bc659`。D2 全部验收／默认开启已交付；
用户要求下一步，即 G9-E。输入退役表面通知、ViewModel 旧播放／Controller
解绑、重复活动视觉／draw 镜像清理及集成矩阵见 `SelectionPresentationG9EExecution.md`。
本契约批次仅文档，无新 UE 运行；Native HUD 外部资产原 SHA256 保持且
排除提交。下一步实施、规定生成／构建、聚焦自动化及必要 Native PIE 后
独立本地提交。PID 32476 是上批自有空闲编辑器，先核实再管理。不 push，
不进入 F，不封板。以下为历史状态。

## 当前继续点：D2 完成并默认开启，下一阶段 G9-E

2026-10-09，当前代码 HEAD `a6bc659`（默认开启），本检查点文档交付为其
后继；人工收口 `a40335f`，D2 实现 `ab07abb`。默认批次在
`a40335f` 加最终两处 C++／测试修改的工作区验证：Native D2=true；共享
C／D1 夹具显式关闭 D2，D2 案例自行开启，原断言保留，均收进 `a6bc659`。
本次仅补交付编号，不能用文档后继提交要求重跑有效证据。

规定生成／构建 8.73／186.53 秒通过；一次聚焦 85 项：84 成功、1 个预期
警告通过、零失败／未运行。生产 MCP 无覆盖读回 C++／Blueprint CDO／HUD
均 B=true／D1=true／D2=true；初始 Idle、未锁定、可结束回合、无反馈。
PIE 已停止，当前自有编辑器 PID 32476 空闲保留，无资产保存。完整路径／
结果见 `SelectionPresentationG9D2Execution.md` 的默认批次，不累加旧报告。

全部 D2 人工门槛已关闭，窗口缩放为 USER_REPORTED_PASS，D2 COMPLETE／
VALIDATED／NATIVE DEFAULT ENABLED。下一开发阶段 G9-E：集成与清理，
尚未开始；G9-F 未开始，G9 整体未封板。本轮不自动进入 E，不重开
B／C／D1 或 D2 既有视觉验收。外部 Native HUD 原 SHA256 保持且排除
提交；不 push。以下为历史状态。

## 当前继续点：D2 全部验收通过，独立启用 Native 默认

2026-10-09，交付 HEAD `557fceb`，代码 `ab07abb`。用户回复“验证通过”，
关闭唯一剩余的运动中缩放窗口门槛，记为 USER_REPORTED_PASS。D2 COMPLETE／
VALIDATED。既有构建、97 个不同自动化案例有效通过证据和其他生产 PIE
继续有效，本收口批次仅文档，无新 UE 执行。

下一独立批次把 Native D2 默认设为 true，明确 Blocking 专用测试的关闭
策略，按规定生成／构建、聚焦自动化，读取生产 C++／Blueprint CDO／实际
HUD 的默认配置再提交。不重跑已通过视觉，不进入 E／F，不宣称 G9 封板。
当前编辑器进程为用户重新启动的 PID 75732，不能按旧 PID 80756 管理。
外部 Native HUD 资产原 SHA256 保持，仍排除提交，不 push。以下为历史状态。

## 当前继续点：D2 实施与自动化通过，唯一运动中缩放视觉待办

2026-10-09，当前代码 HEAD `ab07abb`，本检查点交付文档为其后继，不再改
运行时代码。起点 `04d835b`，本批验证时 HEAD `931eb30` 加最终 Native C++／测试
工作区，全部收进 `ab07abb`；提交后仅补文档编号，不重跑有效证据。D2 准入、当前 Envelope 纯预检、
Controller／Base 正式事务、独立去向收据、Native pending 去向连续尾部、
容量及生命周期清理已实现。D2 默认 false，B／D1 默认 true。

四次规定生成／构建均通过。初轮 83 项、夹具修正／补跑 30 项、最后仅
受影响 2 项；97 个不同案例有效通过（4 个既有预期警告），不累加报告。
范围／失败原因／日志见 `SelectionPresentationG9D2Execution.md`。生产 PIE
已通过普通入场、后续确认 FIFO／多 job、一次 EndTurn、战吼 Blocking 与
强制选择、关闭后必要去向提交、同实例下一回合再出及 Skip 清理观察。

唯一未完成项：USER ACTION REQUIRED，D2 牌仍在入场或尾部衔接运动时
实际调整窗口，检查定位／连续运动／无裁切、残留，之后悬停和再出牌。
当前自有编辑器 PID 80756、生产浮动 PIE `GameInstance_1` 保留；实际 HUD
D2=true、Idle、未锁定、可结束回合、能量 2，有剑柄打击／防御／坚毅／
怒火可供验收。临时观察器已自行退出。默认关闭仍由 C++／Blueprint CDO
读回确认；没有保存资产。

下一步先获得这一个人工反馈，随后以独立批次启用 Native D2 默认、规定
验证及生产读回再提交。不要重复已通过门槛，不进入 E／F，不宣称 D2
COMPLETE 或 G9 SEALED。不 push；外部 Native HUD 资产原 SHA256 保持并
排除提交。C／D1／B 原验收已关闭，不重开。
以下为历史状态。

## 当前继续点：D1 完成、默认启用；下一开发阶段 D2

2026-10-09，人工收口提交 `1cc58de`，原代码实现 `96de67b`，已核实独立启用
实现 HEAD `98d917a`（`feat(g9-d1): enable validated native destination tails by default`）。
本次后续提交仅记录交付编号，不改变已验证代码。只改 Native 默认 true 和旧 Blocking 回退
用例的显式关闭策略，原断言保留。全部人工门槛已通过，不重复要求。

规定生成／构建通过（8.43／201.97 秒）；首轮 65 项仅旧 Blocking 默认依赖
用例失败。修正后再规定生成／构建（3.83／6.96 秒），只重跑该项 1/1 成功。
其余 64 项有效，65 个不同案例有通过证据，含 1 个 R8 预期警告案例；
不相加、不重复未受影响门槛。精确范围／报告见 D1 执行文档。

新编辑器生产 Native MCP 启动读回 C++ CDO、Blueprint CDO、实际 HUD 均
B=true／D1=true，无临时覆盖；Idle、未锁定、可结束回合、反馈空。
PIE 已停止、查询 false、编辑器关闭，无资产保存；外部 Native HUD 原
SHA256 保持并排除提交，不 push。D1 COMPLETE／VALIDATED／默认启用，
CardPlayed 入场仍 Blocking。D2／E／F 未实施，G9 整体 NOT SEALED。

下一开发阶段为 D2：完整预检后解耦 CardPlayed，支持去向先提交及连续尾部；
本轮不实施。后续按锁定设计与独立批次继续。以下为历史状态。

## 当前继续点：D1 全部人工验收通过，开始独立默认启用批次

2026-10-09，收口前 HEAD `2fd0992`，代码实现 `96de67b`。用户针对唯一剩余
的尾部运动中缩放窗口清单回复“验收通过”，记为 USER_REPORTED_PASS，
全部 D1 人工待办关闭，不重复要求。此次仅文档，无新 UE 运行，既有
构建／自动化／生产 Native PIE 证据复用。原未命中的工具缩放仍为历史，
不冒充代理执行通过。反馈关联最近交付，未虚构用户未提供的配置或影像。

下一步：停止并关闭此前自身启动的 PIE／编辑器（先核实实际会话），
独立启用 Native D1 默认，规定生成／Editor 构建、最小受影响 Automation，
核实生产 Native C++／Blueprint 默认及新 HUD 实例实际 true，再记录证据和
本地提交。外部 Native HUD 资产原 SHA256 保持并排除提交，不 push。
D2／E／F 尚未开始，G9 整体未封板。以下为历史状态。

## 当前继续点：D1 其余 PIE 通过，仅待尾部运动中缩放窗口

2026-10-09，执行 HEAD `b9dec42`，代码实现 `96de67b`。用户解锁后继续，
生产 Native、RuinedCitadel、D3D12／SM6、B=true、D1 临时 true。
实际重叠、尾部期间一次结束回合、同 RuntimeId 第二回合再出牌、战吼选择／
消耗、关闭／Blocking 回退／Skip／后续正常出牌已观察通过，详见
`SelectionPresentationG9D1Execution.md`。此次无 C++ 变化，不重跑有效
构建／自动化；保存 JSON／PNG／SHA256 manifest 在 `Saved/G9D1VisualEvidence/`。
排除误截黑色编辑器的 `OverlapLater.png`。

唯一剩余：卡牌尾部仍运动时缩放窗口，确认无裁切、突跳、幽灵且后续可交互。
工具缩放晚于尾部结束，未证明本门槛；只证明缩放后布局与实际出牌正常。
已发中文人工请求，不能恢复“四项全部未验”或重复要求其余已通过门槛。

编辑器 PID `55900`、GameInstance_2 PIE 保留给用户，HUD 路径
`/Engine/Transient.UnrealEdEngine_0:GameInstance_2.WBP_BattleHUD_Native_C_0`。
观察回调已结束，最后 Idle、未锁定、反馈空、能量 3、弃牌 1、消耗 1，
私有 host 已清理。恢复时先核实实际会话，用户可能继续操作。没有资产保存，
外部 Native HUD 原 SHA256 保持并排除提交，不 push。

D1 为 IMPLEMENTED／AUTOMATED GATES PASS／PARTIAL PIE／默认关闭；D2／E／F
未开始，G9 未封板。最后人工门槛通过后才独立默认启用批次，规定生成／
Editor 构建、受影响验证和生产默认读回，然后本地提交。以下为历史状态。

## 当前继续点：G9-D1 实施及自动化通过，等待解锁后的 Native PIE

2026-10-09，契约 HEAD `a211cd2`；已核实实现 HEAD `96de67b`，提交标题
`feat(g9-d1): detach committed card destination tails`。本次后续提交仅补齐
交付编号，不改变已验证代码。Controller 原子候选提交／准确已提交收据／发布重入复核、
Base 准备与激活保护、Native 无 Blocking timer 的尾部、独立默认关闭开关
及全局清理已实施。入场仍 Blocking，B=true 保持，D2／E／F 未开始。

规定生成／构建通过，首轮 91 项（87 成功、4 预期警告）、最后受影响
10 项（全部成功）均零失败，重叠范围不相加。准确日志／报告／用例在
`SelectionPresentationG9D1Execution.md`，不得重跑未受影响门槛。

生产 MCP PIE 启动读回 B=true、D1=false；computer-use 截图确认 Windows
锁屏，停止窗口输入。未实际出牌或取得尾部视觉证据，已发解锁提示。
本次 PIE 停止、编辑器关闭，无资产保存。下一步解锁后明确启用 D1，按
专用文档四项中文清单验证重叠、尾部期间结束回合、选择去向及清理／回退。
全部门槛通过后才以独立提交启用默认并核实生产启动；当前不得标 COMPLETE
或进入 D2。外部 Native HUD 原 SHA256 保持，只有该保留资产排除提交；
不 push。以下为历史状态。

## 当前继续点：G9-D1 契约就绪，开始去向事务与私有尾部

2026-10-09，起点 HEAD `04124e2`。用户明确要求开始 D1；C 的人工门槛
全部关闭，既有通过证据有效。执行契约保存在 `SelectionPresentationG9D1Execution.md`，
本批仅文档，无新构建／测试／PIE。下一步实现 Controller 候选 reducer／
发布重入复核、Base 受限准备／激活／清理及 Native 独立尾部，保留入场
Blocking。D1 独立开关验收前默认 false，B 默认 true 不变。按批次验证、
记录实际证据并本地提交，不 push。外部 Native HUD 资产保持原 SHA256
且排除提交；D2／E／F 未开始，G9 未封板。以下为历史状态。

## 当前继续点：G9-C 验收完成，下一阶段 D1

2026-10-09，收口前 HEAD `dc88bd6`，代码实现 `5f1d4aa`／`c69b0ac`。
用户针对唯一剩余的运动帧内视口检查明确回复“验证通过”，记为
USER_REPORTED_PASS。G9-C COMPLETE／VALIDATED，所有 C 人工待办已关闭。
用户未补单独执行 HEAD、配置或影像；记录关联最近交付，不虚构新运行。

本次仅文档收口，既有规定构建、86 个不同案例的有效证据、最后受影响
59 项回归及生产 Native PIE 继续有效；未重跑 UE。Binding 构建为 7.01 秒，
最后回归 58 成功／1 预期警告／零失败，不能与早轮重叠计数相加。
详情见 `SelectionPresentationG9CExecution.md`。外部 Native HUD 资产 SHA256
保持并排除提交，其他工作区改动只有该保留资产；不 push。

下一开发阶段：D1 的 PlayArea→Discard／Exhaust／Removed 尾部演出解耦。
按锁定设计先明确提交／视觉准备事务、回退、关联保留与完成适配，再分批
实施、规定生成／构建、聚焦自动化、中文 PIE 验收及本地提交。
CardPlayed 入场仍 Blocking；D1／D2／E／F 尚未实施，G9 整体 NOT SEALED。
无需重复 C／B 人工验收。本次不修改运行时代码或默认开关。
以下为历史状态。

## 当前继续点：G9-C 已实施，仅待运动帧内视口验收

2026-10-08，当前已验证实现 HEAD 为 `5f1d4aa`，历史语义批次 `c69b0ac`；
第二批为 `refactor(g9-c): own played-card visuals in scoped native jobs`。
本次后续文档提交仅记录此实现 HEAD，不改变已验证代码。独立 host、多实例
强引用 job、独立视觉 generation、
Blocking 完成适配、Selection 宿主隐藏及解绑／替换／Session 即时清理已实施。
保留原卡牌时序与已验收 B 默认 true。

最后规定生成／构建通过（4.31／7.01 秒）。本批首轮 86 项通过（1 预期
警告），最后受影响 59 项通过（1 预期警告），不相加，不宣称最终一次
86/86。生产 Native PIE 已观察 Hosted 主路径、实际来源、抽牌／能力、
战吼跨选择、保留 job 视口变化、精确播放中 Skip 和新牌完成。最终 Idle／
解锁／空反馈，编辑器关闭，无资产保存。

唯一待办：按 `SelectionPresentationG9CExecution.md` 的中文步骤，取得
“卡牌仍移动时调整窗口”无裁切、突跳、幽灵且后续可交互的人工反馈。
工具缩放后画面及交互已正常，但未证明动作落在运动帧内，不能代替此门槛。
C 为 IMPLEMENTED／AUTOMATED GATES PASS／PARTIAL PIE；本项通过前不进入
D1／D2。无需重跑已通过的 B 验收或未受影响构建／自动化。外部 Native HUD
资产 SHA256 保持并排除提交，不 push。详细范围／日志／读回在 C 执行文档。
以下为历史状态。

## 当前继续点：G9-C 首批历史语义完成，继续视觉所有权

2026-10-08，起点 `2c29025`。首批以
`refactor(g9-c): unify card history reduction and play lifecycles` 独立提交，精确
当前 HEAD 用 Git 核实。共享纯 reducer、准确出牌关联、跨 Envelope 强制
选择继续、无正式状态替换的 Group 预检已实施，Blocking 时序保留。
规定生成／构建通过；初轮夹具失败／断言修复后，60 个不同测试有有效
通过证据，详情见 `SelectionPresentationG9CExecution.md`。本批没有 PIE。

下一步继续 C 第二批：独立 DetachedCardVFXHost、GC 安全的多实例 job、
独立视觉 generation／阶段／几何／时间，以及精确 Blocking 完成适配。
不得启用 D1／D2 时序；C 完整视觉门槛尚未运行，G9 未封板。外部 Native
HUD 资产 SHA256 保持并排除提交，不 push。以下为历史状态。

## 当前继续点：G9-B 完成、默认启用；下一阶段 G9-C

2026-10-07，人工收口提交 `a6b4877`，独立启用批次标题
`feat(g9-b): enable validated native buffered input by default`；精确当前 HEAD
用 `git log -1` 核实。Native 默认 true，运行时关闭及 G8-B 回退保留。
规定生成 7.31 秒、Editor 构建 162.50 秒通过；聚焦 45/45 成功，无警告或失败。
UE MCP 生产地图读取 Native C++ 默认／Blueprint 默认／HUD 实例均 true；
初始 Idle、未锁定、可结束回合、反馈为空。PIE 停止、编辑器关闭，无资产保存。
证据与当前状态见 `G9BClosure.md`。外部 Native HUD 资产原 SHA256 保持，
排除提交；不 push。

全部 B 人工门槛已通过，不要重复要求。G9-B COMPLETE／VALIDATED／默认启用，
G9 整体 NOT SEALED。下一步为锁定设计的 G9-C：统一 card reducer、出牌
生命周期 token 和多实例视觉所有权，保留 Blocking 时序。C–F 尚未实施，
后续实现继续分批构建／测试／文档／本地提交。以下为历史执行状态。

## 当前继续点：G9-B 全部人工验收通过，准备默认启用

2026-10-07，本批文档起点 HEAD `d2db956`，实现为 `e62cdbd`。用户明确
确认剩余三组组合验收均完成，G9-B 人工门槛全部关闭，不要重复要求验收。
当前状态以 `G9BClosure.md` 为准；既有自动化证据有效，本文档批次没有
运行 UE。先提交本收口记录，再开始独立 Native 默认启用批次，按规定
生成／构建、聚焦自动化及生产 HUD 启动读回后提交。C–F 未实施、G9 未封板。
外部 Native HUD 资产保持原 SHA256 并排除提交，不 push。以下为历史状态。

## 当前继续点：拖放人工验收通过

2026-10-07，核实实现 HEAD 为 `e62cdbd`，分支
`codex/g9-buffered-input-detached-cards`。用户在该批交付后确认“人工验收通过”，
`NativeCardDragRelease.md` 中文 A–E 项及本批原剩余拖放门槛记为
USER_REPORTED_PASS。本次为独立文档提交，精确当前 HEAD 用 `git log -1`
核实；不改 C++ 或资产，不重新构建／测试／PIE，复用最终构建和 55 项证据。

下一步：原 G9 的队尾结束、防重复结束和含旧结束意图的强制选择清空完整
时间线仍按 `NativeInputHoverAndEndTurnRevision.md` 单独验收；不要重复请求
本批拖放 A–E。当前不启用默认、不进入 C–F、不封板。预存 Native HUD
资产改动继续保留并排除本次提交，不 push。以下为历史执行状态。

## 当前继续点：持牌拖动与区域释放

基线 `7c73884`，继续当前分支，随独立本地提交
`feat(native-ui): play dragged pointer cards on release outside hand` 保存；
精确 HEAD 用 `git log -1 --format='%h %s'` 核实。

完成：HUD 的精确指针手势接管拖动／释放，技能／能力区外释放走正常确认
或忙碌 FIFO，区内释放继续跟随；短点击只选牌。按用户澄清单体攻击不
拖动，仍抬升和瞄准。释放先清空手势防重入，取消／替换／强制选择清理，
并正确退役捕获；无 Tick 请求、Gameplay／历史／Blocking 改动或新依赖。

真实鼠标复测发现叶按钮捕获、移动重捕获自清理和首帧空白命中缺口。最终
正式指针卡牌转发原生按下／回执，HUD 正常选牌一次并立即捕获，移动不
重捕获；两路正式请求统一解绑，通知重入复核原表面。攻击／强制选牌保留
普通 OnPressed。最终规定生成／Editor 构建通过，6.42 秒，一次聚焦 55 项为
54 成功、1 预期 R8 警告、0 失败／未运行。准确报告、失败修复和新增 5 项
测试范围见 `NativeCardDragRelease.md`。

最终 Native PIE（实例 G9=true）：战吼区外释放自动出牌并正常完成强制
选择；燃烧区内保留／右键归位、区外自动出牌通过，能量 5→4、力量=2；
打击按住移到敌人松开仍只瞄准，正常点击敌人才出牌。最终 revision=8、
Idle／解锁、反馈为空。PIE 停止、编辑器关闭、无资产保存。

下一步：按专用文档中文清单补区内释放后的新左键、短点击／静止按住、
播放期间 B／C 拖放、强制选择清掉正在按住的手势、按住右键取消和视口变化
及连续轨迹。未完成门槛为 USER ACTION REQUIRED；默认关闭、不进 C–F、
不封板。外部 Native HUD 资产原 SHA256 保持并排除提交，不 push。
以下为历史执行状态。

## 当前继续点：点击与长按统一选牌

基线 `9c78655`，继续当前分支。本检查点随独立本地提交
`feat(native-ui): select cards on press for click and hold` 保存；精确 HEAD
用 `git log -1 --format='%h %s'` 核实。

完成：卡牌仅绑定 UButton OnPressed 到既有 RuntimeId 选牌请求，短按与长按
走同一入口，释放不重复选择或确认；销毁移除同一绑定，保留反射函数名称。
HUD 普通选牌、指针跟随、强制选择与 G9 仲裁保持各自原职责，没有新计时器。
规定生成／Editor 构建通过，17.97 秒；一次聚焦 50 项为 49 成功、1 预期
R8 警告、0 失败／未运行，覆盖新的事件边界／生命周期以及受影响回归。

Native 短按和按住移动／松开窄场景实际通过：打击保持瞄准不自动攻击；
燃烧保持持牌、右键归位、新点击才出牌，能量 5→4、力量=2、手牌 5→4，
恢复 Idle／解锁且反馈为空。实例 G9=true，工具拖动没有测量一秒以上的
静止长按；完整长按时长和忙碌／强制选择轨迹待人工复验。PIE 停止、
编辑器关闭，无观察器或资产保存。完整证据和限制见专用文档。

下一步：按 `NativeCardPressSelection.md` 中文 A／B／C 清单取得剩余复验；
原 G9 播放期间完整队列、队尾及强制选择时间线继续待反馈，默认仍 false，
不进 C–F、不封板。外部 Native HUD 资产 SHA256 保持原状，排除提交，
不 push。以下为历史记录。

## 当前继续点：第二回合连续出牌修复

基线 `6b0ab9c`，继续当前分支。本检查点随独立本地提交
`fix(g9-b): retire completed end-turn input fences` 保存；用
`git log -1 --format='%h %s'` 核实精确最新 HEAD。

完成：旧结束凭据在同 Battle 的不同 PlayerTurnSerial 达到精确正常 Ready
显示边界时退役一次，后续出牌忙碌不能恢复旧阻断。保留相同回合／旧演出
窗口防重、当前队尾规则和强制选择清空，没有 Tick 消费或 Gameplay 改动。

新回归在旧实现上单项复现失败；修复后规定工程生成／Editor 构建通过，
54.56 秒。一次聚焦 54 项为 53 成功、1 预期 R8 警告、0 失败／未运行。
覆盖有历史和无历史模式的第二、第三回合连续 A／B／C 与队尾结束一次。
准确范围、日志和第二／第三回合中文清单在 `G9NextTurnInputFenceFix.md`。

生产 Native 第二回合连续多次出牌及第三回合继续两张攻击实际通过，VM
均恢复 Idle／解锁且反馈为空。实例 G9=true，普通连续点击不代替动画期间
B／C 完整排队录像；该轨迹及队列后结束仍待人工复验。PIE 停止、观察器
移除、编辑器关闭。配置、数值、截图记录与限制均在专用文档。

下一步：按 `G9NextTurnInputFenceFix.md` 中文 A／B／C 清单取得播放期间
完整排队与队尾录像；此前其他未完成的时间线按最新输入修订清单继续。
C++ 默认仍 false，不进入 C–F、不启用默认、不封板。用户 Native 资产
SHA256 保持原状并排除；不 push。以下均为此前执行历史，不是当前 HEAD
或下一步。

## 当前继续点：攻击瞄准与结束回合队尾澄清

本批起点 HEAD `925aff2`，继续分支 `codex/g9-buffered-input-detached-cards`。
本检查点随独立本地提交
`fix(g9-b): preserve pre-end-turn plays and suppress aiming hover` 保存，精确
最新提交用 `git log -1 --format='%h %s'` 核实。

已完成：所有普通选中牌（包括 Enemy 攻击瞄准）都抑制其他牌突出，保留
静止命中切换和选中攻击自身抬升／箭头；结束回合保留此前确认 FIFO 和
已取出但忙碌的早期精确重试，禁止屏障后追加，只取消未确认草稿；此前
命令完成后结束一次。提交回合凭据继续防发布重入／旧历史重复点击；
强制选择清空未执行 FIFO、草稿和旧结束意图。上一批取消确认牌约定失效。

规定工程生成／Development Editor 构建通过：初次 6.23 秒，最终 5.85 秒。
聚焦 53 项为 52 成功、1 预期 R8 警告、0 失败／未运行；最终保留命中切换
后，仅受影响 HandInteraction／G9B.StableHandAndHover 8/8 通过。53 个不同
测试均有有效通过证据，没有最终版本一次 53/53 运行的声明。

生产 Native PIE 打击瞄准、移到邻牌仍不突出、右键取消恢复普通悬停通过。
实例读回 G9=true，C++ 默认 false。完整队尾轨迹的实际操作未受控，仍待
人工验收。PIE 已停止并读回 false，观察器移除，编辑器保持打开。

下一步：使用 `docs/NativeInputHoverAndEndTurnRevision.md` 文末最新中文
B／C／D 清单复验队列先完成再结束、重复点击完整阶段矩阵、战吼强制选择
清空后续确认牌与旧结束意图。A 的打击窄场景已通过。旧取消队列清单不再
执行；不进入 C–F，不启用默认或封板。完整执行范围、日志、配置及限制均
在专用文档。用户 Native 资产 SHA256 保持原状，仍为唯一排除的外部改动；
没有资产／配置／Legacy／插件／依赖修改，没有 push。

以下为上一批的历史继续点，不再代表当前行为或待办：

## 历史继续点：持牌悬停与结束回合修订（925aff2）

本批起点 HEAD `fee0790`，源实现 `792f6e2`。本检查点随独立本地提交
`fix(g9-b): cancel queued plays and fence repeated end turn` 保存，精确最新
提交用 `git log -1 --format='%h %s'` 核实。

已完成：持牌期间禁止其他手牌悬停突出；结束回合验权后取消未执行 FIFO；
取出结束意图前保存精确提交凭据，防止旧显示窗口接受未来回合命令；
Pending 清理保持凭据，当前拒绝回执可释放自己的凭据。没有 Tick 消费或
时间冷却。原清单 1／3／4／6／7、2／5 原标准已获用户反馈通过；新增规则
取代旧“结束回合保留确认牌”约定。

本轮工程生成／Editor 构建通过：初次 75.99 秒，最终夹具构建 6.51 秒。
聚焦 77 项：75 成功、1 预期警告、1 失败；旧 Hand→Draw 起点布局夹具
修复后仅该项 1/1 通过，77 个不同测试均有有效通过证据。没有一次
77/77 运行的声明。Native 开场、G9=true 读回及快速连续三次点击只结束
一次的窄场景通过。PIE 停止、观察器移除、编辑器保持打开。

下一步：按 `docs/NativeInputHoverAndEndTurnRevision.md` 的中文 A／B／C／D
清单获取新增视觉反馈。旧第 7 项“提前结束回合仍执行 Warcry”步骤已被
取消队列规则取代，不能继续使用。默认仍关闭；不进入 C–F，不封板。
完整证据与失败／修复记录见该专用文档。原 Native 资产修改及 SHA256 均
保持原状，不纳入提交；没有 push。

下文为之前源实现批次的历史继续点，不代表本轮仍需重跑的范围。

Branch: `codex/g9-buffered-input-detached-cards`. Implementation HEAD: `792f6e2`
(`feat(native-ui): play cards from visible source and follow pointer drafts`),
based on `de75414`. The subsequent documentation-only batch translates the
pending checklists into Chinese and records the future language rule in root
AGENTS.md. Resolve the latest documentation receipt with `git log -1 --format='%h %s'`.
Authority: `docs/NativePointerCardPresentation.md`, alongside the existing
confirmed FIFO / relic-tail / simultaneous-discard amendment.

Completed in this batch: synchronous proven CardPlayed first pose, no fixed-origin
fallback; Skill/Power/untargeted-Attack pointer render transforms, immediate right
cancel, Self/None left confirmation through normal Requests; optional queued
cosmetic origins and per-submission receipt with identity/session checks. Formal
Hand identity, slot/base geometry, Gameplay, history and Blocking ownership stay
in their existing owners. No queued input is consumed by NativeTick.

Prescribed UE 5.8 project generation and final Development Editor build PASS,
6.93 s. 69 distinct tests have valid passing evidence across initial/affected
repair runs. Final source/decline 1/1, Self/None normal+G9 Request 1/1, affected
R8 5 success plus one expected warning. Complete failures, repairs, exact scope
and report/log names: `docs/NativePointerCardPresentation.md`.

MCP actually started production Native PIE. Draft readback and fan/PlayArea were
observed, but additional inputs and PIE stopping prevented controlled motion
proof. USER ACTION REQUIRED: the four recording checks in the dedicated document
(Hand-origin Attack; Skill/Power follow, right cancel and left play; FIFO source
and viewport continuity; mandatory isolation). Editor is closed after build.

Earlier commits remain valid: `6071c56` relic tails, `b105fb1` confirmed FIFO,
`72a564a` simultaneous discard, `de75414` partial Native PIE receipt. Its full
queued-mandatory clearing gate is still pending in `G9BRevisionNativePIE.md`.
Obtain pending visual receipts before the independent default-enable batch.
G9 C++ default remains false. Original C–F remain unstarted; no G9 seal.

Preserve/exclude the externally saved Native HUD Content modification. Its
SHA256 still matches the pre-batch user asset. No assets, Config, Legacy,
plugins, dependencies or generated/local files belong in this commit. No push.
