# Wave 1C-C1／战吼：独立验收收口

日期：2026-10-10。用户要求先合并 G9 到主分支，再进行 C1 收口。
本地 `main` 已由 `15920e7` 快进至 `3a6c894`，无冲突、没有 push；全部
原 G9 提交保留。C1 工作分支 `codex/wave1c-c1-warcry-closure`，起点
`3a6c894`。状态：**COMPLETE／VALIDATED／SEALED**。

## 范围和依据

依据原 [Warcry 计划](CardExpansionWave1CC1WarcryHandToDrawPileTopPlan.md)、
[可配置置顶修订](CardExpansionWave1CC1ConfigurableDrawPileTopAmendment.md)
及当前统一 Selection／G9 协议。C1 已实现并经 PR #18 合入；本批核对并
补足独立最终证据，不恢复已作废的 True Grit 计划，不进入 Wave 1D 或多敌人。
不修改生产资产、Legacy、插件或依赖；外部 Native HUD 资产保持并排除提交。

当前 Effect 使用 Execute 时捕获当前 Hand 的共享 DeferredSelection；交互
边界通过显式 delegate 注入，Writer 显式传播。旧边界评审的 Queue Outer
查找不是当前生产实现；孤立测试的身份回退仅限测试构建，不能授权生产
Gameplay。现有 Native 输入在未展示的强制选择期间拒绝普通选牌，G9 FIFO
也隔离强制选择；不把旧 FastInput 风险无条件解释为当前故障。

## 批次与验证

1. 保存本约定、主分支合并结果及继续点，独立本地文档提交。
2. 增补升级后的实际 Effect 执行测试：使用真实 `UUpgradeCardAction`，
   验证升级数量为三／零、错误数量不部分提交、逆点击顺序不改变 canonical
   置顶顺序和正常清理。保留原 Base、零值／clamp、当前 Hand、描述和历史测试。
3. 按规定生成工程、构建 UE 5.8 Development Editor，执行一次聚焦
   `SlayTheSpireDemo.CardExpansion.Wave1CC1.DrawPileTop` 和
   `SlayTheSpireDemo.CardSelection.Unified.Contract`；记录实际数量／结果。
   失败仅修复并重跑受影响门槛，测试和证据完成后独立 commit。
4. 复用 G5／G6／G9 中未被本批改变的身份、GC、Skip、强制选择及普通战吼
   证据，补足 C1 独立 Base／Upgraded 生产 Native PIE 时间线。升级走项目
   已有 `TestUpgradeFirstHandCard` 的真实 Action，不直接改实例／定义。
   不能实际完成的视觉门槛标为 USER ACTION REQUIRED。
5. 实际门槛满足后统一 C1 状态／设计引用／Validation／检查点。
   原 Warcry 计划第 15 节还要求最终用户封板确认；本轮收口要求是执行
   授权，不能冒充其亲自跑了新增 PIE 或已经给出 C1 最终验收回执。

## 中文验收清单

地图 `/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel`，生产 Native HUD，
B／D1／D2 沿用默认开启，不延长动画或保存资产。

| 操作步骤 | 通过条件 |
|---|---|
| 打出基础战吼，观察抽牌到选择界面的完整过程。 | 抽牌先展示完成，新抽牌出现在当前 Hand 后才可选，当前打出的战吼不属于候选。 |
| 点击新抽入的牌，先停留，再明确按确认。 | 选满数量只改变选择表面，不提交去向；确认只执行一次，卡牌从当前 Selection 表面移向抽牌堆锚点，战吼之后走通用消耗去向。 |
| 通过现有真实升级 Action 升级战吼，再从正常 HUD 打出战吼+并完成选择。 | 冻结卡面及抽牌数量匹配升级配置；新抽牌可选，确认／置顶与自身消耗职责分开；恢复后正常输入、无重复牌／残留／卡死。 |
| 自动化验证升级数量为三／零、候选不足及 canonical 顺序。 | 零值无 pending，后续效果和清理继续；数量 clamp 到候选；无效数量不部分移动；点击顺序不改置顶顺序，下一次抽牌仍是准确置顶实例。 |

