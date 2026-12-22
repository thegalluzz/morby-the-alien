"""Build the prison carrier and its two sliding bay doors in a fresh Blender:
blender -b --factory-startup --python-exit-code 1 -P tools/starbase.py
"""
import struct
from pathlib import Path

import bpy

root = Path(__file__).resolve().parents[1] / 'assets'
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
materials, sections = {}, []

# Local coordinates are right, up, toward the camera. All dimensions below
# are full sizes. The hull and doors share one origin, including in Blender.
def section(name):
    global pieces
    collection = bpy.data.collections.new(name)
    scene.collection.children.link(collection)
    pieces = []
    sections.append((collection, pieces))


def solid(name, points, faces, color):
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata([(x, -z, y) for x, y, z in points], [], faces)
    mesh.update()
    obj = bpy.data.objects.new(name, mesh)
    sections[-1][0].objects.link(obj)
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
    l, r, b, t = x-w/2, x+w/2, y-h/2, y+h/2
    outline = [(l, b), (r, b), (r, t), (l, t)]
    if cut:
        outline = [(l+cut, b), (r-cut, b), (r, b+cut), (r, t-cut),
                   (r-cut, t), (l+cut, t), (l, t-cut), (l, b+cut)]
    plate(name, outline, z, depth, color, lip)


ink, seam, shadow, blue = '111526', '202338', '30364e', '414d69'
navy, armor, light, silver = '536480', '70869c', '99b0bc', 'd4d7c7'
red, rust, ochre, ivory = 'b93627', '923820', 'e98b32', 'f1cc86'
# Window, beacon and projector paints also identify their live shader circuits.
window, beacon, projector = 'ffb12b', 'ff3121', '28faff'
section('01  •  Warden-class orbital prison')

# The offset radio mast, bridge and armoured command spine break the skyline.
box('Keel', 0, 3, 5, 422, 24, 60, seam, 9, 3)
box('Upper deck', 0, 17, 7, 248, 19, 54, blue, 8, 2)
box('Command block', -12, 31, 1, 87, 30, 42, navy, 9, 3)
box('Signal tower', -21, 47, -1, 32, 24, 20, blue, 5, 2)
box('Bridge', -15, 44, 9, 63, 13, 30, light, 5, 2)
box('Visor', -15, 44, 10, 56, 6, 2, ink, 2)
for i in range(8):
    box('Bridge glass', -39.5 + 7*i, 44, 10.5, 5, 2.6, 1, window)
box('Tower stripe', -21, 54, 1, 29, 3, 11, red)
for x, y, h in [(-31, 58, 12), (-24, 58, 20), (-17, 58, 8), (9, 50, 14),
                (67, 25, 16), (74, 25, 10), (-92, 24, 13), (162, 25, 13)]:
    box('Aerial', x, y+h*.5, -12, 1.6, h, 2, armor)
    box('Aerial base', x, y, -10, 4, 6, 5, blue)
    if h >= 13:
        box('Beacon', x, y+h, -11, 2.5, 2.2, 3, beacon)
box('Radar cradle', 36, 31, -8, 23, 16, 20, armor, 4, 2)
box('Radar neck', 36, 40, -10, 6, 7, 11, seam)
plate('Radar dish', [(22, 50), (25, 44), (38, 42), (52, 48), (54, 55), (38, 49)], -8, 6, light)

