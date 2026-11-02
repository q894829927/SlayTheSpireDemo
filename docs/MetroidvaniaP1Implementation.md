# 平台玩法 P1：移动灰盒实施记录

日期：2026-11-02。状态：**P1 COMPLETE／VALIDATED：实现、自动验证与用户人工验收通过；本批以独立本地提交交付，不 push，不进入 P2，未单独封板**。

专用设计见 [MetroidvaniaDesign.md](MetroidvaniaDesign.md)，执行政策见
[ValidationExecutionPolicy.md](ValidationExecutionPolicy.md)。本记录只覆盖 P1，不表示八房间探索、战斗或存档已实现。

## 1. 范围与入口

用户要求按已提出的顺序开发，先实现跳跃、冲刺、二段跳与镜头手感，并把攻击键改为鼠标左键。
据此落实 P0：平台是独立单人实时 Gameplay 领域，卡牌严格确定性保持；平台验证稳定规则和
30／60／120 FPS 下的可达性，不承诺跨机器或跨帧率精确回放。

目标地图为 `/Game/SlayTheSpireDemo/Metroidvania/Maps/L_MV_MovementLab`，
GameMode Override 已绑定 `/Script/SlayTheSpireDemo.MVGameMode`，新原生类已成功编译并载入。
`AMVGameMode` 源码装配 `AMVCharacter`、`AMVPlayerController` 和只读调试 `AMVHUD`。
已通过 UE MCP 将引擎 `Template_Default` 复制并保存为目标地图，并创建保存专属灰盒几何、路标和材质。
[setup_metroidvania_lab.py](../tools/setup_metroidvania_lab.py) 已在原生类载入后实际运行，
完成类检查、GameMode 绑定及脚本自有灰盒 Actor 重建，并保存目标地图。

平台代码位于 `Source/SlayTheSpireDemo/Metroidvania/`，继续使用现有 Runtime 模块。
角色与 CharacterMovement 拥有移动真值；HUD 和相机读取状态，不通过卡牌队列执行移动。
现有默认地图、卡牌与室内入口、其他玩法输入设置维持原有契约。

## 2. 操作与调试

| 操作 | P1 行为 |
|---|---|
| A/D 或左右方向键 | 沿世界 X 轴左右移动，Y 固定为 0 |
| Space | 按下请求跳跃，松开削减上升速度，形成长短跳 |
| 左／右 Shift | 沿当前朝向冲刺，受能力开关、冷却和空中次数约束 |
| 1 | 开关灰盒冲刺能力，HUD 显示当前状态 |
| 2 | 开关灰盒二段跳能力，HUD 显示当前状态 |
| R | 返回本次开始位置并清理移动临时状态，便于重试 |
| 鼠标左键 | 预留攻击输入并显示 P2 提示；当前没有攻击、伤害或敌人 |

冲刺与二段跳在灰盒初始均开启。1／2 是 P1 调试开关，不是永久解锁或存档，不能作为 P3 的正式能力获取路径。
Controller 在运行时创建和拥有 `IMC_MVGameplay` 及相应 InputAction；退出时仅移除自身上下文，
不清空其他玩法映射。P1 不实现交互、地图菜单、暂停菜单、生命或存档。

## 3. 调参起点与运动规则

以下为本次构建、动态验证与用户验收使用的参数。

| 参数 | 当前起点 |
|---|---|
| 水平最高速度 | 600 cm/s |
| 起跳速度 | 850 cm/s |
| GravityScale | 2.4 |
| 土狼时间 | 0.10 s |
| 跳跃输入缓冲 | 0.12 s |
| 松开跳跃后的上升速度倍率 | 0.5 |
| 冲刺速度／持续时间 | 1400 cm/s／0.15 s |
| 冲刺结束后的冷却 | 0.5 s |
| 空中冲刺次数 | 每次滞空最多一次，落地恢复 |
| 二段跳 | 额外一次空中跳跃，落地恢复 |
| 自动恢复高度 | Z 低于 -600 cm 时返回起点 |

