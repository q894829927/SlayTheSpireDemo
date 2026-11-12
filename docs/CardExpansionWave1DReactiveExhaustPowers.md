# Wave 1D — 消耗后能力与可复用效果列表

日期：**2026-11-12**。分支：`main`。契约核对基线：`75dee0eb30b037d9024e59163c170454b9b98c5e`。

状态：**2026-11-13 六步完成，Wave 1D COMPLETE／VALIDATED／SEALED。** 实现及最终 PIE HEAD：`edbb11eab71f2bd0494b82d9a670bd127b4fcdca`；封板证据见[第 6 步记录](references/wave1d/step6/README.md)。

本文件依据用户本轮六步计划，定义 Wave 1D 的接口、行为、迁移顺序及验收门槛。
它取代 [Wave 1 调度修订](IroncladCardArchitecturePlanWave1Amendment.md) 中 Wave 1D 尚未授权的旧状态，
不重开 C1、G6、G9 的有效封板证据。第 1–4 步为 `b3449ff`、`288cc36`、`02acef2`、`b4dd547`；能力数值规则批为 `354fadb`，第 5 步为 `ab987bf`。普通构建失败返回与能力组合描述分别完成于 `fed8aa3`、`edbb11e`。

## 1. 目标与范围

```text
能力牌 → ApplyStatusCardEffect → ApplyStatusAction → 持续 StatusInstance
真实消耗 commit → CardExhausted(显式 Deck) → 消耗后 Trigger
→ Effects[] 按配置顺序完整构建 → 精确来源校验 Action
→ 既有 BattleAction → BattleActionQueue
```

本轮交付无惧疼痛、黑暗之拥，以及它们共同需要的消耗后效果列表。
能力牌离开 PlayArea 后，由所属战斗的 StatusContainer 持有能力；触发源不是那张卡。
复用 `UDrawCardEffect`、`UGainBlockCardEffect` 和现有抽牌、格挡 Actions，不增加对应的另一套 StatusEffect 类。

本轮不扩展 Sentinel、Card Trigger Source、其他独立卡牌机制、多敌模型、通用数值表达式、
持久 Trigger Registry 或通用 modifier context。遗物保留自身定义和队尾规则。
Native 是唯一生产 UI；不修改保留 Legacy 资产及其引用策略。

2026-11-12 用户进一步明确总规则：能力牌自身效果及其持续能力反应不受力量、敏捷、脆弱等外部数值修饰。
无惧疼痛按累计层数给予固定格挡，沿用第 4 步的完整修饰排除配置。
卡面为“每消耗一张牌，获得 {StatusAmount} 格挡。”，状态说明为“每消耗一张牌，获得 {Amount} 格挡。”；
基础施加 3、升级施加 4，同名状态相加。卡面使用现有显式自定义模板，数值仍取 ApplyStatus 的有效升级配置。
`UGainBlockCardEffect.bReactionAffectedByModifiers` 默认 `true`，无惧疼痛配置为 `false`；
该选择与数值一起冻结到 Action。既有 Block 管线继续负责解析、钳制和提交，固定格挡不收集 modifiers。
非能力效果保留各自的修饰配置；本修订取代下文历史契约对能力数值的修饰约定。

## 2. 第 1 步核实的基线与必要增量

| 当前代码事实 | 本轮所需增量 |
| --- | --- |
| `UCardEffect::BuildActions` 返回 `void`；Draw / Block 已有基础、升级、预览和中文描述入口 | 保留出牌 API，新增有成功／失败结果的反应入口；共用已解析数值的 Action 构建逻辑 |
| `FCardExhaustedEvent` 已有精确卡牌和 committed zone facts，但没有 Deck | 事件增加显式 Deck；`UFinishCardPlayAction`、`UExhaustCardAction` 两处生产者一并传入 |
| Dispatcher 已按 `Priority → RuntimeSequence → LocalTriggerIndex` 排序，Status 队首、Relic 队尾原子插入 | 复用该协议，不新增调度层；新 Trigger 返回一项持有完整预构建批次的来源校验 Action |
| `UDrawCardsAction` 会在 `Finish()` 前将 Draw / Shuffle / Remaining continuation 保序插入队首 | 复用其深度优先依赖顺序，使后续 Effect 等本次抽牌链结束 |
| Status 重复施加累加 Amount、保留 RuntimeSequence；删除后重建是新实例 | 触发时冻结层数；反应开始前核对精确实例、Owner、所属战斗及容器成员身份 |
| `UStatusData::IsDataValid` 当前验证文本／modifier 配置，不递归验证 Trigger 配置 | 第 3 步补齐 Status → Trigger → Effect 的验证入口，不能只给嵌套 Effect 实现验证却不调用 |

实现定位：
[Effects](../Source/SlayTheSpireDemo/Cards/Effects/CardEffect.h)、
[事件](../Source/SlayTheSpireDemo/Events/BattleEvent.h)、
[Dispatcher](../Source/SlayTheSpireDemo/Events/BattleEventDispatcher.cpp)、
[抽牌 continuation](../Source/SlayTheSpireDemo/Actions/DrawCardsAction.cpp)、
[StatusContainer](../Source/SlayTheSpireDemo/Status/StatusContainer.cpp)。

## 3. Effect 的两种调用入口

