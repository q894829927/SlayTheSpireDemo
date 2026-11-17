# Validation

## 2026-11-17 滑铲手臂衔接复核

基线 `159ba213`。用户复测指出手部仍明显晃动；确认进入→循环切换过早、混入过短及退出加速，未发现额外第三段动画。仅调整 C++ 播放参数和针对性测试，完整素材及 AnimBP 保持。规定构建、移动 Automation **6／6** 通过，0 错误、0 警告；真实单人 PIE 与素材原速对照录像已观察，进入→循环的撑地手峰值速度由 460.25 降至 74.98 cm/s，退出起身恢复原速后正常接回步态。详细范围和数据见[专项复核](NetMovementDemo.md#手臂摆动与姿势衔接复核)。临时输入、镜头和性能设置恢复，PIE 停止；既有联网精度缺口保持。

## 2026-11-17 FootOut 播放时序

基线 `4aab2fb5` 加本批 C++ 修复，使用用户已保存的五个 `FootOut_Learning/*_Manny` 引用。规定工程生成／Editor 构建通过，移动 Automation **6／6** 通过，0 错误、1 条无关联网探测超时警告。新增测试覆盖 30／60／120 FPS 的进入过渡和起身后释放 Slot。

真实 MCP 单人 PIE 及连续录像确认原速进入、滑行、站起／跑步退出、提前松键和重按后的恢复；退出中重新移动到完全恢复步态由 1.713 秒降至 0.550 秒，原地滑铲位移 1007.41 cm。证据见[专项记录](NetMovementDemo.md#学习接入后的过渡修复)。用户动画资产未修改；临时配置和回调已恢复，PIE 已停止。本次未重跑联网矩阵，既有高延迟连按校正精度缺口保留。

## 2026-11-16 滑铲首次进入与连续 Ctrl

基线 `62440cef` 加本批滑铲改动。首次进入时固定蹲姿抢入导致反弹、连按重播和镜头随胶囊跳变均已复现并修复。原生 AnimBP 编译保存通过，五段动画及 CMC／SavedMove 未修改。

规定工程生成／Editor 构建、Python 语法检查通过；移动 Automation **5／5**、零错误／警告。真实 MCP Standalone 七场景共 **62 项通过**，包含首次按下、三种连按节奏、正常退出、极早松键、低顶和离地。首次进入骨盆反弹由 16.25 cm 降至 1.79–2.17 cm，镜头最大单帧变化由 44.85 cm 降至 0.85 cm；连续录像与进入逐帧画面已核对。

Dedicated 双客户端目标 RTT 200 ms／丢包 3% 下动画恢复 **11 项通过**；平均实际 RTT 243.89 ms，最大位置校正 **25.78 cm**，因此新增联网连按精度检查仍未达到 10 cm 门槛，不标记联网整体通过。数据、录像及具体结论见[专项验收](NetMovementDemo.md#首次进入与连续-ctrl-修复)。临时输入、PIE、播放配置、帧率与节流已恢复。

## 2026-11-16 FootOut 全段重定向修复

基线 `2984c52b`。Loop 末段扭腿已复现，原生重定向阶段就产生错误；上一批只覆盖短时游戏滑铲的动画外观结论撤回。修正临时 Retargeter 的双脚水平约束后，重新导入五段完整动画，帧数／时长保持。

五段 **1052 个采样时刻、16 项检查通过**；原生重定向与导入腿骨位置最大差约 **0.00014 cm**，Loop 首尾腿骨位置差 **1.946 cm**。完整 12.5 秒 Loop 的连续播放及末段画面已观察；真实 MCP PIE 原地滑铲、接回跑步、低顶退出 **27 项通过**，原地实际前移 **988.78 cm**。证据、原因及复现工具见[专项验收](NetMovementDemo.md#footout-实施验收)。

本批没有修改 C++、移动网络逻辑或播放时序，复用其有效构建与测试；本批执行的是原生动画重导入、AnimBP 编译、全帧姿势比较与针对性 PIE。临时预览与配置已恢复，测试编辑器关闭，用户编辑器保留。

## 2026-11-16 FootOut 完整滑铲替换

验证版本为 `6890aa3e` 加本批滑铲代码、Manny 动画和测试。五段完整 FootOut 保留原帧数与时长，使用播放倍率适配滑铲时长；替换固定姿势。原地／走路／冲刺按住 Ctrl 均起滑，CMC 负责真实位移，松键或自然减速后退出，低顶与离地正确恢复。

规定工程生成及 Development Editor 构建通过，移动 Automation **4／4** 通过且零错误／警告。原生 UE MCP 的真实 Standalone PIE 七场景 **59 项**通过；原地实际前移 **987.40 cm**，完整进入、滑行、站起及接回跑步有连续录像。Dedicated／Listen 在 0 ms／0% 和目标 200 ms／3% 条件下共 **60 项**通过，各可视副本分别记录到三段动画，最大校正 **1.785 cm**。额外起滑约 50 ms 定向丢包场景 **15 项**通过，零校正、最终位置差 **0.085 cm**，引擎日志确认丢包实际发生。

修复了 Simulated Proxy 用空输入退出滑铲的漏播问题，以及起滑边界时间戳丢失造成的校正；详见[当前实现及全部证据](NetMovementDemo.md#footout-实施验收)。资产原生重载与依赖核对通过。临时输入、播放设置、帧率和节流恢复，PIE 停止、编辑器保留实验场；本批验证范围为滑铲的 Editor／PIE 行为。

## 2026-11-16 多人移动实验场收回范围

基线 `7119239e`；PIE 验证时为 `fd4b431a` 加本批变更，期间新增 Lyra 素材不影响本 Demo。已移除攻击／取消输入、战斗组件、血量、命中、伤害、击飞、移动锁及五个攻击专用资产，同步退役战斗测试和脚本。

规定工程生成及 Editor 构建通过，移动 Automation **3／3** 通过。真实 MCP PIE 核对输入、组件和 HUD；Dedicated／Listen 在目标 RTT 200 ms、每端出包 3% 丢包条件下共 **22 项**通过。最终副本位置差为 1.22／0.00 cm；本轮帧率为 23.07／29.57 FPS，Listen 最后松键阶段最大校正 20.35 cm 后收敛。五个资产不存在、残留引用为零、移动 AnimBP 正常。原始证据和具体通过范围见 [当前专项验收](NetMovementDemo.md#本次范围收回验收)。

该批完成范围清理，当时用户否定的固定滑铲姿态尚未修复，后续替换见上方 FootOut 批次；不沿用原 P0–P3 整体完成结论。该批临时设置已恢复，PIE 已停止，编辑器保持打开。

## 2026-11-16 多人移动实验场 P0–P3（旧范围）

历史技术验证记录；后续用户撤回战斗范围并否定固定滑铲姿态，不能沿用整体完成或动作表现通过的结论。独立入口为 `/Game/SlayTheSpireDemo/NetMovement/Maps/L_NetMovementLab`。各批规定构建、移动预测与战斗聚焦 Automation、Listen／Dedicated 真实 PIE、动画与命中画面均取得证据。P3 使用 `aba375f6` 的 Runtime，通过两种拓扑 10 组延迟／丢包条件共 156 项检查，并完成 CPU／Networking Insights 分析和录像。

基础条件下冲刺／滑铲阶段最大校正 1.91 cm。Listen 500 ms／10% 的攻击阶段出现 45.67 cm 校正，最终位置差 0.57 cm、状态恢复，满足该组最终恢复门槛。分批版本、原始记录、trace 分析限制和操作说明统一保存在 [NetMovement 专项验收](NetMovementDemo.md#实施证据)。验证范围为 UE 5.8 Editor／PIE；任务临时配置已恢复，任务编辑器退出，未执行打包版本验收。

## 2026-11-14 独立 FPS 首个可玩关卡

基线 `1e2f542` 加本批 FPS 专属代码和资产。规定工程文件生成及 Development Editor 构建通过；聚焦 `SlayTheSpireDemo.FPS.Rifle` 2／2 成功，覆盖 30／60／120 FPS 的射速、弹药、换弹、空弹和命中／遮挡。47 个资产 `VALID`，零错误／警告，地图保存重载与 Map Check 通过。

通过 UE MCP 启动 `L_FPS_CombatLab` 真实浮动 PIE，Enhanced Input Action 注入的 12 项检查通过，额外验证现有掩体阻挡移动。Slate 左键点击实际扣弹并增加命中，R 键实际开始换弹。连续录像覆盖瞄准、开火、手部换弹、恢复持枪、前进和跳跃；截图与完整证据见 [FPS 实施及验收](FPSFirstPlayable.md#实际验证)。验证范围是编辑器内单人原型；临时设置恢复，任务编辑器退出，无剩余强制人工项，本批独立本地提交、不 push。

## 2026-11-14 剑士分层动画样片

基线 `f47f707` 加 Blender 剑士源文件。以 Blender 5.3 重开交付文件，核对三张纹理已内嵌、四条肢体 IK 约束已保存，并重渲染第 85 帧。检查 172 张透明渲染帧，角色与剑全程在取景内，站姿双脚固定，挥砍和受击均回到持剑站姿。验证范围为角色动画样片，UE 试剑场仍播放上一批资产。录像及源文件见 [试剑场记录](MetroidvaniaSwordsman2DPreview.md#2026-11-14-剑士分层动画样片)。

## 2026-11-13 Paper 2D 剑士动作调整

基线 `228edce` 加本批角色图集、Flipbook 与玩家 Blueprint。玩家 Blueprint 编译通过，地图重载后 Map Check 零错误／警告，35 个资产为 `VALID`。通过 UE MCP 启动真实浮动 PIE 并点击左键，采样到六张挥砍姿势和五张受击姿势。首个命中采样同时记录到 `Active`、挥砍第 4 张姿势、受击第 1 张姿势及训练剑士 3→2 HP。双方恢复待机，站位 X 保持不变。证据见 [试剑场记录](MetroidvaniaSwordsman2DPreview.md)。

## 2026-11-13 Paper 2D 剑士试剑场

基线 `34e7ad3` 加本批独立地图与资源。三份角色／关卡 Blueprint 编译保存，地图保存重载，Map Check 零错误／警告，25 个地图与角色相关资产均为 `VALID`。通过 UE MCP 启动真实浮动 PIE 并点击左键，确认扣血发生在 `Active` 段，训练靶 3→2 HP，完整观察到 5 帧挥砍和 4 帧受击，双方随后恢复待机。通过 Enhanced Input Action 验证左侧边界、转向、跳跃与复位，深度坐标 Y 全程为 0。复用现有 C++ 逻辑，本批未追加 Automation。录屏和状态证据见 [试剑场记录](MetroidvaniaSwordsman2DPreview.md)。

## 2026-11-13 选中高亮配色与轮廓修正

**COMPLETE／VALIDATED**。基线 `main@e95757e` 加本批 `DA_CardFaceStyleSet` 配置。根据用户反馈，将选中提示改为原版瞄准金黄色、80% 不透明度；按各牌型原图裁切尺寸与偏移校正轮廓，采用 `1.03` 选中描边放大。原版依据及本项目配置见[制作流程](CardUIAuthoringWorkflow.md#选中高亮)。

StyleSet 定向保存、包重载及属性读回通过，资产验证 **VALID，0 错误／警告**。MCP `SlayTheSpireDemo.CFV` **6／6 通过，0 错误／警告**，包含 18 组基础／升级样式映射；本批无 C++ 改动，复用 `e95757e` 的构建与输入流程测试。
MCP 在生产地图 `/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel` 的 Native 浮动 PIE 中检查三种牌型×三档稀有度，主体轮廓显示及取消清理通过；标题带、费用球继续覆盖主体轮廓。实际点击目标打出攻击牌、拖动技能牌出牌，最终敌人 144／150、玩家 5 格挡、能量 28、手牌 7，选中 ID 为 `-1`、`Idle`、输入解锁，高亮清除。

生产截图：[攻击](references/card-selection-highlight/corrected/Attack-Common.png)、[技能](references/card-selection-highlight/corrected/Skill-Common.png)、[能力](references/card-selection-highlight/corrected/Power-Common.png)；[自动化](references/card-selection-highlight/corrected/automation.json)、[资产验证](references/card-selection-highlight/corrected/asset-validation.json)。完整窗口截图、原版核对和状态读回在 `Saved/CardSelectionHighlightFix/`。测试配置已恢复，PIE 已停止，编辑器保持打开；独立本地提交，不 push。

## 2026-11-13 选中卡牌高亮

本节记录首版实现；用户随后指出配色与原版不同、局部边缘缺失，显示配置及视觉验收已由上方修正批更新。

**COMPLETE／VALIDATED**。基线 `main@087239f` 加本批 Native 卡牌代码、StyleSet 和卡面资产。攻击、技能、能力分别使用已有轮廓贴图；普通选牌、瞄准、拖动和待确认多选共用青蓝色光边，取消、切换或提交后清除。配置与后续制作要求见[卡牌 UI 工作流](CardUIAuthoringWorkflow.md#选中高亮)。

- UE 5.8 工程生成、`Development Editor | Win64` 构建通过，构建 **382.43 s**。MCP Automation **19／19 通过**：`SlayTheSpireDemo.CFV` 6 项、`SlayTheSpireDemo.HandInteraction` 13 项；覆盖三种牌型×三档稀有度×基础／升级、选择反馈清理和现有输入流程。[自动化结果](references/card-selection-highlight/automation.json)保留一条 RHI 虚拟资源预算警告，无测试错误。
- `WBP_BattleCard_Native` 编译、两项资产保存及包重载通过；卡面和 `DA_CardFaceStyleSet` 验证均为 **VALID，0 错误／警告**。
- MCP 在生产地图 `/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel` 的 Native 浮动 PIE 中逐一选择九种基础样式，检查轮廓贴合及取消、切换清理。实际点击目标打出攻击牌，再拖动技能牌出牌；最终敌人 144／150、玩家 5 格挡、能量 28，`Idle` 且输入解锁。
- 临时双选消耗牌中，两张候选牌各自高亮；撤销一张后另一张保持，重新选满后点击确认。实际消耗 2 张，光边及选择区清除，恢复 `Idle`、输入解锁。

生产画面：[攻击](references/card-selection-highlight/Attack-Common.png)、[技能](references/card-selection-highlight/Skill-Common.png)、[能力](references/card-selection-highlight/Power-Common.png)、[同时选择两张](references/card-selection-highlight/Multi-Two-Selected.png)、[确认后恢复](references/card-selection-highlight/Multi-Complete.png)。完整窗口截图、构建日志、资产验证及状态读回位于 `Saved/CardSelectionHighlight/`。
临时测试定义未保存，原地图测试配置已逐项恢复，PIE 已停止，编辑器保持打开；无剩余人工待办。本批独立本地提交，不 push。

## 2026-11-13 统一卡名描边与阴影

**COMPLETE／VALIDATED**。基线 `main@d71502d` 加本批 Native 卡面资产。修正用户指出的亮蓝标题栏白字难辨问题：卡名统一使用**宽度 1 的深灰 `#595959` 描边**，黑色阴影不透明度 **25%**、偏移 **`(1, 1)`**；10.5 字号、字体及普通／升级名称颜色保持。

Blueprint 编译、保存、指定资产包重载及属性读回通过；资产验证 **VALID，0 错误／警告**。生产地图 `L_Battle_RuinedCitadel` 的 MCP Native PIE 覆盖九种基础样式，以及 Common 攻击、Uncommon 技能、Rare 能力三个升级代表；白字、绿字与标题栏的边界清楚，名称和 `+` 完整，费用球无新增遮挡。两张升级代表实际出牌后能量 28、手牌 7、敌人 141／150、力量 3，`Idle` 且输入解锁。

临时 CardData 复用打击、防御、燃烧的配置以覆盖样式，测试卡未保存；停止 PIE、恢复原测试配置并移除 observer，用户编辑器保持打开。截图按实际卡面区域裁切并排列，保留原始像素：[攻击](references/card-title-outline/Attack.png)、[技能](references/card-title-outline/Skill.png)、[能力](references/card-title-outline/Power.png)、[升级名称](references/card-title-outline/Upgraded.png)；[实读数据](references/card-title-outline/evidence.json)，原窗口截图在 `Saved/CardTitleOutline/`。

本批无 C++ 或 StyleSet 映射变更，复用未受影响的 CFV 与 Gameplay 证据；未重跑构建或 Automation。

## 2026-11-13 卡名字体、颜色与字号

**COMPLETE／VALIDATED**。基线 `main@ef739dc` 加本批 Native 卡面资产。对照本机《杀戮尖塔》一代游戏文件，卡名改用已有的 `NotoSansMonoCJKsc-Regular_Font`；按用户要求将字号从 **11.25 调为 10.5**。普通白色 `#FFFFFF`、升级黄绿色 `#7FFF00` 已与原版一致，继续沿用。
后续用户指出亮蓝标题栏上的对比不足，文字边缘样式已由本页“统一卡名描边与阴影”批修正；本节保留字体、字号与颜色的历史验证记录。

Blueprint 编译、保存和新编辑器重载通过；卡面资产验证 **VALID，0 错误／警告**。MCP 在生产地图 `/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel` 的真实 Native PIE 中，逐一检查三种牌型×三档稀有度的九张普通卡名，以及 Common 攻击、Uncommon 技能、Rare 能力的升级代表；中文、绿色名称和 `+` 完整可读，字号与标题栏、费用球无冲突。
三个升级代表实际出牌后：敌人 141／150、玩家 8 格挡、无惧疼痛 4、能量 27／30、手牌 6，`Idle` 且输入解锁。临时测试定义未保存，地图测试配置已恢复，PIE 已停止。

本批只调整共享卡名的字体与字号；复用 `ef739dc` 已通过的 5 项 CFV 测试及 StyleSet／卡牌资产证据，无新增 C++ 构建或 Automation。字体来源与后续配置见[制作流程](CardUIAuthoringWorkflow.md#卡名字体与颜色)，[实读数据](references/card-title-style/evidence.json)、[普通名称](references/card-title-style/Power-Rare.png)、[升级名称](references/card-title-style/Power-Rare-Upgraded.png)。九种卡面及三个升级代表的完整截图、MCP 结果在 `Saved/CardTitleStyle/`。

## 2026-11-13 卡牌 UI 工作流与完整样式

**COMPLETE／VALIDATED**。基线 `main@f3125e2` 加本批代码、测试和 StyleSet 两处缺框配置。
UE 5.8 工程生成 **10.15 s**、`Development Editor | Win64` 构建 **33.18 s** 通过；MCP `SlayTheSpireDemo.CFV` **5／5 通过，0 错误／警告**，包含生产资产的 **18 组**基础／升级映射和缺框／无效尺寸检查。
新编辑器重载样式一致；13 张 CardData 与 StyleSet 共 **14 个资产 VALID，0 错误／警告**。

生产地图 `L_Battle_RuinedCitadel` 的 Native PIE 中，临时定义覆盖三种牌型×三档稀有度，九张卡逐一悬停显示通过；三种牌型升级代表的名称、数值和样式保持通过。实际完成两张攻击牌的选牌／目标点击和稀有能力牌拖拽出牌，最终敌人 135／150、能量 27／30、手牌 6、`Idle`、输入解锁。Message Log 遮挡点击的问题在关闭浮窗后解决。
已恢复临时配置并退出任务会话，无剩余人工待办；现有卡牌数值、用户已有地图／HUD 等修改保持。本批无 Gameplay／输入实现变更，复用既有连续播放证据。
精确范围、状态数据和截图见[卡牌 UI 验收](references/card-ui-workflow/README.md)，后续遵循[制作流程](CardUIAuthoringWorkflow.md)。本批独立本地提交，不 push。

## 2026-11-13 岿然不动内容与稀有技能样式

**COMPLETE／VALIDATED**。基线 `main@bc4396b` 加新增 CardData 与 StyleSet 两项配置；运行时代码仍为 `edbb11e`，现有卡牌数值保持。
资产校验 `VALID`、0 错误／警告，卡牌及样式保存后新编辑器重载通过。MCP 在生产 Native 地图验证基础／升级各获得 30／40 格挡、扣 2 费、自身消耗一次；双能力＋敏捷／脆弱场景预览和实际均为 24，随后固定 3 格挡、精确抽回防御并正常继续出牌。
用户指出卡框缺项后补齐稀有技能框／标题栏，基础／升级显示和连续出牌录像通过；其余 StyleSet 配置保持。复用有效构建及通用测试，本批未重跑 C++ 构建或 Automation。
实际配置、状态断言、截图、录像及日志见[完整记录](references/impervious/README.md)。临时配置恢复、任务编辑器退出，无剩余人工待办；独立本地提交，不 push。

## 2026-11-13 卡牌现状文档校正

基线 `main@b79a60f`。复用本轮 UE MCP 的 12 张 CardData／Effect 实读结果，以及 G9 D1 的坚毅生产 PIE、C1 战吼和 Wave 1D 封板记录，修正当前进度与卡牌规划中的过期状态。
坚毅配置为基础 7 格挡＋随机消耗 1 张、升级 9 格挡＋指定消耗 1 张；现有卡牌数值按用户要求保持。剑柄打击的历史升级示例与当前资产配置已区分。
本批仅改文档，检查差异、引用和状态一致性；不运行 UE 构建、Automation 或 PIE。资产读回保存在本地 `Saved/CardInventoryReview/cards.json`，独立本地提交，不 push。

## 2026-11-13 Wave 1D 第 6 步封板

**COMPLETE／VALIDATED／SEALED**。实现与本次生产 PIE HEAD：`edbb11eab71f2bd0494b82d9a670bd127b4fcdca`，分支 `main`。
完整范围、前序版本和新证据见[封板记录](references/wave1d/step6/README.md)；本条与封板 commit 同批。

- 复用最新 UE 5.8 `Development Editor | Win64` 构建，以及第 2–5 步、固定收益、普通构建失败和组合描述的有效自动化／资产／PIE 结果。后续改动对应的更新证据按各批记录衔接；本批没有运行构建或 Automation。
- MCP 在 `/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel`、生产 Native HUD、G9 开启下完成鼠标确认／结束回合。Burning Pact 与 Warcry 各一次结算；结束回合只有一次下一玩家回合提交，最终 `Idle`、输入解锁。
- 用本机 FFmpeg `gfxcapture` 保存六段约 8 秒连续录像，覆盖能力离场、消耗与抽牌、Warcry 置顶抽回、跨洗牌、多选及回合恢复。核对连续帧与状态；多选原防御 #9／#6 并行离场，新抽入四张牌保留，最终手牌 5、消耗 2，无残留视觉。
- 临时关闭后台 CPU 节流以取得正常渲染；验后恢复原值。地图六项配置及燃烧契约临时选择数逐项恢复，PIE／observer／任务编辑器退出。用户已有地图／HUD 等修改保持，未保存生产资产。

第 4／5 步原鼠标与连续动画待办已由本次补验关闭，无剩余 `USER ACTION REQUIRED`。用户关于固定收益、累计 n、组合描述和 Status 队首／Relic 队尾的反馈已落实；本轮未新增用户观感回执。
独立本地封板提交，不 push。以下历史批次保留当时执行结果。

## 2026-11-12 能力牌 Trigger＋Effects 自动描述

基线 HEAD：`fed8aa3`，`main`，加本批代码、测试和四个能力资产的描述配置；本记录与实现同批提交。
无惧疼痛与黑暗之拥的卡面和状态说明共用组合描述。卡面读取本次基础／升级施加量，状态说明读取累计量；Draw／Block 的反应构建和描述共用数值计算。

### 构建、资产与自动化

- UE 5.8 bundled .NET 工程生成 **8.83 s**，`Development Editor | Win64` 构建 **273.21 s**，均通过。
- 通过现有 UE MCP `ObjectTools` 修改两张 CardData 和两个 StatusData 的自动描述开关、清空旧模板，`AssetTools.save_assets` 定向保存。关闭作者会话后启动新编辑器，真实资产重载及递归验证通过。
- 新编辑器 MCP Automation：**15／15 通过，0 错误、0 警告，0.428163 s**。
- 收尾保留自动模式下原有 Modifier 配置验证，并补对应断言；最终增量构建 **8.00 s** 通过。重跑 `ValidationAndZero`、下表三项 `DynamicText` 及 `SavedAssetContracts`：NullRHI 会话 **4／5 通过**，资产用例仅卡图尺寸的两处断言失败；正常渲染编辑器中单独重跑资产用例 **1／1 通过，0 错误、0 警告**。其余有效结果及描述展示 PIE 证据复用，共 15 个不同测试取得通过结果。

精确范围（以下均以 `SlayTheSpireDemo.` 开头）：

| 测试前缀 | 用例 |
| --- | --- |
| `Cards.AbilityDescription` | `CompositionAndValues`、`ValidationAndZero` |
| `Cards.AutomaticDescription` | `CompositionAndPreview`、`EffectVocabulary`、`ExistingAssets` |
| `CardExpansion.Wave1D.Content` | `SavedAssetContracts`、`BaseUpgradeRealPlay`、`MixedUpgradeStacking`、`FixedBlockIgnoresExternalModifiers` |
| `CardExpansion.Wave1D.Effects` | `CardAndReactionParity`、`SaturatedReactionValues`、`ReactionModifierPolicy` |
| `Phase6UIA3.DynamicText` | `StatusFlatValueTracksRuntimeAmount`、`StatusRatioPercentComesFromModifier`、`InvalidArgumentsFailSoftAndInvalidateAsset` |

新增覆盖：非 1 系数、基础／升级、多 Effect 与重复 Effect、交换顺序、多个 Trigger、累计量及实际收益一致、冻结文本、零数量、缺少描述的资产错误。既有普通施加状态和手写状态模板回归通过，能力固定收益规则保持。
本地证据：`Saved/Logs/AbilityDescriptionsProjectFiles.log`、`AbilityDescriptionsBuild.log`、`AbilityDescriptionsValidationBuild.log`；`Saved/AbilityDescriptions/migration.json`、`automation.json`、`automation-final-validation.json`、`automation-asset-reload.json`、`selected-tests.json`。

### MCP 生产地图 PIE

地图：`/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel`，Native HUD，`PlayMode_InEditorFloating`、`bSimulate=false`，实际渲染截图 1491×972。使用工作区已有地图／HUD 修改；任务会话采用 `-nosound`。
临时卡组为两张无惧疼痛和两张黑暗之拥，开场全抽，能量 10，无遗物。升级通过现有 BattleManager 的 `TestUpgradeFirstHandCard` 编辑器按钮执行，出牌通过 MCP 实际拖拽。

1. 基础卡面：无惧疼痛显示“每消耗一张牌，获得 3 格挡。”；黑暗之拥显示“每消耗一张牌，抽 1 张牌。”。
2. 分别升级一张：无惧疼痛显示 4 格挡；黑暗之拥仍显示抽 1 张牌、费用变为 1。展开卡面文字完整、自动换行正常。
3. 四张能力出牌后，状态提示分别显示“每消耗一张牌，获得 7 格挡。”和“每消耗一张牌，抽 2 张牌。”；累计数值与 ViewModel 一致，提示完整显示，最终能量 5、交互 `Idle`、输入未锁定。
4. 停止 PIE，恢复原卡组、遗物、抽牌数量和最大能量并读回确认，注销 observer、退出任务编辑器。临时地图配置未保存。

初次悬停未命中目标，切换到正确的 Slate 窗口后完成上述检查。本地画面：`Saved/AbilityDescriptions/pie-fnp-base.png`、`pie-fnp-upgraded.png`、`pie-de-base.png`、`pie-de-upgraded.png`、`pie-status-stacked.png`；状态证据为同目录 `pie-base.json`、`pie-fnp-upgraded.json`、`pie-de-upgraded.json`、`pie-final.json`、`pie-restored.json`；日志为 `Saved/Logs/AbilityDescriptionsValidation.log`。

本批门槛通过；Wave 1D 既有用户验收待办保持。

## 2026-11-12 普通出牌构建失败返回

基线 HEAD：`bf796d88b7088d016f4e7aef6e0c8d8cbc96b9e9`，`main`，加本批代码与测试改动；本记录与实现同批提交。
范围：普通 `BuildActions` 返回 bool，任一 Effect 构建失败时在扣费、移区之前拒绝整牌；合法空输出继续执行。已有反应入口保持 bool＋动作数组。

### 构建与聚焦自动化

- UE 5.8 bundled .NET 工程生成通过，**6.32 s**。首次构建在新测试直接调用私有 `CommitUpgrade` 处失败；改用现有 `UpgradeCardAction` 后构建通过，**5.93 s**。测试断言修正后的最终 `Development Editor | Win64` 构建通过，**7.08 s**。
- MCP 首轮 **18／20 通过，5 条错误、0 警告**。失败原因是新测试的日志正则未转义方括号，以及既有描述测试的三处断言落后于当前文案。
- 修正这两项测试和对应描述文本表后，仅重跑两项：**2／2 通过，0 错误、0 警告**。产品文案未改；首轮其余 18 项结果仍有效，共 **20 个不同测试通过**。

精确范围（以下名称均以 `SlayTheSpireDemo.` 开头）：

| 测试前缀 | 用例 |
| --- | --- |
| `Cards.BuildFailure` | `RejectsWholeCardBeforeCommit`、`LegalNoOpContinues` |
| `Cards.AutomaticDescription` | `CompositionAndPreview`、`EffectVocabulary`、`ExistingAssets` |
| `CardUpgrade` | `EffectiveConsumers`、`SingleConfig` |
| `CardExpansion.Wave1A` | `GainEnergyCardEffect` |
| `CardExpansion.Wave1CC0` | `Random.SingleSelect`、`SelectExhaust.CountZeroNoOpContinues` |
| `CardExpansion.Wave1CC1.DrawPileTop.Effect` | `ConfigurableExactNAndFinish`、`UpgradedExecutionAndCanonicalOrder` |
| `CardExpansion.Wave1D.Effects` | `BlockParticipants`、`CardAndReactionParity`、`DrawContextAndContinuation`、`ReactionModifierPolicy`、`SaturatedReactionValues`、`SharedDefinitionSnapshot`、`ZeroAndBuildFailures` |
| `Phase6UIA2A.Infrastructure` | `WriterAndController` |

新增拒绝用例覆盖七种 Effect 及无效选择模式的基础／升级共 16 种情况：中间 Effect 失败后，前后效果均未结算，能量、手牌身份与顺序、各牌区保持，无已提交记录或待选请求，队列可继续处理正常牌。合法空操作用例覆盖 Draw／Energy／两种选择的零数量与后续格挡组合。

本地证据：`Saved/Logs/CardBuildFailureProjectFiles.log`、`CardBuildFailureBuild.log`、`CardBuildFailureBuildRetry.log`、`CardBuildFailureFinalBuild.log`；`Saved/CardBuildFailure/automation.json`、`automation-repair.json`、`selected-tests.json`。

### MCP 生产地图 PIE

地图：`/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel`，Native HUD，`PlayMode_InEditorFloating`，`bSimulate=false`，实际渲染；任务编辑器使用 `-nosound`。沿用工作区已有地图与 HUD 修改，它们保留在本批提交之外。
临时配置：基础燃烧契约＋防御，开场全抽，能量 5，无遗物；仅在编辑器内存中将燃烧契约第二个 Draw Effect 的 `DrawCount` 改为 -1，未保存资产。

1. MCP 悬停并拖拽燃烧契约到玩家。日志确认正式出牌请求到达，并在 `Effect[1]` 构建处拒绝；前后 ViewModel 状态完全一致：能量 5、手牌身份顺序 `[1,2]`、格挡 0、弃牌／消耗均为 0，交互为 `Idle`、输入未锁定，画面未出现选择界面。
2. MCP 拖拽防御到玩家。完成后能量 4、格挡 5、手牌仅保留燃烧契约、弃牌 1、消耗 0；画面数值和牌区一致，交互恢复 `Idle`，防御移动结束后无残留卡面。
3. 停止 PIE，恢复原卡组、抽牌数量、遗物及 DrawCount=2／UpgradedDrawCount=3，并读回确认；注销 observer，退出任务编辑器。

本地证据：`Saved/CardBuildFailure/pie-before.json`、`pie-after-failure.json`、`pie-after-recovery.json`、`pie-restored.json`；同目录 `pie-before.png`、`pie-after-failure.png`、`pie-after-recovery-settled.png`；日志 `Saved/Logs/CardBuildFailureFinalEditor.log`。

本批门槛通过。Wave 1D 既有用户验收待办仍见下方第 5 步记录。

## 2026-11-12 Wave 1D 第 5 步组合验收

基线 HEAD：`354fadb6c1b693e057091117573c12c9d467c0e3`，`main`，加本批测试改动。运行时代码和能力资产与 `b4dd547` 一致。
本批版本、配置与完整证据见[第 5 步记录](references/wave1d/step5/README.md)。

- bundled .NET 工程生成 **5.68 s**，最终 Development Editor Win64 构建 **6.80 s**，通过。
- MCP 首轮 Integration **5／6**；G6 夹具修正后连同三项相关回归 **4／4**，0 错误、0 警告。
- Burning Pact 顺序断言补强后，UnrealEditor-Cmd／NullRHI 单独重跑 `SelectionCardChains` **1／1**，0 错误、0 警告，退出码 0。其余有效结果复用，共六项新增和三项相关测试通过。
- 生产 `/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel`：MCP 实际拖拽出牌与选择，完成双能力、Burning Pact、Warcry、多选、手满／空牌库／跨洗牌、日晷阈值与算盘、G9 FIFO／结束回合、播放中 Skip 及恢复操作。状态、日志和截图逐项核对。
- Skip 通过 MCP 操作 UE 控制台，调用现有 HUD 接口；未增加运行时调试 API。G9 实际为 true；Skip 后仅一次收益、清除待执行牌，重新出牌正常。
- 临时地图／HUD CDO 配置恢复，PIE、observer 与任务编辑器退出，未保存生产资产或内存探针。

`USER ACTION REQUIRED`：本会话 MCP 单击确认／结束回合按钮未提交请求，Enter 路径已通过；真实鼠标按钮及连续动画观感仍待用户检查。[具体步骤](references/wave1d/step5/README.md#user-action-required--鼠标按钮与连续动画) 合并覆盖第 4 步观感待办。第 6 步未开始，Wave 1D 不封板。

## 2026-11-12 能力牌数值规则与补充回归

基线：`b4dd547f7cc8ad303ea0910f7f49e57117724574`。用户明确能力效果不受力量、敏捷、脆弱等外部数值修饰；运行时代码和资产保留基线实现。本批更新总规则与回归测试。

- UE 5.8 bundled .NET 工程生成 **4.74 s**、Development Editor Win64 构建 **36.60 s**，通过。日志：`Saved/Logs/Wave1DPowerRuleProjectFiles.log`、`Saved/Logs/Wave1DPowerRuleBuild.log`。
- 新编辑器进程通过现有 UE MCP 执行 **3／3 通过，0 错误、0 警告**，耗时 0.0644 s。
- `Wave1D.Content.FixedBlockIgnoresExternalModifiers`：真实出牌、基础／升级叠加，敏捷 5 单独存在或与脆弱 1 并存时，能力仍得 6／7；普通防御预览与结算为 10／7。
- `Wave1D.Content.SavedAssetContracts`：新进程载入真实资产，固定格挡配置与中文描述正确。
- `Wave1D.Effects.ReactionModifierPolicy`：固定数值策略冻结、零值 Action 和普通出牌隔离保持。上述用例均以 `SlayTheSpireDemo.CardExpansion.` 为完整前缀。

结果文件：[MCP 自动化结果](references/wave1d/power-rule/automation.json)。本批无新增 PIE 门槛，组合 PIE 接入第 5 步。此前连续动画观感 `USER ACTION REQUIRED` 保留。

## 2026-11-12 Wave 1D 第 4 步（内容及 MCP PIE）

基线 HEAD：`02acef2187b3800cf7b2362a42f767d80e92501b`，分支 `main`，加本批改动。
最终实现版本用 `git log -1 --format=%H -- Source/SlayTheSpireDemoTests/Private/CardExpansionWave1DPowerContentTests.cpp` 定位；此记录与实现同批提交。
范围：两张能力、两个 Status、两张卡图；按用户修订增加可配置固定反应格挡，简化无惧疼痛卡面和状态文案。

### 工程与自动化

均先执行根 AGENTS 的 UE 5.8 bundled .NET 工程生成，再构建 `Development Editor | Win64`：

| 批次 | 生成／构建 | 原因与日志 |
| --- | --- | --- |
| 首轮 | 10.79 s／19.19 s，通过 | 新内容测试；`Saved/Logs/Wave1DStep4ProjectFiles.log`、`Wave1DStep4Build.log` |
| R2 | 8.65 s／5.56 s，通过 | 修正测试自身目标；对应 `Wave1DStep4ProjectFilesR2.log`、`Wave1DStep4BuildR2.log` |
| R3 最终代码 | 6.77 s／42.68 s，通过 | 用户修订固定格挡；对应 `Wave1DStep4ProjectFilesR3.log`、`Wave1DStep4BuildR3.log` |

无 C++ 编译错误或警告；工具链仍提示 VS2022 的 .NET 10 工程限制及本地 UBA 废弃设置。
MCP 首轮内容测试 1／4 通过；其余三项因测试为 Self 卡传入空目标而失败。改传玩家后只重跑三项，3／3 通过。
随后用户修订使相关内容证据失效，增加敏捷及固定策略测试并重跑受影响范围。

最终 MCP Automation：**20／20 通过，0 错误，1 条警告，0.6642819 s**。精确名称和结果见 [原始报告](references/wave1d/step4/automation-final.json)。

- `Wave1D.Content` 五项；`Wave1D.Effects` 七项，均带 `SlayTheSpireDemo.CardExpansion.` 前缀。
- `Wave1D.Reactions` 的 `CompositionOrder`、`FrozenValuesAndLiveConditions`、`AssetValidationAndZeroOutput`。
- `SlayTheSpireDemo.Phase5.Block` 四项：零值、敏捷层数、脆弱、阶段排序。
- `SlayTheSpireDemo.Cards.AutomaticDescription.CompositionAndPreview`。

唯一警告为 `CompositionOrder` 执行期间 RHI 报告保留虚拟资源 258 GB 超出 256 GB 预算，非 Gameplay 断言失败；不将其记为零警告。
资产最终保存后关闭编辑器，再由新进程执行上述测试；六个资产已重载、递归验证。黑暗之拥的未受影响 PIE 证据保留，不重跑整个历史套件。
本地完整结果：`Saved/AutomationReports/Wave1DStep4Final/index.json`；日志：`Saved/Logs/Wave1DStep4ValidationFinal.log`。

### 实际生产 PIE

通过项目已启用的 UE MCP HTTP 服务执行；先核对 schema，未增装或改配插件。
地图 `/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel`，`PlayMode_InViewPort`、`bSimulate=false`，实际渲染，窗口截图 1727×1087；`-nosound`，不验音频。
MCP `Drag` 实际触发正式出牌请求，`Click` 实际结束回合；结合 Gameplay 日志与稳定截图确认结果。
基础／升级能力、卡图、状态提示、Removed 后反应、跨回合和重开清理均取得证据。最终无惧疼痛 `4+3=7`、敏捷 5 时仍得 7，普通防御另得 10。
升级使用现有 `TestUpgradeFirstHandCard` 的 Details 按钮。敏捷场景使用未保存的验证卡，其现有 ApplyStatus Effect 通过真实出牌施加敏捷 5；未直接改写战斗真值。
卡组、输入步骤、截图及日志摘录见 [完整记录](references/wave1d/step4/README.md)。

MCP 没有连续录屏接口，现有 ffmpeg 的 UE 窗口捕获探测为黑屏；截图不证明全程无闪烁。
**连续动画观感为 USER ACTION REQUIRED**，仅需补 [指定两种单能力场景](references/wave1d/step4/README.md#待用户检查连续动画观感)。第 4 步不标全面 VALIDATED，Wave 1D 不封板。
PIE 时另有一次引擎 `r.MotionVectorSimulation` 线程标记警告，未观察到对应静态显示异常，连续观感仍按上述待验处理。

收尾已执行：StopPIE 返回未运行、注销 observer、恢复原地图 Actor 配置并比对一致、退出任务自有编辑器；临时敏捷卡未保存。
原有 HUD、编辑器配置和 Cat-B 七个文件 SHA-256 保持，排除提交；未保存生产地图、未打包、未执行 Shipping、不 push。
九份本批文档的 177 个本地引用、代码围栏及含新增文件的暂存差异格式检查通过。
本批本地独立提交；第 5 步组合验收及第 6 步封板未开始。

## 2026-11-12 Wave 1D 第 3 步（消耗后 Effects 列表通过）

实施／验收基线 HEAD：`da20d72c91af835fd99898c96ba365deebd242e8`，分支 `main`，加本批工作区变更。
本批结果与此记录同次提交；提交后版本可由 `git log -1 -- Source/SlayTheSpireDemoTests/Private/CardExpansionWave1DReactionTests.cpp` 精确定位。
实现范围为 [专门契约](CardExpansionWave1DReactiveExhaustPowers.md) 第 3 步：显式 Deck 消耗事件、现有两处生产者、Status 所属的可配置 Effects Trigger、精确来源校验 Action、递归资产验证及必要的 GC／writer／continuation 边界。

### 生成与构建

- 按根 AGENTS 的 UE 5.8 bundled .NET 10 工作流，先生成工程，再构建 `SlayTheSpireDemoEditor Win64 Development -architecture=x64`。
- 首轮生成 **9.05 s**、构建 **198.78 s**，均成功；日志：`Saved/Logs/Wave1DStep3ProjectFiles.log`、`Saved/Logs/Wave1DStep3Build.log`。
- 下述测试设定修正后，再次规定生成 **8.81 s**、构建 **7.21 s**，仅测试模块重编译，均成功；日志：`Saved/Logs/Wave1DStep3TestRepairProjectFiles.log`、`Saved/Logs/Wave1DStep3TestRepairBuild.log`。
- 没有 C++ 编译警告或错误；工具仍提示 VS2022 不纳入 .NET 10 C# 工程及本地 `bAllowUBALocalExecutor` 废弃设置。本批没有修改工具链、插件或构建配置。

### UE MCP 聚焦 Automation

通过 UE MCP 的 `DiscoverTests / ListTests / RunTests` 执行，首轮确认全部 28 个精确测试名存在后运行。
任务自有会话为 `/Engine/Maps/Entry -unattended -nullrhi -nosplash -nosound`，仅用于自动化；两次执行后均关闭任务自有编辑器。

| 批次 | 精确范围 | 实际结果 | 本地报告 |
| --- | --- | --- | --- |
| 首轮 | 下述 28 项 | **25 项通过、3 项失败；8 条错误、11 条警告；1.3026764 s** | `Saved/AutomationReports/Wave1DStep3/index.json`、`initial-mcp.json` |
| 修正后 | `Wave1D.Reactions.AssetValidationAndZeroOutput`、`AtomicConstruction`、`CompositionOrder`、`DependencyInsertionFailure`，均带 `SlayTheSpireDemo.CardExpansion.` 前缀 | **4／4 通过；0 错误、0 警告；0.1423282 s** | `Saved/AutomationReports/Wave1DStep3TestRepair/index.json`、`repair-mcp.json` |

首轮精确范围：

- `SlayTheSpireDemo.CardExpansion.Wave1D.Reactions`：本批 11 项，中文通过条件见专门文档第 10 节。
- `SlayTheSpireDemo.CardExpansion.Wave1D.Effects`：既有 6 项，复核 Dispatcher 上下文扩展后的双入口、冻结、共享定义、零值和上下文传递。
- `SlayTheSpireDemo.CardExpansion.Wave1A.ExhaustFact`：`CommittedEvent`、`NonExhaustDestinations`、`WiringFailureBeforeCommit`。
- `SlayTheSpireDemo.CardExpansion.Wave1B.TargetedExhaust`：`CommitAndEvent`、`WiringFailureBeforeCommit`。
- `SlayTheSpireDemo.Phase7.TriggerSources`：`ContextCompatibility`、`RelicReactionParticipation`、`CombinedOrderingAndTrace`。
- `SlayTheSpireDemo.Phase7E.Tail`：`CardDrawAndStatusOrder`、`MultipleEvents`、`AtomicQueueEnds`。

三项首次失败均来自本批新增测试设定，修正时没有修改运行时代码：

1. 零值测试错误要求无修饰的 Block(0) 提交记录；既有管线在最终值仍为 0 时正常结束。改为加入实时 `BlockFlatAddModifier`，证明基础 0 确实进入管线、得到 4 点格挡及其记录；Draw(0) 仍不入队。
2. 顺序测试只给 Action 填了 Group 标签，未向 Recorder 分配／声明 Group，既有 Recorder 按契约丢弃该标签。补齐声明后，四种效果组合、原消耗 Group 保留及反应不继承均通过。
3. 故障注入测试的预期日志包含未转义方括号，正则匹配未捕获三条预期故障日志。改为匹配精确故障原因和次数；同时收紧 `AtomicConstruction` 的日志匹配，故该已通过项也重跑。没有放宽收益、原子性或故障状态断言。

首轮 11 条警告逐类归因：7 条为既有 Phase7／Phase7E 夹具空初始牌组；2 条为 `AtomicQueueEnds` 故意注入非法／重复 Action；1 条为 Wave1B 故意重复消耗已离手卡；1 条为本批替换 Owner 的失效场景造成 Presentation 快照不可用，该场景的旧反应无收益且 Gameplay 没有 fault。
修正未影响其余测试或运行时代码，保留其通过证据；不将重叠运行相加为一次套件结果。
执行日志：`Saved/Logs/Wave1DStep3Automation.log`、`Saved/Logs/Wave1DStep3TestRepair.log`。

### 交付边界

第 3 步 **COMPLETE／VALIDATED**。本批新建反应与旧回归的必要门槛均有有效通过证据。
更新专门设计、双语架构、阶段、调度、Validation 和检查点；七份文档的 151 个本地链接、代码围栏及本批差异格式检查通过，暂存范围包含新增文件并再次检查。
无惧疼痛／黑暗之拥的真实卡牌与 Status 资产尚未制作；本批未启动 PIE、保存生产资产、打包或执行 Shipping。
第 3 步按专门文档没有新增 PIE 门槛；第 4／5 步仍须优先用 MCP 完成生产地图内容与视觉验收，不能用本批 Automation 或此前 MCP 能力冒烟替代。
本批没有新增 `USER ACTION REQUIRED`；原有 HUD、编辑器配置和 Cat-B 七个文件保持 SHA-256 并排除提交，生成／本地文件不入库。
继续 `main`，独立本地 commit，不 push；第 4–6 步未开始，Wave 1D 未整体验收、未封板。

## 2026-11-12 项目 PIE 验收改为 MCP 优先（文档批）

基线 HEAD：`288cc36a907994f23c74648b6bec9aec405f6253`，分支 `main`。
用户要求后续全项目优先通过现有 MCP 进行 PIE 检查，不能完成的项目提供具体步骤供用户验证。
已更新根 `AGENTS.md`、卡牌目录规则、[验证执行规则](ValidationExecutionPolicy.md)、Wave 1D 清单、阶段导航和检查点。
规则调整执行责任，保留原通过条件、必要用户反馈及历史结果；新增中文移交模板，要求版本、路径、配置、编号操作、逐步预期、通过条件及必要证据。

本批七份文档的差异格式、131 个本地链接、新增规则锚点、代码围栏及执行责任／状态一致性检查通过；原有 HUD、编辑器配置和 Cat-B 七个文件 SHA-256 保持，排除提交。
未重新生成工程、构建、运行 Automation 或 PIE；复用下方已实际取得的 MCP 能力证据。
本批独立本地提交，不 push；Wave 1D 第 3–6 步未开始，不据此封板。

## 2026-11-12 生产地图 MCP 能力核验（第 2 步提交后）

用户要求查看现有 MCP 是否可承担 PIE 验收。核验 HEAD 为 `288cc36a907994f23c74648b6bec9aec405f6253`，
沿用工作区已有 HUD／配置修改，没有保存或改写生产资产。
地图：`/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel`；标准 `PlayMode_InViewPort`，`bSimulate=false`。
任务自有编辑器启用实际渲染，参数含 `-unattended -nosplash -nosound`，未使用 `-nullrhi`；不提供音频证据。

| 检查项 | 实际操作与结果 |
| --- | --- |
| PIE 控制 | `get_current_level` 核对生产地图；`StartPIE` 后 `IsPIERunning=true`；结束时 `StopPIE` 后返回 `false` |
| Native 界面取证 | Slate `Observe / Snapshot / Screenshot` 取得真实战斗画面、手牌、血量、能量、牌堆及结束回合控件 |
| 输入结果核对 | `Hover / Click` 返回成功且按钮获得焦点，但当时没有结束回合；随后 `PressKey(Enter)` 才触发实际结束回合，不能把初次 Click 当作鼠标路径已通过 |
| 游戏与显示结果 | 日志记录手牌清理、敌方回合和下一玩家回合；UI 快照血量 `80/80 → 65/80`，抽牌堆 `6 → 1`、弃牌堆 `0 → 5`；新回合手牌 5、能量 `5/5`，Ready revision `4 → 9` |
| 清理与保护 | 停止 PIE、注销 observer 并关闭任务自有编辑器；原有七个文件 SHA-256 保持，工作区未新增项目修改 |

工具调用、截图和控件快照由当次会话实际返回；本地执行日志为 `Saved/Logs/Wave1DMcpCapabilityCheck.log`，没有另存截图文件。
这次只证明上述工具与一次键盘输入路径可用；没有验证卡牌拖拽、多选、完整连续动画或第 4／5 步的新能力内容。
Drag 等工具的存在不等于对应生产场景已通过；后续仍按具体门槛执行并核对实际结果。

## 2026-11-12 Wave 1D 第 2 步（Effect 复用通过）

实施基线：`b3449ff8b5454f3f18dd15df5b242c3f7ba75d5b`，分支 `main`。
本批结果提交与本条记录同批，可由 `git log -1 -- Source/SlayTheSpireDemoTests/Private/CardExpansionWave1DEffectReuseTests.cpp` 精确定位。
范围为 [Wave 1D 契约](CardExpansionWave1DReactiveExhaustPowers.md) 第 2 步：显式反应上下文、Draw／Block 双入口、共用 Action 构建、独立反应配置、零值和失败语义。
没有增加消耗 Trigger、事件字段或真实能力资产。

### 生成与构建

- 用户保存并关闭原 UE／Live Coding 后，按根 AGENTS 的 UE 5.8 bundled .NET 10 命令先生成工程，再构建 `SlayTheSpireDemoEditor Win64 Development -architecture=x64`；均成功。
- 首轮生成 **6.99 s**、构建 **141.51 s**；日志为 `Saved/Logs/Wave1DStep2ProjectFiles.log`、`Saved/Logs/Wave1DStep2Build.log`。
- 修正下述历史测试断言后，再次规定生成 **4.65 s**、构建 **6.00 s**；仅测试模块重编译。日志为 `Saved/Logs/Wave1DStep2RegressionProjectFiles.log`、`Saved/Logs/Wave1DStep2RegressionBuild.log`。
- 没有 C++ 编译警告或错误；工具仍提示 VS2022 不纳入 .NET 10 C# 工程，以及用户本地 `bAllowUBALocalExecutor` 设置已废弃。本批没有更改工具链、插件或构建配置。

### 聚焦 Automation

使用 UE MCP 在专用 `/Engine/Maps/Entry` 编辑器会话执行，参数为 `-unattended -nullrhi -nosplash -nosound`。
该会话只用于自动化，没有启动 PIE 或保存生产资产。

| 批次 | 精确范围 | 实际结果 | 本地报告 |
| --- | --- | --- | --- |
| 新行为及升级 | `SlayTheSpireDemo.CardExpansion.Wave1D.Effects` 六项；`SlayTheSpireDemo.CardUpgrade` 两项 | **8／8 通过，0 错误、0 警告，0.1637567 s** | `Saved/AutomationReports/Wave1DStep2/effects-upgrades.json` |
| 补充回归首次 | `SlayTheSpireDemo.Cards.AutomaticDescription.CompositionAndPreview`、`ExistingAssets`；`SlayTheSpireDemo.UIA3.ImmediatePreview.BlockUsesSelfPipelineAndIgnoresHoveredEnemy`；`SlayTheSpireDemo.Phase7E.Tail.CardDrawAndStatusOrder` | **3 项通过、1 项失败，4 条断言错误、2 条警告，0.1706710 s** | `Saved/AutomationReports/Wave1DStep2/regressions-initial.json` |
| 失败项修复后 | 仅 `SlayTheSpireDemo.Cards.AutomaticDescription.CompositionAndPreview` | **1／1 通过，0 错误、0 警告，0.0316379 s** | `Saved/AutomationReports/Wave1DStep2DescriptionRepair/index.json` |

首次组合过滤实际只匹配到新行为及升级八项；检查返回列表后，四个回归叶节点改用精确测试名执行，未把过滤表达式当作已执行证据。
`CompositionAndPreview` 的四处失败均因预期仍含“，共”，而既有用户提交 `f85b53e` 已将多段伤害改为“造成 {Value} 点伤害 {Hits} 次。”。
本批仅同步这四处断言与固定文本表，没有改变 Damage 运行时代码或当前卡面句式。
两个警告均来自 `CardDrawAndStatusOrder` 的空 `DebugStartingDeck` 测试夹具；该项的 Gameplay 顺序断言通过。
已通过的新行为、升级及其余三项回归没有受断言修正影响，按政策保留证据，不重跑、不汇总成一次新的套件运行。
执行日志：`Saved/Logs/Wave1DStep2Automation.log`、`Saved/Logs/Wave1DStep2DescriptionRepair.log`。

新增六项通过条件见专门文档第 9 节。实际证明包括：两入口基础／升级同参数等价、中文与预览正确、跨来源共享不污染、已建基础值冻结而 Block 修饰延后解析、Draw 跨洗牌的 Deck／事件范围／Source／writer 传递、Block 目标与显示身份、零值和失败不追加输出、乘法饱和以及无 writer 完成 Gameplay。
旧 `ExistingAssets` 检查加载八张生产卡牌的基础／升级描述与配置，没有重存资产。

### 文档与交付边界

专门契约、自动中文描述、阶段状态、调度导航与检查点同步；检查本批差异、相对链接和暂存格式。
原有 HUD、编辑器配置和 Cat-B 的七个文件保持原 SHA-256，排除本批提交；生成／本地文件不入库，不 push。
第 2 步 **COMPLETE／VALIDATED**。本批没有新增人工门槛，未执行 PIE、打包或 Shipping；第 4／5 步的生产地图内容及视觉验收仍待执行。
第 3–6 步尚未开始，Wave 1D 未整体验收、未封板。

## 2026-11-12 Wave 1D 第 1 步（契约文档检查）

核对基线为 `75dee0eb30b037d9024e59163c170454b9b98c5e`，分支 `main`。
本批只新增 [Wave 1D 专门契约](CardExpansionWave1DReactiveExhaustPowers.md)，同步阶段、调度和检查点。

- 已对照现有 Effect、消耗事件两处生产者、Dispatcher、Draw continuation、Block 管线、Status 容器和 G6／G9 契约，核对职责及执行顺序。
- 明确 Draw(0) 的合法空输出与 Block(0) 保留管线的区别；组合失败不得发布半批；层数冻结与来源开始前复核分别负责数值和资格。
- 文档 diff 与状态一致性检查通过；专门契约／检查点中的 13 个本地链接全部可解析，代码围栏配对完整；`git diff --check` 和包含新文档的 `git diff --cached --check` 均通过。
- 原有 HUD、编辑器配置和 Cat-B 的 7 个文件 SHA-256 与本批开始时一致；暂存范围仅本批 5 个 Markdown 文件，生成文件及无关修改均排除。不 push。
- 本批提交可由 `git log -1 -- docs/CardExpansionWave1DReactiveExhaustPowers.md` 定位。

本批没有执行 UE 工程生成、Development Editor 构建、Automation 或 PIE，不能作为 Wave 1D 运行证据。
第 1 步文档已完成；第 2–6 步待实施／验收。专门文档中的自动与人工清单均为后续门槛，Wave 1D 未验收、未封板。

## 2026-11-03 C：真实攻击片段与全身协同（自动门禁通过／攻击 USER_DEFERRED）

已接入本地 `Combat/MM_Attack_01`，站立攻击采用全身片段，跑动／空中攻击保留底层腿部并叠加上身；
制作、保存及重载通过，见 [c-authoring.json](references/metroidvania/state-machine/c-authoring.json)、[c-reload.json](references/metroidvania/state-machine/c-reload.json)。
模板攻击片段来源记录见 [c-attack-source.json](references/metroidvania/state-machine/c-attack-source.json)。
规定工程生成 PASS 8.14 s、Editor 构建 PASS 78.01 s；构建有 1 条 `GetObjectsWithOuter` 废弃 API 的 C4996 警告。

最终 UE MCP 聚焦 **13／13 PASS、0 错误、100 条故障注入警告，3.7474827766 s**，见 [c-automation.json](references/metroidvania/state-machine/c-automation.json)。
100 条警告全部归于 `Manny.MissingPresentationCannotGateGameplay` 的缺网格 `hand_r` 消息。
新增真实骨骼集成检查覆盖站立脊柱／左臂协同、移动和空中腿部底层保留、Root 稳定及 Reset 后恢复 Ready；不把数值通过扩大为主观动作质量通过。
原图的精确 AnimBP 受控 Pawn 核验通过，该只读核验脚本不注入输入、不修改地图或保存资源，回调已退役，见 [c-pie.json](references/metroidvania/state-machine/c-pie.json)。
其后的临时预览桥执行过一次攻击采样，检查视角与状态在交互期间发生变化，未将该采样记为视觉通过；预览桥随后退役，再开启正常镜头的新 PIE 供用户验收。

用户回执：“其余操作和图调试都正常”，对应 `USER_REPORTED_PASS`。
攻击回执：“仍有问题，先暂时这样吧，下一步再调整”，对应 **`USER_DEFERRED`，攻击未通过**。
本轮停止后续视觉调参并收口，后续攻击优化依用户安排；保留 B 先前的人工失败历史。
本批不记为全面人工通过或封板，详细范围与保护记录见 [状态机实施记录](MetroidvaniaStateMachineImplementation.md)。

## 2026-11-03 状态机迁移 B 历史（自动门禁通过／人工 USER_REPORTED_FAIL）

真实 `ABP_MVCharacter` 创建、编译保存及重载检查通过：父类为 `MVAnimInstance`，五态／20 转场、外层 Dash、19 个 ModifyBone 和六个本地片段采样已核对，无测试模块运行依赖。
制作与转场修正证据为 [b-authoring.json](references/metroidvania/state-machine/b-authoring.json)、[b-transition-fix.json](references/metroidvania/state-machine/b-transition-fix.json)，重载见 [b-reload.json](references/metroidvania/state-machine/b-reload.json)。
原模板、既有副本、地图及用户改动保持；本批定向更新角色 BP 动画类并新增 AnimBP，见 [b-preservation.json](references/metroidvania/state-machine/b-preservation.json)。

最终 UE MCP 聚焦执行 **12／12 PASS、0 错误、101 条警告，3.7493181229 s**，见 [b-automation.json](references/metroidvania/state-machine/b-automation.json)。
警告均为缺网格 `hand_r` 消息，实际归属为 `Manny.MissingPresentationCannotGateGameplay` 100 条、`Manny.ResetClearsPresentation` 1 条。
该最终结果在 fixture 生命周期引用和转场中断设置修正后取得；12 项包括 Movement 4、Melee 4、Manny 4，不与历史 11 项累加。

真实 `L_MV_3CLab` 的受控 Pawn 使用精确 `ABP_MVCharacter_C` 实例，角色／AnimBP 父类与 CDO 装配均正确；
`passed=true`、`input_injected=false`、`assets_saved=false`、`map_modified=false`、`callback_retired=true`，见 [b-pie.json](references/metroidvania/state-machine/b-pie.json)。
这是运行装配证据，没有重新执行旧 Action PIE，也不单独证明连续动作或手感。

用户随后反馈“攻击动作只有手动，其他部位没动，很僵硬”，B 人工验收记为 **`USER_REPORTED_FAIL`**。
这是该批当时的人工结果；随后实施 C，当前用户回执与停止调参决定见上方条目，历史 B 失败保留。
上述报告仍属于 B 当时的自动证据，完整范围见 [状态机实施记录](MetroidvaniaStateMachineImplementation.md)。

## 2026-11-03 状态机迁移 A：行为准入（COMPLETE／VALIDATED）

规定工程生成 PASS 8.97 s、Editor 构建 PASS 110.71 s，日志为 `Saved/Logs/StateAProjectFiles.log`、`StateABuild.log`。
UE MCP 显式执行 `SlayTheSpireDemo.Metroidvania` 的 11 项，**11／11 PASS、0 errors、3.2518747 s**；
新增断言覆盖 Character／组件入口互斥、实验开关绕过拒绝、冲刺期间早／晚跳跃缓冲、复位和有效对象 EndPlay 后入口关闭。
实际有 101 条缺少 mesh 时的 `hand_r` 警告，其中缺失表现故障注入 100 条、`Melee.BufferAndReset` 1 条。
开始回调同步复位有实际运行覆盖，命中回调取消的旧链保护没有另行独立用例，不扩大证据。

源／副本资源、角色 BP、两张原地图、材质、用户 HUD 与预存 Editor 配置 SHA 核对通过；未写入旧资产。
初次 dirty 查询处于 PIE，UE 资产接口返回不可用；MCP 停止 PIE 后确认 BP 和地图均未修改，再正常关闭并构建。
A 当时没有动画或布局变化，不新增人工视觉验收；后续 B／C 的自动证据及当前用户回执另列于上方。
完整范围及 [自动化](references/metroidvania/state-machine/a-automation.json)、[保护证据](references/metroidvania/state-machine/a-preservation.json) 见 [实施记录](MetroidvaniaStateMachineImplementation.md)。

## 2026-11-03 可编辑角色 BP 入口（COMPLETE／VALIDATED）

UE MCP 实际创建 `Metroidvania/Characters/Manny/BP_MVCharacter`，父类为原生 `MVCharacter`；
`compile_blueprint(warnings_as_errors=true)` 通过，仅定向保存该 BP。MCP 实际读取两张图：ConstructionScript 无新增逻辑，
EventGraph 仅有模板事件入口且无执行链；Gameplay 继承原生实现。[bp-creation.json](references/metroidvania/manny/bp-creation.json)

规定工程生成 PASS 5.97 s、Editor 构建 PASS 28.42 s，日志为 `Saved/Logs/MannyBPProjectFiles.log` 与 `MannyBPBuild.log`。
扩展的 `Manny.NativeAssembly` 通过 MCP 显式执行 **1／1 PASS、0 errors／warnings、0.61097753 s**，覆盖 BP 直接父类、
GameMode 默认 Pawn 及额外生成的真实 BP 实例、网格和动画初始化。[bp-assembly.json](references/metroidvania/manny/bp-assembly.json)

该批当时的真实 `L_MV_3CLab` PIE 核对通过：Controller 控制 `BP_MVCharacter_C`，模型使用 Manny 副本，动画实际初始化为 `MVAnimInstance`；
BP 默认网格变换与原生默认值一致，状态为 `BS_UP_TO_DATE`。只读观察器结束后退役，无输入注入或地图保存。
[bp-pie.json](references/metroidvania/manny/bp-pie.json)
29 个原副本重载与 SHA 保持，目录唯一新增资产为角色 BP；原模板、旧地图、材质、用户 HUD 与预存 Editor 配置改动保持。
[bp-resource-reload.json](references/metroidvania/manny/bp-resource-reload.json)

只读检查脚本曾因父类字段未公开及 Controller 的 Python 接口名称不匹配失败，分别改用 UE 公开的
`get_blueprint_parent_class`、`get_controlled_pawn` 后取得上述实际通过结果；没有为此改动 BP 或 C++ 行为，也未重跑已通过的编译／装配测试。
PIE 已停止，角色 BP 已通过 MCP 打开；数据蓝图页面可点击 `Open Full Blueprint Editor` 进入完整编辑器。
该角色 BP 补齐批次保持原 Gameplay／手感验收，当时没有动画状态图迁移或新的人工通过声明，详见 [实施记录](MetroidvaniaMannyImplementation.md)。

## 2026-11-03 Manny 的 Metroidvania 目录副本（COMPLETE／VALIDATED）

29 包通过 UE 原生 `AdvancedCopy` 与软路径重映射生成，目标为
`/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny`。原工程启动时源资产的 RootSet 保护曾阻止完整引用替换；
改用无项目 Runtime 模块、同源字节及同包路径的隔离临时 UE 工程完成复制，再按原生保存的目标包路径转入项目。
最初回调计数检查曾误将内部子对象数视为包数，已改为按实际包集合验证；失败尝试未改写原模板或旧地图。

实际通过证据位于 `docs/references/metroidvania/manny/`：

- `local-copy-staging.json`：29 包可载入，网格及六个动作使用副本骨架，hard／soft 包依赖无旧模板引用或缺失项目依赖。
- `local-copy-transfer.json`：转入真实项目的 29 个副本与隔离工程产物 SHA 一致。
- `local-copy-reload.json`：真实项目干净重载通过，29 个副本 SHA 与隔离产物逐项相等；角色及动画 CDO 已使用新根。
- `local-copy-assembly.json`：MCP 显式执行 `SlayTheSpireDemo.Metroidvania.Manny.NativeAssembly`，1／1 PASS、0 errors／warnings、0.0903087 s。

规定工程生成 PASS 5.96 s、Editor 构建 PASS 13.76 s，日志为 `Saved/Logs/MannyLocalProjectFiles.log` 与 `MannyLocalBuild.log`。
精确叶节点的前缀过滤请求曾返回未匹配测试，没有执行用例；随后显式指定完整名称取得上述单项结果。
源 29 包、两张原地图、3C 材质与预存 Native HUD 用户修改保持原 SHA；未重建 Actor 或保存旧地图。
本次 C++／测试只改 15 处资源路径，原有近战、移动和人工手感证据继续有效，未重复运行旧 11 项、Action PIE 或人工验收。
完整实现边界与证据链接见 [Manny 实施记录第 6 节](MetroidvaniaMannyImplementation.md#6-metroidvania-目录独立副本)。

## 2026-11-03 Manny 原生角色接入（COMPLETE／VALIDATED）

规定 UE 5.8 工程生成 PASS（9.64 s）；首次构建因局部变量遮蔽 C4458 失败，修正命名后 Editor 增量构建 PASS（7.78 s）。
原生载入验证确认 29 个模板包与本机来源 SHA 一致、无缺失 `/Game` 硬依赖，六个动作同骨架且时长有效，角色 CDO 使用 Manny 与 `UMVAnimInstance`。
两张原地图、3C 材质及预存 Native HUD 用户改动均保持原 SHA；没有重建路线、训练靶或重存模板资源。

通过 UE MCP 发现并执行 `SlayTheSpireDemo.Metroidvania`：Movement 4＋Melee 4＋Manny 3，**11／11 PASS、0 errors**。
共 101 条缺少 mesh 时读取 `hand_r` 的警告：故意移除模型的 Manny 退化测试 100 条、`Melee.BufferAndReset` 1 条；不记为无警告运行。
真实 PIE 的 Enhanced Input Action 检查 **4／4 PASS**：按住只出一刀、单跳空中命中、前摇复位无幽灵伤害、训练靶归零后实际等待恢复。
测试结束由 Reset Action 回出生点，报告无错误；实测中位约 60 FPS，仅证明本次运行，不作为 30／60／120 三档结果。
初次在旧 PIE 中因训练靶不满血未满足前置条件，未注入输入；MCP 重开干净 PIE 后完成上述通过结果。

来源、原生载入、Automation 与 Action PIE 证据位于 `docs/references/metroidvania/manny/`，精确日志与边界见
[Manny 实施记录](MetroidvaniaMannyImplementation.md)。用户于 2026-11-03 对干净 `L_MV_3CLab` 的本批物理键鼠清单回复：**“全部正常，通过”**。
人工通过范围为 A／D、轻点／长按 Space、二段跳、Shift、左右地面／空中挥剑、挥剑时 R 后重攻，以及脚底、握剑、跑跳／落地衔接、挥剑方向和原有操作手感。
实现提交 `f45cb96` 的本批接入已验收完成；本次只记录回执并核对文档，不重跑仍有效的构建／Automation／PIE，不声称完整 P2、packaged-game／Shipping 验证。

## 2026-11-03 B 猫 Tripo GLB（静态检查已完成／用户停止后续修整）

用户已明确停止该源的后续修整，改找免费现成角色；本节保留已完成检查的历史证据，不再等待采用或造型回执。
此前用户提供 GLB 检查疑似外观变形，实际通过 Blender MCP 导入独立 `CatB_Tripo_Inspection`，
原 `Scene`、`CatB_M1_Blockout`、`CatB_M1_Blockout_v2` 的对象和变换、原当前文件路径均保持；后台 Blender 原生重开渲染。
源文件未修改；项目副本为 `Content/SlayTheSpireDemo/Metroidvania/Characters/CatB/Source/Tripo/CatB_Tripo_Original.glb`，
SHA-256 为 `c2d5109ed4ded4978ef6689dc65201a77543c25bd5bf912fd01e9f2607b248df`，与用户原文件一致。

实际证据位于 `docs/references/metroidvania/cat-b/tripo-inspection/`：
`glb-metadata.json` 记录一个 mesh／primitive／材质、56,199 顶点、100,610 三角面、三张嵌入 4096×4096 贴图，
无 skin、骨架、动画或形态键；有两个零面积三角面。坐标、UV 和法线数据有限，法线单位化；这些数据检查不证明视觉或变形质量。
`import-report.json` 确认 Blender 5.2.3 LTS 实际导入、身高 1 m、未修网格、未导入 UE 及原现场保护。
`render-report.json` 记录十张 900×1000 对照图：原 PBR、白模、关闭法线和中性材质，几何未改。
中性材质保留 baseColor／UV，固定 roughness=0.7、metallic=0、关闭 normal，仅为诊断预览，不是成品 PBR 修复，也未写回源文件。

实际可见白模主体完整，可作为修整基底；头眉眼颜色／口鼻灰斑、手指黏连、扁带状尾巴和裤靴鼓包仍需修整。
原 PBR 呈湿亮并放大局部凹凸，关闭法线有所改善；未将此观察写成网格、造型或材质验收通过。
同相机、同几何的对照图保留供历史查看；当前不再安排该输入的采用或造型验收。没有绑定、姿势变形、换装或 UE 可玩验收。
当前 GLB 只记录生成器 `Tripo`，没有 H 算法版本标记；“H2.5”是用户描述，不由当前生成面板推断该文件的算法版本。
V1 造型为 `USER_REPORTED_FAIL`；V2 由用户取消继续修订，未验收、未提交并保留，旧静态数值证据不撤销。
本批没有 UE 变更，依执行政策未运行 UE 构建、Automation 或 PIE。完整发现、证据链接和中文对照步骤见 [Tripo 检查记录](MetroidvaniaCatTripoInspection.md)。

## 2026-11-02 B 猫比例草模（Cat-B／M1 历史，静态技术检查通过／V1 造型后续被否决）

用户授权从 M0 进入比例草模。实际通过 Blender MCP 在独立 `CatB_M1_Blockout` 场景制作静态猫角色，
以项目场景及依赖单独写出，再由隔离后台 Blender 原生保存为普通 `.blend`，重新打开验证通过。
源文件为 `Content/SlayTheSpireDemo/Metroidvania/Characters/CatB/Source/CatB_M1_Blockout.blend`，
最终 SHA-256 为 `41cefb7865c702b34079d4391e1e374e3cbfec4728b562cff959f0d055739147`。

Blender 5.2.3 LTS 实测耳尖总高 174.511 cm、头顶 159.9405 cm、约 5.73456 头身；
肩／袖接合宽 47.4 cm、含右肩甲 52.7126 cm、腰带扣中心 90.2 cm，均通过本轮定义的静态检查。
尾部控制截面中心折线约 70 cm，武器父空间刃尖至柄尾 85 cm；前者不冒充细分表面弧长。
四种“上衣 01／02 × 右肩甲开／关”状态全部通过：上衣互斥、共享身体／裤靴对象身份与数据及变换保持，
肩甲独立开关。最终采用 Layer Collection `exclude` 一次切换视口／渲染。

实际证据位于 `docs/references/metroidvania/cat-b/m1-blockout/`：
`validation.json` 为 `passed=true`；`measurements.json` 记录场景清单；`live-preservation.json` 记录
实时 MCP 核对原 Scene 中 Camera／Cube／Light 的类型和变换、原文件路径均未改变。
导出的最终文件仅含项目场景，没有带入原默认对象。六张 900×1000 EEVEE 渲染覆盖两上衣各装上／卸下肩甲、正面与严格侧面。
原生保存后的后台重开检查使用 `--python-exit-code 1`，没有 `Library file` 警告。
制作、调用与验证源码分别为 `tools/build_cat_b_blockout.py`、`tools/blender_mcp_call.py`、`tools/validate_cat_b_blockout.py`。

用户后续明确反馈“完全不像呀”，V1 造型为 **`USER_REPORTED_FAIL`**。上述静态技术证据保留，但不代表外观通过；V2 修订后来由用户取消，未验收、未提交。
本轮仅静态曲面／分件比例草模，无骨架、蒙皮、动画、FBX 或 UE 导入，未替换现有 3C 角色／地图／Gameplay。
没有运行 UE 构建、Automation 或 PIE，不把静态切换记成蒙皮或游戏内换装通过；3C-A 原人工待验状态保持。
尺寸定义、容差、真实交付链接与最短打开／切换步骤见 [M1 实施记录](MetroidvaniaCatBlockoutM1.md)。
下方 M0 条目保留其设计交付阶段的历史证据。

## 2026-11-02 B 猫造型与规格（Cat-B／M0）

用户已选定拟人灰猫 B 方向，本轮范围是确定画风、尺寸、两上衣共用结构、裤靴、可拆肩甲、武器配色与动作清单。
专用合同为 [B 猫角色规格](MetroidvaniaCatCharacterSpecification.md)。
原始 B 图与双上衣对照图保存在 `docs/references/metroidvania/cat-b/`，完整提示词与来源一并保留。

本轮验证范围为文档／引用／参考图片完整性检查及 `git diff --check`。
实际检查通过：专用规格和来源记录中的相对链接均存在；选定图为 1254×1254、双上衣图为 1672×941，
两张 PNG 的 SHA-256 与来源记录一致，两个完整提示词文件存在且非空，差异空白检查通过。
规格已对照实际 `AMVCharacter` 的 34／88 cm 胶囊、`UMVMeleeComponent` 的 0.08／0.10／0.16 s 时间，
这些只是后续资产须满足的边界，没有通过概念图宣称 174 cm 模型已适配或动作已完成。
本轮没有 C++、UE 资产或地图变更，按 ValidationExecutionPolicy 不运行构建、Automation 或 PIE。
未制作 `.blend`、FBX、骨骼、服装蒙皮和动画，实际换装、侧面可读性及人工手感门禁均待后续执行。
此前 3C-A 的有效测试与人工待验状态保持。

## 平台人物 3C-A 跳跃与近战 — 2026-11-02（实现及自动门禁通过／人工待验）

本批承接已验收 P1，新增自制关节剑士、程序动画、剑弧／命中火花、四个原创短音及普通近战训练场。
近战使用 0.08 s 前摇、0.10 s 生效、0.16 s 后摇和 0.12 s 单槽缓冲；同一刀同一目标至多扣血一次，
按稳定 `SpawnId` 排序，检查遮挡，锁定该刀朝向，并与冲刺双向互斥。
训练靶为 3 HP，归零后约 1.2 s 恢复。本批是 P2 的近战子集，未交付完整敌人、玩家受伤／复活或存档点。

### 自动化门禁及实际证据

| 项目 | 实际结果与证据 |
|---|---|
| 规定项目生成 | PASS，7.76 s；`Saved/Logs/Metroidvania3CProjectFiles.log` |
| 首轮含 Gameplay 实现的 Editor 构建 | PASS，71.08 s；`Saved/Logs/Metroidvania3CBuild.log` |
| 最后表现修正后的 Editor 构建 | PASS，13.76 s；`Saved/Logs/Metroidvania3CBuildVisual.log` |
| 受影响聚焦 Automation | UE MCP 前缀 `SlayTheSpireDemo.Metroidvania`：8／8 Success、0 错误、0 警告，合计 1.817153 s；`Saved/Metroidvania3CAutomation.json` |
| 真实新地图动态状态 | Enhanced Input Action 注入 4／4 通过、`passed=true`，实测中位 59.99952 FPS；`Saved/Metroidvania3CPIE.json` |
| 场景与资源组装 | 已保存独立 `L_MV_3CLab`、六个脚本自有 Actor（两个靶、四个路标）、`M_MV3CSurface` 和四个 SoundWave；`Saved/Metroidvania3CLabSetup.json`、`Saved/Logs/Metroidvania3CEditorFinal.log` |
| 双实例保存冲突恢复 | 单实例下地图、材质强制保存均成功，6 个生成 Actor、靶 101／102 与 4 个音频完整，未重建 Actor；`Saved/Metroidvania3CSaveRecovery.json` |
| 作者脚本预检 | 5／5 定向检查通过；只执行 AST 抽取的路径／唯一实例预检，无 Unreal 装配或资产写入；`Saved/Metroidvania3CAuthoringPreflight.json` |
| 保存后重载／最短 PIE | 从磁盘重载后 6 个生成 Actor 齐全、map／material 不脏；`MVGameMode`／`MVCharacter_0` 与靶 101／102 可运行，PIE 启动 0.146 s；`Saved/Metroidvania3CSaveRecoveryMCP.json`、`Saved/Logs/Metroidvania3CSaveRecovery.log` |

八项 Automation 包含四组既有 Movement 回归与四组 Melee 测试，不记成八项新增近战测试，
也不与 P1 历史测试累加。动态报告证明真实地图中的攻击、训练靶生命／恢复和输入生命周期状态，
不证明物理键鼠、音画或主观手感；约 60 FPS 的本次运行不等同于新地图 30／60／120 三档通过。

上述 Automation 与动态状态证据在最后的可视部件更新同步、剑角及播放音量 `0.35` 修正前取得。
后续变更仅影响表现，最终构建已通过；按验证政策复用未受影响的状态门禁，未重复运行，
不能将这些报告写成最后表现修正后重新执行的证据。

首次场景组装采用通用 World 复制入口时触发 GC fatal，保留于 `Saved/Logs/Metroidvania3CEditor-backup-2026.11.02-06.49.46.log`。
作者脚本已改用 `NewLevelFromTemplate`，后续原生组装与保存成功；该失败属于已替换的地图复制流程，
不混作当前 Gameplay 测试失败或仍存在的运行阻塞。
原 `L_MV_MovementLab` 的 SHA 与 git 内容匹配，未修改其地图资产；Native HUD 既有用户修改已保护。
本批未引入第三方角色／录音，四个 WAV 由保留的固定 seed 标准库生成器原创合成。

后续两个同项目 Editor 并行，新实例重放旧自动装配 hook，在地图／材质保存时出现 Error 32 文件共享冲突。
此时中断装配的内存地图已经移除旧生成 Actor；没有将它直接保存覆盖完整磁盘地图。
完整地图、材质、失败临时文件及日志已备份到 `Saved/Recovery/Metroidvania3C_20261102_170829/`。
自动装配 hook 与一次性恢复保存 hook 均已退役为无写入提示，已执行恢复脚本保留在上述备份目录的
`mv_3c_recovery_verify.executed.py`。作者脚本增加完整项目路径、唯一实例与未保存输出检查；
双实例拒绝、路径归一化、查询失败拒绝、不可读进程拒绝、当前单实例识别五项定向检查均通过。
旧 GC Fatal 与本次 Error 32 分别记录，不把当前保存失败说成新一次 GC 崩溃。

单实例恢复保存后通过 UE MCP 重新从磁盘载入：6 个生成 Actor 齐全，地图／材质 `is_dirty=false`。
最短 PIE 运行时同样有 6 个生成 Actor、`MVCharacter_0`，靶身份 101／102、MaxHealth 均为 3；
日志没有 Error 32、GC Fatal、`LogPython Error` 或 `LogWindows Error`。
MCP 重启后的旧会话失效已重新连接解决。此次未重建 Actor，未重跑有效 Gameplay／Action 测试或构建 C++。
地图由 UE 原生重保存产生的真实变更纳入修复提交，SHA-256 为
`6648f39de7ab9f23d2ea616af49f7ff480289dfb73ea4a4c2a17e330729bdd82`；材质字节、P1 源图及 Native HUD 用户资产保持。
保存冲突恢复已通过，不扩大为 3C 音画／物理按键人工验收。

### 人工 PIE 门禁

状态：**USER ACTION REQUIRED：3C 音画、物理键鼠与手感待用户试玩，未取得人工通过回执，未封板。**

保存恢复后的单 Editor 会话已打开
`/Game/SlayTheSpireDemo/Metroidvania/Maps/L_MV_3CLab` 并完成最短 PIE，日志 `Saved/Logs/Metroidvania3CSaveRecovery.log`，
没有运行自动装配或输入脚本。用户在此图使用 A／D、Space、Shift、鼠标左键和 R，检查即时起跳、
长短跳／二段跳、移动跳攻、单击／快速点击／按住左键、攻向与刀光、冲刺互斥及复位。
通过条件为动作可读且响应自然，每刀只扣一次 HP，挥空／命中可区分，声音不过载，
训练靶归零后恢复，镜头与文字保持可读，R／落坑后没有残留动作或补刀。
反馈须说明通过与否、具体操作和观察；截图不单独证明连续运动、声音或键鼠手感。
完整范围、操作清单及后续状态见 [3C-A 实施记录](Metroidvania3CImplementation.md)。
P1 已有人工通过记录保留；本批不将其扩展成新增 3C 的人工通过，也不声明完整 P2 完成。

## 平台玩法 P1 移动灰盒 — 2026-11-02（COMPLETE／VALIDATED）

本次新增独立平台移动实现、四组聚焦 Automation 与专属灰盒资产。旧执行环境的目录访问失败
不再构成当前阻塞。规定 UE 5.8 项目生成通过，8.28 s，日志 `Saved/Logs/MetroidvaniaP1ProjectFiles.log`。
首次实际编译的 Controller `C4458` 遮蔽问题修正后，Editor 构建通过，8.15 s，
日志 `Saved/Logs/MetroidvaniaP1Build.log`。测试世界修正后的移动验证构建再次通过，13.36 s，
日志 `Saved/Logs/MetroidvaniaP1BuildFixture.log`。

聚焦前缀 `SlayTheSpireDemo.Metroidvania.Movement` 的首次运行因测试世界同步 Tick 未推进
`GFrameCounter` 而失败；按引擎测试世界模式修复帧推进、结束清理，保留原业务断言后，
在重启后的 UE MCP 会话重新发现并运行完整前缀：**4／4 通过、0 失败、0 跳过、0 警告**，
合计 0.809 s。逐项结果 `Saved/MetroidvaniaP1AutomationFixture.json`；执行日志
`Saved/Logs/MetroidvaniaP1EditorFinal.log`。四项为 `JumpBudgetAndCoyote`、`BufferedJumpAndCut`、
`DashSweepAndTiming`、`AirDashCooldownAndReset`，失败和重跑批次不累加。

原生 `MVGameMode` 已成功载入并绑定 `L_MV_MovementLab`。作者脚本已实际执行，输出
`MV_MOVEMENT_LAB_SAVED` 并保存 27 个生成 Actor、6 个材质；旧的编译提示路标已移除。
清单 `Saved/MetroidvaniaLabSetup.json` 记录出生点 `(0,0,100)`、600 cm 断口与 240 cm 高台，
作者日志 `Saved/Logs/MetroidvaniaP1Editor.log`。早先碰撞 trace 与视口证据仅证明场景布局。

真实地图 PIE 已通过当前运行时 Enhanced Input Action 注入执行路线、能力门、撞墙及复位场景。
首轮 `Saved/MetroidvaniaP1PIE.json` 的 18 项行为全部通过、`error=null`，但 120 目标实际中位
仅 82.717 FPS，未达到目标 ±15% 条件，报告总值保持 **`passed=false`**，不记作整批通过。
其中有效 30／60 两组各六项的实际中位分别为 29.99985／59.99952 FPS，予以复用。
仅补跑 120 组：`Saved/MetroidvaniaP1PIE_120.json` 为 **6／6 通过**、`passed=true`、`error=null`，
实际中位 116.71198 FPS，在同一 ±15% 条件内。三档合计 **18 个不同场景**有有效分组通过证据，
不将重叠 120 补跑累加为 24 项。日志为 `Saved/Logs/MetroidvaniaP1EditorFinal.log` 和
`Saved/Logs/MetroidvaniaP1Editor120.log`，执行脚本 `tools/validate_metroidvania_movement_pie.py` 支持可选 `120` 参数。

120 补跑临时使用 `r.ScreenPercentage=50`、`r.Editor.Viewport.OverridePIEScreenPercentage=0`；
结束已恢复本次原值 `0`／`1`，`t.MaxFPS=0`，后台节流也已恢复，没有保存配置。
此证据证明实测帧率下的真实地图动态规则与碰撞，不证明原生分辨率 120 FPS 性能、物理按键、
HUD 视觉或主观镜头／手感。按用户要求优先使用 UE MCP，人工键鼠操作与体验由用户验收，
其通过依据为下述明确回执，自动验证与用户体验证据分别记录。

用户随后报告移动时墙上 3D 文字模糊。已仅在 `AMVCharacter::CalcCamera` 输出中覆盖
`MotionBlurAmount=0`，全局 Config、TSR 和移动规则未改。该修正后的最终 Editor 构建通过，
13.18 s，日志 `Saved/Logs/MetroidvaniaP1BuildCamera.log`；重启编辑器日志
`Saved/Logs/MetroidvaniaP1EditorManual.log`。用户随后明确确认“已改善，文字可读”，
本项记为 **USER_REPORTED_PASS**，关闭移动时墙上 3D 文字可读性复验。
上述四组 Automation 与 18 个动态场景在相机修正前执行，因其 Gameplay／物理证明范围未受影响，
按验证政策复用，未重复运行，不能称为相机修正后重新跑过的通过记录。

用户随后针对明确列举移动、长短跳、二段跳、冲刺、镜头跟随、不穿墙、落坑／R 复位、
1／2 开关、鼠标左键并链接完整第 6 节清单的问题，明确回复“其余项目也全部通过”。
两条回执共同关闭人工清单，全部记为 **USER_REPORTED_PASS**。P1 实现与验收 **COMPLETE／VALIDATED**，
无剩余人工待办；不把用户回执写成代理实操或新增自动运行记录。
没有 packaged-game／Shipping 证据，不扩大为原生分辨率 120 FPS 性能证明；没有单独封板授权，不标记 SEALED。
完整证据、范围及中文清单见 [P1 实施记录](MetroidvaniaP1Implementation.md)。
本批以独立本地提交交付，不 push，不进入 P2；既有卡牌证据不变。

## C1／Warcry 独立收口验证 — 2026-10-10

G9 已快进本地 main 至 `3a6c894`，C1 分支约定 `dbe6f9d`；本次唯一 C++
修改为测试，运行时和资产未改。真实升级 Action 的新用例补足升级数量
三／零、错误数量不部分提交、逆序输入 canonical 置顶和一次清理。
规定生成／Editor 构建 9.83／419.70 秒成功；一次聚焦 C1 与共享边界
10/10 成功，零警告／失败／未运行。报告 `Saved/AutomationReports/C1Closure/index.json`，
日志 `Saved/Logs/C1ClosureAutomation.log`；验证时 `dbe6f9d` 加最终测试修改。
最终测试提交 `a2c314a`；在该 HEAD 完成独立 Base／Upgraded 生产 Native
`L_Battle_RuinedCitadel` PIE，B／D1／D2 实例均默认 true，无资产保存。
真实升级 Action 后冻结战吼为升级态、抽两张；实际候选／确认按钮证实
选满不自动提交，准确置顶、通用自身消耗一次和再次抽回同一 RuntimeId。
Base 选中／抽回 9，Upgraded 选中／抽回 1；后续实际防御正常打出，Idle／
解锁、Energy=3、Discard=2、Exhaust=1。时间线和截图位于
`Saved/C1ClosureVisualEvidence/`，日志 `Saved/Logs/C1ClosurePIE.log`；临时
工具的受保护成员／错误选牌入口失败如实记录，改为公开显示和真实按钮
后完成，未修改或重放 Gameplay。自有编辑器 57232 正常关闭。
证据提交 `3091762` 后，用户于 2026-10-10 明确回复“C1 验收通过，封板”。
该回执关闭原计划最终用户确认门槛，C1 COMPLETE／VALIDATED／SEALED。
封板只改文档，复用 `a2c314a` 的实际构建／自动化／PIE，未重新运行；代理
实操与用户对完整结果的最终验收分别记录，不虚称用户亲自跑了新增 PIE。
随后按用户要求，本地 main 从 `3a6c894` 快进至封板 `b9e1b5e`，无冲突。
合并后核对 Source／Content／Config／Plugins 与封板分支完全一致，外部
HUD SHA256 保持；只更新合并回执，不重新运行有效构建／自动化／PIE。
详细范围和中文清单见 [C1 收口](CardExpansionWave1CC1Closure.md)。

## G9-F 证据审查与封板 — 2026-10-10

审查 HEAD `b7570aa`，运行时代码 `50b7e24`，封板交付 `b0fc8c8`。本批仅文档，按执行
政策没有新构建／Automation／PIE。阶段依赖、生成／构建日志、有效
报告、同名失败后续成功、默认生产读回及用户人工收口已核对。
完整提交／证据表与当前生效契约见 [F 封板](SelectionPresentationG9FSeal.md)。

最新运行时证明仍为 E 的 `G9ERepair` 90 项（86 成功、4 预期警告通过）
及最后 `G9ENullOwner` 单项成功；其他未受影响门槛按阶段复用，不相加，
不宣称本次最终 HEAD 一次全量通过。本地同名 G9A 报告属于 2026-09-13
旧运行，明确排除；10 月 A 的 17 项只复用 `cafe7bf` 已提交的历史证据。
用户反馈的 B 全部门槛及 C／D1／D2 运动视口人工通过保留其来源限制。

**G9 COMPLETE／VALIDATED／SEALED**，无剩余 G9 人工待办。Native B／
D1／D2 默认开启；未增加 Blueprint 图、打包或 Shipping 验证，独立卡牌／
角色动画任务不在封板范围。外部 Native HUD 资产原 SHA256 保持并排除
提交；Saved／生成文件不提交，不 push。

## G9-E 集成与清理 — 2026-10-10

契约 `e82595b`，验证时为该 HEAD 加最终 Native C++／测试工作区，均收进
实现与验收提交 `50b7e24`。后继只补文档编号，不影响以下证据。
输入退役即时通知、ViewModel／Controller 替换、旧计时器与回调隔离，
重复单实例状态清理已实现。详细命令范围、失败原因、日志与中文 PIE
结果见 [E 执行](SelectionPresentationG9EExecution.md)。

四次规定生成／Development Editor 构建均成功。首轮 107 项成功、2 项
失败后 GC 夹具崩溃，未导出完整报告；修复后受影响范围
`Saved/AutomationReports/G9ERepair/index.json`：90 项，86 成功、4 项既有
预期警告通过、0 失败／未运行。未受后续改动影响的首轮 HandInteraction
13 项和 CardSelection.Presentation 13 项（含 G5）日志成功证据继续有效。
最终空所有者重复退出检查仅重跑 1 项成功：`G9ENullOwner/index.json`。
不把这些重叠或不同范围的报告相加。

生产 Native MCP PIE：关闭 D2 时指针草稿即时退役、旧 FIFO 不执行、原牌
及后续正常输入各结算一次；Skip 清理与 DamageNumber 共存；战吼 Blocking
抽牌后的防御选择／确认、强制选择结束回合禁用及恢复后排列／输入通过。
图片、冻结时间线已实际查看，保存于 `Saved/G9EVisualEvidence/`；日志
`Saved/Logs/G9EPIE.log`。旧 D2 窗口缩放人工通过复用，E 无剩余人工门槛。

实际 Native 默认 B／D1／D2=true；PIE 已停止，编辑器关闭，无资产保存。
外部 HUD 资产 SHA256 保持并排除提交。**E COMPLETE／VALIDATED**；F 未
开始，G9 NOT SEALED。

## G9-D2 独立 Native 默认启用 — 2026-10-09

人工收口起点 `a40335f`，默认开启交付 `a6bc659`。本批仅启用 Native D2 默认，并在共享 C／D1 夹具
显式关闭 D2，保留原 Blocking 断言；D2 用例仍显式开启。规定生成／
Development Editor 构建 8.73／186.53 秒通过。实际一次聚焦 85 项：84 成功、
1 个既有 R8 异常身份拒绝预期警告通过、0 失败／未运行。精确范围与
`G9D2Default` 报告／日志见 [D2 执行](SelectionPresentationG9D2Execution.md)。
不与前一批 97 个不同案例累加，不重跑用户已通过的动画门槛。

新编辑器生产 `L_Battle_RuinedCitadel`，无临时覆盖：C++ CDO、Blueprint CDO、
HUD 实例均读回 B=true／D1=true／D2=true，初始 Idle、未锁定、可结束回合、
无反馈、能量 5。PIE 已停止并查询 false，编辑器 PID 32476 空闲保留。
未保存资产；外部 Native HUD 原 SHA256 保持并排除提交。不 push。
D2 COMPLETE／VALIDATED／NATIVE DEFAULT ENABLED；E／F 未开始，G9 NOT SEALED。

## G9-D2 最后一项人工验收收口 — 2026-10-09

用户在交付 `557fceb`（实现 `ab07abb`）后回复“验证通过”，对应唯一剩余的
卡牌仍在入场／尾部续接运动时缩放窗口、之后悬停／再出牌门槛，记为
USER_REPORTED_PASS。全部 D2 人工待办关闭。复用既有构建、97 个不同案例
有效通过证据及其余生产 PIE；不把用户反馈当作新构建、配置读回或截图。
本批仅更新验收状态，无新 UE 执行。D2 COMPLETE／VALIDATED，Native 默认
开启待下一独立代码／验证批次；E／F 未开始，G9 整体 NOT SEALED。

## G9-D2 入场解耦实施 — 2026-10-09

实现提交 `ab07abb`；验证在契约 `931eb30` 加最终 Native C++／测试工作区执行。完整范围、失败
原因及文件见 [D2 执行](SelectionPresentationG9D2Execution.md)。首次工程生成／
Development Editor 构建 10.81／390.50 秒通过；后续夹具修正均先生成再
构建，通过时间 9.20／12.70、8.19／23.56、7.66／77.36 秒。
首轮报告 `G9D2` 实际 83 项（76 成功、4 带预期警告通过、3 失败）。
修正新增夹具的自身目标与封存记录引用保留，报告 `G9D2Repair` 30 项
（29 成功、1 失败）；包括补跑原前缀写错遗漏的 HandInteraction／冻结
CardPlayed 卡面。剩余格挡窗口缺少 Native 表面，补齐后只重跑受影响
Loss／Capacity，`G9D2BlockFixture` 为 2/2 成功、无警告。
全部原始失败保留，97 个不同案例有最后有效通过证据，4 个既有预期警告
案例；重叠的 83／30／2 不相加，不声称最终版本一次 97/97。

生产 `L_Battle_RuinedCitadel` Native PIE 实际观察入场期间历史继续、确认
后续两牌 FIFO／多视觉重叠、一次性结束回合、战吼跨选择 Blocking 回退、
关闭后未来去向照常提交、同 RuntimeId 下一回合重新出牌和 Skip 清理。
日志 `Saved/Logs/G9D2PIE.log`，截图／时间线 `Saved/G9D2VisualEvidence/`；
临时观察器只调用公开 HUD 请求／策略与读取冻结视图，未写 Gameplay 或
资产，未改时长。Native C++／Blueprint CDO 读回 B=true、D1=true、D2=false；
当前运行实例 D2=true、Idle、未锁定、可结束回合、无反馈，保留给用户验收。

唯一未完成的实际运动中缩放窗口为 USER ACTION REQUIRED，中文操作及
通过条件见 D2 执行文档。状态 IMPLEMENTED／AUTOMATED GATES PASS／
PARTIAL PIE／NATIVE DEFAULT OFF；不进入 E／F，不封板。外部 Native HUD
资产 SHA256 未变且排除提交；不 push。

## G9-D1 独立 Native 默认启用 — 2026-10-09

起点 `1cc58de`（人工收口），交付 `98d917a`；代码批次仅启用原生 D1 默认和明确旧 Blocking
回退测试的关闭策略。规定生成／Editor 构建通过：8.43／201.97 秒。
首轮实际 65 项为 63 成功、1 带预期警告通过、1 失败；唯一失败案例
`G9B.NativeHandBlockingWithoutTick` 隐式依赖旧默认，改为已有运行时入口
显式关闭 D1，原断言全部保留。修正后规定生成／构建 3.83／6.96 秒通过，
仅该项重跑 1/1 成功、零警告／失败。其余 64 项证据复用，65 个不同案例
有有效通过证据，不相加、不宣称最终版本一次 65/65。范围／报告见
[D1 执行](SelectionPresentationG9D1Execution.md)。

MCP 生产 Native 地图新启动，无临时覆盖，C++ CDO、Blueprint CDO、HUD
实例均读回 B=true／D1=true；初始 Idle、未锁定、可结束回合、无反馈。
PIE 停止／查询 false、编辑器关闭，无资产保存，保留外部 Native HUD 原
SHA256 并排除提交。用户已关闭全部人工门槛，不重复播放或要求验收。
D1 COMPLETE／VALIDATED／NATIVE DEFAULT ENABLED；入场仍 Blocking，
D2／E／F 未开始，G9 整体 NOT SEALED。不 push。

## G9-D1 最后一项人工验收收口 — 2026-10-09

用户在交付 `2fd0992` 后确认“验收通过”，对应唯一剩余的尾部运动中缩放
窗口门槛，记为 USER_REPORTED_PASS。全部 D1 人工待办关闭。用户未另行
提供执行 HEAD／配置／影像，反馈关联最近交付（代码 `96de67b`）及其保留
的 Native PIE；不虚构新的代理执行。此前未命中的工具记录仍保留为历史。
本批只改文档，无新 UE 构建／自动化；有效证据复用。D1 独立默认启用及
生产读回为下一批，D2／E／F 未开始，G9 整体未封板。

## G9-D1 去向尾部实施 — 2026-10-09

契约基线 `a211cd2`，已交付实现 `96de67b`。规定生成及 Editor 构建通过（首轮 10.06／
313.27 秒）；聚焦 91 项为 87 成功、4 带预期夹具警告通过、零失败／未运行。
补充视口失效／私有几何防护后生成／构建通过（7.12／9.07 秒），仅重跑
受影响 G9D1／G9C.Visual，10 项成功、零警告／失败。首轮未受影响证据复用；
准确范围及说明见 [D1 执行](SelectionPresentationG9D1Execution.md)。

首次启动被 Windows 锁屏阻止。用户解锁后在 HEAD `b9dec42`／代码
`96de67b` 的生产 Native 浮动 PIE 临时开启 D1，D3D12／SM6、B=true。
实际观察通过：打击尾部与排队燃烧入场共存、尾部期间一次结束回合、
同 RuntimeId 第二回合再出牌、战吼强制选择与消耗尾部、关闭及 Blocking
回退、无活动 Blocking unit 的尾部 Skip 与后续技能出牌。
只有“尾部仍在运动时缩放窗口”尚为 USER ACTION REQUIRED；工具缩放晚于
尾部结束，不能冒充通过。缩放后的实际出牌正常。证据在
`Saved/G9D1VisualEvidence/` 及上述专用文档；黑色编辑器 `OverlapLater.png`
明确排除游戏视觉证据。此次未改 C++，复用既有构建／自动化。
保留已临时开启 D1 的 GameInstance_2 PIE 供唯一剩余人工操作，最终 Idle、
未锁定、无反馈；无资产保存。D1 IMPLEMENTED／AUTOMATED GATES PASS／PARTIAL PIE／DEFAULT OFF，
不得宣称 COMPLETE 或进入 D2；C／B 验收不重开，G9 未封板。

## G9-C 最后一项人工验收收口 — 2026-10-09

用户明确回复“验证通过”，对应上一条交付中唯一剩余的运动帧内窗口缩放
检查。此项记为 **USER_REPORTED_PASS**，C 的全部人工门槛关闭；状态更新为
**G9-C COMPLETE / VALIDATED**。收口前 HEAD 为 `dc88bd6`，代码实现为
`5f1d4aa`／`c69b0ac`。用户未另行提供执行 HEAD、配置或影像，不将反馈
扩写成代理新增 PIE／构建／自动化运行。

本次仅更新文档，复用下列有效通过证据；diff 与状态一致性检查后独立本地
提交。Blocking 时序不变，D1 进入条件满足但尚未实施，G9 整体未封板。
完整边界见 [G9-C 执行记录](SelectionPresentationG9CExecution.md)。

## G9-C Native 独立视觉所有权 — 2026-10-08

实施基线 `c69b0ac` 加第二批代码。规定最后生成／Editor 构建通过
（4.31／7.01 秒）；首轮 86 项为 85 成功、1 预期警告，最终修改仅重跑
受影响 59 项，58 成功、1 预期警告，均零失败／未运行。另一次 Selection
接口调整回归 27 项通过；各轮不能相加，86 个不同案例有有效证据。
新增四项覆盖主 Controller 路径、GC、容量、纯准备、视觉丢失、正式所有者、
解绑无 Tick 及旧 Session／回调隔离。完整范围及编译修复如实记录在
[G9-C 执行](SelectionPresentationG9CExecution.md)。

生产 Native 浮动窗口 PIE，D3D12／SM6、G9=true。真实操作确认 Hosted
主路径、实际持牌来源、抽牌／能力、战吼跨选择、保留 job 视口变化及
Resolving 0.2 秒时调用既有 HUD Skip 后的新牌完成。最终 Idle、解锁、
反馈为空，无残留。PIE 停止并关闭编辑器，无资产保存。卡牌仍在运动的
帧内调整视口尚无精确证据，**USER ACTION REQUIRED**；C 为 IMPLEMENTED／
AUTOMATED GATES PASS／PARTIAL PIE，不进入 D1／D2，不封板。B 验收保持关闭。

## G9-C 共享历史语义首批 — 2026-10-08

基线 `2c29025`，纯 card reducer、一次发生关联及候选状态预检实施，Blocking
时序不变。规定生成／Editor 构建通过，首轮 135.40 秒；重复身份夹具自引用
断言及旧缺失 Widget／Session 用例修复后构建 6.24 秒，失败／未完成及 G6
补跑 9 项为 8 成功、1 预期夹具警告。连同保留的初轮 51 个通过项，共 60 个
不同测试有有效证据，不宣称最终版本一次 60/60。报告、失败和准确范围见
[G9-C 执行](SelectionPresentationG9CExecution.md)。首批无新增视觉 gate，未跑
PIE；job／host 及完整 C 视觉门槛仍在后续批次。

## G9-B Native 默认启用 — 2026-10-07

全部人工门槛用户确认通过后，在收口提交 `a6b4877` 上独立将 Native
启动默认改为 true。规定生成通过（7.31 秒），Development Editor 构建通过
（162.50 秒），一次聚焦 45/45 成功、零警告／失败／未运行，覆盖 G9B、
G8B、FastInput、HandInteraction。生产地图的 C++ 默认、Blueprint 默认及
HUD 实例均读回 true，初始 VM 为 Idle／解锁／无反馈。未临时改开关，PIE
停止并关闭编辑器，无资产保存。完整报告和读回见 [G9-B 收口](G9BClosure.md)。
G9-B 完成并默认启用；C–F 未实施，G9 整体未封板。

## G9-B 全部人工门槛关闭 — 2026-10-07

用户在 `d2db956` 后明确确认“验收都已完成了”，覆盖此前剩余的队列后
结束、防重复结束和强制选择清空旧队列／旧结束意图时间线。结合已确认
的拖放 A–E，G9-B 人工门槛全部记为 USER_REPORTED_PASS。配置、数值和
自动化仍分别沿用实际证据；本次文档批次没有运行 UE 或新测试。
默认启用单独实施、验证和提交，见 [G9-B 收口](G9BClosure.md)。

## Native 持牌拖动与区域释放 — 2026-10-07

人工验收更新：用户在实现提交 `e62cdbd` 交付后确认“人工验收通过”，本批
中文 A–E 拖放清单记录为 USER_REPORTED_PASS，包括原待验的播放期间拖放、
按住取消和视口变化。未提供新运行配置／截图／录像，不杜撰；代理没有
重新运行构建、自动化或 PIE。复用下列既有通过证据，范围不扩大为 G9
队尾、防重复结束或含旧结束意图的强制选择清空时间线。

基线 `7c73884`，HUD 精确拖动释放调用正常确认／G9 队列，单体攻击不拖动。
最终规定生成／Editor 构建通过（6.42 秒），一次聚焦 55 项为 54 成功、1 预期
R8 警告、0 失败／未运行。新 5 项 CardDrag 测试覆盖区域、一次请求、失效
隔离、Blocking 队列、发布重入及强制选择清理。准确范围、报告和中文视觉
清单见 [区域释放证据](NativeCardDragRelease.md)，不宣称自动化证明鼠标捕获。

真实鼠标复测暴露按钮独占捕获、重复捕获自清理和首帧空白命中缺口。最终
由正式指针卡牌转发原生按下回执、HUD 立即捕获，移动不重捕获；绑定／
退役走正式结构入口。最终报告为 NativeDragReleaseGuard，既往失败不作为
通过证据，所有修正、构建及结果分别记录在专用文档。

最终生产 Native PIE 窄场景通过：战吼区外释放自动出牌，正常强制选择；
燃烧区内保持／右键归位、区外自动出牌；单体打击只瞄准，正常点击敌人才
出牌。实例 G9=true，最终 Idle／解锁／无反馈。完整播放期间拖放和视口变化
在提交时仍 USER ACTION REQUIRED，现已获用户人工确认通过；代理当时停止
PIE 并关闭编辑器，无资产保存。G9 整体未封板。

## Native 点击与长按选牌 — 2026-10-06

基线 `9c78655`，只有 UButton 按下边界的选牌订阅及其清理发生变化。
规定工程生成／Development Editor 构建通过，17.97 秒；一次聚焦 50 项为
49 成功、1 预期 R8 警告、0 失败／未运行。新增按下／释放身份边界、唯一
绑定及销毁重建测试通过，实际范围与中文人工清单见
[点击／长按选牌](NativeCardPressSelection.md)。不以合成事件证明持续长按
视觉，不改变原 G9 阶段待办、默认开关或封板状态。

实际 Native 打击短按与按住移动／松开保持同一选牌行为，燃烧松开保持
持牌、右键归位、新点击确认出牌的窄场景通过。松开未扣费，确认后能量
5→4、力量=2、手牌 5→4，VM 恢复 Idle／解锁且反馈为空。工具拖动未测量
一秒以上静止长按，完整长按时长及忙碌／强制选择仍为 USER ACTION REQUIRED。
配置、读回和限制见专用文档；PIE 停止、编辑器关闭，用户资产排除提交。

## 第二回合连续出牌修复 — 2026-10-06

基线 `6b0ab9c`。新回归先在旧实现上单独运行 1 项，按预期失败，复现第二
回合 A 播放时 B／C 及新的结束意图被旧凭据拒绝。修正旧凭据在精确新回合
Ready 边界单向退役后，规定工程生成和 UE 5.8 Editor 构建通过（54.56 秒）；
一次聚焦 54 项为 53 成功、1 预期 R8 警告、0 失败／未运行。包括有历史和
无历史模式的第二、第三回合连续出牌与结束回合防重。确切范围、日志、
失败证据及中文验收见 [第二回合修复](G9NextTurnInputFenceFix.md)。

生产 Native 浮动窗口 PIE（实例 G9=true）实际第二回合连续多次出牌，第三
回合继续确认两张攻击，均恢复 Idle／解锁且反馈为空。仅普通连续出牌窄
场景通过，播放中确认 B／C 的完整队列及队尾录像仍为 USER ACTION REQUIRED。
精确数值与限制在上述专用文档。PIE 停止、观察器移除、编辑器关闭；保留
用户资产并排除提交，默认仍关闭，不封板。

## 攻击瞄准与结束回合队尾澄清 — 2026-10-06

最新用户要求取代 `925aff2` 的取消队列行为：保留结束回合之前已确认的牌，
正常执行后结束一次；之后不追加出牌。普通攻击瞄准也抑制其他牌突出，
保留基础命中切换和原槽位。旧取消规则的测试不作为新队尾行为证据。
本轮实际构建、受影响自动化与中文验收见
[最新输入修订](NativeInputHoverAndEndTurnRevision.md)。

本批规定工程生成／UE 5.8 Editor 构建通过，最终构建 5.85 秒。聚焦 53 项
为 52 成功、1 预期 R8 警告、0 失败／未运行；最终命中切换调整后，受影响
8 项重跑 8/8 通过。53 个不同测试均有有效通过证据，没有最终版本一次
53/53 运行的声明。实际 Native PIE 的打击瞄准抑制邻牌突出、右键取消后
恢复悬停通过，实例 G9=true；队列后结束及强制选择清空完整视觉轨迹仍为
USER ACTION REQUIRED。确切日志、报告和最新中文 A／B／C／D 清单见上述
专用文档。默认仍关闭，PIE 停止、编辑器打开，用户资产未纳入提交。

## 上一批用户人工反馈与历史输入规则（925aff2）— 2026-10-06

用户反馈 Native 原清单 1／3／4／6／7 没有问题，2／5 原标准通过，记为
**USER_REPORTED_PASS**。未提供的实际提交、配置、视口及录像不补写。
新增要求为持牌抑制其他悬停、结束回合取消未执行队列，以及阻止重复点击
连续结束回合。旧 EndTurn 保留 FIFO 的验收不证明新增取消规则。
本轮实现、实际执行证据与中文新增清单见
[持牌悬停与结束回合修订](NativeInputHoverAndEndTurnRevision.md)。

本轮规定工程生成和 Editor 构建通过；聚焦 77 项初次 75 成功、1 预期
警告、1 失败。旧 Hand→Draw 夹具补齐起点 Slate 准备后，仅该项重跑 1/1
通过，77 个不同测试均有有效通过证据。Native 生产按钮快速连续三次点击
只推进一次回合，演出后停在新回合；其余新增交互时间线仍为 USER ACTION
REQUIRED。确切范围、报告和本轮 PIE 配置在上述专用文档，不宣称封板。

## Native ordinary-card source / pointer extension — 2026-10-06

Implementation base `de75414`, same G9 branch. Prescribed UE 5.8 project generation
and Development Editor build PASS (`G9PointerProjectFiles.log`, final
`G9PointerFinalBuild.log`, 6.93 s). Actual source, pointer transform isolation,
first pose, failed prepare, exact-token cleanup, queued origin and Self/None
single Request behavior are automated. 69 distinct cases have valid passing
evidence across initial and affected repair runs, including G8-B/FastInput/R8
and affected Selection contracts; no single 69/69 run claim.

Final affected receipts: R8 5 success / one expected warning / zero fail;
Self/None Request 1/1; source/decline 1/1. Complete scopes, earlier failures and
report/log paths: [pointer/source evidence](NativePointerCardPresentation.md).
Actual Native MCP PIE/draft readback was performed, but additional inputs and
PIE stopping prevented controlled motion proof. Full Hand-origin, pointer cancel /
left play, FIFO source/resize and mandatory-isolation recordings are **USER
ACTION REQUIRED**. G9 default off remains unchanged; preserved user asset is
excluded. No C–F acceptance or G9 seal.

## G9-B revision — focused production Native PIE, 2026-10-06

Committed HEAD `72a564a`, Native Selection HUD, D3D12, Ruined Citadel map, preserved
user asset/live G9=true. Actual interaction/captures pass confirmed automatic
FIFO, queued EndTurn tail, simultaneous five-card discard and draw-two across
shuffle before Abacus reward. Mandatory EndTurn isolation passes, but the full
queued-card/old-EndTurn clearing time line is USER ACTION REQUIRED. The C++
default remains false, no activation/seal claim. Exact configuration, artifacts,
tool-attempt limits and minimal remaining actions:
[Native PIE receipt](G9BRevisionNativePIE.md).

## G9-B revision — simultaneous turn-end discard, 2026-10-06

`b105fb1` plus the Group batch: prescribed generation and Development Editor
build PASS. Initial 94-case run stopped after 83 completed cases with four
failures and a test-fixture GC crash. Runtime/fixture repairs passed affected
43-case coverage except the remaining old G2 fixture; its final targeted rerun
passed 7/7. All 94 distinct selected cases have valid passing evidence across
runs; no uninterrupted 94/94 claim. Includes real Hand-source Native groups,
serial reducer, pure preflight, GC, viewport, cleanup and stale-token checks.
Full scopes/logs/repairs: [revision evidence](G9BRevisionExecution.md).
Production amended-B visual gates remain USER ACTION REQUIRED; default off,
no Native activation or G9 seal.

## G9-B revision — confirmed play FIFO, 2026-10-05

`6071c56` plus the FIFO batch: prescribed generation and Development Editor
build PASS. Initial focused 60 cases included one failure; final affected
G9 + G8B + FastInput rerun: 30 Success / zero Fail or NotRun. Unaffected initial
passes remain valid, yielding 61 distinct passing cases across runs. Full
scope, corrections, paths and limits: [revision evidence](G9BRevisionExecution.md).
Production FIFO/EndTurn/mandatory PIE remains USER ACTION REQUIRED; default
activation is off and no seal is claimed.

## G9-B revision — relic tails, 2026-10-05

`fc0de47` plus relic scheduling changes: prescribed project generation and UE 5.8
Development Editor build PASS. Focused Phase6A + Phase6C + Phase7 Automation:
54 cases, 28 Success / 26 SuccessWithWarnings / zero Fail or NotRun. This proves
card draws/destination before deferred actual rewards, mixed Status/Relic
scheduling, atomic insertion and existing relic contracts. Manual relic timing
in production PIE remains USER ACTION REQUIRED. Exact configuration, paths and
limitations: [revision evidence](G9BRevisionExecution.md).

## Native Hand Slate layout — 2026-10-05

Source: `4237526` plus this dedicated Hand Slot/Slate layout and cancellation
retirement batch, on `codex/g9-buffered-input-detached-cards`. Prescribed bundled
project generation and UE 5.8 Development Editor build PASS. Final affected
run: 52 success / one expected R8 warning / two failed / zero notRun, 55 cases
(`Saved/AutomationReports/HandSlateRetirement/index.json`). Both failures were
old R5 fixtures with mismatched Record/Token sequences; after correcting the
immutable fixture Records, only those two cases were rerun, 2/2 PASS
(`Saved/AutomationReports/HandSlateR5Recovery/index.json`). Thus all 55 covered
cases have valid passing evidence across those executions, not one uninterrupted
55/55 run. The earlier unaffected HandInteraction/frozen-face evidence is reused;
historical overlapping totals are not added together.

MCP PIE used production `L_Battle_RuinedCitadel`, Native, D3D12, G9 false and
150x210 cards. Play/draw during viewport resize, Selection select/deselect/confirm,
post-draw hover and Resolving stop/restart were observed with coherent full-size
Hand cards. The additional same-HUD FastInput/Skip check exposed retained
PlayArea visuals after animation completion but before callback forwarding.
Tracked-unit retirement now owns that cleanup. Repaired receipt-window Skip,
active-draw Skip and new-card hover/selection passed actual MCP PIE. This
refactor-specific visual gate is PASS. G9-B's original enabled-input visual
gates remain USER ACTION REQUIRED; G9 stays OPT-IN / PARTIAL PIE / NOT SEALED.
Exact scopes, logs, images and remaining actions:
[refactor evidence](NativeHandStructureRefactor.md).

## Native Hand structure ownership — 2026-10-05

Source: `5f7f4fc` plus the structural refactor commit. Project generation and UE
5.8 Development Editor build PASS. Initial run aborted in the obsolete R8 draw
fixture after 16 completed cases; corrected exact-Battle/production-entry fixture
passed the affected/unfinished 38-case recovery (37 success, one expected R8
warning, zero failed/notRun). Union with unchanged initial cases: 50 distinct
passes. Exact scope/logs: [refactor evidence](NativeHandStructureRefactor.md).
No new PIE claim in this batch; focused layout acceptance follows separately.
G9-B remains default off / PARTIAL PIE / NOT SEALED.

## Production Native Hand layout repair — 2026-10-05

Status: **REPAIRED / BUILD PASS / AFFECTED AUTOMATION PASS / FOCUSED PIE PASS**. G9-B overall remains opt-in / partially visually validated / not sealed.

HEAD `cafe7bf6c0d484433cf7737b9b299fb3cb69271b` plus the uncommitted G9-B worktree. The production Reconciled/Selection HUD now uses shared incremental fan reconciliation, preserving surviving Canvas slots and Slate trees and applying membership layout during Blocking playback. The extended production-asset Hand test first failed against the missed subclass override, then passed after its repair.

- Bundled UE 5.8 project generation and Development Editor Win64 build: **PASS**, exit 0; final repair build 15 actions.
- Final affected run: **38 succeeded / 1 succeededWithWarnings / 0 failed / 0 notRun**, 39 distinct tests (`Saved/AutomationReports/G9BHandRepairFinal/index.json`). The warning is an expected R8 invalid-identity rejection. The scope includes G9-B, HandInteraction, R8, G6, frozen CardPlayed rich handoff, Native FastInput, G4, G5 and G0. This total is separate from the earlier G9-B run.
- UE MCP on production `L_Battle_RuinedCitadel`, Native HUD, default D3D12/SM6, G9 startup disabled: played Twin Strike and observed four remaining cards in the bottom fan during Resolving and after Idle; surviving Uppercut hover also displays normally. This is focused acceptance of the reported Hand defect, not full enabled-G9 timing acceptance.
- `git diff --check`: **PASS**; no Content/Config changes. Detailed failure/repair evidence, logs, configuration and images: [G9-B execution — Hand repair](SelectionPresentationG9BExecution.md#production-hand-regression-repair--2026-10-05).

## Selection Presentation G9-B opt-in input activation — 2026-10-05

Status: **IMPLEMENTED / AUTOMATED GATES PASS / PARTIAL PIE / USER ACTION REQUIRED / OPT-IN; G9 NOT SEALED**.

Actual HEAD: `cafe7bf6c0d484433cf7737b9b299fb3cb69271b` plus the uncommitted G9-B worktree on `codex/g9-buffered-input-detached-cards`. Exact scope, repair details, MCP configuration, evidence paths and remaining manual gates: [G9-B execution](SelectionPresentationG9BExecution.md).

- Bundled UE 5.8 project-file generation and Development Editor builds: **PASS**. The final production amendments were built; the later G6 fixture repair also compiled successfully.
- Initial focused Automation: **35 succeeded / 1 succeededWithWarnings / 1 failed / 0 notRun**, 37 tests (`Saved/AutomationReports/G9B/index.json`). All seven new G9-B tests passed. The R8 invalid-identity negative test has four expected rejection warnings. The only failed test was a G6 interleaved-Damage fixture missing current required numeric fields.
- After fixing that fixture, the invalidated G6 test alone passed: **1 succeeded / 0 warnings / 0 failed / 0 notRun** (`Saved/AutomationReports/G9B_G6Repair/index.json`). Other passing evidence remains valid. All **37 distinct tests** have passing evidence across these runs; the initial run itself was not green.
- `git diff --check`: **PASS**. No persisted Content/Config changes, new Legacy dependency, plugin, engine association or build-setting change.
- MCP Native PIE supplied partial observations of hover/buffer replay, CardPlayed EndTurn, ChoosingTarget replacement, mandatory rejection and startup-disabled fallback. D3D12 crashed in the Slate screenshot/rendering path; subsequent observations used temporary D3D11. This is **not full G9-B visual acceptance**. No packaged/Shipping acceptance is claimed.

**USER ACTION REQUIRED:** the remaining continuous-timeline, Damage/Draw/Shuffle EndTurn, busy/DirectBaseline, ReadyToConfirm, runtime-disable and player-turn ABA visual gates are listed in the execution document with the exact map, configuration and expected observations. The B -> C dependency remains closed; the Native startup option remains false, C/D1/D2/E/F have not started, and G9 must not be sealed.

## Selection Presentation G9-A authority foundation — 2026-10-05

Status: **G9-A COMPLETE / VALIDATED / SHADOW ONLY; G9 NOT SEALED**.

Scope, source boundaries and final gate evidence: [G9-A execution](SelectionPresentationG9AExecution.md).
Implementation base HEAD: `15920e7f670308004fcaf497a6e1f2b615dc6dea`; G9-A implementation and validation documentation are delivered together on `codex/g9-a-authority-foundation`.

AUTOMATED GATES:

- Bundled UE 5.8 project-file generation and Development Editor Win64 build against the current worktree: **PASS**, exit 0 (`Saved/Logs/G9AFinalProjectFiles.log`, `Saved/Logs/G9AFinalBuild.log`).
- One focused unattended `UnrealEditor-Cmd` / `-nullrhi` run: **G9-A 6/6 PASS; G8-B 9/9 PASS; Native FastInput 2/2 PASS**. These are disjoint prefixes in the same run. `Saved/AutomationReports/G9A/index.json` records 17 succeeded, 0 succeededWithWarnings, 0 failed and 0 notRun; process exit 0. Log: `Saved/Logs/G9AAutomation.log`.
- `git diff --check` and a call-site scan proving no production G9 input activation: **PASS**.

MANUAL PIE GATES: **none for G9-A**. Shadow evaluation never sends requests, selects a card, cancels production transient state or skips playback. G9-B still requires its own visual gate.

The engine startup log reported eight package-summary errors for existing targeting/interior material assets before the test session. Inspection confirmed Git LFS pointer text for the targeting arrow and flashlight material in this worktree. This passing C++ evidence does not establish asset-load, Blueprint, PIE, packaged-game or Shipping acceptance. Required LFS assets must be materialized before later visual validation.

This document records trusted historical validation evidence and the rules for making new validation claims.

## Shipping packaging fix and Native HUD alignment — 2026-09-10

`InteriorDayNightController.cpp` now uses the runtime-safe directional light component
API instead of the editor-only `ADirectionalLight::GetComponent()` accessor. Through
Unreal MCP, the Native `WBP_BattleHUD_Native` layout was also corrected so the enemy
presentation and character image share the player's vertical baseline; moving
`EnemyPanel` with them keeps the enemy HP and status containers parallel to the player.
The existing left/right placement and enemy presentation sizes were preserved.

- Bundled UE 5.8 project-file generation: **PASS**.
- Win64 Shipping target build: **PASS**; `SlayTheSpireDemo-Win64-Shipping.exe` linked.
- Focused `SlayTheSpireDemo.Interior.DayNight` Automation: **1/1 PASS**, 0 warnings,
  failures or notRun (`Saved/AutomationReports/InteriorDayNightPackagingFix/index.json`).
- MCP UMG compile/save: **PASS**; `WBP_BattleHUD_Native` compiled and saved.
- MCP PIE visual check: **PASS**; player and enemy HP bars were visibly on the same
  horizontal line after the layout change.
- Full Win64 Shipping `BuildCookRun` with Cook/Stage/Pak/Archive: **PASS**, exit 0;
  archived at `Saved/Packaged/InteriorDayNightFix_WithHUDAlignment`.
- The earlier standalone Development Editor build attempt was blocked before compile
  by active Live Coding; the subsequent UAT combined Editor/Shipping build completed
  successfully. No manual packaged-game acceptance gate is claimed.

## Ruined Citadel Battle Background — 2026-09-10

New `L_Battle_RuinedCitadel`, imported image, presentation-only background actor/widget
and both default map settings were created/configured through Unreal MCP.
Widget/actor compilation, save/load, Native Presenter references, settings readback
and focused floating PIE background/End Turn checks: **PASS**. The next turn displayed
74/80 HP and 5/5 energy. Runtime/cleanup log queries found no Blueprint runtime error,
Accessed None or ResolutionFault. Scope and evidence paths are recorded in
[Ruined Citadel battle level](RuinedCitadelBattleLevel.md). No C++ build, Automation
or packaged-game claim; unrelated pending visual gates remain unchanged. A follow-up
MCP cleanup removed template lights/fog/floor/PlayerStart and disabled map AI and
precomputed lighting; the post-cleanup PIE log reached battle-ready state, while the
MCP transport disconnected before a second screenshot.

## Awakened One Monster Animation — 2026-09-10

The Native combatant Presentation widget now uses the saved Awakened One `Idle_2`, `Hit` and
`Attack_1` texture sequences. The first static-looking result was traced to unsaved imported
textures and the near-static `Idle_1` source; the active profile now points at the visible
`Idle_2` sequence. Enemy attack presentation is mapped from committed Attack damage aimed at
the player. Scope and the exact manual gate are documented in
[Awakened One monster animation](AwakenedOneCharacterAnimation.md).

- Bundled UE 5.8 project-file generation: **PASS** (`Saved/Logs/AwakenedOneMonsterAnimationFinalProjectFiles.log`).
- Development Editor Win64 build: **PASS** (`Saved/Logs/AwakenedOneMonsterAnimationFinalBuild.log`).
- MCP `WBP_CombatantPresentation` compile/save: **PASS**.
- Imported runtime assets: **48 Idle_2 + 8 Hit + 24 Attack_1** textures under
  `Content/SlayTheSpireDemo/UI/Textures/AwakenedOne`, with the static fallback retained.
- Focused floating PIE on `/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel`: **PASS for visible
  Idle_2 playback**; captures separated by 1.2 seconds showed different tail poses and eye state.

**USER ACTION REQUIRED:** manually end the turn in `L_Battle_RuinedCitadel` to observe the
enemy `Attack_1` pose during player damage, then play an Attack card to observe the enemy `Hit`
pose. No final attack/hit visual PASS is claimed until that interaction is observed.

## Enemy Presentation and Intent Cluster Layout — 2026-09-11

Through Unreal MCP, the Native HUD now keeps `Combatant_EnemyPresentation` and
`EnemyIntentPanel` under one `EnemyCombatantCluster` Overlay. The intent is centered relative to
the enemy presentation, and the enemy instance is scaled to `1.18` around its bottom center;
the shared combatant template and player instance remain at scale `1.0`.

- MCP `WBP_BattleHUD_Native` and `WBP_CombatantPresentation` compile/save: **PASS**.
- Focused floating PIE on `/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel`: **PASS**; the
  enemy is visibly larger, the player keeps its previous size, and the intent icon/damage value
  sits immediately above the enemy.
- Removed the unused Native-HUD `Img_PlayerCharacter` and `Img_EnemyCharacter` brushes through
  MCP; Designer and PIE now contain one character presentation per combatant with no overlap.
- No Gameplay, ViewModel or record-schema changes were made.

## Ironclad Character Animation — 2026-09-10

The Native combatant Presentation widget now plays the imported Ironclad profile from
`UI/images/characters/ironclad`: 120-frame looping Idle, 8-frame one-shot Hit, a reversible
Attack-card-only lunge, Victory pulse and corpse-based Defeat. The lunge keeps the authored Idle
frame cadence and resumes that source timeline when it ends, avoiding the previous attack pose
skip/reset. Record mapping, source limitations, Blueprint tuning parameters and the manual
acceptance checklist are documented in
[Ironclad character animation](IroncladCharacterAnimation.md).

- Bundled UE 5.8 project-file generation: **PASS** (`Saved/Logs/IroncladCharacterAnimationProjectFiles.log`).
- Development Editor Win64 build: **PASS** (`Saved/Logs/IroncladCharacterAnimationBuild.log`).
- Attack cadence correction project generation/build: **PASS** (`Saved/Logs/IroncladAttackCadenceFixProjectFiles.log`,
  `Saved/Logs/IroncladAttackCadenceFixBuild.log`). The build compiled
  `BattleHUDCombatantPresentationWidgetBase.cpp` successfully after the frame-timing fix.
- `CompileAllBlueprints`: **0 errors**, `WBP_CombatantPresentation` successful; the commandlet
  reported only the project's existing unrelated warnings (`Saved/Logs/IroncladCharacterAnimationBlueprints.log`).
- Imported runtime assets: **120 Idle + 8 Hit + 1 corpse** textures under
  `Content/SlayTheSpireDemo/UI/Textures/Ironclad`.

**USER ACTION REQUIRED:** run the Native `L_BattleTest_Native` PIE visual checklist in the
dedicated document. Headless build/import evidence does not prove Slate frame timing, the
Blueprint image binding or final visual alignment.

## Fan Hand / Attack Targeting — 2026-09-10

Implementation and complete evidence: [Hand interaction](HandFanTargetingInteraction.md).
Final standard UE 5.8 project generation/build PASS; final affected Automation
union **11/11 PASS**, no warnings/failures/notRun, process exit 0, report
`Saved/AutomationReports/HandInteractionVerified/index.json`. That document records
the exact scopes, retained G0/G6/R8/Preview evidence, intermediate aborted runs and
the stale R8 negative-case correction without adding overlapping totals.
Production Native asset installation, private arrow tint/input suppression and
Selection continuity using the fan host are covered. **USER ACTION REQUIRED:**
Native `L_BattleTest` visual/hover/targeting checklist. No PIE PASS is claimed.

The Native HUD preview boundary and the Presenter-level PlayerController input
component now support mouse-right cancellation across the local game viewport.
Standard project-file generation and the Development Editor Win64 build passed
after this follow-up (`Saved/Logs/RightClickGlobalFinalProjectFiles.log`,
`Saved/Logs/RightClickGlobalFinalBuild.log`). The focused regression
`SlayTheSpireDemo.CardSelection.Presentation.Input.RightMouseButtonCancel` passed
**1/1**, with 0 warnings, failures or notRun, process exit 0
(`Saved/AutomationReports/RightMouseButtonCancel/index.json`). It covers ordinary
Attack target selection and confirms that a mandatory Gameplay selection remains
pending when its cancel policy is `Forbidden`. The headless test calls the shared
cancel route directly, while the Presenter infrastructure regression confirms that
the global component is pushed onto the local PlayerController. A real mouse click
still belongs to the Native `L_BattleTest` PIE gate above.
The affected `CardSelection.Presentation.G5` + `.Input` regression union also passed
**8/8**, with 0 warnings/failures/notRun (`Saved/AutomationReports/RightClickCancelSelectionRegression/index.json`).

The incoming-card fan-layout follow-up also passed the standard project-file generation
and Development Editor build (`Saved/Logs/HandFanPredictionProjectFiles.log`,
`Saved/Logs/HandFanPredictionBuild.log`). The focused Native hand, asset/arrow policy and
`DrawToHandSequentialPresentation` regression set passed **4/4** with no warnings,
failures or notRun (`Saved/AutomationReports/HandFanPrediction/index.json`). The new
layout parameters are exposed on `WBP_BattleHUD_Native` under `Battle HUD|Hand Layout`;
actual Blueprint defaults and the no-vertical-frame draw motion still require the Native
`L_BattleTest` PIE check above.

## Selection Presentation G4+G5 migration — 2026-09-09

Historical implementation base HEAD `963adbd27cc161a09ea1ff68c7e479719b8331cb`.
User authorized G5 after the isolated G4 visual failure below. Scope and manual checklist:
`docs/SelectionPresentationG5Execution.md`. No assets or Gameplay rules changed.
The coherent G4+G5 implementation subsequently landed in:

```text
c7f1a799708dbce12712f4c418b004ac627d9b03
g4+g5完成
```

- Standard bundled UE 5.8 project generation + Development Editor build PASS
  after user closed Editor. Final evidence: `Saved/Logs/G5RecoveryProjectFiles.log`
  and `Saved/Logs/G5RecoveryBuild.log`, process exit 0.
- Initial Automation **39/39 PASS** (33 clean, 6 existing fixture warnings), no
  failures/notRun, process exit 0: `Saved/AutomationReports/G5Initial/index.json`.
  Exact union: `SlayTheSpireDemo.CardSelection.Presentation`,
  `SlayTheSpireDemo.SelectionPresentation.G0`, `.G1`, `.G3`,
  `SlayTheSpireDemo.CardExpansion.Wave1CC0.Selection`, and
  `SlayTheSpireDemo.CardExpansion.Wave1CC1.DrawPileTop`.
- Expanded run `Saved/Logs/G5FinalAutomation.log` aborted on a missing pure-virtual
  preview implementation in the new no-destination test Effect. No complete
  report exists. Before abort, exact G4.SelectionAreaExactVisualTransfer,
  G4.SelectionAreaPrepareRollback and G5.ConfirmRejectionAndDirectOutcome passed
  under the CardSelection.Presentation prefix. The fixture interfaces were fixed.
- Completion run **9 passed / 1 failed**, no warnings/notRun, process exit 0:
  `Saved/AutomationReports/G5Completion/index.json`. The JSON failure, despite
  successful process exit, exposed missing-correlation recovery being overwritten
  by a later resolving-state notification; runtime now preserves unavailable
  state through same-battle read/snapshot updates. Scope: four G5 tests other
  than ConfirmRejectionAndDirectOutcome, CardSelection.Presentation.HandTo*,
  CardSelection.Presentation.Input*, and SelectionPresentation.G0.FormalSlotOwnership.
- Final affected rerun **6/6 PASS**, no warnings/failures/notRun, process exit 0:
  `Saved/AutomationReports/G5Recovery/index.json`,
  `Saved/Logs/G5RecoveryAutomation.log`. Exact union:
  `SlayTheSpireDemo.CardSelection.Presentation.G5` (five tests) plus
  `SlayTheSpireDemo.SelectionPresentation.G0.FormalSlotOwnership`.

Coverage includes GC during ownership publication, selection/deselection,
observer coherence, same-object retention and stable waiting transforms across
three Draw/Exhaust children, decline/cancel, rejection/retry, battle/HUD replacement,
synchronous snapshots/receipts during submit, terminal display replacement,
recorded/direct zero-destination completion and missing-metadata UI-only recovery.
Passing unaffected evidence is retained; overlapping run counts are not added.
Headless synthetic geometry does not validate real Slate frames or Blueprint layout.

**MANUAL PIE GATE: PASS / USER CONFIRMED 2026-09-09.** The user exercised the
production Native `L_BattleTest` G4+G5 path and confirmed:

```text
[x] select / deselect / reselect behaves correctly
[x] multiple selected Exhaust candidates remain at their own displayed positions while waiting
[x] sequential consumption starts from each exact visible SelectionArea card
[x] Warcry transfers the exact visible selected card toward DrawPile
[x] no flashback
[x] no duplicate
[x] no ghost
[x] no clipping
[x] no stuck input
```

This closes the coherent G4+G5 production gate. G4+G5 are **COMPLETE / VALIDATED /
SEALED**. The earlier isolated G4 compatibility failure remains historical evidence
and is not retroactively declared passed. **G6 simultaneous N-child Group playback
is not implemented and is the next active Selection Presentation stage.**

## Sequential selection Exhaust drift repair — 2026-09-09

Base HEAD `963adbd27cc161a09ea1ff68c7e479719b8331cb`, uncommitted repair on top
of the compilation fix below. Scope/root cause and manual acceptance are in
`docs/SelectionPresentationG4Execution.md`, sequential Exhaust follow-up.
First attempt was blocked by Live Coding. After user closure, standard project
generation and build PASS (target already up-to-date), logs
`Saved/Logs/SelectionDriftProjectFiles.log`, `Saved/Logs/SelectionDriftBuild.log`.
First routing-only repair: **8/8 PASS**, one existing fixture warning, exit 0;
`Saved/AutomationReports/SelectionDrift/index.json`. User still reported drift;
this run did not cover waiting-card layout compensation.

After adding waiting Hand position compensation: standard UE 5.8 project
generation and Development Editor Win64 build PASS (exit 0); logs
`Saved/Logs/SelectionWaitingDriftProjectFiles.log` and
`Saved/Logs/SelectionWaitingDriftBuild.log`.
Unattended `-nullrhi` focused `SlayTheSpireDemo.CardSelection.Presentation`:
**9/9 PASS** (8 clean, 1 with the existing ProductionConfirmRouting partial-fixture
SelectionAreaHost warning), 0 failed, 0 notRun, process exit 0.
Evidence: `Saved/AutomationReports/SelectionWaitingDrift/index.json` and
`Saved/Logs/SelectionWaitingDriftAutomation.log`. `git diff --check` PASS.

**HISTORICAL G4-ONLY MANUAL PIE GATE: FAIL.** The second selected card still
briefly jumped to the first card's position before returning to its own. The nine
automated passes remain coordinate/protocol evidence only; the waiting-position
compatibility experiment did not establish visual continuity. This failure is
preserved because it explains why the coherent G4+G5 migration was authorized.

The later G5 production SelectionArea ownership path superseded this failed
compatibility route and passed its combined manual gate above. Therefore older
phrasing such as “G5 unstarted pending G4 acceptance” is historical only and MUST
NOT be interpreted as current project status. Same-tick safe-group fades remain G6.

## Card transition compilation fix — 2026-09-09

Base HEAD `963adbd27cc161a09ea1ff68c7e479719b8331cb`, uncommitted fix.
Added the explicit HorizontalBox include to `BattleHUDCardTransitionWidget.cpp`
and renamed two local Overlay slots to avoid hiding `UWidget::Slot`, resolving
C2664 and C4458 without changing playback behavior.

Standard bundled UE 5.8 project generation and Development Editor Win64 build
PASS (exit 0). Evidence: `Saved/Logs/CardTransitionCompileFixProjectFiles.log`
and `Saved/Logs/CardTransitionCompileFixBuild.log`.
Unattended UnrealEditor-Cmd with `-nullrhi` ran the focused
`SlayTheSpireDemo.CardSelection.Presentation` prefix: **7/7 PASS**, 0 failed,
0 notRun, exit 0 (6 clean passes, 1 pass with warning). ProductionConfirmRouting
reported the existing partial-fixture SelectionAreaHost creation warning;
both G4 visual-transfer/prepare-rollback tests passed without warnings.
Evidence: `Saved/AutomationReports/CardTransitionCompileFix/index.json` and
`Saved/Logs/CardTransitionCompileFixAutomation.log`. `git diff --check` PASS.
No Blueprint/assets or visual behavior changed; no manual PIE gate is required
for this compilation-only fix, and no new visual acceptance is claimed.

## G0 A/B/C review and draw adoption — 2026-09-09

Base HEAD `2a4687705f9a7b3d1cc240dcd4e7d08a0701abcb`, uncommitted review changes.
Scope and manual steps: `docs/SelectionPresentationG0Execution.md`. Fixed completed
draw Widgets remaining HitTestInvisible after RuntimeId-keyed formal adoption.
Preserved the pre-existing delegate-binding edit. No asset/map changes.

**AUTOMATED GATES:** standard bundled UE 5.8 project generation PASS. First build
attempt was blocked by active Live Coding; after the user closed the editor,
Development Editor Win64 build PASS (`Saved/Logs/G0ReviewBuild.log`). After a
test-assertion correction, project generation and build PASS again
(`Saved/Logs/G0ReviewProjectFiles.log`, `Saved/Logs/G0ReviewFinalBuild.log`).

UnrealEditor-Cmd ran unattended with `-nullrhi`,
`-TestExit="Automation Test Queue Empty"` and the following RunTests scope:

```text
SlayTheSpireDemo.SelectionPresentation.G0
+SlayTheSpireDemo.Phase6UIA2N.R8.Zone.DrawToHandSequentialPresentation
+SlayTheSpireDemo.CardSelection.Presentation
```

Initial report: 13 tests, 11 clean PASS, 1 PASS with warning, 1 FAIL, exit 0
(`Saved/AutomationReports/G0Review/index.json`, `Saved/Logs/G0ReviewAutomation.log`).
The G0 FormalSlotOwnership failure was an incorrect test expectation: UE defaults
UUserWidget to SelfHitTestInvisible, which permits child input. The corrected
assertion accepts it or Visible. After the test-only rebuild, reran only
`SlayTheSpireDemo.SelectionPresentation.G0.FormalSlotOwnership`: **1/1 PASS**, no
warnings, exit 0 (`Saved/AutomationReports/G0ReviewFormalSlot/index.json`,
`Saved/Logs/G0ReviewFormalSlot.log`). Other passing evidence remains valid.

The initial warning was ProductionConfirmRouting's intentionally partial test HUD
without a Canvas WidgetTree root: dormant SelectionAreaHost could not be created.
Its Confirm routing assertions passed; this fixture does not establish production
Host geometry/visual acceptance. G0's 8 tests now have passing evidence, including
DrawAdoption; R8 sequential draw and the four Selection Presentation tests passed.
`git diff --check` PASS.

**MANUAL PIE GATE: PASS / USER CONFIRMED 2026-09-09.** The user completed the
focused Native `/Game/SlayTheSpireDemo/Maps/L_BattleTest` draw/play and Warcry
candidate interaction required by the G0 execution record and confirmed:

```text
[x] newly drawn card remains clickable after Draw Presentation completes
[x] newly drawn affordable card can be played normally
[x] no duplicate Hand card / duplicate formal slot observed
[x] Warcry newly drawn card is available as a Selection candidate
[x] select / deselect / reselect / explicit Confirm flow works normally
[x] input is restored after the full Presentation / Selection flow completes
```

This closes the remaining G0 manual Gate. G0-A/B/C are **COMPLETE / VALIDATED /
SEALED**. This acceptance does not claim later G1+ PresentationGroup behavior or
production SelectionArea ownership migration.

## Selection Presentation production repair — 2026-09-08

Base HEAD `3abf80f0e2070ac798c164e8ab23522d4cad7dd9`. Production Native HUD reparented in UE to `BattleHUDSelectionWidget`, Blueprint compilation and targeted save succeeded. Existing card/map assets preserved. **AUTOMATED GATES:** bundled UE project generation and Editor builds PASS; final runtime build `Saved/Logs/SelectionPresentationFinalBuild.log`, subsequent test-only builds `SelectionPresentationTestBuild.log` and `SelectionBoundaryConfirmTestBuild.log`. Closed scope in `docs/CardSelectionPresentationConstraints.md` section 16 ran **12 tests: 11 PASS / 1 FAIL**, no warnings (`Saved/AutomationReports/SelectionPresentationRepair/index.json`). Production selection Confirm, transfer/skip cleanup, multi-select and generic Exhaust passed. The old Draw-before-selection test still assumed click-to-submit; updated to require a separate explicit Confirm, rebuilt only changed tests and reran that gate **1/1 PASS**, exit 0 (`Saved/AutomationReports/SelectionBoundaryConfirm/index.json`). Runtime unchanged after the first run; other passing gates not repeated.

**HISTORICAL MANUAL GATE NOTE:** this pre-redesign repair originally required one Native `L_BattleTest` Warcry sequence. It is no longer an active blocker: the later G0 and coherent G4+G5 production paths received explicit user PIE acceptance. Preserve this entry as historical evidence only; current Selection Presentation authority is the sealed G0-G5 execution chain.

## Selection Presentation in-place Exhaust follow-up — 2026-09-09

The confirmation handoff preserved a selected formal Hand card's render
translation and visibility. The existing generic Hand→Exhaust opacity fade used
that transform, so the card disappeared at its confirmed selection position
without a separate consume animation. Standard project generation and the final
Development Editor build passed (`Saved/Logs/InPlaceExhaustFadeFinalBuild.log`).
The focused `SlayTheSpireDemo.CardSelection.Presentation` prefix passed **4/4**,
including `HandToExhaust.FadesInPlace`, with no warnings
(`Saved/AutomationReports/CardSelectionPresentationInPlaceFinal/index.json`).

**HISTORICAL / SUPERSEDED VISUAL PATH:** this in-place formal-Hand compatibility
approach was later superseded by persistent SelectionArea ownership. The isolated
G4 compatibility path ultimately failed its multi-card visual gate; the coherent
G4+G5 replacement passed the final user PIE gate above. Do not use this entry as
current production ownership guidance.

## Interactive Draw / Selection Boundary Review — 2026-09-08

Subsequent unified-selection refactor (HEAD `6fce24e`, uncommitted runtime changes): standard project generation and Development Editor build PASS after user saved/closed Live Coding. New `SlayTheSpireDemo.CardSelection.Unified` tests: **12/12 PASS**. Full closed scope listed in `docs/CardSelectionRefactorConstraints.md` section 19: **43 tests, 42 passed (9 with expected rejection/degradation warnings), 1 failed**; evidence `Saved/AutomationReports/UnifiedSelection/index.json`. The one failure was C0 `MultiExhaustRecordOrder`'s historical single-envelope expectation. Updated that test to verify the intentional prefix/continuation split while retaining canonical exhaust/cleanup assertions, rebuilt successfully, and reran only that test: **1/1 PASS, 0 warnings**, exit code 0; evidence `Saved/AutomationReports/UnifiedSelectionRecordOrder/index.json`. Runtime code was unchanged after the first run; passing Gates were not repeated. Build logs: `Saved/Logs/UnifiedSelectionBuild.log`, `Saved/Logs/UnifiedSelectionFinalBuild.log`. The four focused ordering cases were originally a standalone manual gate for this refactor; later Selection Presentation execution supplied newer production visual evidence. This historical entry does not override the current G0-G5 seal.

Base HEAD `d9d12ec`. Fixed missing `Actions/BattleActionQueue.h` in the new interactive boundary test; C2027 and cascading C2661 resolved. **AUTOMATED GATES:** standard bundled UE 5.8 project generation and Development Editor Win64 build PASS; `SlayTheSpireDemo.CardExpansion.Wave1CC1.DrawPileTop` **7/7 PASS**, process/test exit code 0. Evidence: `Saved/Logs/SelectionBoundaryReview.log`. The original C1 review still required dedicated Warcry PIE before a standalone C1 seal. Later G4+G5 user PIE acceptance confirms the shared exact visible SelectionArea→DrawPile transfer and normal continued input, but no dedicated final C1 user-seal record exists. Therefore C1 is correctly described as **IMPLEMENTED / MERGED TO main VIA PR #18 / FINAL STANDALONE SEAL NOT RECORDED**, not “not started” and not fabricated as sealed. Runtime review findings are recorded in `docs/CardExpansionWave1CC1InteractiveSelectionBoundaryFix.md`.

## Automatic Card Descriptions — 2026-09-08

Follow-up Exhaust color change: card-final Exhaust RichDescription now uses the `Exhaust` style in `DT_BattleCardTextStyles`, sRGB `#EFC851` / RGB(239, 200, 81). UE tool save and readback confirmed linear RGBA approximately (0.863157, 0.577580, 0.082283, 1), with Default font/size preserved. Standard project generation and Development Editor build PASS; affected `SlayTheSpireDemo.Cards.AutomaticDescription.CompositionAndPreview` PASS (1 passed, 0 failed, 0 warnings). Report: `Saved/AutomationReports/ExhaustKeywordColor/index.json`. Plain descriptions remain markup-free. Visual PIE not performed; minimal user check is SeeingRed's final “消耗。” in Native `L_BattleTest`, expected gold with unchanged size.

User-requested refactor, detailed contract: `docs/AutomaticCardDescriptions.md`. Standard UE 5.8 project generation and Development Editor Win64 build PASS after user closed Live Coding and an explicit BattleManager include fixed independent GainEnergyCardEffect compilation. Final build log: `Saved/Logs/AutomaticCardDescriptionsBuild.log`.

Focused Automation: `Cards.AutomaticDescription`, `UIA3.RichCardTextBaseline`, `CardExpansion.Wave1CC0.Description`, `Phase6UIA3.DynamicText`, `UIA3.CardPlayedRichHandoff` (all prefixed `SlayTheSpireDemo.`): **18 passed, 0 failed, 0 warnings**. Evidence: `Saved/AutomationReports/AutomaticCardDescriptions/index.json`.

After UE-supported saving of five Chinese Status DisplayName assets, only the invalidated `SlayTheSpireDemo.Cards.AutomaticDescription.ExistingAssets` gate was rerun: **1 passed, 0 failed, 0 warnings**. This loaded eight existing production cards, base and upgraded, and confirmed generated Chinese text. Evidence: `Saved/AutomationReports/AutomaticCardDescriptionAssetsChinese/index.json`; save log: `Saved/Logs/LocalizeCardStatusNames.log`. No subsequent C++ changes.

**MANUAL PIE — USER ACTION REQUIRED:** one Native `L_BattleTest` card-face readability pass for multi-line text, Exhaust line and hover-preview coloring, as specified in the dedicated document. No PIE or packaged-game acceptance is claimed.

## Validation Rules

After C++ changes:

- verify includes and module dependencies;
- build `SlayTheSpireDemoEditor` when the build environment is available and the user has authorized it;
- run the smallest focused Automation suite relevant to the changed contract;
- run the aggregate regression gate when required and available;
- report failures instead of masking them;
- require user-side compile/Automation if the current environment cannot run UE.

Never infer Blueprint/UMG or PIE correctness from C++ Automation. Never claim build, PIE, packaged-game, Shipping exclusion or regression success unless that exact validation was run.

Exact suite totals are historical evidence, not permanent acceptance constants. Do not arithmetically combine owner suites run with different configured prefixes.

## Trusted Automation and Build Evidence

```text
Phase 5         13/13 PASS
Phase 6A        23/23 PASS
Phase 6B        12/12 PASS
Phase 6C         5/5 PASS
Phase 6UI-A0    20/20 PASS
Phase 6UI-A1    11/11 PASS
Phase 6UI-A3     8/8 PASS

Historical combined owner run 92/92 PASS

Phase 6UI-A2A    8/8 PASS
Phase 6UI-A2B    8/8 PASS
Phase 6UI-A2C    8/8 PASS
Phase 6UI-A2D1   3/3 PASS
Phase 6UI-A2D2   4/4 PASS
Phase 6UI-A2D3   4/4 PASS
Phase 6UI-A2D4   6/6 PASS
Phase 6UI-A2D5 focused 6/6 PASS
Phase6R expanded aggregate 100/100 PASS
Shipping exclusion PASS
Phase 6UI-A2N R3 review 4/4 PASS
Phase 6UI-A2N R4 focused PASS
Phase 6UI-A2N R5 focused 4/4 PASS
Phase 6UI-A2N R6 focused 5/5 PASS
Phase 6UI-A2N R7 focused 5/5 PASS
Phase 6UI-A2N R8 focused 6/6 PASS
Phase 6UI-A2N R9 focused 5/5 PASS
Phase 6UI-A2N R10 focused 5/5 PASS
Phase 6UI-A2N R11 candidate: A2D5 6/6, Native 35/35, WBP 3/3 PASS
Phase 6UI-A2N R12 cutover: A2D5 6/6, Phase6R 100/100, WBP 3/3, Shipping and PIE PASS
```

## Current UI-A2E Goal-Run Evidence — 2026-08-31

### StatusChanged visible Blueprint/PIE acceptance

On `main@8af9487`, the saved `WBP_BattleHUD` at SHA-256 `574FF058...` was exercised
in a capturable floating PIE session through the real Gameplay status and EndTurn
paths. `Strength#1` committed `2` as creation and `3` as a same-identity update while
remaining a single visible widget. Enemy `Weak#3` committed `2`, reduced to `1` on
the first real EndTurn using the same widget, then reduced `1 -> 0` on the second
EndTurn and disappeared without reappearing after completion. No duplicate or
A→B→A flashback was observed, later Records completed, and the controller returned
to the ready/Idle state. StatusChanged creation, update/reduction, and removal are
therefore fully validated on that saved asset.

### Batch 2 visible Blueprint/PIE acceptance — 2026-08-31

On the saved `WBP_BattleHUD` at SHA-256 `7BF7488D...`, a real one-cost card changed
Energy from `5/5` to `4/5` exactly once, with no duplicate same-cost
`EnergyChanged`. A real EndTurn produced four ordered Hand discard records and five
ordered Draw operations. The real shuffle producer then committed
`MovedCardCount=5`, Draw `0 -> 5`, Discard `5 -> 0` exactly once, after which Draw
continued to a final Draw count of `4`. The queue emptied, the controller returned
to `ReadStateReady / State=2`, and input remained usable.

After the one Batch 2 architecture review, five P1 Blueprint wiring findings were
fixed and the HUD was recompiled/saved: Energy text format, Energy Cancel restore,
CardZone card/ToZone validation, two DeckShuffled count comparisons, and PlayArea
transient-reference cleanup. The corrected graph passed the same focused real PIE
regression.

The batch-level `SlayTheSpireDemo.Phase6UIA2C` Automation run completed 8 tests with
5 succeeded, 3 succeededWithWarnings, 0 failed, and 0 notRun. The warnings were the
expected rollback/fail-soft cases. This was not a final-head A2D5, Phase6R, or
Shipping-exclusion run.

### Batch 3 terminal Blueprint/PIE acceptance — 2026-08-31

On saved `WBP_BattleHUD` SHA-256 `24BA3F8B...`, real gameplay produced Victory
(enemy `29/100 -> 0/100`) and Defeat (player `2/80 -> 0/80`); the formal terminal
surface showed `胜利` and `战斗失败` only after preceding committed Records.

Two isolated real `UEDPIE` scenarios then used existing authoritative testing
producers through a temporary Editor-only harness. The EndTurn structural failure
produced seven ordered Records with exactly one final ResolutionFault, entered the
faulted State/Outcome, and showed the formal Overlay with `战斗结算异常`. A forced
presentation freeze failure instead published no ResolutionFault Envelope, left
Gameplay in PlayerTurn with `Outcome=None`, and kept the terminal Overlay collapsed.
The harness constructed no Record/Payload, was removed afterward, and the standard
Editor build succeeded with no C++ diff.

The one Batch 3 architecture review found no P0/P1/P2 issue. The one focused
`SlayTheSpireDemo.Phase6UIA2C` run completed 8 tests with 5 succeeded,
3 succeededWithWarnings, 0 failed, and 0 notRun. It is not final-head evidence.

### Batch 4 Cancel/Reconcile and full PIE acceptance — 2026-08-31

On saved `WBP_BattleHUD` SHA-256 `990125C9...`, Cancel now clears the active timer,
restores the type-specific historical ViewModel surface, and enters one single-
direction local cleanup tail. The tail clears card/status transient references,
Damage/Block target flags, active type, and active token, and never calls normal
completion Notify. One independent architecture review initially blocked four P1
wiring errors; all were corrected, recompiled/saved/reloaded, and the directed final
review passed with no remaining P0/P1.

Real PIE Scenario A used Strike (`Energy 5/5 -> 4/5`, Enemy `100/100 -> 94/100`),
Scenario B used Uppercut and two real EndTurn requests (Weak/Vulnerable `2 -> 1 -> 0`
with no duplicate), and Scenario C exercised the full discard/draw/shuffle EndTurn
macro before returning to PlayerTurn. The accepted Victory/Defeat and isolated
ResolutionFault/PresentationUnavailable runs supply Scenario D/E evidence.

A temporary Editor-only PIE Automation harness used the formal
`ViewModel->RequestEndTurn()` request, waited until the Controller owned a real active
token, then called public `WidgetInstance->SkipPresentation()`. It verified input
locked/Resolving before Skip, no waiting or backlog after reconcile, cleared Blueprint
transient/type/token fields, rejection of the stale token beyond the timer window,
a subsequent real request completing normally, and final Idle/input unlocked. It
constructed no Record/Payload, was deleted afterward, and the standard Editor build
succeeded with no Source diff. At this batch boundary the final-head gates had not
yet run; their later seal evidence follows.

### Final-head UI-A2E / UI-A2 seal gates — 2026-08-31

```text
Implementation commit 81cbfb6af09a52f96ececff597491c5bfcc3665f
WBP_BattleHUD SHA-256 990125C951D52D5F23194D9EB7C079C2F3C514C78A285DF0DDE273B6B1C0F94A

Phase6UIA2D5: exactly 6/6 successful, 0 failed, 0 notRun
Report: Saved/AutomationReports/FinalA2D5/index.json

Phase6R prefixes: 13+23+12+5+8+8+8+3+4+4+6+6 = 100/100 successful
0 failed, 0 notRun, all Editor exits 0
Reports: Saved/AutomationReports/FinalSeal_Phase5 through FinalSeal_Phase6UIA2D5

Clean-worktree Win64 Shipping build: exit 0
Forbidden SlayTheSpireDemoTests / Phase6ATest artifact hits: 0
Runtime UPhase6ATest hits: 0
```

An earlier nonexistent single prefix `SlayTheSpireDemo.Phase6R` matched zero tests
and is not aggregate evidence. The valid aggregate is the formal twelve-prefix
workflow above. Likewise, a first Shipping scan in the main workspace was rejected
because it saw pre-existing Editor-test artifacts; the valid Shipping gate used a
clean detached worktree at the same implementation commit, matching the workflow's
clean-checkout boundary. That worktree was removed after validation.

With the saved Blueprint/PIE evidence plus these final-head gates, UI-A2E and UI-A2
are **COMPLETE / VALIDATED / SEALED**.

### Phase 6UI-A2N R2 Native HUD shell — 2026-08-31

R2 implementation commit `d15287ec068f699390a4f64cfab824dcbe53980b`
adds only the Native HUD/Card/Status shells, their Designer-backed duplicate assets,
and the non-production `L_BattleTest_Native` map. Production remains on
`L_BattleTest` and `WBP_BattleHUD_C`.

```text
UE 5.8 project-file regeneration: PASS
SlayTheSpireDemoEditor Win64 Development build: PASS
Native HUD/Card/Status Blueprint compile + save: PASS

WBP_BattleHUD_Native: parent UBattleHUDWidget, 75 Designer Widgets,
  one empty EventGraph, 23 required bindings, 6 optional bindings
WBP_BattleCard_Native: parent UBattleCardWidget, 20 Designer Widgets,
  one empty EventGraph
WBP_BattleStatus_Native: parent UBattleStatusWidget, 4 Designer Widgets,
  one empty EventGraph

Native PIE map: /Game/SlayTheSpireDemo/Maps/L_BattleTest_Native
runtime WidgetClass: WBP_BattleHUD_Native_C
runtime WidgetInstance: WBP_BattleHUD_Native_C_0
ViewModel / PresentationController assembly: created through the existing Presenter
Native binding / ensure / Blueprint / UMG errors: 0

Focused SlayTheSpireDemo.Phase6UIA2A:
8 total, 3 succeeded, 5 succeededWithWarnings, 0 failed, 0 notRun
Report: Saved/AutomationReports/R2FocusedPhase6UIA2A/index.json
```

The independent R2 architecture review found no P0/P1 blocker. It recorded one
non-blocking migration residue: duplicated assets still contain unexecuted Legacy
member variables even though their business graphs are empty. Those variables must
be taken over or removed in the applicable later ownership phase; R2 does not expand
into the R4/R5/R9 behavior or the R14 cleanup boundary.

### Phase 6UI-A2N R3-A Static HUD and long-lived delegates — 2026-08-31

R3-A implementation commit is based on `e0ac820245e8ea93128507f058316e32c5aaf427`
and changes only `UBattleHUDWidget` static refresh and long-lived input ownership.
Production remains on `L_BattleTest` / `WBP_BattleHUD_C`; the Native checks use only
`L_BattleTest_Native` / `WBP_BattleHUD_Native_C`.

```text
SlayTheSpireDemoEditor Win64 Development build: PASS (Result: Succeeded)
CompileAllBlueprints: PASS (0 errors, 0 warnings, 0 failed blueprints)
Native PIE: PASS
  initial Player 80/80, Enemy 100/100, Energy 5/5
  TestAttack -> Enemy 94/100, Energy 4/5
  EndTurn -> real turn-ending commit, next ReadStateReady, Player 74/80, Energy 5/5
  Draw / Discard / Exhaust count surfaces remained ViewModel-consistent
  target handler -> frozen "Choose a legal target." feedback
  Confirm and Cancel handlers each invoked once on Native instance
  enemy inspection surfaced frozen name and cleared cleanly
NativeOnBattleHUDViewModelChanged: Native refresh only; no Legacy BP refresh
delegates: one NativeConstruct AddUniqueDynamic boundary, matching NativeDestruct removal
Legacy HUD/Card/Status hashes: unchanged from sealed baseline
```

Runtime log evidence is in `Saved/Logs/SlayTheSpireDemo.log`; local PIE captures are
under `Saved/Screenshots/WindowsEditor/`. R3-A deliberately did not rerun A2D5,
Phase6R or Shipping. R3-A is **COMPLETE / VALIDATED**; R4 remains NOT STARTED.

After the final PIE, the Editor returned to formal `L_BattleTest`; its Presenter and
the `BP_BattleHUDPresenter` default still resolve to `WBP_BattleHUD_C`. The three
Legacy WBP hashes remain the sealed R0 values.

### Phase 6UI-A2N R3-A review fixes — focused validation — 2026-08-31

The R3 review found two parity gaps: combatant inspect did not rebuild the optional
status tooltip from frozen `CombatantView.Statuses`, and Block `0` left the Designer
shield badge visible. The review-fix branch corrected only those Native static HUD
surfaces and added permanent Editor-only probes; it did not enter R4 Hand/Card,
R7 Damage playback, or R9 formal Status-row lifecycle.

The user rebuilt the saved review-fix branch on UE 5.8 and ran the focused prefix:

```text
SlayTheSpireDemo.Phase6UIA2N.R3.BlockBadge                 PASS
SlayTheSpireDemo.Phase6UIA2N.R3.StatusTooltip              PASS
SlayTheSpireDemo.Phase6UIA2N.R3.Terminal                   PASS
SlayTheSpireDemo.Phase6UIA2N.R3.PresentationUnavailable    PASS

4/4 PASS
```

The focused evidence proves that zero/positive/zero Block toggles the complete
Designer badge, inspect receives the frozen Status DTO and clears cleanly, all four
Terminal outcomes render from ViewModel state, and PresentationUnavailable remains
input-locked and visually distinct from ResolutionFaulted. The Editor build for this
saved review-fix head also passed.
This closes the R3 review findings. It does not replace the earlier Native WBP/PIE
acceptance; together they keep R3-A **COMPLETE / VALIDATED**.

### Phase 6UI-A2N R4 Native Card / Hand — 2026-08-31

R4 moved only formal Hand/Card display and request ownership into the Native stack.
The user completed Editor Build, `WBP_BattleCard_Native` and `WBP_BattleHUD_Native`
compile, focused R4 Automation, and Native PIE interaction acceptance. Exact
RuntimeId selection, target/cancel behavior, accepted single submission, no duplicate
card callback, and the R3 zero-Block regression all passed. Production remained on
Legacy and committed Record playback remained immediate-fallback.

R4 is **COMPLETE / VALIDATED**. Detailed evidence is in
`docs/R4NativeCardHandValidation.md`.

### Phase 6UI-A2N R5 Native Playback Kernel — 2026-08-31

R5 added only the Native HUD local playback ownership kernel: exact active Token and
Record type, local finish timer, exact-token Finish/Cancel, failed-Begin rollback,
and destruction cleanup. It did not migrate any real Record visual or copy Controller
queue/reducer/WorkingSnapshot/generation/timeout authority into the HUD.

The first corrected-build cycle exposed and fixed one UE5.8 delegate-binding mismatch:
the finish timer now uses a weak lambda that captures the exact Token by value. The
user then completed the final R5 gates:

```text
SlayTheSpireDemoEditor Win64 Development build: PASS
WBP_BattleHUD_Native targeted compile: PASS
SlayTheSpireDemo.Phase6UIA2N.R5: 4/4 PASS
L_BattleTest_Native minimal PIE smoke: PASS
```

The focused suite validates unsupported/failed Begin zero side effects, exact and
wrong-token Cancel, Cancel without normal completion Notify, duplicate/stale Finish,
old/new Token isolation, local timer ownership, and NativeDestruct cleanup. The PIE
smoke confirmed normal Native HUD/Hand startup, card-selection Cancel, EndTurn,
continued interaction, and no crash, permanent lock, duplicate Hand or blank HUD.

R5 is **COMPLETE / VALIDATED**. Detailed evidence is in
`docs/R5NativePlaybackKernelValidation.md`.

### Phase 6UI-A2N R6 Energy / Block / Shuffle — 2026-08-31

R6 migrated only `EnergyChanged`, `BlockChanged` and `DeckShuffled` into the Native
HUD. The handlers consume frozen Record payload plus the required frozen historical
Before state, reuse the R5 exact-token kernel, render frozen After on Begin/Finish,
and restore frozen Before on exact Cancel without normal completion Notify.

Validation evidence:

```text
SlayTheSpireDemoEditor Win64 Development build: PASS
WBP_BattleHUD_Native targeted compile: NOT REQUIRED
  (no runtime reflected binding/API contract changed)
SlayTheSpireDemo.Phase6UIA2N.R6: 5/5 PASS
L_BattleTest_Native minimal R6 PIE: PASS
```

Focused coverage includes Player/Enemy Block and zero-badge behavior, Energy and
Shuffle Before/After/Cancel, invalid payload/target/token zero-side-effect Begin,
stale/duplicate Finish, wrong/exact Cancel, exact completion ownership cleanup and
NativeDestruct cleanup. The manual PIE confirmed Energy, Block and real Shuffle final
values with no visible flashback, duplicate display, permanent Input Lock or abnormal
HUD state.

R6 is **COMPLETE / VALIDATED**. Detailed evidence is in
`docs/R6NativeEnergyBlockShuffleValidation.md`.

### Phase 6UI-A2N R7 Native Damage — 2026-08-31

R7 migrated only the committed `Damage` Record into the Native HUD. The handler
resolves the exact frozen `TargetPresentationId`, validates historical HP/Block Before
against the frozen ViewModel, consumes the Record's `IncomingDamage`, `HPBefore /
HPAfter` and `BlockBefore / BlockAfter` directly, and never derives committed HP or
Block outcomes from IncomingDamage.

Validation evidence:

```text
SlayTheSpireDemoEditor Win64 Development build: PASS
WBP_BattleHUD_Native targeted compile: NOT REQUIRED
  (no runtime reflected binding/API contract changed)
SlayTheSpireDemo.Phase6UIA2N.R7: 5/5 PASS
L_BattleTest_Native minimal R7 Damage PIE: PASS
```

Focused coverage includes Player and Enemy targets, ordinary Damage, full Block
absorption with unchanged HP, lethal overkill, exact Cancel historical restore,
wrong-token Cancel, stale/duplicate Finish, next-Record isolation, invalid target /
payload / Before / Token zero-side-effect Begin, and NativeDestruct cleanup. The
manual PIE confirmed one correctly targeted Damage number/feedback, correct final
HP/Block, no duplicate/flashback, and no permanent Input Lock.

R7 is **COMPLETE / VALIDATED**. Detailed evidence is in
`docs/R7NativeDamageValidation.md`.

### Phase 6UI-A2N R8 Native Card Lifecycle — 2026-09-01

R8 migrated the committed `CardPlayed` and `CardZoneChanged` facts together while
keeping them independent exact-token playback units. All card visuals consume only
the frozen card snapshot, Record indices/counts and frozen ViewModel Before state.
Presentation cards are noninteractive, `HitTestInvisible`, and never become formal
Gameplay-playable Hand cards.

The initial implementation correctly serialized one-card-at-a-time DrawPile-to-Hand
presentation, but the first manual pass found that the non-Draw paths still used
immediate visibility changes. The correction added the required Slay-the-Spire-like
movement/retirement cues:

```text
Hand -> PlayArea:                  move / scale / fade into centered PlayArea
Hand -> DiscardPile:               move / fade toward DiscardPile
PlayArea -> DiscardPile:           move / fade toward DiscardPile
PlayArea -> Exhaust/RemovedPile:   scale / fade out at PlayArea
DrawPile -> Hand:                  exactly one Record/card moves to exact ToIndex
```

A later narrow review found one P1 cleanup gap: after exact `CardPlayed` Finish, the
cross-Record `NativePlayedCardWidget` intentionally survives for a later PlayArea
destination. If a subsequent Record was abandoned through `SkipPresentation` /
fail-safe exact Cancel, that retained PlayedCard could survive Controller collapse.
The exact native Cancel boundary now retires any retained PlayedCard after the
current Record type-specific Cancel and before local ownership is cleared. Wrong or
stale Token cancellation still returns before this cleanup.

Validation evidence after the P1 fix:

```text
SlayTheSpireDemoEditor Win64 Development build: PASS
WBP_BattleHUD_Native / WBP_BattleCard_Native targeted compile: NOT REQUIRED
  (no production reflected binding/API contract changed)
SlayTheSpireDemo.Phase6UIA2N.R8: 6/6 PASS
L_BattleTest_Native corrected minimal R8 Card lifecycle PIE: PASS / sticky
```

Focused coverage includes exact RuntimeId/CardId/HandIndex identity, duplicate
RuntimeId/wrong CardId rejection, no duplicate Energy visual, supported/unsupported
zone pairs, exact/stale Token behavior, Finish/Cancel historical cleanup,
noninteractive presentation cards, strict per-Record consecutive draws,
transform/opacity progress for every migrated lifecycle path, NativeDestruct cleanup,
and the new `Zone.SkipClearsRetainedPlayedCard` regression proving Skip clears both
the active Draw transient and the previously retained PlayedCard.

The corrected manual PIE confirmed Hand-to-PlayArea-to-Discard movement, Exhaust
disappearance at PlayArea, end-turn/manual discard movement, strictly serial draws,
correct final Hand/HUD state, and no flashback, duplicate card, transient leak,
abnormal HUD, or permanent Input Lock. It remained valid after the P1 fix because
normal visual paths did not change.

R8 is **COMPLETE / VALIDATED**. Detailed evidence is in
`docs/R8NativeCardLifecycleValidation.md`.

### Phase 6UI-A2N R9 Native Status Lifecycle — 2026-09-01

R9 migrated formal Native Status-row ownership and committed `StatusChanged`
presentation only. `UBattleStatusWidget` owns a frozen `FBattleHUDStatusView` and
Designer-backed amount/icon rendering. HUD lookup uses the sealed identity:

```text
TargetPresentationId + StatusId + RuntimeSequence
```

Create requires the exact identity to be absent. Increase/reduction/removal require
one exact historical ViewModel status and one exact formal Widget; update/reduction
reuse the same Widget and removal collapses only that exact identity. Exact Cancel
rebuilds both Player and Enemy formal Status rows from the historical ViewModel and
never reverse-computes `B -> A`.

Validation evidence:

```text
SlayTheSpireDemoEditor Win64 Development build: PASS
WBP_BattleStatus_Native targeted compile: PASS
SlayTheSpireDemo.Phase6UIA2N.R9: 5/5 PASS
L_BattleTest_Native minimal R9 Status lifecycle PIE: PASS
```

Focused coverage includes frozen DTO/identity, create, increase, exact Widget reuse,
`2 -> 1` reduction, `1 -> 0` removal, same `StatusId` with new `RuntimeSequence`,
invalid target/identity/flags/reason zero-side-effect fallback, Player+Enemy historical
Cancel rebuild, wrong-token Cancel, stale/duplicate Finish, next-Record isolation and
NativeDestruct cleanup. The manual PIE accepted the real Status lifecycle with one
correct row/icon/amount, exact-identity reuse, disappearance at zero, coherent
row/icon/tooltip presentation, no `A -> B -> A` flashback, no duplicate Status, no
abnormal HUD and no permanent Input Lock.

R9 is **COMPLETE / VALIDATED**. Detailed evidence is in
`docs/R9NativeStatusLifecycleValidation.md`.

### Phase 6UI-A2N R11 temporal protocol parity — 2026-09-01

The temporary Editor-only R11 PIE harness executed the two formal temporal paths on
both production Legacy `L_BattleTest / WBP_BattleHUD_C` and isolated Native
`L_BattleTest_Native / WBP_BattleHUD_Native_C`:

```text
Legacy active Skip + catch-up + Input Unlock: PASS
Legacy active Cancel + stale callback + Input Unlock: PASS
Native active Skip + catch-up + Input Unlock: PASS
Native active Cancel + stale callback + Input Unlock: PASS
```

Every run began with a real `Widget->EndTurn()` request and observed a real active
Controller Token. Skip used `Widget->SkipPresentation()`. Cancel used the formal
`ExpireActivePlaybackForTesting() -> HandleActiveTimeout()` path; after distinct
Token B became active, the harness deliberately delivered Token A through
`Widget->NotifyPresentationFinished(A)` and proved that B remained active.

Final assertions proved zero Controller backlog/waiting, completion-watermark
catch-up, exact ViewModel equality with the latest frozen FinalSnapshot, Idle and
unlocked input, and acceptance of a second real Widget EndTurn request. The Editor
build for the test-only harness passed.

The unattended no-rendering runs own the deterministic state, ownership, stale-token
and input contracts. The user then ran both commands on Legacy and Native PIE and
confirmed the remaining visual parity on 2026-09-01: active Skip produced no
`A -> B -> A` flashback or duplicate Hand/Status; active Cancel/stale produced no
abandoned-visual return, duplicate visual or disturbance of later playback.

Therefore the complete R11 active Skip, active Cancel, stale callback, catch-up and
Input Unlock parity scope is PASS on both stacks. The user also confirmed the full
R11 candidate gates on 2026-09-01:

```text
SlayTheSpireDemoEditor Win64 Development: PASS
SlayTheSpireDemo.Phase6UIA2D5: exactly 6/6 PASS
SlayTheSpireDemo.Phase6UIA2N: exactly 35/35 PASS
WBP_BattleHUD_Native compile/save: PASS
WBP_BattleCard_Native compile/save: PASS
WBP_BattleStatus_Native compile/save: PASS
```

After closure, the temporary R11 PIE command source and its sole Editor-test
`UnrealEd` dependency were removed. Codex reran the Editor build after that cleanup;
it passed. No Runtime source, existing Automation fixture, Blueprint asset, map or
production configuration changed, so the other passing Gates remain sticky.

R11 is **COMPLETE / VALIDATED**.

### Phase 6UI-A2N R12 production cutover — 2026-09-01

R12-A changed only the unique production-map Presenter `WidgetClass` from
`WBP_BattleHUD_C` to `WBP_BattleHUD_Native_C`. The isolated cutover commit is
`de788c5b68e06827f8fdba3b83858f86a385bdeb`; no Runtime/C++, Native implementation,
Legacy asset or unrelated production asset was included.

AUTOMATED GATES:

```text
SlayTheSpireDemoEditor Win64 Development: PASS
Native WBP compile/save/reopen: 3/3 PASS, BS_UP_TO_DATE, 0 errors
SlayTheSpireDemo.Phase6UIA2D5: exactly 6/6 PASS, 0 failed, 0 notRun
Formal current-head Phase6R workflow: exactly 100/100 PASS, 0 failed, 0 notRun
Clean-worktree Win64 Shipping: PASS
Forbidden Shipping test artifacts: 0
Runtime testing/harness hits: 0
```

MANUAL PIE GATES:

The user completed the formal production-map `L_BattleTest` acceptance on
2026-09-01 and confirmed Scenario A-E, Victory, Defeat, active Skip, active timeout
Cancel, stale callback rejection and Input Unlock all PASS. The temporal checks
used real Widget EndTurn requests, real Controller waiting Tokens, the formal
timeout path and a deliberately late Token A callback; both commands reported PASS
and the user confirmed no flashback, duplicate, transient return, terminal rollback,
premature unlock or permanent Input Lock.

The temporary Editor-test-only R12 PIE command source was never committed and was
deleted after manual acceptance. The affected Editor build and clean-worktree
Shipping exclusion Gate were rerun on the no-harness tree and passed. Complete R12
evidence is recorded in `docs/R12NativeProductionCutoverValidation.md`.

R12-A is **COMPLETE** and R12-B is **COMPLETE / VALIDATED**. Native HUD is the
production default and Legacy assets remain retained.

### Phase 6UI-A2N R13 objective stabilization — 2026-09-01

R13-M1 — Native Production Stabilization began at
`76d411a21c042a86d1e7a4c608a67ae10c724ea2`. Commit `fe7fe4e` supplied the required
real post-cutover Native-only UI change: the Presenter default now selects
`WBP_BattleHUD_Native_C`, and Native HUD transient Card/Status ownership no longer
uses Legacy concrete widget types. Legacy assets were not modified.

AUTOMATED GATES:

```text
SlayTheSpireDemoEditor Win64 Development: PASS
SlayTheSpireDemo.Phase6UIA2N.R13: exactly 1/1 PASS, 0 failed, 0 notRun
Formal current-head Phase6R: exactly 100/100 Success, 0 failed, 0 notRun
Final post-harness-cleanup SlayTheSpireDemo Win64 Shipping: PASS
Shipping forbidden artifact hits: 0
Runtime temporary harness hits: 0
Editor-test temporary harness hits: 0
Production runtime Legacy HUD/Card/Status dependency: 0 — PASS
```

MANUAL PIE GATES:

The user completed the final production-map `L_BattleTest` pass on 2026-09-01 and
confirmed Scenario A-E PASS. The active Skip and active timeout Cancel commands used
real Widget EndTurn requests and real active Tokens; logs confirmed Skip catch-up,
exact Cancel, stale Token A rejection, queue catch-up and a successful real EndTurn
after input unlock. The apparent second HP loss in the Skip log came from this
deliberate second EndTurn input probe, not duplicate playback of one Damage Record.

The temporary Editor-only R13 PIE source and temporary test-module dependency were
removed and never committed. The final no-harness Editor and Shipping builds passed.
Native remained the production default throughout R13-M1 and Legacy runtime fallback
was `NO`.

R13 is **COMPLETE / VALIDATED**. R14-A is **COMPLETE / VALIDATED**; R14-A1 and R14-A2 are
**COMPLETE / VALIDATED**, R14-B is
**NOT REQUIRED / NOT AUTHORIZED**, Legacy assets remain retained, and UI-A3 is **NOT STARTED**.

### Phase 6UI-A2N R14-A safe cleanup — 2026-09-01

R14-A1 removed the confirmed-unreferenced Native Card/HUD binding helper accessors;
its Editor Build, focused R3/R4 Automation, and production-map PIE smoke passed.

R14-A2 removed thirteen zero-reference migration-only member variables from the
three Native Blueprint duplicates. UE asset-level inspection found empty business
graphs, zero serialized property bindings/animations, and no Designer dependency for
the candidates. Each Native asset passed compile/save/fresh-reopen compile with
`BS_UP_TO_DATE` and zero errors. Legacy assets were not modified.

AUTOMATED GATES:

```text
SlayTheSpireDemoEditor Win64 Development: PASS
SlayTheSpireDemo.Phase6UIA2N.R4: exactly 1/1 PASS, 0 failed, 0 notRun
SlayTheSpireDemo.Phase6UIA2N.R9: exactly 5/5 PASS, 0 failed, 0 notRun
R13.AssetReferences.NativeProductionClosure: exactly 1/1 PASS, 0 failed, 0 notRun
Production runtime Legacy HUD/Card/Status dependency count: 0
```

MANUAL PIE GATE:

```text
/Game/SlayTheSpireDemo/Maps/L_BattleTest production smoke: PASS
```

The user confirmed the production smoke on **2026-09-01**: Native HUD/Hand/Energy/
HP/pile surfaces, one ordinary attack Card/Damage presentation, final Card zone, and
post-catch-up input recovery were correct, with no duplicate, flashback, Native
binding error, or Blueprint runtime error.

Detailed evidence: `docs/R14ASafeCleanupValidation.md`.

### Deprecated Legacy battle-UI asset relocation — 2026-09-01

The retained deprecated Legacy assets were moved through Unreal AssetTools, without
deletion or runtime reactivation, from `/Game/SlayTheSpireDemo/UI/Widgets/` to:

```text
/Game/SlayTheSpireDemo/UI/Out/Legacy/WBP_BattleHUD
/Game/SlayTheSpireDemo/UI/Out/Legacy/WBP_BattleCard
/Game/SlayTheSpireDemo/UI/Out/Legacy/WBP_BattleStatus
```

The old package paths are absent, the new packages load, scoped Redirector count is
zero, and all three relocated Legacy WBP assets passed compile/save/fresh-reopen
compile as `BS_UP_TO_DATE`. The relocated Legacy HUD's Card/Status references point
to the relocated packages.

AUTOMATED GATES:

```text
SlayTheSpireDemoEditor Win64 Development: PASS
SlayTheSpireDemo.Phase6UIA2N.R13.AssetReferences.NativeProductionClosure:
  exactly 1/1 Success, 0 failed, 0 notRun
Production runtime relocated Legacy HUD/Card/Status dependency count: 0
```

The permanent test uses the new `/UI/Out/Legacy/` package constants and asserts all
three relocated packages exist.

MANUAL PIE GATE:

The user confirmed the production `/Game/SlayTheSpireDemo/Maps/L_BattleTest` smoke
on **2026-09-02**. Native HUD and Hand creation, one ordinary Card presentation, and
post-catch-up input recovery passed. No Blueprint runtime error or missing
asset/package warning was observed.

On local branch `codex/A2E-continue`, with the saved StatusChanged update/reduction and Cancel-restoration HUD asset plus uncommitted documentation changes, the focused `SlayTheSpireDemo.Phase6UIA2D5` suite was rediscovered as exactly six tests and actually run:

```text
Terminal.Defeat             PASS
Terminal.ResolutionFault   PASS
Terminal.Victory           PASS
CardStatusIntegration      PASS
StatusLifecycle            PASS
TurnCycleOrdering          PASS

6 passed / 0 failed / 0 skipped
total duration 0.108884 s
```

This historical run was current-working-tree focused regression evidence only. It is
not `final-head`; the current Status and Scenario A-E Blueprint/PIE evidence is
recorded above, and the valid final-head A2D5 run is recorded in the seal section.

## Trusted Manual Evidence

- Normal UI player → enemy → player turn loop passed in PIE.
- Self-target Defend → highlighted Player selection passed in PIE.
- Packaged Defend dynamic `{Block}` description passed.

These manual results predate unified UI-A2 committed-record playback and therefore do **not** close UI-A2E.

## Current Acceptance Boundary

UI-A2A/A2B/A2C/A2D C++ committed-presentation contracts are sealed by focused and
aggregate Automation evidence. UI-A2E unified Blueprint/UMG routing and actual PIE
Scenario A-E/Cancel acceptance are now validated on HUD hash `990125C9...`.
UI-A2E and UI-A2 are **COMPLETE / VALIDATED / SEALED** on implementation commit
`81cbfb6` after A2D5 exactly 6, Phase6R 100/100, and clean-worktree Shipping
exclusion all passed.

A2N migration status is now:

```text
R0-R13 COMPLETE / VALIDATED
Native HUD = production default
Legacy assets retained
R14-A COMPLETE / VALIDATED
R14-A1 COMPLETE / VALIDATED
R14-A2 COMPLETE / VALIDATED
R14-B NOT REQUIRED / NOT AUTHORIZED
UI-A3 NOT STARTED
```

Validated A2E scenarios include:

- ordinary card Damage;
- card plus Status creation/update/reduction/removal;
- complete EndTurn macro Envelope, including Block/Energy/zone/shuffle behavior as applicable;
- Victory and Defeat;
- genuine ResolutionFault distinct from PresentationUnavailable;
- input remains locked during playback and unlocks only after catch-up to the newest matching revision.

Use `docs/UIA2ERemainingSteps.zh-CN.md` for historical UI-A2E execution evidence and
`docs/ValidationExecutionPolicy.md` for current A2N validation budgeting and manual/
automated Gate ownership.

## User-Action Boundary

When UE Editor work is required but unavailable to the agent, label it `USER ACTION REQUIRED` and provide exact asset/menu paths, graph/function names, nodes, pins, property values, compile/save order, expected results and requested logs/screenshots.
