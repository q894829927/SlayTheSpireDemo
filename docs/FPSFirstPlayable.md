# 独立 FPS 首个可玩关卡

## 范围与接入

2026-11-14 用户授权：使用现成模型、骨骼和动画，创建独立 FPS 关卡，跑通第一人称移动和一把步枪的持枪、瞄准、开火、换弹。

代码归入现有 Runtime 的 `FPS/`，资产归入 `/Game/SlayTheSpireDemo/FPS/`。地图为 `Maps/L_FPS_CombatLab`，使用专属 GameMode、角色、输入和 HUD。保留项目默认地图及其他玩法配置。只实现单人射击实验室，不扩展敌人 AI、第二把枪或联机。

## 实时玩法边界

本专项定义独立实时 Gameplay 领域：CharacterMovement 管理移动，FPS 的 C++ 对象拥有射击节奏、弹药、换弹状态及命中结果。动画、音效和 HUD 读取这些状态，不决定伤害或换弹是否提交。卡牌 BattleActionQueue 及平台玩法的契约保持各自范围。

使用模拟时间定义射速及换弹时长，不以动画通知或帧数计数。该 FPS 使用常规 CharacterMovement、碰撞和渲染，不承诺跨机器／跨帧率精确回放。需要验证正常帧率变化时弹药和动作限制保持正确。

## 实现顺序

1. 在隔离临时工程中载入 UE 5.8 模板角色、步枪与动作，原生复制并重映射到 FPS 自有目录。
2. 实现独立角色与输入、步枪规则和动画装配；右键按住瞄准，左键按住射击，R 换弹，WASD 移动，鼠标转向，空格跳跃。
3. 创建带地面、边界、掩体和靶子的地图，配置 GameMode、出生点和基本照明。
4. 执行规定生成／构建、聚焦 Automation 和真实 MCP PIE，记录证据并独立本地提交。

资源有缺失时先查实际依赖和动作兼容性；不以占位模型或程序摆姿代替已要求的现成持枪／换弹动作。新地图独立，可直接打开原地图回到既有玩法。

## 验收

- 在新地图进入真实 PIE，生成 FPS 角色，第一人称能看到握枪的手臂和步枪。
- WASD／鼠标／空格能够驱动移动、转向和跳跃，地面与掩体碰撞有效。
- 按住右键平滑进入瞄准，松开恢复；瞄准状态下可开火。
- 左键射击有实际命中、弹药消耗和可见反馈；按住连射，松开停止，空弹无法继续射击。
- R 播放现成换弹动作，换弹中无法开火、重复 R 不重复装填，完成后弹药正确补充且恢复握枪。
- 摄像机与枪口遮挡检查阻止隔墙命中。
- 保存后重载地图／资源成功；仅本批文件进入提交，原有用户修改保持。

## 打开与操作

在内容浏览器打开 `/Game/SlayTheSpireDemo/FPS/Maps/L_FPS_CombatLab`，点击 Play。
出生后为 `30 / 120` 发，面前有三块计数靶及高低掩体。地图设置覆盖为 `FPSGameMode`。

| 输入 | 行为 |
| --- | --- |
| WASD / 鼠标 | 移动 / 转向 |
| 空格 | 跳跃 |
| 按住右键 | 平滑瞄准、缩小视野、降低移动速度 |
| 按住左键 | 步枪连射；松开停止 |
| R | 2.2 秒换弹，期间禁止开火 |

步枪弹匣容量 30，初始储备 120，射击间隔 0.12 秒。镜头先确定目标点，枪口再进行命中检测；额外检查镜头至枪口的遮挡。命中靶子增加计数、显示命中标记；开火播放现成动作并有枪体后坐和枪口照明反馈。HUD 显示弹药及换弹进度。

## 模型、骨骼和动画

素材来自本机 UE 5.8 安装目录的 Epic 模板资源：

- `TemplateResources/High/Characters/Content/Mannequins`：`SKM_Manny_Simple`、`SK_Mannequin` 与配套材质／纹理。
- `TemplateResources/Standard/Weapons/Content/Rifle`：`SKM_Rifle` 与配套素材。
- 实际播放 `MF_Rifle_Idle_ADS`、`MM_Rifle_Fire`、`MM_Rifle_Reload`。原生 AnimInstance 混合持枪、叠加开火和换弹；左手 IK 与手指修正适配前握把，换弹时释放修正。

43 个模板包经隔离工程的 UE 原生 Advanced Copy 重映射到 FPS 自有目录，依赖检查没有缺失或指向其他 `/Game` 目录的引用。第一人称只显示手臂：隐藏头／腿，并在自有材质中按绑定姿势遮罩躯干，统一第一人称顶点变换。枪附着于 `HandGrip_R`，射击读取 `Muzzle`。

这是一版功能原型。模板步枪只有一个骨骼，当前换弹包含手臂和枪体动作，未制作独立弹匣拔插、枪机或抛壳动画；当前也未接入射击音效。后续美术完善可替换成带活动部件骨骼的步枪，保留本批 Gameplay 规则。

生成脚本位于 `tools/prepare_fps_assets.py`、`copy_fps_assets.py`、`configure_fps_character.py`、`setup_fps_lab.py`。前两个只在隔离的 `Saved/FPSAssetProject` 中准备并原生复制资源；复制后的 FPS 子目录再移入主工程。后两个只修改主工程的 FPS 专属材质／地图。Gameplay 在 `Source/SlayTheSpireDemo/FPS/`，聚焦测试在 `Source/SlayTheSpireDemoTests/Private/FPSRifleTests.cpp`。

## 实际验证

验证基线为 `1e2f542` 加本批 FPS 代码与资产。原有卡牌地图、HUD、CatB 等工作区修改未纳入本批。

- 规定 ProjectFiles 生成通过；最终 Development Editor 构建通过，7.31 秒，见 [构建日志](references/fps/build.txt)。
- [Automation 2／2 通过](references/fps/automation.json)，零错误／警告。覆盖 30／60／120 FPS 模拟步进下的射速、快速松按、命中次数、松键停止、换弹限制、储备扣除、空弹，以及墙体遮挡。
- [47 个资产验证](references/fps/asset-validation.json)均为 `VALID`，零错误／警告；地图保存重载成功，[Map Check](references/fps/editor-checks.txt) 零错误／警告。
- UE MCP 启动真实浮动 PIE，1280×720 游戏区域，D3D SM6。通过 Enhanced Input Action 注入完成 [12 项状态检查](references/fps/pie.json)：瞄准进出、瞄准连射、实际命中、松键停止、换弹限制和补弹、移动、跳跃落地、转向。换弹期间持续尝试开火，弹药保持到装填完成；骨骼采样与 [连续录像](references/fps/pie.mp4)覆盖动作及恢复持枪。
- [掩体检查](references/fps/cover.json)：在现有立式掩体前设置起点，输入前进，角色停在 `X=585.899`，未穿过前表面 `X=620`。
- [Slate 左键点击](references/fps/slate-click.json)使弹药 `10→9`、命中总数 `26→27`；[Slate R 键](references/fps/slate-reload.json)实际进入换弹并恢复满弹匣。这两项证明窗口按键／点击链路；持续移动与瞄准的证明范围为 Enhanced Input 注入。

截图：[首次进入关卡](references/fps/ready.png)。当前验收范围是编辑器内单人原型，未执行打包版本验收。

状态：**首个可玩关卡 COMPLETE／VALIDATED**。工具已覆盖本批功能门槛，无剩余强制人工验收项。临时输入回调随 PIE 清理，临时编辑器节流／播放窗口设置恢复，任务编辑器退出。本批独立本地提交，不 push。
