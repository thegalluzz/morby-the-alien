"""Build the film sets: blender -b --factory-startup --python-exit-code 1 -P tools/cinema.py"""
import sys
from math import cos, sin, tau
from pathlib import Path

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from geometry import box, plate, save, section

bpy.ops.wm.read_factory_settings(use_empty=True)
black, iron, steel, gray, silver = '131624', '292838', '43516a', '79889a', 'c5d3c8'
rust, red, copper, gold = '823629', 'c84128', 'bd6438', 'efaf4e'
orange, warning, dial = 'ffb124', 'ff2120', '35dfff'


def disc(name, x, y, z, radius, depth, paint, n=16):
    plate(name, [(x + radius*cos(i*tau/n), y + radius*sin(i*tau/n)) for i in range(n)], z, depth, paint)


def brace(name, a, b, z, w, depth, color):
    x, y = a
    u, v = b
    f = w * .5 / ((u-x)**2+(v-y)**2)**.5
    dx, dy = f*(v-y), f*(x-u)
    plate(name, [(x-dx, y-dy), (u-dx, v-dy), (u+dx, v+dy), (x+dx, y+dy)], z, depth, color)


def hazard(x, y, z, n):
    box('Stripe backing', x, y, z, n*9+5, 10, 3, black)
    for i in range(n):
        x0 = x-n*4.5+2+i*9
        plate('Caution', [(x0-3, y-5), (x0+2, y-5), (x0+8, y+5), (x0+3, y+5)], z+1, 2, gold)


def badge(x, y, z):
    plate('Enamel shield', [(x-22, y+16), (x+22, y+16), (x+16, y-8), (x, y-19),
                             (x-16, y-8)], z, 7, red, 2)
    plate('Vark crest', [(x-15, y+10), (x-6, y+7), (x, y-1), (x+6, y+7),
                          (x+15, y+10), (x, y-12)], z+1, 2, gold)
    plate('Eye', [(x-4, y+11), (x+4, y+11), (x, y+4)], z+1, 2, gold)


section('01  •  Kestrel cockpit')
box('Overhead', 0, 144, -4, 800, 81, 26, black)
box('Canopy sill', 0, -117, -1, 800, 111, 29, iron)
box('Piping', 0, -66, 3, 800, 6, 8, rust)
box('Window rubber', 0, -60, 2, 800, 5, 6, black)
for side in [-1, 1]:
    for dx, depth, tint in [(0, 0, black), (6, 5, steel), (16, 8, copper)]:
        brace('Canopy rib', ((116+dx)*side, 141), ((244+dx)*side, -75), depth, 24 if not dx else 9, 23, tint)
    for j in range(6):
        disc('Rivet', (152+j*18)*side, 96-j*30, 11, 3, 4, silver, 8)
    box('Head console', 174*side, 116, 22, 169, 60, 35, steel, 17, 4)
    box('Cabin lamp', 159*side, 95, 23, 74, 11, 8, iron, 4)
    box('Light strip', 159*side, 95, 24, 61, 3, 4, dial)
    box('Air intake', 242*side, 39, 3, 48, 122, 18, black, 8)
    for i in range(8):
        box('Louver', 242*side, i*8, 6, 38, 4, 6, gray)
    box('Warning', 237*side, 73, 9, 34, 17, 7, red, 4, 2)
    box('Bulb', 237*side, 73, 11, 26, 6, 8, warning)
box('Pressure suit seat', -242, -33, 40, 100, 242, 40, iron, 25, 4)
for y, w in [(50, 96), (-19, 110), (-87, 118)]:
    box('Padding', -242, y, 44, w, 67, 25, '792f29', 10, 5)
    box('Seam', -242, y+19, 46, w-15, 3, 2, copper)
    box('Harness', -217, y, 49, 18, 67, 8, black)
    box('Webbing', -217, y, 50, 11, 67, 3, steel)