独立 C1 Base／Upgraded PIE 是本批补足项，不重新要求已关闭的 G9 运动视口
验收。通用多选 Group 视觉复用已封板 G6，精确数值和身份由自动化证明。

## 自动化证据

契约提交 `dbe6f9d`；用户确认已保存并关闭编辑器 69844 后才构建。
新增测试 `Effect.UpgradedExecutionAndCanonicalOrder` 使用真实 Upgrade Action，
覆盖升级数量三／零、错误 Base 数量拒绝、零部分移动、逆序输入仍按
canonical 顺序置顶、准确下一次抽牌以及一次清理。不修改运行时代码。

规定工程生成／Development Editor 构建均成功：9.83／419.70 秒，日志
`Saved/Logs/C1ClosureProjectFiles.log`、`C1ClosureBuild.log`。
一次聚焦自动化实际 **10 成功、0 警告／失败／未运行**：C1 8 项、共享
边界 2 项，报告 `Saved/AutomationReports/C1Closure/index.json`，日志
`Saved/Logs/C1ClosureAutomation.log`。验证时 HEAD `dbe6f9d` 加本批唯一
测试修改；最终测试提交 `a2c314a`。运行时代码仍为 `50b7e24`，后续只改
文档和 Saved 中的临时观测工具，按执行政策不重跑有效构建／自动化。

实际测试名为 C1 的 `Description.BaseUpgrade`、
`Effect.ConfigurableExactNAndFinish`、`Effect.UpgradedExecutionAndCanonicalOrder`、
`Move.HandToDrawTopCommit`、`Presentation.DrawBeforeSelectionBoundary`、
`Presentation.HandToDrawTopReducer`、`Selection.CountZeroAndClamp`、
`Selection.UsesPostPriorActionHand`，以及共享 Selection 的
`EmptyPlayerSelectionNeedsNoBoundary`、`PlayerRequiresInteractiveBoundary`。
不将历史 7/7、G6 或 G9 报告相加，也不将旧本地单项报告冒充完整范围。

## 本次生产 Native PIE 证据

2026-10-10，实际 HEAD `a2c314a`，自有 UE 5.8 编辑器 PID 57232，生产
`L_Battle_RuinedCitadel`，浮动 PIE，994×648 窗口；引擎截图 1491×972。
实际 HUD 为 `WBP_BattleHUD_Native_C`，两次实例读取 B／D1／D2 均为 true，
无运行时配置覆盖、无动画时长／速度修改、未保存任何资产。
MCP 完成会话启动、对象读取和 Slate 检查；实际候选和确认操作使用
Native 按钮。MCP 确认点击返回 true 但未推进界面，改用 Computer Use
点击真实按钮，未用返回值代替 Gameplay／冻结显示证据。

观测工具只读取冻结 ViewModel／公开 Widget；出牌走正常 HUD 入口。
升级与验证抽牌使用已有 `TestUpgradeFirstHandCard`／`TestDrawCard`，由真实
Gameplay Action 执行，不直接改实例、CardData 或私有 Deck。

| 检查内容 | 实际结果 |
|---|---|
| 基础战吼抽牌后再选择 | 打出 RuntimeId 11 后抽牌堆显示 6→5，新牌 9（燃烧契约）出现，战吼自身不在候选；选择提示从 0/1→1/1。 |
| 基础战吼明确确认 | 点击候选后仍等待确认，Exhaust 为 0；实际确认后选中牌从 SelectionArea 移向左下抽牌堆锚点，战吼走独立消耗。完成后 Draw=6、Exhaust=1、Idle、输入解锁、Host 无 job。 |
| 基础战吼精确置顶 | 正常 Draw Action 后 Draw=5，下一张回到 Hand 的仍为 RuntimeId 9；无重复 Widget／残留。 |
| 战吼+真实升级 | 先正常打出 Strike 4，再用真实 Upgrade Action 升级 Hand 首张 Warcry 11；冻结 `bUpgraded=true`，描述为抽 2 张牌。 |
| 战吼+抽牌与确认 | Draw 6→4，新牌 9、1 全部到 Hand 后显示 0/1；实际点击新牌 1（防御）后停留 1/1，没有自动提交。确认后 Draw=5、Exhaust=1、Idle／解锁、Host 无 job。 |
| 战吼+精确置顶与后续输入 | 下一次 Draw Action 抽回同一个 RuntimeId 1，Draw=4；随后通过实际卡牌／玩家按钮正常打出防御，Energy 4→3、Discard 1→2、格挡 5，回到 Idle，Exhaust 仍为 1。 |

