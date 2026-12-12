"""B-cat head in metres, facing -Y. Import and call build_head from the model builder.

Only creates meshes/curves in the supplied collection; does not touch the scene,
selection, existing objects, materials, lights, cameras, files or Blender prefs.
The cranium, cheeks, jaw and short muzzle are one continuous painted surface.
Final visible head domain is Z 1.37--1.61; broad ears end at 1.74. The profile
below is an authoring coordinate system, fitted together with all facial parts
at the end so eye sockets, markings, nose and mouth cannot drift apart.
"""

import math

import bpy
import bmesh
from mathutils import Vector


# z, half width, front depth, back depth, centre Y. Cheek wedges reach +/- .155.
_PROFILE = (
    (1.310, .023, .029, .028, .008),
    (1.330, .053, .054, .050, .008),
    (1.355, .090, .075, .069, .009),
    (1.385, .117, .087, .087, .010),
    (1.425, .139, .095, .100, .011),
    (1.465, .148, .100, .105, .012),
    (1.505, .135, .103, .106, .014),
    (1.545, .123, .100, .102, .016),
    (1.575, .102, .086, .090, .018),
    (1.592, .063, .053, .059, .020),
    (1.600, .008, .008, .008, .021),
)


def _profile_tangent(index, column):
    """Monotone cubic Hermite tangent; actual extrema alone get a zero slope."""
    if index in (0, len(_PROFILE) - 1):
        points = _PROFILE[:3] if index == 0 else tuple(reversed(_PROFILE[-3:]))
        a, b, c = points
        h0, h1 = b[0] - a[0], c[0] - b[0]
        d0, d1 = (b[column] - a[column]) / h0, (c[column] - b[column]) / h1
        tangent = ((2 * h0 + h1) * d0 - h0 * d1) / (h0 + h1)
        if tangent * d0 <= 0:
            return 0.0
        return math.copysign(min(abs(tangent), 3 * abs(d0)), d0)
    a, b, c = _PROFILE[index - 1:index + 2]
    h0, h1 = b[0] - a[0], c[0] - b[0]
    d0, d1 = (b[column] - a[column]) / h0, (c[column] - b[column]) / h1
    if d0 * d1 <= 0:
        return 0.0
    w0, w1 = 2 * h1 + h0, h1 + 2 * h0
    return (w0 + w1) / (w0 / d0 + w1 / d1)


_PROFILE_TANGENTS = tuple(tuple(_profile_tangent(i, k) for k in range(1, 5))
                          for i in range(len(_PROFILE)))


def _profile(z):
    """C1-continuous silhouette, without the horizontal shelves of smoothstep."""
    z = min(_PROFILE[-1][0], max(_PROFILE[0][0], z))
    for index in range(len(_PROFILE) - 1):
        a, b = _PROFILE[index:index + 2]
        if z <= b[0]:
            t = (z - a[0]) / (b[0] - a[0])
            span = b[0] - a[0]
            h00, h10 = 2 * t ** 3 - 3 * t * t + 1, t ** 3 - 2 * t * t + t
            h01, h11 = -2 * t ** 3 + 3 * t * t, t ** 3 - t * t
            result = []
            for k in range(1, 5):
                value = (h00 * a[k] + h10 * span * _PROFILE_TANGENTS[index][k - 1]
                         + h01 * b[k] + h11 * span * _PROFILE_TANGENTS[index + 1][k - 1])
                result.append(min(max(a[k], b[k]), max(min(a[k], b[k]), value)))
            return tuple(result)
    return _PROFILE[-1][1:]


def _front_y(x, z):
    """The same curved face is used for the head, eyes, markings and mouth."""
    width, depth, _back, centre = _profile(z)
    q = min(1.0, abs(x) / max(.001, width))
    y = centre - depth * (1.0 - q ** 3) ** (1.0 / 3.0)
    # One broad, short muzzle shelf, not two spherical whisker pads.
    y -= .034 * math.exp(-((x / .068) ** 4) - (((z - 1.419) / .037) ** 4))
    # Shallow socket recesses and a soft bridge; eyes remain embedded in this face.
    for side in (-1, 1):
        y += .005 * math.exp(-(((x - side * .070) / .042) ** 2)
                            - (((z - 1.497) / .026) ** 2))
    return y


