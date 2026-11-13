"""Mask the copied Manny torso for the first-person arms view; source assets stay intact."""
import unreal as u
path = '/Game/SlayTheSpireDemo/FPS/Characters/Manny/Materials/M_Mannequin'
m = u.load_asset(path)
assert m
assert not m.get_editor_property('use_material_attributes')
# Rest-pose lateral position selects arms regardless of their animated pose.
lib = u.MaterialEditingLibrary
position = next((n for n in lib.get_material_expressions(m) if isinstance(n,u.MaterialExpressionPreSkinnedPosition)),None)
if position:
    mask = u.find_object(m,'MaterialExpressionComponentMask_0')
    absolute = u.find_object(m,'MaterialExpressionAbs_0')
    cut = u.find_object(m,'MaterialExpressionSubtract_2')
else:
    position,mask,absolute,cut = [lib.create_material_expression(m, cls) for cls in (
        u.MaterialExpressionPreSkinnedPosition,u.MaterialExpressionComponentMask,
        u.MaterialExpressionAbs,u.MaterialExpressionSubtract)]
mask.set_editor_property('r',True)
mask.set_editor_property('g',False)
mask.set_editor_property('b',False)
mask.set_editor_property('a',False)
cut.set_editor_property('const_b',32.0)
assert lib.connect_material_expressions(position,'',mask,'')
assert lib.connect_material_expressions(mask,'',absolute,'')
assert lib.connect_material_expressions(absolute,'',cut,'A')
interpolator = next((n for n in lib.get_material_expressions(m) if n.get_editor_property('desc')=='FPS arms mask'),None)
if not interpolator:
    interpolator = lib.create_material_expression(m,u.MaterialExpressionVertexInterpolator)
    interpolator.set_editor_property('desc','FPS arms mask')
assert lib.connect_material_expressions(cut,'',interpolator,'')
assert lib.connect_material_property(interpolator,'',u.MaterialProperty.MP_OPACITY_MASK)
# The template blends world/first-person rendering across the full body. An
# arms-only camera view uses the first-person transform for every surviving vertex.
first_person = next(n for n in lib.get_material_expressions(m) if isinstance(n,u.MaterialExpressionFirstPersonOutput))
full = next((n for n in lib.get_material_expressions(m) if n.get_editor_property('desc')=='FPS first person alpha'),None)
if not full:
    full = lib.create_material_expression(m,u.MaterialExpressionConstant)
    full.set_editor_property('desc','FPS first person alpha')
full.set_editor_property('r',1.0)
assert lib.connect_material_expressions(full,'',first_person,'')
m.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
lib.recompile_material(m)
assert u.EditorAssetLibrary.save_loaded_asset(m)
for name in ('MI_Manny_01_New','MI_Manny_02_New'):
    mi=u.load_asset('/Game/SlayTheSpireDemo/FPS/Characters/Manny/Materials/Manny/'+name)
    lib.update_material_instance(mi)
    assert u.EditorAssetLibrary.save_loaded_asset(mi)
