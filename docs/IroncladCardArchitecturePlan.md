# Ironclad Full Card Architecture Plan

日期：**2026-09-04**

设计修订：**2026-11-12**，核对实现基线 **ab987bf / main**。

状态：**PLANNING REFERENCE / IMPLEMENTATION NOT AUTHORIZED**

本文件把《Slay the Spire 1》Ironclad 全部卡牌拆成长期内容需求与去重后的架构能力。它不是新的实施授权，也不扩大任何当前 active slice。

基线口径：Ironclad 有 **72 张常规卡池卡**（20 Common / 36 Uncommon / 16 Rare），另有起始牌 `Strike / Defend / Bash` 3 个不同定义，因此本文覆盖 **75 个不同 Ironclad 卡牌定义**。

本文不锁死每张卡的具体数值；数值属于 content authoring。本文锁定的是能力边界、公共合同、组合方式和长期实现/验证顺序。

本轮新增设计以[Effect 与持续反应组合修订](CardEffectCompositionReview.md)为专门依据：
补充 Built／NoOp／Failed、整牌提交前验证、Status 组合、固定收益、批次原子性和针对性验收。
普通升级、选择、G9 及 Wave 1D 的既有行为仍按各专门契约执行；后续实施范围见下文。
用户已确认保留 Status 队首、Relic 队尾，修正本轮最初“所有反应先于后续效果”的表述。

随后按用户授权完成普通出牌失败返回的最小实现及验收：BuildActions 使用 bool＋动作数组，失败时整牌不扣费、不移区；已有反应入口保持。三态保留为语义约定，不统一迁移枚举，其余扩展仍待确认。

能力组合描述亦已按用户授权完成：两张消耗能力的卡面和状态说明由 Trigger＋Effects 自动生成，构建、15 项聚焦测试、资产重载和 MCP 生产 PIE 通过。规则见 [自动卡牌描述](AutomaticCardDescriptions.md)。

当前阶段：

```text
Phase 8 Combo Architecture Validation
→ DEFERRED / not a blocker

Ordinary Card Upgrade
→ COMPLETE / VALIDATED / SEALED

Wave 1D
→ COMPLETE / VALIDATED / SEALED (2026-11-13)
→ final implementation / PIE HEAD edbb11e; evidence: references/wave1d/step6/README.md

Effect composition review
→ ordinary build-failure propagation and ability descriptions COMPLETE / VALIDATED
→ further extensions await confirmation
```

卡牌扩展调度继续查阅 [Wave 1 修订](IroncladCardArchitecturePlanWave1Amendment.md) 和各批专门文档。

---

## 1. Current project baseline

当前稳定架构：

```text
UCardData / UCardInstance
→ CardEffect
→ BattleAction
→ BattleActionQueue
→ typed Modifier Pipeline
→ Commit
→ BattleEvent
→ Trigger
→ reaction BattleActions
```

当前 Card Effect 基础能力：

```text
UDamageCardEffect
UGainBlockCardEffect
UDrawCardEffect
UApplyStatusCardEffect
UGainEnergyCardEffect
USelectExhaustHandCardEffect
USelectHandCardToDrawPileTopEffect
```

已有相关基础：

```text
Damage / Block Modifier Pipeline
Draw-N / real Shuffle continuation
Discard / Exhaust / Removed zones
Status / Curse card enum values
Status runtime + Trigger definitions
Relic runtime + Trigger definitions
GainEnergyAction
CardPlayed committed Presentation
A3 current-state Damage / Block / legality preview
ordinary upgrade: one Effects[] + explicit Base/Upgraded fields + bUpgraded
current-Hand Player/Random exact-N selection + typed SelectionResult continuation
self/targeted Exhaust commit + exact CardExhausted event
Status CardExhausted Trigger + ordered Draw/Block reaction Effects
deterministic battle shuffle / random Hand selection
```

后续规划能力，不视为现有支持：

```text
BattleManager 仍是 Player + 单 Enemy 模型
BattleEvent 当前只覆盖已实现的少量 committed facts
UCardInstance 尚无各类单卡成长所需的专门 runtime state
没有通用 Card cost/destination/playability modifier pipeline
CardDrawn / HPLost / BlockGained 等事件按真实消费者补充
随机敌人与随机卡池仍需各自的领域能力，复用已有战斗 RNG 原则
依赖 Damage/HP 等实际 CommitResult 的业务 Continuation 尚待具体消费者实现
Trigger Runtime Source 当前只有 Status / Relic，没有 Card source
Effect 三态、持续规则自动描述及完整数值策略见本轮设计修订
```

---

## 2. Locked architecture rule — orthogonal primitives, authored composition

长期原则：

> **能力之间可以通过稳定 typed contract 组合，但 primitive capability 不能知道另一 primitive capability 的内部实现，也不能知道具体 Card / Status / Relic 消费者。**

同时：

> **Card content / authored orchestration 是 composition layer，可以同时知道多个公共能力合同并负责组合；不要为了“零依赖”制造万能 Result Bus、万能 Context、万能 mutable property bag 或中央脚本解释器。**

正确形状：

