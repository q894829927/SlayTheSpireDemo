# 整体架构说明

G9 A–F 已 COMPLETE／VALIDATED／SEALED。Native 启动默认开启缓冲输入、
D1 去向和 D2 入场，各自保留运行时关闭和 Blocking 回退；证据与当前
契约见 [G9-F 封板](SelectionPresentationG9FSeal.md)。以下各阶段说明
解释已交付的职责边界，不表示尚待实施。

G9-E 将即时输入退役与就绪消费分开。清理待执行输入同步更新 Native
草稿、指针牌和手势表面；有效 Session 失效只复核精确凭据，实际绑定
退出清空待执行请求。无旧 Session 的 DirectBaseline 普通 Ready 保留
合法的同回合 FIFO／EndTurn；通知本身不消费队列或推进 Gameplay。
模型／Controller 替换先解绑，退役 tracked 播放、计时器和私有视觉，再
安装新所有者；过渡期间拒绝输入，绑定 generation 让较新重入模型优先。
跨回调强引用保证 GC 存续，旧回调不能修改新表面。Blocking 完成按精确
播放 token 查找唯一 job，再校验视觉 generation；IncomingHandAttachment
是唯一抽牌附着对象，必要 Blocking 渲染器仍保留。

G9-D2 是已验收并默认开启的 Native 入场事务。Controller 使用共享纯
reducer 在候选副本上证明当前封存 Envelope 的后续历史和同一次出牌的
唯一受支持去向，预检不提前提交。准入同时要求 D1 和 D2 开启；隐藏的
准备 job 冻结来源姿态和完整路径，正式 CardPlayed 与去向收据同时安装
后发布，只有精确已提交收据授权激活。准备失败保留 Blocking，提交后
视觉失败不重放历史；关闭或视觉丢失后去向仍在正式游标消费必要关联。
提前去向由入场 job 保存，入场结束后带剩余时间连续接尾部；私有时钟
不完成 Controller 或提交输入。新正式 Hand 优先于同 RuntimeId 旧视觉。

G9-D1 去向尾部是独立、已验收后 Native 默认开启的策略，保留运行时关闭。
Controller 对复制的封存记录及候选快照／生命周期做证明，准备有界视觉
收据，正式候选同时安装后
才发布；只有当前已提交的收据可以授权激活，准备或过期收据不能启动演出。
发布／激活重入复核准确游标、Widget 和 Session，提交后失败只删除视觉。
事务跨回调固定 Controller／Widget 的 GC 存续，不持有可能被回调释放的
Envelope 内部引用。

Native 尾部复用 C 的 GC 安全 job，冻结归一化端点并独立计时，没有 Blocking
timer、完成回执、输入债务或 Gameplay 请求。同 RuntimeId 正常抽回时，新
正式 Hand 优先；Selection 临时隐藏不控制已解耦尾部。关闭清理尾部／准备
及待执行输入，不替换 Session／回合权限或删除必要的正式关联。Skip／恢复
即使没有活动 Blocking unit，也清理留存视觉。仅开启 D1 时入场仍 Blocking；
通过 D2 准入证明后才独立演出入场。

G9-C Native 已打出卡牌使用 HUD 持有、不可交互的 DetachedCardVFXHost。
每个 GC 安全 job 保存冻结 Widget、准确出牌发生与独立视觉 generation、
绑定／表面身份、几何、时间及阶段。Blocking 完成仍同时核对当前记录和
视觉 token；动画 Tick 不提交历史、不请求 Gameplay。相同 RuntimeId 的
新正式 Hand 所有者即使禁止输入，也立即退役旧视觉。Session 失效、Skip／
恢复和销毁清理私有 job。准备容量为 32，不产生正式副作用；资源不足保留
既有 Native Blocking 回退，Controller 历史／生命周期无效时不得回退。
无 Controller 的独立 renderer 测试保留 R8 契约；D1／D2 时序在后续已验收
阶段启用。

G9-C 卡牌历史由一个原子的纯 reducer 处理正式 Blocking 提交、单记录和
Group 预检。Controller 保存准确的未完成出牌发生；正常 Envelope 完成保留
跨强制选择继续的关联，去向只消费一次。视觉丢失不消费关联，恢复在发布
前清理被折叠的关联，generation 不复用。

通过验收的 Native 启动默认开启修订后的 G9-B 缓冲输入。运行时关闭仍使用
G8-B 回退；通用／测试 Base HUD 保持显式启用。启用证据见 `G9BClosure.md`。

