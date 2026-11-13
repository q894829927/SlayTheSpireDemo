"""Stage unchanged Epic UE 5.8 template packages in a disposable Saved project.

Run with UE's bundled Python. Native duplication/remapping is performed later
inside that project; no original template package is edited.
"""
import json
from pathlib import Path
import shutil
from stage_metroidvania_manny_assets import ASSETS

ROOT = Path(__file__).resolve().parents[1]
ENGINE = Path('E:/Unreal engine/UE_5.8')
STAGING = ROOT / 'Saved/FPSAssetProject'
CHARACTERS = ENGINE / 'Templates/TemplateResources/High/Characters/Content/Mannequins'
WEAPONS = ENGINE / 'Templates/TemplateResources/Standard/Weapons/Content/Rifle'
CLIPS = ['MF_Rifle_Idle_ADS', 'MM_Rifle_Fire', 'MM_Rifle_Reload', 'MM_Rifle_Equip',
         'MM_Rifle_DryFire', 'Jog/MF_Rifle_Jog_Fwd']

def main():
    STAGING.mkdir(parents=True, exist_ok=True)
    project = {'FileVersion': 3, 'EngineAssociation': '5.8', 'Plugins': [
        {'Name': name, 'Enabled': True} for name in
        ('PythonScriptPlugin', 'EditorScriptingUtilities', 'ModelContextProtocol', 'AllToolsets')]}
    (STAGING / 'FPSAssetProject.uproject').write_text(json.dumps(project, indent=2), encoding='utf-8')
    pairs = [(CHARACTERS / (name + '.uasset'), STAGING / 'Content/Characters/Mannequins' / (name + '.uasset'))
             for name in sorted(set(ASSETS) | {'Anims/Rifle/' + name for name in CLIPS})]
    pairs += [(file, STAGING / 'Content/Weapons/Rifle' / file.relative_to(WEAPONS))
              for file in WEAPONS.rglob('*.uasset')]
    for source, target in pairs:
        if not target.exists():
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, target)
    print(json.dumps({'staging': str(STAGING), 'packages': len(pairs)}))

if __name__ == '__main__':
    main()
