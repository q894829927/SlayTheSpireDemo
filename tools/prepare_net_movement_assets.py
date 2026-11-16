"""Stage installed Epic template content for native UE duplication in a temporary project."""
import json
from pathlib import Path
import shutil
from stage_metroidvania_manny_assets import ASSETS

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / 'Saved/NetMovementAssets'
TEMPLATE = Path('E:/Unreal engine/UE_5.8/Templates/TemplateResources/High/Characters/Content/Mannequins')

if __name__ == '__main__':
    STAGE.mkdir(parents=True, exist_ok=True)
    project = {'FileVersion': 3, 'EngineAssociation': '5.8', 'Plugins': [
        {'Name': name, 'Enabled': True} for name in ('PythonScriptPlugin', 'EditorScriptingUtilities')]}
    (STAGE / 'NetMovementAssetProject.uproject').write_text(json.dumps(project, indent=2), encoding='utf-8')
    assets = {TEMPLATE / (name + '.uasset') for name in ASSETS}
    assets.update(p for p in (TEMPLATE / 'Anims/Unarmed').rglob('*.uasset') if 'Attack' not in p.parts)
    assets.update((TEMPLATE / 'Rigs').rglob('*.uasset'))
    for source in sorted(assets):
        target = STAGE / 'Content/Characters/Mannequins' / source.relative_to(TEMPLATE)
        if not target.exists():
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, target)
    (ROOT / 'Saved/NetMovement').mkdir(parents=True, exist_ok=True)
    print(json.dumps({'staging': str(STAGE), 'packages': len(assets)}))
