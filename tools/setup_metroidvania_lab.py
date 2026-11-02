"""Author only the Metroidvania P1 movement lab with Unreal Editor Python.

Run after the native MVGameMode has been compiled and loaded. Never saves the
previous map or unrelated dirty assets. Re-running replaces only tagged lab
actors and the materials owned by this script, preserving other map actors.
"""

import json
import unreal as u


ROOT = "/Game/SlayTheSpireDemo/Metroidvania"
MAP = ROOT + "/Maps/L_MV_MovementLab"
MANAGED_TAG = "MVMovementLabGenerated"
GAME_MODE_CLASS = "/Script/SlayTheSpireDemo.MVGameMode"

level = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
assets = u.AssetToolsHelpers.get_asset_tools()
material_editor = u.MaterialEditingLibrary

assert editor.get_game_world() is None, "Stop PIE before authoring the lab."
game_mode = u.load_class(None, GAME_MODE_CLASS)
assert game_mode, "Compile and load MVGameMode before running this script."
cube = u.load_asset("/Engine/BasicShapes/Cube")
assert cube, "The engine BasicShapes/Cube mesh is required."

# LevelEditorSubsystem changes maps without saving the previous map. Refuse to
# discard unrelated unsaved map work; dirty Widget/other asset packages stay open.
dirty_maps = [
    package.get_name()
    for package in u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
    if package.get_name() != MAP
]
assert not dirty_maps, "Unrelated unsaved maps must be resolved first: " + str(dirty_maps)

u.EditorAssetLibrary.make_directory(ROOT + "/Maps")
u.EditorAssetLibrary.make_directory(ROOT + "/Materials")
if u.EditorAssetLibrary.does_asset_exist(MAP):
    assert level.load_level(MAP), "Could not load the movement lab."
else:
    assert level.new_level(MAP), "Could not create the movement lab."

world = editor.get_editor_world()
assert world, "The editor world is unavailable."
world.get_world_settings().set_editor_property("default_game_mode", game_mode)

for previous in actors.get_all_level_actors():
    if MANAGED_TAG in [str(tag) for tag in previous.tags]:
        assert actors.destroy_actor(previous), "Could not replace a generated lab actor."


def material(name, color):
    path = ROOT + "/Materials/" + name
    result = u.load_asset(path)
    if result is None:
        result = assets.create_asset(
            name, ROOT + "/Materials", u.Material, u.MaterialFactoryNew()
        )
    assert result and isinstance(result, u.Material), "Unexpected material asset: " + path
    material_editor.delete_all_material_expressions(result)
    tint = material_editor.create_material_expression(
        result, u.MaterialExpressionConstant3Vector
    )
    tint.set_editor_property("constant", u.LinearColor(*color, 1.0))
    assert material_editor.connect_material_property(
        tint, "", u.MaterialProperty.MP_BASE_COLOR
    )
    roughness = material_editor.create_material_expression(
        result, u.MaterialExpressionConstant
    )
    roughness.set_editor_property("r", 0.85)
    assert material_editor.connect_material_property(
        roughness, "", u.MaterialProperty.MP_ROUGHNESS
    )
    material_editor.recompile_material(result)
    assert u.EditorAssetLibrary.save_loaded_asset(result)
    return result


ground_material = material("M_MVLab_Ground", (0.20, 0.25, 0.30))
jump_material = material("M_MVLab_Jump", (0.17, 0.60, 0.36))
dash_material = material("M_MVLab_Dash", (0.12, 0.48, 0.85))
double_material = material("M_MVLab_DoubleJump", (0.65, 0.31, 0.85))
wall_material = material("M_MVLab_Wall", (0.75, 0.30, 0.14))
background_material = material("M_MVLab_Background", (0.045, 0.065, 0.09))

generated = []
geometry = []


def actor(name, actor_class, location, rotation=None):
    result = actors.spawn_actor_from_class(
        actor_class, u.Vector(*location), rotation or u.Rotator()
    )
    assert result, "Could not spawn " + name
    result.set_actor_label("MVLab_" + name)
    result.set_folder_path("Metroidvania/MovementLab")
    result.set_editor_property("tags", [u.Name(MANAGED_TAG)])
    generated.append(result)
    return result