缓冲、土狼时间和二段跳共享一致的跳跃次数规则，不能因窗口交叠获得额外跳跃。
冲刺在 CharacterMovement 内使用碰撞扫掠；撞墙结束，不通过直接位移穿过障碍。
P1 冲刺无无敌效果，动作按经过的模拟时间计算，不按渲染帧数倒计数。

镜头位于 Y 正侧，朝 -Y 观察，世界 +X 对应屏幕右侧，固定朝向，角色无法自由旋转镜头。
当前调参起点：距离 1600 cm、FOV 60°、水平死区 80 cm、垂直死区 90 cm、前视 120 cm、跟随速度 7。
房间级镜头边界属于后续关卡组装内容；P1 重点验证跟随、前视与小跳时的垂直稳定性。

## 4. 灰盒布局与安全恢复

地图为单常驻关卡，使用引擎 Cube、专属颜色材质和文字路标；不依赖美术资源或 Blueprint 动画。
出生点目标为 `(0, 0, 100)`，路线沿 +X 前进，所有主路径碰撞地形的 Y 厚度不少于 500 cm。

| 区域 | 训练目标 |
|---|---|
| 起点长跑道 | 左右移动、转向、长短跳、调试状态与手动复位 |
| 低跳台 | 区分小跳与完整跳跃，观察边缘起跳与落地缓冲 |
| 冲刺断口 | 比较普通跳和跳跃加空中冲刺的可靠距离 |
| 240 cm 高台 | 关闭二段跳时不能通过，开启后可正常登上 |
| 上层跑道与终点墙 | 验证落地恢复、朝向冲刺、贴墙终止和镜头跟随 |

断口宽度将起跳和落地的胶囊边缘余量计算在内，并通过真实地图的能力对照验证。
当前脚本净宽为 600 cm：跑道右缘 X=2250，着陆台左缘 X=2850，断口路标中心 X=2550。
原 480 cm 目标可能被普通跳约 434 cm、胶囊两侧边缘约 68 cm 以及土狼窗口水平余量约 60 cm 组合绕过，
因此加宽到 600 cm。当前真实 PIE 的普通跳负对照、跳跃加空中冲刺正对照均已取得分档通过证据，
人工操作余量与手感也已由用户确认通过；证据范围见下文，能力门有效性不只依赖距离估算。
落至 Z < -600 或按 R 均可返回起点，不要求退出 PIE 解困。此机制是灰盒复位，不是未来死亡／存档功能。

作者脚本只保存目标地图与专属材质，使用专属标签重建自身 Actor；
发现其他未保存地图时拒绝切图，避免丢弃已有地图修改，不保存无关 Widget 或资产。

最初通过 UE MCP 创建的场景含 28 个生成 Actor。成功编译原生类并执行作者脚本后，
最终保存 9 个几何 Actor、13 个固定路标、1 个 PlayerStart、1 个 DirectionalLight 和 3 个补光，
共 **27 个生成 Actor、6 个专属材质**。旧的 `Native build required` 临时提示已按预期移除。
脚本输出 `MV_MOVEMENT_LAB_SAVED`，布局清单为 `Saved/MetroidvaniaLabSetup.json`，
执行日志为 `Saved/Logs/MetroidvaniaP1Editor.log`。

MCP 垂直 trace 已确认起点与着陆面 Z=0、低跳台 Z=80、二段跳台 Z=240、终点墙 Z=950，
断口没有命中碰撞地形；已捕获编辑器视口。这些证据仅证明场景存在、已保存及所检查的几何／碰撞事实，
**不是原生角色运行、能力门可达性、移动手感或 PIE 通过证据**。

## 5. 自动化门禁与证据状态

