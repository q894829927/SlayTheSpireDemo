# Wave 1C-C1／战吼：独立验收收口

日期：2026-10-10。用户要求先合并 G9 到主分支，再进行 C1 收口。
本地 `main` 已由 `15920e7` 快进至 `3a6c894`，无冲突、没有 push；全部
原 G9 提交保留。C1 工作分支 `codex/wave1c-c1-warcry-closure`，起点
`3a6c894`。状态：**验收收口进行中／尚未封板**。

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
5. 实际门槛满足后统一 C1 状态／架构引用／Validation／检查点并收口。
   用户本轮要求收口是执行授权，不能冒充其亲自跑了新增 PIE。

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

## 当前继续点

契约提交 `dbe6f9d`；用户确认已保存并关闭编辑器 69844 后才构建。
新增测试 `Effect.UpgradedExecutionAndCanonicalOrder` 使用真实 Upgrade Action，
覆盖升级数量三／零、错误 Base 数量拒绝、零部分移动、逆序输入仍按
canonical 顺序置顶、准确下一次抽牌以及一次清理。不修改运行时代码。

规定工程生成／Development Editor 构建均成功：9.83／419.70 秒，日志
`Saved/Logs/C1ClosureProjectFiles.log`、`C1ClosureBuild.log`。
一次聚焦自动化实际 **10 成功、0 警告／失败／未运行**：C1 8 项、共享
边界 2 项，报告 `Saved/AutomationReports/C1Closure/index.json`，日志
`Saved/Logs/C1ClosureAutomation.log`。验证时 HEAD `dbe6f9d` 加本批唯一
测试修改；本批提交后继续补 Base／Upgraded 生产 PIE，C1 尚未封板。

独立视觉检查没有在该测试批次运行，不用 Automation 代替 PIE。HUD 资产
和旧有效 G9 证据保持，未重跑无关历史范围。
HUD 资产 SHA256 为
`F896F7B59A91D4EC86AD73973451E19012B7523EE7D1D1ECEE2B570894E20F81`。
Saved／生成文件不提交，每个完整批次独立 commit，不 push。