def _bezier(points, steps=24):
    points = [Vector(point) for point in points]
    result = []
    for index in range(steps + 1):
        t = index / steps
        result.append(points[0] * (1 - t) ** 3 + points[1] * (3 * (1 - t) ** 2 * t)
                      + points[2] * (3 * (1 - t) * t * t) + points[3] * t ** 3)
    return result


def _inside(point, polygon):
    x, z = point
    hit = False
    previous = polygon[-1]
    for current in polygon:
        ax, az = previous
        bx, bz = current
        if (az > z) != (bz > z) and x < (bx - ax) * (z - az) / (bz - az) + ax:
            hit = not hit
        previous = current
    return hit


def build_head(collection, parent, palette, prefix="CatB2_"):
    """Return head/ears/eyes/nose/tufts/objects/names for the caller's assembly.

    palette requires existing fur, ivory, dark, iris, black, eye_white and nose
    materials. Coordinates are local to parent, using the model's standing Z.
    No operators or global scene/context state are used.
    """
    required = ("fur", "ivory", "dark", "iris", "black", "eye_white", "nose")
    missing = [key for key in required if key not in palette]
    if missing:
        raise ValueError("B-cat head is missing palette entries: " + ", ".join(missing))
    created, ears, eyes, tufts = [], [], [], []

    def mesh(label, vertices, faces, material, smooth=True, slots=()):
        data = bpy.data.meshes.new(prefix + label + "_Mesh")
        data.from_pydata(vertices, [], faces)
        data.update()
        data.materials.append(material)
        for extra in slots:
            data.materials.append(extra)
        bm = bmesh.new()
        bm.from_mesh(data)
        bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
        bm.to_mesh(data)
        bm.free()
        data.update()
        for polygon in data.polygons:
            polygon.use_smooth = smooth
        obj = bpy.data.objects.new(prefix + label, data)
        collection.objects.link(obj)
        obj.parent = parent
        created.append(obj)
        return obj

    def patch(label, boundary, material, offset=.0015, side=1, rings=5):
        """A filled face-conforming patch, not a flat card or protruding eyeball."""
        boundary = [Vector(point) for point in boundary]
        centre = sum(boundary, Vector((0.0, 0.0))) / len(boundary)
        vertices = [(side * centre.x, _front_y(side * centre.x, centre.y) - offset, centre.y)]
        for ring in range(1, rings + 1):
            weight = ring / rings
            for point in boundary:
                p = centre.lerp(point, weight)
                x = side * p.x
                vertices.append((x, _front_y(x, p.y) - offset, p.y))
        count = len(boundary)
        faces = [(0, 1 + i, 1 + (i + 1) % count) for i in range(count)]
        for ring in range(rings - 1):
            a = 1 + ring * count
            b = a + count
            for i in range(count):
                j = (i + 1) % count
                faces.append((a + i, b + i, b + j, a + j))
        if side < 0:
            faces = [tuple(reversed(face)) for face in faces]
        return mesh(label, vertices, faces, material)

    def clipped_ellipse(centre, radius, boundary, count=64):
        centre = Vector(centre)
        points = []
        for index in range(count):
            angle = index * 2 * math.pi / count
            direction = Vector((radius[0] * math.cos(angle), radius[1] * math.sin(angle)))
            lo, hi = 0.0, 1.0
            if not _inside(centre + direction, boundary):
                for _ in range(16):
                    middle = (lo + hi) / 2
                    if _inside(centre + direction * middle, boundary):
                        lo = middle
                    else:
                        hi = middle
            else:
                lo = 1.0
            points.append(centre + direction * lo)
        return points

    def line(label, points, radius, material):
        data = bpy.data.curves.new(prefix + label + "_Curve", "CURVE")
        data.dimensions = "3D"
        data.resolution_u = 2
        data.bevel_depth = radius
        data.bevel_resolution = 2
        spline = data.splines.new("POLY")
        spline.points.add(len(points) - 1)
        for target, point in zip(spline.points, points):
            target.co = (*point, 1.0)
        data.materials.append(material)
        obj = bpy.data.objects.new(prefix + label, data)
        collection.objects.link(obj)
        obj.parent = parent
        created.append(obj)
        return obj

    def wedge(label, base_a, base_b, tip, ridge, back, material):
        obj = mesh(label, [base_a, base_b, tip, ridge, back],
                   [(0, 3, 2), (3, 1, 2), (0, 1, 3), (0, 4, 1),
                    (0, 2, 4), (1, 4, 2)], material, smooth=False)
        tufts.append(obj)
        return obj

    # Continuous cranium and muzzle. Front and back use compatible cross-sections.
    vertices, faces = [], []
    levels, segments = 72, 80
    for row in range(levels + 1):
        z = 1.310 + (1.600 - 1.310) * row / levels
        width, front, back, centre = _profile(z)
        for column in range(segments):
            angle = column * 2 * math.pi / segments
            cosine, sine = math.cos(angle), math.sin(angle)
            x = width * cosine
            if sine < 0:
                y = _front_y(x, z)
            else:
                y = centre + back * max(0.0, 1.0 - abs(cosine) ** 3) ** (1 / 3)
            vertices.append((x, y, z))
    for row in range(levels):
        for column in range(segments):
            a = row * segments + column
            b = row * segments + (column + 1) % segments
            faces.append((a, b, b + segments, a + segments))
    faces.append(tuple(reversed(range(segments))))
    faces.append(tuple(levels * segments + i for i in range(segments)))
    head = mesh("Head", vertices, faces, palette["fur"], slots=(palette["ivory"],))
    for polygon in head.data.polygons:
        centre = polygon.center
        mask_top = 1.452 - .020 * min(1.0, abs(centre.x) / .143) ** 1.2
        face_centre_y = _profile(centre.z)[3]
        polygon.material_index = int(1.330 < centre.z < mask_top and centre.y < face_centre_y - .012)

    for side, suffix in ((-1, "R"), (1, "L")):
        # Rounded wide-base shells, with a deep bowl and a fur rim, not pink cards.
        outline = (
            _bezier([(.036, 1.585), (.053, 1.641), (.108, 1.711), (.136, 1.733)], 14)[:-1]
            + _bezier([(.136, 1.733), (.148, 1.710), (.164, 1.640), (.158, 1.580)], 14)[:-1]
            + _bezier([(.158, 1.580), (.129, 1.567), (.068, 1.569), (.036, 1.585)], 14)[:-1]
        )
        ear_centre = Vector((.103, 1.642))
        count = len(outline)
        front_rings = (.20, .40, .60, .76, .88, 1.0)
        back_rings = (.35, .70, 1.0)
        ear_vertices = [(side * ear_centre.x, .012, ear_centre.y)]
        for radius in front_rings:
            for point in outline:
                p = ear_centre.lerp(point, radius)
                rim_y = -.018 + .007 * (p.y - 1.580) / .153
                ear_vertices.append((side * p.x, rim_y + .030 * (1 - radius * radius), p.y))
        ear_faces, materials = [], []
        for index in range(count):
            ear_faces.append((0, 1 + index, 1 + (index + 1) % count)); materials.append(1)
        for ring in range(len(front_rings) - 1):
            a, b = 1 + ring * count, 1 + (ring + 1) * count
            material = 1 if front_rings[ring + 1] <= .76 else 2 if front_rings[ring + 1] <= .88 else 0
            for index in range(count):
                following = (index + 1) % count
                ear_faces.append((a + index, b + index, b + following, a + following)); materials.append(material)
        back_start = len(ear_vertices)
        ear_vertices.append((side * ear_centre.x, .046, ear_centre.y))
        for radius in back_rings:
            for point in outline:
                p = ear_centre.lerp(point, radius)
                ear_vertices.append((side * p.x, .022 + .024 * (1 - radius * radius), p.y))
        for index in range(count):
            ear_faces.append((back_start, back_start + 1 + (index + 1) % count,
                              back_start + 1 + index)); materials.append(3)
        for ring in range(len(back_rings) - 1):
            a, b = back_start + 1 + ring * count, back_start + 1 + (ring + 1) * count
            for index in range(count):
                following = (index + 1) % count
                ear_faces.append((a + following, b + following, b + index, a + index)); materials.append(3)
        front_edge = 1 + (len(front_rings) - 1) * count
        back_edge = back_start + 1 + (len(back_rings) - 1) * count
        for index in range(count):
            following = (index + 1) % count
            ear_faces.append((front_edge + index, back_edge + index,
                              back_edge + following, front_edge + following)); materials.append(0)
        ear = mesh("Ear_" + suffix, ear_vertices, ear_faces, palette["fur"],
                   slots=(palette["nose"], palette["ivory"], palette["dark"]))
        for polygon, material_index in zip(ear.data.polygons, materials):
            polygon.material_index = material_index
        ears.append(ear)

        # Almond opening rises toward the outer corner. The upper eyelid is bold.
        top = _bezier([(.025, 1.487), (.036, 1.518), (.084, 1.534), (.117, 1.511)])
        bottom = _bezier([(.117, 1.511), (.100, 1.470), (.058, 1.462), (.025, 1.487)])
        eye_outline = top + bottom[1:-1]
        eye_centre = sum(eye_outline, Vector((0.0, 0.0))) / len(eye_outline)
        white_outline = [eye_centre.lerp(point, .91) for point in eye_outline]
        eyes.append(patch("Eye_Rim_" + suffix, eye_outline, palette["black"], side=side))
        eyes.append(patch("Eye_White_" + suffix, white_outline, palette["eye_white"], .0020, side))
        iris = clipped_ellipse((.071, 1.495), (.020, .025), white_outline)
        pupil = clipped_ellipse((.071, 1.495), (.0043, .0220), white_outline)
        eyes.append(patch("Eye_Iris_" + suffix, iris, palette["iris"], .0027, side))
        eyes.append(patch("Eye_Pupil_" + suffix, pupil, palette["black"], .0033, side))
        glint = clipped_ellipse((.064, 1.505), (.0032, .0041), white_outline, 32)
        eyes.append(patch("Eye_Glint_" + suffix, glint, palette["eye_white"], .0038, side, rings=3))
        lid_vertices, lid_faces = [], []
        for index, point in enumerate(top):
            width = .003 + .005 * math.sin(math.pi * index / (len(top) - 1))
            for z in (point.y, point.y + width):
                x = side * point.x
                lid_vertices.append((x, _front_y(x, z) - .0042, z))
        for index in range(len(top) - 1):
            lid_faces.append((2 * index, 2 * index + 1, 2 * index + 3, 2 * index + 2))
        eyes.append(mesh("Upper_Eyelid_" + suffix, lid_vertices, lid_faces, palette["black"]))
        patch("Eye_Outer_Wing_" + suffix,
              [(.107, 1.512), (.125, 1.525), (.119, 1.507)], palette["black"], .0042, side)

        # Flat tabby colour breaks conform to the cheek surface.
        for index, z in enumerate((1.463, 1.438)):
            patch("Cheek_Stripe_" + suffix + str(index),
                  [(.093, z + .006), (.132, z - .004), (.133, z - .014), (.105, z - .006)],
                  palette["dark"], .0011, side, rings=2)
        patch("Forehead_Mark_" + suffix,
              [(.010, 1.574), (.035, 1.550), (.054, 1.578), (.050, 1.540), (.029, 1.528)],
              palette["dark"], .0010, side, rings=2)

        def reflect(point):
            return (side * point[0], point[1], point[2])

        # Silhouette tufts are solid pointed wedges, never pearl-like spheres.
        wedge("Cheek_Upper_" + suffix,
              reflect((.112, -.024, 1.478)), reflect((.112, -.020, 1.443)),
              reflect((.155, .031, 1.452)), reflect((.139, -.037, 1.459)),
              reflect((.117, .050, 1.458)), palette["fur"])
        wedge("Cheek_Lower_" + suffix,
              reflect((.111, -.032, 1.441)), reflect((.095, -.028, 1.403)),
              reflect((.151, .024, 1.416)), reflect((.130, -.044, 1.423)),
              reflect((.111, .043, 1.422)), palette["ivory"])
        wedge("Forelock_Side_" + suffix,
              reflect((.026, -.039, 1.593)), reflect((.071, -.015, 1.586)),
              reflect((.052, -.109, 1.543)), reflect((.050, -.073, 1.578)),
              reflect((.050, .006, 1.585)), palette["dark"])
        wedge("Forelock_Outer_" + suffix,
              reflect((.066, -.012, 1.588)), reflect((.101, .015, 1.573)),
              reflect((.105, -.064, 1.547)), reflect((.088, -.039, 1.575)),
              reflect((.084, .031, 1.573)), palette["fur"])

    wedge("Forelock_Centre", (-.030, -.046, 1.596), (.030, -.046, 1.596),
          (0, -.112, 1.535), (0, -.082, 1.579), (0, -.003, 1.594), palette["dark"])

    nose_vertices = [(-.014, _front_y(-.014, 1.446) - .004, 1.446),
                     (.014, _front_y(.014, 1.446) - .004, 1.446),
                     (0, _front_y(0, 1.430) - .007, 1.430),
                     (0, _front_y(0, 1.441) + .003, 1.441)]
    nose = mesh("Nose", nose_vertices, [(0, 1, 2), (0, 3, 1), (0, 2, 3), (1, 3, 2)], palette["nose"])
    mouth = [(0, 1.430), (0, 1.415)]
    line("Philtrum", [(x, _front_y(x, z) - .0022, z) for x, z in mouth], .0011, palette["dark"])
    for side, suffix in ((-1, "R"), (1, "L")):
        mouth = [(0, 1.415), (side * .012, 1.405), (side * .029, 1.409), (side * .039, 1.417)]
        line("Mouth_" + suffix, [(x, _front_y(x, z) - .0022, z) for x, z in mouth], .0011, palette["dark"])

    # The selected B drawing has a compact, wide cat cranium. Do not reproduce
    # the rejected long face just to satisfy the former numeric head-count rule.
    def fit_face_z(z):
        return 1.370 + (z - 1.310) * (.240 / .290)

    ear_base = fit_face_z(1.562)
    for obj in created:
        def fit_z(z):
            if obj in ears:
                return ear_base + (z - 1.562) * ((1.740 - ear_base) / (1.733 - 1.562))
            return fit_face_z(z)

        if obj.type == "MESH":
            for vertex in obj.data.vertices:
                vertex.co.z = fit_z(vertex.co.z)
            obj.data.update()
        elif obj.type == "CURVE":
            for spline in obj.data.splines:
                for point in spline.points:
                    point.co.z = fit_z(point.co.z)

    # Broad overlapping locks stand proud of the forehead and change the outline.
    # These final-space wedges replace the small flattened "teeth" of first V2.
    locks = {"Forelock_Centre": [
        (-.048, -.018, 1.621), (.042, -.011, 1.630),
        (0, -.130, 1.553), (0, -.103, 1.622), (0, .030, 1.601)]}
    for side, suffix in ((-1, "R"), (1, "L")):
        locks["Forelock_Side_" + suffix] = [(side * x, y, z) for x, y, z in [
            (.022, -.011, 1.620), (.088, .006, 1.603),
            (.075, -.126, 1.553), (.056, -.084, 1.611), (.054, .030, 1.593)]]
        locks["Forelock_Outer_" + suffix] = [(side * x, y, z) for x, y, z in [
            (.066, .004, 1.606), (.109, .036, 1.582),
            (.128, -.079, 1.550), (.096, -.045, 1.596), (.085, .056, 1.577)]]
    for label, positions in locks.items():
        lock = next(obj for obj in tufts if obj.name.startswith(prefix + label))
        for vertex, position in zip(lock.data.vertices, positions):
            vertex.co = position
        lock.data.update()
    wedge("Forelock_Crown", (-.040, .014, 1.613), (.030, .020, 1.616),
          (0, -.004, 1.658), (0, -.045, 1.645), (0, .045, 1.603), palette["dark"])

    return {"head": head, "ears": ears, "eyes": eyes, "nose": nose, "tufts": tufts,
            "objects": created, "names": [obj.name for obj in created]}
