"""One network profile in a freshly started multiplayer PIE; no transform writes."""
import json
import traceback
from pathlib import Path
import unreal as u

profile=u.nm_network_profile
worlds=[w for w in u.ObjectIterator(u.World) if '/UEDPIE_' in w.get_path_name()]
sw=next(w for w in worlds if u.GameplayStatics.get_game_mode(w))
owners=[p for w in worlds for p in u.GameplayStatics.get_all_actors_of_class(w,u.NMCharacter) if p.is_locally_controlled()]
pawn=min([p for p in owners if p.get_world()!=sw],key=lambda p:p.player_state.get_editor_property('PlayerId'))
pid=pawn.player_state.get_editor_property('PlayerId')
copies=[p for w in worlds for p in u.GameplayStatics.get_all_actors_of_class(w,u.NMCharacter) if p.player_state.get_editor_property('PlayerId')==pid]
server=next(p for p in copies if p.has_authority())
input_contexts=[]
for owner in owners:
    mapping=u.find_object(owner,'IMC_NetMovement')
    move=u.find_object(mapping,'IA_Move')
    sub=next(s for s in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if s.query_keys_mapped_to_action(move))
    input_contexts.append((mapping,sub))
    if owner==pawn:
        actions={k:u.find_object(mapping,'IA_'+k.title()) for k in ('move','sprint','slide','jump','attack','cancel')}
        local_input=sub
for mapping,sub in input_contexts:sub.remove_mapping_context(mapping)
for w in worlds:
    u.SystemLibrary.execute_console_command(w,'NetEmulation.Off')
    u.SystemLibrary.execute_console_command(w,f"NetEmulation.PktLag {profile['rtt']//2}")
    u.SystemLibrary.execute_console_command(w,f"NetEmulation.PktLoss {profile['loss']}")
u.SystemLibrary.execute_console_command(sw,'t.MaxFPS 60')
perf=u.get_default_object(u.load_class(None,'/Script/UnrealEd.EditorPerformanceSettings'))
if not hasattr(u,'nm_saved_throttle'):u.nm_saved_throttle=perf.get_editor_property('bThrottleCPUWhenNotForeground')
perf.set_editor_property('bThrottleCPUWhenNotForeground',False)
edge=profile['rtt']>=500
stages=[('warmup',8),('sprint',1),('slide',1.2),('after_slide',4 if edge else 2),('attack',4.5 if edge else 3.2),
        ('after_attack',2 if edge else 1),('cancel',5 if edge else 3),('recovery',.8),('settled',4 if edge else 2)]
state={'index':0,'at':u.GameplayStatics.get_time_seconds(sw),'last':-1,'checks':[],'samples':[],'corrections':[],
       'saw_slide':False,'saw_root':False,'last_corrections':0,'dt':[],'start_sequence':server.combat.action.sequence}

def inject(move=(0,0,0),**values):
    for k,action in actions.items():
        v=move if k=='move' else (values.get(k,0),0,0)
        local_input.inject_input_vector_for_action(action,u.Vector(*v),[],[])

def check(ok,text):
    state['checks'].append({'检查':text,'通过':bool(ok)})
    assert ok,text

def settled_error():
    return max((p.get_actor_location()-server.get_actor_location()).length() for p in copies)

def finish(error=None):
    u.unregister_slate_post_tick_callback(u.nm_p3_handle);del u.nm_p3_handle
    inject()
    m=pawn.character_movement
    report={'passed':error is None,'error':error,'profile':profile,'topology':'dedicated' if len(worlds)==3 else 'listen',
            'simulation':'每个世界仅出包延迟 RTT/2、出包丢包率为配置值；检查结束之后才关闭模拟',
            'checks':state['checks'],'samples':state['samples'],'corrections':state['corrections'],
            'correction_count':m.correction_count,'max_correction_cm':m.max_correction_distance,
            'fps':len(state['dt'])/sum(state['dt']) if state['dt'] else 0,
            'max_saved_moves':max((s['saved_moves'] for s in state['samples']),default=0),
            'final_position_error_cm':settled_error(),'no_transform_writes':True}
    suffix='-video' if profile.get('video') else ''
    out=Path(u.Paths.project_saved_dir())/'NetMovement'/f"p3-{'dedicated' if len(worlds)==3 else 'listen'}-{profile['rtt']}-{profile['loss']}{suffix}.json"
    out.write_text(json.dumps(report,ensure_ascii=False,separators=(',',':')),encoding='utf-8')
    for w in worlds:u.SystemLibrary.execute_console_command(w,'NetEmulation.Off')
    for mapping,sub in input_contexts:sub.add_mapping_context(mapping,0)