for s in (-1, 1):
    def panel(name, xy, z, depth, color, lip=0):
        plate(name, [(s*x, y) for x, y in xy], z, depth, color, lip)

    # Each wing is a long recessed truss with a separate armoured collar.
    panel('Wing root', [(24, 26), (69, 26), (89, 15), (142, 15), (148, -8),
                        (77, -22), (26, -20)], 26, 58, shadow, 2)
    panel('Sloping deck', [(40, 30), (69, 30), (96, 19), (150, 19), (150, 10),
                           (86, 10), (64, 18), (40, 18)], 31, 54, armor, 2)
    panel('Sill', [(58, -7), (134, -4), (134, -12), (76, -24), (58, -24)], 34, 57, navy, 2)
    box('Recess', 99*s, 2, 30, 76, 15, 6, ink)
    box('Service pipe', 97*s, -2, 32, 67, 3.6, 4, rust, 1)
    for i in range(12):
        box('Cell window', (70+5*i)*s, 5, 31.5, 2.7, 2, 2, window)
    for x in (83, 106, 128):
        box('Truss', x*s, 2, 35, 5, 24, 11, blue, 2, 1)
        box('Truss cap', x*s, 10, 36, 4, 3, 3, light)
    for x in (89, 98, 107, 116):
        box('Handrail', x*s, 24, 27, 1.5, 11, 2, shadow)
    box('Catwalk', 103*s, 29, 27, 32, 1.5, 2, navy)
    box('Dorsal magazine', 114*s, 25, -5, 28, 12, 24, blue, 4, 1)
    box('Dorsal turret', 112*s, 34, -9, 17, 7, 13, navy, 3)
    for i in range(2):
        box('Barrel', 126*s, 34+3*i, -14, 17, 1.8, 2.5, armor)
    box('Inspection stripe', 114*s, 14, 32, 18, 2, 2, ivory)
    for x in (90, 114):
        box('Lower rack', x*s, -14 if x == 90 else -10, 22, 18, 19, 39, seam, 4)
        box('Cooling fin', x*s, -20 if x == 90 else -16, 23, 13, 5, 22, shadow, 2)
    box('Refuelling boom', 91*s, -28, 5, 6, 19, 6, shadow)
    box('Boom flange', 91*s, -36, 7, 12, 4, 10, blue)
    box('Boom light', 91*s, -39, 6, 3, 2, 4, beacon)

    # Side prisons: tall split housings, emergency lifeboats and numbered
    # service hatches. Leave a dark horizontal gap between the two shells.
    box('Outrigger', 192*s, 0, 13, 56, 29, 62, blue, 9, 3)
    box('Wing tip', 217*s, 3, 7, 13, 17, 37, shadow, 4)
    box('Navigation light', 222*s, 5, 8, 5, 3, 4, beacon)
    box('Prison block', 163*s, -2, 44, 66, 54, 98, seam, 12, 4)
    box('Hangar roof', 161*s, 19, 49, 73, 21, 94, armor, 8, 3)
    box('Cradle', 163*s, -22, 46, 60, 25, 88, navy, 9, 3)
    box('Cradle foot', 162*s, -34, 26, 26, 13, 48, shadow, 4)
    box('Cradle flange', 162*s, -38, 21, 19, 9, 35, red, 2)
    box('Blast door', 162*s, -.5, 45, 54, 15, 6, ink, 4)
    for j in range(3):
        box('Louver', 163*s, 4-4.5*j, 46, 46, 2, 4, blue)
    box('Reinforced belt', 147*s, -1, 52, 14, 58, 48, rust, 5, 2)
    box('Safety paint', 147*s, 10, 53, 10, 23, 10, ochre, 2)
    for j in (0, 7):
        panel('Belt stripe', [(142, j+1), (152, j+6), (152, j+10), (142, j+5)], 53.6, 1, ink)
    box('Flight deck', 167*s, 32, 22, 36, 8, 44, blue, 3, 1)
    box('Flight deck lip', 167*s, 36, 24, 41, 2, 46, light)
    box('Deck lights', 166*s, 32, 23, 25, 2, 2, ink)
    for i in range(4):
        box('Landing lights', (156+i*6)*s, 32, 24, 2.5, 1.6, 2, window)
    box('Service panel', 137*s, 19, 50, 7, 5, 2, navy)
    for i in range(3):
        box('Cooling ports', (157+i*3)*s, 19, 50, 1.6, 8, 2, shadow)
    for y in (-10, -20):
        box('Locking bolt', 147*s, y, 53, 5, 5, 3, seam, 1)
        box('Axle', 147*s, y, 54, 3, 2, 2, navy)
    box('Safety rail', 172*s, -14, 47, 28, 1.5, 3, light)
    box('Side dock', 211*s, -12, 9, 14, 23, 19, shadow, 4)
    box('Aft thruster', 211*s, -24, 7, 9, 6, 14, seam, 2)
    box('Thruster tip', 211*s, -27, 7, 7, 1.7, 11, rust)
    for j in range(4):
        box('Runway lamp', (159+6*j)*s, -20, 47, 3.6, 2, 2, window)
    box('Clamp', 192*s, 1, 48, 7, 39, 27, blue, 3, 1)
    box('Clamp lamp', 192*s, 5, 49, 3, 6, 3, beacon)

    # The hangar jaws are separated from the wing tips by open sky.
    panel('Jaw', [(31, 26), (57, 26), (74, 10), (70, -28), (57, -43),
                  (40, -43), (33, -26)], 48, 83, navy, 3)
    panel('Cheek plate', [(35, 28), (54, 28), (68, 13), (63, -8), (46, -8),
                          (35, 2)], 52, 51, light, 2)
    panel('Safety band', [(48, 25), (54, 25), (66, 12), (64, 5)], 53, 3, red)
    panel('Seam', [(38, 6), (50, 6), (54, 10), (55, 9), (51, 4), (38, 4)], 53, 2, navy)
    box('Lifting point', 43*s, 18, 53, 6, 4, 3, blue, 1)
    box('Caution', 43*s, 18, 54, 4, 2, 2, ivory)
    box('Hydraulic ram', 52*s, -23, 51, 15, 29, 30, seam, 5, 2)
    for j in range(3):
        box('Ram collar', 52*s, -15-6*j, 52, 10, 2, 4, armor)
    box('Guide lamp', 47*s, -38, 51, 10, 3.5, 14, window)
    box('Guide tooth', 46*s, -43, 35, 9, 16, 15, shadow, 3)
    box('Guide tip', 46*s, -49, 36, 8, 3, 16, ochre)
    box('Hose', 66*s, -24, 43, 4, 28, 6, rust)
    box('Hose connector', 66*s, -34, 44, 7, 4, 9, seam)
    box('Winch', 58*s, -41, 14, 9, 12, 32, seam, 2)
    box('Winch stripe', 58*s, -45, 15, 7, 2, 3, red)

