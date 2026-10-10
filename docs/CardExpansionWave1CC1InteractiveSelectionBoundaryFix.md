# Card Expansion Wave 1C-C1 — Interactive Selection Presentation Boundary Fix

Date: **2026-09-08**

Status:

```text
IMPLEMENTATION AUTHORED
BUILD PASS (2026-09-08 review)
FOCUSED AUTOMATION PASS (7/7, 2026-09-08 review)
HISTORICAL PIE REQUIREMENT SATISFIED BY 2026-10-10 C1 CLOSURE
C1 COMPLETE / VALIDATED / SEALED (2026-10-10 INDEPENDENT CLOSURE)
```

当前状态（2026-10-10）：**COMPLETE／VALIDATED／SEALED**，用户对证据提交
`3091762` 明确确认“C1 验收通过，封板”，
见 [C1 收口](CardExpansionWave1CC1Closure.md)。当前 Effect 显式注入交互边界
delegate，Writer 显式传播；Native 普通选牌与强制候选路由隔离，G9 强制
选择清空未执行输入。末尾 2026-09-08 review 的 Queue Outer／FastInput
风险是历史实现评审，已被后续统一 Selection 与 Native/G9 实现取代，不能
解释为本次仍待修复的现行实现。正文是原迁移过程，不能覆盖现行协议。

## 1. Player-visible failure

Warcry-style authored order:

```text
Draw
→ Select current Hand card
→ move selected exact CardInstance to DrawPile top
→ normal card cleanup
```

Gameplay committed Draw before Selection, but the player saw the Selection UI before the Draw presentation played.

Observed symptom:

```text
player is asked to choose a card
→ only after the choice does the Draw animation play
```

The CardData Effect order was correct and must not be reversed.

## 2. Root cause

`UDrawCardsAction` correctly schedules concrete `UDrawCardAction` work ahead of the deferred selection, and `UDeferredHandSelectionAction` correctly reads CURRENT Hand at Execute time.

The failure was between Gameplay and Presentation timelines:

```text
Draw Gameplay commit
→ Draw Presentation Record buffered in active Resolution
→ SelectionRequestAction becomes async CurrentAction and waits for player
→ ActionQueue remains busy
→ ordinary stable-boundary Presentation seal cannot occur
→ pending Selection was exposed directly through the ViewModel anyway
```

Therefore Gameplay truth was already correct, but visible historical state had not caught up.

## 3. Required invariant

Gameplay must never wait for Presentation playback.

Correct interactive ordering:

```text
prior Gameplay commits
→ interactive boundary freezes/seals committed prefix
→ immediately open continuation Presentation segment
→ Gameplay may enter authoritative pending Selection
→ UI hides that Selection while its displayed revision is behind the sealed boundary
→ Presentation plays/catches up
→ Selection RuntimeIds become player-visible
→ player resolves Selection
→ Gameplay continuation executes
```

Only input exposure waits for display catch-up. BattleAction execution does not wait for animation completion or tokens.

## 4. Implementation

### Queue read-only interactive scope

`UBattleActionQueue` now supports a narrowly validated synchronous read scope for the current boundary Action.

During that read only, normal command-busy reporting ignores the current boundary/tail so the existing player-facing snapshot builder can be reused. Queue mutation remains rejected; the Queue never pumps or advances inside the read scope.

The queue also supports atomically rebinding already-authored pending Actions to the next Presentation writer.

### BattleManager boundary

`ABattleManager::AdvancePresentationAtInteractiveSelectionBoundary(...)`:

```text
validate exact current boundary Action
→ AdvanceStateRevision
→ build player-facing read snapshot through the controlled read-only scope
→ leave scope
→ freeze snapshot while real Gameplay busy state is visible again
→ seal current Presentation Resolution
→ enqueue deferred public delivery
→ schedule normal delivery
→ begin next Presentation Resolution with the same origin
→ return continuation writer
```

Presentation failure remains Presentation-only and returns an unavailable/empty writer; it does not request Gameplay ResolutionFault.

### Deferred current-Hand selection

Only when an actual non-zero selection with candidates exists:

```text
build CURRENT Hand candidate set
→ establish interactive Presentation boundary on a real BattleManager queue
→ rebind pending tail Actions to continuation writer
→ create ordinary SelectionRequestAction with continuation writer
→ enqueue selection at front
```

Standalone/unit queues without a BattleManager outer keep the existing pure Gameplay behavior.

### ViewModel exposure gate

When committed Presentation owns display, pending card selection is exposed only if:

```text
Displayed BattleId/StateRevision
==
latest frozen Presentation boundary BattleId/StateRevision
```

C0-style selection without a preceding newly sealed boundary remains immediately visible because its displayed baseline already matches. Warcry Draw→Selection remains hidden until the Draw boundary is displayed.

## 5. Focused regression test

New test:

```text
SlayTheSpireDemo.CardExpansion.Wave1CC1.DrawPileTop.Presentation.DrawBeforeSelectionBoundary
```

It validates:

```text
Gameplay selection is already pending after Draw
newly drawn RuntimeId is already a Gameplay candidate
Presentation-owned ViewModel hides the pending selection before catch-up
first Envelope contains CardPlayed then DrawPile→Hand
first Envelope contains no Hand→DrawPileTop
applying first FinalSnapshot makes pending selection visible
newly drawn card is selectable
selection resolution produces second Envelope
second Envelope contains exact Hand→DrawPileTop then played-card cleanup
```

The C1 focused prefix therefore increases from **6 tests to 7 tests**.

## 6. Validation required after this fix

The previously reported C1 Build PASS and 6/6 focused Automation PASS are invalidated by this C++/test change.

原修复后的门槛；本次收口只补独立视觉证据，复用有效共享协议：

```text
[x] Development Editor Win64 构建通过（2026-10-10 新测试批次）
[x] 聚焦 C1 8 项＋共享边界 2 项，10/10 通过（历史 7/7 不相加）
[x] 基础／升级战吼抽牌可见过程完成后再开放选择
[x] 实际 Native 候选按钮可选新抽入的牌，选满仍等待明确确认
[x] 精确选中实例到达 DrawPile 顶部，下一次 Draw Action 抽回同一实例
[x] 战吼通用消耗一次，后续正常输入恢复
[x] 最终用户封板回执：2026-10-10 明确确认“C1 验收通过，封板”
```

No unrelated C0/Phase6/Phase7 aggregate rerun is required unless a concrete failure implicates those contracts.

Review validation (2026-09-08, base HEAD `d9d12ec`): fixed the interactive test's missing `Actions/BattleActionQueue.h` include (C2027 and cascading C2661). Standard bundled UE 5.8 project generation and Development Editor build succeeded. Focused prefix passed 7/7, exit code 0; evidence: `Saved/Logs/SelectionBoundaryReview.log`. Manual PIE remains USER ACTION REQUIRED. Review also identified that fast-input skip/retry can submit the same click into the newly exposed selection, and the boundary Action discovers the BattleManager/continuation writer through Queue Outer instead of explicit context. These runtime review findings are not fixed by the include correction.