| 门禁 | 当前状态 | 通过条件 |
|---|---|---|
| 项目文件生成 | 通过，8.28 s | 根 AGENTS 规定的 UE 5.8 bundled .NET 10 命令成功；日志 `Saved/Logs/MetroidvaniaP1ProjectFiles.log` |
| Development Editor 构建 | 通过；移动验证构建 13.36 s，相机表现修正后的最终构建 **13.18 s** | 日志 `Saved/Logs/MetroidvaniaP1BuildFixture.log`、`Saved/Logs/MetroidvaniaP1BuildCamera.log` 均为 `Result: Succeeded`；先前运行代码构建 8.15 s 见 `MetroidvaniaP1Build.log` |
| 聚焦移动 Automation | **4／4 通过，0 失败、0 跳过、0 警告**，合计 0.809 s | UE MCP 新会话发现并运行完整前缀；逐项结果 `Saved/MetroidvaniaP1AutomationFixture.json` |
| 地图与作者脚本 | 通过；GameMode 已绑定，脚本已执行并保存 27 个生成 Actor 与 6 个材质 | `Saved/MetroidvaniaLabSetup.json` 记录地图、类、出生点 `(0,0,100)`、600 cm 断口与 240 cm 高台 |
| 输入与上下文 | 专属运行时 Action 注入已验证；物理按键、左键提示等第 6 节项目获用户确认通过 | 代理注入证据与 `USER_REPORTED_PASS` 分别记录；Controller 退出仅移除自身上下文为既有源码合同 |
| 地图动态 PIE | 30／60／120 三档的 18 个不同场景已具备有效分组证据；120 档补跑使用临时 50% 渲染比例 | 原报告保留失败状态并复用有效 30／60 组；120 独立补跑 6／6 通过，实测中位 116.712 FPS；不证明原生分辨率 120 FPS 性能 |

早先引擎目录访问失败属于旧执行环境。本次已恢复访问并完成规定生成／构建，目录权限不再是当前阻塞。
首次实际编译发现 Controller 局部变量遮蔽基类成员的 `C4458`，修正后构建通过。
首次四组测试因测试世界同步 Tick 未推进 `GFrameCounter` 而失败；修复测试世界的帧推进与 EndPlay 清理后，
重新构建并重跑同一前缀，四组全部通过，未削弱业务断言。失败与通过批次不累加为测试数量。

聚焦前缀为 `SlayTheSpireDemo.Metroidvania.Movement`，本次实际结果如下：

| 测试后缀 | 验证范围 | 结果 |
|---|---|---|
| `JumpBudgetAndCoyote` | 地面跳、二段跳、第三跳拒绝、冲刺保留跳跃次数、土狼窗口与过期 | 通过 |
| `BufferedJumpAndCut` | 松开后仍有效的落地缓冲、过期缓冲、长短跳高度差 | 通过 |
| `DashSweepAndTiming` | 30／60／120 FPS 冲刺距离／结束时机、固定 Y、扫掠撞墙与终止 | 通过 |
| `AirDashCooldownAndReset` | 空中一次、独立冷却、落地恢复、主动复位、能力关闭 | 通过 |

四组 Automation 证明测试碰撞世界中的移动规则；真实地图路线由下面的动态 PIE 证据覆盖。
本阶段没有重跑无关卡牌阶段的封存验收。

### 5.1 真实地图动态 PIE 证据

[validate_metroidvania_movement_pie.py](../tools/validate_metroidvania_movement_pie.py) 在
`L_MV_MovementLab` 的真实 PIE 中，通过当前 Controller 的运行时 Enhanced Input Action 注入，
经过实际 Action 回调和 CharacterMovement 碰撞推进；记录位置、速度、跳跃次数、冲刺／冷却及相机状态。
每档包含六个场景：普通跳过断口负对照、跳跃加冲刺正对照、单跳登高台负对照、二段跳正对照、
贴墙冲刺与主动复位、落坑自动恢复。它不模拟物理按键，也不作主观镜头／手感判断。

首轮 `Saved/MetroidvaniaP1PIE.json` 的 18 项行为断言全部通过、`error=null`，但目标 120 档
实测中位仅 82.717 FPS，未达到脚本的目标 ±15% 条件，因此报告总值保持 **`passed=false`**。
只复用其中实际帧率有效的 30／60 两组，不能将该报告称为整批通过。

