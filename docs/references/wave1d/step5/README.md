# Wave 1D 第 5 步组合验收

日期：2026-11-12。分支 `main`，基线 HEAD `354fadb6c1b693e057091117573c12c9d467c0e3`，加本批测试改动。
本记录与测试同批提交，验证版本为 `ab987bf9eac0922fffd55f21ef4e11f3e9371b1c`。
运行时代码和能力资产与 `b4dd547` 一致。用户已有 Native HUD、编辑器配置和 Cat-B 修改保持原样，未纳入提交。

**本批自动门槛通过。2026-11-13，第 6 步已补齐鼠标按钮与连续动画检查，Wave 1D COMPLETE／VALIDATED／SEALED。** 见[封板记录](../step6/README.md)；下文保留当时执行结果及原操作清单。

## 构建与自动化

UE 5.8 bundled .NET 工程生成 **5.68 s**；最终 Development Editor Win64 构建 **6.80 s**，均成功。
本地日志：`Saved/Logs/Wave1DStep5ProjectFiles.log`、`Wave1DStep5Build-final.log`。

| 范围 | 结果与证据 |
| --- | --- |
| MCP 首轮 `SlayTheSpireDemo.CardExpansion.Wave1D.Integration` | [5／6 通过](automation-first.json)，G6 用例失败 |
| G6 夹具修正及相关回归 | [4／4 通过，0 错误、0 警告](automation-repair.json) |
| Burning Pact 顺序断言补强后，单独重跑 `SelectionCardChains` | [1／1 通过，0 错误、0 警告](automation-order.json)，UnrealEditor-Cmd／NullRHI，退出码 0 |

首轮 G6 夹具接收了不支持的 CardPlayed，且未推进完成回调。改为在选择边界初始化 Group 播放夹具，并推进既有 ticker 后通过。
首轮其余五项中，`SelectionCardChains` 由最终单项结果替代；其余通过结果复用。共覆盖六项新增测试及三项相关回归，不把重复运行相加。

新增测试前缀为 `SlayTheSpireDemo.CardExpansion.Wave1D.Integration.`：

| 用例 | 已验证行为 |
| --- | --- |
| `DualPowersStableOrder` | 交换两种能力施加顺序；按 RuntimeSequence 各反应一次，抽牌跨洗牌后才轮到下一反应 |
| `SelectionCardChains` | Burning Pact：能力抽 1 → 能力格挡 → 原卡抽 2；Warcry：原抽牌、选择置顶、自身消耗、精确卡牌抽回，均不重复 |
| `MultiSelectDrawKeepsGroup` | 原确认两张牌独立消耗，新抽牌不加入；反应不继承 Group；实际 Controller 接受并行，reducer 最终手牌一致、标记清空 |
| `DrawBoundaries` | 满手牌仅填空位、空牌库结束、从现有 Draw 跨洗牌继续抽；无 Presentation 时正常完成 |
| `RelicTailAfterPowerContinuation` | 真实能力与 Burning Pact 链引发洗牌；日晷／算盘收益在整张牌离场之后、下一张牌之前 |
| `G9QueuedPowersAndRecovery` | 两张牌 FIFO、一次结束回合；Skip／reconcile 清除旧请求，旧回调不重复收益，重新输入可用 |

三项相关回归：`Wave1D.Content.BaseUpgradeRealPlay`、`SelectionPresentation.G2.FutureMemberInterference`、`SelectionPresentation.G6.ParallelVisualSerialReducer`，均使用 `SlayTheSpireDemo.` 完整前缀，其中第一项位于 `CardExpansion.` 下。

## MCP 生产地图结果

地图 `/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel`，D3D12，Native HUD，窗口 1727×1087；通常使用 F11 视口 PIE。
G9 实际运行配置为 `bEnableG9BufferedPlayerInput=true`，包括 Skip 场景。
使用 EditorAppToolset 启停 PIE，SlateInspector 的 Hover／Drag／Click／PressKey／Screenshot，ObjectTools 读取运行中 ViewModel，并核对 [Gameplay 日志](pie-log.txt) 和 [状态摘要](pie-state-summary.json)。截图均已实际查看。

