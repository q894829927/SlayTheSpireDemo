# Checkpoint — Wave 1D 第 2 步 Effect 复用完成

日期：2026-11-12。分支：`main`。
本批开始 HEAD：`b3449ff8b5454f3f18dd15df5b242c3f7ba75d5b`（第 1 步文档提交）。
本文件与第 2 步实现同批提交；提交后 HEAD 用 `git log -1 -- Source/SlayTheSpireDemoTests/Private/CardExpansionWave1DEffectReuseTests.cpp` 精确定位，恢复时再与 `git rev-parse HEAD` 核对。

## 本轮目标与 authority

用户要求分六步实现持续 Status 的消耗后反应，复用现有 Draw／Block Effects，制作无惧疼痛和黑暗之拥。
每个完整批次完成相关检查、文档和独立本地 commit；继续 `main`，不自动 push。
专门契约为 [CardExpansionWave1DReactiveExhaustPowers.md](CardExpansionWave1DReactiveExhaustPowers.md)；
本检查点只记录执行状态，不定义架构规则或替代验收证据。

## 已完成与实际验证

- 第 1 步契约已锁定；本批完成第 2 步，保留 Draw／GainBlock 原类名、字段、出牌和预览入口。
- 新增显式 `FCardEffectReactionContext`、反应调用／配置校验接口及独立每层系数。各 Effect 两入口分别解析值，再共用文件内 Action 构建逻辑；不修改共享定义。
- Draw(0) 成功但不输出 Action；Block(0) 仍进入现有执行时修饰管线。构建失败不追加输出；反应基础值用冻结层数计算并饱和到 int32。
- 规定工程生成／Development Editor Win64 构建通过。六项新测试与两项升级回归 8／8 通过；四项补充回归首次三项通过，历史 Damage 文案的四处过期断言同步后，唯一失败项重跑 1／1 通过。
- 遗物顺序测试有两条空初始牌组夹具警告，其余通过项无警告。完整范围、失败原因、日志／报告路径及证据复用见 [Validation.md](Validation.md)。
- 专门文档、自动中文描述、阶段、调度、Validation 与检查点同步；检查本批 diff、相对链接、格式和无关文件保护。
- 没有新资产或本批 PIE 门槛，未执行 PIE、打包或 Shipping；未 push。

## 下一步

第 3 步：给真实消耗事件补显式 Deck，更新两个生产者；新增消耗后 `Effects[]` Trigger，完整构建成功后才入队。
由起始 Action 在反应开始前复核精确 Status 实例、Owner、Battle、Deck 与 Queue；补齐递归资产验证和 continuation 顺序。
覆盖单／多效果及调序、失败无半批、事件来源、移除／同名重建／跨战斗／GC、无 Presentation 等专门契约门槛。
完成该批规定生成、构建、聚焦自动化、文档和独立本地 commit 后，再接入两张真实能力卡。
第 4／5 步生产地图人工清单保持待执行，不以本批 Automation 代替。

## 状态和边界

- 第 2 步无未解决失败或阻塞，状态为 COMPLETE／VALIDATED；第 3–6 步尚未开始，Wave 1D 未整体验收、未封板。
- Sentinel、Card Trigger Source、其他独立卡牌机制不在本轮范围；不重开 C1／G6／G9 的有效封板证据。
- 保留并排除：`Config/DefaultEditor.ini`、`Content/SlayTheSpireDemo/UI/Widgets/WBP_BattleHUD_Native.uasset`、`tools/build_cat_b_blockout.py`、`tools/cat_b_head.py`、`Content/SlayTheSpireDemo/Metroidvania/Characters/CatB/Source/CatB_M1_Blockout_v2.blend`、`docs/references/metroidvania/cat-b/m1-revision2/`。
- 不提交 `Saved/`、`Binaries/`、`Intermediate/`、解决方案或其他生成／本地文件。

上一轮 Metroidvania 状态机的收口已记录于 [MetroidvaniaStateMachineImplementation.md](MetroidvaniaStateMachineImplementation.md)，
旧检查点保存在 Git 历史中。攻击观感仍是 `USER_DEFERRED`，其他人工回执保持；本轮不继续该领域或改写其结论。
