# Checkpoint — Wave 1D 已封板

日期：2026-11-13。分支：`main`。
实现及最终 PIE HEAD：`edbb11eab71f2bd0494b82d9a670bd127b4fcdca`。
本记录与封板同批提交；封板提交用 `git log -1 --format=%H -- docs/references/wave1d/step6/README.md` 定位。

## 已完成

- **Wave 1D COMPLETE／VALIDATED／SEALED**。六步汇总、精确版本、构建／自动化范围及录像见[封板记录](references/wave1d/step6/README.md)。
- 第 1–5 步、能力固定收益、普通出牌失败返回和 Trigger＋Effects 描述的有效证据已衔接；本批没有代码改动，未重跑构建或 Automation。
- MCP 生产地图补验鼠标确认／结束回合；连续录像覆盖两种能力离场、Burning Pact、Warcry、洗牌、多选和恢复。原第 4／5 步人工待办全部关闭。
- 地图临时配置、燃烧契约选择数、后台节流原值均恢复；PIE、observer、任务自有编辑器退出。生产资产未保存。
- 本批只提交文档和验收证据，独立本地 commit，不 push。

## 下一步

Wave 1D 无剩余门槛。后续卡牌扩展由用户选择独立批次；Sentinel、Card Trigger Source、完整整牌批次验证及其他机制均未在本批展开。
Metroidvania 攻击保持 `USER_DEFERRED`。

## 工作区保护

保留并排除本批开始前已有修改：`Config/DefaultEditor.ini`、`Content/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel.umap`、`Content/SlayTheSpireDemo/UI/Widgets/WBP_BattleHUD_Native.uasset`、`tools/build_cat_b_blockout.py`、`tools/cat_b_head.py`、`Content/SlayTheSpireDemo/Metroidvania/Characters/CatB/Source/CatB_M1_Blockout_v2.blend`、`docs/references/metroidvania/cat-b/m1-revision2/`。
本地原始结果在 `Saved/Wave1DStep6/`、`Saved/Logs/Wave1DStep6PIE.log`；Saved、Binaries、Intermediate、解决方案不提交。
