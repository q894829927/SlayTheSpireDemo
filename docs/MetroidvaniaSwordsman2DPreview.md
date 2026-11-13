# Paper 2D 剑士试剑场

2026-11-13。打开 `/Game/SlayTheSpireDemo/Metroidvania/Maps/L_MV_Swordsman2DLab` 并点播放。玩家出生在训练剑士左侧，处于近战范围内。左键挥砍，A／D 移动，空格跳跃，R 复位玩家。训练剑士可受击、扣血并在归零后自动恢复。

关卡从空地图组装。使用 16:9 正交镜头，石墙与平台截面来自一张平面场景图，行走表面和两侧边界使用不可见盒体碰撞。角色素材由内置 ImageGen 出图，经 sprite-gen 4.3.0 抠底、对齐和打包，再用 UE 的 Paper 2D 图集导入器导入 13 张 Sprite。场景图由内置 ImageGen 生成。两个源 PNG 及导入描述随资产保存在 `Characters/Swordsman/Source`。

待机为 4 帧循环。玩家蓝图读取 `UMVMeleeComponent` 的前摇、生效和后摇，依次显示 5 张挥砍帧。训练剑士从 `UMVHealthComponent.OnDamaged` 播放 4 张受击帧，结束后恢复待机。移动复用 `AMVCharacter` 的 X/Z 平面约束，移动和跳跃目前沿用持剑待机姿势。

## PIE 验证

| 操作 | 实测结果 |
| --- | --- |
| 打开关卡并点播放 | 实际取景为正交 CameraActor，两名角色显示待机循环，训练剑士为 3／3 HP。 |
| 点击左键一刀 | 生效段显示出刀帧，训练剑士扣至 2／3 HP，播放受击后恢复待机。 |
| 左移到边界，再跳跃和复位 | 左移止于约 X=-376，角色转向，跳起后落地。复位回到 X=-85，采样中 Y=0。 |

蓝图编译、地图重载与 25 个 UE 资产验证通过。1280×720 交手录像与运行数据位于本机 `Saved/SpriteGen/SwordsmanPreview/UE2D/`。其中 `swordsman-2d-pie.mp4` 记录正常速度的左键实测，`arena-swing.json` 记录命中与逐帧状态，`arena-motion.json` 记录平面移动。