# Hull numbers on the prison blocks, painted in bars of ivory enamel.
for x in (-184, 173):
    for i in range(3):
        box('Stencil 3', x+9, 15+i*4, 50, 6, 1.8, 2, silver)
    box('Stencil 3', x+11, 19, 50, 2, 9, 2, silver)
    for y in (15, 23):
        box('Stencil 0', x, y, 50, 6, 1.8, 2, silver)
    for dx in (-2, 2):
        box('Stencil 0', x+dx, 19, 50, 2, 9, 2, silver)
box('Long range antenna', -169, 44, 12, 5, 20, 6, shadow)
box('Long range antenna', -169, 57, 12, 2, 11, 4, light)
box('Beacon', -169, 62, 12, 2.5, 2.5, 4, beacon)
box('Skyhook tower', 87, 36, -10, 10, 27, 12, navy, 3, 1)
box('Skyhook boom', 97, 49, -10, 35, 4, 9, blue)
box('Skyhook cable', 112, 42, -10, 1.4, 13, 2, shadow)
box('Hook', 112, 36, -10, 4, 3, 4, ochre)

# Central V-shaped enamel badge and open collector well.
box('Bay recess', 0, 0, 35, 84, 48, 72, ink, 6)
box('Crown rail', 0, 26, 32, 99, 13, 56, shadow, 4, 2)
box('Portico', 0, 9, 41, 90, 28, 38, blue, 6, 2)
box('Gallery', 0, 10, 42, 84, 7, 4, ink)
for s in (-1, 1):
    for j in range(3):
        box('Gallery glass', s*(20+j*7), 10, 43, 4, 3, 2, window)
plate('Escutcheon', [(-23, 20), (23, 20), (17, -7), (0, -19), (-17, -7)], 49, 20, seam)
plate('Enamel', [(-20, 18), (20, 18), (14, -5), (0, -15), (-14, -5)], 50, 4, red)
plate('Overlord crest', [(-16, 13), (-6, 10), (0, 2), (6, 10), (16, 13), (0, -9)], 51, 2, ivory)
plate('Eye', [(-4, 14), (4, 14), (0, 7)], 51, 2, ivory)
box('Collector', 0, -24, 34, 73, 3, 63, blue)
for j in range(4):
    box('Beam coil', 0, -26, 28-j*15, 65, 1.6, 5, projector)
for s in (-1, 1):
    section('02  •  Port shutter' if s < 0 else '03  •  Starboard shutter')
    box('Hangar door', 18*s, -31, 38, 36, 8, 69, shadow, 1)
    box('Seal', 2*s, -31, 39, 3, 9, 71, ochre)
    for j in range(3):
        box('Runner', (9+10*j)*s, -35, 35, 4, 2.5, 61, navy)
        box('Bay lamp', (9+10*j)*s, -31, 39, 5, 2, 2, window)

