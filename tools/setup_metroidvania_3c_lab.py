"""通过 UE Python 组装独立 3C 实验室；不修改 P1 原地图或保存无关资产。

先编译并载入 MVTrainingTarget／MVHealthComponent，再在非 PIE 状态执行：
py "E:/UE_DEMO/SlayTheSpireDemo/tools/setup_metroidvania_3c_lab.py"
音频源由 generate_metroidvania_3c_audio.py 原创生成；没有第三方素材依赖。
执行前必须确认当前实例是此项目唯一的 Editor，且地图与专属输出没有未保存修改。
"""

import json
import os
from pathlib import Path
import shlex
import subprocess
import unreal as u


def normalized_project_file(path):
    return os.path.normcase(os.path.realpath(path))


def require_unique_project_editor(project_file, current_pid):
    """Read-only process check. Refuse authoring when ownership is ambiguous."""
    project_file = normalized_project_file(project_file)
    if os.name != "nt":
        raise RuntimeError("此作者脚本要求 Windows 进程预检，拒绝写入；当前 PID=" + str(current_pid))
    command = """[Console]::OutputEncoding = [System.Text.UTF8Encoding]::new($false)
$ErrorActionPreference = 'Stop'
$mvEditorProcesses = @(Get-CimInstance Win32_Process -Filter "Name='UnrealEditor.exe' OR Name='UnrealEditor-Cmd.exe'" | Select-Object ProcessId,Name,CommandLine)
ConvertTo-Json -InputObject $mvEditorProcesses -Compress
"""
    try:
        powershell = Path(os.environ["SystemRoot"]) / "System32/WindowsPowerShell/v1.0/powershell.exe"
        result = subprocess.run([str(powershell), "-NoProfile", "-NonInteractive", "-Command", command],
                                shell=False, capture_output=True, encoding="utf-8-sig", errors="strict",
                                creationflags=subprocess.CREATE_NO_WINDOW, timeout=15, check=True)
        processes = json.loads(result.stdout)
        assert isinstance(processes, list)
        matches = []
        unknown = []
        for process in processes:
            pid = int(process["ProcessId"])
            command_line = process.get("CommandLine")
            if not command_line:
                unknown.append(pid)
                continue
            project_args = []
            for argument in shlex.split(command_line, posix=False):
                argument = argument.strip('"')
                if argument.lower().startswith("-project="):
                    argument = argument.partition("=")[2].strip('"')
                if argument.lower().endswith(".uproject"):
                    project_args.append(argument)
            if not project_args or any(not os.path.isabs(path) for path in project_args):
                unknown.append(pid)
            elif project_file in [normalized_project_file(path) for path in project_args]:
                matches.append(pid)
    except Exception as error:
        raise RuntimeError("无法完成编辑器进程查询／解析，拒绝写入；当前 PID=" + str(current_pid) + "；" + str(error)) from error
    if unknown or matches != [current_pid]:
        raise RuntimeError("项目编辑器必须仅为当前实例，拒绝写入；当前 PID=" + str(current_pid)
                           + "；同项目 PID=" + str(sorted(matches)) + "；无法识别项目的 PID=" + str(sorted(unknown)))
    return matches


ROOT = "/Game/SlayTheSpireDemo/Metroidvania"
SOURCE_MAP = ROOT + "/Maps/L_MV_MovementLab"
MAP = ROOT + "/Maps/L_MV_3CLab"
MATERIAL = ROOT + "/Materials/M_MV3CSurface"
MANAGED_TAG = "MV3CLabGenerated"
CLIPS = ("Swing", "Hit", "Jump", "Land")
PROJECT_FILE = Path(__file__).resolve().parents[1] / "SlayTheSpireDemo.uproject"
CURRENT_PID = os.getpid()

# Run before obtaining an authoring subsystem or changing any Unreal object.
assert normalized_project_file(Path(u.Paths.project_dir()) / PROJECT_FILE.name) == normalized_project_file(PROJECT_FILE), "作者脚本与当前项目路径不一致，拒绝写入。"
require_unique_project_editor(PROJECT_FILE, CURRENT_PID)

editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
asset_tools = u.AssetToolsHelpers.get_asset_tools()
material_editor = u.MaterialEditingLibrary