上述数值与身份来自冻结 DTO 时间线／自动化；界面、移动方向、无重复残留
及恢复后的可操作性由本次实际按钮操作和截图补足，未伪造用户人工反馈。
升级配置三／零和多选 canonical 顺序由自动化证明；多子动画视觉复用
已封板 G6，不重复运行未受本次测试修改影响的 GC／Skip／视口门槛。

本地证据（Saved 不纳入提交）：

- `Saved/Logs/C1ClosurePIE.log`，两次 PIE 实际完成及退出记录。
- `Saved/C1ClosureBaseHUD.json`、`C1ClosureUpgradedHUD.json`：默认读取。
- `Saved/C1ClosureContinuedInput.json`：后续防御完成的 Idle／输入与计数。
- `Saved/C1ClosureVisualEvidence/BaseTimeline.json`、`UpgradedTimeline.json`。
- `BaseActualSelectedWaitingConfirm.jpg`、`BaseWarcryComplete.png`、
  `BaseExactSelectedCardDrawnAgain.png`。
- `UpgradedPostDrawSelectionBeforeCandidateClick.png`、
  `UpgradedActualSelectedWaitingConfirm.jpg`、`UpgradedWarcryComplete.png`、
  `UpgradedExactSelectedCardDrawnAgain.png`、`UpgradedContinuedNormalPlay.jpg`。

时间线 SHA256：Base
`9A46F5CA1B9FE2766509C3C9BD30936E8BB49D89A20A216FF63005EE0BFC1B32`；
Upgraded `BB1DAF0A87F7C77F2FE442448643186B5FC6A6F156822D4A6518AE0D718E4B8A`。

临时工具两次操作错误保留在原日志中：首先读取受保护的 `Txt_Feedback`
成员被拒绝（尚未请求 Gameplay），改为公开 TextBlock；其次把普通选牌
UFUNCTION 当作强制选择入口，被既有隔离规则拒绝。改用实际候选按钮后
沿同一基础战吼时间线完成，没有重放 Gameplay，也没有修改运行时代码。
基础时间线因此带有旧工具 ERROR 和反馈；不将其隐瞒为“日志零错误”。
引擎 Shot 是异步截图，基础完成截图紧随验证 Draw 请求，计数以对应
冻结时间线为准；升级完成截图在下一次 Draw 请求前独立保存。

## 最终封板回执

代码、构建、受影响自动化和本次独立 Base／Upgraded Native PIE 均已通过。
证据批次 `3091762`；2026-10-10，用户审核本次结果后明确回复：

> C1 验收通过，封板

该回执关闭原计划第 15 节的最终用户确认门槛，C1 为
**COMPLETE／VALIDATED／SEALED**，无剩余 C1 待办。执行 PIE 的来源仍为
代理实际操作，用户回执为对完整结果的最终验收，不伪称用户亲自重跑。
封板批次只更新文档，复用 `a2c314a` 的构建／自动化／PIE，未重复运行。
随后用户要求合并到主分支：2026-10-10，本地 `main` 从 G9 合并 HEAD
`3a6c894` 快进至 C1 封板 HEAD `b9e1b5e`，完整保留收口分支的四个提交，
无冲突、没有 push。合并后 Source／Content／Config／Plugins 与封板分支
一致，外部 HUD 资产 SHA256 保持；只补合并回执文档，复用有效验证。
下一步由用户指定新的工作，
不自动进入 Wave 1D 或其他独立范围。

PIE 已停止，自有编辑器正常关闭；HUD 资产和旧有效 G9 证据保持，未重跑
无关历史范围。
HUD 资产 SHA256 为
`F896F7B59A91D4EC86AD73973451E19012B7523EE7D1D1ECEE2B570894E20F81`。
Saved／生成文件不提交，每个完整批次独立 commit，不 push。
