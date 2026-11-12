# 卡牌 UI 工作流验收

2026-11-13，**COMPLETE／VALIDATED**。验收基线 `main@f3125e2890e642eb808a719b2dad1e713cabe9e1`，加本批样式、编辑器校验和测试代码。
本记录与实现同批提交；后续制作遵循[卡牌 UI 配置与验收流程](../../CardUIAuthoringWorkflow.md)。

## 实际改动与自动验证

- 生产 `DA_CardFaceStyleSet` 补齐 `RareStyle.AttackFrame`、`RareStyle.PowerFrame`，复用同牌型既有位置尺寸。其余配置与现有卡牌数值保持。
- `UCardFaceStyleSet::IsDataValid` 在编辑器检查贴图、位置尺寸、已配置颜色和三档稀有度的完整性，错误定位到字段。
- UE 5.8 工程生成 **10.15 s**，`Development Editor | Win64` 构建 **33.18 s**，通过。
- MCP Automation：`SlayTheSpireDemo.CFV` **5／5 通过，0 错误／警告，0.099633 s**。范围：`CardMetadataContract`、`VisualResolver`、`WidgetStyle`、新增 `ProductionStyleMatrix` 与 `StyleSetValidation`。生产矩阵覆盖 3×3×基础／升级共 **18 组**。
- 新编辑器重载 StyleSet，与保存值一致。13 张正式 CardData 和 StyleSet 共 **14 个资产 VALID，0 错误／警告**；13 张牌均为 Red，牌型分为 4 攻击、6 技能、3 能力。资产原有稀有度保持，完整实读见 [evidence.json](evidence.json)。

## MCP 生产地图检查

地图 `/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel`，生产 `WBP_BattleHUD_Native`／`WBP_BattleCard_Native`，真实 `PlayMode_InEditorFloating`，截图 1491×972。使用工作区已有地图／HUD 修改；任务编辑器采用 `-NoSound`。

用临时 CardData 复用打击、防御、无惧疼痛的插画和 Effects，各组合 Common／Uncommon／Rare；未保存测试卡、未修改正式卡牌。开场全抽 9 张，种子 42，能量 30，无遗物。

逐张悬停展开，确认牌型背景／框形、稀有度颜色、标题栏、费用、类型文字、插画和描述均显示完整。九种基础卡面通过：

| 牌型 | Common 灰 | Uncommon 蓝 | Rare 金 |
| --- | --- | --- | --- |
| 攻击 | [画面](Attack-Common.png) | [画面](Attack-Uncommon.png) | [画面](Attack-Rare.png) |
| 技能 | [画面](Skill-Common.png) | [画面](Skill-Uncommon.png) | [画面](Skill-Rare.png) |
| 能力 | [画面](Power-Common.png) | [画面](Power-Uncommon.png) | [画面](Power-Rare.png) |

通过现有 `TestUpgradeFirstHandCard` 的真实 Upgrade Action，分别检查三种牌型的升级显示：

| 代表组合 | 观察结果 | 截图 |
| --- | --- | --- |
| Uncommon 攻击 | 绿色名称与 `+`，描述 6→9 伤害；蓝色攻击框保持 | [升级攻击](Attack-Uncommon-Upgraded.png) |
| Rare 能力 | 绿色名称与 `+`，触发收益 3→4 格挡；金色能力框保持 | [升级能力](Power-Rare-Upgraded.png) |
| Uncommon 技能 | 绿色名称与 `+`，描述 5→8 格挡；蓝色技能框保持 | [升级技能](Skill-Uncommon-Upgraded.png) |

实际输入：升级攻击牌经拖拽选牌、点击敌人造成 9 伤害；升级稀有能力牌拖至玩家后施加 4 层无惧疼痛；稀有攻击牌经拖拽选牌、点击敌人造成 6 伤害。最终敌人 HP **135／150**、能量 **27／30**、手牌 **6**，交互 **Idle**、输入解锁。对应卡牌身份和状态均在 `evidence.json`。

自动测试弹出的 Message Log 曾遮挡目标点击；关闭该浮窗后完成上述输入检查。操作步骤记录为实际完成的拖拽与目标点击。连续播放沿用未受本批影响的既有验收，本批未重跑录像检查。

停止 PIE 后逐项恢复原卡组、遗物、抽牌数、种子、能量和后台 CPU 节流，注销 observer、退出任务编辑器。未保存临时地图配置，无剩余 `USER ACTION REQUIRED`。

原始构建日志和 MCP 结果位于 `Saved/CardUIWorkflow/`；本目录保留实际截图与汇总数据。既有 `Config/DefaultEditor.ini`、生产地图／HUD 及 Metroidvania 相关修改排除在本批提交之外。本批独立本地提交，不 push。
