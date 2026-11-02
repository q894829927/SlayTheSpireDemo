# Checkpoint — Manny 原生角色与动画接入

日期：2026-11-03。分支：main。当前 HEAD（验收文档提交前）：f45cb96。
Manny 实现提交：f45cb96；本次验收记录提交用 `git log -1 -- docs/MetroidvaniaMannyImplementation.md` 定位。
状态：COMPLETE／VALIDATED。实现、规定工程生成／构建、原生资源载入、11 项 Automation 与 4 项真实 Action PIE 通过；用户对本批连续动画／物理键鼠／手感清单回复“全部正常，通过”。

## 已完成与实际证据

- 当前专用合同：docs/MetroidvaniaMannyImplementation.md；DevelopmentPhases、Validation、猫规格及旧 3C 记录已链接当前路线。
- 29 个原字节 Manny 模板资源，86,279,201 bytes，保留 /Game/Characters/Mannequins 路径及原 Epic 权利；来源、SHA 与原生载入结果位于 docs/references/metroidvania/manny/。
- AMVCharacter 构造接入 SKM_Manny_Simple／UMVAnimInstance；原生动画图使用待机、跑步、起跳、下落、落地及冲刺原序列；root 锁回参考姿势，IgnoreRootMotion；右手持剑与局部臂／手指挥击。
- 原 CharacterMovement、胶囊、镜头、输入、UMVMeleeComponent 时序与伤害权威保持；剑、火花、刀光和声音无 Gameplay 权限。
- 规定项目生成 PASS 9.64 s；首次构建 C4458 局部变量遮蔽失败，改为 ReferenceSkeleton 后 Editor 构建 PASS 7.78 s。日志 Saved/Logs/MetroidvaniaMannyProjectFiles.log、MetroidvaniaMannyBuildFixed.log。
- 原生验证 29／29 包载入成功、同 SHA、无缺失 /Game 硬依赖；6 序列同骨架且时长有效，CDO 使用 Manny／MVAnimInstance。
- UE MCP 聚焦 SlayTheSpireDemo.Metroidvania：Movement 4＋Melee 4＋Manny 3，11／11 PASS，0 errors，101 条缺少 mesh 时的 hand_r 警告（故意移除模型测试 100、Melee.BufferAndReset 1）；证据 automation.json。
- 干净 L_MV_3CLab 真实 Enhanced Input Action 检查 4／4 PASS：按住只出一刀、空中命中、前摇复位、靶归零后恢复；结束由 Reset Action 返回出生点，无错误，中位约 60 FPS。证据 action-pie.json，不代表三档帧率门禁。
- 初次 Action 检查旧 PIE 的靶非满血，前置断言退出且未注入；重开干净 PIE 后通过，不改测试条件或代码。
- UE MCP 实际 PIE 近景：idle-editor.png、recovery-right-editor.png、recovery-left-editor.png、fall-editor.png；pose JSON 显示参考 root 归零。静态握剑、左右前下方收招及空中收膝已观察，不能替代连续过渡／人工手感。
- 两图 L_MV_3CLab、L_MV_MovementLab，M_MV3CSurface 和预存 Native HUD 修改 SHA 均与 Saved/MannyBefore.json 相同；没有重建或保存旧地图。
- 临时 preview bridge 已 retire 并解除暂停，启动文件改为无回调提示；后台节流恢复 true。通过 MCP 停止检查 PIE、重开干净 PIE，正常镜头恢复默认 1600／前视 120；没有自动输入脚本运行。
- 用户于 2026-11-03 确认本批完整试玩清单“全部正常，通过”：A/D、轻点／长按 Space、二段跳、Shift、左右地面／空中左键、挥剑时 R 后重攻；脚底、握剑、动画衔接、攻向和原有手感均通过。此次只记录回执，不重跑有效门禁。

## 下一步与边界

- 本批人工门禁已完成，没有剩余验收阻塞；等待用户指定后续开发目标，不自动推进其余 P2。
- 若用户指出具体视觉问题，只调整受影响表现，按政策重跑失效门禁；不要重复全部既有 PASS，不把旧 P1 通过扩展成本批动画通过。
- 本批不做猫造型、换装、完整 P2、packaged-game／Shipping；Tripo／Cat-B 路线停止，历史文件保留。
- 实现与本批人工验收均已完成；本次形成独立验收文档提交，不 push。

## 保留与排除项

- Content/SlayTheSpireDemo/UI/Widgets/WBP_BattleHUD_Native.uasset 是预存用户修改；SHA256 F896F7B59A91D4EC86AD73973451E19012B7523EE7D1D1ECEE2B570894E20F81，排除提交，不覆盖。
- 用户取消的 V2 保留未提交：tools/build_cat_b_blockout.py 修改、tools/cat_b_head.py、CatB_M1_Blockout_v2.blend、docs/references/metroidvania/cat-b/m1-revision2/。不继续细化，不混入本批。
- 仅提交 Manny 源码、29 原包、相关脚本、测试、证据和文档；不提交 Saved、Binaries、Intermediate、项目生成文件或工具安装目录。
