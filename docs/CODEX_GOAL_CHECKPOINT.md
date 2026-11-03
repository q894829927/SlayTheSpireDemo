# Checkpoint — AnimBP迁移已实施，攻击身体协同修正

日期：2026-11-03。当前HEAD：5f9984c（B提交前）。分支main。
用户授权A入口整理→B真实AnimBP，保留跑跳近战，优先UE MCP，不用桌面自动控制。
A已提交5f9984c。B代码、真实ABP/BP配置、生成构建、图编译保存重载、12/12聚焦、精确PIE实例均通过。
B人工USER_REPORTED_FAIL：用户说“攻击动作只有手动，其他部位没动，显得很僵硬”。不能推断其它人工项通过。

## 当前证据
- docs/MetroidvaniaStateMachineImplementation.md与references/metroidvania/state-machine/b-*.json。
- B最终12/12，0errors，101缺meshhand_r警告（故障注入100、Manny.Reset1），3.7493181229s。
- 先前两轮失败已修：fixture销毁后raw pointer改weak、R物理落地等待；UE5.8新transition默认inertial fallback关闭。
- 最后生成/构建PASS11.06s/20.64s；Saved/Logs/StateBProjectFilesBlend.log、StateBBuildBlend.log。
- 新ABP真实5态20边、19骨骼、6clip；Final输出仅ABP，原生只snapshot/math；无Tests运行依赖。
- 63受保护文件原SHA；只有新ABP和BP AnimClass授权资产变化。
- 当前Editor PID117728，L_MV_3CLab PIE，手工反馈已返回；无自动input，one-shot检查callback已退役。
- Saved/StateBInteractive.py及StateBStandardTransitions.py都退役为无操作，不要重放已执行脚本。

## 下一步
1. B独立本地提交（人工明确失败/待修，不封板），不要push。
2. 根据最新反馈补全攻击身体协同。已找到UE官方High/Characters/Content/Mannequins/Anims/Unarmed/Attack/MM_Attack_01/02/03及MM_ChargedAttack。
   three_c_design查到原clip还引用SKM_Manny(非Simple)与LS_Attack编辑源，需原生确认hard/soft并修正新副本引用；不要直接复制Combat Montage（依赖TP_ThirdPerson/Notify Gameplay）。
   movement_progress只读研究真实body clip+现有phase/time evaluator与上身层方案，尚未开始此轮代码/资产修改。
3. 先真实采样候选动作再选clip；保持原生伤害时序与手感规则。需要用户再次验收连续攻击身体协同。
4. 增量生成/构建、相关自动门禁/实际图/PIE，文档与单独本地提交。

## 保留排除
Config/DefaultEditor.ini、WBP_BattleHUD_Native.uasset为既有用户修改。
Cancelled Cat-B V2：tools/build_cat_b_blockout.py、tools/cat_b_head.py、CatB_M1_Blockout_v2.blend、m1-revision2目录保留排除。
Saved/Binaries/Intermediate/解决方案文件不提交；不push。
