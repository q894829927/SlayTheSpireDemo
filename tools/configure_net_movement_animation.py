"""Add the crouched slide pose before the existing Montage slot in the owned AnimBP."""
from pathlib import Path
import json
import unreal as u
from editor_toolset.toolsets.blueprint import BlueprintTools as bt

ROOT='/Game/SlayTheSpireDemo/NetMovement/Characters/Manny'
bp=u.load_asset(ROOT+'/Anims/Unarmed/ABP_Unarmed')
assert not u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
assert 'NM_Crouched' not in bt.list_variables(bp), '滑铲动画分支已存在，请检查已有图。'
anim=bt.get_graph(bp,'AnimGraph'); event=bt.get_graph(bp,'EventGraph')
ae=u.BlueprintGraphEditor.get_graph_editor(anim); ee=u.BlueprintGraphEditor.get_graph_editor(event)

def existing(graph,name):
    return next(n for n in bt.find_nodes(graph) if n.get_name()==name)

def connect(source,output,target,input_):
    assert source.find_output_pin(output).try_create_connection(target.find_input_pin(input_)), (source,output,target,input_)

def create(graph,type_,x,y):
    node=bt.create_node(graph,type_,u.IntPoint(x,y))
    assert node, type_
    return node

bt.add_variable(bp,'NM_Crouched','bool')
crouch=ee.add_get_member_variable_node('bIsCrouched','/Script/Engine.Character')
setter=ee.add_set_member_variable_node('NM_Crouched')
getter=ae.add_get_member_variable_node('NM_Crouched')
assert crouch and setter and getter
crouch.set_node_pos(u.IntPoint(1500,1100)); setter.set_node_pos(u.IntPoint(1800,1000))
getter.set_node_pos(u.IntPoint(-600,700))
connect(existing(event,'K2Node_VariableGet_13'),'Character',crouch,'self')
connect(crouch,'bIsCrouched',setter,'NM_Crouched')
connect(existing(event,'K2Node_VariableSet_6'),'then',setter,'execute')

pose=create(anim,'Animation|Sequences|SequenceEvaluator',-500,-500)
clip=u.EditorAssetLibrary.duplicate_asset(ROOT+'/Anims/Unarmed/Jump/MM_Dash',ROOT+'/Anims/AS_NMSlidePose')
assert clip
clip.set_editor_property('force_root_lock',True)
clip.set_editor_property('root_motion_root_lock',u.RootMotionRootLock.ANIM_FIRST_FRAME)
assert u.EditorAssetLibrary.save_loaded_asset(clip)
data=pose.get_editor_property('node')
data.set_editor_property('sequence',clip)
pose.set_editor_property('node',data)
assert pose.find_input_pin('ExplicitTime').set_pin_value('0.1')
blend=create(anim,'Animation|Blends|BlendPosesbybool',-50,-200)
main=existing(anim,'AnimGraphNode_StateMachine_1'); slot=existing(anim,'AnimGraphNode_Slot_0')
main.find_output_pin('Pose').break_single_pin_link(slot.find_input_pin('Source'))
connect(pose,'Pose',blend,'BlendPose_0')
connect(main,'Pose',blend,'BlendPose_1')
connect(getter,'NM_Crouched',blend,'bActiveValue')
connect(blend,'Pose',slot,'Source')

not_crouched=create(anim,'Math|Boolean|NOTBoolean',-300,700)
both=create(anim,'Math|Boolean|ANDBoolean',0,650)
connect(getter,'NM_Crouched',not_crouched,'A')
connect(not_crouched,'ReturnValue',both,'A')
not_falling=existing(anim,'K2Node_CallFunction_0'); rig=existing(anim,'AnimGraphNode_ControlRig_0')
not_falling.find_output_pin('ReturnValue').break_single_pin_link(rig.find_input_pin('ShouldDoIKTrace'))
connect(not_falling,'ReturnValue',both,'B')
connect(both,'ReturnValue',rig,'ShouldDoIKTrace')
bt.compile_blueprint(bp,True)
assert bp.get_editor_property('status')==u.BlueprintStatus.BS_UP_TO_DATE
assert not ae.list_nodes_with_errors() and not ee.list_nodes_with_errors()
assert u.EditorAssetLibrary.save_loaded_asset(bp)
report={'passed':True,'asset':bp.get_path_name(),'pose_clip':clip.get_path_name(),'pose_time':.1,
        'scope':'Dash 起跳前的低姿态，独立副本锁定根位置；蒙太奇位于其后，拥有全身覆盖优先级'}
(Path(u.Paths.project_saved_dir())/'NetMovement/p1-animation.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