2026-10-06 最新输入澄清：结束回合先验权，保留此前已确认命令与忙碌重试，
按原顺序完成后结束一次；禁止后续追加，只取消未确认草稿和 FastInput。
已提交的回合凭据在 Pending 清理后继续保留，阻止旧历史演出期间预订未来
回合的命令；只有不同的玩家回合已经显示追平并正常就绪，才开放新输入。
达到该精确边界时由既有输入评估正式退役旧凭据一次，后续卡牌进入播放
不能使旧阻断重新生效。第二／第三回合回归见 `G9NextTurnInputFenceFix.md`。
任意普通卡牌选中时，包括攻击瞄准，都抑制其他牌的抬升／放大，保留原
鼠标命中切换，不改变槽位或基础布局。
详见 `NativeInputHoverAndEndTurnRevision.md`。

Native 卡牌点击与长按共用一次按下请求：正式指针卡牌转发原生预览按下及
回执，由 HUD 立即捕获；攻击／强制选牌继续按钮 OnPressed。捕获不等待下一
次 Slate 布局，移动不重复捕获，按钮松开不再次选牌。
HUD 拥有精确的指针持牌手势：拖出当前手牌区松开可确认一次，区内松开
继续跟随；单体攻击只在手牌区抬升／瞄准。仍走既有选牌／排队协议，不
增加长按计时器或 Tick 请求。本批验收见 `NativeCardDragRelease.md`。

G9-B 修订后的输入由 HUD 唯一仲裁器持有草稿、已确认 FIFO 和结束回合标记。
播放期间的目标交互只使用冻结显示；追平后的 ViewModel 入口解析当前绑定并
请求 Gameplay。Revision 记录来源，Battle、回合 serial、Session 与 generation
负责身份隔离。强制选择和破坏性显示／生命周期边界清空待执行输入；Tick 不提交。

TurnEndDiscard 使用 Action 局部显式元数据，在结束回合时冻结完整 Hand 顺序。
共享 Controller／Base／卡牌转场支持 Hand 来源，不创建 Selection 生命周期。
所有视觉先准备再同时启动，分别从冻结扇形几何出发，保留 Hidden、禁用输入的
历史槽位。Controller 按精确已提交 Group 记录抑制未来成员重现，reducer 仍逐条
按历史顺序提交。几何、元数据或干扰预检失败则串行降级；取消、超时和关闭
在最终快照恢复前清理全部视觉，不触发 Gameplay fault。Native 使用现有 G9 开关。

遗物时序修订：Status 反应进入 ActionQueue 队首，Relic 事件反应进入队尾，
两端批次一并原子预检。卡牌 continuation 保持依赖顺序；遗物实际收益在当前
卡牌效果与去向之后结算。后续玩家出牌在当前卡牌、遗物和 Blocking 播放完成前
留在输入 FIFO，不进入 ActionQueue。此规则取代 Relic 先于 RetryDraw 的旧约定；
pre-commit Modifier 不变。详见 `QueuedCardPlayAndRelicTimingAmendment.md`。

Native HUD 通知进入一个不可覆盖的 C++ 调度入口，派生类通过受限钩子处理绑定、生命周期与 Selection 表面。HUD 私有维护 GC 安全的 `(BattleId, RuntimeId)` 注册表，先准备完整冻结 Hand，再串行提交成员与顺序；嵌套通知合并处理。抽牌只有一个临时附着项，必须同时满足精确播放 token、HUD 表面 generation、冻结身份与索引，且视觉完成和正式历史均已到达，才能接管同一个 Widget 并恢复请求绑定。

`UBattleHandFanPanel` 使用专用 Hand Slot 与私有 Slate `SPanel`，在首次布局中根据当前分配尺寸和冻结序号计算基础几何，按显式绘制层级、冻结序号排序。仍附着 Hand 的移动卡牌以精确 token 保护基础几何，其余卡牌随视口变化正常布局；悬停只更新可见、Hand 所有者卡牌的变换与绘制层级。布局不依赖 Tick 或标脏后的补救。动画完成后，精确完成回执仍归 tracked playback 所有，直到正式转发或取消边界将它退役；抽牌附着接管与保留 PlayArea 视觉清理覆盖这个延迟完成窗口。迁移与实际验证记录见 [Native Hand 重构](NativeHandStructureRefactor.md)。