| 场景 | 实际输入与结果 |
| --- | --- |
| 双能力、Burning Pact | 拖出两种能力；拖出燃烧契约，点击防御选择，Enter 确认。格挡 3、手牌 5、抽牌堆 1、消耗 1；[双状态](pie-both-powers.png)、[结算结果](pie-bp-result.png) |
| Warcry | 拖出战吼，选择新抽的 `Defend#3`，Enter 确认；同一牌置顶后抽回，战吼仅消耗一次，格挡 6，手牌 5。[结果](pie-warcry-result.png) |
| 跨洗牌与空牌库 | 主场景盛怒把燃烧契约洗回并抽入，能力 +3、算盘 +6；另一个空 Draw／Discard 场景盛怒正常结束，未多抽或锁住 |
| 遗物阈值 | [七张卡配置](pie-relic-fixture.json)：先验证空牌库，再真实循环三次防御→盛怒→反应洗回防御。三次结束 Block 为 17／31／45，日晷计数为 1／2／0，第三次能量 8→10。[最终画面](pie-relic-final.png) |
| 多选与 G6 | 两张防御确认后同时淡出；只消耗 `Defend#9/#6`，反应抽牌加原卡抽牌共 4 张，最终手牌 5、Block 6、Exhaust 2、Idle。[并行采样](pie-multi-moving.png)、[收尾](pie-multi-result.png) |
| 满手牌 | 能力层数各 3，手牌 10、Draw 3；盛怒消耗后黑暗之拥请求抽 3，实际补入 1，最终手牌 10、Draw 2、Block 3、Exhaust 1、Idle。[结果](pie-full-result.png) |
| G9 排队与结束回合 | 反应期间 ViewModel 为 Resolving／locked；拖出并确认下一张盛怒，随后聚焦结束回合并 Enter。实际请求 `SeeingRed#6` → `#13`，再进入下一回合；各执行一次，最终 HP 74、Hand 2、Exhaust 3、Idle。[排队中](pie-g9-during.png)、[下一回合](pie-g9-final.png) |
| 播放中 Skip 与恢复 | 在 G9 开启时提交盛怒并排入第二张；MCP 在 UE 控制台执行 Python，调用运行中 HUD 的既有 `skip_presentation()`。调用前 locked，之后 Idle、Exhaust 1、Block 3；第二张未执行。重新拖出它后 Exhaust 2、Block 6，无残留牌。[Skip 后](pie-skip-after.png)、[恢复出牌](pie-skip-restored.png) |

Skip 使用本地 `Saved/Wave1DStep5/Skip.py`，调用时间为日志 UTC `07:36:50.850`。控制台由 MCP 的 FillForm／PressKey 操作，未新增运行时调试接口。
曾尝试仅改内存 CDO 关闭 G9，PIE 回读仍为 true，未据此记录关闭模式通过；CDO 原值已恢复。

主场景配置见 [pie-fixture.json](pie-fixture.json)。多选及满手牌使用未保存的内存测试定义：

- [多选配置](pie-multi-fixture.json)：`/Game/__Wave1DValidation/DA_SelectTwoProbe`，Self 技能，1 费、Discard，现有 SelectExhaust(2) → Draw(2)，使用燃烧契约图像。
- [满手牌配置](pie-full-fixture.json)：`/Game/__Wave1DValidation/DA_FullHandProbe`，Self 技能，0 费、Removed，ApplyStatus(FeelNoPain,3) → ApplyStatus(DarkEmbrace,3) → Draw(10)。仅用于准备边界状态。

PIE、observer 和任务编辑器已退出。地图六项临时配置逐字段恢复，HUD CDO 原值恢复；未保存地图、探针或用户 HUD。
完整本地输出在 `Saved/Wave1DStep5/`、`Saved/Logs/Wave1DStep5Editor-final.log`。日志中的 Epic 遥测网络警告及一次 MCP 文本框聚焦警告与 Gameplay 无关；本轮 PIE 未出现 Gameplay ResolutionFault。

## USER ACTION REQUIRED — 鼠标按钮与连续动画

此历史待办已在[第 6 步](../step6/README.md)通过 MCP 鼠标输入和连续录像关闭，无需重复执行下列清单。