```text
independent primitive capability
→ typed neutral contract
→ authored card/orchestration
→ typed neutral contract
→ independent primitive capability
```

不是：

```text
Capability A
→ calls Capability B internals
```

也不是：

```text
Everything
→ UniversalResultBus / UniversalContext
→ dynamic string-key interpretation
```

例如 `CardEffect` 可以知道它要构建 `GainBlockAction`；但 `GainBlockAction` 不知道是哪张卡、哪个 Effect、哪个后续消费者调用了它。

### 2.1 Allowed dependency directions

```text
Read-only Query / Predicate
→ fact/value only

CardEffect / Rule Source / authored Continuation
→ builds or modifies typed intent/spec/action

BattleAction
→ requests authoritative mutation

Runtime owner
→ commits mutation
→ returns exact typed CommitResult

Commit
→ emits immutable BattleEvent only when a real post-commit consumer exists

Trigger
→ reads Event + source snapshot
→ builds reaction BattleActions

Selection
→ SelectionRequest / SelectionResult
→ does not know later Exhaust / Move / Copy semantics

RNG
→ deterministic index/order/shuffle only
→ does not know card/enemy/zone semantics
```

### 2.2 Forbidden coupling

```text
Selection system knows Exhaust
Exhaust system knows Feel No Pain / Dark Embrace / Sentinel
CardExhausted event knows listeners
Draw system knows Evolve / Battle Trance
Card Rule Pipeline knows Corruption / Clash / Draw restriction
Dynamic Value system knows Body Slam / Perfected Strike
Deck Query knows Damage
RNG knows Sword Boomerang / Infernal Blade / Attack generation
Multi-enemy system knows Cleave / Whirlwind / Damage commits
HP-loss system knows Rupture / Blood for Blood counters
Upgrade system knows Armaments / Searing Blow special cases
Dispatcher traverses Deck zones and interprets Card semantics
```

禁止 identity branch：

```cpp
if (CardId == "Corruption")
if (CardId == "PerfectedStrike")
if (CardId == "FeelNoPain")
if (CardId == "SearingBlow")
if (RelicId == "Sundial" && CardId == "PommelStrike")
if (DisplayName.Contains("Strike"))
```

### 2.3 Card is the composition root

Corruption：

```text
Corruption content
→ Apply Status / Power

Corruption rule source
→ generic Skill Cost Modifier
→ generic Skill Destination Modifier

CardPlaySpec
→ CardRuleModifierPipeline
→ ResolvedCost = 0
→ ResolvedDestination = Exhaust

Zone commit
→ CardExhaustedEvent

independent listeners such as Feel No Pain / Dark Embrace
→ consume neutral Event
```

Corruption 不需要 `CardPlayedEvent` 来实现核心 Cost/Destination 行为；因此不把 CAP-14 当作 Corruption 的必需能力。

Perfected Strike：

```text
Card Trait metadata
→ DeckQuery.CountCardsWithTrait(Strike)
→ numeric fact
→ Dynamic Numeric Source
→ DamageSpec
→ normal Damage pipeline
```

Burning Pact：

```text
Effects[] = [SelectExhaust, Draw]

SelectExhaust
→ current-Hand CardSelectionRequest
→ SelectionResult
→ existing selection Continuation
→ exact ExhaustCardAction(s) / committed events
→ complete this Effect's dependent chain
→ next independent Draw Effect / DrawCardsAction
```

Selection 不知道 Exhaust；ExhaustAction 不知道后续 Draw。

### 2.4 Capability implementation checklist

```text
[ ] 不查询具体 CardId / DisplayName / StatusId / RelicId 来决定通用行为
[ ] 可单独测试输入、输出、失败语义和 deterministic ordering
[ ] 对外暴露 typed Query / Predicate / Spec / Result / Event
[ ] 不通过 Widget / Presentation 反向驱动 Gameplay mutation
[ ] 不为当前唯一消费者造万能接口
[ ] 第二个真实需求出现后再继续抽象
[ ] integration 逻辑留在 authored composition，不下沉 primitive
[ ] 不继续向 FCardPlayContext 添加 subsystem service
[ ] 不继续向 FTriggerContext 添加 subsystem service
[ ] 不用 string-key Result Bus / arbitrary mutable property bag
```

### 2.5 Waves are implementation order, not dependency graph

后文 Wave 只表示推荐实现/验证顺序。

```text
Card content/orchestration
├─ Capability A
├─ Capability B
└─ Capability C
```

而不是：

```text
Capability A
→ Capability B internals
→ Capability C internals
```

---

## 2.6 Resolution-local authored Continuation 与当前时序

新增业务 Continuation 仅用于后续 Action 依赖前序实际 CommitResult 的情况，例如 Second Wind、Fiend Fire 的实际消耗数量，Feed 的本次击杀，Reaper 的实际生命伤害。
普通独立 Effects 保留有序列表；Burning Pact 的固定抽牌可接在 SelectExhaust 之后，不需要让 Exhaust primitive 知道 Draw。