# Interior set. The windows are open geometry, with stars visible beyond
# them in the game. Keep this collection beside the ship in the .blend.
section('04  •  Impound deck')
box('Overhead', 0, 130, -70, 920, 88, 52, shadow)
box('Upper lip', 0, 91, -64, 920, 14, 46, navy)
box('Lower bulkhead', 0, -81, -83, 920, 96, 40, shadow)
box('Landing pad', 0, -80, 148, 920, 16, 271, blue)
box('Cable trough', 0, -48, -72, 920, 27, 24, ink)
for i, y in enumerate((-53, -46, -39)):
    box('Coolant line', 0, y, -67, 920, 5, 10, (blue, rust, seam)[i])
box('Lower ledge', 0, -32, -61, 920, 7, 45, navy)
box('Overhead cable', 0, 106, -38, 920, 5, 6, rust)
for x in range(-400, 401, 100):
    box('Mullion', x, 29, -85, 6, 121, 13, blue)
    box('Splice', x, 5, -81, 11, 12, 21, navy, 2)
    box('Deck seam', x, -72, 148, 2, .5, 239, seam)
    for z in range(-41, 136, 41):
        box('Tie down', x+14, -71.5, z, 9, 1, 5, shadow)
    box('Overhead light', x, 94, -56, 68, 11, 19, seam, 4, 1)
    box('Light strip', x, 93, -54, 53, 3, 5, projector)
    box('Deck marker', x, -32, -60, 36, 2, 4, window)
box('Safety bar', 0, 5, -85, 920, 3, 10, navy)
for x in range(-340, 401, 200):
    box('Buttress', x, 12, -38, 37, 191, 70, seam, 8)
    box('Lift rail', x, 23, -29, 22, 186, 36, navy, 4, 3)
    box('Lift recess', x, 16, -26, 13, 144, 9, shadow, 3)
    box('Piston', x-1, 13, -23, 6, 128, 9, light)
    box('Piston shadow', x+2, 14, -22, 3, 129, 10, blue)
    for y in (67, -16):
        box('Lift collar', x, y, -14, 28, 17, 26, red, 4, 2)
        box('Ram band', x, y-3, -13, 27, 4, 10, ochre)
    box('Lift base', x, -54, -13, 48, 47, 42, blue, 8, 3)
    for dx in (-15, 15):
        box('Caution light', x+dx, -48, -12, 4, 15, 3, window)
    box('Lift head', x, 100, -11, 68, 42, 42, blue, 9, 3)
    box('Beacon', x, 88, -9, 21, 5, 8, beacon)
    # Diagonal braces, with clear unbroken spans of glass between them.
    for s in (-1, 1):
        plate('Diagonal', [(x+8*s, 40), (x+8*s, 57), (x+54*s, 93), (x+69*s, 93)], -63, 24, blue)
        plate('Diagonal lip', [(x+8*s, 40), (x+8*s, 43), (x+65*s, 93), (x+69*s, 93)], -60, 4, armor)
for z in (-8, 81, 133):
    box('Guide rail', 0, -71, z, 920, 2, 5, seam)
    for x in range(-390, 410, 40):
        box('Runway stripe', x, -70, z, 24, 1, 4, ochre)
box('Bay sign', 60, 38, -7, 63, 52, 18, red, 5, 2)
box('Sign insert', 60, 38, -5, 54, 43, 6, seam, 3)
for dx in (-17, -4):
    box('Zero', 60+dx, 38, -4, 4, 24, 2, silver)
for y in (26, 50):
    box('Zero', 49.5, y, -4, 13, 4, 2, silver)
box('Three', 77, 38, -4, 4, 24, 2, ivory)
for y in (26, 38, 50):
    box('Three', 70, y, -4, 16, 4, 2, ivory)

# Match the packed flat-shaded mesh format read by loadCast in scene.c.
stream = bytearray()
for collection, objects in sections:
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
    stream.extend(struct.pack('<HH', len(vertices), len(indices)))
    stream.extend(b''.join(vertices))
    stream.extend(struct.pack(f'<{len(indices)}H', *indices))
    print(collection.name, len(vertices), 'vertices,', len(indices)//3, 'triangles')
    if collection == sections[-1][0]:
        for obj, tint in objects:
            obj.location.x = 810
(root / 'starbase.bin').write_bytes(stream)
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.wm.save_as_mainfile(filepath=str(root / 'Starbase.blend'), compress=True)
