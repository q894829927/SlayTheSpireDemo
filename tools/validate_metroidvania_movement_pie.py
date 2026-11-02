"""在移动实验室 PIE 中执行；真实时间推进，不保存地图或资产。

UE 控制台：py "E:/UE_DEMO/SlayTheSpireDemo/tools/validate_metroidvania_movement_pie.py"
运行时请保持 PIE 推进且不要操作角色。报告写入 Saved/MetroidvaniaP1PIE.json。
可追加参数 120，仅补跑该档并写入 MetroidvaniaP1PIE_120.json，保留原报告。
120 档临时使用 50% 渲染比例减轻 GPU 负担，结束后恢复原值；仍按实际帧率验收。
通过 Enhanced Input Action 注入验证动态规则；不证明物理按键路由或人工手感。
"""

import json
import sys
import traceback
import unreal as u


assert sys.argv[1:] in ([], ["120"]), "仅支持无参数或单个参数 120。"
fps_tiers = (120,) if sys.argv[1:] else (30, 60, 120)
report_filename = "MetroidvaniaP1PIE_120.json" if fps_tiers == (120,) else "MetroidvaniaP1PIE.json"
world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world()
assert world, "请先在移动实验室进入 PIE。"
assert "L_MV_MovementLab" in world.get_name(), "此脚本只允许用于移动实验室。"
pawn = u.GameplayStatics.get_player_pawn(world, 0)
player = u.GameplayStatics.get_player_controller(world, 0)
assert isinstance(pawn, u.MVCharacter) and isinstance(player, u.MVPlayerController), "地图尚未使用 MVGameMode。"
assert not getattr(u, "mv_validation_handle", None), "已有验证回调在运行，请等待完成或重启 PIE。"

# The Controller's Transient-only properties cannot be read by UE Python.
# Resolve its explicitly named runtime children instead of changing runtime APIs.
mapping = u.find_object(player, "IMC_MVGameplay")
assert isinstance(mapping, u.InputMappingContext), "Controller 的运行时输入上下文尚未准备好。"
actions = {
    name: u.find_object(mapping, "IA_MV" + "".join(part.title() for part in name.split("_")))
    for name in ("move", "jump", "dash", "reset", "toggle_dash", "toggle_double_jump")
}
assert all(isinstance(action, u.InputAction) for action in actions.values()), "Controller 的运行时 InputAction 尚未准备好。"
# SubsystemBlueprintLibrary's getters are BlueprintInternalUseOnly and are not
# exported to Python. Match the unique subsystem mapping this Controller's exact
# Action instance; object iteration order cannot select another PIE player.
subsystems = [candidate for candidate in u.ObjectIterator(u.EnhancedInputLocalPlayerSubsystem)
              if candidate.query_keys_mapped_to_action(actions["move"])]
assert len(subsystems) == 1, "未找到唯一映射当前 Controller Action 的 Enhanced Input 子系统。"
subsystem = subsystems[0]
movement = pawn.character_movement
capsule = pawn.get_component_by_class(u.CapsuleComponent)
assert capsule, "角色缺少 CapsuleComponent。"
camera = u.GameplayStatics.get_player_camera_manager(world, 0)
assert camera, "缺少当前玩家的相机管理器。"
original_fps = u.SystemLibrary.get_console_variable_float_value("t.MaxFPS")
original_screen_percentage = u.SystemLibrary.get_console_variable_float_value("r.ScreenPercentage")
original_pie_screen_override = u.SystemLibrary.get_console_variable_int_value("r.Editor.Viewport.OverridePIEScreenPercentage")
original_abilities = (pawn.is_lab_dash_enabled(), pawn.is_lab_double_jump_enabled())
performance_settings = u.get_default_object(u.load_class(None, "/Script/UnrealEd.EditorPerformanceSettings"))
original_background_throttle = performance_settings.get_editor_property("bThrottleCPUWhenNotForeground")
cases = [(fps, name) for fps in fps_tiers for name in (
    "gap_single_negative", "gap_dash_positive", "ledge_single_negative",
    "ledge_double_positive", "wall_and_reset", "fall_recovery",
)]
evidence = []
state = {"index": -1, "last_time": -1.0, "reset_target": None}


