# Checkpoint — 分层状态机迁移 A → B

日期：2026-11-03。分支：main。当前 HEAD（A 提交前）：eab3bb3。
用户明确授权先整理行为入口、再迁移 AnimBP，保留跑跳／近战，优先UE MCP，必要编辑器操作由用户执行。
专用合同 docs/MetroidvaniaStateMachinePlan.md；执行证据 docs/MetroidvaniaStateMachineImplementation.md。
状态：A COMPLETE／VALIDATED，待独立提交后开始 B。当前尚未创建或切换 ABP_MVCharacter。

## 已完成

- A：Character集中请求与取消；Controller攻击走Character；组件兼容入口先经角色准入，再各自校验数值与资源；Melee缓冲补刀重新准入。
- R／落坑／EndPlay共享清理，清pending先于取消dash，退出关闭入口。保留原数值、物理模式／预算及伤害阶段，没有新增ActionState真值或Hurt／Dead。
- 源码／既有fixture补测7文件已完成，Root已审查。
- 规定生成PASS8.97s、Editor构建PASS110.71s；Saved/Logs/StateAProjectFiles.log、StateABuild.log。
- UE MCP显式11项PASS11/11、0errors、3.2518747s，101条无mesh的hand_r警告（故障注入100、Melee.BufferAndReset1）。docs/references/metroidvania/state-machine/a-automation.json。
- 源模板、29副本、角色BP、两图、材质、用户HUD／Editor配置SHA核对通过；a-preservation.json。
- A无视觉变化，不新增人工门禁；不要为B重新从头执行A。

## 下一步

1. 完成A独立本地提交，使用git log -1 -- docs/MetroidvaniaStateMachineImplementation.md定位。
2. B：原生UMVAnimInstance改为只读快照／姿态数学，真正AnimBP负责Locomotion、冲刺覆盖、RootLock、3右臂与15手指修饰；二段跳／冲刺／复位要重启，落地不锁输入，伤害仍原生阶段。
3. 已读本机UE5.8可行性：通用MCP能管理资产/节点，但状态创建缺反射API；用现有Editor-only Tests里的固定UFUNCTION作者工具，通过UE Schema生成真实状态/转场/图；可使用UnrealEd、AnimGraph、BlueprintGraph、AssetTools、AnimGraphRuntime私有依赖，不新增插件或runtime模块。
4. 核心API：UAnimBlueprintFactory，FGraphNodeCreator，FEdGraphSchemaAction_NewStateNode::SpawnNodeFromTemplate，UAnimStateTransitionNode::CreateConnections，标准ModifyBone/TwoWayBlend/Sequence节点，SetPinVisibility，UK2Node_VariableGet::SetFromProperty，FKismetEditorUtilities::CompileBlueprint。
5. B实施后按影响构建／自动化／图编译重载／真实PIE，最后把干净PIE交用户做中文视觉与手感验收。当前没有B通过证据。

## 当前会话与排除

- 单Editor PID12680，StateAInteractive.log；MCP http://127.0.0.1:8000/mcp，Saved/manny_mcp.py由本机已装MCP SDK调用。没有自动输入脚本。
- 用户已授权正常自动关闭UE；源码构建前停止PIE，dirty查询应在非PIE执行，正常关闭不强杀。
- Config/DefaultEditor.ini预存修改，SHA25920E87560682479062A06AFEF5E0046D23789E72200634D852BECBE1DB407B；HUD用户修改SHAF896F7B59A91D4EC86AD73973451E19012B7523EE7D1D1ECEE2B570894E20F81。保持排除。
- Cat-B V2取消项：tools/build_cat_b_blockout.py、tools/cat_b_head.py、CatB_M1_Blockout_v2.blend、m1-revision2目录均保留排除。
- 不提交Saved、Binaries、Intermediate、.sln/.slnx或工具安装目录；不push。
