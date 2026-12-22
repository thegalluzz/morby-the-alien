"""Blender construction and packed mesh export for cinematic scenery."""
import struct
from pathlib import Path

import bpy

materials, sections = {}, []


def section(name, offset=0):
    collection = bpy.data.collections.new(name)
    bpy.context.scene.collection.children.link(collection)
    sections.append((collection, [], offset))


def solid(name, points, faces, color):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata([(x, -z, y) for x, y, z in points], [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    collection, pieces, _ = sections[-1]
    collection.objects.link(obj)
    if color not in materials:
        mat = bpy.data.materials.new(color)
        mat.use_nodes = True
        rgba = tuple((v / 255) ** 2.2 for v in bytes.fromhex(color)) + (1,)
        bsdf = next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
        bsdf.inputs['Base Color'].default_value = rgba
        mat.diffuse_color = rgba
        materials[color] = mat
    mesh.materials.append(materials[color])
    pieces.append((obj, color))


def plate(name, outline, z, depth, color, lip=0):
    """Extrude a flat silhouette with an optional bevel at the front."""
    n = len(outline)
    area = sum(x * outline[(i+1) % n][1] - y * outline[(i+1) % n][0]
               for i, (x, y) in enumerate(outline))
    if area < 0:
        outline = outline[::-1]
    points = [(x, y, z-depth) for x, y in outline]
    points.extend((x, y, z-lip) for x, y in outline)
    if lip:
        midx = sum(x for x, _ in outline) / n
        midy = sum(y for _, y in outline) / n
        points.extend((x + (lip if x < midx else -lip), y + (lip if y < midy else -lip), z)
                      for x, y in outline)
    front = len(points) - n
    faces = [list(reversed(range(n))), list(range(front, front+n))]
    for j in range(0, front, n):
        for i in range(n):
            a, b = j + i, j + (i + 1) % n
            faces.append((a, b, b+n, a+n))
    solid(name, points, faces, color)


def box(name, x, y, z, w, h, depth, color, cut=0, lip=0):
    """Full dimensions in game units. Positive axes run right, up and towards the camera."""
    l, r, b, t = x-w/2, x+w/2, y-h/2, y+h/2
    outline = [(l, b), (r, b), (r, t), (l, t)]
    if cut:
        outline = [(l+cut, b), (r-cut, b), (r, b+cut), (r, t-cut),
                   (r-cut, t), (l+cut, t), (l, t-cut), (l, b+cut)]
    plate(name, outline, z, depth, color, lip)


def save(name):
    """Match loadCast in scene.c. Offsets separate sets only in the editor."""
    root = Path(__file__).resolve().parents[1] / 'assets'
    stream = bytearray()
    for collection, objects, offset in sections:
        vertices, indices = {}, []
        for obj, tint in objects:
            mesh = obj.data
            mesh.calc_loop_triangles()
            for tri in mesh.loop_triangles:
                a, b, c = tri.normal
                for i in tri.vertices:
                    x, y, z = mesh.vertices[i].co
                    v = struct.pack('<3h3b', round(x*16), round(z*16), round(-y*16),
                                    round(a*127), round(c*127), round(-b*127)) + bytes.fromhex(tint)
                    indices.append(vertices.setdefault(v, len(vertices)))
            obj.location.x = offset
        stream.extend(struct.pack('<HH', len(vertices), len(indices)))
        stream.extend(b''.join(vertices))
        stream.extend(struct.pack(f'<{len(indices)}H', *indices))
        print(collection.name, len(vertices), 'vertices,', len(indices)//3, 'triangles')
    (root / f'{name.lower()}.bin').write_bytes(stream)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(root / f'{name}.blend'), compress=True)