def tick(dt):
    try:
        now=u.GameplayStatics.get_time_seconds(sw)
        if now<=state['last']:return
        delta=now-state['last']
        state['last']=now
        stage,duration=stages[state['index']]; elapsed=now-state['at']; m=pawn.character_movement
        if stage!='warmup':
            state['dt'].append(delta)
            if m.correction_count!=state['last_corrections']:
                state['corrections'].append({'time':round(now,3),'phase':stage,'distance_cm':m.last_correction_distance,
                                             'events_since_sample':m.correction_count-state['last_corrections']})
                state['last_corrections']=m.correction_count
            if not state['samples'] or now-state['samples'][-1]['time']>.1:
                pos=pawn.get_actor_location()
                state['samples'].append({'time':round(now,3),'phase':stage,'rtt_ms':pawn.player_state.get_ping_in_milliseconds(),
                    'speed':pawn.get_velocity().length(),'saved_moves':m.get_saved_move_count(),'mode':str(m.movement_mode),'custom':m.custom_movement_mode,
                    'pos':[pos.x,pos.y,pos.z],'server_x':server.get_actor_location().x,'corrections':m.correction_count,
                    'attack_sequence':pawn.combat.action.sequence,'attack_active':pawn.combat.is_attacking(),'root_motion':pawn.is_playing_root_motion()})
        if stage in ('sprint','recovery'):inject(move=(0,1,0),sprint=1)
        elif stage=='slide':
            inject(move=(0,1,0),sprint=1,slide=1)
            state['saw_slide'] |= m.is_sliding() and server.character_movement.is_sliding()
        elif stage=='attack':
            inject(attack=int(elapsed<.08),move=(1,0,0) if pawn.combat.is_attacking() else (0,0,0),
                   jump=int(pawn.combat.is_attacking() and .5<elapsed<.6))
            state['saw_root'] |= all(p.is_playing_root_motion() and p.combat.is_attacking() for p in copies)
        elif stage=='cancel':inject(attack=int(elapsed<.08),cancel=int(.5<elapsed<.6))
        else:inject()
        if elapsed<=duration:return
        if stage=='warmup':
            for name in ('CorrectionCount','LastCorrectionDistance','MaxCorrectionDistance'):m.set_editor_property(name,0)
        elif stage=='sprint':
            check(pawn.get_velocity().length()>700,'本地冲刺响应达到配置速度')
            check(server.character_movement.wants_to_sprint,'服务端恢复冲刺输入')
        elif stage=='slide':
            check(state['saw_slide'],'延迟／丢包下本地与服务端均进入滑铲')
            check(pawn.get_velocity().length()<700,'滑铲保持输入时仍然减速')
        elif stage=='after_slide':
            check(all(not p.character_movement.is_sliding() and not p.is_crouched for p in copies),'松键后所有副本退出滑铲并站起')
            check(settled_error()<8,'滑铲停止后副本位置收敛')
            if not edge:check(max((c['distance_cm'] for c in state['corrections'] if c['phase'] in ('sprint','slide','after_slide')),default=0)<10,'基础条件下冲刺／滑铲无大于 10cm 校正')
        elif stage=='after_attack':
            if not edge:check(state['saw_root'],'所有副本播放服务端确认的 Root Motion')
            check(all(not p.combat.is_attacking() and not p.is_playing_root_motion() and not p.character_movement.combat_movement_locked for p in copies),'完整攻击结束后无残留动作限制')
            check(settled_error()<8,'完整攻击结束后副本位置收敛')
        elif stage=='cancel':
            check(all(p.combat.action.sequence==state['start_sequence']+2 and not p.combat.is_attacking() for p in copies),'可靠攻击／取消请求最终到达且序号一致')
            check(all(p.combat.action.end_reason==u.NMAttackEnd.CANCELLED for p in copies),'取消结果在所有副本生效')
        elif stage=='recovery':check(m.is_sprinting() and pawn.get_velocity().length()>700,'取消后移动输入恢复')
        elif stage=='settled':
            check(all(not p.combat.is_attacking() and not p.is_playing_root_motion() and not p.character_movement.combat_movement_locked for p in copies),'最终无攻击／根运动／输入锁残留')
            check(not m.wants_to_slide and not m.wants_to_sprint and not server.character_movement.wants_to_slide and not server.character_movement.wants_to_sprint,'最终松键意图到达服务端')
            check(settled_error()<8,'最终所有角色副本位置收敛')
            finish();return
        state['index']+=1;state['at']=now
    except Exception:finish(traceback.format_exc())

assert not hasattr(u,'nm_p3_handle')
u.nm_p3_handle=u.register_slate_post_tick_callback(tick)
