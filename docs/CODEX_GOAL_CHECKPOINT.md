# Checkpoint — Cat-B Tripo 源模型静态检查

日期：2026-11-03。分支：main。检查开始 HEAD：2aae9a4850769cd4db317845c2f690ae73f8e439。
本批交付提交使用 git log -1 -- docs/MetroidvaniaCatTripoInspection.md 定位。
状态：Tripo GLB 静态诊断完成后，用户决定停止该模型的后续修整，改找免费的现成人物模型；不再等待Tripo外观回执。

## 已完成与实际证据

- 专用记录 docs/MetroidvaniaCatTripoInspection.md，规格、DevelopmentPhases、Validation 及旧 M1 历史状态已同步。
- 用户原文件 C:/Users/zhang/Downloads/anthropomorphic cat 3d model.glb 未改；同字节副本在 Content/SlayTheSpireDemo/Metroidvania/Characters/CatB/Source/Tripo/CatB_Tripo_Original.glb。
- SHA256：c2d5109ed4ded4978ef6689dc65201a77543c25bd5bf912fd01e9f2607b248df。
- 实际单网格/单材质，56,199 顶点、100,610 三角面，三张内嵌 4096² 贴图，无骨架/权重/动画/形态键；原归一化总高1m，未校准174cm。
- 发现2个零面积面，未自动修复。原索引164个分量，按每轴1e-6坐标归并后全局连通；分量不等于可换衣物。分析未改变模型顶点。
- MCP 创建独立 CatB_Tripo_Inspection，原3个场景对象/矩阵及原当前文件路径保持。全部导入坐标与GLB经原生(x,y,z)->(x,-z,y)转换后相符（小数后6位）。
- 本地工作文件 Saved/CatB_Tripo_Inspection.blend 已原生保存、重开；只含检查场景，未带入用户旧场景；不提交Saved。
- docs/references/metroidvania/cat-b/tripo-inspection/ 有10张900×1000实际模型图、glb-metadata/import-report/render-report/geometry-preservation/connectivity JSON。
- 相同几何/相机对比原PBR、关闭法线、白模、中性材质。中性图roughness=.7、metallic=0、normal off且原baseColor/UV不变；仅诊断对照，未作为完整材质修复写回GLB。
- 静态结论：主体可作修整基底；原湿亮反射/法线放大凹凸，另有脸部颜色、手指/握剑、扁尾巴和裤靴局部形体问题。

## 下一步与边界

- 当前任务改为查找免费现成角色：拟人猫优先，已有骨架/跑跳近战动作、下载格式和许可明确，可换装结构优先。用户未指定候选，不自动下载或导入新素材。
- Tripo原建议的材质/手尾剑修整、分件/基础体、A Pose/低模、统一骨架/动画/UE接入均未执行；此路线已按用户要求停止。保留源和诊断证据。
- 100,610三角面略超Tripo已公布的人形100,000三角面门槛，绑定前需降低；不能从无骨架源文件证明变形质量。
- GLB只标生成器Tripo，未内嵌H版本；H2.5仅为用户描述。
- 未修改UE C++/地图/Gameplay，本批没有UE构建、Automation、PIE或实际游戏视角/手感验收，不重跑历史证据。

## 保留与排除项

- V1 造型 USER_REPORTED_FAIL；V1 源SHA256仍为41cefb7865c702b34079d4391e1e374e3cbfec4728b562cff959f0d055739147。旧数值检查仅历史证据。
- 用户已取消的V2仍保留未提交：tools/build_cat_b_blockout.py 修改、tools/cat_b_head.py、新V2 .blend和m1-revision2目录；不混入本批提交、不继续细化。
- Content/SlayTheSpireDemo/UI/Widgets/WBP_BattleHUD_Native.uasset为预存用户修改；排除提交，不覆盖。之前/本批核对SHA256应为F896F7B59A91D4EC86AD73973451E19012B7523EE7D1D1ECEE2B570894E20F81。
- 只提交本批源GLB副本、检查脚本、诊断证据和相关文档；不push，不提交Saved/工具安装目录/UE生成文件。
