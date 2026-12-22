"""Build the additional cast with Blender 5: blender -b -t 2 -P tools/campaign.py
Local coordinates in game pixels: right, up, towards camera. Order matches models.h.
"""
import bpy
import math
import random
import struct
from pathlib import Path

root = Path(__file__).resolve().parents[1] / 'assets'
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
random.seed(43)
groups, palette, primitives = {}, {}, {}


def part(name):
    global parent
    parent = bpy.data.objects.new(name, None)
    scene.collection.objects.link(parent)
    groups[name] = []


def piece(kind, x, y, z, a, b, c, color, angle=0, tilt=0):
    if kind not in primitives:
        ops = bpy.ops.mesh
        if kind == 'box':
            ops.primitive_cube_add()
        elif kind == 'tube':
            ops.primitive_cylinder_add(vertices=12, depth=2)
        elif kind == 'stone':
            ops.primitive_ico_sphere_add(subdivisions=1)
        else:
            ops.primitive_uv_sphere_add(segments=12, ring_count=8)
            for f in bpy.context.object.data.polygons:
                f.use_smooth = True
        mesh = bpy.context.object.data
        mesh.materials.append(None)
        primitives[kind] = mesh
        bpy.data.objects.remove(bpy.context.object, do_unlink=True)
    obj = bpy.data.objects.new(kind, primitives[kind])
    scene.collection.objects.link(obj)
    obj.parent = parent
    obj.location = x, -z, y
    obj.scale = a, c, b
    obj.rotation_euler.y = math.radians(-angle)
    obj.rotation_euler.x = math.radians(tilt)
    if color not in palette:
        mat = bpy.data.materials.new(color)
        mat.use_nodes = True
        rgb = tuple((v / 255)**2.2 for v in bytes.fromhex(color)) + (1,)
        next(n for n in mat.node_tree.nodes if n.type == 'BSDF_PRINCIPLED').inputs['Base Color'].default_value = rgb
        mat.diffuse_color = rgb
        palette[color] = mat
    slot = obj.material_slots[0]
    slot.link = 'OBJECT'
    slot.material = palette[color]
    groups[parent.name].append((obj, color))


def box(*args): piece('box', *args)
def orb(*args): piece('ball', *args)
def rock(*args): piece('stone', *args)
def cyl(*args): piece('tube', *args)
def disk(x, y, z, r, d, col): cyl(x, y, z, r, d, r, col, 0, 90)


dark, iron, steel, bone = '18202a', '485462', 'a4acac', 'ffe6aa'
brass, rust, red, amber = 'daa849', '9c4c28', 'ff4520', 'ffbb26'
slate, shell, cyan = '316568', '92c9bc', '53fff3'
olive, sage, khaki = '55663a', '98aa4f', 'ccbd80'
coal, hide, wine, snow = '342e26', '795131', 'a7261c', 'e6eee6'
blue, shade, teal = '375586', '14121d', '169090'
sides = [-1, 1]

# A caiman covered in leaves and a sand swimmer with mineral spines.
for name, skin, top, fin in [('snapper', olive, sage, 'bbdc58'), ('burrower', rust, brass, bone)]:
    part(name)
    orb(-3, 0, 0, 15, 9, 8, skin)
    rock(4, -4, 2, 13, 5, 6, khaki)
    for i in range(5):
        x = i * 5 - 13
        h = 7 - abs(i-2)
        rock(x, h, 2, 5, 5, 6, top, 19)
        rock(x-2, h+4, 0, 2.4, 6 if skin == olive else 10, 2, fin, 38)
    rock(12, 0, 1, 10, 9, 8, skin)
    rock(17, 0, 3, 13, 4, 5, top, -6)
    rock(18, -4, 3, 11, 3, 5, dark, -2)
    rock(17, -6, 3, 12, 2, 5, khaki)
    for i in range(4):
        rock(13+4*i, -3, 7, 1.3, 2.2, 1, bone, 12)
    rock(11, 4, 7, 6, 3, 2, dark, -22)
    orb(12, 4, 9, 3, 1.5, 1, red)
    box(12, 4, 10, 1, 1, .5, amber)
    rock(9, 7, 6, 9, 3, 4, top, -23)
    rock(-19, -1, 0, 12, 4, 4, skin, 18)
    rock(-30, -2, 0, 9, 2.5, 2, top, -30)
part('talon')
rock(1, -2, 0, 6, 5, 3, coal)
rock(-1, -7, 1, 4, 6, 3, hide, -26)
for i in range(3):
    rock(i*2, -11, i, 4, 2, 1, bone, -14)

