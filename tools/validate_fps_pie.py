"""Real PIE, Enhanced Input injection, state/skeleton samples; never edits ammo/targets.

Run after MCP StartPIE on L_FPS_CombatLab. Writes Saved/FPS/pie.json.
The input path is Enhanced Input, not a claim of physical keyboard/mouse testing.
"""
import json, traceback
from pathlib import Path
import unreal as u

w = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
assert w and 'L_FPS_CombatLab' in w.get_name()
p = u.GameplayStatics.get_player_pawn(w,0)
assert isinstance(p,u.FPSCharacter)
mapping = u.find_object(p,'IMC_FPS')
actions = {n:u.find_object(mapping,'IA_'+n.title()) for n in ['move','look','jump','fire','aim','reload']}
assert all(actions.values())
subsystems = [s for s in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem) if s.query_keys_mapped_to_action(actions['move'])]
assert len(subsystems) == 1
subsystem = subsystems[0]
rifle = p.rifle
targets = u.GameplayStatics.get_all_actors_of_class(w,u.FPSPracticeTarget)
assert rifle.get_ammo()==30 and all(t.get_hit_count()==0 for t in targets), '请使用全新 PIE。'
state = {'phase':0,'at':u.GameplayStatics.get_time_seconds(w),'last':-1,'samples':[],'checks':[]}
initial_location = p.get_actor_location()

def inject(**values):
    for name,action in actions.items():
        v=values.get(name,0)
        vector=u.Vector(*v) if isinstance(v,tuple) else u.Vector(v,0,0)
        subsystem.inject_input_vector_for_action(action,vector,[],[])

def check(condition,text):
    state['checks'].append({'通过':bool(condition),'检查':text})
    assert condition,text

def phase(number,now):
    state.update(phase=number,at=now)
    inject()

def finish(error=None):
    u.unregister_slate_post_tick_callback(u.fps_validation_handle)
    del u.fps_validation_handle
    inject()
    report={'passed':error is None,'map':w.get_name(),'input':'Enhanced Input Action 注入',
            'checks':state['checks'],'samples':state['samples'],'error':error}
    (Path(u.Paths.project_saved_dir())/'FPS/pie.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')

def tick(dt):
    try:
        now=u.GameplayStatics.get_time_seconds(w)
        if now<=state['last']: return
        state['last']=now
        elapsed=now-state['at']
        n=state['phase']
        if n==0:
            inject(aim=1)
            if elapsed>.6:
                check(p.is_aiming() and p.camera.field_of_view<67,'按住瞄准后视野收窄')
                phase(1,now)
        elif n==1:
            inject(aim=1,fire=1)
            if elapsed>.65:
                check(23<=rifle.get_ammo()<=25,'瞄准连射按射速消耗子弹')
                check(sum(t.get_hit_count() for t in targets)>0,'实际射线命中靶子')
                state['after_fire']=rifle.get_ammo()
                phase(2,now)
        elif n==2:
            inject()
            # Input injection is consumed on the next engine tick. Sample after
            # that boundary, rather than comparing before release was processed.
            if elapsed>.1 and 'after_release' not in state:
                state['after_release']=rifle.get_ammo()
            if elapsed>.3:
                check(rifle.get_ammo()==state['after_release'],'松开左键停止开火')
                check(not p.is_aiming() and p.camera.field_of_view>88,'松开右键恢复视野')
                phase(3,now)
        elif n==3:
            inject(reload=1)
            if elapsed>.12:
                check(rifle.is_reloading(),'R 输入开始换弹')
                state['reload_ammo']=rifle.get_ammo()
                phase(4,now)
        elif n==4:
            inject(fire=1,reload=1 if elapsed<.2 else 0)
            state['samples'].append({'time':round(elapsed,3),'reload':rifle.is_reloading(),
                'ammo':rifle.get_ammo(),'left_hand':str(p.arms.get_socket_location('hand_l'))})
            if elapsed<1.9:
                check_no_fire=rifle.get_ammo()==state['reload_ammo']
                assert check_no_fire,'换弹中发生开火或提前装填'
            if elapsed>2.3:
                check(not rifle.is_reloading() and rifle.get_ammo()==30,'换弹按时完成且补满弹匣')
                check(rifle.get_reserve_ammo()==120-(30-state['reload_ammo']),'储备弹药按缺额扣除')
                phase(5,now)
        elif n==5:
            inject(move=(0,1,0))
            if elapsed>.6:
                check(p.get_actor_location().x>initial_location.x+120,'前进输入产生实际位移')
                state['ground_z']=p.get_actor_location().z
                phase(6,now)
        elif n==6:
            inject(jump=1 if elapsed<.15 else 0)
            state['max_z']=max(state.get('max_z',0),p.get_actor_location().z)
            if elapsed>1.2:
                check(state['max_z']>state['ground_z']+45,'跳跃实际离地')
                check(abs(p.get_actor_location().z-state['ground_z'])<5,'跳跃后落回地面')
                phase(7,now)
        elif n==7:
            inject(look=(.4,0,0))
            if elapsed>.4:
                check(abs(p.get_control_rotation().yaw)>0.1,'转向输入改变视角')
                finish()
    except Exception:
        finish(traceback.format_exc())

assert not hasattr(u,'fps_validation_handle')
u.fps_validation_handle=u.register_slate_post_tick_callback(tick)
