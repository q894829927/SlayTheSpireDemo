"""Run in Saved/FPSAssetProject through UE Python; copy only FPS-owned packages."""
import json
from pathlib import Path
import unreal as u

ROOT = Path(__file__).resolve().parents[1]
assert Path(u.Paths.project_dir()).resolve() == ROOT / 'Saved/FPSAssetProject'
registry = u.AssetRegistryHelpers.get_asset_registry()
registry.search_all_assets(True)
tools = u.AssetToolsHelpers.get_asset_tools()
copies = []
for source, target, folders in [
    ('/Game/Characters/Mannequins', '/Game/SlayTheSpireDemo/FPS/Characters/Manny',
     ['Meshes', 'Anims', 'Materials', 'Rigs', 'Textures']),
    ('/Game/Weapons/Rifle', '/Game/SlayTheSpireDemo/FPS/Weapons/Rifle',
     ['Meshes', 'Materials', 'Textures'])]:
    if not u.EditorAssetLibrary.does_directory_exist(target):
        completed = {}
        def on_copy(success, objects):
            completed.update(success=success, count=len(objects))
        callback = u.AdvancedCopyCompletedEvent()
        callback.bind_callable(on_copy)
        tools.begin_advanced_copy_packages([source + '/' + name for name in folders], target, callback)
        assert completed.get('success'), completed
    sources = registry.get_assets_by_path(source, recursive=True)
    redirects = {}
    assets = []
    for data in sources:
        old = str(data.package_name)
        new = target + old[len(source):]
        a = u.load_asset(new)
        assert a, new
        assets.append(a)
        redirects[u.SoftObjectPath(old + '.' + old.rsplit('/',1)[1])] = u.SoftObjectPath(a.get_path_name())
    tools.rename_referencing_soft_object_paths([a.get_outer() for a in assets], redirects)
    assert u.EditorAssetLibrary.save_loaded_assets(assets, only_if_is_dirty=False)
    copies.extend(a.get_path_name() for a in assets)
options = u.AssetRegistryDependencyOptions(include_hard_package_references=True, include_soft_package_references=True)
registry.scan_paths_synchronous(['/Game/SlayTheSpireDemo/FPS'], force_rescan=True)
missing, external = [], []
for name in copies:
    for dep in registry.get_dependencies(name.split('.')[0], options):
        dep = str(dep)
        if dep.startswith('/Game/'):
            if not u.EditorAssetLibrary.does_asset_exist(dep):
                missing.append(dep)
            if not dep.startswith('/Game/SlayTheSpireDemo/FPS/'):
                external.append(dep)
assert not missing, sorted(set(missing))
assert not external, sorted(set(external))
report = {'passed': True, 'source': 'Epic Games UE 5.8 installed templates', 'assets': copies}
(ROOT / 'Saved/FPS/assets.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
u.log('FPS: copied and remapped %d packages' % len(copies))
