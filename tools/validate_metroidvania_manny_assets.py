"""Read-only UE Python checks for the staged Manny resources and existing lab.

Run in the project editor after the native build. This script does not assemble,
save, rebuild or delete map actors or assets, and never starts PIE.
"""

import hashlib
import json
from pathlib import Path

import unreal as u


PROJECT = Path(__file__).resolve().parents[1]
EVIDENCE = PROJECT / "docs/references/metroidvania/manny"
REPORT = PROJECT / "Saved/MetroidvaniaMannyAssets.json"
report = {"passed": False, "error": None, "assets": [], "missing_hard_dependencies": [],
          "map_modified": False, "actors_rebuilt": False, "assets_saved": False}

try:
    assert Path(u.Paths.project_dir()).resolve() == PROJECT.resolve(), "当前项目路径不符。"
    manifest = json.loads((EVIDENCE / "template-assets.json").read_text(encoding="utf-8"))
    registry = u.AssetRegistryHelpers.get_asset_registry()
    registry.scan_paths_synchronous([manifest["package_root"]], force_rescan=True)
    options = u.AssetRegistryDependencyOptions()
    options.set_editor_property("include_hard_package_references", True)
    options.set_editor_property("include_soft_package_references", False)
    expected_skeleton = u.load_asset("/Game/Characters/Mannequins/Meshes/SK_Mannequin")
    assert expected_skeleton, "模板骨架无法载入。"
    for entry in manifest["assets"]:
        disk = PROJECT / entry["destination_relative_path"]
        assert hashlib.sha256(disk.read_bytes()).hexdigest() == entry["sha256"], str(disk)
        package = "/Game/" + disk.relative_to(PROJECT / "Content").with_suffix("").as_posix()
        obj = u.load_asset(package)
        assert obj, "无法载入资源：" + package
        record = {"package": package, "class": obj.get_class().get_name(), "source_sha256_matches": True}
        if isinstance(obj, (u.SkeletalMesh, u.AnimSequence)):
            skeleton = obj.get_editor_property("skeleton")
            assert skeleton == expected_skeleton, "骨架不匹配：" + package
            record["same_mannequin_skeleton"] = True
        if isinstance(obj, u.AnimSequence):
            record["length"] = obj.get_play_length()
            record["enable_root_motion"] = obj.get_editor_property("enable_root_motion")
            record["force_root_lock"] = obj.get_editor_property("force_root_lock")
            assert record["length"] > 0, "动画没有实际帧数据：" + package
        dependencies = registry.get_dependencies(package, options)
        for dependency in dependencies:
            dependency = str(dependency)
            if dependency.startswith("/Game/") and not u.EditorAssetLibrary.does_asset_exist(dependency):
                report["missing_hard_dependencies"].append({"from": package, "dependency": dependency})
        report["assets"].append(record)
    assert not report["missing_hard_dependencies"], "存在缺失的项目硬引用。"
    character_class = u.load_class(None, "/Script/SlayTheSpireDemo.MVCharacter")
    animation_class = u.load_class(None, "/Script/SlayTheSpireDemo.MVAnimInstance")
    assert character_class and animation_class, "新编译原生类尚未载入。"
    cdo = u.get_default_object(character_class)
    mesh = cdo.get_editor_property("mesh")
    report["native_class"] = character_class.get_path_name()
    report["native_animation_class"] = animation_class.get_path_name()
    report["default_mesh"] = mesh.get_editor_property("skeletal_mesh_asset").get_path_name()
    assert "SKM_Manny_Simple" in report["default_mesh"]
    expected_animation = u.EditorAssetLibrary.load_blueprint_class(
        "/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/ABP_MVCharacter")
    assert expected_animation, "目标 AnimBP 生成类无法载入。"
    assert u.load_asset("/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/ABP_MVCharacter").get_blueprint_parent_class() == animation_class
    assert mesh.get_editor_property("anim_class") == expected_animation
    report["default_animation_class"] = expected_animation.get_path_name()
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    report["editor_map"] = world.get_path_name()
    assert "L_MV_3CLab" in report["editor_map"], "请在已有3C地图执行检查。"
    actors = u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    targets = [a for a in actors if a.get_class().get_name() == "MVTrainingTarget"]
    report["training_targets"] = []
    for actor in targets:
        health = actor.get_component_by_class(u.load_class(None, "/Script/SlayTheSpireDemo.MVHealthComponent"))
        report["training_targets"].append({"actor": actor.get_actor_label(),
            "spawn_id": health.get_editor_property("spawn_id"),
            "max_health": health.get_editor_property("max_health")})
    assert sorted(t["spawn_id"] for t in report["training_targets"]) == [101, 102]
    before = json.loads((PROJECT / "Saved/MannyBefore.json").read_text(encoding="utf-8"))
    report["preserved_files"] = []
    for relative, expected in before.items():
        actual = hashlib.sha256((PROJECT / relative).read_bytes()).hexdigest()
        assert actual == expected, "已有资产字节发生变化：" + relative
        report["preserved_files"].append({"path": relative, "sha256": actual})
    report["passed"] = True
except Exception as error:
    report["error"] = repr(error)
    raise
finally:
    REPORT.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    u.log("MV_MANNY_ASSETS " + json.dumps(report, ensure_ascii=False))
