"""在 L_MV_3CLab 的真实 PIE 中通过 Enhanced Input Action 验证近战。

UE 控制台：py "E:/UE_DEMO/SlayTheSpireDemo/tools/validate_metroidvania_3c_pie.py"
运行期间请勿操作角色。报告：Saved/Metroidvania3CPIE.json。
仅起测定位使用瞬移；攻击、跳跃和复位均走当前 Controller 的 Action。
不证明物理键鼠、音画质感或人工手感；实际帧率只报告，不冒充三档帧率门禁。
"""

import json
import traceback
import unreal as u


world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
assert world and "L_MV_3CLab" in world.get_name(), "请先在 L_MV_3CLab 进入 PIE。"
pawn = u.GameplayStatics.get_player_pawn(world, 0)
player = u.GameplayStatics.get_player_controller(world, 0)
assert isinstance(pawn, u.MVCharacter) and isinstance(player, u.MVPlayerController), "当前不是平台原生角色／Controller。"
assert not getattr(u, "mv_3c_validation_handle", None), "已有 3C 验证回调在运行。"
assert not getattr(u, "mv_validation_handle", None), "移动验证尚未结束，不能同时注入输入。"

mapping = u.find_object(player, "IMC_MVGameplay")
assert isinstance(mapping, u.InputMappingContext), "缺少当前 Controller 的运行时输入上下文。"
actions = {name: u.find_object(mapping, "IA_MV" + name.title())
           for name in ("move", "jump", "attack", "reset")}
assert all(isinstance(action, u.InputAction) for action in actions.values()), "缺少移动／跳跃／攻击／复位 Action。"
subsystems = [candidate for candidate in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem)
              if candidate.query_keys_mapped_to_action(actions["move"])]
assert len(subsystems) == 1, "未找到唯一映射当前 Controller Action 的 Enhanced Input 子系统。"
subsystem = subsystems[0]
movement = pawn.character_movement
melee = pawn.get_melee()
assert isinstance(melee, u.MVMeleeComponent), "角色缺少原生近战组件。"
assert abs(melee.get_editor_property("WindupTime") - 0.08) < 0.001, "此版本应使用 0.08 s 前摇。"

targets = {}
health = {}
for actor in u.GameplayStatics.get_all_actors_of_class(world, u.MVTrainingTarget):
    component = actor.get_component_by_class(u.MVHealthComponent)
    assert component, "训练靶缺少生命组件。"
    spawn_id = component.get_editor_property("SpawnId")
    assert spawn_id > 0 and spawn_id not in targets, "训练靶的 SpawnId 缺失或重复。"
    targets[spawn_id], health[spawn_id] = actor, component
assert set(targets) == {101, 102}, "此验证需要恰好两个 SpawnId 为 101／102 的训练靶。"
assert all(component.get_health() == 3 and component.get_editor_property("MaxHealth") == 3
           for component in health.values()), "请在新 PIE 中运行，两个靶应为 3／3 HP。"
reset_delay = targets[101].get_editor_property("ResetDelay")
assert abs(reset_delay - 1.2) < 0.001, "此版本训练靶应使用 1.2 s 自动恢复。"

performance_settings = u.get_default_object(u.load_class(None, "/Script/UnrealEd.EditorPerformanceSettings"))
original_background_throttle = performance_settings.get_editor_property("bThrottleCPUWhenNotForeground")
cases = (("held_attack", 101), ("air_attack", 102), ("windup_reset", 101), ("death_timer", 101))
evidence = []
intervals = []
state = {"index": -1, "last_time": None, "home": None, "error": None}


def vec(value):
    return [round(value.x, 4), round(value.y, 4), round(value.z, 4)]


def now():
    return u.GameplayStatics.get_time_seconds(world)


def inject(**values):
    for name, action in actions.items():
        subsystem.inject_input_vector_for_action(action, u.Vector(values.get(name, 0), 0, 0), [], [])


def check(condition, message):
    state["record"]["checks"].append({"condition": message, "passed": bool(condition)})
    assert condition, message


def begin_cleanup(error=None):
    state.update(phase="cleanup", phase_at=now(), error=error)
    inject(reset=1)


