"""Real multiplayer movement inputs. Set u.nm_latency_ms before running for each profile."""
import json
import traceback
from pathlib import Path
import unreal as u

worlds=[w for w in u.ObjectIterator(u.World) if '/UEDPIE_' in w.get_path_name()]
sw=next(w for w in worlds if u.GameplayStatics.get_game_mode(w))
owners=[p for w in worlds if w!=sw for p in u.GameplayStatics.get_all_actors_of_class(w,u.NMCharacter) if p.is_locally_controlled()]
pawn=min(owners,key=lambda p:p.player_state.get_editor_property('PlayerId'))
pid=pawn.player_state.get_editor_property('PlayerId')
copies=[p for w in worlds for p in u.GameplayStatics.get_all_actors_of_class(w,u.NMCharacter) if p.player_state.get_editor_property('PlayerId')==pid]
server=next(p for p in copies if p.has_authority())
mapping=u.find_object(pawn,'IMC_NetMovement')
actions={k:u.find_object(mapping,'IA_'+k.title()) for k in ('move','sprint','slide')}
sub=next(s for s in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if s.query_keys_mapped_to_action(actions['move']))
lag=getattr(u,'nm_latency_ms',0)
for w in worlds:
    u.SystemLibrary.execute_console_command(w,'NetEmulation.Off')
    u.SystemLibrary.execute_console_command(w,f'NetEmulation.PktLag {lag//2}')
u.SystemLibrary.execute_console_command(sw,'t.MaxFPS 60')
perf=u.get_default_object(u.load_class(None,'/Script/UnrealEd.EditorPerformanceSettings'))
if not hasattr(u,'nm_saved_throttle'): u.nm_saved_throttle=perf.get_editor_property('bThrottleCPUWhenNotForeground')
perf.set_editor_property('bThrottleCPUWhenNotForeground',False)
state={'case':-1,'phase':'setup','at':0,'last':-1,'checks':[],'samples':[]}
cases=['flat','wall','tunnel','slope','stairs','correction']
starts=[(0,-130,96),(2550,850,96),(1100,1000,96),(600,-1000,96),(100,1000,96),(0,-130,96)]

def inject(move=0,sprint=0,slide=0):
    for k,v in {'move':u.Vector(0,move,0),'sprint':u.Vector(sprint,0,0),'slide':u.Vector(slide,0,0)}.items():
        sub.inject_input_vector_for_action(actions[k],v,[],[])

def check(ok,label):
    state['checks'].append({'检查':label,'通过':bool(ok)})
    assert ok,label

def phase(name,now):
    state.update(phase=name,at=now)
    inject()

def next_case(now):
    state['case']+=1
    if state['case']==len(cases): finish(); return
    # Only scenario placement changes transforms. All measured movement uses real input.
    inject()
    for p in copies:
        p.character_movement.stop_movement_immediately()
        p.character_movement.set_movement_mode(u.MovementMode.MOVE_WALKING)
        p.set_actor_location_and_rotation(u.Vector(*starts[state['case']]),u.Rotator(),False,True)
    pawn.get_controller().set_control_rotation(u.Rotator())
    state.update(saw_slide=False,saw_slope=False,saw_fall=False,saw_stair=False)
    phase('settle',now)

def finish(error=None):
    u.unregister_slate_post_tick_callback(u.nm_p1_handle)
    del u.nm_p1_handle
    inject()
    report={'passed':error is None,'error':error,'target_rtt_ms':lag,'lag_direction':'每个世界发包延迟 RTT/2；无额外入包延迟',
            'topology':'Dedicated+2 clients' if len(worlds)==3 else 'Listen+client','checks':state['checks'],'samples':state['samples'],
            'correction_count':pawn.character_movement.correction_count,'max_correction_cm':pawn.character_movement.max_correction_distance,
            'placement':'每个场景开始前同步放置三份角色；校正场景仅服务端横移 80cm，随后完全依赖 CMC 校正重放'}
    name=f"p1-{'dedicated' if len(worlds)==3 else 'listen'}-{lag}.json"
    (Path(u.Paths.project_saved_dir())/'NetMovement'/name).write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')