本文是 [`Architecture.md`](Architecture.md) 的中文同步版，用于描述项目的持久化整体架构。目录级 `AGENTS.md` 文件定义具体实现规则。已封存的 UI-A2 契约记录在 Phase 6UI-A2 系列文档中；当前阶段状态以 `docs/DevelopmentPhases.md` 为准，当前 Native UI 细节以 `docs/Phase6UIA2NNativeHUDRefactor.md` 和 `docs/WBPSavedBlueprintSnapshot.md` 为准，当前选牌表现细节以 `SelectionPresentationG*` 和选牌约束文档为准。较早的 A2 实现/验证文件保留阶段证据，不应被当作当前待办。架构变更时应同步维护中英文两份说明，代码类名、函数名、结构体名和资源路径保持英文原文。

## 当前 Hand 选牌执行

统一的选牌契约定义在 `docs/CardSelectionRefactorConstraints.md`。Effect 组合运行时 `CandidateSource`、数量/模式/取消意图以及作者定义的 `Continuation`。一个共享的延迟 Action 会在 Execute 时捕获权威的 Hand 顺序。Player 模式接收显式注入的交互边界能力，推进决策 revision，封存已经提交的前缀，并在进入 pending Selection 前重新绑定剩余尾部。Random 模式使用同样的捕获机制，但不创建 pending request 或 interactive segment，从而保留规范结果顺序和权威 RNG 消耗。

每一次真实的 Player 决策都对应一个独立的 `(BattleId, StateRevision)` 显示边界，包括连续做出相同选择的情况。Recorded UI 只会在精确追上冻结状态时暴露候选项；no-history 模式则发布匹配的冻结基线，不带历史记录。`PresentationUnavailable` 保留 Gameplay 必须完成的选择，同时维持现有的禁用输入/错误展示面。无效提交会保持一个有效 request 处于 pending 状态；内部 dependency、`BeginSelection`、`Continuation` 或 insertion 失败遵循 Gameplay 框架的 fault policy。Action 负责插入依赖批次并插入 Finish；候选项和 Continuation 都不得驱动 Queue 前进。

### Native 已选卡牌的视觉归属（G5）

生产 Selection 使用一个持久存在的 Canvas-root `SelectionArea` Overlay。每个已选 `RuntimeId` 在其中拥有一个对应的、基于冻结数据的可见对象；它在历史 Hand Widget 中的对象仍作为禁用输入的 Hidden 结构槽位保留。Confirm 会保留 `SelectionArea` 对象及其位置，然后由 G4 SingleRecord 将同一个对象重新挂载到 transition surface。Hand reconciliation 不负责定位或重新创建已经确认的视觉对象。安全的 Group 同时播放已在 G6 完成。

ViewModel 在提交被接受后提交 Confirm，在该事务期间暂存重入产生的 snapshots/outcomes，并准备精确的 G1 recorded/direct receipts。一个 Native HUD 会在公开 ownership 或 snapshot 通知之前同步受影响的 surface；外部 multicast 的注册顺序不影响结果。在更新的 Ready edge 上找不到 correlation 时，执行明确的、仅 UI 的 unavailable recovery；它不会伪造 completion watermark，也不会生成 Gameplay fault。

范围和验收记录在 `docs/SelectionPresentationG5Execution.md` 与 `docs/SelectionPresentationG6Execution.md`。

## 1. Battle 执行

```text
CardData / CardInstance
→ CardEffect
→ BattleAction
→ BattleActionQueue
→ typed Operation Spec
→ Modifier Pipeline
→ Commit
→ BattleEvent
→ Trigger collection
→ Reaction BattleActions
→ BattleActionQueue
```

`BattleStateMachine` 控制宏观回合流程。`BattleActionQueue` 控制确定性的执行顺序。Modifier 在 commit 前修改 operation。Event 描述 commit 之后已经发生的事实。Trigger 负责构建排队的反应 Action。

复杂行为必须通过通用组合自然产生。Pommel Strike 只知道已经配置的 Damage/Draw Effect；Defend 只知道 Block；`DeckRuntime` 只知道区域、抽牌和洗牌；Sundial 只知道洗牌 Event。它们都不应知道具体的组合关系。

## 2. 状态归属

### BattleManager

负责 Battle 编排、回合转换、Battle 级 identity/RNG 分配、公开 Query/Request 边界以及稳定的 read 发布。

G9-A 增加 Gameplay 拥有的只读玩家回合身份 `BattleId + PlayerTurnSerial`。
serial 在战斗初始化时重置，每次正式成功进入 PlayerTurn 时只递增一次；
同一回合的 StateRevision 变化不改变它，它也不依赖 Presentation session。
G9-A 建立影子评估；修订后的 G9-B 生产消费路径已验收，Native 默认开启。

