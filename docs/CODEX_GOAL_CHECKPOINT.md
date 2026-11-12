# Checkpoint — 岿然不动内容批已完成

日期：2026-11-13。分支：`main`。
本批基线 HEAD：`bc4396b`；运行时代码：`edbb11eab71f2bd0494b82d9a670bd127b4fcdca`。
Wave 1D 封板提交：`b79a60f281a90709227e0c1d5f62acc7fe06335e`。

## 已完成

- 文档现状校正已独立提交 `bc4396b`，坚毅为已有内容，Wave 1D 当前状态一致；现有卡牌数值保持。
- 岿然不动 CardData 与 Rare 技能样式配置完成；资产校验／新编辑器重载、MCP 基础／升级和双能力联动 PIE、操作恢复通过，见[本批记录](references/impervious/README.md)。本批不改 C++，复用有效构建与通用测试证据。
- **Wave 1D COMPLETE／VALIDATED／SEALED**。六步汇总、精确版本、构建／自动化范围及录像见[封板记录](references/wave1d/step6/README.md)。
- 本批卡组和后台节流等临时设置已恢复；新会话核对原地图配置一致，PIE、observer、任务编辑器均退出。只保存新增卡牌及 StyleSet，现有卡牌资产保持。
- 本批内容、文档及验收证据独立本地提交，不 push。

## 下一步

本次文档和内容两批均已完成，无剩余验收门槛。后续卡牌扩展由用户确定；本批提交可用 `git log -1 --format=%H -- Content/SlayTheSpireDemo/Data/Cards/Ironclad/Skills/DA_Card_Impervious.uasset` 定位，不 push。
Sentinel、Card Trigger Source、完整整牌批次验证及其他机制均未在本批展开。
Metroidvania 攻击保持 `USER_DEFERRED`。

## 工作区保护

保留并排除本批开始前已有修改：`Config/DefaultEditor.ini`、`Content/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel.umap`、`Content/SlayTheSpireDemo/UI/Widgets/WBP_BattleHUD_Native.uasset`、`tools/build_cat_b_blockout.py`、`tools/cat_b_head.py`、`Content/SlayTheSpireDemo/Metroidvania/Characters/CatB/Source/CatB_M1_Blockout_v2.blend`、`docs/references/metroidvania/cat-b/m1-revision2/`。
本批原始结果在 `Saved/Impervious/`、`Saved/Logs/ImperviousReloadPIE.log`；Wave 1D 历史结果在 `Saved/Wave1DStep6/`。Saved、Binaries、Intermediate、解决方案不提交。