### 3.1 接口和配置

保留现有 UCLASS 名及所有序列化字段：Draw 的 `DrawCount / UpgradedDrawCount`，
Block 的 `BaseAmount / UpgradedAmount`，以及各自的 `DescriptionArgumentName`。
不改普通牌的升级、预览、自动描述或已有资产默认行为。

在 `UCardEffect` 上增加以下窄接口；未支持的具体 Effect 默认拒绝反应调用：

```cpp
virtual bool SupportsReaction() const;  // 默认 false
virtual bool BuildReactionActions(
    const FCardEffectReactionContext& Context,
    TArray<UBattleAction*>& OutActions) const;  // 默认 false，不改变输出
virtual void ValidateReactionConfiguration(TArray<FText>& OutErrors) const;
```

`FCardEffectReactionContext` 只携带构建本轮两种反应所需的显式输入：
`ActionOuter`、`Source / Target`、`Deck`、`EventDispatcher / EventCombatants`、
`PresentationRecordWriter`、来源／目标显示身份，以及 `FrozenStatusAmount`。
它不持有事件引用、被消耗牌、能力牌或升级位，也不提供任意服务查询。
该 context 仅供同步构建；Action 持有必要的冻结值和 GC 安全的运行时引用。

两个 Effect 分别新增非负配置 `ReactionDrawCountPerStack`、`ReactionBlockPerStack`，默认均为 `1`。
这些字段只用于反应。出牌仍读取原基础／升级字段；反应不将 `Card=nullptr` 当作“基础牌”调用出牌入口。
分开配置使同一个只读 Effect 定义可被两种入口使用，而不临时覆盖字段或伪造 CardInstance。

| 入口 | 数值解析 | 共用构建结果 |
| --- | --- | --- |
| 普通出牌 `BuildActions(FCardPlayContext, ...)` | 既有 `GetEffectiveDrawCount / GetEffectiveAmount(Card->IsUpgraded())` | `UDrawCardsAction` 或 `UGainBlockAction` |
| 反应 `BuildReactionActions(...)` | 对应 `Reaction*PerStack × FrozenStatusAmount` | 同一份构建逻辑生成相同类型、参数及上下文的 Action |

每个具体 Effect 内抽取一份“已解析数值 → Action”的私有构建 helper 即可，不新增通用执行框架。
乘法用 `int64` 中间值并钳制到 `MAX_int32`；负系数／非正来源层数属于无效反应输入。
反应冻结的是基础意图值，不提前执行 Block pipeline，也不冻结当前手牌空位或牌堆数量。

### 3.2 合法零值与失败

反应入口的 `true` 表示完整、合法地构建成功，允许合法空输出；`false` 表示构建失败。
一次调用失败不得向 `OutActions` 留下新增条目；组合 Trigger 使用局部数组，所有 Effect 成功后才发布整批。
不以“输出为空”推断失败，也不以“输出非空”推断整个组合成功。

| 情况 | 约定 |
| --- | --- |
| Draw 已解析数量为 `0` | 成功、无 Action；后续 Effect 正常保留 |
| Block 已解析基础值为 `0` | 成功，仍构建 `UGainBlockAction(0)`；沿用现有 pipeline，可能被敏捷等修饰为正值 |
| 缺失必要 Gameplay 依赖、负配置、对象创建失败、不支持反应的 Effect | 失败；丢弃该 Trigger 的整个预构建列表，记录可定位到配置索引的诊断 |
| 构建时手满或牌库暂空 | 正数抽牌请求仍合法构建；在 Execute 时按真实状态结束或抽取 |
| Action 执行时目标死亡、手满、无牌可抽 | 沿用对应 Action 的正常跳过／结束语义，不倒回已经完成的其他效果 |

普通 `void BuildActions` 保留为兼容入口，使用 helper 并保留既有失败诊断。
本轮不迁移所有普通牌 Effect 的返回协议，也不把合法的 Block(0) 改成提前跳过。

### 3.3 上下文与显示

Draw 的两条入口都传递 Deck、显式 Dispatcher／Combatants、牌面冻结所需 Source 和当前 RecordWriter；
嵌套 Draw / Shuffle / Remaining 继续传递这些信息。反应的 Source 是 Status Owner。
Block 的两条入口都传递 Source、Target 及对应 PresentationId；反应中 Source 和 Target 均为 Owner。

第 3 步由 Dispatcher 将已有的事件 Dispatcher／Combatants 显式加入同步 `FTriggerContext`，供 Trigger 构建上述 context。
不从 UObject Outer 链、Actor 搜索或被消耗牌反查这些依赖。
Writer 缺失是合法 no-history 模式；显示身份或记录写入失败按现有 Presentation 降级处理，不能因此取消 Gameplay 或请求 `ResolutionFault`。

第 2 步入口要求：Draw 反应必须显式提供有效 Source、Dispatcher 和非空且成员有效的 Combatants，
并由共用 helper 检查 ActionOuter／Deck；Block 反应检查 Source／Target，由共用 helper 检查 ActionOuter。
零数值也须满足这些构建前提。存活、手牌空间和牌堆内容不在构建期预判；显示身份／writer 不作为 Gameplay 准入条件。
普通出牌保持原有上下文兼容路径，反应调用不使用从 Queue Outer 补找事件依赖的回退。

