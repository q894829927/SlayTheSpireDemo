"""Import the supplied Cat-B GLB through Blender MCP, then render diagnostics.

Live: send this source with blender_mcp_call.py --code-file.
Background: blender --background <Saved/CatB_Tripo_Inspection.blend>
            --python-exit-code 1 --python <this> -- --render
No mesh repair, rescaling, rigging or UE import is performed.
"""

import hashlib
import json
import math
from pathlib import Path
import sys

import bpy
from mathutils import Vector


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "Content/SlayTheSpireDemo/Metroidvania/Characters/CatB/Source/Tripo/CatB_Tripo_Original.glb"
WORKING = ROOT / "Saved/CatB_Tripo_Inspection.blend"
EVIDENCE = ROOT / "docs/references/metroidvania/cat-b/tripo-inspection"
SCENE_NAME = "CatB_Tripo_Inspection"
EVIDENCE.mkdir(parents=True, exist_ok=True)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def bounds(objects):
    values = [obj.matrix_world @ vertex.co for obj in objects for vertex in obj.data.vertices]
    return [Vector([min(p[i] for p in values) for i in range(3)]),
            Vector([max(p[i] for p in values) for i in range(3)])]


def camera(scene, name, position, target, scale):
    data = bpy.data.cameras.new(name)
    obj = bpy.data.objects.new(name, data)
    scene.collection.objects.link(obj)
    obj.location = position
    obj.rotation_euler = (Vector(target) - obj.location).to_track_quat("-Z", "Y").to_euler()
    data.type = "ORTHO"
    data.ortho_scale = scale
    data.clip_start = .001
    data.clip_end = 10000
    return obj


def frame_head(scene):
    objects = [o for o in scene.objects if o.type == "MESH"]
    low, high = bounds(objects)
    points = [o.matrix_world @ v.co for o in objects for v in o.data.vertices
              if (o.matrix_world @ v.co).z > low.z + .77 * (high.z - low.z)]
    a = Vector([min(p[i] for p in points) for i in range(3)])
    b = Vector([max(p[i] for p in points) for i in range(3)])
    target = (a + b) / 2
    obj = bpy.data.objects["Tripo_Head"]
    obj.location = target + Vector((0, -10 * (high.z - low.z), 0))
    obj.rotation_euler = (target - obj.location).to_track_quat("-Z", "Y").to_euler()
    obj.data.ortho_scale = max(b.z - a.z, (b.x - a.x) / .9) * 1.25