# Armoured infantry share joint locations with the original raider.
for name, plate, trim, eye in [('marine', snow, blue, red), ('rifleman', brass, teal, amber),
                                ('immortal', iron, wine, amber)]:
    part(name)
    box(-6, 23, -2, 6, 10, 5, dark, -9)
    orb(1, 21, 0, 9, 10, 8, dark)
    for i in range(3):
        rock(2, 19+4*i, 1, 10, 5, 8, plate if i != 1 else trim, -8)
    box(0, 15, 4, 8, 2, 5, coal)
    for x in [-5, 0, 5]:
        box(x, 15, 9, 2, 2, 1, hide if x else brass)
    orb(2, 36, 0, 10, 11, 9, plate)
    rock(4, 31, 4, 9, 6, 6, iron)
    for x in [4, 6, 8]:
        box(x, 30, 9, .6, 2, 1, dark)
    orb(4, 36, 5, 9, 4, 5, shade)
    box(5, 36, 10, 5, 1, .65, eye, -7)
    disk(-5, 35, 7, 4, 2, trim)
    disk(-5, 35, 9, 2, 1, steel)
    if name == 'marine':
        box(0, 45, 0, 5, 2, 9, trim)
        box(-8, 44, 3, .7, 9, 1, dark, 9)
        box(-9, 53, 3, 1, 1, 1, red)
        rock(1, 41, 5, 12, 3, 6, snow, -7)
    elif name == 'rifleman':
        for i in range(3):
            orb(0, 41+3*i, 2, 13-i, 4, 10, khaki if i != 1 else bone, i*11-10)
        for i in range(2):
            orb(3, 28+3*i, 6, 10, 3, 6, trim, 11-i*14)
            rock(-14, 26-i*6, 0, 13, 3, 2, trim, 18)
        disk(6, 36, 10, 3, 2, brass)
        disk(6, 36, 12, 2, 1, red)
    else:
        for s in sides:
            rock(1+8*s, 45, 4, 3, 11, 4, brass, -s*28)
        rock(2, 42, 5, 13, 6, 7, trim, -11)
        box(1, 45, 11, 1, 5, 1, brass)
        rock(-9, 23, 8, 8, 9, 6, wine)

part('mortar')
for s in sides:
    box(s*12, 6, 0, 6, 6, 9, dark)
    disk(s*12, 6, 9, 5, 2, rust)
    box(s*13, 12, 0, 6, 2, 10, olive)
for i, col in enumerate([dark, olive, sage]):
    orb(0, 10+4*i, 1, 18-i, 6, 10, col)
for x in range(-13, 14, 5):
    rock(x, 21, 0, 2, 8, 3, olive, x*3)
for i, col in enumerate([steel, dark, red, amber]):
    disk(4, 14, 11+i, 7-i*1.7, 1, col)
cyl(9, 27, 0, 6, 10, 6, iron, -38)
cyl(15, 34, 0, 7, 3, 7, brass, -38)
cyl(17, 36, 0, 5, 1, 5, dark, -38)

for name, plate, trim in [('watcher', snow, blue), ('wasp', wine, brass)]:
    part(name)
    orb(0, 0, 0, 12, 12, 10, dark)
    for s in sides:
        rock(s*11, 4, 1, 9, 11, 8, plate, s*26)
        box(s*15, -3, 1, 4, 5, 5, trim, s*12)
        box(s*16, -9, 1, 3, 2, 4, red, s*12)
        rock(s*14, 11, 0, 3, 10, 4, trim, -s*36)
    for i, col in enumerate([trim, steel, dark, red, amber]):
        disk(0, 0, 8+i, 10-i*2, 1, col)
    for i in [-1, 0, 1]:
        box(i*4, -10, 6, 1, 3, 2, plate)

part('servo')
box(5, -2, 0, 7, 3, 3, iron, 28)
box(12, -6, 0, 3, 9, 4, snow, 17)
box(15, -14, 1, 5, 2, 3, dark)
disk(10, -1, 4, 4, 2, blue)
disk(10, -1, 6, 2, 1, steel)

# The Jailor: heavy pistons, reinforced fists and a single slit visor.
part('jailor')
box(0, 0, 0, 24, 21, 14, dark)
for i in range(4):
    rock(0, -16+i*7, 8, 26, 7, 14, blue if i < 3 else snow)