## 4. 消耗事件、Trigger 与反应生命周期

### 4.1 消耗事实与资格

`FCardExhaustedEvent` 增加 `UDeckRuntime* Deck`，`MakeCardExhausted` 要求生产者显式提供该参数；
不保留会让生产路径继续省略 Deck 的默认参数。卡牌 ID、RuntimeId 和 From／To 仍来自成功的 CommitResult。
两个生产者的工厂调用及受影响 fixture 同批更新，不改变“先 commit，后 dispatch”。

新增可配置 `UCardExhaustedEffectsTrigger`，以 `Instanced Effects[]` 持有 `UCardEffect` 定义。
它负责事件匹配、所属战斗及来源资格，Effect 只负责数值解析和 Action 构建。
当前只有玩家 Deck：要求事件 Deck 为 `Battle->IsAuthoritativeDeckRuntime` 认可的精确对象，Owner 为该 Battle 的 Player。
这是一条所属关系检查，不新增多 Deck／敌人 Deck 映射体系。

Trigger 只接受真实 `CardExhausted`、有效的 Status runtime source、正 Amount、精确容器成员，以及匹配的 Battle／Queue／事件上下文。
新增只读 `ABattleManager::IsAuthoritativeActionQueue` 与现有 Deck 查询配对检查当前 Queue；不依赖 allocation Outer 推断 Battle。
事件 `ToZone` 必须为 ExhaustPile；不依赖某个 CardId、牌型、出牌入口或被消耗牌的升级状态。
普通弃牌、能力牌进入 Removed、未成功消耗、重复尝试消耗均不制造事件。
每个成功的精确消耗 commit 产生一次事件；同一张牌若未来再次真实进入消耗堆，仍是新的事实，不做跨事件 RuntimeId 去重。

### 4.2 整批构建和开始前校验

1. 同步 Trigger 收集使用现有资格快照和排序；构建时冻结精确 Status 实例、Definition、RuntimeSequence、Owner、Battle、Deck、Queue 和 Amount。
2. 按 `Effects[]` 顺序调用反应入口，先在本地完整构建。列表至少一项；空条目、不支持的类型、构建失败或非法 Action 使该 Trigger 整批丢弃，其他合格 Trigger 仍可反应。
3. 校验所有预构建 Action 有效、未完成、唯一且使用目标 Queue 作 Outer。合法全空列表成功但无需入队。
4. 非空列表由一个 `UExecuteStatusReactionAction` 持有；Dispatcher 按既有协议将它放到 Status 队首批次。此时不直接提交任何收益。
5. 该 Action 的 Execute 先复核当前 Battle 的精确 Deck／Queue、原 Owner 及其存活状态、精确 Status 成员、Definition、RuntimeSequence 和正 Amount。失效则整项跳过并 `Finish()`。
6. 复核通过后，把预构建列表保序、原子地插入队首，再 `Finish()`。不得调用 `StartProcessing / PumpQueue`；子 Action 的 writer 取该起始 Action 执行时的 writer，支持既有交互分段重绑定。

同名删除重建即使层数相同也不能通过精确成员校验；重复施加同一实例保持身份，已经冻结的反应量不随其后层数变化。
同一 BattleManager 重开战斗会替换 Deck、Queue 和 StatusContainer；旧反应必须被当前精确对象检查拒绝，不能仅比较 Actor 地址或重置后的 RuntimeSequence。
反应开始通过后，已接纳的列表按现有 Action 语义完成；不逐条重新读取层数或回滚先前收益。
各 Action 继续在自身 Execute 检查可变条件，构建期成功不保证实际收益非零。

待执行 Action 和列表通过 `UPROPERTY/TObjectPtr` 保持；来源身份可用弱引用，并始终核对当前容器成员。
同步构建阶段也须按实际回调／GC 边界保持对象生命期，不能把 Outer 当作 GC 根。
不缓存 `FBattleEvent / FTriggerContext` 引用。GC 后既不能悬空访问，也不能因强引用尚存就把已移除来源当作有效。

原子性覆盖**完整构建和队列插入**，不是把多个 Gameplay commit 改成可回滚事务。
来源失效和单个 Trigger 构建失败是 fail-soft；Dispatcher 最终双端插入或起始 Action 的依赖批次插入失败，遵循现有 Gameplay 框架 `ResolutionFault` 契约。
Presentation 故障始终不属于该故障条件。

### 4.3 资产验证

`UStatusData::IsDataValid` 递归调用 Trigger 的验证，新 Trigger 再验证每个 Effect 的 `SupportsReaction` 与反应配置。
错误须包含 Status／Trigger／Effect 索引；`DamageCardEffect`、选择效果等未实现反应入口时，明确报告不支持，不能静默调用普通出牌路径。
正常卡牌继续使用原预览／描述验证；Status 反应配置不读取升级字段。
运行时仍保留同样的拒绝边界，不能把编辑器验证当作唯一保护。

## 5. 数值、叠加和升级

第 4 步采用以下内容配置，实际证据见第 11 节：

| 内容 | 普通牌费用（基础／升级） | ApplyStatus Amount（基础／升级） | Status 的消耗后 Effects |
| --- | --- | --- | --- |
| 无惧疼痛 | `1 / 1` | `3 / 4` | 一个现有 Block Effect，`ReactionBlockPerStack=1`，`bReactionAffectedByModifiers=false` |
| 黑暗之拥 | `2 / 1` | `1 / 1` | 一个现有 Draw Effect，`ReactionDrawCountPerStack=1` |

