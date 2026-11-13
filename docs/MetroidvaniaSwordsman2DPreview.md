# Paper 2D 剑士试剑场

2026-11-13。打开 `/Game/SlayTheSpireDemo/Metroidvania/Maps/L_MV_Swordsman2DLab` 并点播放。玩家出生在训练剑士左侧，处于近战范围内。左键挥砍，A／D 移动，空格跳跃，R 复位玩家。训练剑士可受击、扣血并在归零后自动恢复。

关卡从空地图组装。使用 16:9 正交镜头，石墙与平台截面来自一张平面场景图，行走表面和两侧边界使用不可见盒体碰撞。角色素材由内置 ImageGen 出图，经 sprite-gen 4.3.0 抠底、对齐和生成待机呼吸，再用 UE 的 Paper 2D 图集导入器导入 23 张 Sprite。场景图由内置 ImageGen 生成。两个源 PNG 及导入描述随资产保存在 `Characters/Swordsman/Source`。

待机采用 12 帧、1.2 秒的呼吸循环，保持脚和头盔轮廓稳定。玩家蓝图读取 `UMVMeleeComponent` 的前摇、生效和后摇，驱动六张挥砍姿势与最后的持剑站姿。前三帧屈膝、抬剑、转入下劈，生效段用向前压重心的姿势接命中，后摇收剑。训练剑士从 `UMVHealthComponent.OnDamaged` 立即开始后仰，经低身缓冲、起身恢复到待机。移动复用 `AMVCharacter` 的 X/Z 平面约束，移动和跳跃目前沿用持剑待机姿势。

## PIE 验证

| 操作 | 实测结果 |
| --- | --- |
| 打开关卡并点播放 | 实际取景为正交 CameraActor，两名角色显示待机循环，训练剑士为 3／3 HP。 |
| 点击左键一刀 | 生效段显示斜切命中帧，训练剑士在同一个 PIE 采样帧内扣至 2／3 HP 并开始后仰。六张挥砍和五张受击姿势均在运行时出现，双方随后恢复待机。 |
| 左移到边界，再跳跃和复位 | 首版实测左移止于约 X=-376，角色转向，跳起后落地。复位回到 X=-85，采样中 Y=0。 |

玩家蓝图编译通过，地图重载后 Map Check 零错误／警告，35 个 UE 资产为 `VALID`。本机 `Saved/SpriteGen/SwordsmanPreview/UE2D/Motion/` 包含正常速度的 1280×720 实录 `swordsman-2d-pie-motion.mp4`、半速对照 `swordsman-before-after.gif`、逐帧状态 `motion-swing.json` 和资产验证结果。首版录像及平面移动记录在上一级目录。

## 2026-11-14 剑士分层动画样片

源文件为 `Characters/Swordsman/Source/SwordsmanRig.blend`（Blender 5.3），已内嵌分层绘图、独立胸甲和剑纹理。造型沿用原剑士，部件以原始角色立绘为参考，通过内置 ImageGen 补画。两手由剑柄上的约束目标带动，腿部约束固定脚底，骨盆、躯干与围巾分别有动画曲线。预览由正交相机以 60 fps 渲染。这个文件用于角色动作试制，目前 UE 试剑场播放上一版的 Flipbook。

打开源文件后按空格预览，时间线上第 1–73 帧为待机，第 73–110 帧为挥砍及收势，第 126–162 帧为受击及回稳。第 85 帧标记挥砍接触姿势。按 `Ctrl+F12` 可重渲染整段透明 PNG 序列，默认输出到源文件旁的 `Frames/`。本机 `Saved/SpriteGen/SwordsmanPreview/Rig/` 保存正常速度的 `swordsman-2d-rig.mp4`、与现版挥砍的对照 `swordsman-rig-compare.mp4`、逐帧检查和出图提示。