for s in sides:
    box(s*23, 7, 0, 10, 16, 16, steel, s*14)
    box(s*26, 12, 3, 11, 10, 15, snow, s*14)
    for y in range(3):
        box(s*26, 10+y*4, 18, 7, 1, 1, blue, s*14)
    cyl(s*19, 20, -3, 4, 11, 5, iron)
    cyl(s*19, 29, -3, 5, 2, 5, amber)
orb(0, 15, 7, 16, 17, 14, iron)
orb(0, 17, 15, 15, 8, 9, shade)
box(0, 18, 24, 12, 2, 1, red)
box(0, 18, 25, 4, 1, 1, bone)
rock(0, 26, 12, 20, 7, 13, snow)
for i in range(-2, 3):
    box(i*4, 7, 22, 1, 4, 2, dark)
for i, col in enumerate([iron, dark, cyan]):
    disk(0, -7, 21+i, 8-i*3, 2, col)
part('fist')
box(0, -7, 0, 7, 12, 7, dark)
disk(0, 0, 5, 9, 4, blue)
disk(0, 0, 8, 5, 3, steel)
box(0, -19, 2, 11, 10, 9, snow)
box(0, -23, 3, 12, 3, 9, brass)
for x in [-7, 0, 7]:
    box(x, -31, 3, 3, 5, 8, iron)

part('king')
box(0, 13, 0, 46, 11, 14, coal)
for x in range(-36, 37, 18):
    for i, col in enumerate([dark, steel, hide, brass]):
        disk(x, 10, 13+i*2, 10-i*2.6, 2, col)
box(0, 24, 0, 49, 5, 17, rust)
box(1, 30, 0, 43, 4, 16, teal)
box(19, 41, 0, 18, 10, 12, brass, -6)
for i in range(5):
    box(10+5*i, 41, 12, 1, 7, 1, iron, -24)
for i, col in enumerate([brass, hide, steel, dark, teal, cyan]):
    disk(-16, 38, 13+i*2, 18-i*3, 2, col)
for x in [26, 35]:
    cyl(x, 54, -3, 3, x-16, 3, iron, -8)
    cyl(x+2, 54+x-16, -3, 4, 3, 4, rust, -8)
for i in range(3):
    box(-45+i*6, 28, 17, 2, 6, 2, khaki, -13)
part('cannon')
for x, r, w, col in [(-19, 5, 20, dark), (-12, 8, 13, rust), (-37, 7, 6, brass), (-42, 5, 2, iron)]:
    cyl(x, 0, 0, r, w, r, col, 90)
for i in range(5):
    box(-18+i*4, 0, 8, 1, 4, 1, coal, -13)
disk(0, 0, 0, 11, 9, teal)
disk(0, 0, 9, 6, 2, brass)

# Overlord Vark: broken gold crown, bone mask and ceremonial mantle.
part('vark')
rock(0, 1, 0, 13, 17, 10, wine)
for s in sides:
    rock(10*s, -6, -1, 6, 17, 7, wine, s*18)
    rock(8*s, 3, 5, 9, 7, 8, brass, s*18)
    rock(9*s, 2, 8, 8, 6, 7, shade, s*18)
    rock(12*s, 6, 6, 2, 8, 3, bone, -s*36)
    for i in range(3):
        rock(3*s, -4-i*3, 8, 5, 3, 5, iron, s*20)
orb(0, 14, 4, 9, 11, 9, dark)
for s in sides:
    rock(5*s, 13, 10, 5, 10, 5, khaki, -16*s)
    rock(4*s, 15, 14, 6, 3, 2, shade, 16*s)
    orb(4*s, 15, 16, 3, 1.1, 1, red, 16*s)
    rock(7*s, 21, 8, 3, 10, 5, brass, -s*28)
    rock(12*s, 26, 7, 2, 8, 3, bone, s*9)
    rock(5*s, 20, 13, 7, 4, 4, wine, 19*s)
rock(0, 22, 14, 3, 10, 4, brass)
rock(0, 10, 13, 4, 7, 4, bone)
for x in [-2, 0, 2]:
    box(x, 8, 16, .6, 2, 1, dark)
disk(0, 0, 14, 4, 1, brass)
disk(0, 0, 16, 2, 1, red)
part('wing')
for i in range(4):
    rock(15+i*3, 19-i*10, 0, 23, 5, 6, wine, 40-i*13)
    rock(19+i*3, 21-i*10, 3, 19, 2, 4, brass, 40-i*13)
    rock(16+i*3, 18-i*10, 5, 16, 1.2, 2, red, 40-i*13)

