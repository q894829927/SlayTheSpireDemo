# 岿然不动：内容与生产 PIE 验收

日期：2026-11-13。分支：`main`。基线：`bc4396b`，加本批卡牌与 StyleSet 资产。
运行时代码仍为 `edbb11eab71f2bd0494b82d9a670bd127b4fcdca`。状态：**COMPLETE／VALIDATED**。

## 内容配置

- 新增 `/Game/SlayTheSpireDemo/Data/Cards/Ironclad/Skills/DA_Card_Impervious`：红色、稀有、技能、目标自身，基础／升级均为 2 费。
- 单一 `UGainBlockCardEffect` 配置基础 30／升级 40 格挡，`DefaultDestination=Exhaust`。复用现有格挡管线、自动描述和 `FinishCardPlayAction` 自身消耗事件。
- 卡面自动生成“获得 30 点格挡。\n消耗。”，升级为 40；技能牌沿用正常数值修饰。使用已有 `impervious` 卡图。
- 用户指出首版缺少正确卡框；实际原因是 `DA_CardFaceStyleSet.Config.RareStyle` 尚未配置。补齐 `Banner` 和 `SkillFrame`，引用现有 `banner_rare`、`frame_skill_rare`，布局沿用同形状的已有配置。其余 StyleSet 字段逐项比较保持一致。
- 现有 12 张卡牌的资产与数值保持；本批共新增一张卡牌，当前合计 13 张。

## 验证范围与结果

UE 5.8，普通 D3D12／SM6 渲染编辑器，生产地图 `/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel`，Native HUD、G9 默认开启，`PlayMode_InEditorFloating`、`bSimulate=false`。
本批无 C++ 改动，复用 `edbb11e` 的 `Development Editor | Win64` 构建和既有升级、格挡、消耗事件、反应及 CFV resolver 测试证据；未重跑工程生成、构建或 C++ Automation。

- 通过 UE MCP 创建／配置／定向保存 CardData；`EditorValidatorSubsystem.IsAssetValid` 返回 `VALID`，0 错误、0 警告。
- 关闭作者编辑器后重新启动，读回卡牌、Effect 与卡图；StyleSet 修正后再次在新编辑器中完整读回，两项新增样式及其余配置一致。
- MCP 执行真实拖拽；每个场景用 ViewModel 状态断言并对照 Gameplay 日志核对费用、格挡、精确卡牌、牌区和恢复状态。升级通过现有 `TestUpgradeFirstHandCard` 的真实 `UpgradeCardAction`。

| 场景与操作 | 实际结果／通过条件 | 证据 |
| --- | --- | --- |
| 单卡，3 能量、开场抽 1；打出基础岿然不动 | 能量 3→1，格挡 0→30，消耗 1、弃牌 0、手牌 0，Idle／输入解锁 | `evidence.json` 的 `base`、`gameplay-log.txt` |
| 同配置，真实升级后打出岿然不动+ | 费用仍为 2，格挡 0→40，精确实例 #1 消耗一次；升级名、绿色标题和 40 格挡描述正确 | [升级卡面](upgraded.png)、[出牌录像](upgraded-play.mp4) |
| 基础／升级技能卡框 | 两种卡面均显示金色稀有标题栏和技能框，技能标签、卡图、费用和描述可读 | [基础卡面](base.png)、[升级卡面](upgraded.png) |
| 双能力＋正常格挡修饰 | 先打防御、无惧疼痛、黑暗之拥，再用现有 `TestPhase5CBlockPipeline` 施加敏捷 2／脆弱 3；此时格挡 10。岿然不动预览 24，执行也增加 24；随后无惧疼痛固定增加 3，黑暗之拥抽回精确防御 #4。最终格挡 37、能量 4、消耗 1、手牌 1 | `evidence.json` 的 `combo`、[联动录像](combo-play.mp4) |
| 联动后继续出牌 | 抽回的防御正常拖拽出牌，格挡 37→42、能量 4→3；消耗仍为 1，Idle／输入解锁，无残留卡牌 | `combo.recovery`、同一联动录像 |

组合卡组按配置顺序为无惧疼痛、黑暗之拥、岿然不动、防御；开场抽 4、最大能量 10、seed=1337、无遗物。防御先进入弃牌堆，黑暗之拥经现有洗牌流程将它抽回。精确配置和前后状态见 [evidence.json](evidence.json)，结算顺序见 [Gameplay 日志](gameplay-log.txt)。

录像为实际 PIE 窗口的连续捕获，核对入场、收益、消耗、抽牌与清理；未观察到重复卡牌或残留。工具准备中出现过窗口索引变化和两个 Python 入口名称错误，均未产生 Gameplay 提交；按实时窗口列表选中 PIE、使用已存在的反射方法后检查通过。日志无 Gameplay `ResolutionFault`。

## 收尾

停止 PIE，恢复原卡组、遗物、seed、开场／回合抽牌数、能量和后台 CPU 节流设置，注销 observer、退出任务编辑器。最终新会话读回确认原地图配置未被保存覆盖。
只保存新增卡牌和 StyleSet；用户原有地图、HUD、配置及其他项目修改排除在提交外。原始输出在 `Saved/Impervious/`，日志在 `Saved/Logs/ImperviousReloadPIE.log`、`ImperviousFinalReload.log`。
本批无剩余 `USER ACTION REQUIRED`，独立本地提交，不 push。
