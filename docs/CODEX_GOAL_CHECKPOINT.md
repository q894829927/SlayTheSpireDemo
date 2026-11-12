# Checkpoint — 能力数值规则已确定，接续 Wave 1D 第 5 步

日期：2026-11-12。分支：`main`。本批基线 HEAD：`b4dd547f7cc8ad303ea0910f7f49e57117724574`。
本记录与规则／测试同批提交，可用 `git log -1 -- AGENTS.md` 定位该批。

## 已完成

- 第 1–4 步实现分别提交于 `b3449ff`、`288cc36`、`02acef2`、`b4dd547`。
- 用户明确总规则：能力牌自身效果及其持续能力反应不受力量、敏捷、脆弱等外部数值修饰。已写入项目 AGENTS 与架构文档。
- 无惧疼痛保留基线固定格挡，运行时代码和资产未变。文案仍为“每消耗一张牌，获得 n 格挡。”。
- 工程生成 4.74 s、Development Editor Win64 构建 36.60 s，通过。新进程经 UE MCP 执行 3／3 聚焦用例通过，0 错误、0 警告。
- 新增回归证明敏捷与脆弱并存时，无惧疼痛仍得 6／7，普通防御预览与结算为 7。详见 [Validation](Validation.md)。

## 下一步

用户已授权第 5 步组合验收：双能力、Burning Pact、Warcry、多选消耗、抽牌边界、遗物队尾、G6／G9。
继续 `main`，复用有效证据，PIE 优先现有 UE MCP；完成相关测试、文档与独立本地 commit，不 push。
当前任务自有编辑器 PID 记录在 `Saved/Wave1DPowerRule/editor-pid.txt`，已载入生产地图、未启动 PIE。

`USER ACTION REQUIRED`：第 4 步连续动画观感，[具体步骤](references/wave1d/step4/README.md#待用户检查连续动画观感)。第 5 步继续完成工具可覆盖部分；未取得剩余回执前不封板。
第 6 步未开始。不扩展 Sentinel、Card Trigger Source 或其他独立卡牌机制。

## 工作区保护

保留并排除 `Config/DefaultEditor.ini`、`Content/SlayTheSpireDemo/UI/Widgets/WBP_BattleHUD_Native.uasset`、`tools/build_cat_b_blockout.py`、`tools/cat_b_head.py`、`Content/SlayTheSpireDemo/Metroidvania/Characters/CatB/Source/CatB_M1_Blockout_v2.blend`、`docs/references/metroidvania/cat-b/m1-revision2/`。
不提交 Saved、Binaries、Intermediate、解决方案等本地生成文件。Metroidvania 攻击保持 `USER_DEFERRED`。
