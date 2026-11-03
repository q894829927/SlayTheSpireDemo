"""Author the fixed Manny AnimBP through verified native UE editor schemas.

Run with -ExecutePythonScript after the Editor build, outside PIE. Only the new
AnimBP and the existing character Blueprint's Anim Class are saved. Existing
AnimBP assets are never overwritten; use the native read-only inspector instead.
"""

import json
from pathlib import Path

import unreal as u


ROOT = "/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny"
ANIMATION = ROOT + "/Anims/ABP_MVCharacter"
CHARACTER = ROOT + "/BP_MVCharacter"
REPORT = Path(u.Paths.project_saved_dir()) / "StateBAnimBlueprintBuild.json"
report = {"passed": False, "map_saved": False, "character_saved": False}

try:
    assert not u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(), "请先结束 PIE。"
    assert not u.EditorAssetLibrary.does_asset_exist(ANIMATION), "AnimBP 已存在，拒绝覆盖编辑。"
    dirty = {p.get_path_name() for p in u.EditorLoadingAndSavingUtils.get_dirty_content_packages()}
    assert CHARACTER not in dirty, "角色 BP 有未保存修改，拒绝覆盖。"
    built = json.loads(u.MVAnimBlueprintBuilder.build_manny_anim_blueprint())
    report["animation"] = built
    assert built["success"] and built["saved"], str(built.get("errors"))
    animation_class = u.EditorAssetLibrary.load_blueprint_class(ANIMATION)
    assert animation_class, "新 AnimBP 生成类无法载入。"
    blueprint = u.load_asset(CHARACTER)
    character_class = u.EditorAssetLibrary.load_blueprint_class(CHARACTER)
    assert blueprint and character_class, "现有角色 BP 无法载入。"
    mesh = u.get_default_object(character_class).get_editor_property("mesh")
    mesh.set_editor_property("anim_class", animation_class)
    u.BlueprintEditorLibrary.compile_blueprint(blueprint)
    mesh = u.get_default_object(character_class).get_editor_property("mesh")
    assert mesh.get_editor_property("anim_class") == animation_class, "角色 BP 编译后动画类不符。"
    assert blueprint.get_editor_property("status") == u.BlueprintStatus.BS_UP_TO_DATE, "角色 BP 编译未通过。"
    assert u.EditorAssetLibrary.save_loaded_asset(blueprint, only_if_is_dirty=False), "角色 BP 保存失败。"
    report.update(passed=True, character_saved=True, character=CHARACTER,
                  animation_class=animation_class.get_path_name())
except Exception as error:
    report["error"] = repr(error)
    raise
finally:
    REPORT.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    u.log("MV_ANIM_BP_BUILD " + str(REPORT))