box('Buckle', -217, 8, 52, 23, 19, 4, gray, 4)
box('Release', -217, 8, 54, 15, 9, 5, red)
hazard(-239, 66, 47, 3)
box('Dashboard', 118, -96, 17, 412, 52, 38, steel, 12, 3)
for x in [9, 248]:
    disc('Gauge', x, -84, 19, 27, 24, iron)
    disc('Bezel', x, -84, 21, 21, 24, gray)
    disc('Instrument', x, -84, 24, 18, 24, black)
    for i in range(9):
        a = i*tau/12-.52
        disc('Mark', x+14*cos(a), -84+14*sin(a), 25, 1.5, 3, orange, 6)
    brace('Needle', (x, -84), (x+8, -75), 26, 2, 4, dial)
for i in range(12):
    x = 58+14*i
    box('Breaker', x, -81, 20, 12, 15, 6, iron, 2)
    box('Light', x, -78, 21, 6, 3, 2, orange if i % 4 else dial)

section('02  •  Floodgate aqueduct', 820)
patina, moss, concrete = '3b635f', '6e893a', 'a29576'
for y in [-7, 7]:
    box('Viaduct', 0, y, -12, 880, 4, 20, rust)
for x in range(-432, 432, 22):
    brace('Truss', (x, -6), (x+11, 6), -14, 3, 4, copper)
    brace('Truss', (x+11, 6), (x+22, -6), -14, 3, 4, rust)
box('Handrail', 0, 15, -12, 864, 1.5, 3, black)
for x in range(-425, 431, 25):
    box('Post', x, 11, -11, 2, 9, 2, iron)
for x in [-175, 175]:
    box('Pier', x, -36, 12, 66, 198, 71, patina, 6, 3)
    box('Sluice', x, -57, 14, 38, 100, 12, iron)
    for side in [-1, 1]:
        p = x+side*28
        box('Abutment', p, -36, 23, 15, 191, 48, concrete, 4, 2)
        box('Drain', p, -33, 26, 6, 125, 9, rust)
        for i in range(4):
            box('Band', p, -73+i*25, 28, 10, 5, 12, steel)
        box('Aerial', p, 84, -8, 2, 32 if side == 1 else 45, 3, iron)
    box('Walkway', x, 7, 29, 85, 8, 68, patina, 2)
    box('Lower walkway', x, -18, 32, 81, 7, 59, copper)
    hazard(x, -6, 21, 4)
    box('Motor room', x, 62, 18, 76, 23, 58, copper, 6, 2)
    box('Roof', x, 75, 23, 81, 6, 61, patina, 2)
    box('Gallery', x, 63, 20, 64, 10, 3, black)
    for i in range(8):
        box('Glass', x-28+i*8, 63, 21, 6, 6, 2, orange if i % 4 == 2 else gray)
    box('Tank', x-12, 85, -9, 17, 21, 18, steel, 4, 2)
    box('Tank band', x-12, 88, -7, 17, 4, 8, gold)
    disc('Rotor casing', x, 32, 30, 24, 20, rust)
    disc('Rim', x, 32, 32, 21, 10, gray)
    disc('Intake', x, 32, 33, 19, 7, black)
    for dx in [-34, -28, 22, 30, 36]:
        h = 16+(dx*17) % 29
        box('Vines', x+dx, 14-h/2, 34, 4, h, 5, moss)
        box('Leaves', x+dx, 12, 36, 11, 9, 7, moss, 3)

section('03  •  Intake fan', 820)
for i in range(6):
    def blade(u, v):
        c, s = cos(i*tau/6), sin(i*tau/6)
        return (u*c-v*s, u*s+v*c)
    plate('Blade', [blade(1, -2), blade(17, 0), blade(17, 6), blade(4, 3)], 1, 3, concrete)
disc('Axle', 0, 0, 3, 6, 6, rust)
disc('Spindle', 0, 0, 4, 3, 3, gold)

section('04  •  Salvage crane', 1560)
for s in [-1, 1]:
    brace('Leg', (s*42, -60), (s*9, 84), 0, 11, 29, copper)
    brace('Flange', (s*46, -60), (s*13, 84), 2, 3, 31, gold)
for y in range(-35, 83, 24):
    w = 27-y*.21
    brace('Lattice', (-w, y), (w-5, y+24), -1, 5, 8, rust)
    brace('Lattice', (w, y), (-w+5, y+24), -2, 5, 8, rust)
