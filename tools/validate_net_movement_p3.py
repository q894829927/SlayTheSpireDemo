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
visual_copies=[p for p in copies if any(owner.get_world()==p.get_world() for owner in owners)]
server=next(p for p in copies if p.has_authority())
input_contexts=[]
for owner in owners:
    mapping=u.find_object(owner,'IMC_NetMovement')
    move=u.find_object(mapping,'IA_Move')
    sub=next(s for s in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if s.query_keys_mapped_to_action(move))
    input_contexts.append((mapping,sub))
    if owner==pawn:
        actions={k:u.find_object(mapping,'IA_'+k.title()) for k in ('move','sprint','slide')}
        local_input=sub
for mapping,sub in input_contexts:sub.remove_mapping_context(mapping)
for w in worlds:
    u.SystemLibrary.execute_console_command(w,'NetEmulation.Off')
    u.SystemLibrary.execute_console_command(w,f"NetEmulation.PktLag {profile['rtt']//2}")
    u.SystemLibrary.execute_console_command(w,f"NetEmulation.PktLoss {profile['loss']}")
if not hasattr(u,'nm_saved_maxfps'):u.nm_saved_maxfps=u.SystemLibrary.get_console_variable_float_value('t.MaxFPS')
u.SystemLibrary.execute_console_command(sw,'t.MaxFPS 60')
perf=u.get_default_object(u.load_class(None,'/Script/UnrealEd.EditorPerformanceSettings'))
if not hasattr(u,'nm_saved_throttle'):u.nm_saved_throttle=perf.get_editor_property('bThrottleCPUWhenNotForeground')
perf.set_editor_property('bThrottleCPUWhenNotForeground',False)
edge=profile['rtt']>=500
stages=[('warmup',8),('rest_slide',2.8),('rest_settled',4 if edge else 2),('sprint',1),('slide',1.2),('after_slide',4 if edge else 2),
        ('recovery',.8),('settled',4 if edge else 2)]
state={'index':0,'at':u.GameplayStatics.get_time_seconds(sw),'last':-1,'checks':[],'samples':[],'corrections':[],
       'saw_slide':False,'saw_rest_slide':False,'last_corrections':0,'dt':[],
       'animation_phases':{p.get_world().get_path_name():set() for p in visual_copies},'entry_drop_state':0}
