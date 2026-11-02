# Cat-B M1 比例草模源文件

`CatB_M1_Blockout.blend` 是通过 Blender MCP 实际创建、原生保存并重新打开验证的独立比例草模。
使用 Blender 5.2.3 LTS，场景名 `CatB_M1_Blockout`。文件内只有项目场景与依赖，不包含用户原先的默认场景。

当前是静态 A Pose，包含基础猫人、两款上衣、共用裤靴／手套／围巾、单右肩甲和直剑。
它用于检查比例、侧面轮廓和部件边界；尚未完成成品拓扑、UV／贴图、骨骼蒙皮、动画或 UE 导入。

打开后在 Outliner 展开 `CatB_M1_Model`，通过视图层的集合包含勾选框操作：

1. 去勾 `03_Top_01_Jacket`，勾选 `04_Top_02_Vest`，切换为第二款上衣；两套保持互斥。
2. 勾选／去勾 `05_ShoulderArmor_R_Detachable`，单独装卸右肩甲。
3. 保留基础身体及共用套件；比例辅助线位于 `CatB_M1_Guides`，默认隐藏。

集合排除同时影响视口与渲染，不需要重新编辑网格。这里的静态切换尚未证明运动中服装蒙皮无穿模。

制作源码为项目根目录的 `tools/build_cat_b_blockout.py`，实际检查为 `tools/validate_cat_b_blockout.py`。
生成脚本默认拒绝覆盖已有场景或文件。完整证据和本阶段中文验收见
[M1 制作记录](../../../../../../docs/MetroidvaniaCatBlockoutM1.md)。