def vec(value):
    return [round(value.x, 4), round(value.y, 4), round(value.z, 4)]


def inject(**values):
    # InjectInputVectorForAction runs the real Action modifiers/triggers/delegates.
    # Send explicit zeroes so Completed/Started transitions are exercised as well.
    for name, action in actions.items():
        subsystem.inject_input_vector_for_action(action, u.Vector(values.get(name, 0), 0, 0), [], [])


def now():
    return u.GameplayStatics.get_time_seconds(world)


def begin_case():
    state["index"] += 1
    if state["index"] == len(cases):
        finish()
        return
    fps, name = cases[state["index"]]
    if fps == 120:
        # EditorPerformanceSettings otherwise overrides the game's r.ScreenPercentage.
        # This only reduces rendering cost; it does not change simulation time.
        u.SystemLibrary.execute_console_command(world, "r.Editor.Viewport.OverridePIEScreenPercentage 0", player)
        u.SystemLibrary.execute_console_command(world, "r.ScreenPercentage 50", player)
    u.SystemLibrary.execute_console_command(world, "t.MaxFPS " + str(fps), player)
    state.update(phase="reset", phase_at=now(), name=name, fps=fps, jumped_at=None,
                 released_at=None, second_jump=False, dash_at=None, reset_at=None,
                 saw_dash=False, saw_fall=False, max_jump_count=0, max_feet=-10000,
                 max_x=-10000, min_z=10000, last_sample=None)
    state["record"] = {"scenario": name, "requested_fps": fps, "passed": False,
                       "render_screen_percentage_override": 50 if fps == 120 else None,
                       "checks": [], "samples": [], "simulation_dt": []}
    evidence.append(state["record"])
    inject(reset=1)


def check(condition, message):
    state["record"]["checks"].append({"passed": bool(condition), "condition": message})
    assert condition, message


def complete_case(message):
    check(True, message)
    state["record"]["passed"] = True
    inject()
    begin_case()


