"""P0 support probe in real multiplayer PIE, started by UE MCP.

Movement uses Enhanced Input. The montage is deliberately started on all copies
for this support probe; production combat replication is a separate P2 gate.
"""
import json
import traceback
from pathlib import Path
import unreal as u

worlds = [w for w in u.ObjectIterator(u.World) if '/UEDPIE_' in w.get_path_name()]
server_world = next(w for w in worlds if u.GameplayStatics.get_game_mode(w))
locals_ = [p for w in worlds if w != server_world for p in u.GameplayStatics.get_all_actors_of_class(w, u.NMCharacter) if p.is_locally_controlled()]
assert locals_, '没有独立客户端拥有的角色。'
pawn = sorted(locals_, key=lambda p:p.player_state.get_editor_property('PlayerId'))[0]
player_id = pawn.player_state.get_editor_property('PlayerId')
copies = [p for w in worlds for p in u.GameplayStatics.get_all_actors_of_class(w, u.NMCharacter) if p.player_state.get_editor_property('PlayerId') == player_id]
server = next(p for p in copies if p.has_authority())
mapping = u.find_object(pawn, 'IMC_NetMovement')
actions = {name:u.find_object(mapping,'IA_'+name.title()) for name in ('move','jump','look')}
subsystem = next(s for s in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if s.query_keys_mapped_to_action(actions['move']))
montage = u.load_asset('/Game/SlayTheSpireDemo/NetMovement/Characters/Manny/Anims/AM_NMLunge')
start = pawn.get_actor_location()
state = {'phase':0,'at':u.GameplayStatics.get_time_seconds(server_world),'last':-1,'checks':[],'samples':[]}

def inject(**values):
    for name, action in actions.items():
        value = values.get(name,0)
        subsystem.inject_input_vector_for_action(action, u.Vector(*value) if isinstance(value,tuple) else u.Vector(value,0,0), [], [])

def check(ok, text):
    state['checks'].append({'检查':text,'通过':bool(ok)})
    assert ok,text

def phase(n, now):
    state.update(phase=n,at=now)
    inject()

def finish(error=None):
    u.unregister_slate_post_tick_callback(u.nm_p0_handle)
    del u.nm_p0_handle
    inject()
    topology = [{'world':w.get_path_name(),'server':bool(u.GameplayStatics.get_game_mode(w)),
                 'pawns':[{'id':p.player_state.get_editor_property('PlayerId'),'role':str(p.get_local_role()),'local':p.is_locally_controlled()} for p in u.GameplayStatics.get_all_actors_of_class(w,u.NMCharacter)]} for w in worlds]
    report = {'passed':error is None,'topology':topology,'checks':state['checks'],'samples':state['samples'],'error':error,
              'scope':'输入与移动同步；所有副本同时启动 Montage 的支撑探针，不代表正式攻击同步已验收'}
    name = 'p0-dedicated.json' if len(worlds)==3 else 'p0-listen.json'
    (Path(u.Paths.project_saved_dir())/'NetMovement'/name).write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')

def tick(dt):
    try:
        now = u.GameplayStatics.get_time_seconds(server_world)
        if now <= state['last']: return
        state['last'] = now
        elapsed = now-state['at']
        n = state['phase']
        if n == 0:
            inject(move=(0,1,0))
            if elapsed > 1:
                check(pawn.get_actor_location().x > start.x+250, '客户端前进输入产生实际位移')
                phase(1,now)
        elif n == 1:
            if elapsed > .6:
                check((pawn.get_actor_location()-server.get_actor_location()).length()<5,'松开后客户端与服务端位置收敛')
                check(all((p.get_actor_location()-server.get_actor_location()).length()<5 for p in copies),'其他客户端看到同一角色的位置')
                state['ground_z'] = pawn.get_actor_location().z
                phase(2,now)
        elif n == 2:
            inject(jump=1 if elapsed<.12 else 0)
            state['max_z'] = max(state.get('max_z',0), pawn.get_actor_location().z)
            if elapsed > 1.5:
                check(state['max_z']>state['ground_z']+50,'客户端跳跃实际离地')
                check(abs(pawn.get_actor_location().z-state['ground_z'])<5,'跳跃后落回地面')
                state['root_start'] = server.get_actor_location()
                state['hand_start'] = server.mesh.get_socket_location('hand_r')-server.get_actor_location()
                state['hand_delta'] = 0
                for p in copies:
                    duration = p.play_anim_montage(montage,1.0)
                    check(duration>0, 'Montage 可启动：'+p.get_path_name())
                phase(3,now)
        elif n == 3:
            hand = server.mesh.get_socket_location('hand_r')-server.get_actor_location()
            state['hand_delta'] = max(state['hand_delta'], (hand-state['hand_start']).length())
            state['samples'].append({'time':round(elapsed,3),'server_x':server.get_actor_location().x,'client_x':pawn.get_actor_location().x,
                'server_root_motion':server.is_playing_root_motion(),'server_hand':[hand.x,hand.y,hand.z]})
            if elapsed > 2.5:
                check(server.get_actor_location().x-state['root_start'].x>100, '服务端 CharacterMovement 实际执行根位移')
                check(state['hand_delta']>15,'服务端手部骨骼随 Montage 更新')
                check((pawn.get_actor_location()-server.get_actor_location()).length()<5,'根运动结束后拥有者与服务端位置收敛')
                check(not pawn.is_playing_root_motion(),'Montage 结束后退出根运动')
                finish()
    except Exception:
        finish(traceback.format_exc())

assert not hasattr(u,'nm_p0_handle')
u.nm_p0_handle = u.register_slate_post_tick_callback(tick)
