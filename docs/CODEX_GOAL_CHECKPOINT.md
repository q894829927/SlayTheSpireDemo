# Checkpoint — B 猫比例草模（Cat-B／M1）

日期：2026-11-02。分支：main。本批开始 HEAD：e56500fd5262fa706871593d99fd0863d27b7b97。
交付 HEAD 可用 `git log -1 -- docs/MetroidvaniaCatBlockoutM1.md` 定位。
状态：真实 Blender MCP 静态比例草模已制作、保存并重载验证；用户造型反馈待定，未封板。
范围：B猫基础体、两上衣、共用裤靴／手套／围巾、单右肩甲与剑；未制作骨骼蒙皮、动画或UE接入。

## 已完成

- 专用记录 docs/MetroidvaniaCatBlockoutM1.md；设计合同 docs/MetroidvaniaCatCharacterSpecification.md。
- Blender MCP实际创建独立场景CatB_M1_Blockout；代码 tools/build_cat_b_blockout.py，桥接 tools/blender_mcp_call.py。
- 文件 Content/SlayTheSpireDemo/Metroidvania/Characters/CatB/Source/CatB_M1_Blockout.blend 已原生整理成普通可打开文件，并独立重载验证。
- 最终.blend SHA256为41cefb7865c702b34079d4391e1e374e3cbfec4728b562cff959f0d055739147。
- tools/validate_cat_b_blockout.py 实际通过：总高174.511cm、头顶159.9405cm、约5.73456头身、肩袖接合宽47.4cm、含右肩甲52.7126cm、腰带扣中心90.2cm、尾控制中心折线70cm、剑局部跨度85cm。
- 四种静态组合（两上衣×肩甲开关）通过；身体和共用件的对象身份、网格身份、变换不变，上衣互斥。使用Layer Collection.exclude一个开关控制视口与渲染。
- 最终图 docs/references/metroidvania/cat-b/m1-blockout/：两上衣×肩甲开关4张、front.png、profile.png，共6张900×1000真实EEVEE渲染。
- validation.json、measurements.json、live-preservation.json记录实际结果；原Scene的Camera/Cube/Light类型与变换、原文件路径均保持，当前窗口已有新草模与3D视图。
- 默认显示上衣01＋右肩甲；独立文件不包含用户原先3对象。当前现场仍保留原Scene，新模型单独存盘。
- M1文档、DevelopmentPhases、Validation及规格当前状态已同步。

## 验证与边界

- 实际执行MCP创建、原场景保护检查、原生独立保存重载、静态尺寸／部件检查和6张渲染；源码AST与git diff --check通过。
- 证据只覆盖静态M1；没有UE构建、Automation、PIE、动画／蒙皮、FBX导出或实际游戏镜头验证。
- USER ACTION REQUIRED：在Blender或预览中查看头身比例、猫脸、耳尾与严格侧面轮廓；切换两上衣及肩甲确认外观。不能将无反馈记为通过。
- 下一步先处理比例反馈，再进入完整静态模型、拓扑／UV／材质细化；后续统一骨架、动作和UE接入各自验收。
- 既有3C-A手感人工待验及已通过Gameplay测试保持，见其实施记录；本批没有改变玩法合同。

## 工作区保护与提交

- 只提交本批模型源文件、制作／检查脚本、静态渲染、证据与相关文档；不push，不提交Saved／工具安装目录或.blend1。
- Content/SlayTheSpireDemo/UI/Widgets/WBP_BattleHUD_Native.uasset是预存用户修改，排除提交；SHA256仍为F896F7B59A91D4EC86AD73973451E19012B7523EE7D1D1ECEE2B570894E20F81。
- 无C++、现有UE地图、输入、碰撞、默认入口、Legacy资产或插件设置变更；未使用桌面鼠标键盘控制。