开启后，HUD 唯一仲裁器保存一个未确认草稿、最多 32 项已确认出牌和一个
精确回合 EndTurn 标记。播放期间依据冻结 Hand／目标视图完成确认，在
显示追平的提交边界才解析当前绑定和合法性。EndTurn 先验权，保留此前
确认及合法忙碌重试，取消草稿／FastInput，禁止后续追加；已有牌完成后
结束同回合一次，不从实时状态重建历史显示。已接受 EndTurn 的转发复核
Gameplay 回合权限，不要求显示追平，但仍须保留此前确认 FIFO 的顺序。
Ready、Controller 和 ViewModel 通知驱动合并且非重入的消费；视觉 NativeTick 不轮询
Gameplay readiness。正式 Hand Widget 保持 `(BattleId, RuntimeId)` 身份、冻结顺序和
Hidden 历史槽位；悬停变换/层级与结构布局分离。不受支持或关闭的路径
仍 Blocking，已证明的 D1／D2 视觉独立运行。执行证据见 B 收口及 G9-F 封板。

### Combatants

拥有权威的 HP 和 Block。类型化的 `CommitResult` 将提交前后的事实传递给 Action，同时不让 Combatants 依赖 Presentation。

### DeckRuntime

拥有 `DrawPile`、`Hand`、`DiscardPile`、`ExhaustPile` 和 `PlayArea` 的真实状态。`DrawPile` 的末端是牌堆顶。运行时卡牌身份是稳定的 `UCardInstance` identity；`RuntimeId` 是用于 Presentation/debug 的 identity。

### StatusContainer

拥有权威的 Status 成员关系以及 merge/create 决策。`UStatusInstance` 拥有可变的 `Amount`、`RuntimeSequence` 和 `Owner`；`UStatusData` 是不可变的定义数据。

### RelicContainer

拥有 Battle 级 Relic 成员关系。`URelicData` 是不可变的定义数据；`URelicInstance` 拥有可变的运行时状态，例如 Sundial Counter，并与 Status runtime source 共享 Battle 范围的 `RuntimeSequence` 域。

## 3. BattleActionQueue

任意时刻只允许一个权威 Action 执行。顺序和完成状态必须显式表达。Action 可以加入依赖 Action，但绝不能驱动 Queue 前进。

同一逻辑链所需的依赖批次必须在当前 Action 完成前插入。Status 反应进入队首并保留排队的深度优先顺序，Relic 事件反应进入队尾，位于当前卡牌效果／去向之后；两端批次一并原子预检。Queue fault 在安全点进入 fault 状态，只广播一次，抑制正常的 `QueueEmpty`，并拒绝后续 mutation。

`QueueEmpty` 是可观察且不可重入的边界。`BattleManager` 会等所有观察者返回后，才继续宏观回合流程。

## 4. Modifier Pipeline

```text
ActionQueue       → 执行时机/顺序
Modifier Pipeline → commit 前的修改/拦截/覆盖/限制
BattleEvent       → commit 后的事实
Trigger           → 构建 Action 的 commit 后反应
```

使用 `FDamageSpec`、`FBlockSpec` 等类型化 spec。避免引入通用的 universal modifier context。

同一 domain 内的确定性排序为：

```text
Phase → Priority → RuntimeSequence → LocalModifierIndex
```

比例计算使用显式的整数 numerator/denominator、安全的中间值，并在每个 Modifier 之后执行 floor。

## 5. Event 与 Trigger

`BattleEvent` 是一个短生命周期、按契约不可变的 value fact。Dispatch/Trigger 代码不得缓存它的引用。

Trigger source 按需收集。资格判断使用 snapshot 语义；构建出的 Action 在 Execute 时校验 live state。Status 和 Relic 的 Trigger 排序为 `Priority → RuntimeSequence → LocalTriggerIndex`。

Trigger 是只读的 builder。它们绝不直接修改 Gameplay，也不驱动 Queue。Event 只在成功 commit 后发出，反应批次会在 source Action 完成前原子插入。

