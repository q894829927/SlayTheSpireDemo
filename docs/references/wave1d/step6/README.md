# Wave 1D 第 6 步：汇总验收与封板

日期：2026-11-13。分支：`main`。实现及本次 PIE 的 HEAD：`edbb11eab71f2bd0494b82d9a670bd127b4fcdca`。
本记录与封板同批提交；封板提交可用 `git log -1 --format=%H -- docs/references/wave1d/step6/README.md` 定位。

**Wave 1D COMPLETE／VALIDATED／SEALED。** 第 4／5 步留下的鼠标按钮与连续动画项目已补验通过，无剩余 `USER ACTION REQUIRED`。
本批只提交文档与验收证据，代码和生产资产未改，不 push。

## 复用的有效证据

| 批次 | 已通过范围 | 依据 |
| --- | --- | --- |
| 第 1 步 `b3449ff` | 接口、升级、层数、时序及来源契约 | [专门设计](../../../CardExpansionWave1DReactiveExhaustPowers.md) |
| 第 2 步 `288cc36` | Draw／Block 双入口、共享定义、零值、失败、上下文与预览 | [第 2 步记录](../../../Validation.md#2026-11-12-wave-1d-第-2-步effect-复用通过) |
| 第 3 步 `02acef2` | 28 个不同用例通过；真实事件、组合顺序、原子构建、来源失效、GC、Continuation | [第 3 步记录](../../../Validation.md#2026-11-12-wave-1d-第-3-步消耗后-effects-列表通过) |
| 第 4 步 `b4dd547`、数值规则 `354fadb` | 内容 20／20、规则 3／3；保存重载、基础／升级、叠加、跨回合、战斗重开、固定收益 | [内容记录](../step4/README.md)、[数值规则](../../../Validation.md#2026-11-12-能力牌数值规则与补充回归) |
| 第 5 步 `ab987bf` | 六项 Integration 与三项相关回归；组合、抽牌边界、遗物队尾、G6、G9、Skip／恢复 | [组合记录](../step5/README.md) |
| 普通构建失败 `fed8aa3` | 20 个不同用例通过；生产 PIE 失败牌不扣费、不移区，正常出牌恢复 | [失败返回记录](../../../Validation.md#2026-11-12-普通出牌构建失败返回) |
| 组合描述 `edbb11e` | 15 个不同用例通过；四个资产保存重载、基础／升级卡面、累计 7 格挡／抽 2 张牌状态说明 | [描述记录](../../../Validation.md#2026-11-12-能力牌-triggereffects-自动描述) |

后续普通入口与描述改动已由后两批更新相关证据，其余检查保持有效。各批重跑按原记录解释，不累计成一次套件结果。
最新构建为 UE 5.8、`Development Editor | Win64`：bundled .NET 工程生成 8.83 s，首次构建 273.21 s，最终增量构建 8.00 s，均通过。本批没有新增 C++ 改动，未重跑构建或 Automation。

## 本次 MCP 生产地图补验

地图 `/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel`，HUD `/Game/SlayTheSpireDemo/UI/Widgets/WBP_BattleHUD_Native`，G9 开启。
使用工作区已有地图／HUD 修改，保留在封板提交之外。任务自有普通渲染编辑器，`PlayMode_InEditorFloating`、`bSimulate=false`、`-nosound`。

主场景沿用第 5 步：seed=1337、开场抽 6、每回合抽 2、最大能量 10、日晷＋算盘，十张基础牌顺序为防御、防御、防御、无惧疼痛、盛怒、防御、黑暗之拥、防御、战吼、燃烧契约。
多选场景清空遗物、索引 8 换防御，并在停止 PIE 后将燃烧契约首个 Effect 的基础／升级选择数临时设为 2；未保存资产，验后恢复为 1。
精确配置、前后状态和录像元数据见 [evidence.json](evidence.json)，真实 Action／牌区顺序见 [Gameplay 日志](gameplay-log.txt)。

通过 `Windows(select)` 选择 PIE 窗口，按控件快照定位，使用 `Hover → Drag` 出牌、`Hover → Click(left)` 选择和确认；本次确认及结束回合均未使用 Enter。
录屏使用本机已有 FFmpeg `gfxcapture`，1490×972，最高 30 fps，最终六段实际平均约 27 fps。临时关闭编辑器后台 CPU 节流后录制，按连续帧核对移动过程；每段保留操作前至恢复后的可回放画面。

| 检查 | 实际结果 | 连续画面 |
| --- | --- | --- |
| 两张能力离场 | 分别进入 Removed，状态持续保留，卡面退出后无残留 | [能力离场](power-departures.mp4) |
| 燃烧契约鼠标确认 | 防御 #6 消耗一次；能力抽 1、卡牌抽 2；格挡 3、手牌 5、抽牌堆 1、消耗堆 1，恢复 Idle | [消耗与三次抽牌](bp-continuous.mp4) |
| 战吼鼠标确认 | 防御 #3 置顶后抽回；战吼 #9 自身消耗一次；格挡 6、手牌 5、抽牌堆 0、消耗堆 2 | [置顶、自身消耗与抽回](warcry-mouse.mp4) |
| 盛怒跨洗牌 | 能力抽回燃烧契约；格挡 15、能量 7、日晷计数 1；移动完成后无悬空牌 | [洗牌与反应](shuffle.mp4) |
| 鼠标结束回合 | 再打一次燃烧契约后单击结束；仅一次下一玩家回合提交，敌人行动一次；最终 HP 80、能量 10、格挡 6、手牌 2，Idle／输入解锁 | [结束回合](endturn-mouse.mp4) |
| 多选消耗 | 原确认的防御 #9／#6 并行离场；新抽 #1／#8／#2／#3 留在手牌；最终格挡 6、手牌 5、消耗堆 2，恢复后无副本或悬空残留 | [多选与穿插抽牌](multi-exhaust.mp4) |

上述全过程未观察到卡牌闪回、重复离场或移动中断。日志无 Gameplay ResolutionFault、断言或错误；抽牌边界、排序、G9 排队与 Skip 的既有证据继续复用。
首次燃烧契约录像受后台节流影响，保留在 `Saved/Wave1DStep6/bp-mouse.mp4`；上表使用关闭节流后重新取得的 `bp-continuous.mp4`。

## 收尾与用户反馈

停止 PIE，逐字段读回确认恢复原卡组、遗物、seed、抽牌数、能量、燃烧契约选择数和后台节流设置；注销 observer，退出任务编辑器。地图与临时资产配置均未保存。
原始 MCP 输出、连续帧检查图和完整日志留在 `Saved/Wave1DStep6/`、`Saved/Logs/Wave1DStep6PIE.log`，未纳入提交。

用户提出的固定能力收益、无惧疼痛累计 n、两张能力一致的 Trigger＋Effects 描述，以及 Status 队首／Relic 队尾，均已落实并有相应证据。
本轮无新增用户观感回执；原人工项目由本次 MCP 输入和连续录像补验关闭。后续卡牌机制按独立任务确定。
