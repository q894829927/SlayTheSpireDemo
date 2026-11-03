"""Read-only Blueprint assembly check, then one-shot inspection of the next PIE.

Use -ExecutePythonScript in the real Editor. Does not start PIE, inject input,
save assets or edit maps. The inspection callback retires after its result.
"""

import json
import time
from pathlib import Path

import unreal as u


u.EditorPythonScripting.set_keep_python_script_alive(True)
ROOT = "/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny"
PATH = ROOT + "/BP_MVCharacter"
ANIMATION_PATH = ROOT + "/Anims/ABP_MVCharacter"
OUTPUT = Path(u.Paths.project_saved_dir()) / "MannyBlueprintPIE.json"
report = {"passed": False, "blueprint": PATH, "animation_blueprint": ANIMATION_PATH, "assets_saved": False,
          "map_modified": False, "input_injected": False}
started = time.monotonic()


def flush():
    OUTPUT.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")


try:
    blueprint = u.load_asset(PATH)
    character_class = u.EditorAssetLibrary.load_blueprint_class(PATH)
    animation_blueprint = u.load_asset(ANIMATION_PATH)
    animation_class = u.EditorAssetLibrary.load_blueprint_class(ANIMATION_PATH)
    assert blueprint and character_class, "角色 BP 或生成类无法载入。"
    assert animation_blueprint and animation_class, "目标 AnimBP 或生成类无法载入。"
    assert animation_blueprint.get_blueprint_parent_class() == u.MVAnimInstance.static_class(), "目标 AnimBP 未直接继承 MVAnimInstance。"
    report["animation_blueprint_parent_class"] = animation_blueprint.get_blueprint_parent_class().get_path_name()
    report["animation_blueprint_status"] = str(animation_blueprint.get_editor_property("status"))
    assert blueprint.get_blueprint_parent_class() == u.MVCharacter.static_class(), "角色 BP 的父类不符。"
    report["parent_class"] = blueprint.get_blueprint_parent_class().get_path_name()
    report["blueprint_status"] = str(blueprint.get_editor_property("status"))
    game_mode = u.get_default_object(u.MVGameMode)
    assert game_mode.get_editor_property("default_pawn_class") == character_class, "平台 GameMode 没有使用角色 BP。"
    report["default_pawn_class"] = character_class.get_path_name()
    mesh = u.get_default_object(character_class).get_editor_property("mesh")
    assert mesh.get_skeletal_mesh_asset() == u.load_asset(ROOT + "/Meshes/SKM_Manny_Simple"), "BP 默认网格不是本地 Manny。"
    assert mesh.get_editor_property("anim_class") == animation_class, "角色 BP 默认动画类不是目标 ABP_MVCharacter。"
    native_mesh = u.get_default_object(u.MVCharacter).get_editor_property("mesh")
    assert native_mesh.get_editor_property("anim_class") == animation_class, "原生角色默认动画类不是目标 ABP_MVCharacter。"
    report["default_animation_class"] = animation_class.get_path_name()
    report["default_mesh"] = mesh.get_skeletal_mesh_asset().get_path_name()
    def transform_values(component):
        t = component.get_relative_transform()
        return [t.translation.x, t.translation.y, t.translation.z, t.rotation.x, t.rotation.y,
                t.rotation.z, t.rotation.w, t.scale3d.x, t.scale3d.y, t.scale3d.z]
    report["mesh_transform"] = transform_values(mesh)
    assert report["mesh_transform"] == transform_values(native_mesh), "BP 网格变换没有继承原生默认值。"
    report["assembly_passed"] = True
    flush()
except Exception as error:
    report["error"] = repr(error)
    flush()
    raise


def retire():
    u.unregister_slate_post_tick_callback(u.mv_character_bp_validation_handle)
    u.mv_character_bp_validation_handle = None


def inspect(_delta):
    try:
        if time.monotonic() - started > 600:
            raise TimeoutError("等待用户或 MCP 开启 PIE 超时。")
        world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
        if not world or u.GameplayStatics.get_time_seconds(world) < 0.2:
            return
        pawn = u.GameplayStatics.get_player_pawn(world, 0)
        player = u.GameplayStatics.get_player_controller(world, 0)
        assert pawn and pawn.get_class() == character_class, "PIE 实际玩家不是 BP_MVCharacter。"
        assert player and player.get_controlled_pawn() == pawn, "PIE Controller 未控制角色 BP。"
        body = pawn.get_editor_property("mesh")
        assert body.get_skeletal_mesh_asset() == u.load_asset(ROOT + "/Meshes/SKM_Manny_Simple"), "PIE 网格不符。"
        animation = body.get_anim_instance()
        assert isinstance(animation, u.MVAnimInstance) and animation.get_class() == animation_class, "PIE 动画实例不是继承 MVAnimInstance 的目标 ABP_MVCharacter。"
        report.update(passed=True, map=world.get_name(), pawn_class=pawn.get_class().get_path_name(),
                      player_controller=player.get_class().get_path_name(),
                      actual_mesh=body.get_skeletal_mesh_asset().get_path_name(),
                      actual_animation=animation.get_class().get_path_name(), callback_retired=True)
        flush()
        retire()
        u.log("MV_CHARACTER_BP_PIE_PASS " + str(OUTPUT))
    except Exception as error:
        report.update(error=repr(error), callback_retired=True)
        flush()
        retire()
        u.log_error("MV_CHARACTER_BP_PIE_FAIL " + repr(error))


assert not getattr(u, "mv_character_bp_validation_handle", None), "已有角色 BP 检查回调。"
u.mv_character_bp_validation_handle = u.register_slate_post_tick_callback(inspect)
u.log("MV_CHARACTER_BP_ASSEMBLY_PASS: waiting for PIE; no automated input")
