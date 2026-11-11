# Checkpoint — Wave 1D 第 1 步契约完成

日期：2026-11-12。分支：`main`。
本批开始 HEAD：`75dee0eb30b037d9024e59163c170454b9b98c5e`。
本文件与第 1 步文档同批提交；提交后 HEAD 用 `git log -1 -- docs/CardExpansionWave1DReactiveExhaustPowers.md` 精确定位，恢复时再与 `git rev-parse HEAD` 核对。

## 本轮目标与 authority

用户要求分六步实现持续 Status 的消耗后反应，复用现有 Draw／Block Effects，制作无惧疼痛和黑暗之拥。
每个完整批次完成相关检查、文档和独立本地 commit；继续 `main`，不自动 push。
专门契约为 [CardExpansionWave1DReactiveExhaustPowers.md](CardExpansionWave1DReactiveExhaustPowers.md)；
本检查点只记录执行状态，不定义架构规则或替代验收证据。

## 已完成与实际验证

- 第 1 步契约：双入口 Effect、明确反应配置、冻结层数、能力升级在施加时解析、精确来源校验、完整构建、continuation 以及 Status 队首／Relic 队尾。
- 核对当前代码，确认 Deck 事件字段、可报告失败的反应入口和 Status 嵌套配置验证为后续必要增量。
- 专门文档、阶段状态、调度导航和 Validation 已同步；本批只改文档。
- 检查范围为 diff、引用／状态一致性、无关文件保护和 `git diff --check`；实际结果见 [Validation.md](Validation.md)。
- 未运行 UE 工程生成、构建、Automation 或 PIE；未创建新代码或资产，未 push。

## 下一步

第 2 步：保留 `UDrawCardEffect`、`UGainBlockCardEffect` 类名及已有字段，增加明确反应入口，抽取同一份 Action 构建逻辑。
覆盖基础／升级、预览／中文描述、相同参数等价、共享定义隔离、上下文传递、Draw(0)／Block(0) 和构建失败。
完成规定 UE 5.8 生成、Development Editor Win64 构建、聚焦 Automation、文档和独立本地 commit 后，再进入第 3 步。
后续两张卡的内容与组合人工清单见专门文档；未执行的人工门槛不得标为通过或封板。

## 状态和边界

- 无第 1 步未解决的接口／时序冲突；第 2–6 步尚未开始，Wave 1D 未验收、未封板。
- Sentinel、Card Trigger Source、其他独立卡牌机制不在本轮范围；不重开 C1／G6／G9 的有效封板证据。
- 保留并排除：`Config/DefaultEditor.ini`、`Content/SlayTheSpireDemo/UI/Widgets/WBP_BattleHUD_Native.uasset`、`tools/build_cat_b_blockout.py`、`tools/cat_b_head.py`、`Content/SlayTheSpireDemo/Metroidvania/Characters/CatB/Source/CatB_M1_Blockout_v2.blend`、`docs/references/metroidvania/cat-b/m1-revision2/`。
- 不提交 `Saved/`、`Binaries/`、`Intermediate/`、解决方案或其他生成／本地文件。

上一轮 Metroidvania 状态机的收口已记录于 [MetroidvaniaStateMachineImplementation.md](MetroidvaniaStateMachineImplementation.md)，
旧检查点保存在上述基线 HEAD 的 Git 历史中。攻击观感仍是 `USER_DEFERRED`，其他人工回执保持；本轮不继续该领域或改写其结论。