`FCardExhaustedEvent` 显式携带精确 Deck，以及自身消耗或指定手牌消耗已提交的卡牌／牌区事实。Status 所属的 `UCardExhaustedEffectsTrigger` 校验当前战斗上下文，用冻结的基础数值按配置顺序构建既有 `Effects[]`。一个 `UExecuteStatusReactionAction` 持有完整批次，在准入前复核精确 Status 成员、Definition、RuntimeSequence、存活 Owner 及当前 Battle／Deck／Queue；移除、同名替换或战斗重开使整个待执行反应失效。子 Action 使用准入 Action 当时的 writer；每个 Effect 的 continuation 完成后才执行下一项。抽牌空间和启用的 Block 修饰仍在执行时解析。详见 [Wave 1D](CardExpansionWave1DReactiveExhaustPowers.md)。

`FBlockSpec.bApplyModifiers` 默认为 `true`。固定格挡反应可用 `UGainBlockCardEffect.bReactionAffectedByModifiers` 关闭修饰，该选择与基础值一起冻结到 Action；仍复用原管线的钳制、原 Action 的提交和显示记录。普通卡牌出牌与预览保留修饰。

`FDeckShuffledEvent` 只会在 Gameplay 的 `UShuffleDeckAction` 完成 commit 后、剩余 bulk-draw continuation 执行前发生。一次已提交的 shuffle 通常会把 `DiscardPile` 中的卡移入空的 `DrawPile`，但如果该 `ShuffleAction` 是更早的 bulk-draw 步骤在可用 `DrawPile` 被消耗前预先计划的，那么 `MovedCardCount` 可以是 `0`。当 `DrawPile=0 / DiscardPile=0` 时，新发起的 draw request 不会安排 `ShuffleAction`。Battle 初始设置阶段的随机化属于 normalization，不是 Gameplay Event。

## 6. Card 与 Deck Resolution

```text
UCardData
→ UCardInstance
→ UPlayCardAction
→ UCardEffect::BuildActions() const
→ effect Actions
→ UFinishCardPlayAction
→ Execute-time destination resolution
```

Effect 是不可变的共享定义，用于保存基础意图。依赖可变状态的结果在 Action Execute 时解析。`FinishCardPlay` 将权威的卡牌移动交给 `DeckRuntime`。

默认卡牌描述由每个 Effect 按数组顺序贡献的本地化句子组成；适用时，再追加卡牌的 Exhaust keyword。每个贡献独立解析只读的 preview 参数；针对目标的覆盖范围由 `EffectIndex` 限定。共享定义保持不可变，最终 `FText` 遵循现有的 frozen snapshot pipeline。显式 custom-template mode 保留旧的 authored `Description` 契约。详见 `docs/AutomaticCardDescriptions.md`。

抽牌采用两级 Action 模型：

```text
UDrawCardEffect(DrawCount = N)
→ UDrawCardsAction(N)                 // bulk intent / orchestration
   ├─ UDrawCardAction                 // atomic one-card DrawPile -> Hand commit
   ├─ UShuffleDeckAction              // committed shuffle + DeckShuffled event
   └─ UDrawCardsAction(Remaining)     // continue the same bulk request
```

`UDrawCardsAction` 拥有 `RemainingDraws`，评估实时的 Hand 容量和各牌堆数量，并计划确定性的 continuation 批次。它绝不直接修改 `DeckRuntime`。`UDrawCardAction` 每次只执行一张卡的移动，也绝不决定洗牌或重试。

当 `DrawPile` 和 `DiscardPile` 都为空时，新 bulk request 会立即结束。如果 bulk request 在消耗当前可用的 `DrawPile` 后仍有未完成的抽牌数量，它会预先计划 `ShuffleDeckAction → DrawCardsAction(Remaining)`。因此，之前已计划的 `ShuffleAction` 之后可能在两个牌堆都为空时执行，并提交 `MovedCardCount=0`；这是一个真实的 Gameplay shuffle fact，不是通用的“空 DrawPile 就洗牌”规则。

抽牌和洗牌绝不能在 Queue 之外同步执行。Battle RNG 只初始化一次，并由已提交的非空 shuffle 以确定性方式消耗。

## 7. Presentation 架构

Gameplay 和 Presentation 是相互独立的时间线：

```text
Gameplay validation / Request
→ Begin Presentation Resolution
→ BattleActionQueue
→ Gameplay Commit
→ immutable typed Presentation Records
→ Gameplay/macro stability
→ freeze exact FPresentationStateSnapshot
→ seal immutable Resolution Envelope
→ deferred public delivery
→ BattlePresentationController
→ ViewModel working state
→ UMG playback
→ apply matching Envelope.FinalSnapshot
```