box('Turntable', 0, 76, 7, 60, 12, 39, iron, 4, 2)
box('Counterweight', 27, 93, -4, 36, 26, 42, copper, 5, 2)
box('Cab', -13, 97, 11, 40, 35, 36, gold, 6, 3)
box('Front window', -13, 101, 12, 32, 17, 5, iron, 3)
box('Reflection', -13, 106, 13, 30, 3, 2, gray)
box('Frame', -17, 100, 14, 3, 20, 4, copper)
hazard(-13, 86, 13, 3)
brace('Boom', (-12, 95), (-123, 151), -10, 6, 20, gold)
brace('Jib', (-5, 113), (-118, 163), -12, 5, 20, copper)
for i in range(9):
    x, y = -119+12*i, 155-6*i
    brace('Lace', (x, y), (x+9, y+3+i*.55), -14, 3, 12, rust)
    brace('Lace', (x+9, y+3+i*.55), (x+12, y-6), -14, 3, 12, rust)
disc('Pulley', -122, 158, 0, 9, 26, gold)
disc('Hub', -122, 158, 2, 4, 17, iron)
box('Mast', 7, 127, -10, 5, 71, 8, rust)
box('Beacon', 7, 165, -10, 4, 4, 6, warning)
for y in (151, 158):
    brace('Stay', (7, y), (-115, 163), -13, 1.5, 3, black)
    brace('Stay', (7, y), (39, 99), -13, 2, 3, black)

section('05  •  Grab', 1560)
for dx in (-4, 4):
    box('Cable', dx, 55, -4, 1.6, 110, 2, black)
box('Winch', 0, -2, 5, 26, 18, 17, copper, 4, 1)
hazard(0, -1, 6, 2)
for s in (-1, 1):
    plate('Claw', [(s*x, y) for x, y in [(4, -7), (14, -8), (24, -23), (20, -35),
                                         (11, -40), (17, -25)]], 2, 10, steel)
    disc('Hinge', 10*s, -11, 5, 4, 12, gold)

section('06  •  Vark’s citadel', 2250)
wine, basalt, plum = '862338', '241529', '4b2237'
box('Cliff', 0, -60, -6, 458, 93, 120, basalt, 26, 7)
box('Outer wall', 0, -12, 0, 377, 86, 96, plum, 14, 4)
for y in (-37, -31, 24):
    box('Wall course', 0, y, 4, 380, 4, 30, copper)
for side in [-1, 1]:
    for i, (x, h) in enumerate([(168, 64), (112, 90), (61, 129)]):
        x *= side
        z = 10 + i*11
        box('Bastion', x, h/2-34, z, 45, h+67, 67, iron, 10, 4)
        box('Buttress', x, h/2-31, z+3, 28, h+46, 37, plum, 5, 2)
        box('Furnace', x, 5, z+5, 18, 57, 17, black, 4)
        for dx in [-6, 0, 6]:
            box('Flue', x+dx, 2, z+7, 3, 48, 6, warning)
            box('Coals', x+dx, -12, z+8, 1.5, 17, 3, orange)
        for y in [-12, 20]:
            box('Tie bar', x, y, z+9, 21, 2, 5, rust)
        if i:
            for dx in range(-10, 11, 5):
                box('Arrow slit', x+dx, h-33, z+5, 2, 10, 3, orange if dx in [-5, 10] else black)
            box('Lip', x, h-42, z+6, 32, 3, 22, copper)
        if i == 2:
            box('Banner', x, 57, z+4, 17, 47, 5, wine)
            for s in [-1, 1]:
                brace('Chevron', (x+7*s, 61), (x, 53), z+5, 3, 2, gold)
                box('Braid', x+8*s, 57, z+6, 1.5, 46, 3, copper)
        box('Collar', x, h-14, z+6, 48, 10, 73, wine, 4, 1)
        box('Parapet', x, h-6, z+4, 52, 6, 74, copper, 2)
        for j in range(-2, 3):
            box('Slit', x+9*j, h-14, z+7, 3, 4, 3, orange)
        for dx in [-15, 15]:
            plate('Spire', [(x+dx-6, h-5), (x+dx+6, h-5), (x+dx+dx*.32, h+19+i*7)],
                  z-3, 28, wine)
        box('Chimney', x, h, z-10, 12, 25, 18, iron)
        box('Flame', x, h+11, z-9, 3, 6, 6, orange)
        for y in (-30, -37):
            box('Iron belt', x, y, z+9, 53, 5, 71, rust)
    plate('Horn', [(15*side, 56), (33*side, 49), (82*side, 151), (46*side, 111)],
          37, 18, copper, 2)
    brace('Horn edge', (22*side, 71), (79*side, 146), 38, 3, 4, gold)
    plate('Ramp', [(39*side, 0), (143*side, -53), (162*side, -78), (41*side, -36)],
          51, 36, basalt)
    for x in (94, 146, 196):
        box('Lava channel', x*side, -59, 9, 8, 111, 12, warning)
        box('Molten ore', x*side, -58, 11, 3, 111, 3, orange)
