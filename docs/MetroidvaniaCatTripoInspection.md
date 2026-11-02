# Cat-B Tripo GLB 静态检查

日期：2026-11-03。状态：**静态导入与诊断渲染已完成并保留历史；用户已停止该源的后续修整，改找免费现成角色，不再等待采用或造型回执。未绑定、未做姿势变形测试、未接入 UE。**

## 1. 输入与实际执行

用户取消继续草模修订，改为提供 `anthropomorphic cat 3d model.glb` 检查外观问题。
V1 草模已收到“完全不像呀”的回执，造型为 `USER_REPORTED_FAIL`；其数值与静态技术证据保留。
V2 修订由用户取消，未验收、未提交，保留源文件及旧场景，不继续制作。

本批通过 Blender MCP 实际导入独立场景 `CatB_Tripo_Inspection`，随后以隔离后台 Blender 原生重开并渲染。
原三个场景 `Scene`、`CatB_M1_Blockout`、`CatB_M1_Blockout_v2` 的对象与变换、原当前文件路径均保持。
检查未修改输入字节，也没有修网格或写回源材质。

项目内保留相同字节的 [CatB_Tripo_Original.glb](../Content/SlayTheSpireDemo/Metroidvania/Characters/CatB/Source/Tripo/CatB_Tripo_Original.glb)，
SHA-256：`c2d5109ed4ded4978ef6689dc65201a77543c25bd5bf912fd01e9f2607b248df`。
检查工作场景位于本地 `Saved/CatB_Tripo_Inspection.blend`，不是已修复成品，也不纳入项目提交。
检查源码为 [inspect_cat_b_tripo.py](../tools/inspect_cat_b_tripo.py)。
文件元数据只记录生成器 `Tripo`，没有 H 算法版本标记；“H2.5”仅为用户描述，不能从当前生成面板反推此文件的生成版本。

## 2. 文件与几何事实

| 检查项 | 实际结果及边界 |
|---|---|
| 容器与大小 | GLB 2，9,283,156 字节，无外部贴图依赖 |
| 几何 | 一个 mesh／primitive、一个材质，56,199 顶点，100,610 三角面；不是已整理的游戏低模 |
| 退化面 | 两个零面积三角面，已定位但未修复；无越界索引 |
| 数据 | POSITION／UV／NORMAL 坐标有限，法线长度接近 1；不证明法线方向、表面或外观质量通过 |
| 尺度 | Blender 导入总高 1 m，是源归一化尺度；未校准规格的 174 cm 目标或 UE 胶囊 |
| 贴图 | 三张嵌入 4096×4096 贴图：baseColor、metallic／roughness、normal |
| 变形数据 | 无骨架、skin／权重、动画、形态键；本批不能验证关节变形 |
| 模块化 | 没有独立命名的身体、上衣、肩甲或剑；原索引有 164 个分量，按每轴 1e-6 坐标网格归并后为一个分量；接缝分量不能当作可换装部件 |

原始数据见 [glb-metadata.json](references/metroidvania/cat-b/tripo-inspection/glb-metadata.json)，
实际导入及现场保护见 [import-report.json](references/metroidvania/cat-b/tripo-inspection/import-report.json)。
补充 [geometry-preservation.json](references/metroidvania/cat-b/tripo-inspection/geometry-preservation.json)
核对全部导入顶点与源坐标在原生轴向转换后相同（小数点后六位），没有在 Blender 导入时重新塑形。
连通性定义与原始分量数据见 [connectivity.json](references/metroidvania/cat-b/tripo-inspection/connectivity.json)；
分析仅归并坐标样本，没有对模型合并顶点。

## 3. 实际外观与材质诊断

白模主体轮廓完整，猫头、服装和装备可辨，值得作为局部修整基底。
仍可见头部眉眼颜色和口鼻灰斑、手指黏连、尾巴扁带状、裤腿／靴口鼓包等问题，尚未修整。
这是静态观察，不是已证明可动画的结论。

原 PBR 表现湿亮，法线贴图进一步放大凹凸；同相机关闭法线后有所改善。
另制作保留原 baseColor／UV、roughness 固定 0.7、metallic 固定 0、关闭 normal 的中性诊断图。
中性图用于区分几何、颜色与表面反射问题，不能当作完整 PBR 修复或用户已认可的成品材质；没有将诊断材质写回原 GLB。
白模也使用相同几何和顶点法线，不能据此断言所有凹凸都来自贴图。

十张图均为 900×1000 实际模型渲染，记录见 [render-report.json](references/metroidvania/cat-b/tripo-inspection/render-report.json)。

| 同一视角 | 对照图 |
|---|---|
| 三分之四全身 | [原材质](references/metroidvania/cat-b/tripo-inspection/overview-textured.png) · [白模](references/metroidvania/cat-b/tripo-inspection/overview-clay.png) · [中性材质](references/metroidvania/cat-b/tripo-inspection/overview-neutral-material.png) |
| 头部 | [原材质](references/metroidvania/cat-b/tripo-inspection/head-textured.png) · [关闭法线](references/metroidvania/cat-b/tripo-inspection/head-normal-off.png) · [白模](references/metroidvania/cat-b/tripo-inspection/head-clay.png) · [中性材质](references/metroidvania/cat-b/tripo-inspection/head-neutral-material.png) |
| 正面 | [原材质](references/metroidvania/cat-b/tripo-inspection/front-textured.png) · [白模](references/metroidvania/cat-b/tripo-inspection/front-clay.png) |
| 侧面 | [白模](references/metroidvania/cat-b/tripo-inspection/profile-clay.png) |

## 4. 历史对照步骤（可选查看）

用户已明确“算了还是找一些免费的现成模型吧”，本节不再是当前验收清单或搜索素材的前置门禁。

1. 可对照全身原材质、白模与中性图，查看身体／衣裤轮廓、手指、尾巴与剑。
2. 对照同一头部相机的原材质、关闭法线和中性图，指出眉眼／口鼻颜色及凹凸中仍需修整的部分。
3. 以上仅供回看诊断结果，无需回执即可继续寻找素材；未将外观记为通过。

本批未验证 A Pose、抬臂／屈膝／挥剑变形、两上衣或肩甲拆装、游戏镜头、音画手感或运行性能。
没有 UE 资产变更，依执行政策未运行 UE 构建、Automation 或 PIE；现有 3C-A 人工待验状态保持。

## 5. 未执行的原修整建议

原建议为材质与手／尾／剑局部修整 → 独立部件及基础体 → A Pose／低模拓扑 → 骨架蒙皮与动画 → UE 适配。
这些步骤均未执行，现已停止，不作为当前工作队列。当前转为寻找免费现成模型，B 图仅作外形偏好；
拟人猫、已有骨架／动作、许可明确的素材优先，可换装优先。
