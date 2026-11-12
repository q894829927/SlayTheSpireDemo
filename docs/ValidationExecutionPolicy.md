# Validation Execution Policy

Updated: **2026-11-12**

This is the repository's durable execution policy. Dedicated design/acceptance documents define required Gates; `docs/Validation.md` records evidence actually obtained. Historical phase instructions do not create new work outside the current authorized task.

## Scope and completion

Validate the changed contract with sufficient evidence, record the result, then continue remaining authorized work. Do not expand validation merely to reconfirm a PASS. Complete the requested scope; do not automatically begin an unrequested phase. An explicit review or manual acceptance dependency still gates dependent work.

Choose validation by impact:

- Documentation-only edits: review the diff, references and consistency. No UE build, Automation or PIE unless the edit changes an executable artifact or the user explicitly requests them.
- C++ changes: use the root UE 5.8 project-generation/build workflow, then the smallest focused Automation suite covering the affected contract. Add/update tests when existing coverage does not prove the changed behavior; avoid tests that only mirror implementation.
- Asset/Blueprint changes: use verified UE-supported editing and the relevant compile/load checks. C++ Automation alone does not establish Blueprint or visual correctness.
- Shared infrastructure changes: include directly affected regression coverage. Broad historical suites, Shipping, all-Blueprint recompilation and parity/seal checks require a concrete affected contract or an explicit acceptance requirement.

The ordinary implementation budget remains one build, one focused Automation run and one focused PIE pass when the current change has a PIE Gate, using UE MCP first. This is an initial scope, not a cap that excuses failures or missing required evidence.

## Evidence reuse and failures

A passing Gate remains valid unless affected code or its proving test/fixture changes, a new failure invalidates it, an applicable final-head requirement applies, or the user requests a rerun. Completed phases are sealed history; reopen their evidence only when a current failure implicates their contract.

On failure, investigate and fix the affected contract, rebuild if required, and rerun only invalidated Gates. Resume at the next unfinished Gate instead of restarting the whole acceptance sequence. If evidence is ambiguous, resolve the specific ambiguity with targeted evidence.

Do not repeat passing PIE, screenshots, log reads, synthetic fixtures, historical-suite runs or independent reviews solely for more confidence. A reviewer or subagent report is not a substitute for actual required evidence. Validation does not require fixed agent roles or duplicate independent proof; delegation follows the session's authorization and is useful only for a distinct bounded task.

## 自动化、MCP PIE 与用户验收

2026-11-12 用户要求：**全项目后续 PIE 检查优先由 agent 使用现有 UE MCP 完成；无法覆盖的项目写出具体步骤交给用户验证。** 此规则适用于卡牌、Native UI／Presentation、Metroidvania 及后续项目工作，不限于 Wave 1D。

确定性的身份、顺序、数值、请求次数、生命周期和回退状态优先用 Automation 证明；实际地图装配、输入、布局、裁切、悬停和动画使用对应 PIE 场景检查。MCP 是执行和取证手段，不降低任何通过条件。截图可证明覆盖到的静态显示，不能代替状态断言或单独证明全程动画无闪烁、无中断。

新验收清单区分自动门槛、PIE 门槛及剩余 `USER ACTION REQUIRED`，并明确无 PIE 门槛的批次。旧文档中的 `MANUAL PIE GATES`／“人工 PIE”不再自动表示必须由用户操作；保留原场景与通过条件，先尝试 MCP。明确要求的用户主观认可或真实设备体验仍由用户提供，历史回执和封板结果不改写。

### MCP PIE 执行流程

1. 从当前专门文档确定需要验证的地图／资产、配置、操作和通过条件，记录实际 HEAD 与影响验收的工作区修改。只补本批缺口；文档修改和无 PIE 门槛的批次不因此追加游戏试玩。
2. 核实当前 UE MCP 连接和工具 schema，优先使用已有工具，不仅凭工具名称假定支持。编辑器未运行时可在授权任务内启动任务自有会话；保留用户已有编辑状态，不能为了测试关闭其未保存工作。视觉检查必须使用实际渲染会话，`-nullrhi` 不能提供视觉证据；音频检查不能使用 `-nosound`。
3. 核对实际地图后启动所需 PIE 模式，确认会话已运行且 Gameplay／UI 已就绪。正常玩家操作场景使用真实 PIE，不能以 Simulate 或 C++ 测试世界冒充生产地图验收。
4. 通过当前控件快照定位目标，执行需要的悬停、点击、按键、拖拽或选择；结合前后状态、日志和画面核对结果。工具返回成功、控件获得焦点或 PIE 启动成功都不是业务通过证据。不得直接改写 HP、牌区或其他权威状态来代替待验操作；仅调用 Gameplay Request 也不能证明鼠标命中和拖拽链路。
5. 按具体检查需要取证：数值／身份／顺序读取状态与日志，静态显示查看实际截图，连续动画问题取得覆盖全过程的可回放画面。键盘替代操作只能证明该路径，不能签收原本要求的鼠标／拖拽行为；截图或工具能力不足时保留未覆盖项。
6. 逐项记录实际结果与证据路径，注明 MCP 执行范围和未执行范围。发现真实失败则在授权范围内修复并重跑受影响项；不把工具返回成功、旧测试 PASS 或待人工确认写成当前通过。
7. 结束任务自有 PIE，注销临时 observer／输入脚本并恢复任务临时配置；不覆盖保存用户原有资产。继续完成其他可执行门槛，最后仅移交无法完成的具体检查。

当前可用入口可从 `list_toolsets / describe_toolset` 查证：`EditorAppToolset` 的 PIE 控制／截图、`SlateInspectorToolset` 的控件快照／交互／截图、`LogsToolset` 的日志和 `AutomationTestToolset` 的测试执行。能力是否足够必须在目标场景核验；某次操作通过不意味着所有卡牌、拖拽、多选或连续录屏均已支持。

