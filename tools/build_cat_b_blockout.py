"""Create the Cat-B M1 proportion blockout through Blender MCP.

Send this source with tools/blender_mcp_call.py --code-file. It creates a new
scene, preserves existing scene objects, and writes only its scene/dependencies.
M1 contains static meshes; it does not create a rig or production clothing.
After library-write, run background Blender with this script and
-- --finalize-library to prepare a standalone file with a usable workspace.
"""

import json
import math
from pathlib import Path
import sys

import bpy
from mathutils import Matrix, Quaternion, Vector


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "Content/SlayTheSpireDemo/Metroidvania/Characters/CatB/Source"
OUTPUT = SOURCE / "CatB_M1_Blockout_v2.blend"
PREFIX = "CatB2_"
MANIFEST = ROOT / "docs/references/metroidvania/cat-b/m1-revision2/measurements.json"
SCENE_NAME = "CatB_M1_Blockout_v2"
if "--finalize-library" in sys.argv:
    assert bpy.app.background, "Finalize only in an isolated background process."
    assert set(bpy.data.scenes.keys()) == {SCENE_NAME}, "Refuse to save unrelated scenes."
    assert Path(bpy.data.filepath).resolve() == OUTPUT.resolve(), "Unexpected source file."
    project_scene = bpy.data.scenes[SCENE_NAME]
    assert project_scene.get("catb_stage") == "M1 proportion blockout, unrigged"
    for name in ("03_Top_01_Jacket", "04_Top_02_Vest", "05_ShoulderArmor_R_Detachable"):
        bpy.data.collections[PREFIX + name].hide_render = False
    for window in bpy.context.window_manager.windows:
        window.scene = project_scene
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type == "VIEW_3D":
                space = area.spaces.active
                space.shading.type = "SOLID"
                space.shading.color_type = "MATERIAL"
                space.region_3d.view_location = Vector((0, 0, .88))
                space.region_3d.view_distance = 2.85
                space.region_3d.view_rotation = project_scene.camera.rotation_euler.to_quaternion()
                space.region_3d.view_perspective = "ORTHO"
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(OUTPUT), compress=True, check_existing=False)
    print("CATB_M1_STANDALONE_FILE_SAVED", OUTPUT)