# Repeating walkways and midground props.
part('deck')
box(0, -38, 0, 48, 34, 14, dark)
for x in [-32, 0, 32]:
    box(x, -5, 0, 15.6, 5, 18, steel)
    box(x, -8, 18, 15, 2, 1, blue)
    box(x, -29, 14, 14, 17, 1, iron)
    box(x, -29, 16, 11, 12, 1, dark)
    for i in range(5):
        box(x, -20-i*4, 17, 10, 1, 1, blue if i != 2 else cyan)
    box(x, -59, 14, 15, 11, 3, iron)
    for i in [-12, 12]:
        disk(x+i, -5, 19, 1, 1, dark)
for i in range(-44, 48, 8):
    box(i, -46, 18, 2.3, 3, 1, brass, -28)
part('gantry')
box(0, 53, 0, 5, 53, 6, dark)
for s in sides:
    cyl(7*s, 53, 0, 3, 53, 4, blue)
    box(6*s, 98, 1, 2, 7, 2, cyan)
for y in [15, 52, 90, 108]:
    box(0, y, 0, 12, 3, 9, steel)
box(0, 65, 5, 14, 16, 6, iron)
for y in range(55, 80, 5):
    box(0, y, 12, 10, 1, 1, dark)
part('dunes')
box(0, -40, 0, 48, 36, 14, hide)
for i in range(4):
    for j in range(5):
        x = j*23-50+(i % 2)*11
        box(x, -15-i*15, 9, 11, 7, 7, random.choice([hide, rust, 'b77848']))
for i in range(75):
    x = random.uniform(-48, 48)
    rock(x, random.uniform(-7, -3), random.uniform(0, 17), random.uniform(3, 13), 5, 6,
         random.choice([khaki, brass, 'c98852', 'f5c376']))
part('salvage')
for i in range(13):
    rock(random.uniform(-24, 24), 6, 0, 10, random.uniform(4, 17), 6, random.choice([rust, iron, hide]))
for i, col in enumerate([iron, rust, khaki, dark, teal]):
    disk(0, 22, 6+i, 24-i*5, 2, col)
for i in range(12):
    a = i * math.pi/6
    box(17*math.sin(a), 22+17*math.cos(a), 11, 2, 4, 2, coal, -i*30)
box(18, 43, -1, 1, 41, 1, hide, -9)
rock(37, 75, 0, 18, 9, 1, wine, -8)
part('basalt')
box(0, -40, 0, 48, 34, 14, shade)
for i in range(12):
    x = i*8-44
    box(x, -38, 15, 3.8, 29, 3, iron if i % 4 == 0 else dark)
    box(x, -38, 19, 1, 18 if i % 4 else 6, 2, red if i % 4 else brass)
    rock(x, -56, 20, 9, random.uniform(7, 22), 6, coal)
box(0, -11, 0, 48, 2, 19, wine)
for x in range(-36, 48, 24):
    box(x, -4, 0, 11.9, 4, 18, iron)
    for s in sides:
        disk(x+8*s, -5, 18, 1.5, 1, brass)
part('spire')
for i in range(7):
    rock((i-3)*6, 8, 0, 9, random.uniform(13, 43), 9, dark, (3-i)*9)
box(0, 64, 0, 5, 49, 6, shade)
box(0, 70, 6, 1, 29, 1, red)
for s in sides:
    rock(8*s, 96, 0, 5, 26, 5, wine, -s*18)
rock(0, 112, 0, 5, 17, 6, brass)

# Flight models rotate around the fuselage. Plated version of the grounded skiff.
def thruster(x, y, z, r, col):
    for dx, scale, length, tint in [(0, 1, 12, iron), (-9, 1.1, 3, col), (-13, .86, 2, dark), (-15, .7, 1, cyan)]:
        cyl(x+dx, y, z, r*scale, length, r*scale, tint, 90)


part('kestrel')
orb(0, 0, 0, 52, 19, 15, iron)
orb(8, 5, 0, 42, 16, 15, khaki)
orb(9, 15, 0, 22, 14, 14, dark)
# Keep the tinted canopy proud of the dark gasket on both sides.
orb(10, 17, 0, 20, 13, 15, '347e88')
orb(13, 23, 1, 13, 6, 12, shell, -12)
for s in sides:
    rock(-10, -4, s*26, 29, 5, 31, khaki, 3, s*8)
    box(-31, 14, s*7, 6, 19, 2, rust, 31)
    box(-35, 20, s*9, 6, 2, 1, bone, 31)
    box(-16, -3, s*12, 21, 7, 7, rust)
    for x in range(-32, 0, 6):
        box(x, -3, s*19, 1, 5, 1, dark, -20)
    for i, col in enumerate([coal, steel, iron, cyan]):
        disk(5, -3, s*(16+i*2), 12-i*3, 2, col)
    thruster(-33, 1, s*9, 9, rust)
    thruster(-15, -7, s*40, 5, brass)
    rock(7, -7, s*40, 17, 5, 6, rust)
    cyl(19, -7, s*40, 1.7, 12, 1.7, dark, 90)
    for i in range(3):
        box(25+5*i, 0, s*(13-i), 1.5, 2, 2, brass, -18)
    box(0, -6, s*49, 2, 1, 2, red)
    for i in range(4):
        box(-4+i*6, -4, s*30, 1, .8, 5, iron)
