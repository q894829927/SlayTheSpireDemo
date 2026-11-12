# 后续卡牌扩展：Effect 与持续反应组合设计修订

日期：**2026-11-12**。核对分支：**main**。实现基线：**ab987bf**。

状态：**普通出牌构建失败返回、Trigger＋Effects 自动描述均已实现并完成本批验收，其余扩展等待确认。**

最小实现采用 bool＋动作数组：true 表示成功（允许合法空输出），false 表示构建失败；不新增三态枚举。
普通构建返回批已完成，见 [验收记录](Validation.md#2026-11-12-普通出牌构建失败返回)。本批实施第 5.2 节的能力组合描述；反应入口、Dispatcher、ActionQueue、选择核心和 StatusContainer 保持。

## 1. 适用范围与既有契约

本修订补充后续卡牌扩展的构建结果、持续能力组合、数值修饰、反应批次和验收要求。以下专门契约继续负责已实现行为；本文用“现有”与“待实现”区分能力边界。

| 主题 | 专门依据 | 本轮处理 |
| --- | --- | --- |
| 普通升级 | [普通升级最终模型](CardUpgradeSTSStyleRefactor.md) | 保留单一 CardData、单一 Effects 数组、显式基础／升级字段、唯一 bUpgraded |
| 消耗后能力 | [Wave 1D](CardExpansionWave1DReactiveExhaustPowers.md) | 保留真实消耗事件、数值冻结、精确 Status 身份和组合执行 |
| 遗物组合 | [Phase 7E 实施](Phase7EImplementation.md) | 保留独立 RelicEffect 入口、计数及预构建奖励 |
| 事件反应时序 | [G9 时序修订](QueuedCardPlayAndRelicTimingAmendment.md)、[G9-B 收口](G9BClosure.md) | 保留 Status 队首、Relic 队尾 |
| 选择与续接 | [选择能力](CardExpansionWave1CSelectionPrimitive.md)、[选择执行约束](CardSelectionRefactorConstraints.md) | 保留现有 SelectionResult、Resolver 和续接接口 |
| 文案与预览 | [自动卡牌描述](AutomaticCardDescriptions.md) | 复用 Effect 本地化、独立参数及冻结显示，补充持续规则描述方案 |
| 验收执行 | [验证执行规则](ValidationExecutionPolicy.md) | 按改动验证，PIE 优先 MCP，复用未失效证据 |

### 1.1 本轮时序冲突的处理

最初评审要求“Status 和 Relic 均先于当前事件后的卡牌效果执行”，与当前代码及 G9 已封板时序冲突。用户已明确回复：**“保留当前时序：Status 队首、Relic 队尾，修正本轮对应表述。”** 本修订按此确认执行。

当前使用同一个 ActionQueue 的两端；Dispatcher 内的 DeferredRelicBatch 是本次同步构建的局部数组。本轮不增加独立遗物延迟队列或新的阶段系统。

## 2. 职责与实现选择

卡牌负责组合规则，Effect 解析配置并构建 Action，Action 通过权威对象提交结算，运行时对象保存状态。共享 CardData、StatusDefinition、Trigger 和 Effect 定义在运行时保持只读。

| 需求 | 组合方式 |
| --- | --- |
| 独立效果按顺序发生 | 有序 Effects 数组，例如 Damage → Draw |
| 前序实际结果决定后续效果 | 精确 CommitResult → 类型明确的 Continuation → Actions |
| 持续响应已发生的事实 | Status／Relic 运行时来源 → Trigger → Effects → Actions |
| 修改本次伤害或格挡数值 | 对应 typed Spec 和数值修饰策略 |
| 选择当前手牌后消耗或置顶 | 沿用现有选择及其 SelectionResult 续接 |

CardEffect、Status 反应效果、RelicEffect 可保留各自入口，共用底层 Action。只传构建所需的明确输入，不伪造 CardInstance，不建立万能 Effect Context、Result Bus 或任意键值状态袋。底层 Action 不判断具体 CardId、StatusId、RelicId。

不重构现有选择系统、ActionQueue 或 StatusContainer。新增参数与结果出口只服务本轮已明确的构建和组合需要，不扩展 Card Trigger Source、Sentinel、多敌或其他独立机制。

## 3. Effect 构建结果与整牌提交边界

### 3.1 三种结果

下表定义构建结果的三种语义。实现继续使用 bool＋动作数组，不要求统一返回枚举或上下文类型。

| 结果 | 含义 | 输出约束 |
| --- | --- | --- |
| Built | 合法构建了一个或多个 Action | 所有新增 Action 均通过必要验证 |
| NoOp | 配置及依赖合法，本次无需产生 Action | 新增输出为空 |
| Failed | 配置、所需 Gameplay 依赖或动作构建错误 | 丢弃本次局部输出，不向调用方留下半批动作 |

Built 对应 true＋非空新增输出，NoOp 对应 true＋空新增输出，Failed 对应 false。普通 BuildActions 本批由 void 改为 bool，在实际失败处分支返回 false；PlayCardAction 记录卡牌、Effect 索引与对象并结束本次请求。既有反应入口保持原接口。

| 情况 | 构建结果或执行处理 |
| --- | --- |
| 合法 Draw(0) | NoOp，后续独立效果保留 |
| 合法 Block(0) | Built，保留现有格挡 Action 和管线；正常策略可受修饰，固定策略仍为零 |
| 缺失所需 Deck／Owner、负配置、不支持的反应入口 | Failed，零数值也不能掩盖这些错误 |
| 正数抽牌构建时手满或暂时无牌 | Built，实际容量与牌堆在执行时处理 |
| 执行时目标失效、无牌可抽 | 沿用相应 Action 的结束／跳过规则，不追溯为构建失败 |
| 没有 Presentation writer | Gameplay 依赖仍可合法，不作为 Failed 原因 |

空 Effects 配置是否有效仍由对应定义的既有资产契约决定。一个非空列表可以全部返回 NoOp；NoOp 不自动豁免费用，也不替代原有出牌合法性和清理规则。

### 3.2 整张卡牌先构建，后支付和移区

完整设计目标如下；本批落实普通 Effect 的成功／失败返回和提交前拒绝，不扩展队列校验接口：

1. 读取本次出牌身份、目标、基础／升级配置，校验必要的静态配置与 Gameplay 依赖。
2. 按 Effects 顺序在局部构建，收集 Built，接受明确的 NoOp；任一 Failed 拒绝整张牌。
3. 加入正常清理动作，对完整批次做必要验证，包括对象有效、未完成、归属 Queue、动作唯一及没有重复调度。
4. 全部通过后，才进入现有区域提交与费用支付流程，随后整体入队。

构建失败时，能量、卡牌区域和手牌顺序不变，不产生本次出牌的已提交记录，不留下前几个 Effect 的待执行动作。提交后的框架入队失败继续遵循现有 ResolutionFault 处理。

这里的“完成构建”包括建立延后执行的选择、动态查询或结果依赖动作，并验证其配置；不提前执行这些动作，也不提前生成尚未知晓的选择结果或 CommitResult。依赖实际结果的子批次在结果产生后构建并验证。

**现有能力：** PlayCardAction 在 Hand → PlayArea 及费用提交之前调用所有 Effect 并检查已返回的动作。本批补齐返回值判断：任一普通 Effect 返回 false 时，整牌直接结束，之前构建的局部动作不会入队，能量和区域保持。

**后续目标：** 提交前对完整清理批次和跨 Effect 重复动作的统一检查未在本批扩展；当前仍复用既有前置检查及 Queue 入队验证。若以后实施该目标，复用已有规则，保持队列执行与排序不变。

## 4. Status 组合配置

| 对象 | 职责 |
| --- | --- |
| StatusDefinition（当前 UStatusData） | 不可变身份、名称、显示资源、Triggers 及已有 Modifiers 配置 |
| Trigger | 匹配真实事件，确认所属战斗和来源资格，冻结本次反应输入，构建完整效果列表 |
| Effects 数组 | 定义收益及顺序，分别解析参数并构建可复用 Action |
| StatusInstance | 保存 Owner、Amount、RuntimeSequence 等状态；StatusContainer 负责成员身份与合并 |
| ApplyStatusCardEffect | 根据能力牌本次基础／升级配置构建施加动作，不承担持续监听 |

配置示例：

| 能力 | 卡牌施加配置 | 持续 Status 的组合 | 重复施加 |
| --- | --- | --- | --- |
| 无惧疼痛 | Amount 基础 3／升级 4；费用 1／1 | CardExhausted → GainBlock，当前每累计单位提供 1 固定格挡 | 基础加升级合并为 Amount=7，一次消耗获得 7 格挡 |
| 黑暗之拥 | Amount 基础 1／升级 1；费用 2／1 | CardExhausted → Draw，当前每累计单位抽 1 张 | 两次施加合并为 Amount=2，一次消耗请求抽 2 张 |

两者使用相同事件和可复用 Trigger，差异由 Effects 配置表达。真实消耗提交后才发出事件；普通弃牌、Removed 和失败消耗不触发。卡牌离场后，持续规则由 Status 持有，战斗重开按现有生命周期清理。

升级在施加能力时解析；反应不读取被消耗牌或原能力牌的升级状态。重复施加保留现有实例和 RuntimeSequence，移除后重建获得新身份。保留现有 StatusContainer 合并规则。

当前反应量为明确的每层系数乘事件触发时冻结的 Amount。该模型覆盖本轮两张牌；不同效果需要独立累计参数、计数或期限时，再针对实际卡牌设计，当前不扩展运行状态容器。

## 5. 数值修饰、描述和预览

### 5.1 格挡与伤害的明确策略

以下是数值策略的语义约束，字段形式在后续实现时按现有 typed Spec 落地。

| 策略 | 格挡操作 | 伤害操作 |
| --- | --- | --- |
| 正常修饰 | 基础值经过现有 Block modifiers，如敏捷、脆弱 | 基础值按伤害种类经过现有 Damage modifiers，如力量、虚弱、易伤 |
| 固定收益 | 使用配置与自身累计量解析的值，跳过外部数值修饰 | 使用配置与自身累计量解析的值，跳过外部数值修饰 |

两种策略都保留目标检查、数值合法范围、权威提交及显示身份。固定伤害不自动改变伤害种类、格挡吸收或转换成失去生命；这些仍遵守具体操作契约。

能力牌自身效果及其持续反应按既定总规则使用固定收益。普通攻击／技能保留原策略，不因复用同一个 Action 改变规则。其他 Status 或 Relic 沿用各自配置，不把能力牌规则未经授权推广到所有来源。

**现有能力：** BlockSpec 已有 bApplyModifiers，GainBlockCardEffect 的反应可配置 bReactionAffectedByModifiers；无惧疼痛已使用固定格挡。

**待实现：** 普通出牌格挡入口仍固定启用修饰；DamageSpec 尚无对应的固定策略，DamageCardEffect 也未开放反应入口。后续采用这些入口实现能力收益前，应补齐对应策略及预览。DamageKind 继续表达伤害种类，数值修饰策略单独明确。

### 5.2 数值解析与文案使用同一语义

配置／升级／冻结 Amount → Effect 内明确的数值解析 → 带修饰策略的 typed Spec → 执行或只读预览。

实际执行、卡牌描述和预览复用数值解析及修饰策略。普通受修饰数值仍在 Action 执行时解析当前修饰；预览使用当前可知状态。固定反应冻结自身收益，执行时继续检查手牌空间、目标状态等条件。预览不承诺未来可变状态，不执行 Action 或修改共享定义。

持续能力描述由 Trigger 的条件与各 Effect 的效果片段按配置组合；同一个 Effect 的描述读取自己的反应系数，不能直接把 Status Amount 当作收益。保留本地化 FText、每个 Effect 的独立参数和现有冻结 DTO。

| 位置 | 无惧疼痛 | 黑暗之拥 |
| --- | --- | --- |
| 基础／升级卡面 | 每消耗一张牌，获得 3／4 格挡。 | 每消耗一张牌，抽 1 张牌。 |
| 状态说明 | 展示累计格挡收益 n | 展示累计抽牌数量 n |
| 多效果配置示例 | 消耗后 → 获得 n 格挡 → 抽 m 张牌 | 描述与执行保持同一效果顺序 |

表中的 3／4 表示两种卡面分别显示对应值。卡面展示本次施加的能力，状态说明展示当前累计能力。普通施加力量等效果保留已有施加状态句式。

本批实现：StatusData 增加默认关闭的自动描述模式；ApplyStatus 调用 Status 的组合接口，卡面传入本次施加量，状态提示传入累计量。Trigger 提供条件并按 Effects 顺序连接收益片段；Draw／Block 的描述与反应构建共用系数乘累计量的计算。两张能力迁移到自动模式，沿用现有 FText、卡面解析和冻结 DTO。具体文本及作者操作见 [自动卡牌描述](AutomaticCardDescriptions.md)。

## 6. 反应批次原子性与现有 Dispatcher 对照

### 6.1 原子性按层界定

| 层级 | 约束 |
| --- | --- |
| 单个 Effect | Built 输出完整动作；NoOp 无新增动作；Failed 无局部泄漏 |
| 单个 Trigger 的 Effects | 所有效果完成构建并通过整体验证后，才向 Dispatcher 发布该来源的 LocalBatch |
| 同一事件的有效来源集合 | 收集与排序完成后，对聚合后的动作进行最终校验，一次整体入队 |
| 反应开始 | 复核精确来源身份和当前战斗，失效来源整批跳过 |
| Action 执行 | 按各操作检查实时条件并提交，已完成收益保留 |

“整体入队”指动作批次的提交边界。沿用现有单 Trigger 失败剔除、其他有效 Trigger 继续的规则，不将其改成任一来源失败就取消整个事件。构建、验证或入队都不直接发放收益，不建立多次 Gameplay commit 的回滚事务。

### 6.2 当前代码已经提供的能力

依据 [Dispatcher](../Source/SlayTheSpireDemo/Events/BattleEventDispatcher.cpp)、[Queue](../Source/SlayTheSpireDemo/Actions/BattleActionQueue.cpp) 及 Wave 1D 核对：

1. Dispatcher 在同步分发内收集来源，按 Priority → RuntimeSequence → LocalTriggerIndex 排序。
2. 每个 Trigger 构建一个 LocalBatch；ValidateLocalReactionBatch 检查对象有效、未完成、目标 Queue Outer 和局部唯一性。非法 LocalBatch 被整体丢弃，其余来源继续。
3. 有效 LocalBatch 分别追加到 Status 队首数组与 Relic 队尾数组，循环内不入队。
4. AddBatchesToFrontAndBackPreserveOrder 先合并两端候选，统一检查跨批次重复、已在执行／等待的动作及 Queue 状态；全部通过后才修改队列，最终插入失败请求 ResolutionFault。
5. Wave 1D Trigger 已在私有数组完成所有 Effect 构建与校验，再发布一个 ExecuteStatusReactionAction；其中间效果失败不会留下前半批收益。
6. ExecuteStatusReactionAction 在开始前校验精确 Status、Definition、RuntimeSequence、Owner、当前 Battle 的 Deck／Queue 和容器成员资格。通过后整体接纳子动作，不逐项重新取层数。
7. 遗物组合也预构建奖励；AdvanceRelicCounterAction 验证精确遗物仍在所属容器、Queue 与 Outer 一致，阈值奖励先整体入队，再提交计数重置。

现有实现已包含逐个 LocalBatch 验证及最终聚合验证、整体入队；后续改进集中在构建结果传播与来源边界。

### 6.3 后续需要补齐的部分

- 普通 Effect 本批已补 bool 返回；反应 Effect／RelicEffect 继续使用 bool，Trigger 的 BuildReactions 继续使用 void。Dispatcher 的空 LocalBatch 含义与既有失败剔除策略保持，不为统一接口迁移返回类型。
- 将单来源完整构建的要求落实到新增或迁移的入口。仅检查已返回 Action 的结构，无法识别一个 builder 在内部失败前已经追加的合法半批动作。
- 对新来源按自身身份模型补齐开始前校验。不能将 Wave 1D Status 的精确校验直接视为所有来源已具备；遗物当前计数 Action 没有同等的已冻结 Owner／当前权威 Battle Queue 复核。按真实需要补窄边界，不统一重构来源系统。
- 保留来源失效的正常跳过与配置 Failed 的区别；不把过期来源当作新的有效来源，不缓存事件／同步上下文引用，继续使用已有 GC 安全持有方式。
- 保留遗物计数 Trigger 当前“奖励聚合为空时不创建计数动作”的契约。有效子效果全部返回 NoOp 时，该次反应为 NoOp，不推进计数；必填配置缺失仍为 Failed。

### 6.4 失败处理

| 发生位置 | 处理 |
| --- | --- |
| 整牌预构建 Failed | 拒绝本次出牌，不支付、不移区、不提交该牌动作 |
| 单 Trigger 配置／构建／局部验证失败 | 丢弃该来源完整反应，记录可定位原因，其他有效来源继续 |
| 合法 NoOp | 保留成功语义，后续独立效果继续 |
| 聚合后的最终 Queue 插入失败 | 不插入任何一端，请求现有 ResolutionFault |
| 来源开始前已失效 | 跳过该来源整批，正常结束 |
| 已接纳依赖批次插入失败 | 沿用框架 ResolutionFault，不继续派发失败路径的后续事件 |
| Presentation 缺失或失败 | 沿用显示降级，不取消 Gameplay 或请求 Gameplay ResolutionFault |

## 7. Continuation 与事件顺序

新增业务 Continuation 只用于后续效果依赖前序 Action 的实际 CommitResult，例如按成功消耗数量结算、按实际生命伤害治疗、按本次击杀结果增加生命上限。它保持类型明确、局部、配置只读，只构建依赖动作。

普通独立 Effects 使用有序列表。Burning Pact 的固定抽牌可跟在 SelectExhaust 效果之后；Draw 不需要知道 Exhaust 内部结果。只有需求明确依赖“实际成功消耗数量”等结果时，才引入对应的结果续接。

**既有选择接口的术语边界：** 当前 UAuthoredContinuation 消费已验证的 SelectionResult，属于已实现的选择协议；SelectionResult 不改称 CommitResult，也不因此重构 Resolver 或重命名既有类。本节收紧的是新增结果依赖设计，既有选择续接按其专门契约保留。已有 Draw／Shuffle 的剩余抽牌链同样保留。

依赖批次在当前 Action 结束前入队。若同一次提交同时产生依赖动作与事件，继续按现有方式先排好依赖动作，再分发真实事件，使 Status 队首反应先执行，Relic 进入当前卡牌后方。

当前可观察顺序：

    提交真实消耗
    → 本次 Status 反应链
    → 当前卡牌的后续 Effects／Continuation 与清理
    → 排在队尾的遗物反应
    → 下一张玩家卡牌

Status／Relic 候选保持相同稳定排序键，各自队列端保留排序后的相对次序；不增加按来源类别划分的新排序阶段。嵌套事件、队首深度优先、G9 输入提交边界继续遵守现有契约。Gameplay 不等待动画，Action 不推进 Queue。

## 8. 后续实施的针对性验收

下列为整体设计的验收范围。当前最小批覆盖普通构建失败、合法空操作及受影响回归，实际结果见 Validation；其余条目在相关后续批次实施时验收，复用未失效证据。

| 场景 | 通过条件 |
| --- | --- |
| 基础／升级及多层 Status | 无惧疼痛 3+4=7，黑暗之拥 1+1=2；合并不新增重复监听，卡面与累计说明各自正确 |
| 多个反应源 | 每个合格来源每次响应一次；稳定键决定同端顺序；Status 队首、Relic 队尾保持 |
| 连续和多选消耗 | 每次真实提交触发一次；确认的 A/B 不因抽入 C 而扩大；后续选择与清理不重复 |
| 非消耗路径 | 普通弃牌、Removed、失败消耗均不产生消耗收益 |
| 来源失效 | 移除、同名重建、战斗重开或 Owner 失效后，旧待执行反应无收益；覆盖相关 GC 边界 |
| 数值冻结 | 触发时 Amount=7，入队后同实例累计为 10；原反应用 7，下次事件用 10，不读取被消耗牌的升级位 |
| 修饰策略 | 普通格挡／伤害保持既有修饰；能力固定收益在相关外部修饰存在时数值不变；执行与预览选同一策略 |
| 整牌配置失败 | 前一个 Effect Built、中间 Effect Failed 时，能量、区域、顺序及待执行队列无本次部分提交 |
| 合法空操作 | Draw(0) 为 NoOp 且不阻断后续；Block(0) 仍 Built；空输出不能遮蔽缺失依赖 |
| 单来源反应失败 | 中间 Effect Failed 丢弃整个来源反应；其他有效来源按既有规则继续 |
| 聚合验证失败 | 跨 LocalBatch 重复动作或重复调度时，两端均不插入半批，遵循框架失败处理 |
| 效果顺序与续接 | Block → Draw、Draw → Block 均按配置完成；结果依赖使用实际 CommitResult，普通独立列表不增加续接 |
| 描述与实际收益 | 反应系数改为非 1 值时，卡面、状态说明、预览和实际收益一致；重复 Effect 参数互不覆盖 |
| 资产与 Native PIE | 保存重载后规则不变；生产地图中检查卡面、状态说明及相关操作恢复；无 Presentation 时 Gameplay 仍完成 |

代码实施时按项目规定生成工程、构建并运行受影响 Automation。需要 PIE 时，优先通过 MCP 检查 /Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel；工具无法覆盖的项目按验证执行规则提供具体中文步骤和预期。

## 9. 本轮结论与待确认状态

- 时序冲突已由用户确认解决：保留 Status 队首、Relic 队尾。
- 选择系统、ActionQueue、StatusContainer、单一 Effects 和普通升级模型保持既有职责及行为。
- 普通出牌的失败传播按用户确认的 bool 最小方案实施；合法零数量操作保留，反应入口及队列行为未改。
- Trigger＋Effects 组合描述本批实现及验收完成，见 [Validation](Validation.md#2026-11-12-能力牌-triggereffects-自动描述)；完整整牌批次验证及数值策略扩展继续等待对应实施授权。