两张牌均为 Power／Self，正常清理进入 Removed；Status 不配置回合衰减，持续到移除或战斗重开。
基础和升级使用同一 StatusDefinition：无惧疼痛以每次消耗的固定格挡量表示 Amount；黑暗之拥以抽牌数量表示 Amount。
施加 Status 的 Action 由能力牌当次基础／升级配置解析 Amount；黑暗之拥的费用升级由普通卡费用模型解析。
能力生效后不再读取能力牌，更不读取被消耗牌的升级位。

重复施加沿用容器加法和现有饱和规则，不创建重复监听源，不使用同 StatusId 的不同定义表达升级。
例如无惧疼痛基础 `3` 与升级 `4` 先后施加，合并为同一实例 Amount=`7`；下一次消耗只构建一次 Block(7)。
黑暗之拥重复两次为 Amount=`2`，一次消耗构建 Draw(2)，不是复制两个 Trigger。
两种不同 Status 各反应一次；排序由 Priority、实际 RuntimeSequence 和 LocalTriggerIndex 决定，不硬编码卡牌顺序。

Block 复用 `FBlockSpec / FBlockModifierPipeline / UGainBlockAction`。无惧疼痛关闭反应修饰后，层数 `7` 对应 `7` 点格挡。
其他默认配置仍在执行时收集修饰；每个 Block Effect 只解析一次管线，不按层数复制多次格挡。

2026-11-12 后续描述批：两张能力的卡面和状态说明统一由 Trigger＋Effects 自动生成。ApplyStatus 提供本次基础／升级施加量，状态说明提供累计 Amount，各收益片段读取自己的反应系数。无惧疼痛显示“每消耗一张牌，获得 n 格挡。”，黑暗之拥显示“每消耗一张牌，抽 n 张牌。”；卡牌和 Status 的手写模板由自动模式替代。见 [自动卡牌描述](AutomaticCardDescriptions.md)。
Status 说明使用冻结的 `{Amount}` 显示累计格挡量／抽牌数；无惧疼痛按用户要求显示“每消耗一张牌，获得 n 格挡。”。
第 4 步同步中文名称、基础／升级卡面、状态说明及必要图标；不硬编码 UI 数值或引入整套描述生成框架。

## 6. 队列时序与现有系统

现有 [遗物时序修订](QueuedCardPlayAndRelicTimingAmendment.md) 继续生效：
Status 反应在队首，Relic 事件反应在队尾，两端同时通过校验才插入。
每个来源内按 Effects 索引顺序；一个 Effect 的依赖 continuation 完成后才执行后续 Effect。
抽牌产生洗牌事件时，遗物收益仍延后；这是明确的队尾规则，不属于必须先完成的抽牌 continuation。

```text
Effects=[Block, Draw]：来源复核 → Block → Draw 的完整 Draw/Shuffle/Remaining 链 → 原队列尾部
Effects=[Draw, Block]：来源复核 → Draw 的完整 Draw/Shuffle/Remaining 链 → Block → 原队列尾部

Burning Pact：确认选择 → 精确消耗 → 本次 Status 反应链 → 卡牌自身抽牌 → 卡牌清理 → 遗物 → 下一张牌
Warcry：自身抽牌 → 当前手牌选择／确认 → 精确置顶 → 自身消耗 → Status 反应链 → 遗物 → 下一张牌
多选消耗：确认的 A/B 身份已固定 → 消耗 A → A 的反应链 → 消耗 B → B 的反应链 → 后续效果
```

这些示例的 Status 反应链均先按稳定键排序；新发生的 Status 事件继续遵守已有队首深度优先规则。
多选期间抽入 C 不改变已确认的 A/B，也不重开选择、重新枚举手牌或追加消耗对象。
ActionQueue 外的 G9 FIFO 仍等当前牌、遗物和所需 Blocking 历史完成后才提交下一张牌；Gameplay 自身不等待动画。

反应记录进入当前 Gameplay Resolution／交互 continuation 的 writer，不开启伪造的出牌或 Selection 生命周期。
它们不得继承原多选消耗的 PresentationGroup 成员标签。
G6 保持显式、完整、无干扰成员的并行播放；穿插记录不自动禁用 Group，实际触碰尚未到 reducer 游标的成员则按既有规则回退。
不完整元数据、不可用显示资源等既有回退条件同样保留。
G9 排队、结束回合、Skip、替换和恢复沿用既有身份、历史及清理边界，不用延时补偿 Gameplay 顺序。

## 7. 六步实施、检查和提交

每个完整批次完成相关检查、记录实际证据并创建独立本地 commit，再进入下一批。
继续当前 `main`，不自动 push；保留无关工作区修改，提交仅显式列出的本批文件。
规定生成／构建命令以根 `AGENTS.md` 的 UE 5.8 bundled .NET 10 工作流为准。

