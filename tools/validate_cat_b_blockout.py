"""Load the saved M1 .blend in background Blender; check parts and render views.

blender --background --factory-startup <CatB_M1_Blockout.blend> --python <this> -- --render
No blend files or original user scenes are written by this validator.
"""

import hashlib
import json
import math
from pathlib import Path
import sys

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parents[1]
DESTINATION = ROOT / "docs/references/metroidvania/cat-b/m1-blockout"
scene = bpy.data.scenes["CatB_M1_Blockout"]
assert set(bpy.data.scenes.keys()) == {scene.name}, "Unrelated user scenes were exported."
assert not any(name in bpy.data.objects for name in ("Cube", "Camera", "Light")), "Original default objects were exported."
assert not any(obj.type == "ARMATURE" for obj in scene.objects)
assert not any(obj.animation_data for obj in scene.objects)
layer = scene.view_layers[0]
model = bpy.data.collections["CatB_M1_Model"]
parts = [obj for obj in model.all_objects if obj.type in {"MESH", "CURVE"}]


def wardrobe(top, armor):
    group = layer.layer_collection.children[model.name]
    for name, visible in (("03_Top_01_Jacket", top == 1), ("04_Top_02_Vest", top == 2),
                          ("05_ShoulderArmor_R_Detachable", armor)):
        group.children[name].exclude = not visible
    layer.update()


def points(obj):
    evaluated = obj.evaluated_get(layer.depsgraph)
    return [evaluated.matrix_world @ Vector(p) for p in evaluated.bound_box]


def bounds(objects):
    values = [point for obj in objects for point in points(obj)]
    return [[min(p[i] for p in values) for i in range(3)],
            [max(p[i] for p in values) for i in range(3)]]


def approximate(actual, target, tolerance, label):
    assert abs(actual - target) <= tolerance, f"{label}: {actual} vs {target} +/- {tolerance}"


wardrobe(1, True)
for obj in parts:
    assert all(math.isfinite(value) for row in obj.matrix_world for value in row), obj.name
    if obj.type == "MESH":
        assert all(math.isfinite(value) for vertex in obj.data.vertices for value in vertex.co), obj.name

body = list(bpy.data.collections["01_Base_Body"].objects)
height_objects = body + [bpy.data.objects["Boot_Sole_R"], bpy.data.objects["Boot_Sole_L"]]
body_bounds = bounds(height_objects)
height = body_bounds[1][2] - body_bounds[0][2]
approximate(height, 1.74, .015, "ear-tip height")
head_parts = [obj for obj in body if obj.name.startswith(("Body_Head", "Face_", "Eye_", "Forehead_", "Cheek_"))]
head_bounds = bounds(head_parts)
crown = head_bounds[1][2]
ratio = crown / (crown - head_bounds[0][2])
approximate(crown, 1.60, .02, "crown height")
approximate(ratio, 5.75, .35, "head/body ratio")
joins = [bpy.data.objects["Top01_ShoulderJoin_R"], bpy.data.objects["Top01_ShoulderJoin_L"]]
shoulder_bounds = bounds(joins)
shoulder_width = shoulder_bounds[1][0] - shoulder_bounds[0][0]
assert .44 <= shoulder_width <= .48
armored_bounds = bounds(joins + list(bpy.data.collections["05_ShoulderArmor_R_Detachable"].objects))
armored_width = armored_bounds[1][0] - armored_bounds[0][0]
assert armored_width <= .60
waist = bpy.data.objects["Belt_Buckle"].location.z
approximate(waist, .90, .01, "waist")
tail = bpy.data.objects["Body_Tail"]
centers = [sum((tail.data.vertices[i + j].co for j in range(16)), Vector()) / 16
           for i in range(0, len(tail.data.vertices), 16)]
