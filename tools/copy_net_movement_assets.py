"""Run in the isolated staging project. UE duplicates and remaps template packages."""
import json
from pathlib import Path
import unreal as u

ROOT = Path(__file__).resolve().parents[1]
assert Path(u.Paths.project_dir()).resolve() == ROOT / 'Saved/NetMovementAssets'
registry = u.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
tools = u.AssetToolsHelpers.get_asset_tools()
source = '/Game/Characters/Mannequins'
target = '/Game/SlayTheSpireDemo/NetMovement/Characters/Manny'
assert not u.EditorAssetLibrary.does_directory_exist(target), '目标已存在，请检查上次生成结果。'
completed = {}
def on_copy(success, objects):
    completed.update(success=success, count=len(objects))
callback = u.AdvancedCopyCompletedEvent()
callback.bind_callable(on_copy)
tools.begin_advanced_copy_packages([source + '/' + name for name in ('Meshes', 'Anims', 'Materials', 'Rigs', 'Textures')], target, callback)
assert completed.get('success'), completed
assets, redirects = [], {}
for data in registry.get_assets_by_path(source, recursive=True):
    old = str(data.package_name)
    asset = u.load_asset(target + old[len(source):])
    assert asset, old
    assets.append(asset)
    redirects[u.SoftObjectPath(old + '.' + old.rsplit('/', 1)[1])] = u.SoftObjectPath(asset.get_path_name())
for name in ('Attack_01', 'Attack_02', 'Attack_03', 'ChargedAttack'):
    # The distributed clips retain editor-only links to authoring sequences not shipped by Epic.
    path = '/Game/Characters/Mannequins/Animations/EditableAnimations/LS_' + name
    redirects[u.SoftObjectPath(path + '.LS_' + name)] = u.SoftObjectPath()
tools.rename_referencing_soft_object_paths([a.get_outer() for a in assets], redirects)
assert u.EditorAssetLibrary.save_loaded_assets(assets, only_if_is_dirty=False)
registry.scan_paths_synchronous([target], force_rescan=True)
options = u.AssetRegistryDependencyOptions(include_hard_package_references=True, include_soft_package_references=True)
external = sorted({str(dep) for a in assets for dep in registry.get_dependencies(a.get_path_name().split('.')[0], options)
                   if str(dep).startswith('/Game/') and not str(dep).startswith(target + '/')})
assert not external, external
blueprint = u.load_asset(target + '/Anims/Unarmed/ABP_Unarmed')
u.BlueprintEditorLibrary.compile_blueprint(blueprint)
assert blueprint.get_editor_property('status') == u.BlueprintStatus.BS_UP_TO_DATE
assert u.EditorAssetLibrary.save_loaded_asset(blueprint)
report = {'passed': True, 'source': 'Epic Games installed UE 5.8 templates', 'assets': [a.get_path_name() for a in assets]}
(ROOT / 'Saved/NetMovement/template-copy.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
