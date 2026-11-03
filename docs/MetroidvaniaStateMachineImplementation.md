# 平台角色状态机实施记录

日期：2026-11-03。方案基线：`eab3bb3`；代码基线：`fe1cdb7`。
用户已授权：先整理行为入口，再迁移 AnimBP，保留跑跳与近战手感，优先 UE MCP，必要编辑器操作交由用户。
专用合同为 [状态机方案](MetroidvaniaStateMachinePlan.md)。当前状态：**A COMPLETE／VALIDATED；B 尚未切换。**

## A：统一行为请求与取消

Character 集中生命周期、取消期间和跨动作准入，新增角色攻击请求；Controller 攻击走角色入口。
保留组件公开请求的兼容性，Melee／Movement 直接调用也先检查 Character，随后由组件检查其原有数值、冷却和资源。
没有另存可变 ActionState、攻击／冲刺布尔真值或重复计时器。

- 攻击期间仍可接收原单槽缓冲；补刀开始前重新检查准入。
- 冲刺期间的跳跃保持原输入缓冲，生效前不消耗跳跃次数；普通移动和跳攻继续并行。
- R、落坑与 EndPlay 共用取消清理；先清输入意图再取消冲刺。R 保留原位置及资源复位，EndPlay 关闭入口而不传送。
- 命中回调同步取消后，不继续旧攻击的后续目标或覆盖新攻击的采样状态。
- 新增断言复用既有 fixture，覆盖组件绕过、冲刺期间跳跃缓冲、同步复位和有效对象结束生命周期后的入口关闭。

### 自动门禁

| 检查 | 当前状态 |
|---|---|
| 规定工程生成／Editor 构建 | PASS，8.97 s／110.71 s；`Saved/Logs/StateAProjectFiles.log`、`StateABuild.log` |
| `SlayTheSpireDemo.Metroidvania` 聚焦套件 | UE MCP 显式执行 11／11 PASS、0 errors，3.2518747 s；[a-automation.json](references/metroidvania/state-machine/a-automation.json) |
| 旧地图、资源与用户改动保护 | SHA 核对通过，包含源模板、独立副本、角色 BP、两张地图、材质、用户 HUD 与 Editor 配置；[a-preservation.json](references/metroidvania/state-machine/a-preservation.json) |

本次 11 项包含既有 Movement 4、Melee 4、Manny 3，用例内部新增断言而未增加套件数量。
实际报告保留 101 条缺少 mesh 时读取 `hand_r` 的警告：故意清空网格用例 100 条、`Melee.BufferAndReset` 1 条；不记为零警告。
开始攻击回调内复位已有运行断言；命中回调取消后的时钟快照保护另有源码审查，不将其宣称为独立用例通过。

A 没有动画或布局变更，不单独新增人工视觉门禁。B 的动画迁移需要用户实际 PIE 验收。
A 形成独立本地提交后开始 B 的实现。

## B：可视化 AnimBP 迁移

当前仅完成原生接口可行性研究，没有创建或切换新 AnimBP。
现有 UE MCP 能处理资产、编译与通用节点，但完整状态／转场创建缺少反射接口；
拟使用现有 Editor-only Tests 模块内的固定原生建图函数调用 UE Schema，实际生成状态、转场与骨骼节点。
不新增插件或运行时模块；生成后的真实资产仍通过 UE MCP 检查和打开。

最终姿势链、快照、二段跳重启、落地不锁输入、RootLock 与持剑修饰按方案执行。
构建、图编译／保存／重载、聚焦自动化、真实 PIE 和人工反馈将记录实际结果，当前均未通过本批执行。