if "--render" not in sys.argv:
    assert bpy.context.window, "Live Blender window required."
    assert SCENE_NAME not in bpy.data.scenes, "Existing inspection preserved."
    assert not WORKING.exists(), "Existing inspection file preserved."
    before_file = bpy.data.filepath
    before = {s.name: {o.name: (o.type, [list(r) for r in o.matrix_world])
                       for o in s.objects} for s in bpy.data.scenes}
    source_sha = digest(SOURCE)
    scene = bpy.data.scenes.new(SCENE_NAME)
    bpy.context.window.scene = scene
    bpy.ops.import_scene.gltf(filepath=str(SOURCE), import_pack_images=True, merge_vertices=False)
    meshes = [obj for obj in scene.objects if obj.type == "MESH"]
    assert meshes, "No mesh imported."
    for obj in meshes:
        assert all(math.isfinite(x) for vertex in obj.data.vertices for x in vertex.co), obj.name
        obj.data.calc_loop_triangles()
    bpy.context.view_layer.update()
    low, high = bounds(meshes)
    center = (low + high) / 2
    height = high.z - low.z
    assert height > 0
    # Native glTF import maps the source +Z front into Blender -Y.
    camera(scene, "Tripo_Front", center + Vector((0, -10 * height, 0)), center, height * 1.22)
    camera(scene, "Tripo_Profile", center + Vector((-10 * height, 0, 0)), center, height * 1.22)
    scene.camera = camera(scene, "Tripo_ThreeQuarter",
                          center + Vector((-4 * height, -10 * height, .3 * height)),
                          center, height * 1.25)
    head = Vector((0, center.y, low.z + .865 * height))
    camera(scene, "Tripo_Head", head + Vector((0, -10 * height, 0)), head, height * .37)
    frame_head(scene)
    for name, direction, watts in (("Key", (-2, -3, 4), 650),
                                    ("Fill", (3, -2, 2), 250),
                                    ("Rim", (1, 3, 3), 550)):
        data = bpy.data.lights.new("Tripo_" + name, "AREA")
        data.energy = watts * height ** 2 / 4
        data.shape = "DISK"
        data.size = height * 1.8
        light = bpy.data.objects.new("Tripo_" + name, data)
        scene.collection.objects.link(light)
        light.location = center + Vector(direction) * height
        light.rotation_euler = (center - light.location).to_track_quat("-Z", "Y").to_euler()
    world = bpy.data.worlds.new("Tripo_Inspection_World")
    world.use_nodes = True
    background = next(n for n in world.node_tree.nodes if n.type == "BACKGROUND")
    background.inputs["Color"].default_value = (.25, .25, .25, 1)
    background.inputs["Strength"].default_value = .7
    scene.world = world
    scene.render.engine = "BLENDER_EEVEE"
    scene.render.resolution_x = 900
    scene.render.resolution_y = 1000
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.view_settings.view_transform = "AgX"
    scene["source_path"] = str(SOURCE)
    scene["source_sha256"] = source_sha
    scene["inspection_only"] = True
    for area in bpy.context.screen.areas:
        if area.type == "VIEW_3D":
            space = area.spaces.active
            space.shading.type = "MATERIAL"
            space.region_3d.view_location = center
            space.region_3d.view_distance = height * 1.6
            space.region_3d.view_rotation = scene.camera.rotation_euler.to_quaternion()
            space.region_3d.view_perspective = "ORTHO"
    assert digest(SOURCE) == source_sha
    assert bpy.data.filepath == before_file
    for name, objects in before.items():
        current = bpy.data.scenes[name]
        assert set(current.objects.keys()) == set(objects)
        for obj_name, (kind, matrix) in objects.items():
            obj = current.objects[obj_name]
            assert obj.type == kind and [list(r) for r in obj.matrix_world] == matrix
    report = {
        "source_sha256": source_sha, "source_path": str(SOURCE),
        "scene": scene.name, "blender": bpy.app.version_string,
        "mesh_objects": [{"name": o.name, "vertices": len(o.data.vertices),
                          "polygons": len(o.data.polygons), "triangles": len(o.data.loop_triangles),
                          "materials": [m.name for m in o.data.materials]} for o in meshes],
        "imported_bounds_m": [list(low), list(high)], "imported_height_m": height,
        "armature_count": sum(o.type == "ARMATURE" for o in scene.objects),
        "animation_object_count": sum(bool(o.animation_data) for o in scene.objects),
        "images": [{"name": i.name, "size": list(i.size), "channels": i.channels,
                    "colorspace": i.colorspace_settings.name, "packed": bool(i.packed_file)}
                   for i in {n.image for o in meshes for m in o.data.materials if m and m.use_nodes
                             for n in m.node_tree.nodes if n.type == "TEX_IMAGE" and n.image}],
        "source_bytes_unchanged": True, "previous_scene_objects_and_transforms_unchanged": True,
        "previous_filepath_unchanged": True, "previous_scenes": list(before),
        "mesh_repairs_performed": False, "ue_imported": False,
    }
    (EVIDENCE / "import-report.json").write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    bpy.data.libraries.write(str(WORKING), {scene}, compress=True)
    print("CATB_TRIPO_IMPORTED " + json.dumps(report, ensure_ascii=False))
