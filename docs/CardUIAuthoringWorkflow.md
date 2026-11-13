# 卡牌 UI 配置与验收流程

更新：2026-11-13。适用于后续卡牌新增、卡面样式与资源修改。
沿用 [CFV-3 已封板契约](CFV3StyleSetResolverExecution.md)，本文补充生产资源完整性与日常制作流程。

## 卡面如何选样式

```text
CardData：CardType / Rarity / CardColor / CardArt
→ CardInstance 的基础／升级状态
→ 冻结的卡面数据
→ WBP_BattleCard_Native + DA_CardFaceStyleSet
→ 背景、卡框、标题栏、费用球和文字
```

| 配置 | 决定的 UI | 配置位置 |
| --- | --- | --- |
| `CardType = Attack / Skill / Power` | 攻击／技能／能力的背景、卡框形状和类型文字 | CardData |
| `Rarity = Common / Uncommon / Rare` | 灰／蓝／金色卡框与标题栏 | CardData |
| `CardColor` | 对应颜色的三种背景和费用球 | CardData；StyleSet 的 `ColorStyles` |
| `CardArt` | 卡牌插画 | CardData |
| 升级状态 | 名称 `+`、升级名称颜色、有效费用和效果描述 | CardInstance 与现有描述／预览入口 |

升级不改变牌型和稀有度。`Basic / Special / Curse` 稀有度继续使用 Common 外观；`Status / Curse` 牌型继续使用 Skill 形状，保留既有语义枚举。
UI 按元数据选资源，不按卡名、资产文件夹或 Effect 类型猜牌型。例如岿然不动必须显式配置 `Skill + Rare + Red`，使用金色技能框。

## 统一生产样式

- 卡面：`/Game/SlayTheSpireDemo/UI/Widgets/WBP_BattleCard_Native`
- 样式：`/Game/SlayTheSpireDemo/Data/Styles/DA_CardFaceStyleSet`
- 图集根目录：`/Game/SlayTheSpireDemo/UI/Textures/CardUI/Cropped/`

当前 Red 已配置 `bg_attack_red`、`bg_skill_red`、`bg_power_red` 和 `card_red_orb`。三档稀有度均须具备标题栏及三种卡框：

| 牌型 | Common（灰） | Uncommon（蓝） | Rare（金） |
| --- | --- | --- | --- |
| 攻击 | `frame_attack_common` | `frame_attack_uncommon` | `frame_attack_rare` |
| 技能 | `frame_skill_common` | `frame_skill_uncommon` | `frame_skill_rare` |
| 能力 | `frame_power_common` | `frame_power_uncommon` | `frame_power_rare` |
| 标题栏 | `banner_common` | `banner_uncommon` | `banner_rare` |

采用现有 `512` 图集资源。每层配置包含贴图、位置和尺寸：纹理设计空间为 **300×420**，外部卡面 **150×210**，由现有 ScaleBox 缩放。标题、费用、类型、描述和插画的布局继续由 Widget Designer 管理。
新增稀有度资源时复用同牌型已确认的位置与尺寸，并观察实际卡框贴合情况；不能只填贴图而留下零尺寸。费用球、标题栏的负坐标是现有合法布局。

## 选中高亮

生产 Native 卡面通过 `Img_SelectionGlow` 在背景后显示金黄色选中轮廓。普通选牌、攻击瞄准、持牌拖动及待确认的多选卡牌共用这一显示入口，由现有选中状态驱动；鼠标悬停沿用抬升和放大。

- `DA_CardFaceStyleSet` 的 `AttackSelectionGlow`、`SkillSelectionGlow`、`PowerSelectionGlow` 分别使用已有 `bg_attack_silhouette`、`bg_skill_silhouette`、`bg_power_silhouette` 贴图；沿用每层贴图、位置和尺寸配置。
- 三种牌型及各稀有度统一使用 `SelectionGlowColor`：金黄色约 `#FFD050`、不透明度 `0.8`。取自原版 `AbstractCard.HOVER_IMG_COLOR` 的 `(1, 0.815, 0.314, 0.8)`，RGB 转换为 UE 线性颜色保存；稀有度仍由卡框和标题栏表达。
- 轮廓按原图的裁切尺寸、偏移和原始 `512×512` 中心对齐，再采用 `1.03` 的选中描边放大。攻击轮廓原图为 `308×421`，技能／能力为 `298×419`，不可统一拉伸为同一尺寸。标题带和费用球覆盖主体轮廓，沿用原版层次关系。
- 光边跟随卡牌移动和缩放，不参与鼠标命中。取消、切换或成功提交后随选中状态清除；待确认多选中的每张牌独立显示，确认后清除。
- 新卡复用此配置。修改共享高亮时，检查三种牌型×三档稀有度的贴合与裁切，并覆盖普通选择、取消、切换、多选和出牌后的清理。

原版参考来自本机 `desktop-1.0.jar` 的 `AbstractCard.renderImage`：瞄准／拖入出牌区使用金黄色，列表选择描边使用 `1.03` 放大；本项目将金色用于既有选中状态。`renderMainBorder`／`CardGlowBorder` 的青蓝扩散光用于可打出提示，与此选中配置分开。自动验证归入 `SlayTheSpireDemo.CFV.ProductionStyleMatrix`、`SelectionFeedback` 和 `StyleSetValidation`，实际输入与画面使用生产地图 MCP PIE 检查。

## 卡名字体与颜色

`WBP_BattleCard_Native.Txt_CardName` 统一使用下列配置，三种牌型、三档稀有度和升级名称共用：

