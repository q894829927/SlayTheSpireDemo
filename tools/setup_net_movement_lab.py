"""Author only NetMovement-owned map and materials through Unreal Editor Python."""
import json
from pathlib import Path
import unreal as u

ROOT = '/Game/SlayTheSpireDemo/NetMovement'
MAP = ROOT + '/Maps/L_NetMovementLab'
TAG = 'NMLabGenerated'
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not editor.get_game_world(), '请先结束 PIE。'
assert not [p for p in u.EditorLoadingAndSavingUtils.get_dirty_map_packages() if p.get_name() != MAP], '存在其他未保存地图。'
assert u.load_class(None, '/Script/SlayTheSpireDemo.NMGameMode')
u.EditorAssetLibrary.make_directory(ROOT + '/Maps')
assert level.load_level(MAP) if u.EditorAssetLibrary.does_asset_exist(MAP) else level.new_level(MAP)
world = editor.get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode', u.NMGameMode)
for actor in actors.get_all_level_actors():
    if TAG in [str(t) for t in actor.tags]:
        actors.destroy_actor(actor)

def material(name, color):
    path = ROOT + '/Materials/' + name
    mat = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(name, ROOT+'/Materials', u.Material, u.MaterialFactoryNew())
    u.MaterialEditingLibrary.delete_all_material_expressions(mat)
    tint = u.MaterialEditingLibrary.create_material_expression(mat, u.MaterialExpressionConstant3Vector)
    tint.set_editor_property('constant', u.LinearColor(*color, 1))
    u.MaterialEditingLibrary.connect_material_property(tint, '', u.MaterialProperty.MP_BASE_COLOR)
    rough = u.MaterialEditingLibrary.create_material_expression(mat, u.MaterialExpressionConstant)
    rough.set_editor_property('r', .82)
    u.MaterialEditingLibrary.connect_material_property(rough, '', u.MaterialProperty.MP_ROUGHNESS)
    u.MaterialEditingLibrary.recompile_material(mat)
    assert u.EditorAssetLibrary.save_loaded_asset(mat)
    return mat

floor_mat = material('M_NMFloor', (.20, .24, .28))
block_mat = material('M_NMObstacle', (.40, .48, .54))
mark_mat = material('M_NMMarker', (.95, .43, .08))
cube = u.load_asset('/Engine/BasicShapes/Cube')
generated = []

def spawn(name, cls, position, rotation=None):
    actor = actors.spawn_actor_from_class(cls, u.Vector(*position), rotation or u.Rotator())
    actor.set_actor_label('NM_' + name)
    actor.set_editor_property('tags', [u.Name(TAG)])
    generated.append(actor)
    return actor

def block(name, pos, size, mat=block_mat, rotation=None):
    actor = spawn(name, u.StaticMeshActor, pos, rotation)
    actor.static_mesh_component.set_static_mesh(cube)
    actor.static_mesh_component.set_material(0, mat)
    actor.static_mesh_component.set_collision_profile_name('BlockAll')
    actor.set_actor_scale3d(u.Vector(*(v/100 for v in size)))
    return actor

block('Floor', (1600, 0, -30), (4600, 3400, 60), floor_mat)
block('BackWall', (-700, 0, 120), (40, 3400, 240))
block('EndWall', (3900, 0, 120), (40, 3400, 240))
for y in (-1700, 1700):
    block('SideWall'+str(y), (1600, y, 120), (4600, 40, 240))
for y in (-400, 400):
    block('Lane'+str(y), (1600, y, .3), (4000, 8, .6), mark_mat)
for x in range(0, 3601, 500):
    block('Distance'+str(x), (x, 0, .4), (5, 760, .8), mark_mat)
block('Slope', (1150, -1000, 90), (750, 500, 35), rotation=u.Rotator(pitch=15))
block('Ledge', (1850, -1000, 100), (650, 500, 200))
for step in range(4):
    height = 18 * (step+1)
    block('Step'+str(step), (600+step*160, 1000, height/2), (160, 420, height))
block('LowCeiling', (2100, 1000, 140), (800, 420, 40))
for y in (755, 1245):
    block('TunnelSide'+str(y), (2100, y, 80), (800, 70, 160))
block('CollisionWall', (3200, 850, 130), (45, 400, 260))
spawn('PlayerStartA', u.PlayerStart, (0, -130, 95))
spawn('PlayerStartB', u.PlayerStart, (0, 130, 95))
sun = spawn('Sun', u.DirectionalLight, (500, 0, 600), u.Rotator(pitch=-50, yaw=-35))
sun.light_component.set_editor_property('intensity', 1500)
sun.light_component.set_editor_property('atmosphere_sun_light', True)
spawn('Atmosphere', u.SkyAtmosphere, (0,0,0))
sky = spawn('Sky', u.SkyLight, (0,0,400))
sky.light_component.set_editor_property('real_time_capture', True)
sky.light_component.set_editor_property('intensity', 1)
assert level.save_current_level()
assert level.load_level(MAP)
report = {'passed': True, 'map': MAP, 'actors': len(generated), 'game_mode': '/Script/SlayTheSpireDemo.NMGameMode'}
(Path(u.Paths.project_saved_dir())/'NetMovement/map.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
