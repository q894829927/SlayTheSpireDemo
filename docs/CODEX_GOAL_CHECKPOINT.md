# Checkpoint — B 猫造型与规格（Cat-B／M0）

日期：2026-11-02。分支：main。本批开始 HEAD：7c12d5d16028f95dff0d7be37bd92896ed3795a1。
交付 HEAD 可用 `git log -1 -- docs/MetroidvaniaCatCharacterSpecification.md` 定位。
状态：用户已选定 B 猫，造型规格与双上衣参考已形成；实际建模、骨骼、动画与 UE 接入尚未开始。
当前授权范围是“确定造型和规格”，没有将新角色资产或 3C 人工体验标记为已验收。

## 本批完成

- 专用规格：docs/MetroidvaniaCatCharacterSpecification.md。
- 灰白短毛、黄绿色猫眼、修长卡通猫人；耳尖总高目标174cm、头顶约160cm、约5.75头身、尾长约70cm，换装共用腰线约90cm。
- 上衣01藏蓝短夹克＋浅内衫；上衣02浅衬衣＋灰橄榄短马甲；共用裤靴、手套、短红围巾与单手直剑，单右肩甲独立拆装。
- 共用身体、骨架、绑定姿势、腰线与覆盖分区；两上衣互斥显示，后续换装需通过双上衣及肩甲装卸的动作检查。
- 动作清单覆盖待机、跑步、长短跳的起跳／上升／下落、二段跳、落地、冲刺、地面／空中挥剑与复位；攻击仍对齐0.08/0.10/0.16s Gameplay窗口。
- 选定B原画及双上衣对照图、完整提示词和来源记录已保留于 docs/references/metroidvania/cat-b/；使用内置imagegen生成／编辑。
- DevelopmentPhases、Validation已同步本轮仅设计交付的范围与后续中文验收门禁。
- 本轮只检查文档、图片及引用；没有UE构建、Automation、PIE或Blender建模操作。

## 下一步

- 进入建模阶段时，先按专用规格做B猫身体比例与两上衣共用接口的草模，重点检查严格侧面轮廓与尾根开口。
- 后续顺序：静态模型与换装部件 → 统一骨架与蒙皮 → 动作 → UE导入和实际镜头验收。
- 保留当前可试玩角色与地图；新模型通过相应门禁后再替换表现。
- 3C-A既有测试与人工待验状态见 docs/Metroidvania3CImplementation.md 和 docs/Validation.md；本轮规格不改变Gameplay或补记人工通过。
- 前批保存恢复已提交7c12d5d；其详细故障、备份与验证记录见上述专用文档。本轮未重新检查当时记录的Editor进程状态。

## 工作区保护与提交

- 只提交本批设计文档、参考图片与提示词、状态记录；不push，不加入Saved、Intermediate、生成解决方案或工具安装目录。
- Content/SlayTheSpireDemo/UI/Widgets/WBP_BattleHUD_Native.uasset仍为任务前用户修改，排除提交；SHA256为F896F7B59A91D4EC86AD73973451E19012B7523EE7D1D1ECEE2B570894E20F81。
- 没有修改C++、现有UE角色／地图、输入、碰撞、默认入口、插件设置或Legacy资产。
