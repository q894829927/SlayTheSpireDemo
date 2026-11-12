# Checkpoint — 卡名样式已完成

日期：2026-11-13。分支：`main`。
本批验收基线 HEAD：`ef739dc811aec1770debc63751e881777df55dd1`，加本批 Native 卡名字体与字号配置。
本记录与实现同批提交；交付提交可用 `git log -1 --format=%H -- docs/CardUIAuthoringWorkflow.md` 定位。

## 已完成

- 对照原版游戏文件，卡名使用已有 `NotoSansMonoCJKsc-Regular_Font`；字号按用户要求从 11.25 调为 10.5。普通白色 `#FFFFFF`、升级黄绿色 `#7FFF00` 保持。
- Blueprint 编译、保存、新编辑器重载、资产验证通过；MCP 生产地图九种普通卡面和三档升级代表通过。三张升级代表出牌后能量 27、手牌 6、敌人 141／150、玩家 8 格挡，操作恢复。临时配置已恢复，PIE 已停止，见 [Validation](Validation.md)。
- [卡名制作规范](CardUIAuthoringWorkflow.md#卡名字体与颜色)与专门设计文档已同步。本批没有 C++ 改动，复用前批相关测试证据。
- 前批 `ef739dc` 已完成 Red 九种样式、编辑器校验与 18 组生产映射测试；构建、CFV 5／5、14 个资产验证及 MCP PIE 证据继续有效，见[工作流记录](references/card-ui-workflow/README.md)。
- 岿然不动内容批已提交 `f3125e2`；Wave 1D 保持 **COMPLETE／VALIDATED／SEALED**，封板提交 `b79a60f`，历史证据继续有效。

## 下一步

本轮卡名样式调整已完成；以后新增卡牌按统一流程执行。未启动新的卡牌机制或内容批，不 push。
Sentinel、Card Trigger Source、完整整牌批次验证未在本批展开；Metroidvania 攻击保持 `USER_DEFERRED`。

## 工作区保护

保留并排除本批开始前已有修改：`Config/DefaultEditor.ini`、`Content/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel.umap`、`Content/SlayTheSpireDemo/UI/Widgets/WBP_BattleHUD_Native.uasset`、`tools/build_cat_b_blockout.py`、`tools/cat_b_head.py`、`Content/SlayTheSpireDemo/Metroidvania/Characters/CatB/Source/CatB_M1_Blockout_v2.blend`、`docs/references/metroidvania/cat-b/m1-revision2/`。
卡名批原始日志与 MCP 结果在 `Saved/CardTitleStyle/`，必要截图及汇总数据在 `docs/references/card-title-style/`；前批工作流证据在 `docs/references/card-ui-workflow/`。Saved、Binaries、Intermediate、解决方案不提交。
