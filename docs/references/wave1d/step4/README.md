# Wave 1D 第 4 步验收记录

2026-11-13 更新：本页保留第 4 步当时证据；连续动画待办已在[第 6 步](../step6/README.md)通过 MCP 操作和录像补验关闭，Wave 1D 已封板。

验证基线：`02acef2187b3800cf7b2362a42f767d80e92501b` + 本批提交。
实现提交：`b4dd547f7cc8ad303ea0910f7f49e57117724574`。
实际地图：`/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel`，生产 Native HUD，普通 PIE；截图 1727×1087。
原有用户 HUD 修改随验证会话载入，SHA-256 为 `F896F7B59A91D4EC86AD73973451E19012B7523EE7D1D1ECEE2B570894E20F81`，未改写或提交。

## 自动与资产证据

- [最终 20 项 Automation](automation-final.json)：0 错误、1 条 RHI 资源预算警告。
- [保存后新进程重载的资产配置](assets-final-reloaded.json)：两张卡、两个 Status、两张卡图及嵌套 Effects。
- [黑暗之拥及早期无惧疼痛 PIE 日志](pie-r2.txt)；[最终固定格挡 PIE 日志](pie-final.txt)。早期无惧疼痛的旧文案不作最终验收证据。

## MCP 实际操作与观察

`SceneTools` 核对地图，`EditorAppToolset` 启停 PIE／选择运行中的 BattleManager；`SlateInspectorToolset` 定位控件、悬停、拖拽、点击及截图。
卡牌均从手牌拖到玩家上方释放；日志确认 `RequestPlayCard accepted`。结束回合为鼠标点击；升级为运行中 BattleManager Details 的 `TestUpgradeFirstHandCard` 按钮。

| 检查 | 实际结果与截图 |
| --- | --- |
| 无惧疼痛基础／升级卡面 | 1 费，分别显示“每消耗一张牌，获得 3／4 格挡。”：[基础](pie-fixed-base-face.png)、[升级](pie-fixed-upgraded-face.png) |
| 无惧疼痛叠加与敏捷 | 升级 4 + 基础 3 合为一个 7 层状态；敏捷 5 下盛怒消耗只得 7，状态提示显示累计 7：[结果](pie-fixed-exhaust.png) |
| 普通防御 | 同场防御卡面预览 10，出牌后 Block 从 7 变 17；详见日志和 Automation |
| 无惧疼痛跨回合 | 鼠标结束回合后再次拖拽盛怒，仍得 7；第二次 Exhaust、空手牌及恢复后的界面：[结果](pie-fixed-next-exhaust.png) |
| 黑暗之拥基础／升级卡面 | 费用 2／1，两者均施加 1 层：[基础](pie-de-base-face-expanded.png)、[升级](pie-de-upgraded-face-expanded.png) |
| 黑暗之拥反应与持续 | 第一回合消耗后手牌保持 4、抽牌堆 5→4；下一回合消耗后抽牌堆 3→2、手牌 1，均只触发一次：[基础](pie-de-base-next-exhaust.png)、[升级](pie-de-upgraded-next-exhaust.png) |
| 重开与清理 | 两类能力重开均回到 HP 80、能量 5、Exhaust 0、无旧状态；见 [无惧疼痛快照](pie-fixed-restarted.txt) 与 [黑暗之拥快照](pie-de-upgraded-restarted.txt) |

所有稳定截图已实际查看。不能据此推断瞬时动画全程无闪烁。

固定卡组配置文件：[单能力场景](pie-fixture-de.json)、[最终敏捷场景](pie-fixture-fnp-final.json)。
敏捷场景中的 `/Game/__Wave1DValidation/DA_DexterityProbe` 仅在内存中创建：0 费 Self 技能、Removed，现有 ApplyStatus Effect 施加真实 `DA_Status_Dexterity` 5 层；没有保存为生产资产。
临时地图配置恢复后逐字段一致，PIE、observer 和任务自有编辑器已退出；未保存地图。

## 待用户检查：连续动画观感

**USER ACTION REQUIRED**

未完成原因：MCP 已覆盖输入、状态和静态显示，但已核实的工具没有连续录屏接口；另试现有 ffmpeg 捕获 UE 窗口，得到黑屏。
只补看卡牌离场、消耗和反应抽牌是否闪回、重复或中断，不要求重验已通过数值。

验证版本：本记录同批实现提交（查询命令见顶部）。地图仍为 `/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel`，普通视口 PIE，可按 F11 放大。

用到的资产：

| 简称 | 完整路径 |
| --- | --- |
| 能力 A | `/Game/SlayTheSpireDemo/Data/Cards/Ironclad/powers/DA_Card_FeelNoPain` |
| 能力 B | `/Game/SlayTheSpireDemo/Data/Cards/Ironclad/powers/DA_Card_DarkEmbrace` |
| 盛怒 | `/Game/SlayTheSpireDemo/Data/Cards/Ironclad/Skills/DA_Card_SeeingRed` |
| 防御 | `/Game/SlayTheSpireDemo/Data/Cards/Ironclad/Skills/DA_Card_Defend` |

1. 停止 PIE，在地图中选中 `BP_BattleManager`，记录原 `DebugStartingDeck`、`DebugStartingRelics`、`DeckDebugSeed`、`OpeningHandDrawCount`、`PlayerTurnDrawCount`、`MaxEnergy`。临时设置 seed=1337、开场抽5、每回合抽1、能量5、遗物为空。
2. `DebugStartingDeck` 按索引 0–9 设置为：**盛怒、防御、防御、能力 A、防御、盛怒、盛怒、防御、防御、盛怒**。启动 PIE；预期首手为能力 A、盛怒、盛怒、防御、防御，无初始 Status。
3. 开始观察或录制，将能力 A 拖到手牌上方释放，等待播放结束。预期卡牌正常离场，出现一个无惧疼痛图标，没有残留副本。
4. 拖出一张盛怒，观察到界面恢复可操作。预期盛怒正常消耗，格挡显示一次更新，手牌不闪回、不重复、不残留。
5. 停止 PIE，只把索引 3 换成能力 B，再启动。预期同样首手位置出现黑暗之拥。依次拖出黑暗之拥和盛怒；观察消耗牌离场、牌库抽出一张新牌入手及操作恢复的全过程。
6. 通过条件：两种场景均没有卡牌闪回、短暂重复、移动中断或结束后悬空残留；黑暗之拥的新牌正常入手。无需再复测基础／升级数值、敏捷或跨回合状态。

反馈：回复“第 3–5 步通过”，或失败步骤及具体现象；若失败，请提供从拖牌前到操作恢复的短录像。
收尾：停止 PIE，将第 1 步记录的六项原值恢复；不要保存临时测试卡组。
