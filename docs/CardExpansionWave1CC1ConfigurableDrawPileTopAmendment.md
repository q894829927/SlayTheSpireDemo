# Card Expansion — Wave 1C-C1 Configurable Hand→DrawPileTop Amendment

Date: **2026-09-08**

Status:

```text
USER-AUTHORIZED AMENDMENT / IMPLEMENTED / MERGED TO main VIA PR #18
PRESENTATION CONTRACT SUPERSEDED INTO SHARED G5 OWNERSHIP PATH
C1 COMPLETE / VALIDATED / SEALED (2026-10-10 INDEPENDENT CLOSURE)
```

2026-10-10 独立收口已完成规定构建、聚焦自动化和 Base／Upgraded Native
PIE，证据提交 `3091762` 后用户明确回复“C1 验收通过，封板”：
**COMPLETE／VALIDATED／SEALED**。当前实测证据及最终回执见
[C1 收口](CardExpansionWave1CC1Closure.md)，本修订的配置／Gameplay 合同不变。

Merge evidence:

```text
PR #18
ffbc164905a875bea5c9ab3dfe0a07df5068b8cc
```

This amendment supersedes the fixed-exact-one count statements and any earlier C1 Presentation statement that requires an in-place Hand→DrawPileTop fade in:

```text
docs/CardExpansionWave1CC1WarcryHandToDrawPileTopPlan.md
```

The shared player-selection Presentation contract is now defined by:

```text
docs/CardSelectionPresentationConstraints.md
```

That document is authoritative for Selection UI confirmation, selected-card visual handoff, destination animation ownership, input-transition consumption, and reuse rules. The G4+G5 production SelectionArea path was subsequently user-validated and sealed; this amendment therefore remains the C1 configuration/Gameplay contract while the shared G5/G6 documents own current visual-lifecycle status.

The user explicitly requires the reusable Effect itself to support a Blueprint-authored number of selected Hand cards.

## Effect contract

The reusable Effect remains:

```text
USelectHandCardToDrawPileTopEffect
```

and exposes explicit Base / Upgraded values:

```text
BaseSelectionCount     >= 0
UpgradedSelectionCount >= 0
```

No sentinel/fallback semantics are used. If upgrade does not change the value, author the same value in both fields.

Runtime exact-N rule:

```text
RequiredCount = Min(EffectiveSelectionCount, CurrentValidHandCandidateCount)
```

with:

```text
EffectiveSelectionCount == 0
→ legal no-op
→ no pending Selection
→ no zone mutation
→ later authored Effects / normal card cleanup continue

no current Hand candidates
→ legal no-op

EffectiveSelectionCount > current Hand candidates
→ clamp to all current valid Hand candidates
```

Selection remains:

```text
Player
exact-N
CancelPolicy = Forbidden
candidates = valid CURRENT Hand CardInstances captured by the shared DeferredSelectionAction at Execute time
```

No Random mode, optional range, arbitrary insertion index or generic zone-selection API is authorized by this amendment.

## Shared Selection execution contract

C1 uses the unified Selection pipeline defined by `docs/CardSelectionRefactorConstraints.md`:

```text
prior Draw / Shuffle work completes
→ UCurrentHandSelectionSource captures CURRENT Hand at Execute time
→ UDeferredSelectionAction establishes the shared Player interactive boundary
→ ordinary USelectionRequestAction / USelectionResolver pending flow
→ explicit UI confirmation submits the validated SelectionResult
→ authored continuation
→ UMoveHandCardToDrawPileTopAction x N
→ exact Hand -> DrawPile commits
→ later authored Effects / played-card cleanup continue normally
```

C1 MUST NOT reintroduce a separate Hand-selection Action, eager candidate capture in `BuildActions()`, or card-specific Selection path.

## Multi-card draw-pile-top ordering

The selected set is canonicalized through the existing Gameplay selection facade to current Hand candidate order. The continuation preserves that canonical result order and builds one exact move Action per selected card.

For canonical selected cards:

```text
A, B, C
```

execution is:

```text
A -> DrawPile.Add(A)
B -> DrawPile.Add(B)
C -> DrawPile.Add(C)
```

therefore final top-to-bottom order begins:

```text
C
B
A
```

This is deterministic and does not make UI click order an implicit Gameplay ordering control.

Presentation consumes the resulting committed zone records in canonical committed order. UI click order may affect transient highlight history only; it MUST NOT redefine Gameplay or DrawPile ordering.

## Description contract

The Effect has a semantic, non-None preview argument default:

```text
DescriptionArgumentName = DrawPileTopCount
```

Automatic card description is fixed Chinese text:

```text
将手牌中的 {Count} 张牌放到你的抽牌堆顶部。
```

`Count` resolves independently per Effect instance:

```text
Base card     -> BaseSelectionCount
Upgraded card -> UpgradedSelectionCount
```

Example:

```text
BaseSelectionCount = 1
UpgradedSelectionCount = 3

Base     -> 将手牌中的 1 张牌放到你的抽牌堆顶部。
Upgraded -> 将手牌中的 3 张牌放到你的抽牌堆顶部。
```

## C1 Selection UI confirmation contract

Selecting the required number of cards is not the same action as confirming the choice.

For C1 Player Selection:

```text
selected count < RequiredCount
→ Confirm disabled

selected count == RequiredCount
→ Confirm enabled
→ pending Selection remains unresolved

player explicitly presses Confirm
→ submit the exact selected RuntimeIds once
```

The final candidate click MUST NOT auto-submit the Selection or double as Confirm.

This behavior belongs to the shared Selection Presentation and MUST be reusable by later Player card-selection Effects.

## C1 Hand→DrawPileTop Presentation contract

The previously discussed in-place fade requirement is withdrawn.

For each committed selected-card fact:

```text
CardZoneChanged
FromZone = Hand
ToZone   = DrawPile
RuntimeId = X
```

Native Presentation MUST use the shared Selection/zone transition to:

```text
exact selected Hand visual for RuntimeId X
→ detach from normal Hand layout for the transition
→ visibly move from its current Hand position to the DrawPile visual anchor
→ complete the transfer at the DrawPile area
→ reconcile Hand layout and DrawCount to committed facts
```

It MUST NOT:

- perform an in-place opacity-only fade as the primary transition;
- replay a DrawPile→Hand draw animation;
- pretend the selected card was discarded or exhausted;
- put this animation inside `USelectHandCardToDrawPileTopEffect`;
- add Warcry/CardId-specific movement code.

This is a reusable selected-card Hand→DrawPile Presentation capability. Future Effects that produce the same committed zone transition MUST reuse it.

## Warcry played-card cleanup contract

The selected Hand card transition and Warcry's own cleanup are separate Presentation responsibilities.

Required observable sequence:

```text
Warcry played
→ Draw Gameplay commit
→ Draw Presentation shown
→ post-Draw Hand displayed
→ shared Selection UI
→ select required card(s)
→ explicit Confirm
→ selected exact RuntimeId card(s) visibly fly Hand → DrawPile
→ Selection Presentation ends
→ Warcry PlayArea visual is visible/available again
→ FinishCardPlay performs Warcry's authored destination
→ existing generic PlayArea → Exhaust Presentation runs
→ resolution completes
```

Warcry MUST NOT receive a dedicated fade/disappear/Exhaust animation for this Effect.

If Warcry exhausts, its final disappearance comes only from the existing generic played-card Exhaust Presentation driven by normal cleanup facts.

Explicitly forbidden examples:

```text
PlayWarcryFadeOut()
Warcry-specific Exhaust animation
SelectHandCardToDrawPileTopEffect-owned Exhaust animation
one hard-coded sequence that combines selected-card transfer with Warcry cleanup
```

## Preserved C1 architecture

`UDeckRuntime::DrawPile` remains bottom -> top with array end as top. UI/Presentation does not gain hidden DrawPile card identities.

Gameplay remains authoritative. Presentation consumes committed facts and MUST NOT mutate Gameplay to make the movement animation work.

The interactive boundary still exists only to ensure the player sees the committed pre-selection state before Selection becomes interactive. It does not make animation completion an authoritative Gameplay trigger.

## Production asset scope

This amendment does not itself authorize automatic modification of user-owned production `.uasset` or `.umap` files by tooling. Production asset changes remain explicit user-authoring / user-authorization work.

## 更新后的 C1 验收内容

持续有效的通过条件：

- 抽牌可见过程完成后，Selection 才可交互，新抽入的合法 Hand 牌可选。
- 选满 RequiredCount 不自动提交；明确确认只提交一次精确 RuntimeId。
- 选中牌经共享 Hand／SelectionArea 路径移动到 DrawPile 锚点，沿用当前 G5／G6 所有权，不恢复旧原地淡出。
- 多选转场按正式 canonical 记录顺序执行，不以点击顺序决定置顶结果。
- Selection 动画保持通用复用，无 Warcry／Effect 专用分支；战吼自身走通用 Exhaust。
- Selection continuation 后正常执行后续 Effects／FinishCardPlay。
- Skip／降级仍按共享协议保持 Gameplay 唯一权威。

历史 PR #18、边界 7/7 和共享 G4+G5 用户视觉验收仍为历史证据。
2026-10-10 收口新增真实升级三／零／canonical 执行证明；一次聚焦范围为
C1 8 项＋共享边界 2 项，共 10/10，另实际完成 Base／Upgraded Native PIE。
证据不相加。用户随后确认“C1 验收通过，封板”，无剩余 C1 门槛；实际
代理 PIE 与最终用户回执分开记录，见收口文档。

No Build, Automation, or PIE gate may be marked PASS without actual execution evidence.