随后仅补跑目标 120 档，`Saved/MetroidvaniaP1PIE_120.json` 的六个场景全部通过，
`passed=true`、`error=null`，实测中位 116.712 FPS，在同一 ±15% 条件内。有效证据如下：

| 目标档位 | 实测中位帧率 | 有效结果 | 证据文件 |
|---|---|---|---|
| 30 FPS | 29.99985 FPS | 6／6 通过 | `Saved/MetroidvaniaP1PIE.json` 的 30 档 |
| 60 FPS | 59.99952 FPS | 6／6 通过 | `Saved/MetroidvaniaP1PIE.json` 的 60 档 |
| 120 FPS | 116.71198 FPS | 6／6 通过，临时降低渲染比例 | `Saved/MetroidvaniaP1PIE_120.json` |

三档共 **18 个不同场景**，不将重叠的 120 补跑累加成 24 项。
日志为 `Saved/Logs/MetroidvaniaP1EditorFinal.log` 与 `Saved/Logs/MetroidvaniaP1Editor120.log`。
120 补跑临时设置 `r.ScreenPercentage=50`、`r.Editor.Viewport.OverridePIEScreenPercentage=0`；
结束已恢复本次原值 `0`／`1`，`t.MaxFPS=0`，后台节流也已恢复，没有保存配置。
这些证据支持实测帧率下的路线、能力门及碰撞规则，不证明原生分辨率稳定 120 FPS、物理键鼠路由、
HUD 视觉或人工手感。脚本支持可选参数 `120` 进行同范围补跑；当前有效门禁无需重复执行。

### 5.2 移动时路标模糊反馈与相机修正

用户实际体验时报告“移动时墙上 3D 文字模糊”。已在 `AMVCharacter::CalcCamera` 的相机输出中
设置 `PostProcessBlendWeight=1`、`bOverride_MotionBlurAmount=true`、`MotionBlurAmount=0`，
关闭该平台相机的运动模糊。未修改全局 Config、TSR 或移动规则。
修正后 Editor 构建通过，13.18 s，日志 `Saved/Logs/MetroidvaniaP1BuildCamera.log`；
新编辑器日志为 `Saved/Logs/MetroidvaniaP1EditorManual.log`。用户随后明确反馈“已改善，文字可读”，
本项记为 **USER_REPORTED_PASS**，关闭移动时路标文字可读性的复验。
其余人工项目由用户随后另一条“其余项目也全部通过”的明确回执关闭，详见第 6 节。

四组 Automation 与三档共 18 个动态场景的有效证据均在这次相机表现修正前取得。
由于修改只覆盖相机后处理，未改变其证明的 Gameplay、输入 Action、物理与路线合同，
按 [ValidationExecutionPolicy.md](ValidationExecutionPolicy.md) 复用这些状态证据，未重复运行，
不将其表述为相机修正后的新一轮测试通过。此次文字可读性视觉问题已由上述用户反馈闭合。

## 6. 人工 PIE 验收清单

状态：**USER_REPORTED_PASS：第 6 节人工清单全部通过，无剩余人工待办**。

用户先确认相机修正后的文字“已改善，文字可读”；随后针对明确列举移动、长短跳、二段跳、
冲刺、镜头跟随、不穿墙、落坑／R 复位、1／2 开关、左键并链接本节完整清单的问题，
明确回复“其余项目也全部通过”。两条回执共同关闭本节人工验收。
它们属于用户报告的实际体验结果，与代理的构建、四组 Automation 和三档动态状态证据分别记录。

用户于 2026-11-02 明确授权：需要编译时，代理可以主动关闭虚幻引擎，无需再次确认。
关闭前须检查并保护未保存内容，不丢弃已有用户修改。用户随后要求尽量不用电脑控制，
优先使用 UE MCP；需要人工键鼠控制的步骤由用户完成。

以下保留已验收的操作、预期与结果，不要求重跑有效通过的项目。
验收地图为 `/Game/SlayTheSpireDemo/Metroidvania/Maps/L_MV_MovementLab`，使用 `MVGameMode`；
用户在 PIE 视口取得键鼠焦点后检查操作与体验。Enhanced Input Action 注入只证明相应动态状态，
物理按键和主观体验的通过依据为上述用户回执。