| 项目 | 配置 |
| --- | --- |
| 简体中文字体 | `/Game/SlayTheSpireDemo/UI/font/zhs/NotoSansMonoCJKsc-Regular_Font`，Typeface `Default` |
| UE 字号 | **10.5**，按用户要求从 11.25 略微调小；居中、单行 |
| 普通名称 | 白色 **`#FFFFFF`** |
| 升级名称 | 黄绿色 **`#7FFF00`**，追加 `+`，沿用 `UpgradedNameColor` |
| 描边 | 宽度 **1**，深灰 **`#595959`**，不透明；三种牌型、三档稀有度共用 |
| 阴影 | 黑色，不透明度 **25%**，偏移 **`(1, 1)`** |

字体和颜色已对照本机《杀戮尖塔》一代 `desktop-1.0.jar`（Steam build `10180494`）：`FontHelper.initialize` 为简体中文选用 `font/zhs/NotoSansMonoCJKsc-Regular.otf` 并创建 `cardTitleFont`；`AbstractCard.renderTitle` 使用白色 `renderColor` 或 `Settings.GREEN_TEXT_COLOR`。原版奶油色 `#FFF6E2` 用于描述文字。原版字体生成尺寸为 27 × 游戏缩放，UE 字号按本项目卡面布局确定。

新增卡牌沿用此配置；修改共享卡名样式时，检查九种样式下的普通卡名，以及三档稀有度的升级卡名，确认名称和 `+` 完整、无费用球遮挡，尤其检查亮蓝标题栏上的字形边界。当前[截图](references/card-title-outline/Power.png)及验收范围见 [Validation](Validation.md)。

## 新卡制作顺序

1. 在 CardData 中明确填写 `CardType`、`Rarity`、`CardColor` 和 `CardArt`；复制已有卡时逐项改正继承值。名称、基础／升级配置与自动描述同步完成。
2. 复用生产 Native 卡面及统一 StyleSet。已有颜色、牌型和稀有度组合直接使用现有资源，不为单张卡复制 Widget 或增加按 CardId 选择 UI 的分支。
3. 核对该颜色的背景／费用球和该稀有度的卡框／标题栏。以后若新增颜色，先配齐该颜色三种背景及费用球；颜色精确匹配，缺少颜色不会自动改用 Red。
4. 在 UE 中保存 CardData 和改动过的 StyleSet，执行资产验证，再重新加载核对。StyleSet 的 `IsDataValid` 检查各已配置颜色的四层资源、三档稀有度的全部卡框／标题栏及有效位置尺寸；错误指出具体字段，如 `RareStyle.AttackFrame`。
5. 按下表完成本批相关验证，记录实际版本、结果与证据，再独立本地提交。遵循 [验证执行规则](ValidationExecutionPolicy.md)，不自动 push。

## 验收范围

| 修改范围 | 自动验证 | 生产地图 PIE |
| --- | --- | --- |
| 新增卡牌，复用已有样式 | CardData 验证；该卡基础／升级、描述与效果的相关测试；确认 StyleSet 有效 | 检查该卡基础／升级的牌型、稀有度、插画、费用、描述；悬停展开、实际出牌和操作恢复 |
| 共享 StyleSet 或卡面资源 | StyleSet 验证；`SlayTheSpireDemo.CFV.ProductionStyleMatrix`、`StyleSetValidation` | 检查受影响的牌型×稀有度组合；跨牌型／跨稀有度修改覆盖全部 9 种 |
| Resolver、元数据传递或 Widget 绑定 | UE 工程生成／构建；受影响的 `SlayTheSpireDemo.CFV` 测试 | 检查受影响的基础／升级、卡面复用与实际输入路径 |

`ProductionStyleMatrix` 加载真实生产 StyleSet，检查三种牌型×三档稀有度×基础／升级共 18 组的贴图、类型文字与升级标记；`StyleSetValidation` 覆盖生产配置、缺框、零尺寸和未配置颜色。它们与实际 PIE 画面共同作为共享样式验收依据。

PIE 使用 `/Game/SlayTheSpireDemo/Maps/L_Battle_RuinedCitadel`，优先 UE MCP：

1. 记录原测试卡组，临时加入待验卡并进入真实 PIE；预期使用生产 Native HUD／卡面，牌型文字和卡框匹配。
2. 悬停展开；预期背景与卡框形状匹配，灰／蓝／金色正确，插画、费用、标题、类型和描述可读且无错误遮盖。
3. 检查基础与升级；预期升级标记、费用和描述正确，形状与稀有度保持。共享样式矩阵可用临时测试定义覆盖未有正式卡牌的组合，验后不保存测试卡。
4. 新卡执行其实际出牌流程；预期收益与描述一致、卡牌移区正确、操作恢复。样式批复用未受影响的有效 Gameplay 验收。
5. 停止 PIE，恢复测试配置；保存必要截图和结果。发现缺框、错框或文字遮盖先修复对应资产／绑定，再重验受影响项。

已通过且未受影响的结果直接复用，不要求每张新卡重测全部 9 种样式。工具确实无法覆盖的剩余项，按验证执行规则提供中文 `USER ACTION REQUIRED` 步骤。

## 本轮状态

**COMPLETE／VALIDATED**。已补齐 Rare 攻击／能力卡框，保留其他样式与卡牌数值；编辑器校验和生产样式测试已实现。工程生成／构建、5 项 CFV 测试（含 18 组映射）、14 个资产校验、MCP 九种卡面及三种牌型的升级显示与相关出牌检查通过。截图和实际范围见[本轮验收记录](references/card-ui-workflow/README.md)。