原因：本会话 MCP 单击／双击确认和结束回合按钮只取得焦点，Enter 才提交请求。MCP 已完成拖拽、选择、状态和画面采样；现有工具无连续录屏接口，仍需观看完整移动过程。本清单同时覆盖第 4 步保留的能力离场观感。

验证版本为本页首段所定位的本批提交，保留用户已有 `WBP_BattleHUD_Native` 工作区修改。
地图及窗口同上，生产 HUD `/Game/SlayTheSpireDemo/UI/Widgets/WBP_BattleHUD_Native`，G9 开启。

| 简称 | 完整资产路径 |
| --- | --- |
| 无惧疼痛 | `/Game/SlayTheSpireDemo/Data/Cards/Ironclad/powers/DA_Card_FeelNoPain` |
| 黑暗之拥 | `/Game/SlayTheSpireDemo/Data/Cards/Ironclad/powers/DA_Card_DarkEmbrace` |
| 燃烧契约 | `/Game/SlayTheSpireDemo/Data/Cards/Ironclad/Skills/DA_Card_BurningPact` |
| 战吼 | `/Game/SlayTheSpireDemo/Data/Cards/Ironclad/Skills/DA_Card_Warcry` |
| 盛怒 | `/Game/SlayTheSpireDemo/Data/Cards/Ironclad/Skills/DA_Card_SeeingRed` |
| 防御 | `/Game/SlayTheSpireDemo/Data/Cards/Ironclad/Skills/DA_Card_Defend` |
| 日晷 | `/Game/SlayTheSpireDemo/Data/Relics/DA_Relic_Sundial` |
| 算盘 | `/Game/SlayTheSpireDemo/Data/Relics/DA_Relic_Abacus` |

1. 停止 PIE，选中地图 `BP_BattleManager`，记录原卡组、遗物、seed、开场／回合抽牌数、最大能量。临时设置 seed=1337、开场抽6、每回合抽2、能量10、遗物为日晷和算盘。所有卡牌使用基础版。
2. 卡组索引 0–9：**防御、防御、防御、无惧疼痛、盛怒、防御、黑暗之拥、防御、战吼、燃烧契约**。启动视口 PIE。预期首手依次为无惧疼痛、黑暗之拥、燃烧契约、战吼、盛怒、防御。
3. 观察或录制：依次拖出两种能力和燃烧契约，点击防御，再用鼠标单击“确认”。预期能力正常离场、选择牌消耗、三张新牌入手；确认只提交一次，输入恢复。重点看移动是否闪回、重复或中断。
4. 拖出战吼，选一张防御并鼠标确认。预期防御置顶后由能力抽回，战吼消耗一次，选择界面关闭。随后拖出盛怒；预期洗牌、抽回燃烧契约、能力与算盘显示更新，完成后无悬空牌。
5. 鼠标单击“结束回合”。预期只结束一次，敌人行动后正常进入下一回合。若单击未提交，请记录按钮状态及短录像；不要用 Enter 将该项记为鼠标通过。
6. 多选连续观感：停止 PIE，在 Content Browser 复制燃烧契约到临时 `/Game/__Wave1DValidation/DA_SelectTwoManual`。把 CardId 改为 `Wave1DSelectTwoManual`，首个 SelectExhaust Effect 的 BaseSelectionCount／UpgradedSelectionCount 都改为 2，其余保持。卡组索引 8 改防御、9 改这个副本，遗物清空，其余同第 1–2 步。
7. 再次 PIE，打出两种能力和测试副本，选两张防御并确认。预期原两张牌并行离场，中途抽入的新牌留在手牌，后续抽牌正常完成；最终 5 张手牌、2 张消耗、无残留视觉。数值已有自动与 MCP 证据，此处重点检查完整动画。
8. 收尾：停止 PIE，恢复第 1 步原配置，不保存临时地图；移除自己在第 6 步创建的测试副本。

通过条件：鼠标确认／结束回合各提交一次；上述连续移动无闪回、重复副本、中断或操作恢复后悬空残留。
反馈请注明“按钮通过／失败、连续动画通过／失败、多选通过／失败”；失败时附步骤编号和从操作前到恢复后的短录像。
