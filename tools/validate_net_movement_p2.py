"""Server-confirmed attacks through real inputs, with authority and every replica observed."""
import json
import traceback
from pathlib import Path
import unreal as u

worlds=[w for w in u.ObjectIterator(u.World) if '/UEDPIE_' in w.get_path_name()]
sw=next(w for w in worlds if u.GameplayStatics.get_game_mode(w))
owners=[p for w in worlds for p in u.GameplayStatics.get_all_actors_of_class(w,u.NMCharacter) if p.is_locally_controlled()]
a=min([p for p in owners if p.get_world()!=sw],key=lambda p:p.player_state.get_editor_property('PlayerId'))
b=next(p for p in owners if p!=a)
ids=[p.player_state.get_editor_property('PlayerId') for p in (a,b)]
copies=[[p for w in worlds for p in u.GameplayStatics.get_all_actors_of_class(w,u.NMCharacter) if p.player_state.get_editor_property('PlayerId')==pid] for pid in ids]
sa,sb=[next(p for p in group if p.has_authority()) for group in copies]
actions=[]; subs=[]
for p in (a,b):
    mapping=u.find_object(p,'IMC_NetMovement')
    acts={k:u.find_object(mapping,'IA_'+k.title()) for k in ('move','sprint','slide','jump','attack','cancel')}
    actions.append(acts)
    subs.append(next(s for s in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if s.query_keys_mapped_to_action(acts['move'])))
for p,sub in zip((a,b),subs):
    sub.remove_mapping_context(u.find_object(p,'IMC_NetMovement'))
for w in worlds: u.SystemLibrary.execute_console_command(w,'NetEmulation.Off')
u.SystemLibrary.execute_console_command(sw,'t.MaxFPS 60')
perf=u.get_default_object(u.load_class(None,'/Script/UnrealEd.EditorPerformanceSettings'))
if not hasattr(u,'nm_saved_throttle'): u.nm_saved_throttle=perf.get_editor_property('bThrottleCPUWhenNotForeground')
perf.set_editor_property('bThrottleCPUWhenNotForeground',False)
cases=['root_motion','slide_attack','cancel','hit_interrupt','ledge_cancel']
state={'index':-1,'phase':'setup','at':0,'last':-1,'checks':[],'samples':[]}

def inject(index=0,move=(0,0,0),**values):
    for k,action in actions[index].items():
        v=move if k=='move' else (values.get(k,0),0,0)
        subs[index].inject_input_vector_for_action(action,u.Vector(*v),[],[])

def check(ok,text):
    state['checks'].append({'检查':text,'通过':bool(ok)})
    assert ok,text

def phase(name,now):
    state.update(phase=name,at=now)
    inject();inject(1)

def next_case(now):
    state['index']+=1
    if state['index']==len(cases): finish();return
    case=cases[state['index']]
    positions=[(0,0,96),(0,850,96)]
    if case=='hit_interrupt': positions[1]=(230,0,96)
    if case=='ledge_cancel': positions[0]=(2100,-1000,295)
    for group,position in zip(copies,positions):
        for p in group:
            p.character_movement.stop_movement_immediately()
            p.character_movement.set_movement_mode(u.MovementMode.MOVE_WALKING)
            p.set_actor_location_and_rotation(u.Vector(*position),u.Rotator(),False,True)
    for p in (a,b): p.get_controller().set_control_rotation(u.Rotator())
    state.update(saw_all_root=False,saw_hit_fall=False,saw_cancel_fall=False,saw_slide=False,root_max=0,
                 old_seq=sa.combat.action.sequence,received=sb.combat.hits_received,dealt=sa.combat.hits_dealt,health=sb.combat.health)
    phase('settle',now)

def finish(error=None):
    u.unregister_slate_post_tick_callback(u.nm_p2_handle);del u.nm_p2_handle
    inject();inject(1)
    for p,sub in zip((a,b),subs):
        sub.add_mapping_context(u.find_object(p,'IMC_NetMovement'),0)
    report={'passed':error is None,'error':error,'topology':'Dedicated+2 clients' if len(worlds)==3 else 'Listen+client',
            'checks':state['checks'],'samples':state['samples'],'inputs':'Enhanced Input IA_Attack / IA_Cancel；仅场景放置直接设置变换'}
    name=f"p2-{'dedicated' if len(worlds)==3 else 'listen'}.json"
    (Path(u.Paths.project_saved_dir())/'NetMovement'/name).write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')

