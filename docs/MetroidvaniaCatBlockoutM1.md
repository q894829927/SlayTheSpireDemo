# B 猫角色 M1：比例草模

2026-11-03 历史状态更正：用户以“完全不像呀”否决 V1 造型，记为 **USER_REPORTED_FAIL**。
V2 修订随后由用户取消，未验收、未提交；下文是 V1 当时的技术记录，不能作为当前外观通过证据。
当前用户提供的模型与检查结果见 [Tripo 静态检查](MetroidvaniaCatTripoInspection.md)。

日期：2026-11-02。状态：**M1 静态比例草模已制作、保存并重开验证通过；造型待用户确认，未封板**。

## 1. 范围与依据

本批承接用户选定的 Cat-B／M0，从已定的猫脸、身体比例和服装结构制作可检查的静态比例草模。
造型、尺寸及部件合同以 [MetroidvaniaCatCharacterSpecification.md](MetroidvaniaCatCharacterSpecification.md) 为准；
本文只记录 M1 的实施范围、实际结果与验收，不修改 M0 规格。
参考来源见 [B 猫参考记录](references/metroidvania/cat-b/README.md)。

已通过 Blender MCP 实际创建独立场景 `CatB_M1_Blockout`，交付
[CatB_M1_Blockout.blend](../Content/SlayTheSpireDemo/Metroidvania/Characters/CatB/Source/CatB_M1_Blockout.blend)、
六张实际模型渲染和测量／切换报告。没有使用桌面控制；原 Blender 场景的对象及变换保持，
导出的 `.blend` 只包含项目场景及其依赖。

本批制作自然 A Pose 的静态草模。完整拓扑整理、UV／贴图、骨架蒙皮、动作、FBX 导出校准、
UE 骨骼网格导入和游戏内换装属于后续工作；不替换现有 3C-A 角色、地图、胶囊或 Gameplay。

## 2. 比例与识别目标

Blender 5.2.3 LTS 场景使用 Metric、`scale_length=1`，一单位为一米，下表换算为厘米。
鞋底接地面为基准，模型 +Z 向上、-Y 朝前；UE 目标 +X 朝前的导出转换尚未校准。
实际值来自原生重开已保存文件后的几何检查，报告为
[validation.json](references/metroidvania/cat-b/m1-blockout/validation.json)。

| 项目 | 已定规格 | M1 实际值／结果 |
|---|---|---|
| 鞋底至耳尖 | 174 cm | 174.511 cm，通过本轮 ±1.5 cm 检查 |
| 鞋底至头顶 | 约 160 cm | 159.9405 cm，通过本轮 ±2 cm 检查 |
| 头身比例 | 约 5.75 头身，头高不含耳 | 5.73456，通过本轮 ±0.35 检查 |
| 基础肩宽 | 约 44–48 cm | 肩／袖接合体块宽 47.4 cm，通过 |
| 含肩甲肩部静态外宽 | 不超过 60 cm；不把 A Pose 展开的手臂或武器算成肩宽 | 同一接合体块加右肩甲宽 52.7126 cm，通过 |
| 共用腰带中心 | 离地约 90 cm | 腰带扣中心 90.2 cm，通过本轮 ±1 cm 检查 |
| 尾巴 | 约 70 cm，灰色主体、浅色尾尖 | 控制中心折线约 70 cm，通过本轮 ±0.1 cm 检查 |
| 单手剑 | 总长约 85 cm，剑刃约 65 cm；右掌握点一致 | 刃尖至柄尾 85 cm，通过本轮 ±0.1 cm 检查；本轮未单独报告刃长测值 |
| 猫脸与轮廓 | 短吻、猫鼻、直立尖耳、黄绿色眼睛、颊毛和少量成组毛束 | 已制作头脸体块与分色、眼鼻和耳朵；造型认可待用户反馈 |

测量方法与本轮近似值容差见 [validate_cat_b_blockout.py](../tools/validate_cat_b_blockout.py)，不改变 M0 的制作目标。
耳尖高度使用包含耳部倒角的实际求值包围盒与鞋底边界；头身比使用不含耳的头部高度。
肩宽测量肩／袖接口，不采用 A Pose 的双手跨度。
尾巴长度是六组截面中心连成的折线，不是细分后尾巴表面的弧长；
剑长是在武器父空间、展示旋转前测得的刃尖至柄尾跨度。

严格侧面应先看清耳、短吻、胸腰、腿、剑和尾巴，再比较三分之四视角。
M1 可用干净的大色块和体块表达造型，不将草模材质当成完整纹理、最终毛皮或金属效果。
现有 UE 胶囊半径 34 cm、半高 88 cm 只是比例参照；静态尺寸接近胶囊不等于已通过碰撞适配或移动验收。

## 3. 两上衣与共用部件

