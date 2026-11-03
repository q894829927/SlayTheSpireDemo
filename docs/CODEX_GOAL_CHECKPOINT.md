# Checkpoint — 可编辑角色 Blueprint

日期：2026-11-03。分支：main。当前 HEAD（本批提交前）：2c90d12。
本批提交用 `git log -1 -- Content/SlayTheSpireDemo/Metroidvania/Characters/Manny/BP_MVCharacter.uasset` 定位。
状态：COMPLETE／VALIDATED。已补齐用户期望的角色 BP，原图默认生成该 BP，实际重载、装配与 PIE 核验通过。

## 已完成与实际证据

- 上一批只有 29 个模型／骨架／动作／材质等资源副本，当前新增 /Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/BP_MVCharacter，直接继承原生 MVCharacter。
- 通过实际 UE MCP BlueprintTools.create 创建，warnings_as_errors=true 编译通过，仅保存此 BP。实际读取图：ConstructionScript 为空函数，EventGraph 仅默认事件入口且没有执行链；Gameplay 仍继承原生。
- MVGameMode 默认 Pawn 改为 BP_MVCharacter_C，资源缺失时保留原生 MVCharacter 回退；不修改旧地图或 GameMode Override。
- NativeAssembly 新增直接父类／默认 Pawn／独立位置 BP 实例及实际网格、UMVAnimInstance 检查，旧 native fixture 保持。
- 规定工程生成 PASS 5.97 s、Editor 构建 PASS 28.42 s；Saved/Logs/MannyBPProjectFiles.log、MannyBPBuild.log。
- 扩展 NativeAssembly 通过 MCP 显式 RunTests 1／1 PASS，0 errors／warnings，0.61097753 s。不将旧报告加总或冒充其他用例重跑。
- BP 干净重载为 BS_UP_TO_DATE，父类 MVCharacter，GameMode CDO 默认 Pawn 为 BP_MVCharacter_C，网格变换与 native CDO 完全相同。
- 原 L_MV_3CLab 真实 PIE 受控玩家是 BP_MVCharacter_C，MVPlayerController 控制，模型为 Manny 副本，实际动画为 MVAnimInstance；未注入输入、未保存地图；一次性只读观察器已退役。
- 只读脚本曾误用未公开的 parent_class 字段及 get_pawn 名称，改用实际公开的 get_blueprint_parent_class、get_controlled_pawn 后验证通过；未为此改 BP 或 C++，没有重复构建／装配测试。
- 资源校验工具允许独立角色目录新增 BP，原 29 资源仍逐项验证；实际 additional_assets 仅此 BP，旧副本、原模板、两张地图、材质与用户 HUD SHA 保持。
- 证据 docs/references/metroidvania/manny/bp-{creation,assembly,pie,resource-reload}.json 及 bp-editor.png。
- PIE 已通过 MCP 停止，角色 BP 已选择并打开；当前为数据蓝图默认值页，可由用户点击 Open Full Blueprint Editor 查看组件和图。Saved 启动检查入口已退役为提示，不运行自动输入。

## 下一步与边界

- 当前请求完成，无新增人工门禁。BP 是角色配置入口；动画仍由原生 MVAnimInstance 驱动，没有新增 AnimBP、动作状态机或受击／死亡机制。
- 原 Manny 实现 f45cb96、人工验收 50bcff5、29 资源副本 2c90d12 的有效证据保留；不宣称本次重新做了整套手感或完整 P2。
- 等待用户指定后续目标；若要将动画或行为迁入状态图，应按单独授权范围实施。
- 本地独立提交，不 push；不提交 Saved 内日志、备份、启动入口或生成文件。

## 保留与排除项

- Config/DefaultEditor.ini 是本批开始前已有修改；SHA256 25920E87560682479062A06AFEF5E0046D23789E72200634D852BECBE1DB407B 保持，排除提交。其既有末尾空行不在本批修整范围。
- Content/SlayTheSpireDemo/UI/Widgets/WBP_BattleHUD_Native.uasset 为预存用户修改；SHA256 F896F7B59A91D4EC86AD73973451E19012B7523EE7D1D1ECEE2B570894E20F81 保持，排除提交。
- 用户取消的 Cat-B V2 保留未提交：tools/build_cat_b_blockout.py 修改、tools/cat_b_head.py、CatB_M1_Blockout_v2.blend、docs/references/metroidvania/cat-b/m1-revision2/。不继续细化、不混入本批。
