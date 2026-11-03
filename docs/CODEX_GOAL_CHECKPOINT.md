# Checkpoint — 状态机迁移完成，攻击观感按用户要求后续调整

日期：2026-11-03。B基线HEAD：b7d0144，分支main；C实现与本文件同批提交，使用 `git log -1 -- docs/CODEX_GOAL_CHECKPOINT.md` 定位收口提交。
用户要求优先UE MCP，必要UI由用户操作；无桌面自动控制。

## 已完成
- A入口准入/取消整理提交5f9984c；B真实AnimBP迁移提交b7d0144。
- B五态20转场、外层Dash、19骨骼链、6Evaluator时钟、原生仅snapshot/math；12/12通过。
- B用户反馈只有手臂动很僵，已如实记录FAIL后独立提交。
- C新增本地Epic MM_Attack_01完整身体动势，静止全身、跑/空上身，旧手臂/手指控制随AttackAlpha淡出；Gameplay时序/输入规则不变。
- 新增真实骨骼对照测试，C最终MCP聚焦13/13、0errors、100故障注入warning、3.7474827766s；证据docs/references/metroidvania/state-machine/c-*.json。
- C规定生成8.14s/Build78.01s PASS；1条Editor helper旧GetObjectsWithOuter重载C4996（未处理，不影响当前构建）。
- 新clip原生复制/骨架重绑/编辑软引用清理、图编译保存/重载、精确PIE生成类与依赖检查PASS。
- 64保护文件SHA保持，含原模板、本地原29副本、B角色BP、地图/材质/用户HUD与Editor配置。只有新clip+AnimBP资产变化。
- 4临时原始攻击候选已从Content移回Saved/AttackCandidatePackages，正式Content仅新增选中片段。

## 用户最终回执与边界
- “其余操作和图调试都正常”：跑跳、冲刺、复位与AnimBP调试USER_REPORTED_PASS。
- 攻击：“仍有问题，先暂时这样吧，下一步再调整”：USER_DEFERRED，攻击观感仍未通过，禁止写全3C/攻击封板。
- 用户明确要求先保留当前，不继续本轮视觉调参。本文件随收尾文档和独立本地C提交保存，不push。
- 后续由用户启动下一步时再调整专用持剑动画/武器方向/身体协同，不自动展开新玩法。

## 编辑器与脚本
- Editor PID57548，PIE已停止，已通过MCP打开ABP_MVCharacter。
- 预览回调已retire204；资产/角色只读one-shot回调已退役，无自动输入。
- Saved/AttackBodyInteractive.py、AttackBodyPreviewBridge.py已改为无操作，保留executed副本供记录。
- Saved/AuthorMannyAttackBody.py有SHA/重复升级拒绝保护；收尾退役，不要重放资源制作脚本。
- 实施真相见docs/MetroidvaniaStateMachineImplementation.md；checkpoint只记录执行状态。

## 必须保留与排除
Config/DefaultEditor.ini、WBP_BattleHUD_Native.uasset为原用户修改。
取消的Cat-B V2：tools/build_cat_b_blockout.py、tools/cat_b_head.py、CatB_M1_Blockout_v2.blend、m1-revision2目录保留排除。
Saved/Binaries/Intermediate/解决方案文件不提交；不push。