一个 sealed Envelope 拥有一个 `BattleId`、`ResolutionId`、Origin、有序 Records、`FinalStateRevision` 以及匹配的 `FinalSnapshot`。历史播放绝不从可变 Gameplay 重建过去。

已提交历史卡牌的 projection 只有一个 Presentation-only 边界：

```text
FPresentationCardSnapshot
→ PresentationCardView::MakePresentationOnlyCardView
→ FBattleHUDCardView
```

该 mapper 只用于冻结的 Record/presentation 卡牌，因此始终生成仅供 Presentation 使用、不能用于 Gameplay 出牌的 view。`FCardReadView → FBattleHUDCardView` 仍是另一条由 `TryFreezePresentationStateSnapshot` 所拥有的稳定 current-state freeze 路径；它携带当前 Gameplay legality，不得经过 Presentation-only mapper。Projection 完整性和 identity matching 是两个独立问题：例如 `RichDescription` 这样的显示字段必须在 projection 中保留，而历史 identity predicate 可以有意只比较稳定的 identity 字段。

内部 seal 和公开 notification 是两个不同阶段。Seal 会在下一个 Resolution 开始前释放 builder；`OnPresentationResolutionReady` 和 `OnReadStateReady` 仍然要等到被接受的 Request 返回后再延迟触发。

完整契约见 `docs/Phase6UIA2Implementation.md`；当前 Blueprint/PIE 收口见 `docs/Phase6UIA2EImplementation.md`。

## 8. MVVM 边界

```text
MODEL
BattleManager / Combatants / DeckRuntime / Status runtime / Relic runtime / Enemy Intent / BattleActionQueue

VIEWMODEL
frozen player-facing display state
formal Request forwarding
presentation-only selection/focus
latest-only live input bindings

VIEW
UMG Widgets
```

`FBattleReadSnapshot` 是连贯的当前 Gameplay/read 结构，可以持有弱运行时引用。`FPresentationStateSnapshot` 是某个精确 revision 的冻结显示模型，不依赖可变 Gameplay。

latest-only runtime binding 将当前 `RuntimeId/TargetId` 映射到弱对象，仅用于 Presentation 追上后提交正式 Request。它们不是历史状态。

## 9. Public Read 与 Request 边界

正常 UI 使用正式的 Query/Request API。Query 只是建议性的；Request 会重新校验当前权威状态。`AcceptedForResolution` 不代表播放已经完成。

Widget 不使用 `QueueEmpty`/idle 作为公开完成协议。`BattleManager` 发布连贯的 Battle 级 Ready edge。公开 notification 绝不会在发起该 accepted Request 的调用返回前重入触发。

## 10. 独立实时平台玩法

用户于 2026-11-02 采纳专用[平台玩法设计](MetroidvaniaDesign.md)，从
[P1 移动灰盒](MetroidvaniaP1Implementation.md) 开始实施。这是现有 Runtime 模块内的独立单人实时领域，
由专属地图的 GameMode Override 选择。CharacterMovement 与平台 Gameplay 对象拥有移动及其权威状态；
UI、相机、动画和表现回调不能拥有或延迟 Gameplay 提交。平台移动不使用卡牌 BattleActionQueue、
BattleEvent、Status 或历史 Presentation 播放协议。P1 能力开关仅用于灰盒调试，不是探索进度。

卡牌战斗保持现有严格确定性。平台领域按经过的模拟时间处理动作，在适用场景使用稳定身份和明确排序，
并验证 30／60／120 FPS 下的路线可达性与能力规则。平台不承诺跨帧率或跨机器精确回放及锁步模拟；
帧率可达性检查不能证明这些更强性质。平台拥有自己的输入上下文，退出时只移除自身上下文，
现有默认地图与其他玩法的输入、UI 所有权保持原有契约。

## 独立多人移动实验场

用户于 2026-11-15 授权 [NetMovement 的 P0–P3](NetMovementDemo.md)。专属地图选择
NMGameMode 和第三人称角色。CharacterMovement 拥有移动、客户端预测与服务端重演；
CombatComponent 拥有服务端权威攻击、动作身份与命中。本领域独立于卡牌、平台和 FPS 玩法。

移动意图使用 SavedMove 压缩标志；仅实际移动模拟输入无法由已有 CMC 数据重建时，
才扩展网络移动数据。攻击序号属于战斗组件。首版攻击由服务端确认后执行 Montage
根运动，未实现战斗预测。根运动交给 CMC，其他动画与本地调试 HUD 读取 Gameplay。
动作退出释放输入限制，并根据真实地面／空中状态恢复移动。