else:
    assert bpy.app.background
    scene = bpy.data.scenes[SCENE_NAME]
    assert set(bpy.data.scenes.keys()) == {SCENE_NAME}
    assert digest(SOURCE) == scene["source_sha256"]
    for window in bpy.context.window_manager.windows:
        window.scene = scene
    frame_head(scene)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(WORKING), compress=True, check_existing=False)
    layer = scene.view_layers[0]
    clay = bpy.data.materials.new("Tripo_Diagnostic_Clay")
    clay.use_nodes = True
    shader = next(n for n in clay.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
    shader.inputs["Base Color"].default_value = (.42, .42, .42, 1)
    shader.inputs["Roughness"].default_value = .8
    materials = {m for o in scene.objects if o.type == "MESH" for m in o.data.materials if m}
    normal_links = [(m, link.from_socket, link.to_socket) for m in materials if m.use_nodes
                    for link in m.node_tree.links
                    if link.to_node.type == "BSDF_PRINCIPLED" and link.to_socket.name == "Normal"]
    # Neutral roughness/metalness is a diagnostic comparison, not restored PBR.
    neutral = {}
    for mat in materials:
        copy = mat.copy()
        copy.name = mat.name + "_NeutralPreview"
        shader = next(n for n in copy.node_tree.nodes if n.type == "BSDF_PRINCIPLED")
        for name, value in (("Roughness", .7), ("Metallic", 0), ("Normal", None)):
            socket = shader.inputs[name]
            for link in list(socket.links):
                copy.node_tree.links.remove(link)
            if value is not None:
                socket.default_value = value
        neutral[mat] = copy
    report_path = EVIDENCE / "render-report.json"
    renders = json.loads(report_path.read_text(encoding="utf-8"))["renders"] if report_path.exists() else []
    for cam, mode, filename in (
        ("ThreeQuarter", "full", "overview-textured.png"),
        ("ThreeQuarter", "clay", "overview-clay.png"),
        ("Front", "full", "front-textured.png"),
        ("Front", "clay", "front-clay.png"),
        ("Profile", "clay", "profile-clay.png"),
        ("Head", "full", "head-textured.png"),
        ("Head", "normal_off", "head-normal-off.png"),
        ("Head", "clay", "head-clay.png"),
        ("ThreeQuarter", "neutral", "overview-neutral-material.png"),
        ("Head", "neutral", "head-neutral-material.png"),
    ):
        if "--details-only" in sys.argv and cam != "Head" and mode != "neutral":
            continue
        scene.camera = bpy.data.objects["Tripo_" + cam]
        layer.material_override = clay if mode == "clay" else None
        if mode == "normal_off":
            for mat, _origin, target in normal_links:
                for link in list(target.links):
                    mat.node_tree.links.remove(link)
        replacements = []
        if mode == "neutral":
            for obj in scene.objects:
                if obj.type == "MESH":
                    for slot in obj.material_slots:
                        replacements.append((slot, slot.material))
                        slot.material = neutral[slot.material]
        try:
            scene.render.filepath = str(EVIDENCE / filename)
            bpy.ops.render.render(write_still=True, scene=scene.name)
            assert Path(scene.render.filepath).is_file()
            path = str((EVIDENCE / filename).relative_to(ROOT))
            renders = [item for item in renders if item["path"] != path]
            renders.append({"camera": cam, "mode": mode, "path": path})
        finally:
            if mode == "normal_off":
                for mat, origin, target in normal_links:
                    mat.node_tree.links.new(origin, target)
            for slot, material in replacements:
                slot.material = material
    layer.material_override = None
    assert digest(SOURCE) == scene["source_sha256"]
    report_path.write_text(json.dumps({"source_sha256": scene["source_sha256"],
        "renders": renders, "geometry_modified": False, "normal_links_tested": len(normal_links),
        "clay_uses_same_geometry_and_vertex_normals": True,
        "neutral_material": {"base_color_and_uv_unchanged": True, "roughness": .7,
                             "metallic": 0, "normal_map": False,
                             "production_material_repair": False}}, ensure_ascii=False, indent=2), encoding="utf-8")
    print("CATB_TRIPO_RENDERED", len(renders))
