"""Exercise Ctrl re-entry through Enhanced Input in a fresh NetMovement PIE.

Set u.nm_repeat_case to fast / exit / walk. Records the actual animation,
camera and movement on the controlling pawn and its replicated copies.
"""
from pathlib import Path
import json
import traceback
import unreal as u

case = getattr(u, 'nm_repeat_case', 'fast')
pawns = [p for p in u.ObjectIterator(u.NMCharacter) if p.get_world()
         and '/UEDPIE_' in p.get_path_name()]
owners = [p for p in pawns if p.is_locally_controlled() and p.get_controller()]
pawn = min(owners, key=lambda p: p.player_state.get_editor_property('PlayerId'))
world = pawn.get_world()
copies = [p for p in pawns if p.player_state
          and p.player_state.get_editor_property('PlayerId') == pawn.player_state.get_editor_property('PlayerId')
          and any(p.get_world() == owner.get_world() for owner in owners)]
mapping = u.find_object(pawn, 'IMC_NetMovement')
actions = {k: u.find_object(mapping, 'IA_' + k.title()) for k in ['move', 'slide']}
sub = next(s for s in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem)
           if s.query_keys_mapped_to_action(actions['move']))
sub.remove_mapping_context(mapping)
press, release = (.3, .2) if case == 'exit' else (.15, .05)
stages = [('准备', .5, False)] + [('按下', press, True), ('松开', release, False)] * 10
stages += [('恢复', 3., False), ('再次完整滑铲', 1.95, True), ('结束', 3., False)]
state = dict(index=0, at=u.GameplayStatics.get_time_seconds(world), samples=[], checks=[])

def check(condition, description):
    state['checks'].append({'检查': description, '通过': bool(condition)})
    assert condition, description

def inject(pressed=False, walking=False):
    sub.inject_input_vector_for_action(actions['slide'], u.Vector(int(pressed), 0, 0), [], [])
    sub.inject_input_vector_for_action(actions['move'], u.Vector(0, int(walking), 0), [], [])

def finish(error=None):
    inject()
    sub.add_mapping_context(mapping, 0)
    u.unregister_slate_post_tick_callback(u.nm_repeat_handle)
    del u.nm_repeat_handle
    result = dict(passed=error is None, error=error, case=case, input='Enhanced Input',
                  map=world.get_path_name(), network_profile=getattr(u, 'nm_repeat_network_profile', None),
                  checks=state['checks'], samples=state['samples'])
    (Path(u.Paths.project_saved_dir()) / f'NetMovement/repeat-{case}.json').write_text(
        json.dumps(result, ensure_ascii=False, indent=2), encoding='utf-8')

def tick(dt):
    try:
        now = u.GameplayStatics.get_time_seconds(world)
        stage, duration, pressed = stages[state['index']]
        inject(pressed, case == 'walk' and stage in ['按下', '松开'])
        for p in copies:
            anim = p.mesh.get_anim_instance()
            montage = anim.get_current_active_montage()
            pos = p.get_actor_location()
            root = p.mesh.get_socket_location('root')
            state['samples'].append(dict(time=now, stage=stage, index=state['index'],
                pawn=p.get_path_name(), owner=p == pawn, role=str(p.get_local_role()),
                phase=str(anim.slide_animation), active=anim.slide_animation_active,
                montage=montage.get_name() if montage else None,
                montage_time=anim.montage_get_position(montage) if montage else 0.,
                sliding=p.character_movement.is_sliding(), crouched=p.is_crouched,
                speed=p.get_velocity().length(), position=[pos.x, pos.y, pos.z],
                root_z=root.z, pelvis_height=p.mesh.get_socket_location('pelvis').z-root.z,
                camera_z=p.camera.get_world_location().z,
                camera_mount_z=p.camera_boom.get_editor_property('RelativeLocation').z,
                rtt_ms=p.player_state.get_ping_in_milliseconds(),
                correction_max=p.character_movement.max_correction_distance))
        if now-state['at'] < duration:
            return
        samples = [s for s in state['samples'] if s['owner']]
        if stage == '恢复':
            repeated = [s for s in samples if s['stage'] in ['按下', '松开']]
            entry_time = next(s['time'] for s in repeated if 'ENTER' in s['phase'])
            entry = [s for s in repeated if 0 <= s['time']-entry_time <= .15]
            rebound = max(s['pelvis_height']-min(p['pelvis_height'] for p in entry[:i+1])
                          for i, s in enumerate(entry))
            check(rebound < 5., '首次按下的进入动作无下蹲再弹起')
            entries = {s['montage'] for s in repeated if 'ENTER' in s['phase'] and s['montage']}
            check(len(entries) == 1, '十次连按仅从头播放一次进入段')
            check(any('LOOP' in s['phase'] for s in repeated), '连按期间进入连续滑行姿势')
            check(any(s['sliding'] for s in repeated), '连按期间发生实际滑铲')
            check(max(s['position'][0] for s in repeated)-min(s['position'][0] for s in repeated) > 200,
                  '连按期间胶囊实际前移超过两米')
            offsets = [s['camera_z']-s['root_z'] for s in samples]
            check(max(offsets)-min(offsets) < 2., '胶囊反复缩放时镜头相对地面高度稳定')
            check(not samples[-1]['active'] and not samples[-1]['crouched'], '停止连按后恢复普通动画和站姿')
        if stage == '结束':
            normal = [s for s in samples if s['stage'] == '再次完整滑铲']
            check(any('ENTER' in s['phase'] for s in normal) and any('LOOP' in s['phase'] for s in normal),
                  '恢复后再次按键可正常播放完整进入段并衔接滑行')
            check(not samples[-1]['active'] and not samples[-1]['sliding'] and not samples[-1]['crouched'],
                  '最终松键后正常恢复，无残留滑铲状态')
            for p in copies:
                remote = [s for s in state['samples'] if s['pawn'] == p.get_path_name()]
                check(any(s['active'] for s in remote) and not remote[-1]['active'],
                      '角色副本完成滑铲动画并正常退出：' + str(p.get_local_role()))
            finish()
            return
        state['index'] += 1
        state['at'] = now
    except Exception:
        finish(traceback.format_exc())

u.nm_repeat_handle = u.register_slate_post_tick_callback(tick)