| 步骤 | 批次内容 | 自动或文档门槛 | PIE 门槛／状态（MCP 优先） |
| --- | --- | --- | --- |
| 1 | 本契约、阶段导航和执行状态 | 对照代码核对单／多效果、叠加、升级、失效来源及时序；检查 diff 和链接 | 本批无 PIE 门槛；仅文档，不生成工程、不构建、不跑 Automation |
| 2 | 两个已有 Effect 的双入口及共同 helper | 规定生成／Development Editor Win64 构建；基础／升级结果、预览、中文描述不变；同参数结果一致；跨来源共享不污染；Draw 的 Deck／事件上下文／writer，Block 的目标／显示身份，零值和失败语义 | 无新视觉行为，不另设 PIE；完成文档和独立 commit |
| 3 | Deck 事件字段、可配置 Trigger、起始校验 Action、递归资产验证 | 规定生成／构建；单效果、多效果及调序；中途构建失败无半批；两种消耗各一次；弃牌／Removed／失败消耗不触发；层数冻结、移除重建、跨战斗、GC、无 Presentation；抽牌 continuation 完成后才轮到后续 Effect | 协议数值以自动化证明；不冒充内容或视觉通过 |
| 4 | 两张真实能力牌、两个持续 Status、中文和必要显示资源 | 资产验证、保存后重载；真实卡牌施加、混合基础／升级叠加、跨回合持续及重开清理；若改 C++，执行规定生成／构建和受影响自动化 | agent 优先用 MCP 在生产 Native 地图完成单卡 PIE；未覆盖项目提供中文用户步骤，未通过时不得写验收完成 |
| 5 | 新能力的组合与受影响集成缺口 | 下表数值、精确身份、请求次数、执行顺序及恢复状态自动化；仅改 C++ 时重新生成／构建 | agent 优先用 MCP 在同一生产地图检查移动、显示及操作恢复；只移交未覆盖项，复用未失效的前批与 G6／G9 证据 |
| 6 | 汇总设计、阶段、Validation 和检查点 | 记录实际实现／验收 HEAD、构建配置、套件范围、证据路径；审核未关闭项和用户反馈 | 所有必要门槛通过才写 Wave 1D COMPLETE／VALIDATED／SEALED 并作封板 commit |

第 2 步已新增 `SlayTheSpireDemo.CardExpansion.Wave1D.Effects`，后续继续采用 Wave1D 聚焦范围。
直接受影响的旧升级／描述、Wave 1A／1B／C1、Relic／Group／G9 测试按改动覆盖，
不为汇总而重复完整历史套件，不把重叠前缀次数相加。

### 第 5 步组合验收清单

自动通过条件已满足；MCP 组合结果见[第 5 步验收记录](references/wave1d/step5/README.md)，鼠标与连续动画补验见[第 6 步记录](references/wave1d/step6/README.md)。

| 场景 | 自动通过条件 | PIE 观察重点（MCP 优先，缺口交用户） |
| --- | --- | --- |
| 两种能力并存 | 每个真实消耗各响应一次；交换施加顺序时遵循稳定排序 | 两种状态、格挡、抽牌显示一致，无重复收益 |
| Burning Pact 后续抽牌 | 消耗反应完成后才执行卡牌自身抽牌；清理后才执行队尾遗物 | 选中牌移动连续，反应与自身抽牌后恢复输入 |
| Warcry 自身消耗 | 当前手牌选择、置顶、清理消耗、反应各一次 | 不重开选择，不重复移动或消耗 |
| 多选消耗中抽入新牌 | 确认身份固定；新抽牌不加入消耗；每次精确 commit 各一次事件 | 原选中对象继续移动，新牌正常入手 |
| 跨洗牌／手满／牌库空 | 正确 continuation、限制数量、正常结束；无卡死或额外抽取 | 手牌和堆数正常更新，后续操作可用 |
| 日晷／算盘同时参与 | 遗物按发生顺序在当前牌完整效果／目的地之后、下一张牌之前兑现 | 收益顺序和下一张牌操作恢复正常 |
| G6 Group 与穿插记录 | 无干扰仍接受并行；实际成员干扰按现有规则回退；历史 reducer 严格按序 | 保留应有并行，无重复牌、闪回或错位 |
| G9 FIFO／结束回合／Skip／恢复 | 请求、收益、结束回合均不重复；旧身份／回调不复活；恢复不重放 Gameplay | 无残留视觉，清理后可继续操作；无动画驱动的 Gameplay fault |