| 操作步骤 | 预期现象与通过条件 | 验收结果 |
|---|---|---|
| 用 A/D 和左右方向键来回移动，松开按键 | 屏幕方向直观、转向清楚，不沿 Y 漂移，松开后正常停下 | USER_REPORTED_PASS |
| 在平地分别轻点与长按 Space | 短跳明显低于长跳，松开后没有继续维持完整上升 | USER_REPORTED_PASS |
| 按 2 关闭二段跳，在平台边缘稍晚按跳，再试更晚按跳 | 土狼窗口内可以起跳，窗口外不能额外获得一次地面跳跃 | USER_REPORTED_PASS |
| 下落接近地面时提前轻按 Space；再试明显过早按下 | 缓冲窗口内落地即跳，过期输入不会在之后突然触发 | USER_REPORTED_PASS |
| 按 2 开启二段跳，空中连续按跳 | 只增加一次空中跳跃，不能无限跳；落地后恢复次数 | USER_REPORTED_PASS |
| 按 1 关闭冲刺再尝试 Shift；随后开启并使用 | 关闭时冲刺无效，开启后沿朝向水平冲刺，HUD 状态一致 | USER_REPORTED_PASS |
| 一次滞空中连续尝试冲刺，落地并等待冷却后重试 | 空中至多一次；落地恢复空中次数，但不能绕过冷却 | USER_REPORTED_PASS |
| 在断口比较普通跳与跳跃加冲刺，在高台比较单跳与二段跳 | 两种能力产生可复现的可达性差异，主路径有合理操作余量，无擦边绕过能力要求 | USER_REPORTED_PASS |
| 对终点墙持续冲刺，再转身重试 | 不穿墙、不永久卡入地形，结束后仍能正常控制 | USER_REPORTED_PASS |
| 小跳、二段跳、冲刺时观察镜头与路标 | 小跳不导致明显上下晃动，跟随平顺，前视不过冲，落点可见 | USER_REPORTED_PASS |
| 在路标旁 A/D 来回移动，比较静止与移动时的墙上 3D 文字 | 用户确认“已改善，文字可读” | USER_REPORTED_PASS |
| 落坑或按 R，之后再移动、跳跃与冲刺 | 返回安全起点，旧动作和按键残留不阻止控制，不需要重启 PIE | USER_REPORTED_PASS |
| 点击鼠标左键，按 M | 左键仅提示 P2 攻击预留；M 不切换到室内地图 | USER_REPORTED_PASS |
| 分别用 `t.MaxFPS 30`、`t.MaxFPS 60`、`t.MaxFPS 120` 观察断口、高台与贴墙冲刺的连续画面及操作响应，完成后用 `t.MaxFPS 0` 恢复 | 三档动态规则已有状态证据；本项核对实际输入和主观体验。120 目标以实测为准，不把限帧值当作实际帧率，也不要求相同逐帧坐标 | USER_REPORTED_PASS |

## 7. 收口与下一步

当前已取得规定生成／Editor 构建、原生 GameMode 绑定、作者脚本保存 27 个生成 Actor 与 6 个材质，
以及四组移动 Automation、三档共 18 个不同动态场景的有效分组证据。
第 6 节人工手感、物理按键、HUD 视觉及镜头清单已取得用户完整通过回执。
120 档自动证据使用临时 50% 渲染比例，不能用于原生分辨率性能承诺；用户回执也不扩展为性能基准。
用户报告的移动时墙字模糊已做相机级运动模糊关闭并通过构建；用户确认“已改善，文字可读”，此项复验通过。
用户随后确认“其余项目也全部通过”，P1 实现与验收为 **COMPLETE／VALIDATED**。
没有 packaged-game 或 Shipping 验证证据；本次没有单独封板授权，不标记 SEALED。
本批以独立本地提交交付，不 push，不进入 P2。鼠标左键普通攻击、生命、受伤与最小敌人仍属于后续 P2。
