# Checkpoint — 平台玩法 P1 移动灰盒

日期：2026-11-02。分支：main。
本批实施前 HEAD：2fd6422939554b6928d686d18b503c2f315eb911。
状态：P1 实现、地图装配、构建、聚焦 Automation、动态路线状态验证及用户人工验收全部完成（COMPLETE／VALIDATED）。不自动封板或进入 P2。

## 已完成

- 独立实时领域契约与范围见 docs/MetroidvaniaDesign.md；当前实施及中文验收清单见 docs/MetroidvaniaP1Implementation.md。
- 规定 UE 5.8 bundled .NET 项目生成成功，8.28 s，Saved/Logs/MetroidvaniaP1ProjectFiles.log。旧目录访问阻塞没有重现。
- Controller 局部变量遮蔽 AController::Character 的 C4458 已修正。运行代码构建8.15 s；测试世界修正构建13.36 s；相机修正后最终构建13.18 s，均成功。日志依次为 Saved/Logs/MetroidvaniaP1Build.log、MetroidvaniaP1BuildFixture.log、MetroidvaniaP1BuildCamera.log。
- 新原生 MVGameMode 已载入；setup_metroidvania_lab.py 实际执行成功，MV_MOVEMENT_LAB_SAVED，地图 GameMode 真实绑定，保存27个生成Actor和6个材质。Saved/MetroidvaniaLabSetup.json、Saved/Logs/MetroidvaniaP1Editor.log。
- 首次移动测试因夹具同步 Tick 未更新 GFrameCounter 失败，已按引擎 FTestWorldWrapper 模式修复帧计数和 EndPlay。重建后四组 SlayTheSpireDemo.Metroidvania.Movement 全部成功，4/4、零错误/警告，总0.809 s；Saved/MetroidvaniaP1AutomationFixture.json。
- 真实地图 Enhanced Input Action 注入：原报告 Saved/MetroidvaniaP1PIE.json 的18个行为场景全成功，但目标120实际仅82.717 FPS，整批passed=false。只复用其中30/60各6项，实际中位29.99985/59.99952 FPS。
- 仅补跑120档6项，Saved/MetroidvaniaP1PIE_120.json 为passed=true、6/6，实际中位116.71198 FPS，在既定15%容差内。三档为18个不同场景，不把重复120计为24。
- 120补跑临时使用50%渲染比例；结束已通过MCP确认恢复 r.ScreenPercentage=0、PIE比例覆盖=1、t.MaxFPS=0、后台节流=true，没有保存配置。此证据不证明原渲染设置能达到120 FPS。
- 动态日志 Saved/Logs/MetroidvaniaP1EditorFinal.log 和 MetroidvaniaP1Editor120.log。作者脚本与动态脚本均通过bundled Python AST检查。
- 用户反馈移动时墙上3D文字模糊；MCP确认默认运动模糊开启、quality4、TSR。MVCharacter::CalcCamera 已只对该相机设置 MotionBlurAmount=0 和完整混合权重，不改全局抗锯齿。最终构建通过，用户复验确认“已改善，文字可读”。
- 随后用户对其余人工验收明确回复“其余项目也全部通过”。物理按键、移动能力、镜头、碰撞、复位及输入提示记为 USER_REPORTED_PASS；人工验收关闭，不把代理脚本当人工证据。
- 相机修改只涉及表现，既有运动规则与动态路线状态证据按 ValidationExecutionPolicy 复用，没有重复运行或声称最终相机版本重新跑过这些测试。

## 当前状态与下一步

- 用户要求尽量不用电脑控制，优先 UE MCP；人工键鼠和主观观察由用户完成。用户另明确授权代理可以自动正常关闭UE；关闭前仍须保护未保存内容。
- 最终相机版本已载入 lab，日志 Saved/Logs/MetroidvaniaP1EditorManual.log；当前为用户自行操作的干净PIE，无自动角色控制脚本。
- 本批没有剩余 P1 验收待办。120目标的有效动态状态证据使用50%渲染比例，不承诺原生渲染设置能达到120 FPS；没有执行包装版或Shipping验收。
- 本批完成独立本地提交，不push；交付HEAD为包含本检查点与P1实施记录的同批提交，用 git log -1 -- docs/MetroidvaniaP1Implementation.md 核对。不自动开始P2；后续工作等待用户新的范围指示。

## 工作区保护

- Content/SlayTheSpireDemo/UI/Widgets/WBP_BattleHUD_Native.uasset 是任务前用户修改，必须排除提交。本批未编辑或保存，SHA256仍为 F896F7B59A91D4EC86AD73973451E19012B7523EE7D1D1ECEE2B570894E20F81。
- 仅提交平台Source、专属Content、作者/验证脚本及相关文档；排除Saved、Intermediate、生成解决方案等本地文件。
- 未修改既有默认地图、插件、Build设置或Legacy资产；既有卡牌封板证据不变。
