# SlayTheSpireDemo Agent Instructions

## Project Goal

This is an Unreal Engine 5.8 C++ learning/demo project inspired by Slay the Spire combat architecture.

Build a small, extensible and deterministic card-battle framework that supports reusable card effects/actions, deck zones, statuses, relic triggers, modifier pipelines and event-driven interactions without hard-coded combinations.

The battle-resolution flow is:

```text
CardData / CardInstance
→ CardEffect
→ BattleAction
→ BattleActionQueue
→ Operation Spec
→ Modifier Pipeline
→ Commit
→ BattleEvent
→ Trigger listeners
→ New BattleAction
→ BattleActionQueue
```

`BattleStateMachine` controls turn flow. `BattleActionQueue` controls execution order. Modifier pipelines handle deterministic pre-commit modification. Events and triggers handle post-commit reactions.

## Documentation Sources and Priority

Project status and phase dependencies live in `docs/DevelopmentPhases.md`. Architectural background and durable design decisions live in `docs/Architecture.md`. Validation execution policy lives in `docs/ValidationExecutionPolicy.md`; trusted validation evidence lives in `docs/Validation.md`.

Use a dedicated design or implementation document for the goals, migration plan, ordering, fallback strategy and acceptance criteria of a specific initiative. Use `docs/CODEX_GOAL_CHECKPOINT.md` only as the resumable execution state of one Goal, including the current HEAD, completed work, next action and tests already run. A checkpoint records progress; it does not define global rules or override durable project documents.

### Source-of-truth priority

When project documents disagree:

1. Explicit instructions in the current user request.
2. The applicable dedicated design, implementation or acceptance document.
3. Directory-specific `AGENTS.md` files.
4. This root `AGENTS.md`.
5. Project-wide summary/history documents.

Directory rules apply to their subtrees. Consult documents relevant to the changed contract; these links are navigation, not a mandatory reading list for every edit.

Do not silently choose between contradictory project documents. If a conflict materially affects implementation, identify it before making dependent changes.

## Global Architecture Invariants

### Gameplay authority

Only Gameplay owns authoritative battle, combatant, deck, card, status and turn state.

UI, ViewModel and Presentation may request Gameplay and display frozen state, but must not mutate or duplicate Gameplay truth.

### BattleAction

Authoritative battle-resolution mutation occurs through `BattleAction` and `BattleActionQueue`, unless an existing documented architecture contract explicitly defines another ownership boundary.

Actions may enqueue dependent actions, but must never pump or manually advance the queue. Dependent batches required for one logical chain must be queued before the current action finishes.

### Determinism

The same initial state, input sequence and RNG seed must be reproducible. Correctness and ordering must not depend on frame rate, animation timing, UObject address, actor discovery order, delegate registration order or unstable container iteration.

Use explicit deterministic ordering keys.

### Events and triggers

A `BattleEvent` is an immutable-by-contract fact describing something that already committed.

A Trigger is a read-only rule that decides whether it reacts and builds new `BattleAction` objects. Events and triggers do not directly mutate Gameplay or drive the queue.

### Definitions and runtime state

Shared definitions such as `UCardData`, `UStatusData`, CardEffects, Modifiers and Triggers are immutable runtime configuration. Mutable state belongs to runtime instances and owning containers.

```text
CardData != CardInstance
StatusData != StatusInstance
```

### Generic architecture

Prefer reusable Actions, typed Modifiers, Events, Triggers and data composition. Do not add concrete card/status/relic combination checks or content-specific battle rules.

Do not introduce speculative frameworks, dependencies or future-phase mechanisms without a concrete implemented need. In particular, do not introduce a universal modifier context, a persistent Trigger Registry, premature GAS migration, or model a Relic/Keyword as a Status.

### 能力牌数值规则

能力牌（Power）自身效果及其施加的持续能力反应，数值由该能力的配置、升级和累计施加量决定，不受力量、敏捷、脆弱等外部数值修饰。
通过通用 Effect／Action 配置表达该规则，不按具体 CardId／StatusId 特判。

## Gameplay and Presentation

Gameplay commits immutable Presentation Records and continues independently. Presentation may lock UI input for readability, but never blocks Gameplay or owns its state. Presentation failure, timeout, skip, missing callback or disablement must not request a Gameplay `ResolutionFault`.

Presentation and UI subtrees define their historical-state, playback and input contracts in their own `AGENTS.md` files.

## Retained Legacy Battle UI

The following former Legacy battle UI assets are intentionally retained in the deprecated archive only for historical/reference inspection and explicitly authorized emergency recovery:

```text
/Game/SlayTheSpireDemo/UI/Out/Legacy/WBP_BattleHUD
/Game/SlayTheSpireDemo/UI/Out/Legacy/WBP_BattleCard
/Game/SlayTheSpireDemo/UI/Out/Legacy/WBP_BattleStatus
```

They are permanently deprecated for normal forward development. The Native battle UI is the sole active implementation stack. Follow `docs/LegacyUIPreservationPolicy.md` and the UI-directory `AGENTS.md` rules.

Do not add new production/test runtime references to the retained Legacy assets, restore a Legacy Presenter/default, implement new behavior in Legacy, dual-write Native changes into Legacy, or use Legacy as a new regression-test execution target. Production runtime Legacy HUD/Card/Status dependency count must remain `0`.

