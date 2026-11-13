"""Author only the independent FPS map/materials through native UE Python."""
import json
from pathlib import Path
import unreal as u

ROOT = '/Game/SlayTheSpireDemo/FPS'
MAP = ROOT + '/Maps/L_FPS_CombatLab'
TAG = 'FPSLabGenerated'
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not editor.get_game_world(), '请先结束 PIE。'
assert not [p for p in u.EditorLoadingAndSavingUtils.get_dirty_map_packages() if p.get_name() != MAP], '存在其他未保存地图。'
assert u.load_class(None, '/Script/SlayTheSpireDemo.FPSGameMode'), 'FPS C++ 尚未编译。'
u.EditorAssetLibrary.make_directory(ROOT + '/Maps')
if u.EditorAssetLibrary.does_asset_exist(MAP):
    assert level.load_level(MAP)
else:
    assert level.new_level(MAP)
world = editor.get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode', u.FPSGameMode)
for a in actors.get_all_level_actors():
    if TAG in [str(t) for t in a.tags]:
        actors.destroy_actor(a)

def material(name, color):
    path = ROOT + '/Materials/' + name
    m = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(name, ROOT+'/Materials',u.Material,u.MaterialFactoryNew())
    u.MaterialEditingLibrary.delete_all_material_expressions(m)
    tint = u.MaterialEditingLibrary.create_material_expression(m,u.MaterialExpressionConstant3Vector)
    tint.set_editor_property('constant',u.LinearColor(*color,1))
    u.MaterialEditingLibrary.connect_material_property(tint,'',u.MaterialProperty.MP_BASE_COLOR)
    rough = u.MaterialEditingLibrary.create_material_expression(m,u.MaterialExpressionConstant)
    rough.set_editor_property('r',.8)
    u.MaterialEditingLibrary.connect_material_property(rough,'',u.MaterialProperty.MP_ROUGHNESS)
    u.MaterialEditingLibrary.recompile_material(m)
    u.EditorAssetLibrary.save_loaded_asset(m)
    return m

floor = material('M_FPSFloor',(.19,.23,.28))
wall = material('M_FPSWall',(.33,.39,.44))
orange = material('M_FPSTarget',(.95,.25,.045))
cube = u.load_asset('/Engine/BasicShapes/Cube')
generated = []
def spawn(name, cls, position, rotation=None):
    a = actors.spawn_actor_from_class(cls,u.Vector(*position),rotation or u.Rotator())
    a.set_actor_label('FPS_'+name)
    a.set_editor_property('tags',[u.Name(TAG)])
    generated.append(a)
    return a
def block(name,position,size,mat):
    a = spawn(name,u.StaticMeshActor,position)
    a.static_mesh_component.set_static_mesh(cube)
    a.static_mesh_component.set_material(0,mat)
    a.static_mesh_component.set_collision_profile_name('BlockAll')
    a.set_actor_scale3d(u.Vector(*(v/100 for v in size)))
    return a

block('Floor',(1100,0,-25),(3600,1800,50),floor)
block('BackWall',(-700,0,200),(40,1800,400),wall)
block('EndWall',(2900,0,200),(40,1800,400),wall)
block('LeftWall',(1100,-900,200),(3600,40,400),wall)
block('RightWall',(1100,900,200),(3600,40,400),wall)
block('LowCover',(650,300,65),(180,180,130),wall)
block('StandingCover',(650,-320,160),(60,220,320),wall)
block('Step',(160,500,25),(220,220,50),wall)
spawn('PlayerStart',u.PlayerStart,(0,0,95))
for i, pos in enumerate([(1000,0,160),(1500,-300,160),(2200,350,160)]):
    target = spawn('Target_'+str(i+1),u.FPSPracticeTarget,pos)
    target.plate.set_material(0,orange)
sun = spawn('Sun',u.DirectionalLight,(500,0,600),u.Rotator(pitch=-50,yaw=-30))
sun.light_component.set_editor_property('intensity',1500)
sun.light_component.set_editor_property('atmosphere_sun_light',True)
spawn('Atmosphere',u.SkyAtmosphere,(0,0,0))
sky = spawn('SkyLight',u.SkyLight,(0,0,400))
sky.light_component.set_editor_property('real_time_capture',True)
sky.light_component.set_editor_property('intensity',1)
for y in [-600,600]:
    light = spawn('Fill'+str(y),u.PointLight,(500,y,350)).light_component
    light.set_editor_property('intensity',4000)
    light.set_editor_property('attenuation_radius',1800)
    light.set_editor_property('cast_shadows',False)
assert level.save_current_level()
assert level.load_level(MAP)
report = {'passed': True, 'map': MAP, 'actor_count': len(generated), 'game_mode': '/Script/SlayTheSpireDemo.FPSGameMode'}
(Path(u.Paths.project_saved_dir())/'FPS/map.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