2026-11-13 [Wave 1D 补验](references/wave1d/step6/README.md)已验证可用路径：先 `Windows(select)` 选择 PIE 窗口，再 `Hover → Click(left)` 激活确认／结束按钮并读回结果。连续画面可配合本机已有 FFmpeg `gfxcapture=window_title=SlayTheSpireDemo Preview` 录制。若录制受编辑器后台节流影响，可临时关闭 `EditorPerformanceSettings.bThrottleCPUWhenNotForeground`，结束后恢复原值；不保存为项目配置。

### 无法覆盖项目的用户验证清单

仅对已确认的工具／会话限制、无法取得的必要观察证据或明确需要用户判断的项目使用以下格式。填写真实路径、数值和动作，不把占位符或泛泛的“玩一下”交给用户；已完成的检查不要求重复。实际失败仍记录为失败，用户步骤不能将其改成通过。

```text
USER ACTION REQUIRED — 具体检查项
未完成原因：尝试过的工具／操作、实际限制，以及已经验证的部分。
验证版本：实际 HEAD；影响本项的工作区或资产修改。
地图／资产：完整路径；PIE 模式、窗口／分辨率（相关时）。
前置配置：准确的卡组、基础／升级、Status／Relic、角色或场景设置及准备方式。
操作步骤：
1. 打开指定地图，按上述配置启动；预期：具体初始画面和状态。
2. 执行具体输入或选择；预期：具体数值、显示或移动结果。
3. 等待／继续／重开指定流程；预期：具体恢复或清理结果。
通过条件：逐条可判断的结果；主观项目明确需要评价的方面。
反馈与证据：回复通过或失败的步骤编号及实际现象；需要时提供对应截图，
            或从操作前持续到操作恢复的短录像。只请求该项必要证据。
收尾：停止 PIE；需要恢复的临时配置及准确恢复方式。
```

未取得必要证据的项目保持待验，不标记完成或封板。等待用户结果期间继续其他独立、已授权工作；工具缺口不把整个验收批次默认推回用户。

Record exact build/test scope, result and evidence paths once in the applicable validation document. Do not infer Blueprint, PIE, packaged-game or Shipping success from a different check. Do not combine totals from overlapping or differently configured suite prefixes. A checkpoint stores resumable execution state, not new validation policy or authority to commit.

## Historical A2N validation split

The following table is retained as migration reference, not a current task list or authorization to rerun sealed phases. Its historical “Manual PIE Gates — user” column does not assign future execution to the user; the MCP-first workflow above now applies. `docs/Phase6UIA2NNativeHUDRefactor.md` holds the original phase Gates. For forward work, Native-only and retained-Legacy restrictions in `docs/LegacyUIPreservationPolicy.md` take precedence over historical parity/recovery procedures; R14-B remains separately unauthorized.

| Phase | Automated Gates — agent/Codex | Manual PIE Gates — user |
|---|---|---|
| R5 Playback Kernel | Begin accepted/false paths; active Token ownership; exact-token Finish; duplicate/stale Finish no-op; Cancel does not Notify; destruction cleanup; unsupported Record false; Editor Build | Minimal Native PIE smoke only if required by the phase: battle opens, no crash, no permanent input lock. No record-specific animation judging yet. |
| R6 Energy / Block / Shuffle | Frozen Before/After validation; invalid payload false; exact-token Finish; Cancel historical restore; Energy/Block/pile numeric state; timer/transient cleanup | One focused observation of Energy/Block/pile surfaces if the phase plan requires visible parity. Do not replay full battles. |
| R7 Damage | Target identity; frozen IncomingDamage/HP/Block fields; invalid target false; exact-token Finish; stale callback; Cancel restore; destruction cleanup | One Damage scenario: damage number appears once, correct target reacts, number clears, HP/Block visual stays coherent, no duplicate/flicker. |
| R8 Card lifecycle | CardPlayed/CardZoneChanged identity/index validation; formal vs presentation-only input boundary; transient ownership; hide/restore state; destination cleanup; Cancel restore; duplicate/stale callback behavior | One or a few focused card paths: Hand -> PlayArea -> Discard/Exhaust as applicable; verify visible hide/move/retire/restore and no duplicate card/flashback. |
| R9 Status | Exact identity `TargetPresentationId + StatusId + RuntimeSequence`; create/update/remove; exact Widget reuse; invalid lookup false; Cancel frozen-VM rebuild | Focused visible status lifecycle: create, same-identity amount update/reduction, removal, tooltip/row appearance, no duplicate icon. |
| R10 Terminal / PresentationUnavailable | Victory/Defeat/ResolutionFault validation and ordering; historical Outcome surface; PresentationUnavailable remains separate; input lock | One focused visual check per genuinely distinct terminal surface required by the plan; do not use repeated screenshots to prove enum/state values. |
| R11 Dual-stack parity | Deterministic Legacy/Native state/result comparison; focused regression suites; record ordering/final VM parity | Concentrate broad Scenario A-E and Legacy-vs-Native visual parity here rather than repeating it in R5-R10. |
| R12 Cutover | Production WidgetClass/config; build; required focused/aggregate automation; no unintended Legacy runtime path | Production `L_BattleTest` PIE smoke proving the real configuration uses Native and remains playable. |
| R13 Stabilization | Objective regression/fuzz/boundary tests required by the stabilization plan | Manual PIE only for concrete issues found by automated stabilization; no broad exploratory replay by default. |
| R14 Cleanup | Build; reference scan; compile; required Legacy-reference absence checks | Minimal open/run smoke after destructive cleanup when authorized. R14-B Legacy removal remains separately authorized. |
