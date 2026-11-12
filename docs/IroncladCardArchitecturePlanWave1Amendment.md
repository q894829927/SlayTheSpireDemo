# Ironclad Card Architecture Plan — Wave 1 Amendment

日期：**2026-09-08**

2026-11-13 调度更新：用户已明确打开的 Wave 1D 六步范围全部完成；
[Wave 1D 专门契约](CardExpansionWave1DReactiveExhaustPowers.md) 为该 initiative 的接口与验收 authority。
第 6 步以 MCP 鼠标输入和连续录像补齐原待验项目，**Wave 1D COMPLETE／VALIDATED／SEALED**，见[封板记录](references/wave1d/step6/README.md)。
实现及最终 PIE HEAD 为 `edbb11e`；此前 C0／C1 的封板不受影响。

2026-11-12 后续设计评审见 [Effect 与持续反应组合修订](CardEffectCompositionReview.md)。
该批仅修订文档，补充三态构建、整牌前置验证、Status 组合、数值策略、批次原子性及验收。
用户确认保留现有 Status 队首、Relic 队尾；选择系统、普通升级和既有阶段证据保持。
后续按用户授权完成普通出牌构建失败返回的最小实现：bool＋动作数组，失败不扣费、不移区；构建、聚焦测试及 MCP 生产 PIE 通过，见 [Validation](Validation.md#2026-11-12-普通出牌构建失败返回)。其余设计扩展等待确认。

能力组合描述已完成下一独立批：无惧疼痛、黑暗之拥的卡面与状态说明统一从 Trigger＋Effects 生成，15 项聚焦测试、保存重载及 MCP 生产 PIE 通过。完整整牌批次验证及数值策略扩展继续等待授权。

状态：

```text
CURRENT ORDERING AMENDMENT
WAVE 1C-C0 COMPLETE / VALIDATED / SEALED
WAVE 1C-C1 HAND→DRAWPILETOP CAPABILITY IMPLEMENTED / MERGED TO main VIA PR #18
WAVE 1C-C1 INDEPENDENT CLOSURE COMPLETE / VALIDATED / SEALED
WAVE 1D COMPLETE / VALIDATED / SEALED
FORMER TRUE GRIT C1 PLAN SUPERSEDED / NOT ACTIVE
SUPERSEDES STALE FOUNDATION-0 / WAVE-1 SCHEDULING ONLY
```

本文件不是新的全卡牌架构总纲。`docs/IroncladCardArchitecturePlan.md` 中的 75-card capability catalog、正交 primitive 原则、typed contract、Continuation 方向、Card-as-composition-root 等仍然有效。

本 Amendment 只修正旧文档中已经被后续实现事实取代或过于粗粒度的 **当前状态、Foundation 0 与 Wave 1 调度**。

发生冲突时，本文件对以下内容具有更新优先级：

```text
IroncladCardArchitecturePlan.md
→ Foundation 0 当前状态
→ Wave 1 推荐实施顺序
→ Card Expansion 当前 ordering

CardTriggerSourceExpansionDesign.md
→ “Phase 8 必须先完成”这一旧 ordering gate
```

它不改变 `CardTriggerSourceExpansionDesign.md` 的架构边界，也不自动授权该 foundation。

---

## 1. Current baseline correction

旧总规划写作时，普通卡 Upgrade Foundation 尚未完成。

现在 authoritative 状态已经变化：

```text
docs/CardUpgradeSTSStyleRefactor.md
→ COMPLETE / VALIDATED / SEALED
```

当前普通卡升级正式模型：

```text
one immutable UCardData
+ one Effects[] composition
+ typed Base / Upgraded authored values
+ one UCardInstance::bUpgraded runtime bit
```

因此旧计划中的：

```text
Foundation 0 — Card Expansion / Upgrade Foundation — NEXT ACTIVE GOAL
```

不再是待实施前置。

### Foundation 0 current interpretation

```text
ordinary single-upgrade foundation
→ COMPLETE / VALIDATED / SEALED

repeatable upgrade / Searing Blow special runtime semantics
→ FUTURE SPECIAL CONSUMER SLICE
→ NOT A BLOCKER FOR NORMAL CARD EXPANSION
```

禁止因为旧规划仍描述 `Optional Repeatable definition policy / typed EffectiveCardView` 等早期方向而重新打开 sealed ordinary-upgrade model。

---

## 2. Current production card baseline

2026-11-13 通过 UE MCP 核对原有 12 张资产，后续新增岿然不动并通过内容验收，当前共有 13 张 CardData：

| 类型 | 已有内容 |
| --- | --- |
| 攻击 | 打击、剑柄打击、双重打击、上勾拳 |
| 技能 | 防御、盛怒、燃烧契约、坚毅、战吼、岿然不动 |
| 能力 | 燃烧、无惧疼痛、黑暗之拥 |

用户确认这些现有卡牌的数值暂时保持。剑柄打击当前基础／升级均抽 2 张；上勾拳当前基础为 2 费、13 伤害，升级为 1 费、6 伤害。历史示例不作为自动改写这些资产的依据。

以下记录各能力进入项目的历史：

旧基线为：

```text
Attack
- Strike
- Pommel Strike
- Twin Strike
- Uppercut

Skill
- Defend

Power
- Inflame
```

后续已进入 `main` 的 Wave 内容包括：

```text
Wave 1A
- Seeing Red

Wave 1C merge / PR #16 repository content
- Burning Pact asset

Wave 1C-C0
- generalized Player/Random exact-N Select-Exhaust capability
- final seal authority: docs/CardExpansionWave1CC0Execution.md

Wave 1C-C1 / PR #18
- exact Hand → DrawPileTop capability
- Execute-time current-Hand selection / continuation support
- shared Presentation integration used by the Warcry-style flow
```

Wave 1C / C0 的通用行为 seal 仍以 C++ / Automation / PIE 合同为 authority；二进制 CardData 资产本身不取代 generic architecture authority。C1 已合入 `main`；2026-10-10 独立收口的构建、10/10 聚焦自动化及 Base／Upgraded Native PIE 已通过，证据提交 `3091762` 后用户明确确认“C1 验收通过，封板”，当前 COMPLETE／VALIDATED／SEALED，见 [C1 收口](CardExpansionWave1CC1Closure.md)。

Production Card Expansion 从当前 `main` 继续，不重做这些已存在能力。

---

## 3. Why the old Wave 1 is split

旧总规划 Wave 1：

```text
Impervious
Pummel
Seeing Red
Shockwave
Burning Pact
Feel No Pain
Dark Embrace
```

该列表是 capability-pressure / recommended-ordering 信号，不是 dependency-closed implementation batch。

这些卡实际依赖异质能力：

```text
Impervious / Seeing Red / Pummel
→ self-exhaust after normal play
→ need exact CardExhausted fact

Shockwave
→ self-exhaust
→ multi-enemy CAP-11

Burning Pact
→ selection
→ targeted exhaust of selected CardInstance
→ typed exhaust result
→ authored Continuation
→ draw

Feel No Pain / Dark Embrace
→ ongoing Power trigger source
→ react to any real CardExhausted event

Sentinel (not old Wave 1 list, but same exhaust domain)
→ exact exhausted CardInstance owns authored Card trigger
→ requires independent Card Trigger Source Expansion
```

因此原 Wave 1 不再作为一次性实现 batch。

---

## 4. Revised Wave 1 ordering

### Wave 1A — Exhaust Fact Surface — COMPLETE / VALIDATED / SEALED

Dedicated authority：

```text
docs/CardExpansionWave1AExhaustFactSurface.md
```

范围：

```text
existing self-exhaust commit path
→ exact FCardExhaustedEvent
→ Dispatcher
→ focused Automation
→ one self-exhaust production card (Seeing Red)
```

明确不包含 targeted exhaust、selection、reactive Power、Card Trigger Source、multi-enemy。

### Wave 1B — Targeted Exhaust Primitive — COMPLETE / VALIDATED / SEALED

已建立：

```text
exact UCardInstance currently in Hand
→ authoritative Exhaust mutation
→ typed exact CommitResult
→ same CardExhausted event rule
```

此 slice 建立 targeted exhaust primitive，但不把 selection UI/choice 语义塞进 Exhaust primitive。

### Wave 1C — Selection + Targeted Exhaust Composition — COMPLETE / VALIDATED / SEALED / MERGED TO MAIN

Dedicated authorities：

```text
docs/CardExpansionWave1CSelectionPrimitive.md
docs/CardExpansionWave1CSelectionExecution.md
docs/CardExpansionWave1CSelectExhaustExecution.md
```

Merge：

```text
PR #16
main merge commit: a9f26ee4bcc8f12a03ba10d5121eb0ff6ef8d523
```

Wave 1C-A 已封板 generic Selection primitive；Wave 1C-B 已用 Burning Pact 作为首个真实 consumer 完成 playable closure。

已封板方向：

```text
SelectionRequest
→ SelectionResult
→ authored orchestration
→ targeted Exhaust Action
→ typed Result
→ dependent Actions in normal BattleActionQueue order
```

以及 committed Presentation closure：

```text
CardPlayed
→ Hand → ExhaustPile
→ DrawPile → Hand ...
→ PlayArea → destination
```

### Wave 1C-C0 — Select-Exhaust Generalization — COMPLETE / VALIDATED / SEALED

Final execution/seal authority：

```text
docs/CardExpansionWave1CC0Execution.md
```

Design authority retained for architecture detail：

```text
docs/CardExpansionWave1CC0SelectExhaustGeneralization.md
```

C0 把 `USelectExhaustHandCardEffect` 从 Burning Pact 的窄形状：

```text
Player / exactly 1
```

泛化为 Blueprint-authored：

```text
BaseSelectionMode
BaseSelectionCount
UpgradedSelectionMode
UpgradedSelectionCount

Mode = Player | Random
Count = exactly N
```

升级继续使用 sealed ordinary-card 显式 Base/Upgraded 值规则，不使用 sentinel/fallback。

C0 sealed behavior：

```text
Player
→ Native HUD exact-N unique RuntimeId selection
→ reaching N makes the exact selection Confirm-eligible
→ explicit Confirm submits the selected RuntimeIds

Random
→ no pending player UI
→ deterministic battle RNG
→ choose N unique candidates without replacement

both
→ canonicalize selected membership to stable candidate order
→ same FSelectionResult / authored Continuation
→ UExhaustCardAction × N
```

Additional C0 rules：

```text
count == 0
→ no-op

no candidate
→ no-op

configured count > candidate count
→ clamp to all valid candidates

selected objects
→ must be unique by authoritative identity

multi-exhaust
→ one exact UExhaustCardAction per selected card
→ no BulkExhaustAction

Presentation
→ shared Selection Presentation owns visible continuity
→ committed Hand→Exhaust facts drive generic transition/fade behavior
```

Existing `USelectExhaustHandCardEffect` UCLASS identity is retained for serialized Burning Pact compatibility. Default Base/Upgraded values remain `Player / 1`, preserving current Burning Pact behavior without a card-specific branch.

C0 final acceptance recorded on 2026-09-08 includes Editor Build, focused C0 Automation 20/20, Wave 1C regression 13/13, Player multi-select PIE, Random multi-select PIE, Burning Pact regression PIE and user seal confirmation.

### Wave 1C-C1 — Hand→DrawPileTop / Warcry capability — COMPLETE / VALIDATED / SEALED

The former C1 True Grit plan is explicitly superseded and inactive:

```text
docs/CardExpansionWave1CC1TrueGritPlan.md
→ SUPERSEDED / NOT ACTIVE
```

The actual C1 development target became the reusable exact current-Hand → DrawPileTop capability required by a Warcry-style consumer:

```text
docs/CardExpansionWave1CC1WarcryHandToDrawPileTopPlan.md
docs/CardExpansionWave1CC1ConfigurableDrawPileTopAmendment.md
docs/CardExpansionWave1CC1InteractiveSelectionBoundaryFix.md
```

Merge：

```text
PR #18
ffbc164905a875bea5c9ab3dfe0a07df5068b8cc
```

Core C1 direction now present on `main`：

```text
prior Draw / Shuffle completes
→ Execute-time CURRENT Hand candidate capture
→ explicit Player Selection boundary
→ explicit Confirm
→ authored continuation
→ exact UMoveHandCardToDrawPileTopAction × N
→ committed Hand → DrawPile facts
→ generic shared Selection Presentation transition
→ normal played-card cleanup continues
```

The fixed-exact-one and in-place-fade statements in the original plan were superseded by the configurable amendment and shared Selection Presentation constraints.

当前证据边界：

```text
实现已由 PR #18 合入 main
2026-10-10 规定生成／Development Editor 构建通过
本次聚焦 C1 8 项＋共享边界 2 项，10/10 通过
本次基础／升级战吼生产 Native PIE 通过
共享 G4+G5／G6 已封板证据保持有效
最终独立 C1 用户封板回执：2026-10-10“C1 验收通过，封板”
```

实际证据见 [C1 收口](CardExpansionWave1CC1Closure.md)。C1 为 COMPLETE／
VALIDATED／SEALED；封板不自动展开后续 slice。

### True Grit — 已有生产卡牌

`/Game/SlayTheSpireDemo/Data/Cards/Ironclad/Skills/DA_Card_TrueGrit` 已使用以下组合：

```text
GainBlockCardEffect
  Base     = 7
  Upgraded = 9
+
USelectExhaustHandCardEffect
  Base     = Random / 1
  Upgraded = Player / 1
```

基础／升级均为 1 费，卡牌自身进入 Discard。2026-10-09 的 [G9 D1 生产 PIE](SelectionPresentationG9D1Execution.md#解锁后的生产-native-pie--2026-10-09) 已记录坚毅出牌、消耗手牌并恢复 Idle。坚毅不再列为待新增内容；原 C1 计划失效状态保持。

Exhume remains deferred because it additionally requires ExhaustPile selection + non-Hand zone movement (CAP-05), which broadens the slice.

### Wave 1D — Reactive Exhaust Powers — COMPLETE／VALIDATED／SEALED

典型卡：

```text
Feel No Pain
Dark Embrace
```

正确方向：

```text
Power card → ApplyStatus → persistent StatusInstance
CardExhausted committed event (explicit Deck)
→ Status-owned exhaust Trigger
→ existing CardEffect Effects[] in authored order
→ exact-source admission Action → existing BattleActions
```

它们对“任意真实 CardExhausted”作出反应，不应被错误绑定到 CardInstance trigger-source provider。

本轮仅指当前玩家所属战斗／Deck 的真实消耗。完整的双入口 Effect、层数冻结、升级、来源失效、
Status 队首／Relic 队尾及六步验收契约见 [Wave 1D](CardExpansionWave1DReactiveExhaustPowers.md)。
第 1 步只修改文档；第 2 步已完成已有 Draw／Block Effect 双入口、共用构建和配置验证接口。
第 3 步已补齐事件 Deck、Effects Trigger、反应开始前身份复核、递归验证及 GC／continuation／writer 边界，相关生成、构建和聚焦自动化通过。
第 4 步已配置两张能力与持续 Status，保存重载及聚焦 20／20 自动化通过。按用户修订，无惧疼痛采用累计层数决定的固定格挡。
生产 Native 地图的 MCP 出牌、显示、收益、跨回合及重开检查通过；第 6 步已补齐鼠标按钮和连续动画检查，详见专门契约第 14 节。
第 5 步组合自动化与生产地图检查通过，证据由第 6 步补验衔接；六步均已完成并封板。
其他独立卡牌机制仍按各自后续任务实施。

### Independent foundation — Card Trigger Source Expansion — FUTURE

典型 consumer：

```text
Sentinel
```

它解决：

```text
this exact CardInstance
→ as generic runtime trigger source
→ reacts when the exact instance is the committed event subject
```

该 foundation 仍需单独授权和 sealed，不属于 Wave 1A–1C。

---

## 5. Exhaust capability terminology — locked

后续文档与代码评审统一使用：

### Self-exhaust

```text
played card
→ DefaultDestination = Exhaust
→ FinishCardPlay
→ PlayArea → ExhaustPile
```

当前 mutation 已存在并已在 Wave 1A 形成 exact `CardExhausted` fact surface。

### Targeted exhaust

```text
a card mechanic selects/specifies another exact CardInstance
→ explicit Exhaust mutation/action
```

当前 generic Hand targeted-exhaust capability 已由 Wave 1B 实现并 seal，Wave 1C / C0 已证明它可以通过 generic Selection composition 被玩家选择或 deterministic Random selection 驱动。

不要再用“Exhaust 已实现”笼统描述 self-exhaust 与 targeted exhaust 两条不同路径。

---

## 6. CardExhausted producer rule — locked for future slices

无论 producer 是：

```text
self-exhaust card-play cleanup
targeted ExhaustCardAction
future bulk exhaust action
future Ethereal cleanup
```

都必须遵守：

```text
authoritative mutation
→ exact commit succeeds
→ immutable CardExhausted fact
→ dispatch
```

禁止：

```text
intent → dispatch → mutation
DefaultDestination check → assume commit success
DeckRuntime directly owns Dispatcher
CardId-specific event emission
```

Wave 1A / 1B 已证明 self-exhaust 与 targeted exhaust 两个真实 producer 可遵守同一 committed-fact 规则。C0 multi-select 继续使用多个现有 exact `UExhaustCardAction`，不引入新的 bulk producer。

---

## 7. Shockwave placement correction

Shockwave 需要：

```text
all enemies Weak + Vulnerable
+ self Exhaust
```

因此它的 CardExhausted 部分可复用 Wave 1A surface，但完整生产卡实现必须等 multi-enemy CAP-11。

状态：

```text
Shockwave full card
→ DEFERRED TO MULTI-ENEMY CAPABILITY WAVE
```

不要为了维持旧 Wave 1 列表而提前扩展 BattleManager 多敌模型。

---

## 8. Pummel / Impervious / Seeing Red interpretation

这三张只需要 self-exhaust + 已有/窄 content primitive：

```text
Impervious
→ Block + self Exhaust

Pummel
→ multi-hit Damage + self Exhaust

Seeing Red
→ Gain Energy + self Exhaust
```

Wave 1A 使用 Seeing Red 作为 production validation card，以控制 slice 大小。

Wave 1A seal 后，其余只依赖已 sealed primitive 的 self-exhaust cards 可以作为后续 content-only batch author，而不需要再次重新设计 CardExhausted event surface。

2026-11-13 岿然不动内容批已完成：2 费、基础 30／升级 40 格挡、自身消耗；补齐稀有技能样式。资产校验、重载及生产 MCP 单卡／联动验收见[岿然不动记录](references/impervious/README.md)。

---

## 9. Current implementation ordering

当前已落地顺序：

```text
Card Upgrade STS-Style Refactor
→ COMPLETE / VALIDATED / SEALED

Card Face Visual Style
→ COMPLETE / USER-ACCEPTED / SEALED

Wave 1A — Exhaust Fact Surface
→ COMPLETE / VALIDATED / SEALED

Wave 1B — Targeted Exhaust Primitive
→ COMPLETE / VALIDATED / SEALED

Wave 1C-A — Selection Primitive
→ COMPLETE / VALIDATED / SEALED

Wave 1C-B — Burning Pact First Consumer Closure
→ COMPLETE / VALIDATED / SEALED
→ MERGED TO MAIN (PR #16)

Wave 1C-C0 — Select-Exhaust Generalization
→ COMPLETE / VALIDATED / SEALED
→ authority: docs/CardExpansionWave1CC0Execution.md

Wave 1C-C1 — Hand→DrawPileTop / Warcry capability
→ IMPLEMENTED
→ MERGED TO MAIN (PR #18 / ffbc164905a875bea5c9ab3dfe0a07df5068b8cc)
→ COMPLETE / VALIDATED / SEALED (2026-10-10 BUILD / AUTOMATION / NATIVE PIE / USER RECEIPT)

Former Wave 1C-C1 — True Grit plan
→ SUPERSEDED / NOT ACTIVE
→ True Grit production asset already exists; G9 D1 production PIE recorded

Wave 1D — Reactive Exhaust Powers
→ STEPS 1–6 COMPLETE / VALIDATED / SEALED
→ IMPLEMENTATION / FINAL PIE HEAD edbb11e; closure evidence: references/wave1d/step6/README.md

Effect composition review
→ ORDINARY BUILD-FAILURE PROPAGATION AND ABILITY DESCRIPTIONS COMPLETE / VALIDATED
→ FURTHER EXTENSIONS AWAIT CONFIRMATION

Card Trigger Source Expansion
→ FUTURE INDEPENDENT FOUNDATION

Phase 8 Combo Architecture Validation
→ DEFERRED / NOT A BLOCKER
```

---

## 10. Guardrails retained from the original plan

仍然禁止：

```cpp
if (CardId == "SeeingRed")
if (CardId == "BurningPact")
if (CardId == "TrueGrit")
if (CardId == "FeelNoPain")
if (CardId == "Sentinel")
```

仍然坚持：

```text
primitive capability
→ typed neutral contract
→ authored card/orchestration
→ normal BattleAction
→ authoritative commit
→ exact BattleEvent when a real consumer/fact surface exists
```

C0 additionally locks：

```text
Random decides selected membership only
candidate order decides stable multi-exhaust execution order
UI stores RuntimeIds only
Selection resolver rejects duplicate selected objects
multiple selected cards remain multiple exact Exhaust commits
Player exact-N still requires explicit Confirm at the shared Selection UI boundary
```

不得为了 Card Expansion：

```text
重开 sealed CFV
重开 ordinary Upgrade architecture
重开 Wave 1A / 1B / 1C-A / 1C-B / C0 sealed contracts without a concrete regression
把 Widget 变成 Gameplay authority
把 FCardPlayContext / FTriggerContext 扩成 service locator
建立 UniversalResultBus / mutable property bag
建立 TrueGrit-specific selection/exhaust Action
把 C1 merge 误写成未经记录的 standalone seal
```

---

## 11. Stop / next authority

当前 Card Expansion 状态：

```text
main
→ contains Wave 1A / 1B / 1C-A / 1C-B sealed implementation
→ contains sealed Wave 1C-C0 generalized Select-Exhaust capability
→ contains Wave 1C-C1 Hand→DrawPileTop implementation merged by PR #18
→ contains sealed Wave 1D reactive exhaust powers

Wave 1C-C0
→ COMPLETE / VALIDATED / SEALED

Wave 1C-C1
→ COMPLETE / VALIDATED / SEALED

True Grit C1 plan
→ SUPERSEDED / NOT ACTIVE
```

2026-11-13 Wave 1D 已封板，坚毅为已有内容。岿然不动独立内容批已完成并验证，复用格挡 Effect 和自身消耗流程，现有卡牌数值保持。
Card Trigger Source Expansion、multi-enemy、Exhume 等后续机制仍需各自的专门契约与用户授权。

独立 Selection Presentation 已完成 G0–G9 并封板，G9 交付见
`docs/SelectionPresentationG9FSeal.md`；共享 Group 仍由
`docs/SelectionPresentationGroupImplementationPlan.md` 定义。它们不与本
Wave 1 Card Expansion ordering amendment 混为一个授权边界。

Card Trigger Source Expansion、multi-enemy、Exhume zone-move surface 与 Phase 8 均不因 C0/C1 已落地或本轮 Wave 1D 授权而自动展开。