def tick(dt):
    try:
        now=u.GameplayStatics.get_time_seconds(sw)
        if now<=state['last']: return
        state['last']=now
        if state['case']<0: next_case(now); return
        elapsed=now-state['at']; case=cases[state['case']]; ph=state['phase']; m=pawn.character_movement
        pos=pawn.get_actor_location()
        if ph=='settle':
            if elapsed>1.5: phase('run',now)
            return
        if len(state['samples'])==0 or now-state['samples'][-1]['time']>.1:
            state['samples'].append({'time':round(now,3),'case':case,'phase':ph,'x':pos.x,'z':pos.z,'speed':pawn.get_velocity().length(),
                'server_mode':str(server.character_movement.movement_mode),'mode':str(m.movement_mode),'custom':m.custom_movement_mode,
                'crouched':pawn.is_crouched,'saved':m.get_saved_move_count(),'corrections':m.correction_count,'rtt_ms':pawn.player_state.get_ping_in_milliseconds()})
        state['saw_slide'] |= m.is_sliding() and server.character_movement.is_sliding()
        state['saw_slope'] |= pos.z>145
        state['saw_fall'] |= m.is_falling()
        state['saw_stair'] |= pos.z>150
        if ph=='run':
            inject(1,1,0)
            duration={'flat':.9,'wall':.65,'tunnel':.9,'slope':.65,'stairs':1.7,'correction':.9}[case]
            if elapsed>duration:
                if case=='stairs':
                    check(state['saw_stair'],'实际地图四级台阶能够行走上阶')
                    phase('rest',now)
                else:
                    check(m.is_sprinting(),'冲刺意图在拥有者生效：'+case)
                    check(server.character_movement.wants_to_sprint,'服务端移动包恢复冲刺意图：'+case)
                    state['initial_slide_speed']=pawn.get_velocity().length()
                    phase('slide',now)
        elif ph=='slide':
            inject(1,1,1)
            if case=='correction' and elapsed>.3 and not state.get('correction_injected'):
                state['correction_injected']=True
                state['before_correction']=m.correction_count
                server.set_actor_location(server.get_actor_location()+u.Vector(0,80,0),False,True)
            duration={'flat':1.2,'wall':1.0,'tunnel':.7,'slope':2.4,'correction':1.5}[case]
            if elapsed>duration:
                check(state['saw_slide'],'拥有者与服务端实际进入 Custom Slide：'+case)
                if case=='flat': check(pawn.get_velocity().length()<state['initial_slide_speed']-100,'前进键保持时滑铲持续减速')
                if case=='wall': check(pos.x<3145 and pawn.get_velocity().length()<5,'滑铲撞墙停止且未穿透')
                if case=='tunnel': check(1750<pos.x<2450 and pawn.is_crouched,'低顶通道中滑铲碰撞胶囊保持蹲姿')
                if case=='slope':
                    check(state['saw_slope'],'实际坡面改变角色高度')
                    # Continue forward after friction consumes the slide, then step off the ledge.
                    phase('ledge',now); return
                phase('rest',now)
        elif ph=='ledge':
            inject(1,1,0)
            if elapsed>1.4:
                check(state['saw_fall'],'滑铲／恢复行走离开平台真实进入 Falling')
                phase('rest',now)
        elif ph=='rest':
            inject()
            if elapsed>1.2:
                check(not m.is_sliding() and not server.character_movement.is_sliding(),'松键后三端退出滑铲：'+case)
                check(all((p.get_actor_location()-server.get_actor_location()).length()<8 for p in copies),'松键后拥有者／服务端／远端位置收敛：'+case)
                if case=='tunnel':
                    check(pawn.is_crouched,'低顶下松开 Ctrl 后保持蹲姿')
                    phase('exit_tunnel',now); return
                if case=='correction':
                    check(m.correction_count>state['before_correction'],'真实权威偏移触发拥有者校正')
                    check(not m.wants_to_slide and not m.wants_to_sprint,'校正重放后保留最新松键状态')
                next_case(now)
        elif ph=='exit_tunnel':
            inject(1,1,0)
            if elapsed>4.5:
                check(not pawn.is_crouched and pos.x>2540,'走出低顶后自动站起')
                check(m.is_sprinting(),'站起后恢复仍按住的冲刺')
                next_case(now)
    except Exception:
        finish(traceback.format_exc())

assert not hasattr(u,'nm_p1_handle')
u.nm_p1_handle=u.register_slate_post_tick_callback(tick)
