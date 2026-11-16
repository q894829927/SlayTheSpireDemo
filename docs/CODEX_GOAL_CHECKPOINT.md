# Checkpoint — 首次进入与连续 Ctrl 动画修复已完成

日期：2026-11-16。本批基线 HEAD：`62440cef`。
本文件与实现同批提交；交付提交可用 `git log -1 --format=%H -- Source/SlayTheSpireDemo/NetMovement/NMAnimInstance.cpp` 定位。

## 已完成

- 仅修滑铲。分离进入动画与固定蹲姿，接续短松键和退出重入，保持 IK 禁用直到蒙太奇混出结束。
- 镜头跟随 Mesh 组件已有的蹲姿高度补偿，调整取景确保双脚可见。五段完整 FootOut、CMC 与 SavedMove 未改。
- 规定工程生成／Editor 构建通过。移动 Automation 5／5，含 30／60／120 FPS 的首次进入与重复输入；原生 AnimBP 编译保存通过。
- MCP 单人七场景 62 项通过；连续录像与进入逐帧画面已核对。首次进入反弹 16.25 cm → 1.79–2.17 cm，镜头最大单帧变化 44.85 cm → 0.85 cm。
- Dedicated 双客户端 200 ms／3% 丢包条件下，动画与最终恢复 11 项通过。具体证据见 `docs/NetMovementDemo.md` 和 `docs/references/net-movement/footout-repeat-input/`。
- 任务 PIE／输入回调已结束，单人、单进程、1280×720、帧率上限 0、后台节流 true 已恢复。任务编辑器已退出，使用正常启动参数重新打开实验场供用户继续操作。

## 未解决事项

新增高延迟丢包连按样本实际平均 RTT 243.89 ms、最大位置校正 25.78 cm，未达到基础矩阵的 10 cm 精度门槛。这项联网移动精度问题仍待处理，不能标记联网整体封板。本批完成的是动作混合与镜头问题，未修改网络移动模拟。

## 工作区保护

保留且不提交已有 `Config/DefaultEditor.ini`、`L_Battle_RuinedCitadel.umap`、Swordsman Arena／Frames／Textures、`WBP_BattleHUD_Native.uasset`、`Content/SlayTheSpireDemo/Animations/nailong/`、`tools/build_cat_b_blockout.py`、`tools/cat_b_head.py`、CatB blend 源文件及 `docs/references/metroidvania/cat-b/m1-revision2/`。Saved／Binaries／Intermediate／解决方案不提交；不 push。
