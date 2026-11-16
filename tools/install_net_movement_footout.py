"""Import complete retargeted FootOut clips and configure the owned Manny AnimBP.

Run retarget_net_movement_footout.py in Game Animation Sample first, then run
this script in the demo editor outside PIE. No animation frames are cropped.
"""
from pathlib import Path
import json
import unreal as u
from editor_toolset.toolsets.blueprint import BlueprintTools as bt

ROOT = '/Game/SlayTheSpireDemo/NetMovement/Characters/Manny'
SOURCE = Path(u.Paths.project_saved_dir()) / 'NetMovement/FootOutSourceFBX'
assert not u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
skeleton = u.load_asset(ROOT + '/Meshes/SK_Mannequin')
asset_tools = u.AssetToolsHelpers.get_asset_tools()
clips = {}
for name in ['Enter', 'Loop', 'ExitStand', 'ExitRun', 'ExitCrouch']:
    asset_name = 'AS_NMFootOut_' + name
    path = ROOT + '/Anims/Slide/' + asset_name
    task = u.AssetImportTask()
    task.filename = str(SOURCE / (asset_name + '.fbx'))
    task.destination_path = ROOT + '/Anims/Slide'
    task.destination_name = asset_name
    task.automated = True
    task.replace_existing = task.replace_existing_settings = True
    task.factory = u.FbxFactory()
    options = u.FbxImportUI()
    options.automated_import_should_detect_type = False
    options.mesh_type_to_import = u.FBXImportType.FBXIT_ANIMATION
    options.import_mesh = False
    options.import_animations = True
    options.import_materials = options.import_textures = False
    options.skeleton = skeleton
    options.anim_sequence_import_data.set_editor_property('import_custom_attribute', False)
    task.options = options
    asset_tools.import_asset_tasks([task])
    clip = u.load_asset(path)
    assert clip and clip.get_skeleton() == skeleton, path
    clip.set_editor_property('enable_root_motion', False)
    clip.set_editor_property('force_root_lock', True)
    # The captured entry/exit starts hundreds of cm away from the origin.
    # Lock to zero, not that first-frame world offset, so mesh and capsule agree.
    clip.set_editor_property('root_motion_root_lock', u.RootMotionRootLock.ZERO)
    assert u.EditorAssetLibrary.save_loaded_asset(clip)
    clips[name] = clip

bp = u.load_asset(ROOT + '/Anims/Unarmed/ABP_Unarmed')
bt.set_parent(bp, u.NMAnimInstance.static_class())
bt.compile_blueprint(bp, True)
defaults = u.get_default_object(bp.generated_class())
for name, clip in clips.items():
    defaults.set_editor_property('Slide' + name, clip)

graph = bt.get_graph(bp, 'AnimGraph')
editor = u.BlueprintGraphEditor.get_graph_editor(graph)
nodes = bt.find_nodes(graph)
pose = next(n for n in nodes if n.get_class().get_name() == 'AnimGraphNode_SequenceEvaluator')
data = pose.get_editor_property('node')
data.set_editor_property('sequence', clips['ExitCrouch'])
pose.set_editor_property('node', data)
assert pose.find_input_pin('ExplicitTime').set_pin_value(str(u.AnimationLibrary.get_sequence_length(clips['ExitCrouch'])))

def connect(source, output, target, input_):
    assert source.find_output_pin(output).try_create_connection(target.find_input_pin(input_))

# Keep the existing crouch/falling IK conditions and also suppress foot pinning
# throughout the slide exit, while the full-body slot is still playing.
if not any(n.find_output_pin('bSlideAnimationActive').is_valid() for n in nodes):
    active = editor.add_get_member_variable_node('bSlideAnimationActive', '/Script/SlayTheSpireDemo.NMAnimInstance')
    active.set_node_pos(u.IntPoint(-600, 1050))
    inverse = bt.create_node(graph, 'Math|Boolean|NOTBoolean', u.IntPoint(-300, 1050))
    both = bt.create_node(graph, 'Math|Boolean|ANDBoolean', u.IntPoint(300, 700))
else:
    active = next(n for n in nodes if n.find_output_pin('bSlideAnimationActive').is_valid())
    inverse = next(n for n in nodes if n.get_name() == 'K2Node_CallFunction_2')
    both = next(n for n in nodes if n.get_name() == 'K2Node_CommutativeAssociativeBinaryOperator_1')
original = next(n for n in nodes if n.get_name() == 'K2Node_CommutativeAssociativeBinaryOperator_0')
rig = next(n for n in nodes if n.get_class().get_name() == 'AnimGraphNode_ControlRig')
original.find_output_pin('ReturnValue').break_single_pin_link(rig.find_input_pin('ShouldDoIKTrace'))
connect(original, 'ReturnValue', both, 'A')
connect(active, 'bSlideAnimationActive', inverse, 'A')
connect(inverse, 'ReturnValue', both, 'B')
connect(both, 'ReturnValue', rig, 'ShouldDoIKTrace')

# A crouched slide capsule must not insert the fixed crouch pose underneath
# Enter's blend-in. Keep that fallback only for actual low-ceiling locomotion.
crouch_pose = next((n for n in nodes if n.find_output_pin('bUseCrouchPose').is_valid()), None)
if crouch_pose is None:
    crouch_pose = editor.add_get_member_variable_node('bUseCrouchPose', '/Script/SlayTheSpireDemo.NMAnimInstance')
    crouch_pose.set_node_pos(u.IntPoint(-300, 450))
blend = next(n for n in nodes if n.get_class().get_name() == 'AnimGraphNode_BlendListByBool')
raw_crouch = next(n for n in nodes if n.find_output_pin('NM_Crouched').is_valid())
raw_crouch.find_output_pin('NM_Crouched').break_single_pin_link(blend.find_input_pin('bActiveValue'))
connect(crouch_pose, 'bUseCrouchPose', blend, 'bActiveValue')

bt.compile_blueprint(bp, True)
assert bp.get_editor_property('status') == u.BlueprintStatus.BS_UP_TO_DATE
assert not editor.list_nodes_with_errors()
assert u.EditorAssetLibrary.save_loaded_asset(bp)
report = {'passed': True, 'blueprint': bp.get_path_name(), 'uncropped': True,
          'clips': {name: {'asset': clip.get_path_name(), 'seconds': u.AnimationLibrary.get_sequence_length(clip),
                           'skeleton': clip.get_skeleton().get_path_name(), 'root_motion': False}
                    for name, clip in clips.items()}}
(SOURCE.parent / 'footout-assets.json').write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