def tick(dt):
    try:
        now=u.GameplayStatics.get_time_seconds(sw)
        if now<=state['last']:return
        state['last']=now
        if state['index']<0: next_case(now);return
        case=cases[state['index']]; ph=state['phase']; elapsed=now-state['at']
        if ph=='settle':
            if elapsed>1.5:
                state['start']=sa.get_actor_location()
                phase('sprint' if case=='slide_attack' else 'attack',now)
            return
        if not state['samples'] or now-state['samples'][-1]['time']>.1:
            state['samples'].append({'time':round(now,3),'case':case,'phase':ph,'copies':[
                [{'role':str(p.get_local_role()),'seq':p.combat.action.sequence,'active':p.combat.is_attacking(),
                  'reason':str(p.combat.action.end_reason),'root':p.is_playing_root_motion(),'mode':str(p.character_movement.movement_mode),
                  'locked':p.character_movement.combat_movement_locked,'pos':[p.get_actor_location().x,p.get_actor_location().y,p.get_actor_location().z],
                  'health':p.combat.health,'received':p.combat.hits_received,'dealt':p.combat.hits_dealt} for p in group] for group in copies]})
        if ph=='sprint':
            inject(move=(0,1,0),sprint=1)
            if elapsed>.9:phase('slide',now)
        elif ph=='slide':
            inject(move=(0,1,0),sprint=1,slide=1)
            state['saw_slide'] |= a.character_movement.is_sliding() and sa.character_movement.is_sliding()
            if elapsed>.35:
                check(state['saw_slide'],'攻击前拥有者与服务端真实处于滑铲')
                state['start']=sa.get_actor_location()
                phase('attack',now)
        elif ph=='attack':
            state['saw_all_root'] |= all(p.is_playing_root_motion() and p.combat.is_attacking() for p in copies[0])
            state['saw_hit_fall'] |= sb.combat.hits_received>state['received'] and sb.character_movement.is_falling()
            state['saw_cancel_fall'] |= not sa.combat.is_attacking() and sa.combat.action.sequence>state['old_seq'] and sa.character_movement.is_falling()
            if sa.combat.is_attacking(): state['root_max']=max(state['root_max'],sa.get_actor_location().x-state['start'].x)
            inject(attack=int(elapsed<.08),cancel=int((case=='cancel' and .5<elapsed<.6) or (case=='ledge_cancel' and 1.35<elapsed<1.45)),
                   move=(1,0,0) if case=='root_motion' and .2<elapsed<1.5 else ((0,1,0) if case=='slide_attack' else (0,0,0)),
                   sprint=int(case=='slide_attack'),jump=int(case=='root_motion' and .4<elapsed<.5))
            if case=='hit_interrupt':
                inject(1,attack=int(.3<elapsed<.38),move=(0,1,0) if elapsed>1.6 else (0,0,0),sprint=int(elapsed>1.6))
            if elapsed>2.7:
                check(state['saw_all_root'],'全部角色副本确认同一攻击并播放 Root Motion：'+case)
                check(all(p.combat.action.sequence==state['old_seq']+1 for p in copies[0]),'攻击序号复制一致：'+case)
                check(all(not p.combat.is_attacking() and not p.is_playing_root_motion() and not p.character_movement.combat_movement_locked for p in copies[0]),'结束后攻击／根运动／输入限制全部解除：'+case)
                if case=='root_motion':
                    check(120<state['root_max']<170,'持续横向／跳跃输入未覆盖约 150cm 根位移')
                    check(abs(sa.get_actor_location().y-state['start'].y)<8,'攻击期间没有输入造成的横移')
                if case=='slide_attack':
                    check(a.character_movement.is_sprinting() and not a.character_movement.is_sliding(),'滑铲攻击结束后恢复当前冲刺意图')
                if case=='cancel':
                    check(all(p.combat.action.end_reason==u.NMAttackEnd.CANCELLED for p in copies[0]),'取消结果复制到所有角色副本')
                    check(state['root_max']<5,'蓄力阶段取消阻止后续突进')
                if case=='hit_interrupt':
                    check(sa.combat.hits_dealt==state['dealt']+1 and sb.combat.hits_received==state['received']+1,'服务端手部 Sweep 每个攻击序号仅命中一次')
                    check(all(p.combat.health==state['health']-10 for p in copies[1]),'命中伤害由服务端结算并复制')
                    check(all(not p.combat.is_attacking() and p.combat.action.end_reason==u.NMAttackEnd.INTERRUPTED for p in copies[1]),'受击中断目标 Montage 并同步原因')
                    check(state['saw_hit_fall'],'受击产生实际 Falling')
                    check(b.character_movement.is_sprinting(),'受击落地后恢复当前冲刺输入')
                if case=='ledge_cancel':check(state['saw_cancel_fall'],'平台边缘取消攻击保留 Falling')
                phase('rest',now)
        elif ph=='rest':
            if elapsed>1:
                check(all((p.get_actor_location()-authority.get_actor_location()).length()<8 for group,authority in zip(copies,(sa,sb)) for p in group),'攻击后双方角色的拥有者／服务端／远端位置收敛：'+case)
                next_case(now)
    except Exception:finish(traceback.format_exc())

assert not hasattr(u,'nm_p2_handle')
u.nm_p2_handle=u.register_slate_post_tick_callback(tick)
