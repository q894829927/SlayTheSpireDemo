"""UE-native copy/remap of Manny into the platform Content directory.

Use -MannyCopyStaging in Saved/MannyCopyProject, a module-free temporary
project containing byte-identical sources at their original package paths.
This avoids the gameplay CDO rooting source assets during reference replacement.
Use -MannyCopyVerify in the real project for a read-only reload check.
Never overwrites existing targets or saves maps/unrelated dirty packages.
"""

import hashlib
import json
from pathlib import Path

import unreal as u


PROJECT = Path(__file__).resolve().parents[1]
SOURCE = "/Game/Characters/Mannequins"
TARGET = "/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny"
VERIFY = "-MannyCopyVerify" in u.SystemLibrary.get_command_line()
STAGING = "-MannyCopyStaging" in u.SystemLibrary.get_command_line()
CONTENT = Path(u.Paths.project_content_dir()).resolve()
REPORT = PROJECT / "Saved" / ("MannyLocalReload.json" if VERIFY else "MannyLocalStagedCopy.json")
report = {"passed": False, "source_root": SOURCE, "target_root": TARGET,
          "verify_only": VERIFY, "maps_saved": False, "assets": []}


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


try:
    expected_project = PROJECT / "Saved/MannyCopyProject" if STAGING else PROJECT
    assert Path(u.Paths.project_dir()).resolve() == expected_project, "项目路径不符。"
    assert VERIFY != STAGING, "请选择隔离复制或真实项目只读重载模式。"
    assert not u.EditorLoadingAndSavingUtils.get_dirty_content_packages(), "存在未保存资源，拒绝执行。"
    assert not u.EditorLoadingAndSavingUtils.get_dirty_map_packages(), "存在未保存地图，拒绝执行。"
    manifest = json.loads((PROJECT / "docs/references/metroidvania/manny/template-assets.json").read_text(encoding="utf-8"))
    registry = u.AssetRegistryHelpers.get_asset_registry()
    registry.search_all_assets(synchronous_search=True)
    sources = {}
    for entry in manifest["assets"]:
        file = PROJECT / entry["destination_relative_path"]
        assert sha(file) == entry["sha256"], "模板源字节发生变化：" + str(file)
        staged_source = CONTENT / file.relative_to(PROJECT / "Content")
        assert sha(staged_source) == entry["sha256"], "隔离源包与项目源不一致。"
        package = "/Game/" + file.relative_to(PROJECT / "Content").with_suffix("").as_posix()
        sources[package] = entry
    source_set = {str(a.package_name) for a in registry.get_assets_by_path(SOURCE, recursive=True)}
    assert source_set == set(sources), "源目录与29包清单不一致。"
    targets = {name: TARGET + name[len(SOURCE):] for name in sorted(sources)}
    protected = {PROJECT / entry["destination_relative_path"]: entry["sha256"] for entry in sources.values()}
    for path in ("Metroidvania/Maps/L_MV_3CLab.umap", "Metroidvania/Maps/L_MV_MovementLab.umap",
                 "Metroidvania/Materials/M_MV3CSurface.uasset", "UI/Widgets/WBP_BattleHUD_Native.uasset"):
        file = PROJECT / "Content/SlayTheSpireDemo" / path
        protected[file] = sha(file)
    report["preserved_files"] = {file.relative_to(PROJECT).as_posix(): digest for file, digest in protected.items()}
    for file, digest in protected.items():
        assert sha(file) == digest, "受保护文件与基线不符：" + str(file)

    if STAGING:
        assert not registry.get_assets_by_path(TARGET, recursive=True), "目标已有资源，拒绝覆盖。"
        target_folder = CONTENT / TARGET.removeprefix("/Game/")
        assert not target_folder.exists(), "目标文件夹已存在，拒绝覆盖。"
        completed = {}

        def on_copy(success, copied):
            # The native delegate includes duplicated subobjects, not just packages.
            completed.update(success=bool(success), object_count=len(copied))

        callback = u.AdvancedCopyCompletedEvent()
        callback.bind_callable(on_copy)
        folders = [SOURCE + "/" + name for name in ("Meshes", "Anims", "Materials", "Rigs", "Textures")]
        u.AssetToolsHelpers.get_asset_tools().begin_advanced_copy_packages(folders, TARGET, callback)
        report["copy_callback"] = completed
        assert completed.get("success"), "原生批量复制未成功。"

    copies = [u.load_asset(path) for path in targets.values()]
    assert all(copies), "复制包无法载入。"
    if not VERIFY:
        # Advanced Copy replaces hard references. Also remap serialized soft paths
        # within the copied packages; never consolidate or rename the source assets.
        redirects = {u.SoftObjectPath(source + "." + source.rsplit("/", 1)[1]):
                     u.SoftObjectPath(target + "." + target.rsplit("/", 1)[1])
                     for source, target in targets.items()}
        u.AssetToolsHelpers.get_asset_tools().rename_referencing_soft_object_paths(
            [asset.get_outer() for asset in copies], redirects)
        assert u.EditorAssetLibrary.save_loaded_assets(copies, only_if_is_dirty=False), "副本保存失败。"

    registry.scan_paths_synchronous([TARGET], force_rescan=True)
    actual = {str(a.package_name) for a in registry.get_assets_by_path(TARGET, recursive=True)}
    expected = set(targets.values())
    assert expected <= actual if VERIFY else actual == expected, "实际副本路径与预定映射不一致。"
    report["additional_assets"] = sorted(actual - expected)
    options = u.AssetRegistryDependencyOptions(include_hard_package_references=True, include_soft_package_references=True)
    skeleton = u.load_asset(TARGET + "/Meshes/SK_Mannequin")
    assert skeleton, "副本骨架无法载入。"
    for source, target in targets.items():
        asset = u.load_asset(target)
        assert asset, "副本无法载入：" + target
        assert asset.get_class() == u.load_asset(source).get_class(), "副本类型不符。"
        dependencies = [str(p) for p in registry.get_dependencies(target, options)]
        assert not any(p.startswith(SOURCE + "/") for p in dependencies), "副本仍引用原始角色包：" + target + " " + str(dependencies)
        missing = [p for p in dependencies if p.startswith("/Game/") and not u.EditorAssetLibrary.does_asset_exist(p)]
        assert not missing, "副本存在缺失引用：" + str(missing)
        if isinstance(asset, (u.SkeletalMesh, u.AnimSequence)):
            assert asset.get_editor_property("skeleton") == skeleton, "副本没有使用自己的骨架。"
        if isinstance(asset, u.AnimSequence):
            assert asset.get_play_length() > 0, "动作没有有效时长。"
        file = CONTENT / (target.removeprefix("/Game/") + ".uasset")
        report["assets"].append({"source": source, "target": target, "class": asset.get_class().get_name(),
                                "source_sha256": sources[source]["sha256"], "target_sha256": sha(file),
                                "dependencies": dependencies})
    if VERIFY:
        cdo = u.get_default_object(u.MVCharacter)
        mesh = cdo.get_editor_property("mesh")
        assert mesh.get_skeletal_mesh_asset() == u.load_asset(TARGET + "/Meshes/SKM_Manny_Simple"), "原生角色未使用副本。"
        animation = u.get_default_object(u.MVAnimInstance)
        for name in ("idle_animation", "run_animation", "jump_animation", "fall_animation", "land_animation", "dash_animation"):
            assert animation.get_editor_property(name).get_path_name().startswith(TARGET + "/"), "原生动画未使用副本。"
        report["native_defaults_use_local_copy"] = True
    for file, digest in protected.items():
        assert sha(file) == digest, "受保护源包或原图被改写：" + str(file)
    report.update(passed=True, asset_count=len(report["assets"]), source_and_existing_assets_preserved=True)
except Exception as error:
    report["error"] = repr(error)
    raise
finally:
    REPORT.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    u.log("MV_MANNY_LOCAL_COPY " + json.dumps({k: v for k, v in report.items() if k != "assets"}, ensure_ascii=False))
