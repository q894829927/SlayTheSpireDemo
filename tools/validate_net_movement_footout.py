"""Observe FootOut playback and actual displacement in a fresh standalone PIE.

Set u.nm_footout_scenario to full/rest/walk/hold/early/ceiling/fall. All measured
movement uses Enhanced Input; ceiling/fall only place the initial fixture.
"""
from pathlib import Path
import json
import math
import traceback
import unreal as u

world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
pawn = next(p for p in u.GameplayStatics.get_all_actors_of_class(world, u.NMCharacter) if p.is_locally_controlled())
mapping = u.find_object(pawn, 'IMC_NetMovement')
actions = {k: u.find_object(mapping, 'IA_' + k.title()) for k in ['move', 'sprint', 'slide']}
sub = next(s for s in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if s.query_keys_mapped_to_action(actions['move']))
sub.remove_mapping_context(mapping)
boom = pawn.camera_boom
old_camera = (boom.get_editor_property('bUsePawnControlRotation'), boom.target_arm_length,
              boom.get_editor_property('RelativeRotation'))
scenario = getattr(u, 'nm_footout_scenario', 'full')
if scenario == 'full':
    boom.set_editor_property('bUsePawnControlRotation', False)
    boom.target_arm_length = 520
    boom.set_relative_rotation(u.Rotator(pitch=-12, yaw=-40), False, True)
stages = {
    'full': [('准备', 1), ('冲刺', 1), ('滑铲', 1.95), ('接回跑步', 2.1), ('停止', 1)],
    'rest': [('准备', .5), ('滑铲', 1.95), ('停止', 3)],
    'walk': [('准备', .5), ('走路', 1), ('滑铲', 1.95), ('停止', 3)],
    'hold': [('准备', .5), ('滑铲', 3.5), ('停止', 3)],
    'early': [('准备', .5), ('滑铲', .1), ('停止', 1)],
    'ceiling': [('准备', .5), ('冲刺', .65), ('滑铲', 1.1), ('低顶停留', 4.2), ('离开低顶', 2.2), ('停止', 1)],
    'fall': [('准备', .5), ('冲刺', .6), ('滑铲', 1.3), ('停止', 2)],
}[scenario]
starts = {'ceiling': (1200, 1000, 96), 'fall': (1560, -1000, 296)}
if scenario in starts:
    pawn.set_actor_location_and_rotation(u.Vector(*starts[scenario]), u.Rotator(), False, True)
    pawn.get_controller().set_control_rotation(u.Rotator())
state = {'index': 0, 'at': u.GameplayStatics.get_time_seconds(world), 'last': -1, 'samples': [], 'checks': []}

def inject(move=0, sprint=0, slide=0):
    for k, v in {'move': u.Vector(0, move, 0), 'sprint': u.Vector(sprint, 0, 0), 'slide': u.Vector(slide, 0, 0)}.items():
        sub.inject_input_vector_for_action(actions[k], v, [], [])