def finish(error=None):
    handle = getattr(u, "mv_validation_handle", None)
    if handle:
        u.unregister_slate_post_tick_callback(handle)
        u.mv_validation_handle = None
    try:
        inject()
        movement.stop_movement_immediately()
        # Restore lab configuration only; no traversal assertion uses these calls.
        pawn.set_lab_dash_enabled(original_abilities[0])
        pawn.set_lab_double_jump_enabled(original_abilities[1])
    except Exception:
        error = (error or "") + "\n清理失败：" + traceback.format_exc()
    try:
        # CDO change only: never call SaveConfig or save an editor package.
        performance_settings.set_editor_property("bThrottleCPUWhenNotForeground", original_background_throttle)
        u.SystemLibrary.execute_console_command(world, "r.ScreenPercentage " + str(original_screen_percentage), player)
        u.SystemLibrary.execute_console_command(world, "r.Editor.Viewport.OverridePIEScreenPercentage " + str(original_pie_screen_override), player)
        u.SystemLibrary.execute_console_command(world, "t.MaxFPS " + str(original_fps), player)
    except Exception:
        error = (error or "") + "\n恢复编辑器性能设置失败：" + traceback.format_exc()
    rates = []
    for fps in fps_tiers:
        intervals = sorted(dt for entry in evidence if entry["requested_fps"] == fps
                           for dt in entry["simulation_dt"] if dt > 0)
        measured = 1.0 / intervals[len(intervals) // 2] if intervals else None
        rates.append({"requested_fps": fps, "measured_median_fps": measured,
                      "target_met": measured is not None and abs(measured / fps - 1) <= 0.15})
    report = {"passed": error is None and len(evidence) == len(cases)
              and all(entry["passed"] for entry in evidence) and all(rate["target_met"] for rate in rates),
              "evidence_level": "真实 PIE／Enhanced Input Action 注入／CharacterMovement 碰撞",
              "limitations": "不证明物理按键、UMG 视觉或人工手感；帧率目标需以实际采样为准。",
              "background_throttle_temporarily_disabled": True,
              "requested_fps_tiers": fps_tiers,
              "rendering_note": "仅 120 档临时使用 r.ScreenPercentage=50、关闭 PIE 编辑器比例覆盖；结束后恢复原值。",
              "map": world.get_name(), "frame_rates": rates, "scenarios": evidence, "error": error}
    path = u.Paths.project_saved_dir() + report_filename
    with open(path, "w", encoding="utf-8") as output:
        json.dump(report, output, ensure_ascii=False, indent=2)
    u.log("MV_P1_PIE_VALIDATION " + json.dumps({"passed": report["passed"], "report": path,
                                               "completed": sum(entry["passed"] for entry in evidence),
                                               "frame_rates": rates, "error": error}, ensure_ascii=False))


def step(_slate_dt):
    try:
        time = now()
        if time <= state["last_time"]:
            return  # Multiple Slate ticks must not inject twice into one game frame.
        state["last_time"] = time
        phase_time = time - state["phase_at"]
        name = state["name"]
        position = pawn.get_actor_location()
        if state["phase"] == "reset":
            if phase_time < 0.12:
                inject(reset=1)
                return
            inject()
            if phase_time < 0.35:
                return
            if state["reset_target"] is None:
                state["reset_target"] = vec(position)
            start_x = 2040 if name.startswith("gap") else 3260 if name.startswith("ledge") else 6040 if name == "wall_and_reset" else 2180
            start_z = 330.15 if name == "wall_and_reset" else 90.15
            movement.stop_movement_immediately()
            pawn.set_actor_location(u.Vector(start_x, 0, start_z), False, True)
            state.update(phase="configure", phase_at=time,
                         toggle_dash=pawn.is_lab_dash_enabled() != (name in ("gap_dash_positive", "wall_and_reset")),
                         toggle_double=pawn.is_lab_double_jump_enabled() != (name == "ledge_double_positive"))
            return
        if state["phase"] == "configure":
            inject(toggle_dash=int(state["toggle_dash"] and phase_time < 0.1),
                   toggle_double_jump=int(state["toggle_double"] and phase_time < 0.1))
            if phase_time < 0.4:
                return
            check(pawn.is_lab_dash_enabled() == (name in ("gap_dash_positive", "wall_and_reset")), "冲刺开关符合当前对照条件")
            check(pawn.is_lab_double_jump_enabled() == (name == "ledge_double_positive"), "二段跳开关符合当前对照条件")
            check(movement.is_moving_on_ground(), "起测点已在真实碰撞地面落稳")
            state.update(phase="run", phase_at=time)
            return

        velocity = pawn.get_velocity()
        feet = position.z - capsule.get_scaled_capsule_half_height()
        grounded = movement.is_moving_on_ground()
        dashing = pawn.is_dashing()
        jumps = pawn.get_editor_property("jump_current_count")
        state["saw_dash"] |= dashing
        state["saw_fall"] |= position.z < -400
        state["max_jump_count"] = max(state["max_jump_count"], jumps)
        state["max_feet"] = max(state["max_feet"], feet)
        state["max_x"] = max(state["max_x"], position.x)
        state["min_z"] = min(state["min_z"], position.z)
        entry = state["record"]
        if state["last_sample"] is not None:
            entry["simulation_dt"].append(time - state["last_sample"])
        state["last_sample"] = time
        rotation = camera.get_camera_rotation()
        entry["samples"].append({"time": time, "elapsed": phase_time, "position": vec(position),
                                 "velocity": vec(velocity), "grounded": grounded, "dashing": dashing,
                                 "jumps": jumps, "cooldown": pawn.get_dash_cooldown_remaining(),
                                 "camera": vec(camera.get_camera_location()),
                                 "camera_rotation": [rotation.pitch, rotation.yaw, rotation.roll],
                                 "camera_fov": camera.get_fov_angle()})
        assert abs(position.y) < 0.1, "角色离开 X/Z 平面"
        assert phase_time < 4.5, "场景超时：" + name + "；位置=" + str(vec(position))

        if name.startswith("gap") or name.startswith("ledge"):
            launch_x = 2220 if name.startswith("gap") else 3440
            if state["jumped_at"] is None and position.x >= launch_x:
                state["jumped_at"] = time
            jump_time = time - state["jumped_at"] if state["jumped_at"] is not None else -1
            jump = jump_time >= 0
            dash = False
            if name == "gap_dash_positive" and jump_time >= 0.33:
                if state["dash_at"] is None:
                    state["dash_at"] = time
                dash = time - state["dash_at"] < 0.08
            if name == "ledge_double_positive" and jump_time >= 0.30 and not state["second_jump"]:
                if state["released_at"] is None:
                    state["released_at"] = time
                jump = time - state["released_at"] >= 0.04
                state["second_jump"] = jump
            inject(move=1, jump=int(jump), dash=int(dash))
            if name == "gap_single_negative" and position.z < -100:
                check(state["max_jump_count"] == 1 and state["max_feet"] > 120, "负对照确实执行完整单跳")
                check(state["max_x"] < 2816 and not state["saw_dash"], "关闭二段跳和冲刺时，普通跳不能跨过 600 cm 断口")
                complete_case("普通跳断口负对照通过")
            elif name == "gap_dash_positive" and grounded and position.x > 2885:
                check(state["saw_dash"], "跨越过程中实际进入冲刺状态")
                complete_case("单跳加冲刺跨过 600 cm 断口并落稳")
            elif name == "ledge_single_negative" and jump_time > 0.8 and grounded:
                check(state["max_jump_count"] == 1 and state["max_feet"] > 120, "高台负对照确实执行完整单跳")
                check(position.x < 3800 and state["max_feet"] < 210, "单跳未登上 240 cm 高台")
                complete_case("高台单跳负对照通过")
            elif name == "ledge_double_positive" and grounded and position.x > 3870 and feet > 235:
                check(state["max_jump_count"] == 2 and not state["saw_dash"], "高台仅使用一次额外空中跳跃，未使用冲刺")
                complete_case("二段跳登上 240 cm 高台并落稳")
        elif name == "wall_and_reset":
            if state["dash_at"] is None and position.x >= 6150:
                state["dash_at"] = time
            dash_time = time - state["dash_at"] if state["dash_at"] is not None else -1
            if state["reset_at"] is None and dash_time > 0.3:
                check(state["saw_dash"] and position.x > 6270 and not dashing, "真实冲刺撞墙后已结束")
                check(position.x + capsule.get_scaled_capsule_radius() <= 6320.5, "胶囊没有穿过终点墙")
                state["reset_at"] = time
            resetting = state["reset_at"] is not None
            inject(move=0 if resetting else 1, dash=int(0 <= dash_time < 0.08),
                   reset=int(resetting and time - state["reset_at"] < 0.1))
            if resetting and time - state["reset_at"] > 0.2:
                check(abs(position.x - state["reset_target"][0]) < 2 and grounded, "通过 Reset Action 返回安全出生点")
                check(jumps == 0 and not dashing and pawn.get_dash_cooldown_remaining() == 0, "复位清除跳跃、冲刺及冷却临时状态")
                complete_case("贴墙冲刺与输入复位通过")
        else:
            inject(move=1)
            if state["saw_fall"] and abs(position.x - state["reset_target"][0]) < 80:
                check(state["min_z"] < -400 and position.z > 0, "真实落坑后由恢复高度规则返回安全起点")
                check(jumps == 0 and not dashing, "落坑恢复清除移动动作状态")
                complete_case("落坑自动恢复通过")
    except Exception:
        finish(traceback.format_exc())


try:
    performance_settings.set_editor_property("bThrottleCPUWhenNotForeground", False)
    begin_case()
    u.mv_validation_handle = u.register_slate_post_tick_callback(step)
    u.log("MV_P1_PIE_VALIDATION_STARTED：" + str(len(cases)) + " 个场景；结束后恢复原帧率、渲染比例和后台节流设置。")
except Exception:
    finish(traceback.format_exc())
