"""Read-only check of the saved, reloaded Manny AnimBP and dependencies.

Execute in a freshly launched Editor after authoring. Never saves assets or
changes maps/input. The native inspector checks actual nodes and baked graphs.
"""

import json
from pathlib import Path

import unreal as u


PACKAGE = "/Game/SlayTheSpireDemo/Metroidvania/Characters/Manny/Anims/ABP_MVCharacter"
REPORT = Path(u.Paths.project_saved_dir()) / "MetroidvaniaAnimBlueprintValidation.json"
report = {"passed": False, "assets_saved": False, "map_modified": False}

try:
    graph = json.loads(u.MVAnimBlueprintBuilder.inspect_manny_anim_blueprint())
    report["graph"] = graph
    assert graph["success"], str(graph.get("errors"))
    assert graph["has_attack_graph"] and graph["attack_evaluator_count"] == 2, "缺少全身／上身攻击混合链。"
    registry = u.AssetRegistryHelpers.get_asset_registry()
    registry.scan_paths_synchronous([PACKAGE.rsplit("/", 1)[0]], force_rescan=True)
    options = u.AssetRegistryDependencyOptions(include_hard_package_references=True,
                                              include_soft_package_references=True)
    dependencies = sorted(str(p) for p in registry.get_dependencies(PACKAGE, options))
    report["dependencies"] = dependencies
    assert not any(p.startswith("/Script/SlayTheSpireDemoTests") for p in dependencies), "AnimBP 依赖 Editor-only 建图模块。"
    assert not any(p.startswith("/Game/Characters/Mannequins") for p in dependencies), "AnimBP 引用了原始模板包。"
    missing = [p for p in dependencies if p.startswith("/Game/") and not u.EditorAssetLibrary.does_asset_exist(p)]
    assert not missing, "AnimBP 缺少项目引用：" + str(missing)
    report["passed"] = True
except Exception as error:
    report["error"] = repr(error)
    raise
finally:
    REPORT.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    u.log("MV_ANIM_BP_RELOAD " + str(REPORT))
