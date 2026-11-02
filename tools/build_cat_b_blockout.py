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
from mathutils import Quaternion, Vector


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / "Content/SlayTheSpireDemo/Metroidvania/Characters/CatB/Source"
OUTPUT = SOURCE / "CatB_M1_Blockout.blend"
MANIFEST = ROOT / "docs/references/metroidvania/cat-b/m1-blockout/measurements.json"
SCENE_NAME = "CatB_M1_Blockout"
if "--finalize-library" in sys.argv:
    assert bpy.app.background, "Finalize only in an isolated background process."
    assert set(bpy.data.scenes.keys()) == {SCENE_NAME}, "Refuse to save unrelated scenes."
    assert Path(bpy.data.filepath).resolve() == OUTPUT.resolve(), "Unexpected source file."
    project_scene = bpy.data.scenes[SCENE_NAME]
    assert project_scene.get("catb_stage") == "M1 proportion blockout, unrigged"
    for name in ("03_Top_01_Jacket", "04_Top_02_Vest", "05_ShoulderArmor_R_Detachable"):
        bpy.data.collections[name].hide_render = False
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
        result = bpy.data.collections.new(name)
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
    root = bpy.data.objects.new("CatB_Root", None)
    model.objects.link(root)
    root.empty_display_type = "PLAIN_AXES"
    root.empty_display_size = 0.12
    root["stage"] = "M1 static proportion blockout"
    root["front_axis"] = "-Y"


    def material(name, color, roughness=0.65, metallic=0.0):
        rgb = tuple(int(color[i:i + 2], 16) / 255 for i in (0, 2, 4))
        linear = tuple(v / 12.92 if v <= 0.04045 else ((v + 0.055) / 1.055) ** 2.4 for v in rgb)
        mat = bpy.data.materials.new("CatB_" + name)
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
    ground = material("Ground", "D6D3D1")


    def finish(obj, group, mat=None, subdivision=0, bevel=0.0):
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
        obj = bpy.data.objects.new(name, data)
        return finish(obj, group, mat, subdivision, bevel)


    def ellipsoid(name, location, scale, group, mat, segments=24):
        bpy.ops.mesh.primitive_uv_sphere_add(segments=segments, ring_count=12, radius=1, location=location)
        obj = bpy.context.object
        obj.name = name
        for vertex in obj.data.vertices:
            vertex.co = Vector((vertex.co.x * scale[0], vertex.co.y * scale[1], vertex.co.z * scale[2]))
        return finish(obj, group, mat)


    def box(name, location, dimensions, group, mat, bevel=0.005):
        bpy.ops.mesh.primitive_cube_add(size=1, location=location)
        obj = bpy.context.object
        obj.name = name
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
        obj = bpy.data.objects.new(name, data)
        return finish(obj, group, mat)


    def loft(name, rings, group, mat, subdivision=1, opening=0.0, shell=False):
        # Rings: height, half-width, half-depth, depth offset. An opening is a real
        # front seam rather than a painted jacket on the body.
        count = 32
        vertices = []
        for z, rx, ry, cy in rings:
            gap = math.asin(min(opening / rx, 0.85)) if opening else 0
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
            modifier.thickness = 0.003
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


    # A single proportion body under both garment assemblies; dimensions in metres.
    loft("Body_Torso", [(0.735, .065, .05, 0), (.78, .112, .073, 0), (.85, .119, .07, 0),
         (.90, .098, .063, 0), (1.00, .124, .078, 0), (1.13, .161, .089, 0),
         (1.22, .178, .079, 0), (1.265, .115, .06, 0), (1.30, .045, .043, 0),
         (1.36, .043, .043, 0)], body, fur)
    head = loft("Body_Head", [(1.32, .035, .039, -.028), (1.34, .072, .072, -.022),
         (1.37, .103, .087, -.008), (1.415, .123, .101, .004), (1.465, .128, .102, .011),
         (1.515, .120, .094, .017), (1.555, .101, .080, .021), (1.585, .068, .056, .023),
         (1.600, .020, .019, .023)], body, fur, subdivision=2)

    for side, suffix in ((-1, "R"), (1, "L")):
        arm = [(side * .174, 0, 1.225), (side * .205, -.003, 1.19),
               (side * .272, -.012, 1.065), (side * .296, -.018, 1.02),
               (side * .335, -.025, .93), (side * .373, -.033, .835)]
        tube("Body_Arm_" + suffix, arm, [.052, .054, .043, .040, .039, .026], body, fur)
        leg = [(side * .066, 0, .80), (side * .078, 0, .71), (side * .085, -.006, .56),
               (side * .092, -.014, .445), (side * .098, 0, .29), (side * .102, .005, .12)]
        tube("Body_Leg_" + suffix, leg, [.066, .068, .057, .046, .044, .028], body, fur)
        ellipsoid("Body_Foot_" + suffix, (side * .102, -.045, .055), (.047, .105, .055), body, fur)
        palm = ellipsoid("Body_Palm_" + suffix, (side * .39, -.043, .80), (.032, .026, .05), body, ivory)
        palm.rotation_euler.y = side * .27
        for index, (offset, length) in enumerate(((-.021, .031), (-.007, .042), (.007, .040), (.021, .030))):
            ellipsoid("Body_Finger_" + suffix + str(index),
                      (side * .40 + offset, -.049, .752 - length / 4), (.009, .013, length / 2), body, ivory, 16)
        ellipsoid("Body_Thumb_" + suffix, (side * .365, -.063, .795), (.013, .018, .031), body, ivory, 16)

        # The face is constructed from a cat cranium, muzzle, almond eyes and ears.
        cheek = ellipsoid("Face_Cheek_" + suffix, (side * .065, -.062, 1.402), (.055, .033, .031), body, ivory)
        ellipsoid("Face_Muzzle_" + suffix, (side * .023, -.105, 1.405), (.029, .033, .021), body, ivory)
        ear_outline = [(side * .033, -.034, 1.566), (side * .057, -.030, 1.628),
                       (side * .107, -.015, 1.740), (side * .151, -.009, 1.599),
                       (side * .128, -.018, 1.550)]
        back = [(x, y + .042, z - .004) for x, y, z in ear_outline]
        mesh("Ear_" + suffix, ear_outline + back,
             [(0, 1, 2, 3, 4), (9, 8, 7, 6, 5)] + [(i, (i + 1) % 5, (i + 1) % 5 + 5, i + 5) for i in range(5)],
             body, dark, bevel=.002)
        mesh("Ear_Inner_" + suffix, [(side * .064, -.037, 1.583), (side * .111, -.024, 1.712),
             (side * .127, -.021, 1.604)], [(0, 1, 2)], body, nose)
        for index, z in enumerate((1.442, 1.465)):
            mesh("Face_Stripe_" + suffix + str(index),
                 [(side * .092, -.083, z + .007), (side * .124, -.036, z - .002),
                  (side * .111, -.064, z - .011)], [(0, 1, 2)], body, dark)

        def face_surface_y(x):
            return .014 - .099 * math.sqrt(max(.01, 1 - (x / .126) ** 2))
        cx, cz = side * .063, 1.489
        cy = face_surface_y(cx)
        def eye_patch(name, rx, rz, depth, mat):
            vertices = [(cx, cy + depth - .008, cz)]
            for i in range(40):
                angle = 2 * math.pi * i / 40
                u, v = rx * math.cos(angle), rz * math.sin(angle)
                vertices.append((cx + u, face_surface_y(cx + u) + depth,
                                 cz + v + side * .12 * u))
            return mesh(name + suffix, vertices, [(0, i + 1, (i + 1) % 40 + 1) for i in range(40)], body, mat)
        eye_patch("Eye_Rim_", .044, .022, -.001, dark)
        eye_patch("Eye_White_", .039, .018, -.003, eye_white)
        normal = Vector((side * .46, -.888, 0)).normalized()
        eye_center = Vector((cx, cy - .010, cz))
        for eye_name, position, scale, mat in (("Eye_Iris_", eye_center + normal * .002, (.015, .0025, .017), iris),
                ("Eye_Pupil_", eye_center + normal * .005, (.0038, .0015, .014), black),
                ("Eye_Highlight_", eye_center + normal * .007 + Vector((-.004, 0, .006)), (.0035, .0015, .0035), eye_white)):
            eye = ellipsoid(eye_name + suffix, position, scale, body, mat, 20)
            eye.rotation_euler.z = side * .48
        line("Face_Brow_" + suffix, [(cx - .038, face_surface_y(cx - .038) - .006, cz + .028),
             (cx, cy - .010, cz + .032), (cx + .035, face_surface_y(cx + .035) - .006, cz + .030)], body, dark, .004)
        for index, z in enumerate((1.407, 1.437)):
            mesh("Cheek_Tuft_" + suffix + str(index), [(side * .094, -.049, z + .012),
                 (side * .145, -.007, z), (side * .109, -.035, z - .016),
                 (side * .105, -.004, z)], [(0, 1, 2), (0, 3, 1), (1, 3, 2), (0, 2, 3)], body, fur, bevel=.001)

    ellipsoid("Face_Chin", (0, -.074, 1.365), (.049, .030, .023), body, ivory)
    mesh("Face_Nose", [(-.013, -.139, 1.424), (.013, -.139, 1.424), (0, -.146, 1.409),
         (0, -.132, 1.420)], [(0, 1, 2), (0, 3, 1), (0, 2, 3), (1, 3, 2)], body, nose, bevel=.002)
    line("Face_Mouth", [(0, -.143, 1.411), (0, -.142, 1.398), (-.013, -.139, 1.394),
         (-.023, -.132, 1.399)], body, dark, .0017)
    line("Face_Mouth_R", [(0, -.142, 1.398), (.013, -.139, 1.394), (.023, -.132, 1.399)], body, dark, .0017)
    for index, (x, z) in enumerate(((-.035, 1.558), (0, 1.570), (.035, 1.558))):
        ellipsoid("Forehead_Tuft_" + str(index), (x, -.020, z), (.032, .045, .029), body, dark)

    # Broad cheeks and ear roots carry the feline silhouette at gameplay distance.
    for obj in body.objects:
        if obj.name.startswith(("Body_Head", "Face_", "Ear_", "Eye_", "Forehead_", "Cheek_")):
            obj.location.x *= 1.10
            if obj.type == "MESH":
                for vertex in obj.data.vertices:
                    vertex.co.x *= 1.10
            elif obj.type == "CURVE":
                for spline in obj.data.splines:
                    for point in spline.points:
                        point.co.x *= 1.10

    # Union the cranium and muzzle volumes so the blockout has one continuous face.
    face_names = {"Body_Head", "Face_Cheek_R", "Face_Cheek_L", "Face_Muzzle_R", "Face_Muzzle_L", "Face_Chin"}
    bpy.ops.object.select_all(action="DESELECT")
    for obj in body.objects:
        obj.select_set(obj.name in face_names)
    bpy.context.view_layer.objects.active = head
    bpy.ops.object.convert(target="MESH")
    bpy.ops.object.join()
    head = bpy.context.object
    head.name = "Body_Head"
    head.data.remesh_voxel_size = .0035
    bpy.ops.object.voxel_remesh()
    modifier = head.modifiers.new("Blockout_Face_Blend", "SMOOTH")
    modifier.factor = .65
    modifier.iterations = 3
    bpy.ops.object.modifier_apply(modifier=modifier.name)
    head.data.materials.clear()
    head.data.materials.append(fur)
    head.data.materials.append(ivory)
    for polygon in head.data.polygons:
        center = sum((head.data.vertices[i].co for i in polygon.vertices), Vector()) / len(polygon.vertices)
        polygon.material_index = int(1.335 < center.z < 1.427 and center.y < -.050)
        polygon.use_smooth = True

    tail_points = [Vector(p) for p in [(0, .066, .845), (0, .18, .795), (0, .31, .66),
                   (0, .44, .555), (0, .56, .50), (0, .66, .54)]]
    tail_length = sum((b - a).length for a, b in zip(tail_points, tail_points[1:]))
    tail_points = [tail_points[0] + (p - tail_points[0]) * .70 / tail_length for p in tail_points]
    tail = tube("Body_Tail", tail_points, [.033, .037, .035, .032, .025, .010], body, fur)
    tail.data.materials.append(ivory)
    for polygon in tail.data.polygons:
        if polygon.index >= (len(tail_points) - 3) * 16:
            polygon.material_index = 1

    # Shared lower body: changing the upper garment never duplicates these meshes.
    loft("Pants_Hips", [(.735, .105, .072, 0), (.76, .120, .080, 0), (.81, .13, .083, .002), (.865, .125, .080, 0),
         (.915, .110, .074, 0)], common, pants)
    for side, suffix in ((-1, "R"), (1, "L")):
        tube("Pants_Leg_" + suffix, [(side * .066, 0, .855), (side * .069, 0, .80), (side * .080, 0, .71),
             (side * .085, -.006, .56), (side * .092, -.014, .445),
             (side * .098, 0, .30), (side * .102, .005, .19)], [.067, .074, .076, .065, .049, .05, .036], common, pants)
        boot = loft("Boot_Shaft_" + suffix, [(.07, .044, .050, 0), (.13, .045, .046, .005),
             (.26, .046, .05, .004), (.325, .050, .052, 0), (.34, .052, .054, 0)], common, leather)
        boot.location.x = side * .102
        cuff = loft("Boot_Cuff_" + suffix, [(.309, .053, .055, 0), (.32, .056, .058, 0),
             (.35, .056, .058, 0), (.355, .052, .055, 0)], common, leather, shell=True)
        cuff.location.x = side * .102
        foot = loft("Boot_Toe_" + suffix, [(.025, .052, .100, -.047), (.045, .060, .111, -.050),
             (.095, .055, .108, -.045), (.14, .044, .065, -.006), (.18, .041, .050, 0)], common, leather)
        foot.location.x = side * .102
        box("Boot_Sole_" + suffix, (side * .102, -.05, .015), (.124, .235, .030), common, sole, .011)
        box("Boot_Buckle_" + suffix, (side * .143, -.039, .237), (.019, .028, .026), common, gold, .004)
        tube("Glove_Wrist_" + suffix, [(side * .35, -.028, .895), (side * .374, -.034, .842),
             (side * .383, -.037, .820)], [.037, .033, .032], common, leather)
        ellipsoid("Glove_Palm_" + suffix, (side * .389, -.043, .798), (.035, .029, .044), common, leather)
    loft("Waist_Belt", [(.883, .119, .080, 0), (.896, .120, .081, 0), (.918, .116, .079, 0)], common, leather, shell=True)
    box("Belt_Buckle", (0, -.085, .902), (.050, .012, .035), common, gold, .004)
    box("Belt_Pouch", (.115, -.018, .850), (.061, .070, .091), common, leather, .012)

    for group, prefix, outer_mat, sleeve_mat, gap in ((top01, "Top01", navy, navy, .035),
                                                    (top02, "Top02", olive, ivory, .043)):
        loft(prefix + "_Shirt", [(.885, .107, .071, -.002), (1.02, .132, .085, 0),
             (1.13, .170, .095, 0), (1.225, .185, .085, 0), (1.26, .118, .063, 0),
             (1.285, .050, .048, 0)], group, ivory, shell=True)
        garment = loft(prefix + "_Outer", [(.94 if group == top01 else .91, .120, .079, 0), (.97, .122, .084, 0),
             (1.055, .146, .093, 0), (1.15, .179, .100, 0), (1.23, .190, .090, 0),
             (1.265, .115, .069, 0)], group, outer_mat, opening=gap, shell=True)
        if group == top01:
            loft("Top01_Collar", [(1.257, .077, .059, 0), (1.275, .067, .055, 0),
                 (1.317, .064, .053, 0)], group, navy, opening=.025, shell=True)
        for side, suffix in ((-1, "R"), (1, "L")):
            ellipsoid(prefix + "_ShoulderJoin_" + suffix, (side * .174, 0, 1.215), (.063, .073, .066), group, sleeve_mat)
            sleeve = tube(prefix + "_Sleeve_" + suffix,
                 [(side * .174, 0, 1.224), (side * .209, -.004, 1.185),
                  (side * .269, -.012, 1.075), (side * .299, -.019, 1.015)],
                 [.063, .063, .053, .050], group, sleeve_mat)
            tube(prefix + "_RolledCuff_" + suffix, [(side * .291, -.017, 1.038),
                 (side * .302, -.019, 1.013), (side * .307, -.020, 1.002)], [.057, .057, .053], group, ivory)
            seam = [(side * gap, -.080, .921), (side * gap, -.098, 1.06),
                    (side * gap, -.101, 1.15), (side * gap, -.062, 1.26)]
            line(prefix + "_FrontEdge_" + suffix, seam, group, gold if group == top01 else leather, .0018)
        if group == top02:
            for z in (1.03, 1.10, 1.17):
                box("Top02_Fastener_" + str(z), (0, -.105, z), (.045, .009, .012), group, gold, .002)

    loft("Scarf_Neck", [(1.285, .066, .057, 0), (1.30, .070, .063, 0),
         (1.33, .061, .055, 0), (1.34, .055, .051, 0)], common, red, shell=True)
    for side in (-1, 1):
        cloth = mesh("Scarf_Tail_" + str(side), [(side * .03, .040, 1.325),
             (side * .078, .14, 1.258), (side * .075, .22, 1.195),
             (side * .040, .195, 1.210), (side * .025, .10, 1.265)], [(0, 1, 2, 3, 4)], common, red, bevel=.003)
        solid = cloth.modifiers.new("Cloth_Thickness", "SOLIDIFY")
        solid.thickness = .004

    # A separate removable shoulder cap, on the sword-hand shoulder.
    vertices, faces = [], []
    for j in range(7):
        phi = .04 + 1.27 * j / 6
        for i in range(32):
            a = 2 * math.pi * i / 32
            vertices.append((-.205 + .085 * math.sin(phi) * math.cos(a),
                             .100 * math.sin(phi) * math.sin(a), 1.205 + .085 * math.cos(phi)))
    for j in range(6):
        for i in range(32):
            a, b = j * 32 + i, j * 32 + (i + 1) % 32
            faces.append((a, a + 32, b + 32, b))
    shoulder = mesh("ShoulderArmor_R", vertices, faces, armor, steel)
    solid = shoulder.modifiers.new("Armor_Thickness", "SOLIDIFY")
    solid.thickness = .005
    line("ShoulderArmor_R_Rim", [(x, y, z) for x, y, z in vertices[-32:]] + [vertices[-32]], armor, gold, .003)

    # Sword local -Z is blade direction; its center-line length is exactly 0.85 m.
    sword_root = bpy.data.objects.new("Sword_Grip_R", None)
    weapon.objects.link(sword_root)
    sword_root.parent = root
    direction = Vector((-.55, -.08, -.831)).normalized()
    sword_root.location = Vector((-.39, -.043, .795)) + direction * .10
    sword_root.rotation_mode = "QUATERNION"
    sword_root.rotation_quaternion = Vector((0, 0, -1)).rotation_difference(direction) @ Quaternion((0, 0, 1), math.radians(35))
    blade = mesh("Sword_Blade", [(-.0225, 0, 0), (0, -.005, 0), (.0225, 0, 0), (0, .005, 0),
                 (-.014, 0, -.57), (0, -.004, -.57), (.014, 0, -.57), (0, .004, -.57), (0, 0, -.65)],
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
        obj = bpy.data.objects.new(name, data)
        stage.objects.link(obj)
        obj.location = location
        obj.rotation_euler = (Vector(target) - obj.location).to_track_quat("-Z", "Y").to_euler()
        data.type = "ORTHO"
        data.ortho_scale = scale
        data.lens = 60
        return obj


    camera("CatB_Camera_Front", (0, -5, .88))
    camera("CatB_Camera_Profile_R", (-5, 0, .88))
    camera("CatB_Camera_Back", (0, 5, .88))
    scene.camera = camera("CatB_Camera_ThreeQuarter", (-3.4, -5.5, 2.65), scale=2.27)
    box("Presentation_Ground", (0, 0, -.025), (3.5, 3.5, .045), stage, ground, .005)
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
    world = bpy.data.worlds.new("CatB_Studio_World")
    world.use_nodes = True
    background = next(node for node in world.node_tree.nodes if node.type == "BACKGROUND")
    background.inputs["Color"].default_value = (.55, .55, .55, 1)
    background.inputs["Strength"].default_value = .45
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
        "stage": "M1 static proportion blockout", "scene": scene.name, "blend": str(OUTPUT.relative_to(ROOT)),
        "blender": bpy.app.version_string, "engine": scene.render.engine,
        "original_file_path": original_file, "original_scenes_preserved": list(original_scenes),
        "original_objects_preserved": True, "only_project_scene_written": True,
        "object_count": len(scene.objects), "mesh_count": sum(obj.type == "MESH" for obj in scene.objects),
        "collections": [group.name for group in model.children],
        "tail_centerline_length_m": sum((b - a).length for a, b in zip(tail_points, tail_points[1:])),
        "sword_centerline_length_m": .85, "head_source_z_m": [1.32, 1.60], "ear_tip_source_z_m": 1.74,
        "waist_center_z_m": .90, "rig_created": False, "animations_created": False,
        "ue_imported": False, "default_top": 1, "default_shoulder_enabled": True,
    }
    MANIFEST.parent.mkdir(parents=True, exist_ok=True)
    MANIFEST.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding="utf-8")
    print("CATB_M1_CREATED " + json.dumps(report, ensure_ascii=False))