def block(name, x_min, x_max, bottom, top, surface, depth=600, y=0, collision=True):
    result = actor(
        name, u.StaticMeshActor,
        ((x_min + x_max) * 0.5, y, (bottom + top) * 0.5),
    )
    result.set_actor_scale3d(
        u.Vector((x_max - x_min) / 100.0, depth / 100.0, (top - bottom) / 100.0)
    )
    mesh = result.static_mesh_component
    mesh.set_static_mesh(cube)
    mesh.set_material(0, surface)
    mesh.set_collision_profile_name("BlockAll" if collision else "NoCollision")
    if collision:
        geometry.append({"name": name, "x": [x_min, x_max], "z": [bottom, top]})
    return result


def sign(name, text, x, z, color=(225, 235, 245), size=30):
    # The camera looks toward -Y from the positive-Y side. Text faces +Y.
    result = actor("Sign_" + name, u.TextRenderActor, (x, -240, z), u.Rotator(yaw=90))
    component = result.get_component_by_class(u.TextRenderComponent)
    component.set_text(text)
    component.set_world_size(size)
    component.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
    component.set_text_render_color(u.Color(*color, 255))
    component.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    return result


# The lab intentionally uses ordinary blocking geometry. Ability-gate distances
# are tuning targets, not claims of measured reach; verify with the native pawn.
block("StartRunway", -900, 2250, -180, 0, ground_material)
block("SmallHop", 850, 1030, 0, 80, jump_material)
block("FullJump", 1350, 1510, 0, 130, jump_material)
block("DashLanding", 2850, 3800, -180, 0, dash_material)
block("DoubleJumpLedge", 3800, 4550, -180, 240, double_material)
block("UpperRunway", 4550, 6500, 60, 240, ground_material)
block("DashCollisionWall", 6320, 6380, 240, 950, wall_material)
block("StartBoundary", -900, -840, 0, 950, wall_material)
block(
    "Backdrop", -1000, 6600, -650, 1600, background_material,
    depth=40, y=-450, collision=False,
)

start = actor("PlayerStart", u.PlayerStart, (0, 0, 100))
start.set_editor_property("player_start_tag", u.Name("MVLabStart"))

sign("Title", "P1 MOVEMENT LAB", 100, 420, size=44)
sign("Controls", "A / D : MOVE     SPACE : JUMP", 100, 350, size=26)
sign("ControlsDash", "LEFT SHIFT : DASH     R : RESET", 100, 305, size=26)
sign("ControlsDebug", "1 : TOGGLE DASH     2 : TOGGLE DOUBLE JUMP", 100, 260, size=23)
sign("ControlsAttack", "LEFT MOUSE : ATTACK (RESERVED FOR P2)", 100, 215, size=23)
sign("SmallHop", "01  SHORT / FULL JUMP", 1120, 350, (120, 255, 170), 31)
sign("DashGap", "02  JUMP + AIR DASH", 2550, 360, (110, 200, 255), 33)
sign("GapWidth", "600 cm GAP - FALL TO RESET", 2550, 295, size=25)
sign("DoubleJump", "03  DOUBLE JUMP", 3900, 620, (225, 155, 255), 34)
sign("LedgeHeight", "240 cm LEDGE", 3900, 560, size=26)
sign("LandingReset", "LANDING RESTORES AIR ACTIONS", 4890, 570, size=27)
sign("Finish", "04  FINISH / DASH INTO THE WALL", 5740, 620, (255, 180, 120), 30)
sign("Wall", "NO WALL PASSING", 6200, 1000, (255, 180, 120), 25)

sun = actor("Sun", u.DirectionalLight, (2000, 0, 1400), u.Rotator(pitch=-45, yaw=-60))
sun.get_component_by_class(u.DirectionalLightComponent).set_editor_property("intensity", 4.0)
for index, x in enumerate((300, 2700, 5100)):
    fill = actor("Fill_" + str(index), u.PointLight, (x, 450, 900))
    light = fill.get_component_by_class(u.PointLightComponent)
    light.set_editor_property("intensity", 22000.0)
    light.set_editor_property("attenuation_radius", 3200.0)
    light.set_editor_property("cast_shadows", False)

assert level.save_current_level(), "Could not save the movement lab."
manifest = {
    "map": MAP,
    "game_mode": GAME_MODE_CLASS,
    "player_start": [0, 0, 100],
    "camera_side": "positive_y",
    "generated_actor_count": len(generated),
    "dash_gap_cm": 600,
    "double_jump_ledge_cm": 240,
    "geometry": geometry,
}
with open(u.Paths.project_saved_dir() + "MetroidvaniaLabSetup.json", "w", encoding="utf-8") as output:
    json.dump(manifest, output, indent=2)
print("MV_MOVEMENT_LAB_SAVED " + json.dumps(manifest))