PIE 统一使用 `/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel` 的生产 Native 配置，
由 agent 优先通过现有 UE MCP 执行，遵守 [验证执行规则](ValidationExecutionPolicy.md#自动化mcp-pie-与用户验收)。
第 4 步分别打出基础／升级能力并制造真实消耗，查看卡面和状态提示，结束回合后再次消耗，再重开战斗检查清空。
第 5 步只补上表组合缺口。记录实际 HEAD、卡组／Status／Relic 配置、实际输入路径、观察结果、证据和必要的用户回执；
需要解释瞬态移动时提供短录像或明确操作回执，截图不单独证明动画顺序。
工具返回成功须由状态／日志及实际画面核对，键盘替代路径不能签收鼠标或拖拽门槛。
仅将 MCP 无法完成或确需用户判断的检查列为 `USER ACTION REQUIRED`，
按验证执行规则的中文模板给出实际限制、版本、完整地图／资产、准确配置、编号操作、逐步预期及必要证据；
先完成其他可执行项目，不以 Automation 或工具能力冒烟检查替代本表验收。

## 8. 迁移、回退与当前交付

第 2 步仅增加反应能力，现有卡牌资产无需重存；第 3 步先补齐生产者和通用运行路径，第 4 步再接入真实内容。
使用 UE 支持的资产编辑、验证和保存／重载流程；不改插件、引擎关联或构建配置。
无关 HUD、编辑器配置、Cat-B 修改原样保留，不纳入本轮提交。

失败时修复并重跑受影响门槛；需要撤回时按批次移除新内容引用或 revert 本轮明确提交，保留旧 Effect 出牌入口。
不以 `reset --hard` 丢弃其他工作，不通过 Legacy 或 Presentation 回调补偿 Gameplay。
资料和证据遵循 [验证执行规则](ValidationExecutionPolicy.md)，第 6 步可保留人工待办而不封板。

第 1 步实际检查：基线代码／文档对应关系、六步边界、链接、差异格式及无关文件保护。
该文档批未执行 UE 工程生成、构建、Automation 或 PIE；后续实施证据独立记录于 [Validation](Validation.md)。

## 9. 第 2 步实施与验收

实施基线：`b3449ff`，分支 `main`。本批增加 `FCardEffectReactionContext` 和只读的
`SupportsReaction / BuildReactionActions / ValidateReactionConfiguration`，未支持的 Effect 明确拒绝调用。
Draw／Block 各自的两条入口只负责取值，共用一个文件内 Action 构建 helper；
不修改共享定义、不改已有类名和字段、不保存资产、不实施第 3 步 Trigger 或事件扩展。
普通卡面文本和预览契约见 [自动卡牌描述](AutomaticCardDescriptions.md)。

新增聚焦测试（六项全部通过，实际批次和回归结果见 [Validation](Validation.md#2026-11-12-wave-1d-第-2-步effect-复用通过)）：

| 用例后缀（前缀均为 `SlayTheSpireDemo.CardExpansion.Wave1D.Effects`） | 通过条件 |
| --- | --- |
| `CardAndReactionParity` | 基础／升级出牌入口与同参数反应入口实际抽牌／格挡一致；构建无收益和入队副作用；中文卡面、Block 预览保持正确；无 writer 仍完成 |
| `SharedDefinitionSnapshot` | 同一 Effect 在两个来源／战斗交错构建后无污染；层数输入改变不影响已建 Actions；后续提交的 modifier 在 Block 执行时生效 |
| `DrawContextAndContinuation` | 无 Battle Outer 回退可用时仍跨洗牌完成；正确 Deck／显式 Combatants 接收事件；Source 与 writer 传递到 Draw／Shuffle／Remaining，冻结卡面和记录顺序正确 |
| `BlockParticipants` | 两种入口正确传递不同的 Source／Target 和显示身份，目标的执行时修饰与记录收益一致 |
| `ZeroAndBuildFailures` | Draw(0) 合法空输出；Block(0) 保留管线；非法依赖／负数／不支持的 Effect 明确失败且不破坏既有输出 |
| `SaturatedReactionValues` | 大系数与层数的乘积饱和而不溢出；抽牌仍按实时手牌容量结束 |

规定 UE 5.8 工程生成与 `Development Editor | Win64` 构建通过。
六项新测试与两项升级回归同批 8／8 通过；四项补充回归中三项通过，
`CompositionAndPreview` 因既有多段伤害文案的过期断言失败。对照 `f85b53e` 修正四处预期，
重新生成／构建并仅重跑该项后 1／1 通过；其他未受影响的通过证据保留。
`CardDrawAndStatusOrder` 有两条夹具空初始牌组警告，其余通过项无警告。
本批无新的人工 PIE 门槛，未执行 PIE；第 4／5 步的真实资产和视觉清单保持待执行。
第 2 步提交后另做过生产地图的 MCP 能力核验，证据见 [Validation](Validation.md)；
它证明 PIE 控制、画面／控件读取及一次键盘激活结束回合可用，不代表第 4／5 步尚未实现的能力内容通过。
第 2 步之后的事件 Deck、消耗后 Effects Trigger、精确 Status 身份复核和资产递归验证见下一节。

## 10. 第 3 步实施与验收

实施基线：`da20d72c91af835fd99898c96ba365deebd242e8`，分支 `main`。
`FCardExhaustedEvent` 增加必传 Deck；`UFinishCardPlayAction` 和 `UExhaustCardAction` 只在各自成功 commit 后传入真实 Deck。
`FTriggerContext` 显式传递当前 Dispatcher／Combatants；原有入口默认参数保持兼容，不从 Outer 推断事件上下文。

`UCardExhaustedEffectsTrigger` 显示名为“消耗后”，拥有可实例化的 `Effects[]`。
它校验战斗、Deck、Queue、事件上下文和精确 Status 来源，通过现有反应入口构建完整列表。
任一配置或 Action 不合法则丢弃整个来源批次；Draw(0) 的空输出合法，不影响其他 Effect 或其他 Trigger。
`UStatusData::IsDataValid` 递归验证 Trigger／Effects，错误包含 Status 路径及 Trigger／Effect 索引。

`UExecuteStatusReactionAction` 持有预构建列表并在开始时复核来源；来源失效正常跳过，依赖批次插入失败按现有 Queue 契约进入 `ResolutionFault`。
Dispatcher 同步构建期间保持上下文、候选及前序批次的 GC 引用；等待期间由 Queue 和反应 Action 的 `UPROPERTY` 持有子 Action。
反应子项使用开始时最新 writer，清除原选中牌的 Group；复用已有队首 continuation，不修改 Queue 调度算法。

新增 11 项聚焦检查，前缀为 `SlayTheSpireDemo.CardExpansion.Wave1D.Reactions`：

| 用例后缀 | 通过条件 |
| --- | --- |
| `CompositionOrder` | 单格挡、单抽牌、格挡后抽牌、抽牌后格挡按配置执行；冻结层数正确，原消耗保留 Group 而反应不继承 |
| `DrawContinuation` | 抽牌跨洗牌的剩余 continuation 全部完成后，再执行列表中的格挡 |
| `RealProducersAndNonEvents` | 自身消耗和指定手牌消耗各一次；弃牌、Removed 和重复失败尝试无事件或额外收益；无 Presentation 正常完成 |
| `AtomicConstruction` | 中途失败、空指针、重复 Action、错误 Outer、已完成 Action 均不留下半批；其他合法来源继续执行 |
| `SourceQualification` | 错误 Deck、牌区、事件类型、Owner、来源类型／序号／ID、Queue 或事件上下文被拒绝；Combatants 输入顺序不影响资格 |
| `SourceInvalidation` | 移除、同名重建、战斗重开、Owner 改变／死亡、错误执行 Queue 和移除后 GC 均不能执行旧反应 |
| `FrozenValuesAndLiveConditions` | 构建后层数增加不改变已冻结量；后加入的格挡修饰生效；手牌在执行前变满时不额外抽牌 |
| `ConstructionAndPendingGC` | 后续 Effect／Trigger 内 GC 与入队后 GC 均不丢失合法批次、Deck 或事件上下文 |
| `WriterRebind` | 实际 Queue 在当前 Action 边界重绑待执行 writer 后，反应子项全部写入新分段，旧分段没有迟到记录 |
| `AssetValidationAndZeroOutput` | 未支持／空／负数配置明确报错；Draw(0) 合法空输出，Block(0) 仍走实时修饰管线并可产生正收益记录；五个既有生产 Status 验证保持 |
| `DependencyInsertionFailure` | 必需子项入队发生冲突时原子拒绝、无部分收益，按现有规则收口到 Queue fault |

规定工程生成／Development Editor Win64 构建通过。首轮 28 项中 25 项通过；三项新增测试的夹具／预期修正后，连同收紧故障日志匹配的一项重跑 **4／4 通过，0 错误、0 警告**。
未修改运行时代码或其他测试，保留其有效通过证据；不将两次运行累加为一次套件结果。
首轮 11 条警告的来源、测试修正原因和实际报告路径记录于 [Validation](Validation.md#2026-11-12-wave-1d-第-3-步消耗后-effects-列表通过)。
第 3 步 **COMPLETE／VALIDATED**，独立本地提交，不 push。
本批没有制作真实能力资产，也没有新增 PIE 门槛；未将 Automation 当作生产地图或视觉通过。
该批当时下一步为两张真实能力配置和单卡 PIE；第 4 步实际结果如下。

## 11. 第 4 步内容与验收

实施基线：`02acef2187b3800cf7b2362a42f767d80e92501b`，分支 `main`。按本轮用户修订，无惧疼痛采用第 1 节的固定格挡与简短文案。

| 内容 | 新增资产（均位于 `/Game/SlayTheSpireDemo/`） |
| --- | --- |
| 无惧疼痛 | `Data/Cards/Ironclad/powers/DA_Card_FeelNoPain`、`Data/Status/DA_Status_FeelNoPain`、`UI/Textures/red/power/T_feel_no_pain` |
| 黑暗之拥 | `Data/Cards/Ironclad/powers/DA_Card_DarkEmbrace`、`Data/Status/DA_Status_DarkEmbrace`、`UI/Textures/red/power/T_dark_embrace` |

两张卡图从项目已有 PNG 导入；状态图标复用 `T_PowersAtlas` 的 `48/noPain`／`48/darkembrace` 区域。
资产经现有 UE MCP 创建、定向保存，并在新编辑器进程重载后验证。无专用卡牌逻辑、重复 Trigger 或 Legacy 引用。

| 自动验收（`SlayTheSpireDemo.CardExpansion.Wave1D.Content`） | 实际通过内容 |
| --- | --- |
| `SavedAssetContracts` | 六个资产载入、递归验证、基础／升级费用、中文文案、图像及图标区域 |
| `BaseUpgradeRealPlay` | 真实 Request 出牌、能力进入 Removed 后仍触发；消耗牌的相反升级状态不影响能力值 |
| `MixedUpgradeStacking` | 同一 Status 实例与序号保留，无惧疼痛 `3+4=7`、黑暗之拥 `1+1=2` |
| `PersistsAcrossTurnAndClearsOnRestart` | 真实回合请求后继续反应，StartBattle 清空状态与旧 Removed |
| `FixedBlockIgnoresDexterity` | 敏捷 5 下无惧疼痛叠加 `6 / 7` 不增加；普通防御的预览和结算均为 10 |

另补 `Effects.ReactionModifierPolicy`，覆盖固定格挡策略冻结、固定零值、默认零值受修饰及普通入口隔离。
最终聚焦 **20／20 通过**；构建、一次 RHI 警告及早期夹具修正见 [Validation](Validation.md#2026-11-12-wave-1d-第-4-步内容及-mcp-pie)。

生产地图 `/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel` 中，由 MCP 实际拖拽出牌、鼠标结束回合、读取日志并观察截图：

| 场景 | 实际结果 |
| --- | --- |
| 无惧疼痛最终版 | 基础／升级卡面显示 3／4；合并为 7，敏捷 5 时消耗仍得 7，防御另得 10；下回合仍得 7；重开无旧状态 |
| 黑暗之拥基础／升级 | 费用 2／1，每次真实消耗各抽 1；卡面、图标和提示已观察；下回合继续抽牌，重开清空 |
| 卡牌离场及操作恢复 | 日志确认能力进入 Removed、盛怒进入 Exhaust；后续拖拽与鼠标结束回合可用，稳定画面无残留牌 |
| 连续动画观感 | 截图只能证明采样时刻；工具无连续录屏接口，本机窗口录屏得到黑屏，保留以下用户检查 |

证据和精确卡组见 [第 4 步验收记录](references/wave1d/step4/README.md)。临时地图配置已恢复，任务 PIE／observer／编辑器均已退出。
第 4 步当时独立本地提交，不 push；第 5 步结果见第 13 节，最终补验与封板见第 14 节。

### 原 USER ACTION REQUIRED — 连续动画观感（已关闭）

仅需补看卡牌离场与反应抽牌的全过程是否出现闪回、重复牌或中断；数值、卡面和输入链无需重验。
未覆盖原因、验证版本、完整资产路径、固定卡组、操作与通过条件见 [具体步骤](references/wave1d/step4/README.md#待用户检查连续动画观感)。
当时未取得完整过程证据，保持待验；2026-11-13 已由 MCP 操作及连续录像补验通过，见第 14 节。

## 12. 能力数值总规则补充

用户明确能力效果不受力量、敏捷、脆弱等外部数值修饰；无惧疼痛保留固定格挡配置。
根 `AGENTS.md` 和 `Architecture.md` 已记录总规则。本批运行时代码及资产与 `b4dd547` 一致。
补充 `FixedBlockIgnoresExternalModifiers`，真实卡牌基础／升级叠加在敏捷 5 与脆弱 1 并存时仍获得 6／7 格挡，普通防御为 7。
规定工程生成、构建和 MCP 聚焦 3／3 通过，详见 [Validation](Validation.md#2026-11-12-能力牌数值规则与补充回归)。
规则批完成后接续第 5 步，结果见下节；第 6 步结果见第 14 节。

## 13. 第 5 步组合验收结果

新增六项 Integration 测试覆盖双能力稳定顺序、Burning Pact／Warcry、固定多选集合、抽牌边界、遗物队尾、G6 和 G9。
六项均通过，三项相关回归通过；复用未受后续测试调整影响的结果。工程生成及最终 Development Editor Win64 构建通过。

MCP 已在生产地图完成双能力与选择链、空牌库、跨洗牌、满手牌、日晷阈值／算盘、多选并行采样、G9 排队与结束回合，以及播放中 Skip 后恢复出牌。
只新增测试及证据，运行时代码、生产资产未改。地图临时配置恢复，任务 PIE／observer／编辑器退出。

**当时保留的 USER ACTION REQUIRED**：确认／结束按钮的真实鼠标点击、连续动画观感。MCP 当次会话按钮单击未提交，Enter 路径已完成；连续采样尚需完整过程观察。
配置、证据与中文操作步骤统一在[第 5 步验收记录](references/wave1d/step5/README.md#user-action-required--鼠标按钮与连续动画)，并合并覆盖第 4 步保留的观感门槛。
本批完成独立本地提交，不 push；上述待办已在第 6 步补验关闭。

## 14. 第 6 步汇总与封板

2026-11-13，`main`，实现及最终生产 PIE HEAD 为 `edbb11eab71f2bd0494b82d9a670bd127b4fcdca`。
构建配置为 UE 5.8 `Development Editor | Win64`；最新规定生成／最终构建通过，已有有效自动化、资产保存重载及 PIE 证据按受影响范围复用。

本次 MCP 补验鼠标确认、鼠标结束回合、两张能力离场、Burning Pact／Warcry、洗牌和多选穿插抽牌。
通过现有 FFmpeg `gfxcapture` 取得覆盖操作前至恢复后的连续录像，并核对状态、身份、日志及移动过程；第 4／5 步原有工具缺口全部关闭。
临时地图、选择数与后台节流配置恢复，任务 PIE／observer／编辑器退出；生产代码和资产未改。

用户已确认的能力固定收益、累计描述、组合描述和 Status 队首／Relic 队尾均保留。本轮无新增用户观感回执，无剩余 `USER ACTION REQUIRED`。
精确版本、测试范围、录像、状态和用户反馈汇总见[封板记录](references/wave1d/step6/README.md)。

**Wave 1D COMPLETE／VALIDATED／SEALED。** 本批独立本地封板 commit，不 push；Sentinel、Card Trigger Source 及其他独立机制不随本次封板展开。
