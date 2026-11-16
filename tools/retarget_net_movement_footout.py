"""Run in Game Animation Sample: retarget only FootOut, export temporary Manny copies.

Source assets are never saved or changed. FBX transfers the baked bone tracks to
the demo's own Manny skeleton without copying Sample gameplay dependencies.
"""
import json
from pathlib import Path
import unreal as u

SOURCE = '/Game/Characters/UEFN_Mannequin'
TARGET = '/Game/Characters/UE5_Mannequins'
OUT = Path('E:/UE_DEMO/SlayTheSpireDemo/Saved/NetMovement/FootOutSourceFBX')
OUT.mkdir(parents=True, exist_ok=True)
CLIPS = {
    'Enter': 'Into_Sprint_Lfoot',
    'Loop': 'Loop',
    'ExitStand': 'Out_Idle_Stand',
    'ExitRun': 'Out_Moving_Run',
    'ExitCrouch': 'Out_Idle_Crouch',
}
inputs = u.IKRetargetBatchOperationInputs()
inputs.source_mesh = u.load_asset(SOURCE + '/Meshes/SKM_UEFN_Mannequin')
inputs.target_mesh = u.load_asset(TARGET + '/Meshes/SKM_Manny_Simple')
inputs.ik_retarget_asset = u.AssetToolsHelpers.get_asset_tools().duplicate_asset(
    'RTG_FootOut', '/Game/__NMFootOutTransfer',
    u.load_asset(TARGET + '/Rigs/RTG_UEFN_to_UE5_Mannequin'))
# Root translation is scaled for Manny. Copying the source feet's unscaled XY
# would pull the legs backwards as root travel accumulates. Keep retargeted XY
# and use only source height for contact; change only this unsaved FootOut copy.
controller = u.IKRetargeterController.get_controller(inputs.ik_retarget_asset)
blend = controller.get_op_controller(controller.get_index_of_op_by_name('Blend to Source'))
settings = blend.get_settings()
chains = list(settings.chains)
for i, chain in enumerate(chains):
    if str(chain.target_chain_name) in ['LeftLeg', 'RightLeg']:
        chain.translation_per_axis_alpha = u.Vector(0, 0, 1)
        chains[i] = chain
settings.chains = chains
blend.set_settings(settings)
inputs.assets_to_retarget = [u.EditorAssetLibrary.find_asset_data(
    SOURCE + '/Animations/Slide/M_Relaxed_Slide_FootOut_' + name) for name in CLIPS.values()]
inputs.target_path = '/Game/__NMFootOutTransfer'
inputs.include_referenced_assets = False
copies = u.IKRetargetBatchOperation.run_batch_retarget(inputs)
assert len(copies) == len(CLIPS)
report = []
options = u.AnimPoseEvaluationOptions()
options.extract_root_motion = False
options.incorporate_root_motion_into_pose = True
for data in copies:
    clip = data.get_asset()
    key = next(k for k, v in CLIPS.items() if clip.get_name().startswith('M_Relaxed_Slide_FootOut_' + v))
    clip.set_editor_property('enable_root_motion', False)
    clip.set_editor_property('force_root_lock', True)
    clip.set_editor_property('root_motion_root_lock', u.RootMotionRootLock.ZERO)
    task = u.AssetExportTask()
    task.object = clip
    task.filename = str(OUT / ('AS_NMFootOut_' + key + '.fbx'))
    task.automated = True
    task.prompt = False
    task.replace_identical = True
    task.exporter = u.AnimSequenceExporterFBX()
    task.options = u.FbxExportOption()
    task.options.export_preview_mesh = False
    assert u.Exporter.run_asset_export_task(task), task.errors
    length = u.AnimationLibrary.get_sequence_length(clip)
    samples = []
    for i in range(31):
        seconds = min(i * .1, length)
        pose = u.AnimPoseExtensions.get_anim_pose_at_time(clip, seconds, options)
        bones = {}
        for bone in ['root', 'pelvis', 'head', 'foot_l', 'foot_r']:
            v = u.AnimPoseExtensions.get_bone_pose(pose, bone, u.AnimPoseSpaces.WORLD).translation
            bones[bone] = [round(v.x, 2), round(v.y, 2), round(v.z, 2)]
        samples.append({'seconds': seconds, 'bones': bones})
    report.append({'name': key, 'source': SOURCE + '/Animations/Slide/M_Relaxed_Slide_FootOut_' + CLIPS[key], 'length': length,
                   'foot_blend_to_source_axes': [0, 0, 1],
                   'skeleton': clip.get_skeleton().get_path_name(), 'samples': samples})
(OUT / 'retarget.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
u.nm_footout_copies = copies