Continuation 保持 typed、resolution-local、authored、配置只读，只读取类型明确的结果并构建依赖动作。
LastResult、PendingCard、CurrentTarget 等本次结算状态由 Action／局部调用保存，不写回共享定义，不建立 Event listener 或 Result Bus。

现有 SelectionResult → UAuthoredContinuation 是已实现的选择协议，保留其接口与行为；不把 SelectionResult 改称 CommitResult。
本次收紧新增业务续接的使用条件，不重构既有选择或 Draw／Shuffle 剩余抽牌链。详见[本轮修订第 7 节](CardEffectCompositionReview.md#7-continuation-与事件顺序)。

同一次提交需要后续动作与事件时：

```text
Action Execute
→ authoritative commit / typed CommitResult
→ build and validate required dependent batch
→ AddBatchToFrontPreserveOrder(dependent batch)
→ dispatch committed BattleEvent
→ Status reactions enter front; Relic reactions enter back
→ Finish
```

Status 反应在当前依赖链之前执行；遗物按 [G9 时序修订](QueuedCardPlayAndRelicTimingAmendment.md) 在当前牌完整效果及清理后、下一张玩家牌前执行。
例如抽牌跨洗牌时：Shuffle → RemainingDraw／当前牌后续与清理 → 队尾遗物。
旧版“所有 Trigger reactions 均先于 continuation”的说法已被 G9 更新，本轮用户确认继续保留当前规则。

所需 Continuation 构建／插入失败继续 RequestResolutionFault → Finish → return，不再从该失败路径派发后续事件。
Continuation 不参与 Trigger 来源排序；不增加 Queue 阶段或独立延迟队列。

---

## 2.7 Shared Predicate / Query outlet and timing

Dropkick、Spot Weakness 等条件卡共享 read-only Query/Predicate 出口，不新造“Conditional Card System”。

```text
Gameplay Query
→ typed fact / predicate
→ authored Effect / Continuation
→ conditionally builds normal Actions
```

时序沿用既有不变量：

```text
mutable-state-dependent value / predicate
→ resolve at Action Execute-time

predicate depends on previous Action result
→ resolve inside authored Continuation

immutable/static predicate
→ may be frozen earlier
```

因此 Dropkick 不应在 `PlayCardAction` 预构建全部 Effect 时冻结一个可能过期的 Vulnerable 状态；第一个条件牌应示范 Execute-time predicate resolution，而不是新机制。

---

## 2.8 Known sealed coupling guardrails — do not expand

当前 sealed architecture 已有历史耦合热点：

```text
UCardEffect compile-time includes A3 Preview DTO
FCardPlayContext contains Battle / Deck / Dispatcher / Presentation writer/ids
FTriggerContext contains RuntimeSource / ActionOuter / Battle / Presentation writer
PlayCardAction 同时承担 Gameplay commit + committed card-face freeze + Presentation snapshot
```

这些不在本规划中重开旧 Phase；但新能力不得放大：

```text
不继续向 FCardPlayContext 添加 subsystem service
不继续向 FTriggerContext 添加 subsystem service
不把 FTriggerContext::GetBattle() 当任意 subsystem locator
新 Trigger 优先消费 Event + source snapshot + typed Query
不让新 primitive Action 反向依赖 UI / A3
不把更多 Presentation authoring 塞进 Gameplay primitive
```

---

## 3. Architecture capability catalog

### CAP-00 — Existing primitive composition

现有 Damage / Block / Draw / ApplyStatus / multi-hit / Energy / Destination 的组合。

### CAP-01 — Upgrade Foundation

普通升级 authority 为 [CardUpgradeSTSStyleRefactor](CardUpgradeSTSStyleRefactor.md)，已 COMPLETE / VALIDATED / SEALED。

```text
one immutable CardData
→ one Effects[] composition
→ explicit typed Base / Upgraded values
→ one runtime bUpgraded bit
```

不引入第二份 Effects、第二个升级标记或普通卡 UpgradeLevel；升级未变化的参数也显式填写。
执行、描述、预览复用有效值解析，Presentation 保存冻结结果。
Armaments 等消费者复用已存在升级动作；Searing Blow 的无限升级属于未来独立设计，不以早期 RepeatCount／EffectiveCardView 草案重新打开普通升级模型。

### CAP-02 — Card traits + zone/deck/hand queries

```text
CardTraits / tags
count cards by trait / type / zone
query active combat cards
query Hand composition
```

Perfected Strike 使用 `Strike` trait，不做名字匹配。

### CAP-03 — Dynamic numeric sources / formulas

允许输入：

```text
authored constant
read-only Query result
operation-local typed CommitResult
explicit runtime state snapshot
```

```text
independent producer
→ typed Query / Result
→ authored composition
→ Dynamic Numeric Source
→ numeric value
→ typed Gameplay Spec
```

Entrench：

```text
GainBlockAction Execute-time
→ Query CurrentBlock = N
→ Amount = N
→ normal Block pipeline
→ GainBlock(N)
```

不建立 CAP-17 `Block transform`。

### CAP-04 — Pending card selection / player choice

Gameplay core：

```text
candidate query
cancel policy
pending selection state
immutable SelectionRequest DTO
resume exact queued resolution
Automation deterministic chooser
SelectionResult
```

Presentation boundary：

```text
Gameplay pending state
→ SelectionRequest DTO
→ Presentation Adapter / UI
→ user command
→ SelectionResult
→ Gameplay resumes
```

Selection Core 不知道 Widget，也不决定后续 Exhaust / Move / Copy。

### CAP-05 — Generic card-zone mutation / creation / copy

```text
create runtime card from definition
move Hand ↔ Draw/Discard/Exhaust
put card on DrawPile top
add card to Hand / Discard / DrawPile
bulk zone operations
```

DeckRuntime 继续拥有 zone truth。

Clone abstraction 条件触发：只有 mutable card state 与真实 Copy consumer 同批出现时才引入 `FCardCloneSpec`。

```text
Card runtime owner
→ BuildCloneSpec(CopyPolicy)
→ FCardCloneSpec
→ CardCreation materializes new runtime instance
```

RuntimeId 不属于可复制状态：

```text
Every newly materialized UCardInstance
→ fresh battle-unique RuntimeId
→ same authoritative NextRuntimeId allocator
```

包括 initial/create/copy/clone。绝不复制来源 `RuntimeId`。

### CAP-06 — Exhaust lifecycle + exact CardExhausted fact

```text
explicit exhaust from Hand
played-card Exhaust destination
automatic Ethereal exhaust
bulk exhaust
exact CardRuntimeId / CardId / source context
post-commit CardExhausted BattleEvent
```

Exhaust 只负责 mutation + CommitResult / committed fact，不知道任何 reactive Power 或 Sentinel。

### CAP-07 — Temporal card keywords / turn-scoped rules

```text
Ethereal
Innate
this-turn temporary statuses/rules
turn-scoped trigger charges
end/start-turn expiry
```

Keyword metadata 是 authored fact；对应 lifecycle executor 通过正常 Zone/Action/Rule 合同执行，不让具体卡 Tick，也不让 CAP-07 自己越权操作 Deck internals。

Battle Trance 的持续时间属于 turn-scoped state；Draw legality 属于独立 Draw rule surface。

### CAP-08 — HP loss / healing / MaxHP + exact HPLost fact

```text
Damage != LoseHP
LoseHP bypasses Block
Heal
MaxHP gain
source attribution
post-commit HPLost fact
```

HP primitive 不维护消费者计数。

```text
Blood for Blood-style count
→ explicit card runtime state

Status/Power-owned count
→ corresponding runtime owner
```

宿主通过 Event 更新自身状态。

### CAP-09 — Card play rule pipeline

```text
playability predicates
resolved cost
resolved destination
X-cost
per-turn cost override
free-play policy
```

不包含 Draw restriction。

Draw 独立规则：

```text
Draw legality
→ CanDraw / reject

Draw amount modifier
→ modifies requested/resolved count
→ deterministic Phase / Priority / RuntimeSequence / LocalModifierIndex ordering
```

### CAP-10 — Autonomous / repeated card play

```text
play top card for free
repeat next Attack
preserve source/runtime identity
avoid duplicate cost spend
explicit destination policy
```

重新进入 normal Card play contract，不直接执行具体 Effect。

### CAP-11 — Multi-enemy combat model and target sets

只负责 Gameplay target model：

```text
ordered enemy collection
AllEnemies target set
RandomEnemy candidate target set
single enemy compatibility
terminal state only after all enemies dead
stable combatant identity
```

```text
TargetQuery / TargetPolicy
→ FTargetSet

DamageAction
→ consumes FTargetSet
→ Damage commits

ApplyStatusAction
→ consumes FTargetSet
→ Status commits
```

**CAP-11 不负责 Presentation participant identity mapping。** Presentation adapter 从 stable combatant identity 构建 frozen participant/presentation mapping。

### CAP-12 — Deterministic battle RNG

领域无关原语：

```text
ChooseIndex(Count)
ChooseOne(ordered candidates)
Shuffle(Order)
seeded Automation reproducibility
```

RNG 不知道 Enemy / Hand / Attack / CardCatalog / zone insertion。

### CAP-13 — Status amount transforms

```text
lose Strength
multiply current Strength
set / clamp / temporary delta
exact Status-instance mutation
```

### CAP-14 — Gameplay event surface expansion

按真实 committed fact 增加：

```text
TurnStarted
CardPlayed（仅真实独立消费者需要时）
CardDrawn
CardExhausted
HPLost
BlockGained
CombatantAttacked / DamageResolved
```

Event 只描述事实，不调用 listener。

Card Trigger Source Expansion 不塞进 Sentinel；独立 authority：

```text
docs/CardTriggerSourceExpansionDesign.md
```

单一比较键：

```text
Priority
→ SourceTier
   Status / Relic = 0
   Card           = 1
→ SequenceKey
   Status / Relic = RuntimeSequence
   Card           = RuntimeId
→ LocalTriggerIndex
```

Source discovery 必须通过 typed provider：

```text
Card runtime owner / provider
→ eligible FTriggerRuntimeSource snapshots
→ Battle composition layer
→ Dispatcher
```

Dispatcher 不遍历 Deck zones 解释 Card semantics。

该能力是独立 future slice，必须带：

```text
focused Card-source Automation
+ Phase7 Status/Relic ordering regression
+ Phase6 trigger-order regression
```

### CAP-15 — Per-card runtime combat state

Rampage、Blood for Blood 等具体副本使用有限、显式 card runtime state / dedicated state component。禁止 arbitrary key/value bag。

### CAP-16 — Status / Curse card definition and runtime rules

CAP-16 只定义 Card-facing authored facts：

```text
Status / Curse Card Definition
CardType
traits / tags
authored playability metadata / rule source
zone/default destination metadata
created-card runtime identity
static keyword metadata
```

真正 playability resolution 仍进入唯一 CAP-09 rule engine；CAP-16 不拥有第二套 playability engine。

跨系统行为：

```text
CardDrawnEvent
→ Evolve / Fire Breathing Trigger

TurnEndedEvent
→ Burn-authored Trigger

Ethereal
→ CAP-07 lifecycle
```

CAP-16 不拥有 Draw / Turn dispatch。

### CAP-17 — Block lifecycle / retention

```text
turn-boundary clear policy
retain Block across turn start (Barricade)
```

不提供 generic current-Block transform。

### CAP-18 — Damage outcome facts

Damage commit 输出：

```text
actual HP loss after Block
whether target died from this hit
per-target committed outcome
```

不负责：

```text
Fatal follow-up
Heal follow-up
MaxHP follow-up
cross-target aggregation policy
```

```text
FDamageCommitResult(s)
→ typed aggregation if needed
→ authored Continuation
→ normal downstream Actions
```

### CAP-19 — Enemy intent query

Gameplay-facing、read-only、authoritative intent Query。不得读取 HUD/Presentation intent；通过共享 Predicate/Query outlet 被 Spot Weakness 消费。

### CAP-20 — Card catalog / generation pool

只负责：

```text
query eligible card definitions
rarity/type/color filters
→ ordered candidate Definitions[]
```

不负责 RNG / runtime creation / zone insertion。

```text
CardCatalog
→ candidates
→ CAP-12 RNG chooses index
→ CAP-05 CardCreation
→ Zone Action
```

---

## 4. Full Ironclad card inventory → capability mapping

### Basic — 3

| Card | Mechanic family | Required capabilities |
|---|---|---|
| Strike | 单体攻击 | CAP-00 |
| Defend | 自身格挡 | CAP-00 |
| Bash | 攻击 + Vulnerable | CAP-00 |

### Common — 20

| Card | Mechanic family | Required capabilities |
|---|---|---|
| Anger | 攻击后复制自身到弃牌堆 | CAP-05 |
| Armaments | 格挡 + 选择/批量临时升级手牌 | CAP-01, CAP-04 |
| Body Slam | 伤害基值 = 当前 Block | CAP-03 |
| Clash | 手牌全部为 Attack 才可打出 | CAP-02, CAP-09 |
| Cleave | 对所有敌人造成伤害 | CAP-11 |
| Clothesline | 攻击 + Weak | CAP-00 |
| Flex | 临时 Strength，本回合结束回退 | CAP-07, CAP-13 |
| Havoc | 顶牌免费自动打出并 Exhaust | CAP-05, CAP-09, CAP-10 |
| Headbutt | 攻击 + 从弃牌堆选择一张放抽牌堆顶 | CAP-04, CAP-05 |
| Heavy Blade | Strength 对本攻击有额外倍率 | CAP-03 |
| Iron Wave | 格挡 + 伤害 | CAP-00 |
| Perfected Strike | 根据 Strike trait 卡数量动态加伤害 | CAP-02, CAP-03 |
| Pommel Strike | 伤害 + Draw | CAP-00 |
| Shrug It Off | Block + Draw | CAP-00 |
| Sword Boomerang | 随机敌人多段伤害 | CAP-11, CAP-12 |
| Thunderclap | 全体伤害 + 全体 Vulnerable | CAP-11 |
| True Grit | Block + Exhaust 手牌；基础版随机、升级版选择 | CAP-04, CAP-06, CAP-12 |
| Twin Strike | 单体多段伤害 | CAP-00 |
| Warcry | Draw 后选择手牌置顶，自身 Exhaust | CAP-04, CAP-05, CAP-06 |
| Wild Strike | 攻击 + 向抽牌堆加入 Wound | CAP-05, CAP-12, CAP-16 |

### Uncommon — 36

| Card | Mechanic family | Required capabilities |
|---|---|---|
| Battle Trance | 大量 Draw + 本回合禁止继续 Draw | CAP-07 + Draw rule surface |
| Blood for Blood | 本场每次失去 HP 后费用下降 | CAP-08, CAP-09, CAP-14, CAP-15 |
| Bloodletting | Lose HP → Gain Energy | CAP-08 |
| Burning Pact | 选择手牌 Exhaust → Draw | CAP-04, CAP-06 + authored Continuation |
| Carnage | Ethereal + 高伤害 | CAP-06, CAP-07 |
| Combust | 回合结束 Lose HP + 全体伤害 | CAP-07, CAP-08, CAP-11, CAP-14 |
| Dark Embrace | 每次 CardExhausted → Draw | CAP-06, CAP-14 |
| Disarm | 降低敌人 Strength，自身 Exhaust | CAP-06, CAP-13 |
| Dropkick | 攻击；若目标 Vulnerable 则 Gain Energy + Draw | shared Predicate/Query + CAP-00 |
| Dual Wield | 选择 Attack/Power，创建副本进 Hand | CAP-04, CAP-05 |
| Entrench | 当前 Block 翻倍 | CAP-03 |
| Evolve | Draw Status 时额外 Draw | CAP-14, CAP-16 |
| Feel No Pain | 每次 CardExhausted → Gain Block | CAP-06, CAP-14 |
| Fire Breathing | Draw Status/Curse → 全体伤害 | CAP-11, CAP-14, CAP-16 |
| Flame Barrier | Block + 本回合受攻击时反伤 | CAP-07, CAP-14 |
| Ghostly Armor | Ethereal + Block | CAP-06, CAP-07 |
| Hemokinesis | Lose HP + 单体伤害 | CAP-08 |
| Infernal Blade | 随机生成 Attack 到 Hand，本回合 0 费，自身 Exhaust | CAP-05, CAP-06, CAP-07, CAP-09, CAP-12, CAP-20 |
| Inflame | Gain Strength Power | CAP-00 |
| Intimidate | 全体 Weak，自身 Exhaust | CAP-06, CAP-11 |
| Metallicize | 每回合结束 Gain Block | CAP-14 |
| Power Through | 创建 Wound 到 Hand + Block | CAP-05, CAP-16 |
| Pummel | 多段攻击，自身 Exhaust | CAP-06 |
| Rage | 本回合每打出 Attack → Gain Block | CAP-07, CAP-14 |
| Rampage | 每次此具体副本打出后，本场伤害永久增加 | CAP-03, CAP-15 |
| Reckless Charge | 攻击 + 向抽牌堆加入 Dazed | CAP-05, CAP-12, CAP-16 |
| Rupture | 因 Card 导致 Lose HP 时 Gain Strength | CAP-08, CAP-14 |
| Searing Blow | 可无限升级 | CAP-01 |
| Second Wind | Exhaust 手牌中所有非 Attack；按数量 Gain Block | CAP-02, CAP-03, CAP-06 + authored Continuation |
| Seeing Red | Gain Energy，自身 Exhaust | CAP-06 |
| Sentinel | Block；若此具体副本被 Exhaust 则 Gain Energy | CAP-06, CAP-14 + Card Trigger Source Expansion |
| Sever Soul | Exhaust 所有非 Attack 手牌 + Damage | CAP-02, CAP-06 |
| Shockwave | 全体 Weak + Vulnerable，自身 Exhaust | CAP-06, CAP-11 |
| Spot Weakness | 若目标 Intent 为 Attack，则 Gain Strength | CAP-19 + shared Predicate/Query |
| Uppercut | Damage + Weak + Vulnerable | CAP-00 |
| Whirlwind | X-cost；对所有敌人重复 X 次伤害 | CAP-09, CAP-11 |

### Rare — 16

| Card | Mechanic family | Required capabilities |
|---|---|---|
| Barricade | 回合开始不清除 Block | CAP-17 |
| Berserk | 先获得 Vulnerable；之后每回合开始 Gain Energy | CAP-14 |
| Bludgeon | 高额单体伤害 | CAP-00 |
| Brutality | 每回合开始 Lose HP + Draw；升级版 Innate | CAP-07, CAP-08, CAP-14 |
| Corruption | Skill 费用变 0；打出 Skill 后 Exhaust | CAP-06, CAP-09 |
| Demon Form | 每回合开始 Gain Strength | CAP-14 |
| Double Tap | 本回合下一张/两张 Attack 自动再执行一次 | CAP-07, CAP-10, CAP-14 |
| Exhume | 从 Exhaust pile 选择一张回 Hand，自身 Exhaust | CAP-04, CAP-05, CAP-06 |
| Feed | Damage；若该 hit Fatal，则永久提高 MaxHP；自身 Exhaust | CAP-06, CAP-08, CAP-18 + authored Continuation |
| Fiend Fire | Exhaust Hand；按成功 Exhaust 数量造成重复/比例伤害 | CAP-02, CAP-03, CAP-06 + authored Continuation |
| Immolate | 全体高伤害 + 创建 Burn 到 Discard | CAP-05, CAP-11, CAP-16 |
| Impervious | 高 Block，自身 Exhaust | CAP-06 |
| Juggernaut | 每次 Gain Block → 对随机敌人伤害 | CAP-11, CAP-12, CAP-14 |
| Limit Break | 当前 Strength 翻倍；基础版 Exhaust | CAP-06, CAP-13 |
| Offering | Lose HP + Gain Energy + Draw，自身 Exhaust | CAP-06, CAP-08 |
| Reaper | 全体伤害；按实际未被 Block 的 HP damage 总量 Heal；自身 Exhaust | CAP-06, CAP-08, CAP-11, CAP-18 + authored Continuation |

```text
Basic       3
Common     20
Uncommon   36
Rare       16
----------------
Distinct   75
```

---

## 5. Capability pressure

粗粒度 planning 信号：

```text
CAP-06 Exhaust lifecycle/event            ≈ 24 cards
CAP-14 Expanded committed events/triggers ≈ 17 cards
CAP-05 Zone mutation/create/copy           ≈ 11 cards
CAP-11 Multi-enemy targeting               ≈ 11 cards
CAP-07 Turn-scoped keywords/rules          ≈ 10 cards
CAP-08 HP loss/heal/maxHP                   ≈  9 cards
CAP-04 Selection                            ≈  7 cards
CAP-03 Dynamic values/formulas              ≈  7 cards
CAP-09 Card play rules                      ≈  6–7 cards
CAP-12 RNG                                  ≈  6 cards
CAP-16 Status/Curse card authoring          ≈  6 cards
CAP-02 Traits/zone queries                  ≈  5 cards
CAP-13 Status amount transforms             ≈  3 cards
CAP-01 Upgrade special consumers            = Armaments + Searing Blow
CAP-10 Autonomous/repeat play               = Havoc + Double Tap
CAP-18 Damage outcome                       = Feed + Reaper
CAP-15 Per-card combat state                = Rampage + Blood for Blood
CAP-17 Block retention                      = Barricade
CAP-19 Enemy intent                         = Spot Weakness
CAP-20 Card catalog                         = Infernal Blade
Draw rule surface                            = Battle Trance direct consumer
Authored Result->Continuation                = Burning Pact / Second Wind / Fiend Fire / Feed / Reaper ...
Card Trigger Source Expansion                = Sentinel first direct validation consumer; future card-owned triggers may reuse
```

这些只是优先级信号，不是 capability dependency graph。

---

## 6. Recommended implementation / validation order

### Foundation 0 — 普通升级已封板

普通升级已 COMPLETE / VALIDATED / SEALED，见 [最终模型](CardUpgradeSTSStyleRefactor.md)。无限升级仍为未来特殊消费者，不作为普通卡扩展前置。
以下 Waves 保留能力需求与推荐顺序；当前实施状态以 [Wave 1 修订](IroncladCardArchitecturePlanWave1Amendment.md) 及专门文档为准，不重复实施已完成的消耗、选择和持续能力基础。

### Wave 1 — Exhaust fact surface

```text
Impervious
Pummel
Seeing Red
Shockwave
Burning Pact
Feel No Pain
Dark Embrace
```

需要：Exhaust commit + CardExhausted Event + authored Continuation boundary。

### Independent foundation slice — Card Trigger Source Expansion

在 Sentinel/Card-trigger consumers 之前单独实施：

```text
source-provider boundary
Card source kind
Priority -> SourceTier -> SequenceKey -> LocalTriggerIndex
fresh RuntimeId invariant
Phase7 + Phase6 ordering regression gates
```

Authority: `docs/CardTriggerSourceExpansionDesign.md`。

### Wave 2 — Selection + generic zone operations

```text
Burning Pact
Headbutt
Warcry
Dual Wield
Exhume
True Grit
```

### Wave 3 — Status/Curse cards + card creation

```text
Wild Strike
Reckless Charge
Power Through
Immolate
Evolve
Fire Breathing
```

### Wave 4 — Dynamic values / traits / result-dependent numeric composition

```text
Body Slam
Perfected Strike
Heavy Blade
Entrench
Second Wind
Fiend Fire
```

### Wave 5 — Turn-scoped powers/events + Draw rule surface

```text
Metallicize
Demon Form
Berserk
Brutality
Rage
Flame Barrier
Flex
Battle Trance
```

### Wave 6 — HP-loss and outcome semantics

```text
Bloodletting
Hemokinesis
Offering
Rupture
Blood for Blood
Feed
Reaper
Combust
```

### Wave 7 — Multi-enemy + deterministic RNG

```text
Cleave
Thunderclap
Intimidate
Shockwave
Whirlwind
Immolate
Reaper
Sword Boomerang
Juggernaut
```

### Wave 8 — Card rule modifier pipeline consumers

```text
Clash
Blood for Blood
Whirlwind
Corruption
Infernal Blade
```

Corruption = Cost/Destination modifier source，不是 Event special case。

### Wave 9 — Autonomous/repeated play

```text
Havoc
Double Tap
```

### Wave 10 — Special runtime mutation / Upgrade consumers

此 Wave **不建立 generic Upgrade Foundation**；它只实现需要额外 runtime semantics 的特殊消费者：

```text
Rampage      → per-card combat state
Armaments    → battle-time generic Upgrade action consumer
Searing Blow → repeatable-upgrade policy/state consumer
```

Clone spec 只在 mutable states 与真实 Copy consumer 同时形成需求时落地。

### Deferred integration gate — Phase 8

Phase 8 不属于上述能力实现的前置依赖。

```text
Status: DESIGN REFINED / DEFERRED
Authority: docs/Phase8ComboArchitectureDesign.md
```

以后在需要跨系统集成验证时恢复：

```text
transient authored Draw-2 card
→ real Draw / Shuffle / Event / Sundial chain
```

Production Draw-2 Pommel + Sundial PIE evidence 继续保留。

---

## 7. Durable review checklist for every new card

```text
1. 需要读取哪些 Fact / Query / Predicate？
2. mutable predicate/value 是否在 Execute-time 解析？
3. 创建哪些 typed intent / Spec？
4. 哪个 BattleAction 承担 mutation？
5. 哪个 runtime owner authoritative commit？
6. CommitResult 冻结哪些事实？
7. 后续是否独立，可直接使用 Effects 列表？依赖实际 CommitResult 时才新增业务 Continuation；独立事件消费者使用 BattleEvent。
8. Continuation 是否 typed/authored/local/immutable/stateless？
9. 所需依赖批次是否先排好再 Dispatch，保持 Status 队首、Relic 队尾及当前牌完整结算边界？
10. 所需依赖批次构建／插入失败是否 RequestResolutionFault + Finish + return，不再从该路径 Dispatch？
11. Event 是否真的有独立 post-commit consumer？
12. Trigger 是否只读 Event/source snapshot + typed Query 并 Build Action？
13. Selection 是否只返回 SelectionResult？
14. RNG 是否只做 deterministic index/order/shuffle？
15. 是否出现具体 Card/Status/Relic identity branch？
16. primitive A 是否直接调用 primitive B internals？
17. 是否向 FCardPlayContext / FTriggerContext 塞新 subsystem？
18. 是否创建 Universal Result Bus / Universal Effective Facts / arbitrary property bag？
19. 如果创建/复制 Card，是否从统一 NextRuntimeId allocator 分配 fresh RuntimeId？
20. Gameplay/A3/A2 frozen card-face 是否读取同一个 effective card/effect view？
21. Built / NoOp / Failed 是否明确传播；整牌是否在付费与移区前完成构建和必要验证？
22. 反应是否按单来源完整构建、聚合后整体入队，并在开始前复核精确来源？
23. 正常修饰／固定收益策略是否在执行、描述和预览中一致？
```

15/16/17/18 任一为“是”，默认视为架构走偏。

---

## 8. Key architectural decisions to preserve

```text
Card name / CardId 不决定组合行为
CardData immutable definition 与 runtime state 分离
ActionQueue 是 Gameplay mutation authority
DeckRuntime 是 zone truth
Modifier 在 commit 前改变 typed spec
mutable-state-dependent value/predicate 在 Execute-time 解析
BattleEvent 只描述已 commit 的事实
Trigger 只读 eligibility + Action build
新增业务 Continuation 只处理实际 CommitResult-dependent downstream build；保留既有 SelectionResult 续接
same-commit ordering = Status reactions -> card dependencies/cleanup -> tail Relic reactions
Primitive capability 保持中立；authored composition 负责组合
Selection core 不知道 Widget
RNG 不知道领域语义
UI 不直接操作 Gameplay state
A2 只播放 committed facts
A3 只做当前状态、确定性、read-only preview
Upgrade runtime 每个 CardInstance 只有一个 authoritative state shape
Effective card boundary 是 typed card/effect view，不是万能 bag
```

---

## 9. Phase 8 relationship

Phase 8 authority：`docs/Phase8ComboArchitectureDesign.md`。

当前：

```text
DESIGN REFINED / DEFERRED / NOT A BLOCKER FOR CARD EXPANSION
```

Phase 8 不再阻塞 CAP-01 / Card Expansion Foundation。

以后恢复时：

```text
Automation
→ transient authored Draw-2 card definition + Sundial
→ real Card / Effect / Action / Shuffle / Event / Reaction chain

Production evidence
→ existing Draw-2 Pommel Strike + Sundial PIE observation
```

两者继续分离，避免生产卡牌数值变化破坏 architecture regression。

---

## 10. Planning status

```text
Inventory coverage:           75 / 75 distinct Ironclad card definitions
Architecture capabilities:    CAP-00 .. CAP-20 mapped + explicit cross-cutting contracts
Coupling rule:                ORTHOGONAL PRIMITIVES / AUTHORED COMPOSITION / CONTRACT-ONLY INTEGRATION
Continuation rule:            TYPED / LOCAL / AUTHORED / IMMUTABLE / NON-EVENT
Continuation ordering:        STATUS FRONT / CARD DEPENDENCIES / RELIC TAIL
Card Trigger source:          INDEPENDENT DESIGN SLICE / PROVIDER-BASED DISCOVERY
Card Trigger ordering:        PRIORITY -> SOURCE TIER -> SEQUENCE KEY -> LOCAL INDEX
Upgrade Foundation:           ORDINARY MODEL COMPLETE / VALIDATED / SEALED
Phase 8:                      DEFERRED / NOT A BLOCKER
Composition review:           DESIGN REVISION / SEE CardEffectCompositionReview.md
Current implementation:       ORDINARY BUILD FAILURE / BOOL RESULT + TRIGGER/EFFECT DESCRIPTIONS
Further extensions:          AWAIT USER CONFIRMATION
```