tail_length = sum((b - a).length for a, b in zip(centers, centers[1:]))
approximate(tail_length, .70, .001, "tail control centerline")
sword_points = [(obj.matrix_local @ vertex.co).z for obj in bpy.data.collections["06_Sword_01"].objects
                if obj.type == "MESH" for vertex in obj.data.vertices]
sword_length = max(sword_points) - min(sword_points)
approximate(sword_length, .85, .001, "sword centerline")

shared = list(bpy.data.collections["01_Base_Body"].objects) + list(bpy.data.collections["02_Common_Pants_Boots_Gloves"].objects)
identities = {obj.name: (obj.as_pointer(), obj.data.as_pointer(), tuple(tuple(row) for row in obj.matrix_world)) for obj in shared}
states = []
for top in (1, 2):
    for armor in (True, False):
        wardrobe(top, armor)
        visible = {obj.name for obj in layer.objects if not obj.hide_render and not obj.hide_get()}
        assert ("Top01_Outer" in visible) == (top == 1)
        assert ("Top02_Outer" in visible) == (top == 2)
        assert ("ShoulderArmor_R" in visible) == armor
        assert all((obj.as_pointer(), obj.data.as_pointer(), tuple(tuple(row) for row in obj.matrix_world)) == identities[obj.name] for obj in shared)
        states.append({"top": top, "shoulder": armor, "shared_objects_unchanged": True,
                       "visible_meshes": sum(obj.type == "MESH" for obj in layer.objects if obj.name in visible)})

rendered = []
if "--render" in sys.argv:
    DESTINATION.mkdir(parents=True, exist_ok=True)
    views = [(1, True, "ThreeQuarter", "top01-armor-on.png"),
             (1, False, "ThreeQuarter", "top01-armor-off.png"),
             (2, True, "ThreeQuarter", "top02-armor-on.png"),
             (2, False, "ThreeQuarter", "top02-armor-off.png"),
             (1, True, "Front", "front.png"),
             (1, True, "Profile_R", "profile.png")]
    for top, armor, camera, filename in views:
        wardrobe(top, armor)
        scene.camera = bpy.data.objects["CatB_Camera_" + camera]
        scene.render.filepath = str(DESTINATION / filename)
        bpy.ops.render.render(write_still=True, scene=scene.name)
        assert Path(scene.render.filepath).is_file()
        rendered.append(str(Path(scene.render.filepath).relative_to(ROOT)))

wardrobe(1, True)
source = Path(bpy.data.filepath)
report = {
    "passed": True, "blender": bpy.app.version_string, "scene": scene.name,
    "saved_file_reopened": str(source.relative_to(ROOT)),
    "blend_sha256": hashlib.sha256(source.read_bytes()).hexdigest(),
    "only_project_scene_exported": True, "original_default_objects_exported": False,
    "dimensions_m": {"ear_tip_height": height, "crown_height": crown,
        "head_to_crown_ratio": ratio, "shoulder_join_width": shoulder_width,
        "armored_shoulder_join_width": armored_width, "belt_buckle_center_z": waist,
        "tail_control_centerline": tail_length, "sword_centerline": sword_length},
    "measurement_definitions": {
        "height": "Evaluated body and boot-sole bounds, including ear bevels.",
        "shoulder_width": "Shoulder/sleeve join volume width, excluding A-pose arm span.",
        "tail": "Polyline through means of the six 16-vertex source rings; not the subdivided surface arc length.",
        "sword": "Blade to pommel span measured in sword-parent space before presentation rotation."},
    "wardrobe_states": states, "renders": rendered,
    "finite_mesh_coordinates": True, "rig_created": False, "animations_created": False,
    "ue_imported": False, "visual_acceptance": "USER ACTION REQUIRED: 比例草模造型待用户查看；不代表成品或动作验收。",
}
DESTINATION.mkdir(parents=True, exist_ok=True)
(DESTINATION / "validation.json").write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
print("CATB_M1_VALIDATED " + json.dumps(report, ensure_ascii=False))
