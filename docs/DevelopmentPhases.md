# Development Phases

2026-11-17 **滑铲手部衔接再次修正**：用户指出上一批仍有摆手突变，逐帧确认进入→循环时手脚尚未收稳及退出加速。切换延后到源时间 1.7 秒，混入 0.2 秒、退出原速；6 项 Automation 和真实单人 PIE 复核通过，保留素材本身动作，未加入其他动画。证据见[专项复核](NetMovementDemo.md#手臂摆动与姿势衔接复核)，联网精度缺口保留。

2026-11-17 **FootOut 播放时序修复通过本地验证**：进入段恢复原速并在形成滑行姿势后接循环，站起后及时释放 Slot，解决按下时手部猛甩及退出尾段覆盖走路的问题。规定构建、6 项移动 Automation 和真实单人 PIE／连续录像通过，包含提前松键与退出重按。用户导出的五段完整素材保持；详情见[专项记录](NetMovementDemo.md#学习接入后的过渡修复)。既有高延迟连按校正精度缺口仍待处理。

2026-11-16 **滑铲首次进入与连续 Ctrl 动画修复完成**：分离固定蹲姿与滑铲进入混合，接续短松键与退出重入，稳定镜头高度。规定构建、移动 Automation 5／5、单人七场景 62 项通过，连续画面已核对。双客户端 200 ms／3% 丢包的动画恢复 11 项通过，但新增连按样本最大位置校正 25.78 cm，未达到 10 cm 精度门槛，联网精度问题仍待处理。详见[专项验收](NetMovementDemo.md#首次进入与连续-ctrl-修复)，不将动画修复视为联网整体封板。

2026-11-16 **FootOut 全段重定向修复**：用户发现 Loop 末段扭腿，定位为缩放后的身体与未缩放的源脚位约束冲突。五段完整动画已重新制作；1052 个采样时刻、16 项全帧检查和真实 PIE 三场景 27 项检查通过，完整 Loop 录像已观察。上一批未覆盖末段的动画外观结论撤回，当前结果见[专项验收](NetMovementDemo.md#footout-实施验收)。本批仅修改滑铲动画及对应制作／验证工具。

2026-11-16 **FootOut 滑铲替换及验证完成**：按用户要求将完整 FootOut 动作重定向到 Manny，连接进入、滑行及站起／跑步／低顶退出。修复原地或走路按 Ctrl 只下蹲的问题，实际起滑位移约 10 米；修复远端漏播与起滑丢包校正。规定构建、4 项移动 Automation、单人七场景 59 项检查、双拓扑四组 60 项联网检查及起滑定向丢包 15 项通过，连续录像与原始证据见 [专项验收](NetMovementDemo.md#footout-实施验收)。本批仅修改滑铲。

2026-11-16 **多人移动实验场收回范围（前一批）**：按用户要求撤回攻击、血量、命中和击飞，仅保留移动、冲刺／滑铲与网络预测。原 P2 战斗计划撤回，原 P0–P3 整体完成状态不再适用；该批当时的固定滑铲姿态已被用户否定。清理构建、3 项移动 Automation 和双拓扑 22 项 PIE 检查通过；后续动作修复见上方 FootOut 批次。

2026-11-14 **独立 FPS 首个可玩关卡 COMPLETE／VALIDATED**：新增 `L_FPS_CombatLab`，使用 Epic 现成 Manny、步枪与动作，跑通第一人称移动、跳跃、持枪、瞄准、连射和换弹。专属 C++ Gameplay、GameMode、输入与 HUD；构建、2 项 Automation、47 个资产验证、真实 MCP PIE 12 项检查及换弹录像通过。打开方式、素材边界和证据见 [FPS 首版](FPSFirstPlayable.md)。本批独立本地提交，不 push。

2026-11-13 **Paper 2D 剑士试剑场已交付**。独立 `L_MV_Swordsman2DLab` 使用正交镜头、平面场景图和三组 Flipbook。已补足下劈与收势并加密待机呼吸帧，真实 PIE 确认扣血与后仰同帧。首版已核对平面移动、边界、跳跃和复位。打开方式与证据见 [试剑场](MetroidvaniaSwordsman2DPreview.md)。

2026-11-13 **卡名描边统一 COMPLETE／VALIDATED**：补齐宽度 1 的深灰描边，阴影统一为黑色 25% 不透明度、偏移 `(1, 1)`，改善亮蓝标题栏的辨识度。资产编译／重载／验证及 MCP 九种基础样式、三个升级代表通过；[截图与验收](Validation.md)。

2026-11-13 **卡名样式 COMPLETE／VALIDATED**：简体中文标题改用原版 `NotoSansMonoCJKsc-Regular`，按用户要求将字号由 11.25 调为 10.5；普通 `#FFFFFF`、升级 `#7FFF00` 保持。保存重载、资产验证、MCP 九种卡面及三档升级代表通过；[制作规范](CardUIAuthoringWorkflow.md#卡名字体与颜色)与 [Validation](Validation.md) 已同步。

2026-11-13 **卡牌 UI 工作流 COMPLETE／VALIDATED**：补齐 Red 三种牌型×三档稀有度的生产样式，新增 StyleSet 资产校验与真实资产测试。构建、5 项 CFV 自动化、14 个资产验证及 MCP 九种卡面、升级代表和相关出牌通过。后续新卡执行[统一制作流程](CardUIAuthoringWorkflow.md)，Content／Cards／UI 的 AGENTS 已接入；[验收记录](references/card-ui-workflow/README.md)。现有卡牌数值保持，本批独立本地提交、不 push。

2026-11-13 **岿然不动内容批 COMPLETE／VALIDATED**：新增 2 费、基础 30／升级 40 格挡、自身消耗的稀有技能牌，复用现有 Effect／Action。补齐 Rare 技能卡框和标题栏，现有卡牌数值保持。
资产校验、保存重载、MCP 生产地图基础／升级出牌、双能力联动和操作恢复通过；原卡组及测试配置已恢复。详见[内容与验收记录](references/impervious/README.md)。

2026-11-13 **卡牌现状校正**：MCP 实读确认已有 12 张 CardData，坚毅已配置基础／升级效果，并有生产 Native PIE 出牌记录。
下方 Card Expansion 当前状态已统一为 Wave 1D COMPLETE／VALIDATED／SEALED；历史批次保留当时结果。
用户要求现有卡牌数值保持不变；该文档批之后进入岿然不动内容批，复用格挡 Effect 和自身消耗流程。

2026-11-13 **Wave 1D 第 6 步完成：COMPLETE／VALIDATED／SEALED**：
在 `main` 的 `edbb11e` 上补齐生产地图鼠标确认／结束回合，以及能力离场、消耗、抽牌和多选的连续录像检查。
所有必要门槛通过，原第 4／5 步 `USER ACTION REQUIRED` 已关闭；复用有效构建、自动化及资产证据。
临时配置恢复，任务编辑器退出；本批只更新文档和验收证据，独立本地封板提交、不 push。
详见[第 6 步封板记录](references/wave1d/step6/README.md)。下列 2026-11-12 条目保留各批当时状态。

2026-11-12 **能力牌组合描述：实现及验收完成**：
无惧疼痛和黑暗之拥的卡面、状态说明统一由 Trigger＋Effects 自动生成，分别展示本次施加收益与累计收益。
规定生成／构建通过，MCP 聚焦 15／15 通过；四个资产保存重载、生产地图基础／升级卡面及累计 7 格挡／抽 2 张牌的状态提示通过。
详见 [描述契约](AutomaticCardDescriptions.md) 与 [验收记录](Validation.md#2026-11-12-能力牌-triggereffects-自动描述)。本批独立本地提交，不 push；其余扩展和 Wave 1D 原有待验状态保持。

2026-11-12 **普通出牌构建失败返回：最小实现及验收完成**：
普通 Effect 返回 bool；构建失败在扣费、移区之前拒绝整牌，合法空操作继续执行，已有反应入口保持。
规定工程生成／Development Editor Win64 构建通过，20 个聚焦测试取得通过结果；MCP 生产地图验证失败牌不扣费、不移区，随后正常出牌恢复。
详见 [设计修订](CardEffectCompositionReview.md) 和 [验收记录](Validation.md#2026-11-12-普通出牌构建失败返回)。其余设计扩展等待确认，Wave 1D 原有待验状态保持。

2026-11-12 **Wave 1D 第 5 步：组合自动门槛及 MCP 可覆盖检查通过**：
六项新增 Integration 测试及三项相关回归通过，工程生成和最终 Development Editor Win64 构建通过。
MCP 已在生产地图验证双能力、Burning Pact／Warcry、抽牌边界、日晷／算盘、多选、G9 排队与结束回合、播放中 Skip 后恢复。
鼠标确认／结束按钮和连续动画观感保留 `USER ACTION REQUIRED`，具体配置与步骤见[第 5 步验收记录](references/wave1d/step5/README.md)。
运行时代码及资产未变，临时配置恢复；本批独立本地提交，不 push。第 6 步未开始，Wave 1D 未封板。

2026-11-12 **能力牌数值规则已确定，聚焦回归通过**：
能力牌自身效果及其持续能力反应不受力量、敏捷、脆弱等外部数值修饰，已写入根 `AGENTS.md` 和架构文档。
无惧疼痛保留原固定格挡实现；基础／升级叠加在敏捷与脆弱并存时仍获得 6／7 格挡，普通防御仍受两者修饰。
规定工程生成／构建通过，MCP 聚焦 3／3 通过。用户已授权接续第 5 步组合验收；连续动画回执仍待补齐，不封板。

2026-11-12 **Wave 1D 第 4 步：内容及自动门槛通过，连续动画观感 USER ACTION REQUIRED**：
已配置无惧疼痛／黑暗之拥的卡牌、持续 Status 与图像，保存重载验证通过。
按用户修订，无惧疼痛描述为“每消耗一张牌，获得 n 格挡。”，n 为累计施加量，格挡不受敏捷增长。
规定生成／构建通过，最终聚焦 20／20 通过；MCP 已在生产 Native 地图完成拖拽出牌、基础／升级、状态提示、收益、跨回合和重开检查。
连续动画观感尚无可靠录屏，具体剩余步骤见 [验收记录](references/wave1d/step4/README.md#待用户检查连续动画观感)。
本批独立本地提交，不 push；第 5–6 步未开始，Wave 1D 不封板。详见 [专门契约](CardExpansionWave1DReactiveExhaustPowers.md) 和 [Validation](Validation.md)。

2026-11-12 **Wave 1D 第 3 步历史：消耗后 Effects 列表 COMPLETE／VALIDATED**：
真实消耗事件显式传递 Deck；新增可配置“消耗后” Trigger，将既有 Effects 按序完整构建后交给一个精确来源校验 Action。
反应开始前复核 Status／Owner／Battle／Deck／Queue；已冻结基础值不随层数变化，Block 修饰和抽牌空间继续在执行时解析。
补齐递归资产验证、同步构建及等待期间 GC 保持、writer 重绑和 Group 隔离；复用现有 continuation、Status 队首及遗物队尾规则。
规定生成／构建通过；MCP 首轮 28 项中 25 项通过，三项新测试设定修正后连同一项收紧日志匹配重跑 4／4 通过。其余有效证据保留，详细失败与警告归因见 [Validation](Validation.md)。
本批没有新增 PIE 门槛或能力资产。下一批为第 4 步无惧疼痛／黑暗之拥配置、保存重载和 MCP 优先的生产单卡 PIE；第 4–6 步未开始，Wave 1D 未整体验收、未封板。
契约见 [Wave 1D](CardExpansionWave1DReactiveExhaustPowers.md)。本批独立本地提交，不 push。

2026-11-12 **项目验收执行方式（文档批历史）：全项目 PIE 检查优先使用 UE MCP**：
按用户要求更新根规则、卡牌目录规则及 [验证执行规则](ValidationExecutionPolicy.md)，同步 Wave 1D 的第 4／5 步。
agent 先完成可执行的实际地图、输入、画面与状态核对；只有未覆盖或确需用户判断的项目才按中文模板提供具体步骤。
此前生产地图 MCP 能力核验的实际结果已记入 [Validation](Validation.md)，不扩大为新能力、拖拽或连续动画通过。
本批只更新文档，检查差异、引用和规则一致性；不重跑构建、Automation 或 PIE。
该文档批当时为 Wave 1D 第 2 步完成、第 3–6 步未开始；历史门槛、用户回执和封板状态保持。

2026-11-12 **Wave 1D 第 2 步历史：Effect 复用 COMPLETE／VALIDATED**：
Draw／GainBlock 保留原类名、资产字段及出牌入口，新增显式反应入口；两条入口分别取值，共用 Action 构建逻辑。
反应冻结系数乘层数的基础值，Block 修饰仍在执行时解析；Draw(0) 合法空输出，Block(0) 保留管线，失败不追加输出。
规定工程生成／Development Editor Win64 构建通过；六项新测试与两项升级回归 8／8 通过。
四项补充回归中三项通过；历史伤害文案的四处过期断言同步后，唯一失败项重跑 1／1 通过。
遗物顺序用例有两条夹具空初始牌组警告；其他未受影响的通过证据保留。
本批无新增 PIE 门槛；未实施 Trigger 或制作能力资产，第 3–6 步尚未开始，Wave 1D 未整体验收、未封板。
契约与证据见 [Wave 1D](CardExpansionWave1DReactiveExhaustPowers.md) 和 [Validation](Validation.md)。本批独立本地提交，不 push。

2026-11-12 **Wave 1D 第 1 步历史：契约已锁定，当时运行时未实施**：
用户明确打开消耗后能力的六步范围，继续当前 `main`；本批只建立
[Wave 1D 专门契约](CardExpansionWave1DReactiveExhaustPowers.md) 并同步文档。
锁定持续 Status → 消耗后 Trigger → 既有 Effects[] → ActionQueue，保留普通牌基础／升级和中文描述入口。
反应冻结基础数值，Block 仍在执行时走现有管线；Status 队首、Relic 队尾及 continuation 规则不变。
已核对源代码、契约时序、文档引用与差异；本批不运行工程生成、构建、Automation 或 PIE。
下一批为第 2 步 Effect 复用；第 2–6 步未开始，Wave 1D 未验收、未封板，不 push。

2026-11-03 **C：真实攻击片段与全身协同已实施，攻击 USER_DEFERRED／其余人工通过**：
已接入本地 `Combat/MM_Attack_01`，站立攻击使用全身协同，跑动／空中攻击保留腿部底层并叠加上身片段；原 Gameplay 规则和时间窗口保持。
规定生成／Editor 构建通过，8.14 s／78.01 s；构建保留 1 条 `GetObjectsWithOuter` 废弃 API 的 C4996 警告。
最终聚焦 **13／13 PASS、0 错误、100 条缺网格故障注入警告，3.7474827766 s**；真实 AnimBP 制作、重载及原图受控 Pawn 核验通过。
用户确认“其余操作和图调试都正常”，记为 `USER_REPORTED_PASS`；攻击反馈为“仍有问题，先暂时这样吧，下一步再调整”，记为 **`USER_DEFERRED`，攻击未通过**。
本轮按用户决定收口，停止追加视觉调参；攻击优化留待后续安排，不将其记为当前继续修正中或全面验收通过。
实际证据和范围见 [状态机实施记录](MetroidvaniaStateMachineImplementation.md)。

2026-11-03 **状态机迁移 B 历史：自动门禁通过，人工 USER_REPORTED_FAIL**：
真实 `ABP_MVCharacter` 已创建、编译保存并重载，原生类只提供快照／时钟／持剑数学；图中五态、20 转场、外层 Dash 与 19 个骨骼修饰已核对。
最终聚焦自动化 **12／12 PASS、0 错误、101 条缺网格 `hand_r` 警告，3.7493181 s**；精确 AnimBP 的原图受控 Pawn 核验通过，无输入注入，观察回调已退役。
用户当时反馈“攻击动作只有手动，其他部位没动，很僵硬”，B 人工结果为 **`USER_REPORTED_FAIL`**；随后实施 C 的全身攻击协同，历史失败保留。
当前用户回执和收口决定见上方 C 条目。
实际证据和中文清单见 [状态机实施记录](MetroidvaniaStateMachineImplementation.md)。以下保留此前各批当时的结果。

2026-11-03 **状态机迁移 A 准入整理 COMPLETE／VALIDATED**：
用户已批准先整理入口，再迁移 AnimBP。角色统一请求与取消，组件兼容入口也检查相同跨动作准入；移动和近战保留各自权威状态与计时。
规定生成／构建及该批聚焦 11／11 自动化通过；原资源、地图和用户改动 SHA 保持。A 没有新增视觉门禁；后续 B／C 证据与当前用户回执见上文。
方案与分批证据见 [状态机方案](MetroidvaniaStateMachinePlan.md)、[实施记录](MetroidvaniaStateMachineImplementation.md)。

2026-11-03 **可编辑角色 BP 入口 COMPLETE／VALIDATED**：
补齐 `/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/BP_MVCharacter`，直接继承原生 `MVCharacter`。
现有平台 GameMode 默认生成此 BP，原生跑跳、近战与动画逻辑继续继承；该资产提供模型及参数的蓝图编辑入口。
UE MCP 创建／编译／定向保存、规定工程生成／Editor 构建、扩展 `Manny.NativeAssembly` 和真实 `L_MV_3CLab` 受控 Pawn 检查通过。
该批当时动画仍使用原生 `MVAnimInstance`，没有迁移 AnimBP 或开发新动作状态机；后续 B 状态见顶部。用法与历史证据见 [Manny 实施记录第 7 节](MetroidvaniaMannyImplementation.md#7-角色蓝图补齐)。

2026-11-03 **Manny 的 Metroidvania 目录副本 COMPLETE／VALIDATED**：
按用户要求将模型、骨架、动作、材质及所需依赖共 29 包独立复制到
`/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny`，通过 UE 原生复制及副本引用重映射完成。
角色与动画 CDO 已改用副本；原模板 29 包、既有地图及用户 HUD 修改保持原字节。
规定项目生成／Editor 构建、真实项目干净重载及 `Manny.NativeAssembly` 单项测试通过。
本批只改变资源归属与引用路径，既有 Gameplay 与用户手感验收保持；详见 [Manny 实施记录第 6 节](MetroidvaniaMannyImplementation.md#6-metroidvania-目录独立副本)。

2026-11-03 **平台角色 Manny：原生模型与动画接入 COMPLETE／VALIDATED**：
用户选择 UE 自带 Manny 替换关节粗模，接入待机、跑步、起跳、下落、落地及冲刺表现；
现有剑挂接右手，局部右臂／手指姿态跟随原生近战阶段。移动、胶囊、镜头、伤害和攻击时序保持原合同，动画不驱动 Gameplay。
29 个本机模板原包已载入并核对依赖；规定项目生成、修正后 Editor 构建及聚焦 Automation **11／11** 通过。
真实 `L_MV_3CLab` PIE 的 Enhanced Input Action 检查 **4／4** 通过，覆盖按住只出一刀、跳攻、前摇复位及训练靶恢复。
用户对干净 `L_MV_3CLab` 的完整本批试玩清单回复“全部正常，通过”：跑动、长短跳／二段跳、冲刺、左右地面／空中挥剑、挥剑时 R 后重攻，以及脚底、握剑、动画衔接、方向和原有手感均通过。
实现提交为 `f45cb96`；本批 Manny 接入验收完成。原地图无需重建或覆盖保存。
实现、来源与中文验收步骤见 [Manny 接入记录](MetroidvaniaMannyImplementation.md)；本批不完成猫造型、换装或其余 P2。
以下猫草模／Tripo 条目保留历史，当前不再搜索或制作该路线的角色。

2026-11-03 **平台角色：停止 Tripo 后续修整，改找免费现成角色**：
用户明确“算了还是找一些免费的现成模型吧”；Tripo 静态检查已完成并保留历史，不再等待采用回执。优先拟人猫、带骨架／动作、许可明确的素材，可换装优先。
此前草模 V1 造型明确 `USER_REPORTED_FAIL`，V2 未验收、未提交并保留；以下为 Tripo 已执行的检查事实。
已通过 Blender MCP 在独立 `CatB_Tripo_Inspection` 场景导入，保留原三个场景的对象／变换及当前文件路径；
后台原生重开并生成十张 900×1000 实际对照渲染。源 GLB 未改，同 SHA 副本保存在项目 `Source/Tripo/`。
输入为一个网格／材质、100,610 三角面、56,199 顶点和三张嵌入 4K 贴图；无骨架、蒙皮、动画或形态键，身高归一化为 1 m。
白模主体可作为修整基底；头部颜色、手指、尾巴及裤靴局部仍有问题，原 PBR 湿亮且法线贴图放大凹凸。
关闭法线与中性材质只作诊断对照，未修复源网格或保存成品材质；图片可选查看，不再作为当前验收待办。
本批未完成换装拆分、A Pose／低模整理、骨架蒙皮、动画或 UE 导入；没有 UE 变更，未运行 UE 构建、Automation 或 PIE。
实际证据和后续建议见 [Tripo 静态检查](MetroidvaniaCatTripoInspection.md)；不自动执行后续阶段，3C-A 人工待验状态保持。

2026-11-02 **平台角色 Cat-B／M1 历史：静态技术检查通过，V1 造型后续被用户否决**：
用户授权 M0 后续的比例草模，已通过 Blender MCP 创建独立 `CatB_M1_Blockout`，保存并原生重开 `.blend`。
实测耳尖 174.511 cm、头顶 159.9405 cm、5.73456 头身；两上衣互斥切换、同一共用身体／裤靴与
单右肩甲开关四状态检查通过。已保存六张 900×1000 实际 EEVEE 渲染和最终验证报告。
原 Blender Scene 的三个对象及其变换、原文件路径保持，导出文件仅含项目场景；没有使用桌面控制。
用户后续反馈“完全不像呀”，V1 造型为 **`USER_REPORTED_FAIL`**；上述技术证据不替代外观认可。V2 修订后来由用户取消，未验收、未提交。
本批仅静态分件草模，没有骨架蒙皮、动画、FBX 或 UE 导入，也未替换现有角色／地图；不自动进入后续阶段。
交付、测量定义与最短打开／换装步骤见 [M1 比例草模](MetroidvaniaCatBlockoutM1.md)。
下方 M0 是该设计批当时的状态；3C-A 的原有效验证与人工待验状态保持。

2026-11-02 **平台角色 Cat-B／M0：造型与规格设计交付，实际建模尚未开始**：
用户选定清爽卡通拟人灰猫，范围为基础角色、两款可替换上衣、一套裤靴与单块可拆右肩甲。
已明确身体比例、服装接口、武器配色和跑跳／挥剑动作基线，并将选定参考及双上衣设计图保留在项目内。
本轮仅交付设计文档与概念图，未制作骨骼模型、动画或换装运行时，未替换现有 3C-A 角色／地图。
规格与后续中文验收清单见 [B 猫角色规格](MetroidvaniaCatCharacterSpecification.md)。
下方 3C-A 的原有验证与人工待验状态保持，不把概念图记为模型或游戏验收通过。

2026-11-02 **独立平台玩法 3C-A：实现与自动门禁通过／人工 PIE 待验，未封板**：
用户在 P1 验收后追加人物 3C、跳跃与近战手感及素材请求。本批以自制关节剑士、程序动画、
剑弧／命中火花和四个原创短音落实普通近战；不引入外部角色包或新插件。
近战为 0.08／0.10／0.16 s 前摇／生效／后摇、0.12 s 单槽缓冲，具备单刀去重、稳定 ID 顺序、
隔墙拒绝、攻击朝向锁定及冲刺互斥；两个 3 HP 训练靶归零后约 1.2 s 恢复。
独立 `L_MV_3CLab`、六个脚本自有 Actor、专属材质与四个 SoundWave 已实际创建保存；
P1 原地图 SHA 与 git 一致，既有 Native HUD 用户修改保持并排除本批。
规定项目生成、首轮构建及表现修正后的最终 Editor 构建均通过，最终构建 13.76 s。
UE MCP 聚焦 `SlayTheSpireDemo.Metroidvania` **8／8 Success、零错误或警告**；
真实新地图的 Enhanced Input Action 注入 **4／4 通过**，实测中位 59.9995 FPS。
这些状态证据在最后的表现同步／剑角／音量修正前取得，按政策复用，未重复执行，
不扩大为最后版本的音画验收或新地图三档帧率证明。
后续双实例重放装配导致的 Error 32 保存冲突已恢复：一次性装配／恢复 hook 均已退役，作者预检 5／5 通过，
单实例下完整地图／材质保存成功；重新从磁盘载入并通过最短 PIE，6 个生成 Actor 与靶 101／102 齐全。
这与先前已修正的通用 World 复制 GC Fatal 分开记录，没有重建 Actor 或重跑有效玩法测试。
**USER ACTION REQUIRED**：在 `/Game/SlayTheSpireDemo/Metroidvania/Maps/L_MV_3CLab` 用键鼠
检查跑跳／跳攻、单击与按住左键、攻向与刀光、攻冲互斥、命中音画及 R／落坑恢复；
预期操作即时、每刀只扣一次 HP、声音不过载、训练靶可恢复且没有动作残留。
恢复后的单 Editor 会话已打开新地图并运行干净 PIE，不运行自动装配或输入脚本；人工音画和手感尚无通过回执。
3C-A 只交付 P2 的近战子集，玩家受伤／复活、敌人和存档点等完整 P2 内容仍未完成。
方案、中文清单及证据见 [3C-A 实施记录](Metroidvania3CImplementation.md) 与 [验证记录](Validation.md)。
下方 P1 条目保留该批当时的完成状态，不作为当前 3C-A 的待办清单。

2026-11-02 **独立平台玩法：P0 契约已落实／P1 COMPLETE／VALIDATED**：
用户采纳 2.5D 平台探索方案，要求先实现跳跃、冲刺、二段跳与镜头，攻击改为鼠标左键。
当前范围仅 P1，P2～P4 尚未开始。旧执行环境的目录访问阻塞已解除，规定项目生成／Editor 构建通过；
移动验证构建 13.36 s，四组聚焦移动 Automation 4／4 通过，无错误或警告。
原生 `MVGameMode` 已载入并绑定，作者脚本实际运行并保存 27 个生成 Actor 与 6 个专属材质。
真实地图通过 Enhanced Input Action 注入取得三档共 18 个不同场景的有效分组证据；
原报告仅 30／60 组帧率有效，120 组独立补跑后 6／6 通过，实测中位 116.712 FPS（临时 50% 渲染比例）。
原报告 `passed=false` 保留，不累加重叠测试，也不证明原生分辨率稳定 120 FPS。
用户报告移动时墙上 3D 文字模糊，已仅关闭平台相机运动模糊，最终 Editor 构建 13.18 s 通过，
用户确认“已改善，文字可读”，该可读性项目为 `USER_REPORTED_PASS`。四组 Automation 与 18 项动态状态证据
在该相机表现修改前取得，按政策复用，未重复运行。
用户随后对明确列举操作并链接完整验收清单的问题回复“其余项目也全部通过”，
人工手感、物理按键、HUD 视觉与镜头清单全部记为 `USER_REPORTED_PASS`，P1 实现与验收通过。
没有 packaged-game／Shipping 证据，未标记 SEALED。本批以独立本地提交交付，不 push，不进入 P2。
按用户要求优先使用 UE MCP，需要人工键鼠操作的验收由用户完成。
平台实时领域与卡牌严格确定性分别遵守专用边界，不改变下列已完成卡牌阶段。
方案见 [平台玩法设计](MetroidvaniaDesign.md)，当前执行与中文验收清单见
[P1 移动灰盒](MetroidvaniaP1Implementation.md)。

2026-10-10 **Wave 1C-C1／Warcry COMPLETE／VALIDATED／SEALED**：用户先要求将 G9
合并到主分支，再收口 C1。本地 `main` 快进至 `3a6c894`；新工作分支
`codex/wave1c-c1-warcry-closure`。C1 原实现已合入，本批补升级执行测试及
独立 Base／Upgraded PIE，复用有效 G5／G6／G9 证据。
测试提交 `a2c314a`，规定生成／构建通过，聚焦 C1／共享边界 10/10 成功、
无警告；该 HEAD 的两次生产 Native PIE 通过抽牌后选择、明确确认、精确
置顶／再次抽回、自身消耗和后续正常输入。范围与中文清单见
[C1 收口](CardExpansionWave1CC1Closure.md)。证据提交 `3091762` 后用户明确
确认“C1 验收通过，封板”，关闭原计划最终回执门槛。本批只同步文档，
不重跑有效门槛、不展开 Wave 1D。随后按用户要求，本地 main 从
`3a6c894` 快进至封板 `b9e1b5e`，C1 收口四个提交全部合入，无冲突，
外部 Native HUD 资产保持，未 push；合并后仅补文档回执。

2026-10-10 **G9 COMPLETE／VALIDATED／SEALED，G9-F COMPLETE／VALIDATED**：
封板交付 `b0fc8c8`，运行时代码 `50b7e24`，审查起点 `b7570aa`；A–E 构建、受影响
自动化和人工门槛均有有效闭合证据。F 只做文档审查，未重新运行 UE。
设计当前原则及英文／中文架构已统一为完整 FIFO、EndTurn 保留此前确认、
遗物队尾、同时弃牌、独立卡牌视觉和即时退役协议。Native B／D1／D2 默认
开启，各自关闭与 Blocking 回退保留；本轮没有新的人工待办。
报告旧名和重叠范围均明确区分，详见 [F 封板](SelectionPresentationG9FSeal.md)。
不自动启动 G9 之外的开发任务；下列条目保留各批当时的状态。

2026-10-10 **G9-E COMPLETE／VALIDATED**：输入即时退役、绑定替换与旧回调
隔离已收敛，交付 `50b7e24`；删除重复活动视觉／draw 状态，保留 Blocking 回退。规定生成／
Editor 构建通过；修正后受影响自动化 90 项零失败，最后空所有者用例单项
补跑成功，重叠报告不相加。生产 Native 的关闭／Skip／抽牌与强制选择组合
已观察通过，无剩余 E 人工待办，完整证据见 [E 执行](SelectionPresentationG9EExecution.md)。
B／D1／D2 默认保持开启；F 未开始，G9 未封板。

2026-10-09 **G9-D2 COMPLETE／VALIDATED／NATIVE DEFAULT ENABLED**：
起点 `04d835b`，契约 `931eb30`，实现 `ab07abb`。当前封存 Envelope 纯预检、入场正式事务、
准确去向收据、提前去向与连续尾部、独立多 job 及关闭／恢复清理已实施。
规定生成／Development Editor 构建通过；聚焦运行及仅受影响修正重跑后，
97 个不同案例有有效通过证据（4 个既有预期警告案例），不累加重叠报告。
生产 Native PIE 已观察普通入场／FIFO 重叠／一次 EndTurn／战吼 Blocking
回退及选择／关闭／Skip／同实例下一回合再出牌。用户在 `557fceb` 交付后
确认唯一剩余的运动中窗口缩放“验证通过”，记为 USER_REPORTED_PASS，
全部 D2 人工门槛关闭，详见 [D2 执行](SelectionPresentationG9D2Execution.md)。
人工收口 `a40335f` 后独立启用 Native D2 默认，交付 `a6bc659`。规定生成／Editor 构建
8.73／186.53 秒通过；一次聚焦 85 项，84 成功、1 个预期警告通过、无
失败／未运行。生产 C++／Blueprint CDO／实际 HUD 无覆盖读回 B／D1／D2
均 true，初始 Idle、正常输入；PIE 已停止。B／D1 默认开启保持；E／F
未开始，G9 整体未封板。完整证据见 D2 执行文档。

2026-10-09 **G9-D1 COMPLETE／VALIDATED／NATIVE DEFAULT ENABLED**：
契约提交 `a211cd2`，实现提交 `96de67b`：正式去向事务及独立尾部已实施，
入场仍 Blocking。
规定构建通过，首轮 91 项及最后受影响 10 项零失败；重叠范围不相加。
解锁后生产 Native PIE 显式开启 D1，重叠、尾部期间结束回合、选择／消耗、
关闭／Blocking 回退／Skip 已观察通过；用户针对唯一剩余的尾部运动中缩放
窗口回复“验收通过”，记为 USER_REPORTED_PASS，全部人工待办关闭。
D1 独立默认启用提交 `98d917a`，规定生成／构建通过；首轮失败的旧 Blocking 专用测试
改为显式关闭 D1，原断言保留，仅该项重跑通过，65 个不同案例有有效通过
证据（1 个预期警告案例）。生产 C++／Blueprint 默认／实际 HUD 均 true，
初始 Idle、未锁定、可结束回合、无反馈。完整证据见
[D1 执行](SelectionPresentationG9D1Execution.md)。C／B 保持已验收，
D2／E／F 未开始，G9 整体未封板。

2026-10-09 **G9-C COMPLETE / VALIDATED**：用户确认唯一剩余的“卡牌仍在
移动时调整窗口”人工验收通过，记为 USER_REPORTED_PASS。代码实现为
`c69b0ac`／`5f1d4aa`，交付证据 HEAD 为 `dc88bd6`；既有构建、自动化和
生产 PIE 证据复用，本次仅做文档收口并独立本地提交。Blocking 时序及
B 默认启用保持不变；D1 的进入条件已满足，D1／D2／E／F 尚未实施，
G9 整体未封板。当前状态见 [G9-C 执行记录](SelectionPresentationG9CExecution.md)。
下列旧待验状态为各批次执行历史。

2026-10-08 G9-C 代码已实施，自动化门槛通过，PARTIAL PIE：首批
`c69b0ac` 统一 card reducer／生命周期；第二批迁移独立 Native host／
GC 安全 job／精确 Blocking 完成及事件驱动清理，保留原时序。第二批
86 个不同案例有有效证据，含最后 59 项受影响重跑，不相加为测试总数。
生产 Native PIE 通过普通／抽牌／能力、战吼跨选择和播放中 Skip 后再出牌，
只剩“卡牌仍移动时调整视口”的精确人工门槛。详情见
[G9-C 执行记录](SelectionPresentationG9CExecution.md)。B 保持完成并默认
启用；C 未验收完成，D1／D2／E／F 未实施，G9 整体未封板。

2026-10-07 G9-B 已完成收口及默认启用：全部人工门槛获用户确认通过，
Native C++ 启动默认 true，规定生成／Editor 构建通过，一次聚焦 45/45 成功。
UE MCP 生产读回 Native C++ 默认、Blueprint 默认和实际 HUD 均为 true，
VM 初始 Idle／解锁／无反馈，运行时关闭回退保留。状态为
**G9-B COMPLETE / VALIDATED / NATIVE DEFAULT ENABLED**；G9 整体未封板。
G9-C 的进入条件已满足，C–F 尚未实施；当前详情见 [G9-B 收口](G9BClosure.md)，
以下 OPT-IN／默认关闭／待验说明均为各批执行历史。

2026-10-07 G9-B 收口：用户确认剩余三组组合验收全部完成，修订后的 G9-B
人工门槛均为 USER_REPORTED_PASS；既有构建／自动化证据有效。当前准备
独立默认启用批次，不再重复要求 B 人工验收。G9-C–F 未实施，G9 整体
未封板；[收口与默认启用记录](G9BClosure.md) 覆盖下文旧待验状态。

2026-10-07 验收更新：用户确认 `e62cdbd` 本批持牌拖放人工验收通过，
中文 A–E 项记为 USER_REPORTED_PASS；该扩展的人工待办关闭。构建及
55 项自动化证据复用；未重新执行 UE。原 G9 队尾、防重复结束和含旧结束
意图的强制选择清空时间线仍按对应清单记录，G9 保持 OPT-IN／NOT SEALED，
C++ 默认 false，不进入 C–F。详情见 [拖放验收结果](NativeCardDragRelease.md)。

Native 持牌拖动／区域释放（2026-10-07，基线 `7c73884`）：技能／能力
拖出当前 Hand 区域松开确认一次，区内松开继续跟随；单体攻击只抬升／
瞄准。最终规定生成与 Editor 构建通过（6.42 秒），一次聚焦 55 项通过（含
1 预期 R8 警告），实际视觉范围见 [本批证据](NativeCardDragRelease.md)。
默认仍关闭，不进入 C–F 或封板，下述绝不释放确认规则为历史。

真实鼠标复测暴露叶按钮捕获、重复捕获自清理、首帧空白命中缺口，最终
由正式指针卡牌转发原生按下回执、HUD 立即捕获且移动不重捕获。共享路由
和精确解绑已经实现；实际最终视觉范围及失败历史见本批文档。
最终生产 Native 窄场景通过：战吼区外释放、燃烧区内保留／右键归位及
区外出牌、打击仅瞄准后正常目标点击；完整拖放排队和视口变化等
在实现提交时为 USER ACTION REQUIRED，现已获用户人工确认通过。当时
代理运行实例 G9=true，用户本次未补运行配置；原 G9 其他门槛继续单独记录。

Native 点击／长按统一选牌（基线 `9c78655`）：按下时选中，松开不重复选择
或确认；规定生成／Editor 构建通过（17.97 秒），一次聚焦 50 项通过（含
1 预期 R8 警告）。当前普通指针与 G9 协议不变，实际长按视觉范围按
[本批证据](NativeCardPressSelection.md) 记录，不启用默认、不进入 C–F 或封板。

本批 Native 短按、按住移动后松开、取消和新的点击确认窄场景实际通过；
静止长按时长及忙碌／强制选择完整轨迹仍待复验，不扩大视觉通过声明。

第二回合连续出牌缺陷（基线 `6b0ab9c`）已修正：旧结束凭据在下一回合
精确追平／就绪时正式退役，后续播放不能重新激活。旧实现新增回归先复现
失败，修复后规定生成／Editor 构建通过、一次聚焦 54 项通过（含 1 预期
R8 警告）。第二／第三回合及无历史模式的连续出牌、队尾和防重均有自动化
证据，完整视觉时间线待本次实际记录或用户反馈。阶段仍为 OPT-IN／PARTIAL
PIE／USER ACTION REQUIRED／NOT SEALED；见 [修复证据](G9NextTurnInputFenceFix.md)。

本批生产 Native 第二／第三回合普通连续出牌实际通过，VM 恢复 Idle、输入
解锁且反馈为空；完整播放期间多牌排队／队尾录像仍需人工复验，不以普通
连续点击替代，不改变默认启用或阶段封板条件。

最新用户澄清（基线 `925aff2`）：攻击瞄准同样抑制其他手牌突出；结束回合
保留按钮之前的确认队列并排在其后，只阻止之后追加，继续防重复结束。
当前约定与最新中文复验步骤见 [输入修订](NativeInputHoverAndEndTurnRevision.md)。
下述取消队列的批次记录为历史，不再代表当前行为。

最新澄清已实现：规定工程生成与 Editor 构建通过，最终 5.85 秒；53 个
不同受影响测试均有有效通过证据，其中最终悬停命中调整的 8 项重跑通过。
实际 Native 打击瞄准抑制邻牌突出和取消恢复悬停通过；队列后结束回合、
重复点击完整阶段矩阵、强制选择清空完整轨迹仍待人工验收。默认关闭、
PARTIAL PIE／USER ACTION REQUIRED／NOT SEALED 状态不变。

以下为上一批 `925aff2` 的记录，其取消队列约定已被上述澄清取代：

2026-10-06 用户反馈上一清单 1／3／4／6／7 无问题，2／5 原标准通过。
当前新增范围为持牌时抑制其他悬停、结束回合取消未执行队列，以及防止
旧历史期间的重复点击连续结束未来回合。原人工反馈记录为用户反馈通过；
新增行为独立验收，不启用默认，也不进入 C–F。当前约定与中文清单：
[持牌悬停与结束回合修订](NativeInputHoverAndEndTurnRevision.md)。

本轮修订已实现：工程生成／Editor 构建通过，77 个不同的受影响测试在
初次与单项修复重跑后取得有效通过证据。Native 快速三次结束回合点击
仅推进一次的窄场景通过；持牌悬停、队列取消和完整阶段矩阵仍需新增人工
验收。G9 默认与 C–F／封板状态不变。

Native ordinary-card source/pointer extension (base `de75414`): **IMPLEMENTED /
BUILD PASS / AFFECTED AUTOMATION PASS / PARTIAL PIE / USER ACTION REQUIRED**.
CardPlayed prepares its actual first pose; Skill/Power/untargeted-Attack drafts
follow the mouse, right click restores the fan, and left click forwards Self/None
through existing Requests. Optional FIFO cosmetics preserve confirmed pointer
origins. All 69 distinct selected/added tests have valid passing evidence across
repaired runs. 原清单已获得用户人工通过反馈，新增规则的验收仍待完成。No default
activation or C–F/seal change. [Contract and evidence](NativePointerCardPresentation.md).

G9-B revision batches 2–4: Status front / Relic tail, confirmed input FIFO and
explicit simultaneous TurnEndDiscard are implemented; UE 5.8 Editor builds and
affected Automation gates PASS. Group evidence covers 94 distinct cases across
initial/repaired runs. Native PIE passed FIFO, EndTurn tail, simultaneous discard
and deferred relic reward; queued-mandatory clearing remains USER ACTION REQUIRED.
Native G9 is
OPT-IN / NOT SEALED; original C–F have not started. See
[actual evidence](G9BRevisionExecution.md).

Current forward G9-B scope is the user-approved [confirmed FIFO / relic tails /
turn-end discard amendment](QueuedCardPlayAndRelicTimingAmendment.md), based on
`fe80565`. One visual time line remains pending; the selection-only
contract below is historical. Default off / NOT SEALED; C–F are not started.

Native Hand architecture correction: **IMPLEMENTED / BUILD PASS / AFFECTED AUTOMATION PASS / FOCUSED PIE PASS**. Baseline is `5f7f4fc`, structure ownership `4237526`; the layout batch adds dedicated Hand Slot/Slate arrangement, exact-token geometry protection and tracked-receipt cancellation cleanup. Latest 55-case affected coverage passed across 53 initial successes (one expected warning) and two repaired R5 fixture recoveries. Earlier unaffected panel/frozen-face evidence is reused. Native MCP PIE covered play/draw, Selection handoff, viewport change, hover, playback stop/restart and same-HUD mid-draw/receipt-window Skip with fresh-card interaction. See [refactor evidence](NativeHandStructureRefactor.md). G9-B itself remains default off / PARTIAL PIE / NOT SEALED; its original enabled-input gates still require user action, and C–F remain gated.

This document records project progress, implementation history and durable phase decisions. Current implementation instructions are in the relevant phase documents and directory-level `AGENTS.md` files.

## Current State

- **Amended G9-B — IMPLEMENTED / AUTOMATED GATES PASS / PARTIAL PIE / USER ACTION REQUIRED / OPT-IN (2026-10-06).** Relic tail scheduling, confirmed-card FIFO and explicit simultaneous turn-end discard are committed in `6071c56`, `b105fb1`, `72a564a`. Builds and affected Automation pass. Production Native PIE proves automatic FIFO, queued EndTurn ordering, simultaneous discard and draw/shuffle before relic reward. Mandatory EndTurn isolation is observed; the full queued-mandatory clearing time line remains pending. C++ default stays false; the preserved user asset was tested with G9=true. Original C–F have not started. Authority: [revision execution](G9BRevisionExecution.md), [Native PIE receipt](G9BRevisionNativePIE.md). The earlier selection-only B implementation and repaired Hand regression are historical evidence in [original B execution](SelectionPresentationG9BExecution.md).

- **G9-A — COMPLETE / VALIDATED AT ITS SHADOW CHECKPOINT (2026-10-05).** Gameplay player-turn identity, separate EndTurn acceptance/execution evaluation, exact sealed card-target credentials and one HUD-owned buffered-input arbiter passed the Development Editor build and G9-A 6/6, affected G8-B 9/9 and FastInput 2/2 Automation. Authority and historical evidence: [G9-A execution](SelectionPresentationG9AExecution.md). Production activation now follows the separate G9-B gate; G9 as a whole is not sealed.

- **Ruined Citadel battle level — implemented, focused MCP PIE PASS (2026-09-10).**
  The user-supplied image is the battle backdrop in the new `L_Battle_RuinedCitadel`,
  now selected for both editor startup and game default. Native battle assembly is
  retained; template-only lights, fog, floor, PlayerStart and unused scene helpers
  were removed, with the required Native HUD input path preserved. See [level
  configuration and evidence](RuinedCitadelBattleLevel.md).

- **Awakened One monster animation — implemented, build PASS, focused Idle PIE PASS (2026-09-10).**
  The Native combatant Presentation widget now uses the authored Awakened One `Idle_2`, `Hit`
  and `Attack_1` sequences as imported Unreal textures. Enemy Attack playback is requested at
  the committed damage boundary when the enemy damages the player; the profile is Blueprint-
  tunable and remains Presentation-only. The focused visual check uses
  `L_Battle_RuinedCitadel`. See [Awakened One monster animation](AwakenedOneCharacterAnimation.md).

- **Enemy presentation/intent cluster layout — implemented, MCP PIE PASS (2026-09-11).**
  `WBP_BattleHUD_Native` now keeps the enemy presentation and intent in one Overlay; only the
  enemy instance is enlarged around its bottom-center pivot, leaving the player size unchanged.
  The unused legacy character brush widgets were removed from the Native Designer tree so the
  editor preview and PIE each render one image per combatant.
  See the layout amendment in [Awakened One monster animation](AwakenedOneCharacterAnimation.md).

- **Ironclad character animation — implemented, build PASS, Native PIE pending (2026-09-10).**
  The Native combatant Presentation widget now plays baked Idle/Hit frames from
  `UI/images/characters/ironclad`, plus Presentation-only attack lunge, Victory pulse and
  corpse-based Defeat. Timing, lunge, opacity and optional Blueprint frame overrides are exposed
  on the existing combatant Widget Blueprint. See [Ironclad character animation](IroncladCharacterAnimation.md)
  and [Validation](Validation.md). No Gameplay, record schema, Legacy UI or Spine runtime change.

- **Fan Hand / Attack Targeting — implemented, automated gates PASS, Native PIE pending (2026-09-10).** User-requested fan layout, raised/enlarged hover cards, gray/red single-enemy Attack arrow, mouse-right cancellation for ordinary selection and predicted Draw→Hand fan targets. Hand layout tuning is exposed to the Native HUD Blueprint. Imported the two requested local targeting textures. Scope, exact validation evidence and visual checklist: [Hand interaction](HandFanTargetingInteraction.md). Gameplay and G8 scheduling are unchanged.

- **G8 — COMPLETE / VALIDATED / SEALED (2026-09-12).** [G8-F seal](SelectionPresentationG8FSeal.md) is the final authority. DamageNumber-only detached cosmetics do not own readiness or trigger FastInput Skip. Played-card Presentation remains Blocking until the separately staged G9 work changes it.

- **Selection Presentation G0–G5 — COMPLETE / VALIDATED / SEALED (2026-09-09).** G0–G3 established the ownership/correlation/Controller protocol foundation. G4 introduced the generic SingleRecord transition engine; its isolated compatibility path failed visual PIE and remains historical. The coherent G4+G5 production migration activated persistent SelectionArea ownership and exact same-object transition consumption, passed automated gates, and passed the user-confirmed Native `L_BattleTest` PIE gate with no flashback, duplicate, ghost, clipping or stuck input. Authorities: `docs/SelectionPresentationG4Execution.md`, `docs/SelectionPresentationG5Execution.md`, `docs/Validation.md`.

- **Selection Presentation G6/G7 — COMPLETE / VALIDATED / SEALED.** Safe N-child Group playback preserves serial Gameplay and chronological reducer order. G7 cleanup is complete; do not restart G6/G7 from historical status text. Authorities: [G6 execution](SelectionPresentationG6Execution.md), [G7 seal amendment](SelectionPresentationG7SealAmendment.md).

- **Selection Presentation production repair — historical / superseded by sealed G0–G5 architecture.** The earlier shared-selection subclass, explicit confirmation and compatibility visual handoff work remains useful implementation history, but its standalone manual gate is no longer the current forward authority. Current production behavior is governed by the sealed Selection Presentation lifecycle and `docs/CardSelectionPresentationConstraints.md`.

- **Card Selection Refactor — implemented foundation retained.** Execute-time current-Hand capture, shared interactive boundary and explicit failure disposition remain the Gameplay-side selection authority. Selection Presentation G0–G8 is the sealed baseline; G9 follows its dedicated staged input/played-card contracts. Do not reopen the refactor solely because older checkpoint text described standalone manual acceptance as pending.

- **Automatic Card Descriptions — implemented / automated gates PASS / manual PIE pending (2026-09-08).** User-requested refactor; Effect-ordered localized Chinese descriptions are the default, with automatic Exhaust and per-effect preview arguments. Editor build and 18 focused tests passed; after Chinese status-name asset edits, the affected existing-assets test alone passed again. Scope and acceptance: `docs/AutomaticCardDescriptions.md`.

- UE5.8 C++ project and runtime module exist.
- Phases 1–6C and the Phase 6R test-module extraction are complete.
- UI-A0 and UI-A1 are complete.
- UI-A2A/A2B/A2C/A2D C++ committed-presentation work is sealed.
- **UI-A2E Unified Blueprint/UMG Playback & PIE Acceptance is complete, validated and sealed.**
- **UI-A2 Basic Committed Presentation is complete, validated and sealed.**
- **UI-A3 Deterministic Immediate Preview is complete, validated and sealed.** Final status authority: `docs/Phase6UIA3Seal.md`.
- **Phase 6UI-A Playable Battle UI is complete, validated and sealed.**
- **Phase 7 Relics 7A–7F are complete, validated and sealed.** Current status authority is summarized in `docs/CODEX_GOAL_CHECKPOINT.md`; individual evidence remains in the dedicated Phase 7 implementation/validation documents.
- **Phase 8 Combo Architecture Validation is design-refined and DEFERRED. It is not a blocker for Card Expansion.** Authority: `docs/Phase8ComboArchitectureDesign.md`.
- **Card Upgrade STS-Style Refactor is COMPLETE / VALIDATED / SEALED.** Authority: `docs/CardUpgradeSTSStyleRefactor.md`. The former `FCardUpgradeConfig` foundation is historical and superseded.
- **Card Face Visual Style (CFV) is COMPLETE / USER-ACCEPTED / SEALED.** Authority: `docs/CardFaceVisualStyleImplementation.md`. The sealed model uses orthogonal CardType / CardRarity / CardColor / Upgrade State metadata, a narrow `UCardFaceStyleSet` Presentation configuration asset, Red-only production authoring for this slice, and incremental future color authoring for confirmed multi-class expansion.
- **Production Card Expansion is ACTIVE.** Wave 1A, Wave 1B, Wave 1C-A and Wave 1C-B are COMPLETE / VALIDATED / SEALED. Wave 1C-C0 — Select-Exhaust Generalization is COMPLETE / VALIDATED / SEALED (`docs/CardExpansionWave1CC0Execution.md`). Wave 1C-C1 Hand→DrawPileTop / Warcry was merged to `main` by PR #18 (`ffbc164905a875bea5c9ab3dfe0a07df5068b8cc`); its 2026-10-10 independent closure passed Build, focused Automation and Base/Upgraded Native PIE, then received explicit final user acceptance (`docs/CardExpansionWave1CC1Closure.md`). C1 is COMPLETE / VALIDATED / SEALED. The former True Grit C1 plan is superseded and inactive.

## Phase 1 — Minimal Combat Loop

Status: **COMPLETE / PIE validated**

Implemented HP, Block, Energy, turn flow, enemy attacks, victory/defeat and command rejection after battle end.

## Phase 2 — BattleActionQueue

Status: **COMPLETE / PIE validated**

Implemented queued Damage/Block, explicit `Finish()`, deterministic front/back ordering, one final QueueEmpty and enemy-turn progression only after the queue drains.

Durable decisions:

- one authoritative action executes at a time;
- actions may schedule dependencies but never advance the queue;
- dependent batches required for one logical chain are inserted before the current action finishes.

## Phase 3 — Deck System

Status: **COMPLETE / PIE validated; draw orchestration amended by Phase 7C bulk-draw semantics**

Implemented Draw, Hand, Discard and Exhaust zones; deterministic Fisher–Yates shuffle with battle-scoped `FRandomStream`; stable runtime card identity; and queued draw/shuffle continuation.

Durable decisions after the Phase 7C amendment:

- DeckRuntime owns pile truth;
- DrawPile end is top;
- `UDrawCardsAction(N)` owns one bulk Draw-N request and `RemainingDraws`;
- `UDrawCardAction` is the atomic one-card DrawPile→Hand mutation only;
- bulk draw plans queued `DrawCardAction(s) → ShuffleDeckAction → DrawCardsAction(Remaining)` when the current DrawPile cannot satisfy the request;
- a fresh `Draw=0 / Discard=0` bulk request ends without a shuffle;
- a previously planned ShuffleAction may later commit with `MovedCardCount=0` after available DrawPile cards were consumed;
- draw never synchronously shuffles;
- initial battle RNG is consumed across deterministic non-empty shuffles.

## Phase 4 — Data-Driven Cards

Status: **COMPLETE / PIE validated**

Implemented `UCardData`, `UCardInstance`, reusable effects, PlayArea lifecycle, Energy spending/rejection and the Pommel Strike `PlayCard → Damage → Draw → FinishCardPlay` chain.

Durable decisions:

- definition subobjects are immutable;
- effects capture intent, not future resolved values;
- runtime card object is Gameplay identity and RuntimeId is stable presentation/debug identity;
- cleanup resolves destination at Execute-time;
- invalid actions fail soft and finish.

## Phase 5 — Modifier Framework and Status System

Status: **COMPLETE**

Slices:

- 5A Status Runtime + ApplyStatusAction — complete.
- 5B1 Damage Spec + flat add + Strength — complete.
- 5B2 Damage Ratio + Weak + Vulnerable — complete.
- 5C Block Spec + Dexterity + Frailty — complete.
- 5R Automation regression gate — complete.

Durable decisions:

- StatusData is immutable; StatusInstance owns runtime Amount/RuntimeSequence/Owner;
- reapplication preserves sequence; exact-instance lifecycle reduction uses ReduceStatusAction;
- Damage and Block use typed Execute-time specs/pipelines;
- modifier order is `Phase → Priority → RuntimeSequence → LocalModifierIndex`;
- each integer ratio modifier floors before the next modifier.

## Phase 6 — Battle Events and Triggers

Status: **COMPLETE for defined Phase 6 scope; DeckShuffled producer semantics amended by Phase 7C bulk draw**

Slices:

- 6A TurnEnd Trigger vertical slice — complete.
- 6B battle turn wiring — complete.
- 6C DeckShuffled Event — complete.
- 6R regression gate and Editor-only test-module extraction — complete.

Durable decisions:

- Events are committed facts; Triggers are read-only Action builders;
- trigger eligibility is snapshot-based and Actions validate live state;
- trigger order is `Priority → RuntimeSequence → LocalTriggerIndex` for the sealed Status-era ordering domain;
- Phase 7B extended Status/Relic sources while preserving the same relative RuntimeSequence ordering;
- reaction batches insert atomically with nested depth-first semantics;
- queue faults enter only at safe points;
- QueueEmpty is non-reentrant;
- player/enemy TurnEnded timing and hand cleanup are Gameplay semantics;
- DeckShuffled emits after a committed gameplay ShuffleAction and before the remaining bulk-draw continuation;
- a legitimately pre-planned zero-card ShuffleAction may emit DeckShuffled with `MovedCardCount=0`;
- a fresh exhausted bulk draw does not create a shuffle;
- initial setup shuffle is not a DeckShuffled Gameplay event;
- Automation-only sources live in the Editor-only test module.

## Phase 6UI-A — Playable Battle UI

Status: **COMPLETE / VALIDATED / SEALED**

### UI-A0 — Playable Gameplay Boundary

Status: **COMPLETE**

Implemented authoritative turn/Hand lifecycle, formal Query/Request APIs, coherent `(BattleId, StateRevision)` snapshots, non-reentrant Ready publication, committed Enemy Intent and public legal-target selection.

### UI-A1 — Operable Battle HUD

Status: **COMPLETE / manual PIE validated**

Implemented the concrete HUD and formal Enemy/Self-target interaction. Defend resolves through selection of the highlighted Player presentation.

### UI-A2 — Basic Committed Presentation

Status: **COMPLETE / VALIDATED / SEALED**

- A2A committed-presentation infrastructure — C++ validated.
- A2B Damage + Block — C++ validated.
- A2C Card + Energy + Zone + Shuffle — C++ validated.
- A2D Status + Terminal — C++/Automation sealed.
- A2E unified Blueprint/UMG playback and PIE — **COMPLETE / VALIDATED / SEALED**.
- A2N Native HUD ownership migration — **R0-R13 COMPLETE / VALIDATED; R14-A COMPLETE / VALIDATED; R14-B NOT REQUIRED / NOT AUTHORIZED**. R12 cut production `L_BattleTest` over to `WBP_BattleHUD_Native` in isolated commit `de788c5`, then passed cutover-head WBP, A2D5 6/6, Phase6R 100/100, clean Shipping and production-map manual PIE Gates. Native HUD is the production default; Legacy HUD/Card/Status assets remain retained. The deprecated Legacy assets were later relocated, without deletion or runtime reactivation, to `/Game/SlayTheSpireDemo/UI/Out/Legacy/`. R13-M1 completed the post-cutover Native-only dependency stabilization change `fe7fe4e`, retained zero production Legacy HUD/Card/Status dependencies, and passed its formal stabilization gates. R14-A then removed confirmed-unreferenced Native C++ helpers and zero-reference Blueprint migration residue; `WBP_BattleCard_Native`, `WBP_BattleStatus_Native`, and `WBP_BattleHUD_Native` passed compile/save/reopen, focused R4/R9 and R13 asset reference Automation, Editor Build, and production-map PIE smoke. Commit `8a609659ba138c922fe64bbfd08bca44b05ca8d6` is the Native Blueprint residue cleanup. `L_BattleTest_Native` is intentionally retained as a non-production migration/regression map. R14-B remains a separately authorized destructive Legacy removal boundary. See `docs/R13NativeHUDStabilization.md` and `docs/R14ASafeCleanupValidation.md`.

The sealed C++ path includes immutable Records/Envelopes, exact frozen snapshots, explicit optional RecordWriter propagation, bounded FIFO delivery/backlog, PlaybackToken fail-safety, exact Status identity and formal terminal/fault history.

Read:

- `docs/Phase6UIA2Implementation.md`
- `docs/Phase6UIA2DImplementation.md`
- `docs/Phase6UIA2D5SourceReview.md`
- `docs/Phase6UIA2EImplementation.md`
- `docs/UIA2ERemainingSteps.zh-CN.md` — historical A2E execution record; not a current pending-work list
- `docs/Phase6UIA2NNativeHUDRefactor.md`

### UI-A3 — Deterministic Immediate Preview

Status: **COMPLETE / VALIDATED / SEALED**

Final status authority: `docs/Phase6UIA3Seal.md`.

- A3-1 Dynamic Text — **COMPLETE / VALIDATED / SEALED**.
- A3-2 Target-Specific Current-State Preview — **COMPLETE / VALIDATED / SEALED**.
- A3-3 Energy + Target-Aware Legality — **COMPLETE / VALIDATED / SEALED**.
- A3-4 ViewModel Transient Preview Lifecycle — **COMPLETE / REVALIDATED / SEALED**.
- A3-5 Native card-face Preview + combined A2/A3 PIE — **COMPLETE / VALIDATED / SEALED**.
- A3-5 RichText per-value comparison styling — **COMPLETE / VALIDATED / SEALED**.

Locked boundary:

```text
A3 = pre-commit read-only current-state supported Operation values
A2 = post-commit playback of immutable committed facts
```

First-version target-specific Preview covers current Damage, Self Block, Energy and legality without predicting final HP, Trigger/Relic reactions, draw/shuffle outcomes or terminal state.

Final acceptance includes restored production `CardPlayed` animation, Preview-only notification ownership, target-specific Native card-face Preview, and RichText comparison styling that colors only the affected numeric semantic value. Strength-modified Damage was manually confirmed in PIE; Dexterity/Frailty Block RichText is covered by passing focused Automation because no playable Dexterity-granting card currently exists.

Read:

- `docs/Phase6UIA3Implementation.md` — historical implementation plan and durable A3 contracts
- `docs/Phase6UIA3CardFacePreviewAmendment.md` — final A3-5 UX/ownership amendment
- `docs/Phase6UIA3Seal.md` — final acceptance/status authority

## Phase 7 — Relics

Status: **7A–7F COMPLETE / VALIDATED / SEALED**

Current summary authority: `docs/CODEX_GOAL_CHECKPOINT.md`.

The Phase 7 design and all implemented slices are sealed. Relics remain their own immutable definition + mutable runtime-instance model and are not disguised as Statuses.

### 7A — Relic Runtime

`URelicData`, `URelicInstance`, `URelicContainer`, explicit `ABattleManager` ownership/setup, ordered configured starting Relics and deterministic runtime sequence lifecycle were established and validated.

### 7B — Status + Relic Trigger Sources

`FTriggerRuntimeSource` and the source-neutral Trigger boundary allow Status and Relic trigger definitions to coexist. Existing Status/Relic deterministic ordering remains based on `Priority → RuntimeSequence → LocalTriggerIndex`; no persistent Trigger Registry exists.

### 7C — Sundial + GainEnergyAction

Positive Energy mutation, `UGainEnergyAction`, runtime Relic counter, Sundial trigger/counter behavior and corrected bulk Draw-N semantics were validated. `UDrawCardEffect(DrawCount=N)` builds one `UDrawCardsAction(N)`, while `UDrawCardAction` remains the atomic one-card mutation.

The sealed bulk-draw ordering pattern is:

```text
DrawCardsAction
→ queues Draw / Shuffle / RemainingDraw continuation batch at Queue front

ShuffleDeckAction
→ commit Shuffle
→ Dispatch DeckShuffled

Dispatcher reactions
→ insert ahead of RemainingDraw
```

Therefore:

```text
Shuffle
→ reactions
→ remaining draw continuation
```

This ordering is a durable precedent for later typed resolution-local authored continuations.

### 7D — Relic Read / Frozen / Native UI

Relic read/frozen presentation and Native HUD integration are complete, validated and sealed. Presentation remains read-only with respect to Gameplay authority.

### 7E — Relic Reaction Composition

Generic Relic Effect composition, fail-closed reaction construction, dependent Action insertion, presentation writer propagation and live membership validation are complete, validated and sealed.

### 7F — Relic Counter Metadata Unification

Relic count threshold metadata uses the CountTrigger as the authored threshold authority; production Sundial counter metadata/assets were migrated and validated. 7F is complete, validated and sealed.

Initial battle setup shuffle remains excluded from `DeckShuffled` Gameplay events. A3 does not predict Relic reactions.

## Phase 8 — Combo Architecture Validation

Status: **DESIGN REFINED / DEFERRED / NOT A BLOCKER FOR CARD EXPANSION**

Authority: `docs/Phase8ComboArchitectureDesign.md`.

Phase 8 design and existing Production PIE evidence are retained, but implementation is postponed.

When resumed, Automation uses an authored transient Draw-2 card definition rather than depending on production Pommel Strike content:

```text
Transient UCardData
→ generic Effects including UDrawCardEffect(DrawCount=2)
→ real PlayCard / Action path
→ real Shuffle
→ DeckShuffled Event
→ Sundial reaction
→ remaining draw continuation
```

The already-observed production Pommel Strike Draw-2 scenario remains separate sticky PIE evidence.

Phase 8 may be resumed later as an integration gate after card architecture has expanded.

## Card Expansion / Upgrade Foundation

Status: **UPGRADE REFACTOR COMPLETE / VALIDATED / SEALED; WAVE 1A/1B/1C-A/1C-B/C0/C1/1D COMPLETE / VALIDATED / SEALED**

Upgrade authority: `docs/CardUpgradeSTSStyleRefactor.md`. `docs/CardUpgradeFoundationDesign.md` and the former `FCardUpgradeConfig` implementation are historical context, not current implementation instructions.

Card-expansion authority chain:

- `docs/IroncladCardArchitecturePlan.md`
- `docs/IroncladCardArchitecturePlanWave1Amendment.md`
- `docs/CardExpansionWave1AExhaustFactSurface.md` — Wave 1A (sealed)
- `docs/CardExpansionWave1BTargetedExhaustPrimitive.md` — Wave 1B (sealed)
- `docs/CardExpansionWave1CSelectionPrimitive.md` — Wave 1C-A / 1C-B (complete / validated / sealed; merged to `main` by PR #16)
- `docs/CardExpansionWave1CC0Execution.md` — Wave 1C-C0 final seal record
- `docs/CardExpansionWave1CC1WarcryHandToDrawPileTopPlan.md` + amendments — historical C1 design authority; implementation merged by PR #18
- `docs/CardExpansionWave1CC1Closure.md` — current independent C1 validation and final receipt status
- `docs/CardExpansionWave1DReactiveExhaustPowers.md` — Wave 1D 六步已完成；第 6 步补齐鼠标和连续动画检查，封板记录见 `docs/references/wave1d/step6/README.md`

The sealed ordinary-card model is one immutable `UCardData`, one `Effects[]` composition, typed Base/Upgraded values and the sole runtime `bUpgraded` bit. Upgrade names/colors remain presentation formatting of frozen state. Do not reopen this model for Card Expansion or restore the former upgrade configuration fields. Repeatable upgrade remains outside this sealed ordinary-card scope.

Phase 8 is not a prerequisite for Card Expansion. Production Card Expansion has sealed Wave 1A, Wave 1B, Wave 1C-A, Wave 1C-B, Wave 1C-C0, Wave 1C-C1 and Wave 1D. C1 moved the exact Hand→DrawPileTop / post-Draw current-Hand selection capability forward and was merged to `main` by PR #18 (`ffbc164905a875bea5c9ab3dfe0a07df5068b8cc`). The original True Grit C1 plan is superseded. True Grit is existing production content using GainBlock and generalized Select-Exhaust, with a successful production PIE record in `docs/SelectionPresentationG9D1Execution.md`. The independent 2026-10-10 C1 Build, focused Automation, Native PIE and final user receipt establish COMPLETE / VALIDATED / SEALED for Warcry.

2026-11-13 Wave 1D 已由 `b79a60f` 封板。后续独立内容批岿然不动已完成：复用 `UGainBlockCardEffect` 和 `Exhaust` 去向，资产校验／重载与生产 MCP PIE 通过，当前共有 13 张 CardData。现有卡牌数值保持不变；Card Trigger Source Expansion、Sentinel、多敌与 Phase 8 继续按各自独立范围安排。

## Card Face Visual Style

Status: **COMPLETE / USER-ACCEPTED / SEALED**

Authority: `docs/CardFaceVisualStyleImplementation.md`.

Execution / acceptance evidence:

- `docs/CFV1Validation.md`
- `docs/CFV2CardFaceShellExecution.md`
- `docs/CFV3StyleSetResolverExecution.md`
- `docs/CFV4ProductionStyleSetExecution.md`
- `docs/CFV5VisualAcceptance.md`

The sealed CFV model keeps `CardType`, `CardRarity`, `CardColor` and Upgrade State orthogonal. `CardColor` is semantic card metadata rather than character identity; Rarity remains shared across colors/classes; `CardType` derives a Presentation-only Attack/Skill/Power visual shape. The Native card consumes frozen metadata through the pure resolver and narrow `UCardFaceStyleSet` Presentation configuration asset.

Current Red production authoring is accepted. Future card content must consume this sealed metadata / resolver / StyleSet / Widget contract. Additional CardColor assets may be authored incrementally when real multi-class content requires them; normal card expansion does not reopen CFV architecture or rerun sealed CFV gates unless those contracts actually change.

## Card Trigger Source Expansion

Status: **DESIGN DRAFT / FUTURE INDEPENDENT FOUNDATION SLICE / IMPLEMENTATION NOT AUTHORIZED**

Authority: `docs/CardTriggerSourceExpansionDesign.md`.

This slice must be implemented independently before Sentinel/Card-trigger consumers. It adds a typed Card trigger-source provider and a deterministic comparison key while preserving sealed Status/Relic ordering. The former Phase-8 prerequisite has been superseded by the current Card Expansion ordering amendment; removing that prerequisite does not authorize this slice.

## Phase 6UI-B — Advanced UX / Tooling

Status: **PLANNED LATER / CARD FOUNDATION AS APPLICABLE**

Advanced preview, Keyword/CardText presentation, developer overlay, presentation timeline tooling, controller/accessibility work and responsive layout belong here unless required earlier for basic playability or diagnosis.

## Presentation Polish

Status: **PLANNED LAST**

Drag/drop, fast-play shortcuts, final hand layout, target arrows, animation refinement, VFX/SFX and speed/skip polish remain non-authoritative Presentation work.
