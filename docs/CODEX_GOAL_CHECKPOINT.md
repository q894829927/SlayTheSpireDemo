# Checkpoint — FootOut 退出姿势匹配代码已验证，待用户配置资产

日期：2026-11-18。实现基线 HEAD：`d0b11cf289ee17aaafb5865a00afe0d4292172dd`。本文件随本批提交；用 `git log -1 --format=%H -- Source/SlayTheSpireDemo/NetMovement/NMAnimInstance.cpp` 定位交付提交。

## 授权与范围

- 只调整滑铲退出，保留完整 FootOut 动画、CMC 和 SavedMove。
- 用户已确认“接入姿势匹配，并采用示例的混合设置”，授权 UE 原生 Pose Search 插件／模块接入。
- C++ 和编译由 agent 完成；用户自己操作动画图、数据库、骨骼资产，agent 逐步指导并解释原因。

## 已完成

- 只读检查源项目的 State Controller／Chooser Pose Match 路径，确认候选起播区间、站立／蹲姿 0.5 秒和跑动 0.2 秒混入、QuadraticInOut、FastFeet_FastRoot TimeFactor。
- C++ 在开始退出时查询一次 Pose History／相应数据库，以所选时间播放完整动作。未绑定数据库时保留手动起播；已绑定但查询失败会明确报错／警告。
- 规定工程生成、Editor 构建成功。首次测试夹具两处 API 编译错误已修正；最终构建成功。
- 原生 MCP 移动 Automation 7／7 通过，0 错误、0 警告。新增临时动画图／数据库测试实际选中站立约 0.267 秒、跑动 0.200 秒，验证混合、连续播放、恢复行走。
- MCP 单人实际实验场回归：288 帧、帧间隔中位数 16.65 ms，走路起滑位移 816.24 cm，松键后恢复行走，最终状态清除。连续录像已录制并检查退出采样帧。
- 正式 ABP 数据库仍为 None、Manny 尚无 FastFeet_FastRoot，真实 PIE 实际使用手动 0.15 秒起播；不能据此签收生产姿势匹配或最终观感。
- PIE 停止、输入回调清除、镜头／帧率／后台节流恢复，未保存内容／地图为空。
- 任务自有编辑器 PID 56384 留在实验场，已通过 MCP 打开 ABP_Unarmed 给用户继续操作。旧两个编辑器均已正常退出。
- 接入和验收依据：[NetMovementSlidePoseMatch.md](NetMovementSlidePoseMatch.md)、[validation.json](references/net-movement/slide-exit-pose-match/validation.json)。原始日志、采样与录像位于 `Saved/NetMovement/SourceExitStudy/`。

## 下一步

1. 先指导用户在 ABP_Unarmed 顶层 AnimGraph 最终输出前插入 Pose History，Tag 为 SlidePoseHistory、Pose Count 2、Sampling Interval 0、Collected Bones 为 foot_l／foot_r／pelvis／spine_05。由用户 Compile／Save。
2. 按接入文档逐步指导创建 Manny Schema、三个退出数据库及 FastFeet_FastRoot，并绑定 Class Defaults。不要代为保存用户资产，也不要未经确认扩展整套 Mover 或运动匹配系统。
3. 用户完成后，通过当前 UE MCP／Python mailbox 读回配置，再执行真实 PIE：站立退出、跑动退出、退出重按、低顶。记录实际选帧、混合、位移、连续画面；最后收取用户对起身流畅度的反馈。
4. 已通过的 C++ 构建和 Automation 在未受影响前复用，后续只补新资产／真实 PIE 门槛。不重跑无关卡牌、平台、网络矩阵。

## 工作区保护

本批只提交 C++、Build.cs、uproject 和 NetMovement 文档／源配置／验证摘录，不 push。保留用户既有 Config、ABP_Unarmed、实验场地图、Battle 地图／UI、Swordsman、CatB、Flair、FootOut_Learning、重定向器等改动。Saved／Binaries／Intermediate／解决方案不提交。

旧高延迟连按的最大 25.78 cm 校正问题仍未在本批处理，不宣布网络精度或整体视觉封板。
