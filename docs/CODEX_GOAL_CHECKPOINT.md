# Checkpoint — Wave 1D 组合检查已完成，待用户观感与鼠标回执

日期：2026-11-12。分支：`main`。本批基线 HEAD：`354fadb6c1b693e057091117573c12c9d467c0e3`。
本记录与第 5 步测试／证据同批提交；当前批次版本用 `git log -1 --format=%H -- docs/references/wave1d/step5/README.md` 定位。

## 已完成

- 第 1–4 步实现分别提交于 `b3449ff`、`288cc36`、`02acef2`、`b4dd547`。
- 能力数值规则批 `354fadb`：能力自身效果及持续反应不受力量、敏捷、脆弱等外部数值修饰，已写入项目 AGENTS 与架构文档；聚焦 3／3 通过。无惧疼痛文案保持“每消耗一张牌，获得 n 格挡。”。
- 第 5 步新增六项组合测试及三项相关回归通过。工程生成 5.68 s、最终 Development Editor Win64 构建 6.80 s；首轮 MCP 5／6，G6 夹具修正后 4／4，顺序断言补强后命令行单项 1／1，其余有效证据复用。
- MCP 生产地图验证双能力、Burning Pact／Warcry、多选与 G6 采样、抽牌边界、日晷／算盘、G9 排队与结束回合、播放中 Skip 后恢复；实际状态、日志及截图见[验收记录](references/wave1d/step5/README.md)。
- 运行时代码、生产资产未改；临时地图配置与 HUD CDO 原值恢复。PIE、observer、任务自有编辑器及最终单项测试进程均已退出。

## 下一步

`USER ACTION REQUIRED`：确认／结束按钮的真实鼠标点击、完整连续动画观感，按[中文操作步骤](references/wave1d/step5/README.md#user-action-required--鼠标按钮与连续动画) 检查；已合并第 4 步观感待办。
MCP 单击按钮本次只取得焦点，Enter 已完成对应流程；拖拽、选择、数值、身份、队列与恢复证据保留。
取得回执后处理实际反馈，再进入第 6 步汇总；全部门槛通过才封板。继续 `main`、独立本地 commit、不 push。
不扩展 Sentinel、Card Trigger Source 或其他独立卡牌机制。

## 工作区保护

保留并排除 `Config/DefaultEditor.ini`、`Content/SlayTheSpireDemo/UI/Widgets/WBP_BattleHUD_Native.uasset`、`tools/build_cat_b_blockout.py`、`tools/cat_b_head.py`、`Content/SlayTheSpireDemo/Metroidvania/Characters/CatB/Source/CatB_M1_Blockout_v2.blend`、`docs/references/metroidvania/cat-b/m1-revision2/`。
不提交 Saved、Binaries、Intermediate、解决方案等本地生成文件。Metroidvania 攻击保持 `USER_DEFERRED`。