assert editor.get_game_world() is None, "请先停止 PIE，再组装 3C 实验室。"
dirty_maps = [package.get_name() for package in u.EditorLoadingAndSavingUtils.get_dirty_map_packages()]
assert not dirty_maps, "请先处理未保存地图，脚本不会保存或丢弃它们：" + str(dirty_maps)
owned_packages = {MAP, MATERIAL} | {ROOT + "/Audio/S_MV3C_" + name for name in CLIPS}
dirty_owned = sorted(package.get_name() for package in u.EditorLoadingAndSavingUtils.get_dirty_content_packages()
                     if package.get_name() in owned_packages)
assert not dirty_owned, "专属目标已有未保存修改，拒绝覆盖或保存它们：" + str(dirty_owned)
game_mode = u.load_class(None, "/Script/SlayTheSpireDemo.MVGameMode")
target_class = u.load_class(None, "/Script/SlayTheSpireDemo.MVTrainingTarget")
health_class = u.load_class(None, "/Script/SlayTheSpireDemo.MVHealthComponent")
assert game_mode and target_class and health_class, "请先编译并载入 3C 原生类。"
source_dir = Path(u.Paths.project_content_dir()) / "SlayTheSpireDemo/Metroidvania/Audio/Source"
source_files = {name: source_dir / ("S_MV3C_" + name + ".wav") for name in CLIPS}
assert all(path.is_file() for path in source_files.values()), "请先运行原创音效生成器。"
assert u.EditorAssetLibrary.does_asset_exist(SOURCE_MAP), "缺少已完成的 P1 移动实验室。"

# A single small material supports per-part dynamic Tint and Emissive parameters.
# Complete resource saves before removing any existing generated map actor.
surface = u.load_asset(MATERIAL)
if surface is None:
    surface = asset_tools.create_asset("M_MV3CSurface", ROOT + "/Materials", u.Material, u.MaterialFactoryNew())
assert isinstance(surface, u.Material), "专属材质路径被其他类型资产占用。"
material_editor.delete_all_material_expressions(surface)
tint = material_editor.create_material_expression(surface, u.MaterialExpressionVectorParameter)
tint.set_editor_property("parameter_name", "Tint")
tint.set_editor_property("default_value", u.LinearColor(0.12, 0.42, 0.72, 1.0))
emissive = material_editor.create_material_expression(surface, u.MaterialExpressionScalarParameter)
emissive.set_editor_property("parameter_name", "Emissive")
emissive.set_editor_property("default_value", 0.0)
glow = material_editor.create_material_expression(surface, u.MaterialExpressionMultiply)
assert material_editor.connect_material_expressions(tint, "", glow, "A")
assert material_editor.connect_material_expressions(emissive, "", glow, "B")
assert material_editor.connect_material_property(tint, "", u.MaterialProperty.MP_BASE_COLOR)
assert material_editor.connect_material_property(glow, "", u.MaterialProperty.MP_EMISSIVE_COLOR)
for property_name, value in ((u.MaterialProperty.MP_ROUGHNESS, 0.65), (u.MaterialProperty.MP_METALLIC, 0.1)):
    constant = material_editor.create_material_expression(surface, u.MaterialExpressionConstant)
    constant.set_editor_property("r", value)
    assert material_editor.connect_material_property(constant, "", property_name)
material_editor.recompile_material(surface)
require_unique_project_editor(PROJECT_FILE, CURRENT_PID)
assert u.EditorAssetLibrary.save_loaded_asset(surface), "无法保存 3C 专属材质。"