| 部件 | 本轮草模应体现的结构 | M1 实际结果 |
|---|---|---|
| `Top_01_Jacket` | 藏蓝收腰短夹克、浅米色内衫、立领、卷袖及少量旧金边线 | 已制作，集合 `03_Top_01_Jacket`；与 02 互斥检查通过 |
| `Top_02_Vest` | 浅米色卷袖衬衣、灰橄榄短马甲、低领或短 V 领；袖部体积及大色块与 01 有区别 | 已制作，集合 `04_Top_02_Vest`；与 01 互斥检查通过 |
| `Bottom_Common` | 一套深灰棕长裤、棕色腰带和小腰包；两上衣共用腰线 | 已制作；四种切换状态中的对象身份、数据身份及变换不变 |
| `Boots_Common` | 同一套深棕靴、鞋底接地点和踝部尺寸 | 已制作，与裤装共用检查通过 |
| `Gloves_Common`／手掌 | 共用护腕与露指手套，手掌、拇指及握剑关系可读 | 已制作静态手掌、手指／护腕体块；不是已蒙皮握剑手 |
| `Scarf_Common` | 独立暗酒红短围巾与两条短尾，两上衣共用 | 已制作静态分件，无布料或骨骼模拟 |
| `ShoulderArmor_R` | 仅一块右肩甲，独立开关；左肩没有复制件，上衣本身保留完整肩袖 | 集合 `05_ShoulderArmor_R_Detachable`；两上衣分别装上／卸下检查通过 |
| `Sword_01` | 独立直剑、银钢剑身、旧金护手、棕色缠柄 | 已制作，集合 `06_Sword_01`；总长测量通过 |
| 身体、头耳与尾巴 | 可识别的独立分件，保留共用身体与统一尾根 | 集合 `01_Base_Body`；头脸体积已融合，身体／头耳／尾巴保持可识别分件 |

静态切换应只改变上衣的显示状态；两款上衣不同时穿着，不通过换身体、复制裤靴或更换姿势制造差异。
两上衣使用同一腰线、手臂／护腕接口和尾根开口，袖口及裤腰按规格预留约 2–3 cm 搭接。
在两种上衣下分别显示／隐藏右肩甲，检查是否留下缺口或肩甲残影。
这些只验证静态分件，不证明后续蒙皮、弯曲姿势、动画共用或运行时换装已经实现。

## 4. 本轮验证与证据

### 静态技术检查

| 检查项 | 通过条件 | 实际状态 |
|---|---|---|
| 实际制作与保存 | Blender MCP 实际创建独立场景，Blender 成功保存 `.blend`；记录真实路径 | 通过；项目场景库写出后，以独立后台 Blender 原生 `save_as_mainfile` 整理为普通 `.blend`，再次重开验证 |
| 尺寸与轴向 | 记录厘米尺度、鞋底零点及实际几何测量，逐项核对第 2 节 | 通过；实际值和定义见第 2 节及最终 `validation.json` |
| 部件归属 | 身体、两上衣、共用裤靴、右肩甲、剑等在对象／集合中可辨认 | 通过；六个模型部件集合可识别，实际场景清单已保存 |
| 静态换上衣 | 同一身体切换 01／02，裤靴及共用件不变，上衣互斥 | 通过；四种状态均验证共享对象身份、数据及变换不变 |
| 单右肩甲 | 01／02 分别装上与卸下肩甲；仅右侧存在，无依赖删掉袖子制造的缺口 | 独立切换检查通过；卸甲造型和静态间隙仍由用户查看实际预览 |
| 预览完整性 | 保存实际模型的正面、严格侧面及三分之四预览，能比较两上衣 | 通过；六张最终模型 EEVEE 渲染，均为 900×1000 PNG |
| 工作区保护 | 不改现有 UE 角色／地图／玩法；新场景及输出范围清楚，不覆盖无关用户内容 | 通过；实际 MCP 核对原 `Scene` 中 Camera／Cube／Light 类型及变换、原文件路径均保持；导出文件不含原场景对象 |

本轮未改变 UE C++ 或 UE 资产装配合同，不因 Blender 草模制作重跑既有 UE 构建、Automation 或 PIE。
模型参数或静态截图不计作蒙皮、动画、运行性能和游戏内效果的通过证据。

### 用户造型检查

状态：**USER ACTION REQUIRED：实际草模与六张预览已生成，比例和造型待用户查看；当前尚无草模验收回执**。

| 操作步骤 | 预期现象与通过条件 | 结果 |
|---|---|---|
| 对照选定 B 图查看草模正面与严格侧面 | 猫脸身份、耳／短吻轮廓、成年剑士气质和四肢比例符合方向 | 预览已提供，待用户反馈 |
| 对照两款上衣预览并缩小查看 | 01 藏蓝夹克与 02 浅衫／橄榄马甲可清楚区分，身体及共用裤靴一致 | 预览已提供，待用户反馈 |
| 查看两上衣各自装上／卸下右肩甲的效果 | 只有右肩甲，部件独立；卸下后肩袖完整，尾根与腰线关系一致 | 预览已提供，待用户反馈 |