drop_vars=['p.NetForceClientServerMoveLossPercent','p.NetForceClientServerMoveLossDuration']
original_drop=[u.SystemLibrary.get_console_variable_float_value(v) for v in drop_vars]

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
    report={'scope':'movement-only','passed':error is None,'error':error,'profile':profile,'topology':'dedicated' if len(worlds)==3 else 'listen',
            'simulation':'每个世界仅出包延迟 RTT/2、出包丢包率为配置值；检查结束之后才关闭模拟',
            'checks':state['checks'],'samples':state['samples'],'corrections':state['corrections'],
            'correction_count':m.correction_count,'max_correction_cm':m.max_correction_distance,
            'fps':len(state['dt'])/sum(state['dt']) if state['dt'] else 0,
            'max_saved_moves':max((s['saved_moves'] for s in state['samples']),default=0),
            'final_position_error_cm':settled_error(),'no_transform_writes':True}
    report['animation_phases']={k:sorted(v) for k,v in state['animation_phases'].items()}
    report['rest_slide_distance_cm']=state.get('rest_distance')
    if profile.get('drop_entry'):report['entry_drop_window']=state['entry_drop_window']
    suffix='-video' if profile.get('video') else ''
    if profile.get('drop_entry'):suffix+='-entry-loss'
    out=Path(u.Paths.project_saved_dir())/'NetMovement'/f"p3-{'dedicated' if len(worlds)==3 else 'listen'}-{profile['rtt']}-{profile['loss']}{suffix}.json"
    out.write_text(json.dumps(report,ensure_ascii=False,separators=(',',':')),encoding='utf-8')
    for w in worlds:u.SystemLibrary.execute_console_command(w,'NetEmulation.Off')
    if profile.get('drop_entry'):
        for name,value in zip(drop_vars,original_drop):u.SystemLibrary.execute_console_command(sw,f'{name} {value}')
        u.SystemLibrary.execute_console_command(sw,'Log LogNetPlayerMovement Default')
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
                    'pos':[pos.x,pos.y,pos.z],'server_x':server.get_actor_location().x,'corrections':m.correction_count})
        if stage.startswith('rest_'):
            for p in visual_copies:state['animation_phases'][p.get_world().get_path_name()].add(str(p.mesh.get_anim_instance().slide_animation))
        if stage=='rest_slide':
            inject(slide=1)
            if profile.get('drop_entry') and state['entry_drop_state']<2:
                if state['entry_drop_state']==0:
                    u.SystemLibrary.execute_console_command(sw,'Log LogNetPlayerMovement Log')
                    u.SystemLibrary.execute_console_command(sw,drop_vars[1]+' 0')
                    u.SystemLibrary.execute_console_command(sw,drop_vars[0]+' 1')
                    state['entry_drop_window']=[now]
                    state['entry_drop_state']=1
                elif now-state['entry_drop_window'][0]>=.05:
                    u.SystemLibrary.execute_console_command(sw,drop_vars[0]+' 0')
                    state['entry_drop_window'].append(now)
                    state['entry_drop_state']=2
            state['saw_rest_slide'] |= m.is_sliding() and server.character_movement.is_sliding()
        elif stage in ('sprint','recovery'):inject(move=(0,1,0),sprint=1)
        elif stage=='slide':
            inject(move=(0,1,0),sprint=1,slide=1)
            state['saw_slide'] |= m.is_sliding() and server.character_movement.is_sliding()
        else:inject()
        if elapsed<=duration:return
        if stage=='warmup':
            for name in ('CorrectionCount','LastCorrectionDistance','MaxCorrectionDistance'):m.set_editor_property(name,0)
            state['rest_start']=pawn.get_actor_location()
        elif stage=='rest_slide':
            state['rest_distance']=(pawn.get_actor_location()-state['rest_start']).length()
            check(state['saw_rest_slide'] and state['rest_distance']>500,'原地仅按 Ctrl，本地与服务端起滑并实际前移超过 5 米')
            check(not m.is_sliding() and pawn.get_velocity().length()<1,'持续按住 Ctrl 在自然减速结束后不会重复起滑')
        elif stage=='rest_settled':
            check(settled_error()<8,'原地滑铲结束后所有副本位置收敛')
            check(all(all(any(phase in p for p in phases) for phase in ('ENTER','LOOP','EXIT')) for phases in state['animation_phases'].values()),'拥有者与可视远端副本都播放 FootOut 进入、循环和退出')
        elif stage=='sprint':
            check(pawn.get_velocity().length()>700,'本地冲刺响应达到配置速度')
            check(server.character_movement.wants_to_sprint,'服务端恢复冲刺输入')
            state['slide_start']=pawn.get_actor_location()
        elif stage=='slide':
            check(state['saw_slide'],'延迟／丢包下本地与服务端均进入滑铲')
            check(pawn.get_velocity().length()<700,'滑铲保持输入时仍然减速')
            check((pawn.get_actor_location()-state['slide_start']).length()>200,'滑铲阶段角色实际位移超过 200cm')
        elif stage=='after_slide':
            check(all(not p.character_movement.is_sliding() and not p.is_crouched for p in copies),'松键后所有副本退出滑铲并站起')
            check(settled_error()<8,'滑铲停止后副本位置收敛')
            if not edge:check(max((c['distance_cm'] for c in state['corrections'] if c['phase'] in ('rest_slide','rest_settled','sprint','slide','after_slide')),default=0)<10,'基础条件下原地／冲刺滑铲无大于 10cm 校正')
        elif stage=='recovery':check(m.is_sprinting() and pawn.get_velocity().length()>700,'退出滑铲后可再次冲刺')
        elif stage=='settled':
            check(not m.wants_to_slide and not m.wants_to_sprint and not server.character_movement.wants_to_slide and not server.character_movement.wants_to_sprint,'最终松键意图到达服务端')
            check(settled_error()<8,'最终所有角色副本位置收敛')
            finish();return
        state['index']+=1;state['at']=now
    except Exception:finish(traceback.format_exc())

assert not hasattr(u,'nm_p3_handle')
u.nm_p3_handle=u.register_slate_post_tick_callback(tick)