u.EditorAssetLibrary.make_directory(ROOT + "/Audio")
tasks = []
for name in CLIPS:
    task = u.AssetImportTask()
    task.set_editor_property("filename", str(source_files[name].resolve()))
    task.set_editor_property("destination_path", ROOT + "/Audio")
    task.set_editor_property("destination_name", "S_MV3C_" + name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    tasks.append(task)
require_unique_project_editor(PROJECT_FILE, CURRENT_PID)
asset_tools.import_asset_tasks(tasks)
audio_assets = []
for name in CLIPS:
    path = ROOT + "/Audio/S_MV3C_" + name
    sound = u.load_asset(path)
    assert isinstance(sound, u.SoundWave), "未成功导入指定 SoundWave：" + path
    require_unique_project_editor(PROJECT_FILE, CURRENT_PID)
    assert u.EditorAssetLibrary.save_loaded_asset(sound), "无法保存指定音频：" + path
    audio_assets.append(path)

require_unique_project_editor(PROJECT_FILE, CURRENT_PID)
if not u.EditorAssetLibrary.does_asset_exist(MAP):
    # Worlds need the level-template lifecycle; generic asset duplication leaves
    # a standalone World alive and can fail the editor's map-load GC checks.
    assert level.new_level_from_template(MAP, SOURCE_MAP), "无法从 P1 模板创建独立 3C 地图。"
else:
    assert level.load_level(MAP), "无法加载 3C 实验室。"
world = editor.get_editor_world()
assert world, "编辑器世界不可用。"
assert world.get_name() == "L_MV_3CLab", "只允许在独立 3C 地图中修改场景。"
world.get_world_settings().set_editor_property("default_game_mode", game_mode)
inherited_sign_texts = {"MVLab_Sign_Title": "3C MOVEMENT + MELEE LAB",
                        "MVLab_Sign_ControlsAttack": "MELEE LEFT MOUSE"}
updated_inherited_signs = []
require_unique_project_editor(PROJECT_FILE, CURRENT_PID)
for previous in actors.get_all_level_actors():
    if MANAGED_TAG in [str(tag) for tag in previous.tags]:
        assert actors.destroy_actor(previous), "无法替换脚本拥有的旧训练 Actor。"
    elif previous.get_actor_label() in inherited_sign_texts:
        label = previous.get_actor_label()
        component = previous.get_component_by_class(u.TextRenderComponent)
        assert component, "继承路标缺少 TextRenderComponent：" + label
        component.set_text(inherited_sign_texts[label])
        updated_inherited_signs.append(label)
assert sorted(updated_inherited_signs) == sorted(inherited_sign_texts), "新地图缺少指定继承路标或存在重名。"

generated = []


def actor(name, actor_class, location, rotation=None):
    result = actors.spawn_actor_from_class(actor_class, u.Vector(*location), rotation or u.Rotator())
    assert result, "无法创建 " + name
    result.set_actor_label("MV3CLab_" + name)
    result.set_folder_path("Metroidvania/3CLab")
    result.set_editor_property("tags", [u.Name(MANAGED_TAG)])
    generated.append(result)
    return result


targets = []
for index, x in enumerate((360, 650)):
    target = actor("TrainingTarget_" + str(index + 1), target_class, (x, 0, 90))
    health = target.get_component_by_class(health_class)
    assert health, "训练靶缺少 MVHealthComponent。"
    health.set_editor_property("SpawnId", 101 + index)
    health.set_editor_property("MaxHealth", 3)
    assert health.get_editor_property("SpawnId") == 101 + index
    assert health.get_editor_property("MaxHealth") == 3
    targets.append({"actor": target.get_actor_label(), "location": [x, 0, 90],
                    "spawn_id": 101 + index, "max_health": 3})


def sign(name, text, x, z, size):
    result = actor("Sign_" + name, u.TextRenderActor, (x, -240, z), u.Rotator(yaw=90))
    component = result.get_component_by_class(u.TextRenderComponent)
    component.set_text(text)
    component.set_world_size(size)
    component.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
    component.set_text_render_color(u.Color(255, 220, 145, 255))
    component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)


# ASCII labels remain readable with the engine's built-in TextRender font.
sign("Title", "3C SWORD TRAINING", 500, 570, 36)
sign("Attack", "LEFT MOUSE: SLASH THE TWO TARGETS", 600, 520, 24)
sign("Air", "SPACE: JUMP / ATTACK IN THE AIR", 650, 480, 22)
sign("Dash", "SHIFT: DASH / ATTACK AND DASH ARE EXCLUSIVE", 780, 440, 20)

require_unique_project_editor(PROJECT_FILE, CURRENT_PID)
assert level.save_current_level(), "无法保存独立 3C 实验室。"
manifest = {"map": MAP, "source_map": SOURCE_MAP, "source_map_modified": False,
            "game_mode": "/Script/SlayTheSpireDemo.MVGameMode", "material": MATERIAL,
            "audio_assets": audio_assets, "audio_source": "项目原创程序合成，固定 seed，无第三方录音或音乐。",
            "updated_inherited_signs": inherited_sign_texts,
            "generated_actor_count": len(generated), "training_targets": targets}
with open(u.Paths.project_saved_dir() + "Metroidvania3CLabSetup.json", "w", encoding="utf-8") as output:
    json.dump(manifest, output, ensure_ascii=False, indent=2)
print("MV_3C_LAB_SAVED " + json.dumps(manifest, ensure_ascii=False))
