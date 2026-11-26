# Checkpoint — FootOut 生产姿势匹配已验证，待用户评价衔接

日期：2026-11-26。本次验证开始时 HEAD：`de661e3ca85e985035b4a9c26c0bb86694f0cd6c`；代码交付提交为 `8bd7a5fa`，骨骼混合配置提交为 `de661e3c`。本文件随本次验证记录提交，可用 `git log -1 --format=%H -- docs/NetMovementSlidePoseMatch.md` 定位。

## 授权与范围

- 只调整滑铲退出，保留完整 FootOut 动画、CMC 和 SavedMove。
- 用户确认接入姿势匹配并采用示例混合设置；C++／编译由 agent 完成，编辑器资产由用户操作。
- 用户另行委托的 `FastFeet_FastRoot` 逐骨骼数值已完成。本次只读核对配置并验证 PIE，没有修改或保存生产资产。

## 已完成

- 已检查源项目 State Controller／Chooser Pose Match 路径；Demo 退出时查询一次对应数据库，按所选时间播放动画。站立／蹲姿混入 0.5 秒，跑动 0.2 秒，QuadraticInOut，FastFeet_FastRoot TimeFactor。
- 2026-11-18 工程生成、Editor 构建和移动 Automation 7／7 通过；本次 C++ 无变化，复用有效证据。
- Demo Manny 的混合配置已保存：root 0.5、17 个指定腿／脚部骨骼 0.75、其余默认 1。
- 已通过当前编辑器原生 UE MCP／UE Python 只读导出并核对用户保存的正式 ABP、Pose History、Schema 和三个数据库：骨骼、采样点、候选区间、动画引用、Tag 和混合参数正确。
- 当前实际 `L_NetMovementLab` 单人浮动 PIE 已验证原地退出、移动退出、退出中重按 Ctrl、低顶退出。分别观察到 0.267／0.200／两次 0.200／0.067 秒起播，使用正确混合时间、曲线和配置。
- 四组均有实际位移，Root Motion 未开启，最终可恢复行走且滑铲／蹲姿／动画状态清除。重按时直接接回循环；低顶下保持蹲姿，离开后恢复站立。
- 四组连续录像和逐帧数据已保存并抽查。低顶相机碰撞使全身画面不完整，低顶视觉质量未签收；最终起身观感由用户确认。
- 已停止本次 PIE、输入回调、mailbox 和 Slate 观察器；相机／帧率／后台节流已恢复，dirty 内容及地图为空。只使用当前用户编辑器，没有启动或关闭其他编辑器。
- 接入和验收依据：[NetMovementSlidePoseMatch.md](NetMovementSlidePoseMatch.md)、[validation.json](references/net-movement/slide-exit-pose-match/validation.json)。本次原始证据位于 `Saved/NetMovement/SourceExitStudy/Production20261126/`。

## 下一步

1. 用户在当前配置体验站立、移动两种退出，反馈松开 Ctrl 时是否仍有手脚突跳、额外摆臂或起身后行走停住；具体步骤见接入文档。
2. 只有发现明确问题时才修改对应起播／混合或播放逻辑。已通过的配置及运行检查复用，不重跑无关卡牌、平台或网络矩阵。
3. 如需继续工具检查，重新核实当前编辑器与 8000 MCP 连接；本次 Python mailbox 已停止。

## 工作区保护

本批仅提交验证文档，不 push。生产验证针对 `de661e3c` 加用户已保存但未提交的 ABP／FootOut_Learning 工作区资产，不代表纯提交版本已经包含这些配置。保留用户既有 Config、动画、实验场／Battle 地图、UI、Swordsman、CatB、重定向器等修改；不提交 Saved／Binaries／Intermediate／解决方案。

旧高延迟连按的最大 25.78 cm 校正问题未在本批处理，不宣布网络精度或整体视觉封板。