box('Keep', 0, 22, 39, 86, 144, 130, basalt, 21, 7)
box('Blast gate', 0, 3, 42, 74, 88, 46, wine, 15, 3)
box('Mouth', 0, -3, 44, 63, 80, 14, black, 13)
for x in range(-25, 26, 10):
    box('Gate grille', x, -5, 45, 4, 61, 5, warning)
    box('Firebox', x, -17, 46, 2, 29, 3, orange)
for y in range(-21, 26, 15):
    box('Crossbar', 0, y, 48, 65, 3, 6, rust)
for side in [-1, 1]:
    box('Hinge', 35*side, 1, 49, 7, 61, 16, iron, 2)
    for y in range(-18, 30, 12):
        disc('Stud', 35*side, y, 50, 2.5, 5, copper, 8)
    for j in range(5):
        box('Gallery', (5+j*7)*side, 42, 43, 4, 5, 6, orange)
    for j in range(3):
        box('Parapet lamp', side*(56+10*j), -30, 105, 5, 3, 4, orange)
box('Runway', 0, -31, 103, 172, 12, 105, plum, 5, 2)
box('Runway light', 0, -31, 104, 151, 3, 3, orange)
badge(0, 66, 46)

section('07  •  Royal bridge', 2930)
box('Lintel', 0, 137, -12, 740, 56, 38, basalt)
box('Sill', 0, -126, 19, 800, 88, 37, iron)
for side in [-1, 1]:
    def mirrored(name, xy, z, depth, tint):
        plate(name, [(x*side, y) for x, y in xy], z, depth, tint)

    mirrored('Armour', [(136, 139), (370, 139), (370, -88), (243, -88), (223, 25)], 0, 38, basalt)
    mirrored('Enamel', [(148, 143), (278, 143), (260, -89), (218, 26)], 9, 22, wine)
    brace('Window trim', (144*side, 131), (219*side, 23), 12, 7, 13, gold)
    brace('Sill trim', (219*side, 24), (237*side, -86), 12, 6, 13, copper)
    for j in range(3):
        brace('Blade', ((258+j*18)*side, 117), ((195+j*13)*side, 72-j*32), 14, 11, 12, copper)
        brace('Running light', ((246+j*18)*side, 109), ((196+j*13)*side, 73-j*32), 16, 3, 4, orange)
    brace('Canopy spar', (66*side, -99), (160*side, 136), -10, 8, 17, iron)
    brace('Spar trim', (69*side, -99), (163*side, 136), -8, 2, 7, gold)
    box('Console', 189*side, -93, 30, 154, 77, 51, wine, 14, 4)
    box('Grille', 189*side, -71, 33, 134, 20, 7, iron, 4)
    for j in range(14):
        box('Light', (129+j*9)*side, -72, 34, 3, 9, 3, orange)
box('Command chair', -240, -33, 49, 118, 258, 48, basalt, 27, 7)
box('Upholstery', -221, -44, 55, 85, 251, 16, wine, 23, 3)
for dx in [-21, 0, 21]:
    box('Fluting', -221+dx, -16, 58, 18, 169, 5, red, 7, 2)
box('Collar', -220, 32, 63, 101, 19, 11, copper, 4, 2)
badge(-210, 31, 69)
save('Cinema')