def finish(error=None):
    inject()
    sub.add_mapping_context(mapping, 0)
    boom.set_editor_property('bUsePawnControlRotation', old_camera[0])
    boom.target_arm_length = old_camera[1]
    boom.set_relative_rotation(old_camera[2], False, True)
    u.unregister_slate_post_tick_callback(u.nm_footout_handle)
    del u.nm_footout_handle
    report = {'passed': error is None, 'error': error, 'checks': state['checks'], 'samples': state['samples'],
              'input': 'Enhanced Input', 'scenario': scenario, 'action_transform_writes': 0,
              'initial_fixture_position': starts.get(scenario),
              'slide_distance_cm': state.get('distance'), 'map': world.get_path_name()}
    (Path(u.Paths.project_saved_dir()) / f'NetMovement/footout-pie-{scenario}.json').write_text(
        json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')

def check(ok, label):
    state['checks'].append({'检查': label, '通过': bool(ok)})
    assert ok, label

def tick(dt):
    try:
        now = u.GameplayStatics.get_time_seconds(world)
        if now <= state['last']:
            return
        state['last'] = now
        stage, duration = stages[state['index']]
        elapsed = now - state['at']
        position = pawn.get_actor_location()
        if stage == '冲刺': inject(1, 1)
        elif stage == '滑铲': inject(0 if scenario in ['rest', 'early', 'hold'] else 1, 0, 1)
        elif stage in ['接回跑步', '走路', '离开低顶']: inject(1)
        else: inject()
        anim = pawn.mesh.get_anim_instance()
        montage = anim.get_current_active_montage()
        if not state['samples'] or now - state['samples'][-1]['time'] > .04:
            root = pawn.mesh.get_socket_location('root')
            clip = montage.get_editor_property('slot_anim_tracks')[0].get_editor_property('anim_track').get_editor_property('anim_segments')[0].get_editor_property('anim_reference') if montage else None
            state['samples'].append({'time': now, 'stage': stage, 'phase': str(anim.slide_animation),
                'active': anim.slide_animation_active, 'sliding': pawn.character_movement.is_sliding(),
                'clip': clip.get_name() if clip else None,
                'falling': pawn.character_movement.is_falling(), 'crouched': pawn.is_crouched,
                'speed': pawn.get_velocity().length(), 'position': [position.x, position.y, position.z],
                'root_motion': pawn.is_playing_root_motion(),
                'root_offset_cm': math.hypot(root.x-position.x, root.y-position.y),
                'head_z': pawn.mesh.get_socket_location('head').z,
                'montage_time': anim.montage_get_position(montage) if montage else 0,
                'pelvis_height': (pawn.mesh.get_socket_location('pelvis') - pawn.mesh.get_socket_location('root')).z})
        if elapsed < duration:
            return
        if stage == '滑铲':
            state['distance'] = (position - state['slide_start']).length()
            check(state['distance'] > (20 if scenario == 'early' else 500), '按 Ctrl 后胶囊发生真实前移')
            phases = {s['phase'] for s in state['samples'] if s['sliding']}
            check(any('ENTER' in p for p in phases), '按 Ctrl 进入真实滑铲并播放 FootOut 进入段')
            if scenario in ['full', 'rest', 'walk', 'hold']:
                check(any('LOOP' in p for p in phases), '进入动作结束后播放循环段')
        if stage == '低顶停留':
            check(pawn.is_crouched, '低顶内松键保持真实蹲姿胶囊')
            check(any(s['clip'] == 'AS_NMFootOut_ExitCrouch' for s in state['samples']), '低顶退出使用 FootOut 蹲姿退出段')
            check(max(s['head_z'] for s in state['samples'] if s['stage'] == '低顶停留') < 120, '低顶退出时头部保持在顶板下面')
        if stage == '停止':
            if scenario == 'early':
                check(not any('EXIT' in s['phase'] for s in state['samples']), '尚未俯身便松键时直接混合回普通动画')
            elif scenario == 'fall':
                check(any(s['falling'] and not s['active'] for s in state['samples']), '滑出平台后取消滑铲动画并显示空中状态')
            else:
                check(any('EXIT' in s['phase'] for s in state['samples']), '退出段实际播放')
            if scenario in ['rest', 'walk', 'hold']:
                check(any(s['clip'] == 'AS_NMFootOut_ExitStand' for s in state['samples']), '松开移动输入后使用站起退出段')
            check(not anim.slide_animation_active and not pawn.character_movement.is_sliding(), '退出完成后恢复普通移动动画')
            check(not pawn.is_crouched, '空间允许时恢复站姿')
            check(not any(s['root_motion'] for s in state['samples']), '动画未产生第二套 Root Motion 位移')
            check(max(s['root_offset_cm'] for s in state['samples']) < 5, '全程网格根骨贴合胶囊，未偏离到镜头之外')
            finish()
            return
        state['index'] += 1
        state['at'] = now
        if stages[state['index']][0] == '滑铲': state['slide_start'] = position
    except Exception:
        finish(traceback.format_exc())

u.nm_footout_handle = u.register_slate_post_tick_callback(tick)