else:
    assert bpy.context.window, "A live Blender window is required."
    assert SCENE_NAME not in bpy.data.scenes, "Existing Cat-B scene retained; use a new revision."
    assert not OUTPUT.exists(), "Existing blockout file retained; use a new revision."

    original_file = bpy.data.filepath
    original_scenes = {
        scene.name: {obj.name: (obj.type, tuple(tuple(row) for row in obj.matrix_world))
                     for obj in scene.objects}
        for scene in bpy.data.scenes
    }
    scene = bpy.data.scenes.new(SCENE_NAME)
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    bpy.context.window.scene = scene


    def collection(name, parent=None):
        result = bpy.data.collections.new(PREFIX + name)
        (parent or scene.collection).children.link(result)
        return result


    model = collection("CatB_M1_Model")
    body = collection("01_Base_Body", model)
    common = collection("02_Common_Pants_Boots_Gloves", model)
    top01 = collection("03_Top_01_Jacket", model)
    top02 = collection("04_Top_02_Vest", model)
    armor = collection("05_ShoulderArmor_R_Detachable", model)
    weapon = collection("06_Sword_01", model)
    guides = collection("CatB_M1_Guides")
    stage = collection("CatB_M1_Presentation")
    root = bpy.data.objects.new(PREFIX + "Root", None)
    model.objects.link(root)
    root.empty_display_type = "PLAIN_AXES"
    root.empty_display_size = 0.12
    root["stage"] = "M1 static proportion blockout"
    root["front_axis"] = "-Y"


    def material(name, color, roughness=0.65, metallic=0.0):
        rgb = tuple(int(color[i:i + 2], 16) / 255 for i in (0, 2, 4))
        linear = tuple(v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4 for v in rgb)
        mat = bpy.data.materials.new(PREFIX + name)
        mat.diffuse_color = (*linear, 1)
        mat.use_nodes = True
        shader = next(node for node in mat.node_tree.nodes if node.type == "BSDF_PRINCIPLED")
        shader.inputs["Base Color"].default_value = (*linear, 1)
        shader.inputs["Roughness"].default_value = roughness
        shader.inputs["Metallic"].default_value = metallic
        return mat


    fur = material("Fur_Grey", "8D8992")
    ivory = material("Ivory", "E6D9C5")
    dark = material("Fur_Dark", "5D5865")
    eye_white = material("Eye_White", "F4EBD9", 0.35)
    iris = material("Eye_YellowGreen", "B4C75A", 0.3)
    black = material("Eye_Pupil", "1A2025", 0.35)
    nose = material("Nose_InnerEar", "C69499")
    navy = material("Jacket_Navy", "2E3C57")
    olive = material("Vest_OliveGrey", "637269")
    red = material("Scarf_Burgundy", "8A4145")
    pants = material("Pants_CharcoalBrown", "4B4140")
    leather = material("Leather_Brown", "604737")
    sole = material("Sole", "302C2D")
    steel = material("Steel", "9EA9B2", 0.35, 0.75)
    gold = material("Brass", "C6A56A", 0.4, 0.65)
    ground = material("Ground", "E6E2DC")


    def finish(obj, group, mat=None, subdivision=0, bevel=0.0):
        if not obj.name.startswith(PREFIX):
            obj.name = PREFIX + obj.name
        for previous in list(obj.users_collection):
            previous.objects.unlink(obj)
        group.objects.link(obj)
        if group not in (guides, stage):
            obj.parent = root
            obj["catb_part"] = group.name
        if mat:
            obj.data.materials.append(mat)
        if obj.type == "MESH":
            for polygon in obj.data.polygons:
                polygon.use_smooth = True
            if subdivision:
                modifier = obj.modifiers.new("Blockout_Smooth", "SUBSURF")
                modifier.levels = subdivision
                modifier.render_levels = subdivision
            if bevel:
                modifier = obj.modifiers.new("Soft_Edges", "BEVEL")
                modifier.width = bevel
                modifier.segments = 3
        return obj


    def mesh(name, vertices, faces, group, mat, subdivision=0, bevel=0.0):
        data = bpy.data.meshes.new(name + "_Mesh")
        data.from_pydata(vertices, [], faces)
        data.update()
        obj = bpy.data.objects.new(PREFIX + name, data)
        return finish(obj, group, mat, subdivision, bevel)


    def ellipsoid(name, location, scale, group, mat, segments=24):
        bpy.ops.mesh.primitive_uv_sphere_add(segments=segments, ring_count=12, radius=1, location=location)
        obj = bpy.context.object
        obj.name = PREFIX + name
        for vertex in obj.data.vertices:
            vertex.co = Vector((vertex.co.x * scale[0], vertex.co.y * scale[1], vertex.co.z * scale[2]))
        return finish(obj, group, mat)


    def box(name, location, dimensions, group, mat, bevel=0.005):
        bpy.ops.mesh.primitive_cube_add(size=1, location=location)
        obj = bpy.context.object
        obj.name = PREFIX + name
        for vertex in obj.data.vertices:
            vertex.co = Vector(tuple(vertex.co[i] * dimensions[i] for i in range(3)))
        return finish(obj, group, mat, bevel=bevel)


    def line(name, points, group, mat, radius=0.002):
        data = bpy.data.curves.new(name + "_Curve", "CURVE")
        data.dimensions = "3D"
        data.resolution_u = 12
        data.bevel_depth = radius
        data.bevel_resolution = 2
        spline = data.splines.new("POLY")
        spline.points.add(len(points) - 1)
        for point, coordinate in zip(spline.points, points):
            point.co = (*coordinate, 1)
        obj = bpy.data.objects.new(PREFIX + name, data)
        return finish(obj, group, mat)


    def loft(name, rings, group, mat, subdivision=1, opening=0.0, shell=False):
        # Rings: height, half-width, half-depth, depth offset. An opening is a real
        # front seam rather than a painted jacket on the body.
        count = 32
        vertices = []
        for index, (z, rx, ry, cy) in enumerate(rings):
            width = opening[index] if isinstance(opening, (list, tuple)) else opening
            gap = math.asin(min(width / rx, 0.85)) if opening else 0
            for i in range(count):
                angle = -math.pi / 2 + gap + (2 * math.pi - 2 * gap) * i / (count - 1 if opening else count)
                vertices.append((rx * math.cos(angle), cy + ry * math.sin(angle), z))
        faces = []
        for j in range(len(rings) - 1):
            for i in range(count - 1 if opening else count):
                a, b = j * count + i, j * count + (i + 1) % count
                faces.append((a, b, b + count, a + count))
        if not shell and not opening:
            faces.extend((tuple(reversed(range(count))), tuple(range((len(rings) - 1) * count, len(rings) * count))))
        obj = mesh(name, vertices, faces, group, mat, subdivision)
        if shell:
            modifier = obj.modifiers.new("Garment_Thickness", "SOLIDIFY")
            modifier.thickness = 0.008
        return obj


    def tube(name, centers, radii, group, mat, subdivision=1, count=16):
        points = [Vector(p) for p in centers]
        vertices = []
        for i, (center, radius) in enumerate(zip(points, radii)):
            tangent = (points[min(i + 1, len(points) - 1)] - points[max(i - 1, 0)]).normalized()
            reference = Vector((0, 1, 0)) if abs(tangent.y) < 0.9 else Vector((1, 0, 0))
            u = tangent.cross(reference).normalized()
            v = tangent.cross(u).normalized()
            rx, ry = (radius, radius) if isinstance(radius, (int, float)) else radius
            for k in range(count):
                angle = 2 * math.pi * k / count
                vertices.append(tuple(center + rx * math.cos(angle) * u + ry * math.sin(angle) * v))
        faces = []
        for i in range(len(points) - 1):
            for k in range(count):
                a, b = i * count + k, i * count + (k + 1) % count
                faces.append((a, b, b + count, a + count))
        faces.extend((tuple(reversed(range(count))), tuple(range((len(points) - 1) * count, len(points) * count))))
        return mesh(name, vertices, faces, group, mat, subdivision)


    def unite(objects, name, mat, voxel=.0035):
        bpy.ops.object.select_all(action="DESELECT")
        for obj in objects:
            obj.select_set(True)
        bpy.context.view_layer.objects.active = objects[0]
        bpy.ops.object.convert(target="MESH")
        bpy.ops.object.join()
        obj = bpy.context.object
        obj.name = PREFIX + name
        obj.data.remesh_voxel_size = voxel
        bpy.ops.object.voxel_remesh()
        smooth = obj.modifiers.new("Volume_Transition", "SMOOTH")
        smooth.factor = .55
        smooth.iterations = 8
        bpy.ops.object.modifier_apply(modifier=smooth.name)
        obj.data.materials.clear()
        obj.data.materials.append(mat)
        for polygon in obj.data.polygons:
            polygon.material_index = 0
            polygon.use_smooth = True
        return obj


    # A single proportion body under both garment assemblies; dimensions in metres.
    loft("Body_Torso", [(0.735, .065, .05, 0), (.78, .112, .073, 0), (.85, .119, .07, 0),
         (.90, .098, .063, 0), (1.00, .124, .078, 0), (1.13, .161, .089, 0),
         (1.275, .178, .079, 0), (1.31, .115, .06, 0), (1.34, .045, .043, 0),
         (1.40, .043, .043, 0)], body, fur)
    for side, suffix in ((-1, "R"), (1, "L")):
        arm = [(side * .174, 0, 1.275), (side * .205, -.003, 1.235),
               (side * .272, -.012, 1.105), (side * .296, -.018, 1.05),
               (side * .335, -.025, .95), (side * .373, -.033, .835)]
        tube("Body_Arm_" + suffix, arm, [.052, .054, .043, .040, .039, .026], body, fur)
        leg = [(side * .066, 0, .80), (side * .078, 0, .71), (side * .085, -.006, .56),
               (side * .092, -.014, .445), (side * .098, 0, .29), (side * .102, .005, .12)]
        tube("Body_Leg_" + suffix, leg, [.066, .068, .057, .046, .044, .028], body, fur)
        ellipsoid("Body_Foot_" + suffix, (side * .102, -.045, .055), (.047, .105, .055), body, fur)
        palm = ellipsoid("Body_Palm_" + suffix, (side * .39, -.043, .80), (.032, .026, .05), body, ivory)
        palm.rotation_euler.y = side * .27
        for index, (offset, length) in enumerate(((-.021, .031), (-.007, .042), (.007, .040), (.021, .030))):
            if side == -1:
                grip_axis = Vector((.55, .08, .831)).normalized()
                center = Vector((-.39, -.043, .795)) + grip_axis * ((index - 1.5) * .012)
                front = Vector((0, -1, 0))
                across = grip_axis.cross(front).normalized()
                points = [center + front * (.017 * math.cos(a)) + across * (.017 * math.sin(a))
                          for a in (-1.4, -.6, .25, 1.0, 1.6)]
                tube("Body_Finger_" + suffix + str(index), points, [.0065] * len(points), body, ivory, 1, 12)
            else:
                ellipsoid("Body_Finger_" + suffix + str(index),
                          (side * .40 + offset, -.049, .752 - length / 4), (.009, .013, length / 2), body, ivory, 16)
        ellipsoid("Body_Thumb_" + suffix, (side * .371, -.058, .805), (.012, .017, .023), body, ivory, 16)

    # The reference-specific head is built as continuous feline surfaces.
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    import importlib
    import cat_b_head
    importlib.reload(cat_b_head)
    head_parts = cat_b_head.build_head(body, root, {
        "fur": fur, "ivory": ivory, "dark": dark, "iris": iris,
        "black": black, "eye_white": eye_white, "nose": nose}, prefix=PREFIX)

    tail_points = [Vector(p) for p in [(0, .066, .845), (-.05, .15, .72), (-.13, .25, .555),
                   (-.20, .35, .445), (-.24, .47, .405), (-.25, .56, .45)]]
    tail_length = sum((b - a).length for a, b in zip(tail_points, tail_points[1:]))
    tail_points = [tail_points[0] + (p - tail_points[0]) * .70 / tail_length for p in tail_points]
    tail = tube("Body_Tail", tail_points, [.033, .037, .035, .032, .025, .010], body, fur)
    tail.data.materials.append(ivory)
    for polygon in tail.data.polygons:
        if polygon.index >= (len(tail_points) - 3) * 16:
            polygon.material_index = 1

    # Shared lower body: changing the upper garment never duplicates these meshes.
    pants_parts = [loft("Pants_Hips", [(.735, .105, .072, 0), (.76, .130, .085, 0), (.81, .142, .088, .002), (.865, .125, .080, 0),
         (.915, .110, .074, 0)], common, pants)]
    for side, suffix in ((-1, "R"), (1, "L")):
        pants_parts.append(tube("Pants_Leg_" + suffix, [(side * .066, 0, .855), (side * .074, 0, .80), (side * .085, 0, .71),
             (side * .091, -.008, .56), (side * .092, -.019, .475), (side * .097, -.012, .43),
             (side * .098, 0, .33), (side * .102, .005, .19)], [.067, .084, .086, .066, .052, .048, .057, .036], common, pants))
        boot = loft("Boot_Shaft_" + suffix, [(.07, .044, .050, 0), (.13, .045, .046, .005),
             (.26, .046, .05, .004), (.325, .050, .052, 0), (.34, .052, .054, 0)], common, leather)
        boot.location.x = side * .102
        cuff = loft("Boot_Cuff_" + suffix, [(.309, .053, .055, 0), (.32, .056, .058, 0),
             (.35, .056, .058, 0), (.355, .052, .055, 0)], common, leather, shell=True)
        cuff.location.x = side * .102
        for vertex in cuff.data.vertices:
            vertex.co.z += .012 * vertex.co.y / .055
        foot = loft("Boot_Toe_" + suffix, [(.025, .052, .100, -.047), (.045, .060, .111, -.050),
             (.085, .055, .103, -.045), (.125, .044, .071, -.013), (.18, .041, .050, 0)], common, leather)
        foot.location.x = side * .102
        foot.location.z = -.012
        box("Boot_Sole_" + suffix, (side * .102, -.05, .015), (.124, .235, .030), common, sole, .011)
        box("Boot_Buckle_" + suffix, (side * .143, -.039, .237), (.019, .028, .026), common, gold, .004)
        tube("Glove_Wrist_" + suffix, [(side * .35, -.028, .895), (side * .374, -.034, .842),
             (side * .383, -.037, .820)], [.037, .033, .032], common, leather)
        ellipsoid("Glove_Palm_" + suffix, (side * .389, -.043, .798), (.035, .029, .044), common, leather)
    unite(pants_parts, "Pants_Common", pants)
    loft("Waist_Belt", [(.883, .119, .080, 0), (.896, .120, .081, 0), (.918, .116, .079, 0)], common, leather, shell=True)
    box("Belt_Buckle", (0, -.085, .902), (.050, .012, .035), common, gold, .004)
    box("Belt_Pouch", (.115, -.018, .850), (.061, .070, .091), common, leather, .012)

    for group, prefix, outer_mat, sleeve_mat in ((top01, "Top01", navy, navy),
                                                (top02, "Top02", olive, ivory)):
        shirt = loft(prefix + "_Shirt", [(.882, .109, .074, -.002), (.98, .119, .085, 0),
             (1.12, .153, .094, 0), (1.25, .184, .093, 0), (1.31, .123, .071, 0),
             (1.355, .052, .050, 0)], group, ivory, shell=True)
        if group == top01:
            for vertex in shirt.data.vertices:
                vertex.co.x *= .846
                vertex.co.y *= .846
        rings = [(.924 if group == top01 else .91, .126, .086, 0),
                 (.965, .119, .087, 0), (1.055, .137, .094, 0),
                 (1.175, .168, .105, 0), (1.275, .190, .098, 0),
                 (1.325, .117, .073, 0)]
        gaps = [.040, .030, .028, .037, .062, .045]
        garment = loft(prefix + "_Outer", rings, group, outer_mat,
                       opening=gaps, shell=True)
        sleeve_parts = []
        for side, suffix in ((-1, "R"), (1, "L")):
            sleeve_parts.append(ellipsoid(prefix + "_ShoulderJoin_" + suffix,
                (side * .173, 0, 1.26), (.061, .076, .065), group, sleeve_mat))
            sleeve_parts.append(tube(prefix + "_Sleeve_" + suffix,
                [(side * .170, 0, 1.275), (side * .207, -.004, 1.226),
                 (side * .268, -.012, 1.11), (side * .299, -.019, 1.050)],
                [.064, .063, .056, .053], group, sleeve_mat))
            tube(prefix + "_RolledCuff_" + suffix,
                [(side * .286, -.017, 1.084), (side * .301, -.020, 1.052),
                 (side * .310, -.022, 1.030)], [.063, .064, .056], group, ivory)
            edge = []
            for (z, rx, ry, cy), width in zip(rings, gaps):
                edge.append((side * width, cy - ry * math.sqrt(1 - (width / rx) ** 2) - .006, z))
            line(prefix + "_FrontEdge_" + suffix, edge, group,
                 gold if group == top01 else leather, .002)
        if group == top01:
            unite([garment] + sleeve_parts, "Top01_Outer", navy, .0025)
            for side, suffix in ((-1, "R"), (1, "L")):
                panel = [(side * .044, -.086, 1.240), (side * .093, -.059, 1.320),
                         (side * .068, -.024, 1.375), (side * .040, -.073, 1.300)]
                collar = mesh("Top01_Collar_" + suffix, panel, [(0, 1, 2, 3)], group, navy, bevel=.003)
                solid = collar.modifiers.new("Collar_Thickness", "SOLIDIFY")
                solid.thickness = .006
                line("Top01_CollarEdge_" + suffix, panel[:3], group, gold, .002)
            hem = [(rings[0][1] * math.cos(a), rings[0][2] * math.sin(a), rings[0][0])
                   for a in [-1.23 + i * (2 * math.pi - .68) / 50 for i in range(51)]]
            line("Top01_HemEdge", hem, group, gold, .0018)
        else:
            unite([shirt] + sleeve_parts, "Top02_Shirt", ivory, .0025)
            for z in (1.04, 1.11, 1.18):
                box("Top02_Fastener_" + str(z), (0, -.112, z), (.036, .009, .010), group, gold, .002)

    # A diagonal chest strap is one of the reference's large identifying shapes.
    strap_centers = [Vector((-.157 + .265 * t, -.115 + .012 * t, 1.29 - .38 * t))
                     for t in [i / 10 for i in range(11)]]
    tangent = (strap_centers[-1] - strap_centers[0]).normalized()
    across = tangent.cross(Vector((0, -1, 0))).normalized() * .018
    vertices = [tuple(point + offset) for point in strap_centers for offset in (-across, across)]
    strap = mesh("Chest_Strapping", vertices,
                 [(2 * i, 2 * i + 1, 2 * i + 3, 2 * i + 2) for i in range(10)], common, leather)
    solid = strap.modifiers.new("Strap_Thickness", "SOLIDIFY")
    solid.thickness = .006
    for side in (-1, 1):
        line("Strap_Edge_" + str(side), [tuple(p + side * across) for p in strap_centers], common, gold, .0009)
    buckle = box("Chest_Buckle", (-.035, -.125, 1.115), (.037, .009, .047), common, gold, .004)
    buckle.rotation_euler.y = -.59

    loft("Scarf_Neck", [(1.31, .067, .061, 0), (1.335, .073, .068, 0),
         (1.36, .060, .057, 0), (1.372, .052, .049, 0)], common, red, shell=True)
    scarf_front = mesh("Scarf_FrontFold", [(-.067, -.050, 1.354), (.064, -.050, 1.351),
        (.046, -.094, 1.290), (0, -.102, 1.278), (-.049, -.085, 1.305)], [(0, 1, 2, 3, 4)], common, red, bevel=.004)
    scarf_front.modifiers.new("Scarf_Thickness", "SOLIDIFY").thickness = .005
    line("Scarf_DrapeFold", [(-.055, -.068, 1.333), (0, -.103, 1.305), (.050, -.077, 1.327)], common, red, .003)
    for side in (-1, 1):
        vertices = [(side * .024, .048, 1.355), (side * .076, .045, 1.350),
                    (side * .101, .15, 1.28), (side * .064, .16, 1.29),
                    (side * .102, .25, 1.215), (side * .059, .22, 1.225)]
        cloth = mesh("Scarf_Tail_" + str(side), vertices, [(0, 1, 2, 3), (3, 2, 4, 5)], common, red, 1)
        cloth.modifiers.new("Cloth_Thickness", "SOLIDIFY").thickness = .005

    # The shoulder plate wraps down over the deltoid instead of forming a bowl.
    vertices, faces = [], []
    armor_rows = [(-.132, 1.282, .050), (-.173, 1.310, .079),
                  (-.225, 1.292, .097), (-.277, 1.235, .093), (-.288, 1.205, .073)]
    for x, z, depth in armor_rows:
        for i in range(13):
            angle = -math.pi / 2 + math.pi * i / 12
            vertices.append((x - .008, depth * math.sin(angle), z + .035 - .025 * math.sin(angle) ** 2))
    for j in range(4):
        for i in range(12):
            a = j * 13 + i
            faces.append((a, a + 1, a + 14, a + 13))
    shoulder = mesh("ShoulderArmor_R", vertices, faces, armor, steel)
    shoulder.modifiers.new("Armor_Thickness", "SOLIDIFY").thickness = .006
    bevel = shoulder.modifiers.new("Armor_Edge", "BEVEL")
    bevel.width = .003
    bevel.segments = 3
    boundary = vertices[:13] + [vertices[j * 13 + 12] for j in range(1, 5)] + list(reversed(vertices[-13:])) + [vertices[j * 13] for j in range(3, -1, -1)]
    line("ShoulderArmor_R_Rim", boundary, armor, gold, .0028)
    for index, position in enumerate(((-.174, -.070, 1.320), (-.278, -.079, 1.252))):
        ellipsoid("Shoulder_Rivet_" + str(index), position, (.005, .003, .005), armor, gold, 16)

    # Sword local -Z is blade direction; its center-line length is exactly 0.85 m.
    sword_root = bpy.data.objects.new(PREFIX + "Sword_Grip_R", None)
    weapon.objects.link(sword_root)
    sword_root.parent = root
    direction = Vector((-.55, -.08, -.831)).normalized()
    sword_root.location = Vector((-.39, -.043, .795)) + direction * .10
    sword_root.rotation_mode = "QUATERNION"
    normal = Vector((-.65, -.75, .50))
    normal = (normal - direction * normal.dot(direction)).normalized()
    z_axis = -direction
    y_axis = -normal
    x_axis = y_axis.cross(z_axis).normalized()
    sword_root.rotation_quaternion = Matrix((x_axis, z_axis.cross(x_axis), z_axis)).transposed().to_quaternion()
    blade = mesh("Sword_Blade", [(-.0275, 0, 0), (0, -.005, 0), (.0275, 0, 0), (0, .005, 0),
                 (-.020, 0, -.57), (0, -.004, -.57), (.020, 0, -.57), (0, .004, -.57), (0, 0, -.65)],
                 [(0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7),
                  (4, 5, 8), (5, 6, 8), (6, 7, 8), (7, 4, 8), (3, 2, 1, 0)], weapon, steel)
    guard = box("Sword_Guard", (0, 0, 0), (.15, .025, .024), weapon, gold, .007)
    grip = tube("Sword_Grip", [(0, 0, .012), (0, 0, .145), (0, 0, .165)], [.012, .012, .012], weapon, leather, 0)
    pommel = ellipsoid("Sword_Pommel", (0, 0, .182), (.019, .015, .018), weapon, gold, 16)
    for obj in (blade, guard, grip, pommel):
        obj.parent = sword_root

    # Camera, lights and guides are separate from the reusable character hierarchy.
    def camera(name, location, target=(0, 0, .88), scale=2.18):
        data = bpy.data.cameras.new(name)
        obj = bpy.data.objects.new(PREFIX + name, data)
        stage.objects.link(obj)
        obj.location = location
        obj.rotation_euler = (Vector(target) - obj.location).to_track_quat("-Z", "Y").to_euler()
        data.type = "ORTHO"
        data.ortho_scale = scale
        data.lens = 60
        data.clip_end = 1000
        return obj


    camera("CatB_Camera_Front", (0, -5, .88))
    camera("CatB_Camera_Profile_R", (-5, 0, .88))
    camera("CatB_Camera_Back", (0, 5, .88))
    scene.camera = camera("CatB_Camera_ThreeQuarter", (-7.5, -18.0, 1.39), scale=2.27)
    floor = box("Presentation_Ground", (0, 0, -.025), (300, 300, .045), stage, ground, .005)
    for polygon in floor.data.polygons:
        polygon.use_smooth = False
    for name, position, power, size in (("Key", (-3, -4, 5), 500, 3.5),
                                         ("Fill", (3, -2, 3), 250, 3), ("Rim", (1, 3, 4), 550, 2.5)):
        data = bpy.data.lights.new("CatB_" + name, "AREA")
        data.energy = power
        data.shape = "DISK"
        data.size = size
        obj = bpy.data.objects.new("CatB_" + name, data)
        stage.objects.link(obj)
        obj.location = position
        obj.rotation_euler = (Vector((0, 0, .9)) - obj.location).to_track_quat("-Z", "Y").to_euler()
    world = bpy.data.worlds.new(PREFIX + "Studio_World")
    world.use_nodes = True
    background = next(node for node in world.node_tree.nodes if node.type == "BACKGROUND")
    background.inputs["Color"].default_value = (.80, .78, .75, 1)
    background.inputs["Strength"].default_value = 1.0
    scene.world = world
    scene.render.resolution_x = 900
    scene.render.resolution_y = 1000
    scene.render.resolution_percentage = 100
    scene.render.image_settings.file_format = "PNG"
    scene.render.film_transparent = False
    scene.view_settings.view_transform = "AgX"
    scene.render.fps = 60

    line("Guide_174cm", [(.62, .20, 0), (.62, .20, 1.74)], guides, gold, .001)
    for z in (0, .90, 1.60, 1.74):
        line("Guide_Height_" + str(z), [(.59, .20, z), (.65, .20, z)], guides, gold, .001)
    for angle in (0, math.pi / 2):
        points = []
        for i in range(65):
            theta = 2 * math.pi * i / 64
            x = .34 * math.cos(theta)
            z = (.88 + .54 * (1 if math.sin(theta) >= 0 else -1)) + .34 * math.sin(theta)
            points.append((x * math.cos(angle), x * math.sin(angle), z))
        line("Guide_Capsule_" + str(angle), points, guides, steel, .001)
    guides.hide_render = True
    guides.hide_viewport = True


    def wardrobe(top, shoulder_enabled):
        # Layer exclusion changes visibility without touching shared base objects.
        layer = bpy.context.view_layer.layer_collection.children[model.name]
        layer.children[top01.name].exclude = top != 1
        layer.children[top02.name].exclude = top != 2
        layer.children[armor.name].exclude = not shoulder_enabled
        bpy.context.view_layer.update()


    wardrobe(1, True)
    root["wardrobe_help"] = "Toggle the Top_01/Top_02 layer exclusions; only one top visible. ShoulderArmor_R is independent."
    root["top_01_collection"] = top01.name
    root["top_02_collection"] = top02.name
    root["shoulder_collection"] = armor.name
    root["dimensions_target_m"] = [1.74, 1.60, .70, .85]
    scene["catb_stage"] = "M1 proportion blockout, unrigged"
    scene["authoring_script"] = "tools/build_cat_b_blockout.py"
    scene["catb_revision"] = 2
    scene["catb_prefix"] = PREFIX

    for name, objects in original_scenes.items():
        current = {obj.name: (obj.type, tuple(tuple(row) for row in obj.matrix_world))
                   for obj in bpy.data.scenes[name].objects}
        assert current == objects, "Original scene objects changed: " + name
    assert bpy.data.filepath == original_file, "Original file path changed."

    # Return the user's console area to a native 3D view; no keyboard/mouse control.
    areas = [area for area in bpy.context.screen.areas if area.type == "VIEW_3D"]
    if not areas:
        consoles = [area for area in bpy.context.screen.areas if area.type == "CONSOLE"]
        if consoles:
            area = max(consoles, key=lambda item: item.width * item.height)
            area.type = "VIEW_3D"
            areas = [area]
    for area in areas:
        space = area.spaces.active
        space.shading.type = "SOLID"
        space.shading.color_type = "MATERIAL"
        space.shading.show_cavity = True
        space.region_3d.view_location = Vector((0, 0, .88))
        space.region_3d.view_distance = 2.85
        space.region_3d.view_rotation = scene.camera.rotation_euler.to_quaternion()
        space.region_3d.view_perspective = "ORTHO"
    bpy.ops.object.select_all(action="DESELECT")
    root.select_set(True)
    bpy.context.view_layer.objects.active = root

    SOURCE.mkdir(parents=True, exist_ok=True)
    bpy.data.libraries.write(str(OUTPUT), {scene}, path_remap="RELATIVE", fake_user=True, compress=True)
    assert OUTPUT.is_file() and OUTPUT.stat().st_size > 10000
    report = {
        "stage": "M1 revision 2 visual correction", "revision": 2, "prefix": PREFIX, "scene": scene.name, "blend": str(OUTPUT.relative_to(ROOT)),
        "blender": bpy.app.version_string, "engine": scene.render.engine,
        "original_file_path": original_file, "original_scenes_preserved": list(original_scenes),
        "original_objects_preserved": True, "only_project_scene_written": True,
        "object_count": len(scene.objects), "mesh_count": sum(obj.type == "MESH" for obj in scene.objects),
        "collections": [group.name for group in model.children],
        "tail_centerline_length_m": sum((b - a).length for a, b in zip(tail_points, tail_points[1:])),
        "sword_centerline_length_m": .85, "head_source_z_m": [1.37, 1.61], "ear_tip_source_z_m": 1.74,
        "waist_center_z_m": .90, "rig_created": False, "animations_created": False,
        "ue_imported": False, "default_top": 1, "default_shoulder_enabled": True,
    }
    MANIFEST.parent.mkdir(parents=True, exist_ok=True)
    MANIFEST.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    print("CATB_M1_CREATED " + json.dumps(report, ensure_ascii=False))
