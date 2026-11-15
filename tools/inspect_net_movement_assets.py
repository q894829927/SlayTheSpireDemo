"""Inspect installed animation data and prepare a NetMovement-owned root motion montage."""
import json
from pathlib import Path
import unreal as u

ROOT = '/Game/SlayTheSpireDemo/NetMovement/Characters/Manny'
report = {'clips': []}
for name in ('MM_Attack_01', 'MM_Attack_02', 'MM_Attack_03', 'MM_ChargedAttack'):
    clip = u.load_asset(ROOT + '/Anims/Unarmed/Attack/' + name)
    length = clip.get_play_length()
    poses = [u.AnimationLibrary.get_bone_pose_for_time(clip, 'root', t, False).translation for t in (0, length*.25, length*.5, length*.75, length)]
    report['clips'].append({'name': name, 'length': length, 'root_positions': [[v.x,v.y,v.z] for v in poses]})
clip = u.load_asset(ROOT + '/Anims/Unarmed/Attack/MM_ChargedAttack')
clip.set_editor_property('enable_root_motion', True)
clip.set_editor_property('root_motion_root_lock', u.RootMotionRootLock.ANIM_FIRST_FRAME)
assert u.EditorAssetLibrary.save_loaded_asset(clip)
montage_path = ROOT + '/Anims/AM_NMLunge'
if not u.EditorAssetLibrary.does_asset_exist(montage_path):
    factory = u.AnimMontageFactory()
    factory.set_editor_property('source_animation', clip)
    factory.set_editor_property('target_skeleton', clip.get_editor_property('skeleton'))
    montage = u.AssetToolsHelpers.get_asset_tools().create_asset('AM_NMLunge', ROOT+'/Anims', u.AnimMontage, factory)
    assert montage and u.EditorAssetLibrary.save_loaded_asset(montage)
blueprint = u.load_asset(ROOT + '/Anims/Unarmed/ABP_Unarmed')
cls = u.EditorAssetLibrary.load_blueprint_class(ROOT + '/Anims/Unarmed/ABP_Unarmed')
u.get_default_object(cls).set_editor_property('root_motion_mode', u.RootMotionMode.ROOT_MOTION_FROM_MONTAGES_ONLY)
u.BlueprintEditorLibrary.compile_blueprint(blueprint)
assert blueprint.get_editor_property('status') == u.BlueprintStatus.BS_UP_TO_DATE
assert u.EditorAssetLibrary.save_loaded_asset(blueprint)
report['anim_class'] = cls.get_path_name()
report['montage'] = montage_path
(Path(u.Paths.project_saved_dir())/'NetMovement/animation-inspection.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
