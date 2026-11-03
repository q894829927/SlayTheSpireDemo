# Checkpoint — Manny 资源目录副本

日期：2026-11-03。分支：main。当前 HEAD（本批提交前）：50bcff5。
本批交付提交用 `git log -1 -- tools/copy_metroidvania_manny_assets.py` 定位。
状态：COMPLETE／VALIDATED。用户要求将角色复制到 Metroidvania 目录；29 个独立副本及原生默认引用切换已完成，规定生成／构建、干净重载与装配测试通过。

## 已完成与实际证据

- 目标：/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny，包含模型、共同骨架、六个动作、材质、贴图、物理与预览依赖共 29 包。
- 源 /Game/Characters/Mannequins 的 29 原模板包保留，SHA 与 template-assets.json 一致；没有移动、重命名或删除源资源。
- tools/copy_metroidvania_manny_assets.py 通过 UE 原生 AdvancedCopy、仅副本包内软路径重映射及原生保存生成资源，没有二进制改包。
- 原项目启动 CDO 会固定源资产，导致原生批量替换被 RootSet 保护拦住。已在 Saved/MannyCopyProject 无 Runtime 模块的临时工程中用同字节源包、相同包路径执行复制，再按相同目标路径转回原项目。
- 原始尝试中回调对象总数含内部子对象，误作包数的断言已纠正；后续按真实包集合与引用验证，不放宽目标 29 包或骨架要求。
- docs/references/metroidvania/manny/local-copy-staging.json：29 包可载入，网格／动作使用副本骨架；hard／soft 依赖没有旧模板包引用，没有缺失的项目依赖。
- local-copy-transfer.json 与 local-copy-reload.json：转入的 29 包 SHA 与隔离工程逐项一致；真实项目干净重载通过，MVCharacter／MVAnimInstance CDO 已使用副本。
- MVCharacter.cpp 1 处、MVAnimInstance.cpp 6 处、MetroidvaniaMannyTests.cpp 8 处，共 15 处字面路径替换；没有行为修改。
- 规定项目生成 PASS 5.96 s、Editor 构建 PASS 13.76 s；日志 Saved/Logs/MannyLocalProjectFiles.log、MannyLocalBuild.log。
- MCP 显式执行 Manny.NativeAssembly：1／1 PASS、0 errors／warnings、0.0903087 s。精确叶前缀请求曾未匹配，没有执行；改显式名称后通过。证据 local-copy-assembly.json。
- 原模板、L_MV_3CLab、L_MV_MovementLab、M_MV3CSurface 与用户 HUD 修改的 SHA 均保持；无地图保存、Actor 重建。
- 原工程单 Editor 已正常重开，MCP 选中副本 Meshes/SKM_Manny_Simple，便于用户继续编辑。没有自动输入或写资产回调；Saved 启动校验脚本已退役为提示。

## 下一步与边界

- 本批完成，没有新的人工门禁或阻塞；当前仅改变资源目录及引用，原 Manny 人工“全部正常，通过”继续有效。
- 原实现 f45cb96、人工验收记录 50bcff5；旧 11 项 Automation、4 项 Action PIE 和人工证据仍保留，不冒充本批重跑。
- 不自动开发角色行为状态机、受击／死亡、敌人或其余 P2；等待用户指定后续目标。
- 不 push，不提交 Saved 内隔离工程、半成品备份、日志、Binaries、Intermediate 或项目生成文件。

## 保留与排除项

- Content/SlayTheSpireDemo/UI/Widgets/WBP_BattleHUD_Native.uasset 为预存用户修改；SHA256 F896F7B59A91D4EC86AD73973451E19012B7523EE7D1D1ECEE2B570894E20F81，排除提交，不覆盖。
- 用户取消的 V2 保留未提交：tools/build_cat_b_blockout.py 修改、tools/cat_b_head.py、CatB_M1_Blockout_v2.blend、docs/references/metroidvania/cat-b/m1-revision2/。不继续细化、不混入本批。
