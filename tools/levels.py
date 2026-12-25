"""Foreground sets: blender -b --factory-startup --python-exit-code 1 -P tools/levels.py"""
import sys
from math import cos, sin, tau
from pathlib import Path
import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from geometry import box, plate, section, save

bpy.ops.wm.read_factory_settings(use_empty=True)
black, iron, steel, white = '101621', '283345', '67788a', 'd4decd'
gold, yellow, red, cyan = 'f7a329', 'ffed7e', 'e5381c', '70faff'
navy, blue, rust, sand = '1c334b', '43729d', '963e24', 'cb9054'
coal, basalt, brass = '271927', '4b2e3b', 'b77332'


def disc(name, x, y, z, r, depth, paint):
    plate(name, [(x+r*cos(i*tau/12), y+r*sin(i*tau/12)) for i in range(12)], z, depth, paint)


def stripe(x, y, z, paint):
    plate('Stripe', [(x-4, y-3), (x, y-3), (x+4, y+3), (x, y+3)], z, 2, paint)


# The deck surface lies at y=0. All three profiles retain the same
# bright lip so the thin background rails never look like footholds.
section('01   Cell block balcony', 0)
box('Chassis', 0, -6, 12, 96, 12, 42, navy, 3, 1)
for x in [-35, 0, 35]:
    box('Panel', x, -7, 16, 25, 10, 4, blue, 2, 1)
    box('Strip light', x, -7, 17, 15, 2, 2, cyan)
for x in [-44, -15, 15, 44]:
    box('Upright', x, 13, -25, 4, 28, 4, steel)
box('Safety rail', 0, 26, -24, 96, 3, 5, cyan)
box('Threshold', 0, -2, 17, 96, 3, 6, gold)

section('02   Salvaged freight pod', 125)
box('Shell', 0, -10, 11, 96, 20, 42, rust, 2, 1)
for i in range(-5, 6):
    box('Rib', 8*i, -11, 14, 4, 15, 5, sand, 1)
for x in [-43, 43]:
    box('Bracket', x, -11, 16, 8, 21, 6, iron, 2)
    disc('Hook', x, -10, 18, 3, 3, white)
box('Wear plate', 0, -4, 17, 96, 6, 4, black)
for x in range(-38, 45, 10):
    stripe(x, -4, 18, yellow)
box('Threshold', 0, -1, 19, 96, 2, 5, gold)

section('03   Obsidian rampart', 250)
box('Beam', 0, -5, 14, 96, 10, 45, coal)
for x in [-36, -12, 12, 36]:
    plate('Corbel', [(x-12, -4), (x-7, -15), (x, -20), (x+7, -15), (x+12, -4)], 16, 16, basalt, 2)
    box('Seal', x, -9, 18, 7, 7, 3, brass, 2)
    box('Ember', x, -9, 19, 3, 4, 2, red)
    box('Parapet', x, 7, -22, 14, 17, 9, basalt, 2)
    box('Cap', x, 15, -20, 16, 4, 9, brass)
box('Threshold', 0, -2, 18, 96, 3, 5, gold)

section('04   Sentinel chassis', 375)
box('Armour', 0, 1, 12, 57, 41, 28, navy, 9, 3)
box('Visor', 0, 11, 16, 40, 13, 9, black, 4)
box('Eye', 0, 11, 17, 30, 4, 3, red)
box('Pupil', -8, 11, 18, 6, 4, 3, yellow)
for s in [-1, 1]:
    box('Fin', 18*s, 21, 0, 6, 20, 9, white, 2)
    box('Thruster', 18*s, -18, 8, 14, 16, 16, steel, 4, 1)
    box('Exhaust', 18*s, -26, 6, 10, 4, 10, cyan)
    box('Pauldron', 31*s, 4, 16, 18, 30, 23, white, 5, 2)
    box('Rank', 31*s, 7, 17, 17, 5, 2, blue)
    disc('Pivot', s*29, -7, 20, 9, 5, iron)
    disc('Rivet', s*29, -7, 21, 4, 3, cyan)
disc('Collar', 0, -6, 18, 12, 6, steel)
disc('Reactor', 0, -6, 19, 8, 3, cyan)

section('05   Convoy gun truck', 500)
box('Undercarriage', 0, 13, 4, 85, 15, 28, black, 3)
box('Fender', 0, 19, 10, 86, 11, 12, sand, 3, 1)
plate('Cab', [(-40, 21), (-33, 38), (-13, 38), (-12, 20)], 8, 19, rust, 2)
plate('Windscreen', [(-36, 27), (-31, 35), (-19, 35), (-19, 27)], 10, 4, navy)
for x in [-27, 8, 28]:
    disc('Tyre', x, 10, 14, 10, 10, black)
    disc('Hub', x, 10, 16, 6, 4, steel)
    disc('Axle', x, 10, 17, 3, 3, rust)
box('Lamp', -41, 21, 11, 6, 5, 5, yellow)
for x in [-6, 3, 12, 21, 30]:
    stripe(x, 21, 12, black)

for i, (name, hull, edge, light) in enumerate([
        ('Cell', navy, blue, cyan), ('Wreck', rust, sand, gold), ('Bastion', coal, basalt, red)]):
    section(f'0{i+6}   {name} embrasure', 620+i*95)
    box('Recess', 0, 25, -5, 72, 58, 12, hull, 6, 2)
    box('Shadow', 0, 23, -3, 56, 49, 4, black, 4)
    for s in [-1, 1]:
        box('Jamb', 31*s, 22, 2, 8, 52, 8, edge, 2)
        for y in [6, 36]:
            box('Signal', 31*s, y, 4, 3, 11, 4, light)
    box('Lintel', 0, 51, 4, 67, 8, 10, edge, 2)
    if i == 0:
        for x in range(-22, 24, 9):
            box('Bars', x, 23, -1, 3, 47, 2, iron)
    elif i == 1:
        for x in range(-24, 26, 10):
            stripe(x, 51, 6, black)
        disc('Tyre', 35, 5, 7, 12, 6, black)
        disc('Hub', 35, 5, 8, 6, 3, sand)
    else:
        for x in [-28, 28]:
            plate('Spire', [(x-5, 55), (x, 72), (x+5, 55)], 4, 8, brass)
        box('Sigil', 0, 51, 6, 12, 10, 6, brass, 4)

save('Levels')