R14-B destructive removal is not required under the current project decision and remains not authorized. Do not delete, rename, move, or fix redirectors for those Legacy assets without a separate explicit user request. Likewise, do not restore Legacy runtime fallback for recovery without a new explicit user authorization.

## Development Order and Scope

Respect explicit phase dependencies. Do not skip ahead unless the user explicitly requests it.

Complete the requested implementation, relevant validation and documentation within the authorized scope. Routine local edits, builds and focused tests do not need repeated permission. Resolve routine implementation choices from context; raise material contract conflicts or missing authorization before dependent work.

Preserve unrelated user changes and keep changes coherent and explainable for learning. Avoid unrelated refactors, public API/asset renames, plugin changes, engine-association changes and build-setting changes. New third-party dependencies require approval.

Do not intentionally commit generated or local files:

```text
Binaries/
DerivedDataCache/
Intermediate/
Saved/
.vs/
*.sln
*.slnx
```

## Validation

Follow `docs/ValidationExecutionPolicy.md` for change-proportional validation, reruns, MCP-driven PIE and user handoff. Documentation-only edits do not require UE builds or Automation. Passing evidence remains valid until affected changes, failures or an explicit rerun requirement invalidate it.

后续全项目需要 PIE 检查时，由 agent 优先通过现有 UE MCP 执行，包括实际地图运行、可覆盖的输入操作、画面观察和状态／日志核对。先核实工具能力并完成可执行部分，不因清单写着“人工 PIE”就直接交给用户；具体通过条件与明确要求的用户主观反馈保持有效。

仅将工具无法覆盖、会话受阻或确需用户判断的剩余项目标为 `USER ACTION REQUIRED`。每项须用中文写明未完成原因、已尝试的工具、验证版本、地图／资产与配置、编号操作步骤、逐步预期及通过条件、需要返回的结果／截图／录像；模板见验证执行规则。不能只写“请手动测试”。

Report only validation actually performed. C++ Automation alone does not prove Blueprint graphs, visual behavior, PIE or packaged-game acceptance. MCP call success alone does not prove a Gameplay response or a visual pass; verify the actual outcome. Unverified required gates remain pending and cannot support sealing.

### UE 5.8 PowerShell Project and Build Commands

For this project, use the bundled UE 5.8 .NET runtime and the following PowerShell commands. The standard compile workflow is to run the project-file generation command first, then the editor build command.

1. Regenerate Visual Studio project files:

```powershell
& "E:\Unreal engine\UE_5.8\Engine\Binaries\ThirdParty\DotNet\10.0\win-x64\dotnet.exe" "E:\Unreal engine\UE_5.8\Engine\Binaries\DotNET\UnrealBuildTool\UnrealBuildTool.dll" -ProjectFiles -project="E:\UE_DEMO\SlayTheSpireDemo\SlayTheSpireDemo.uproject" -game -engine -2022
```

2. Compile the editor target:

```powershell
& "E:\Unreal engine\UE_5.8\Engine\Build\BatchFiles\Build.bat" SlayTheSpireDemoEditor Win64 Development -Project="E:\UE_DEMO\SlayTheSpireDemo\SlayTheSpireDemo.uproject" -WaitMutex -FromMsBuild -2022 -architecture=x64
```

The first command regenerates `.sln`/`.slnx` files; it does not compile the project. The second command is the command equivalent to Visual Studio's project `生成(U)` for the `Development Editor | Win64` configuration. Do not replace these with a system `dotnet` invocation; UE 5.8 requires the bundled .NET 10 runtime.

## Documentation

### 卡牌资料维护

- 新增卡牌时，必须在同一批次更新 `docs/CardCatalog.csv`；修改已有卡牌信息时同步更新对应记录。
- 一张牌一行，沿用 `CardId、名称、归属、类型、稀有度、基础费用、升级费用、基础效果、升级效果` 九列。
- 基础版与升级版分别记录完整效果；“消耗”等关键词写入对应版本的效果。表内只维护卡牌信息。

### 验收清单语言

今后新增或更新的验收清单必须使用中文，包括操作步骤、预期现象、
通过条件、待办说明及面向用户的验收反馈。代码标识符、资产路径、
命令、提交编号和 `USER ACTION REQUIRED` 等固定状态标记可保留原文。

### Local commit batches

For the current Native/G9 work and subsequent modifications, finish each coherent
batch with its relevant tests and documentation, run the required checks, and
create a separate local commit before starting the next batch. Manual acceptance
may remain explicitly pending in an implementation commit; it must never be
reported as completed or sealed. Preserve unrelated work, exclude generated/local
files, and do not push unless the user requests it.

`AGENTS.md` files define how work must be performed. The `docs/` directory defines what the project is, what has been implemented and how phases are accepted.

When a meaningful phase changes:

- update the current phase state;
- update acceptance evidence;
- update durable invariants if architecture changed;
- keep status consistent across the relevant documents;
- do not add daily implementation trivia to this root file.

### Goal checkpoint policy

When work must pause, finish the smallest coherent edit when safe, leave the working tree resumable, and update `docs/CODEX_GOAL_CHECKPOINT.md` with the current HEAD, exact completed state, next action, known blockers and validation already performed. On resume, treat the checkpoint as navigation aid and verify it against the working tree and durable source documents before relying on it.