def finish(error=None):
    handle = getattr(u, "mv_3c_validation_handle", None)
    if handle:
        u.unregister_slate_post_tick_callback(handle)
        u.mv_3c_validation_handle = None
    restored = False
    try:
        inject()
        # CDO only: do not SaveConfig or save any editor package.
        performance_settings.set_editor_property("bThrottleCPUWhenNotForeground", original_background_throttle)
        restored = performance_settings.get_editor_property("bThrottleCPUWhenNotForeground") == original_background_throttle
    except Exception:
        error = (error or "") + "\n恢复后台节流失败：" + traceback.format_exc()
    ordered = sorted(intervals)
    median_fps = 1.0 / ordered[len(ordered) // 2] if ordered else None
    report = {
        "passed": error is None and restored and len(evidence) == len(cases)
                  and all(entry["passed"] for entry in evidence) and state.get("returned_home", False),
        "map": world.get_name(),
        "evidence_level": "真实 PIE／当前 Controller 的 Enhanced Input Action 注入／实际近战与训练靶恢复计时",
        "limitations": "不证明物理键鼠、音画表现或人工手感；实测中位帧率仅报告，不证明 30／60／120 三档门禁。",
        "measured_median_fps": median_fps,
        "background_throttle_temporarily_disabled": True,
        "background_throttle_restored": restored,
        "reset_action_returned_home": state.get("returned_home", False),
        "final_position": vec(pawn.get_actor_location()),
        "training_targets": [{"spawn_id": spawn_id, "actor": targets[spawn_id].get_path_name(),
                              "final_health": health[spawn_id].get_health()} for spawn_id in sorted(targets)],
        "scenarios": evidence,
        "error": error,
    }
    path = u.Paths.project_saved_dir() + "Metroidvania3CPIE.json"
    with open(path, "w", encoding="utf-8") as output:
        json.dump(report, output, ensure_ascii=False, indent=2)
    u.log("MV_3C_PIE_VALIDATION " + json.dumps({"passed": report["passed"], "report": path,
                                              "completed": sum(entry["passed"] for entry in evidence),
                                              "measured_median_fps": median_fps, "error": error}, ensure_ascii=False))


def begin_case():
    state["index"] += 1
    if state["index"] == len(cases):
        begin_cleanup()
        return
    name, spawn_id = cases[state["index"]]
    state.update(name=name, spawn_id=spawn_id, phase="prepare_reset", phase_at=now(),
                 saw_attack=False, air_hit=False, max_jumps=0, attack_pulses=0)
    state["record"] = {"scenario": name, "spawn_id": spawn_id, "passed": False,
                       "checks": [], "samples": [], "health_before": {str(key): value.get_health() for key, value in health.items()}}
    evidence.append(state["record"])
    inject(reset=1)


def complete_case(message):
    other = 102 if state["spawn_id"] == 101 else 101
    check(health[other].get_health() == state["record"]["health_before"][str(other)], "未误伤另一个训练靶")
    check(True, message)
    state["record"]["passed"] = True
    inject()
    begin_case()


def step(_slate_dt):
    try:
        assert u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world() == world, "验证过程中 PIE 已结束或切换。"
        time = now()
        if state["last_time"] is not None and time <= state["last_time"]:
            return  # Do not inject more than once per advancing game frame.
        delta = time - state["last_time"] if state["last_time"] is not None else 0.0
        if delta > 0:
            intervals.append(delta)
        state["last_time"] = time
        elapsed = time - state["phase_at"]
        position = pawn.get_actor_location()
        attacking = melee.is_attacking()
        grounded = movement.is_moving_on_ground()
        jumps = pawn.get_editor_property("jump_current_count")

        if state["phase"] == "cleanup":
            inject(reset=int(elapsed < 0.10))
            if elapsed >= 0.35:
                state["returned_home"] = state["home"] is not None and abs(position.x - state["home"][0]) < 2 and grounded and not attacking
                finish(state["error"] or (None if state["returned_home"] else "结束时 Reset Action 未回到安全出生点。"))
            return

        hp = health[state["spawn_id"]].get_health()
        state["record"]["samples"].append({
            "time": time, "phase": state["phase"], "elapsed": elapsed,
            "actor": pawn.get_path_name(), "position": vec(position), "velocity": vec(pawn.get_velocity()),
            "health": {str(key): value.get_health() for key, value in health.items()},
            "attacking": attacking, "attack_phase": str(melee.get_phase()),
            "hit_spawn_ids": list(melee.get_editor_property("LastHitSpawnIds")),
            "grounded": grounded, "jump_count": jumps,
        })
        assert abs(position.y) < 0.1, "角色离开 X/Z 平面。"
        assert elapsed < 6.0, "场景阶段超时：" + state["name"] + "/" + state["phase"]

        if state["phase"] == "prepare_reset":
            inject(reset=int(elapsed < 0.10))
            if elapsed < 0.35:
                return
            if state["home"] is None:
                state["home"] = vec(position)
            target_position = targets[state["spawn_id"]].get_actor_location()
            movement.stop_movement_immediately()
            pawn.set_actor_location(u.Vector(target_position.x - 120, 0, target_position.z + 0.15), False, True)
            state.update(phase="orient", phase_at=time)
            inject(move=1)
            return

        if state["phase"] == "orient":
            inject(move=int(elapsed < 0.04))
            if elapsed < 0.30:
                return
            check(grounded and not attacking, "起测前角色已落稳且没有旧攻击")
            check(pawn.get_facing_sign() > 0, "通过 Move Action 建立朝向 +X")
            check(50 < targets[state["spawn_id"]].get_actor_location().x - position.x < 150, "起测点在靶前正常近战距离内")
            expected = 3 if state["name"] in ("held_attack", "air_attack") else 2
            check(hp == expected, "训练靶初始生命符合前序实际攻击结果")
            state.update(phase="run", phase_at=time, pulse_at=time, attack_pulses=1)
            inject(attack=1, jump=int(state["name"] == "air_attack"))
            return

        if state["phase"] == "reset_observe":
            inject(reset=int(elapsed < 0.10))
            if elapsed >= 0.45:
                check(hp == 2 and not attacking, "前摇复位取消攻击，不留下伤害或缓冲补刀")
                check(abs(position.x - state["home"][0]) < 2 and grounded and jumps == 0, "Reset Action 返回出生点并清除跳跃状态")
                complete_case("前摇复位无幽灵命中通过")
            return

        if state["phase"] == "timer_observe":
            inject()
            if hp == 3:
                check(elapsed >= reset_delay - max(0.08, delta * 2), "训练靶没有提前跳过自动恢复等待")
                state["record"]["observed_reset_wait_seconds"] = elapsed
                complete_case("HP 归零后由真实训练靶计时器恢复至 3 HP")
            else:
                check(hp == 0, "自动恢复前生命保持为零")
                assert elapsed < reset_delay + 1.0, "训练靶的 1.2 s 自动恢复没有发生。"
            return

        state["saw_attack"] |= attacking
        state["max_jumps"] = max(state["max_jumps"], jumps)
        if state["name"] == "held_attack":
            inject(attack=int(elapsed < 0.85))
            if elapsed >= 1.10:
                check(state["saw_attack"], "Attack Action 实际进入原生攻击状态")
                check(hp == 2 and not attacking, "按住攻击只触发一刀，3 HP 降为 2 HP 后正常结束")
                check(list(melee.get_editor_property("LastHitSpawnIds")) == [101], "已提交命中记录指向靶 101")
                complete_case("按住输入不自动连发通过")
        elif state["name"] == "air_attack":
            inject(jump=int(elapsed < 0.05), attack=int(elapsed < 0.05))
            if attacking and not grounded:
                check(jumps == 1, "空中攻击未重置或赠送跳跃次数")
            if hp == 2 and not state["air_hit"]:
                check(not grounded and jumps == 1, "靶 102 的伤害实际在单跳空中提交")
                state["air_hit"] = True
            if elapsed >= 0.75:
                check(state["air_hit"] and state["max_jumps"] == 1 and hp == 2 and not attacking, "跳攻只伤一次，未改变跳跃预算并正常结束")
                complete_case("真实跳跃加近战输入通过")
        elif state["name"] == "windup_reset":
            if attacking:
                check(hp == 2 and "WINDUP" in str(melee.get_phase()).upper(), "在未伤害目标的真实前摇阶段发起复位")
                state.update(phase="reset_observe", phase_at=time)
                inject(reset=1)
            else:
                inject(attack=1)
                assert elapsed < 0.20, "Attack Action 未进入可复位的前摇阶段。"
        else:
            if hp == 0:
                check(state["attack_pulses"] == 2, "以两次实际攻击将剩余 2 HP 扣至零")
                state.update(phase="timer_observe", phase_at=time)
                inject()
            elif not attacking and time - state["pulse_at"] > 0.42:
                check(state["attack_pulses"] < 2, "每次攻击应恰好扣除 1 HP")
                state.update(pulse_at=time, attack_pulses=state["attack_pulses"] + 1)
                inject(attack=1)
            else:
                inject(attack=int(time - state["pulse_at"] < 0.06))
    except Exception:
        error = traceback.format_exc()
        if state.get("phase") == "cleanup":
            finish((state.get("error") or "") + "\n" + error)
        else:
            begin_cleanup(error)


try:
    performance_settings.set_editor_property("bThrottleCPUWhenNotForeground", False)
    begin_case()
    u.mv_3c_validation_handle = u.register_slate_post_tick_callback(step)
    u.log("MV_3C_PIE_VALIDATION_STARTED：4 个真实输入场景，结束后复位角色并恢复后台节流。")
except Exception:
    finish(traceback.format_exc())