### 最短打开与切换步骤

1. 在 Blender 打开本文的 `CatB_M1_Blockout.blend`，选择场景 `CatB_M1_Blockout`。默认是上衣 01、右肩甲开启。
2. 在 Outliner 的 View Layer 模式展开 `CatB_M1_Model`。用集合的 **Exclude from View Layer** 勾选框切换：`03_Top_01_Jacket` 与 `04_Top_02_Vest` 只能包含一套。
3. 对 `05_ShoulderArmor_R_Detachable` 独立切换同一勾选框；`exclude=false` 显示，`exclude=true` 排除。共用身体和裤靴集合保持包含。

这里使用的是 **Layer Collection 的 `exclude`**。最终文件三组服装集合的 `hide_render` 均为 false，
一次集合包含／排除操作同时控制视口和渲染；两款上衣不能同时开启。

## 5. 实际交付记录

| 交付物／证据 | 实际结果 |
|---|---|
| 源文件 | [CatB_M1_Blockout.blend](../Content/SlayTheSpireDemo/Metroidvania/Characters/CatB/Source/CatB_M1_Blockout.blend)，只含项目场景及依赖，已原生保存并重新打开 |
| 制作与调用源码 | [build_cat_b_blockout.py](../tools/build_cat_b_blockout.py)、[blender_mcp_call.py](../tools/blender_mcp_call.py) |
| 静态验证源码 | [validate_cat_b_blockout.py](../tools/validate_cat_b_blockout.py)；独立后台重开最终文件、验证四状态并渲染，没有重写原用户场景 |
| 最终几何／切换报告 | [validation.json](references/metroidvania/cat-b/m1-blockout/validation.json)：`passed=true`，网格坐标有限、无骨架／动画、未导入 UE |
| 场景清单 | [measurements.json](references/metroidvania/cat-b/m1-blockout/measurements.json)：121 个场景对象、96 个网格对象，包含两套上衣及展示对象；不是游戏三角面预算统计 |
| 原现场保护 | [live-preservation.json](references/metroidvania/cat-b/m1-blockout/live-preservation.json)：原 `Scene` 的 Camera／Cube／Light 及矩阵与 Before 一致，原文件路径为空且未改；当前 3D 视图可用并显示新场景 |
| 实际 MCP 调用 | `Saved/CatB_M1_Build.mcp.json`、`Saved/CatB_M1_FirstLook.json` 等保留创建及查看结果；最终成品以本表最终验证报告与渲染为准 |

最终 `.blend` 的 SHA-256：`41cefb7865c702b34079d4391e1e374e3cbfec4728b562cff959f0d055739147`。
原生后台重开以 `--python-exit-code 1` 执行检查，没有 `Library file` 警告；
导出文件未带入原默认 Scene 的三个对象，实际实时 Blender 中仍保留这些原对象。

四种已验证的静态状态如下；同一共享身体／裤靴的对象身份、网格数据身份与变换均保持：

| 上衣 | 右肩甲 | 当前可见网格对象数 | 实际预览 |
|---|---|---|---|
| 01 | 开启 | 85 | [上衣 01／装甲](references/metroidvania/cat-b/m1-blockout/top01-armor-on.png) |
| 01 | 关闭 | 84 | [上衣 01／卸甲](references/metroidvania/cat-b/m1-blockout/top01-armor-off.png) |
| 02 | 开启 | 87 | [上衣 02／装甲](references/metroidvania/cat-b/m1-blockout/top02-armor-on.png) |
| 02 | 关闭 | 86 | [上衣 02／卸甲](references/metroidvania/cat-b/m1-blockout/top02-armor-off.png) |

另有最终模型的 [正面](references/metroidvania/cat-b/m1-blockout/front.png) 与
[严格侧面](references/metroidvania/cat-b/m1-blockout/profile.png)。六张均为实际静态几何渲染，
不将参考概念图、MCP 查看截图或测量通过当成用户对最终造型的认可。

## 6. 阶段边界与后续

M1 只交付比例与静态分件草模，不把它写成完整静态成品、带骨骼角色或已接入 UE 的可玩资产。
20k–35k 三角面的制作预算属于后续完整游戏网格目标；M1 若统计面数，须标明草模对象范围和修改器口径。
没有蒙皮、动作、FBX、运行时换装或 Cat-B 的 UE／打包／Shipping 验证证据。
后续按用户对实际草模的反馈决定比例修订及完整静态模型工作；本轮不自动进入骨骼、动画或 UE 接入。