box(45, 1, 0, 5, 2, 6, rust)
box(50, 1, 0, 2, 1, 4, bone)
part('interceptor')
rock(3, 0, 0, 47, 10, 13, dark)
rock(8, 5, 0, 18, 8, 9, wine)
rock(12, 6, 0, 13, 6, 10, red)
for s in sides:
    rock(-7, 0, s*22, 21, 5, 24, iron, 0, -s*18)
    box(-2, 6, s*32, 24, 2, 4, wine, 5)
    box(16, 7, s*32, 10, 1, 2, red)
    rock(-15, 14, s*20, 6, 17, 5, dark, 30)
    thruster(-19, 1, s*10, 7, wine)
part('pod')
orb(0, 0, 0, 17, 13, 13, snow)
orb(8, 0, 0, 12, 10, 11, brass)
for i, col in enumerate([iron, dark, cyan]):
    disk(4, 0, 11+i, 8-i*2, 1, col)
for s in sides:
    box(-7, s*10, 0, 6, 3, 8, wine, -s*18)
thruster(-8, 0, 0, 7, brass)
part('smuggler')
box(-6, 0, 0, 31, 10, 15, rust)
for i in range(5):
    box(-29+i*10, 0, 0, 4, 14, 16, khaki if i % 2 else teal)
rock(24, 0, 0, 30, 16, 17, brass)
rock(28, 5, 0, 23, 9, 16, dark)
rock(32, 4, 0, 19, 6, 16, teal)
for s in sides:
    thruster(-29, 1, s*20, 9, rust)
    box(-12, 0, s*24, 18, 5, 6, iron)
    box(-30, 14, s*19, 4, 11, 2, teal, 19)
part('royal')
rock(0, 0, 0, 72, 15, 16, shade)
rock(8, 7, 0, 28, 13, 14, brass)
rock(11, 8, 0, 23, 11, 15, wine)
rock(13, 10, 0, 18, 8, 15, red)
for s in sides:
    rock(-9, 0, s*26, 45, 6, 38, wine, 0, -s*12)
    for i in range(3):
        z = s*(13+i*16)
        rock(4-i*10, 3, z, 60-i*10, 6, 9, brass, -4)
        rock(-i*10, 5, z, 51-i*10, 6, 10, shade, -4)
        thruster(-36-i*4, 3, z, 6, brass)
        rock(-38-i*4, 12, z, 6, 19, 3, wine, 32)
        rock(-45-i*4, 21, z, 3, 14, 3, brass, 32)

# Export before translating the pivots for the editable lineup.
bpy.context.view_layer.update()
stream = bytearray()
for name, objects in groups.items():
    vertices, indices = {}, []
    for obj, col in objects:
        mesh = obj.data
        mesh.calc_loop_triangles()
        m = obj.matrix_world
        normal = m.to_3x3().inverted().transposed()
        for tri in mesh.loop_triangles:
            for i in tri.vertices:
                v = mesh.vertices[i]
                x, y, z = m @ v.co
                a, b, c = (normal @ (v.normal if tri.use_smooth else tri.normal)).normalized()
                key = struct.pack('<3h3b', round(16*x), round(16*z), round(-16*y),
                                  round(127*a), round(127*c), round(-127*b)) + bytes.fromhex(col)
                indices.append(vertices.setdefault(key, len(vertices)))
    stream.extend(struct.pack('<HH', len(vertices), len(indices)))
    stream.extend(b''.join(vertices))
    stream.extend(struct.pack(f'<{len(indices)}H', *indices))
(root / 'campaign.bin').write_bytes(stream)
print('Pivots:', ', '.join(groups))
for i, name in enumerate(groups):
    bpy.data.objects[name].location = (160*(i % 5), 0, 200*(i//5))
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.wm.save_as_mainfile(filepath=str(root / 'Campaign.blend'), compress=True)
