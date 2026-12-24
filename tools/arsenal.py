"""Build the field equipment: blender -b --factory-startup --python-exit-code 1 -P tools/arsenal.py"""
import sys
from math import cos, sin, tau
from pathlib import Path

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from geometry import box, plate, save, section

bpy.ops.wm.read_factory_settings(use_empty=True)
black, iron, steel, zinc, bone = '14131c', '363942', '647080', 'a4acac', 'ffe4aa'
oxide, red, copper, gold = '702b25', 'cc3b23', 'bd6734', 'f6ad39'
mint, cold, glow, fire = '73ffeb', '27789b', '26dfff', 'ff481c'
olive, khaki = '677340', 'ccd176'


def disc(name, x, y, z, r, depth, paint, n=12):
    plate(name, [(x + r*cos(i*tau/n), y + r*sin(i*tau/n)) for i in range(n)], z, depth, paint)


def caution(x, y, z, stripes):
    box('Warning plate', x, y, z, stripes*7+4, 7, 2, black)
    for i in range(stripes):
        u = x - stripes*3.5 + i*7
        plate('Enamel', [(u-1, y-3), (u+2, y-3), (u+6, y+3), (u+3, y+3)], z+1, 1, gold)


# Each grip seats at the hand pivot used by the pulse rifle.
def grip(paint):
    plate('Stock', [(-8,-5), (-9,3), (5,4), (7,-2), (-4,-3)], 2, 5, iron, .6)
    plate('Grip', [(1,-8), (4,0), (8,0), (6,-8)], 2, 5, copper)
    box('Action', 9, 0, 3, 17, 10, 7, paint, 2, .8)
    box('Breech', 8, 0, 4, 11, 5, 2, black)
    for i in range(3):
        box('Cooling fin', 5+i*3, 0, 5, 1.5, 3, 2, zinc)


section('Vulcan', 0)
grip(gold)
disc('Belt drum', 11, -5, 5, 5, 8, iron)
disc('Cover', 11, -5, 6, 3, 2, gold)
disc('Clamp', 11, -5, 7, 1, 2, black)
for i in [-3, 0, 3]:
    box('Barrel', 23, i, 2, 20, 2, 5, zinc)
for x in [17, 28]:
    box('Rotor', x, 0, 4, 4, 11, 9, iron, 1)
    box('Bearing', x, 1, 5, 2, 7, 2, copper)

section('Arc emitter', 54)
grip(cold)
box('Power cell', 13, -5, 2, 6, 7, 6, glow, 1)
box('Core', 22, 0, 2, 15, 5, 6, mint, 2)
for side in [-1, 1]:
    plate('Fork', [(14,side*3), (21,side*8), (31,side*5), (32,side*3),
                   (24,side*4), (18,side*2)], 3, 6, steel, .4)
    box('Contact', 30, side*4, 4, 4, 3, 7, mint)
for x in [18, 22, 26]:
    box('Inductor', x, 0, 4, 2, 8, 3, cold)

section('Railgun', 108)
grip(bone)
box('Optics', 9, 7, 2, 12, 4, 5, black, 1)
box('Rangefinder', 13, 7, 3, 3, 3, 3, fire)
box('Accelerator', 25, 0, 2, 26, 6, 5, iron)
box('Slit', 25, 0, 3, 23, 1.5, 2, fire)
for side in [-1, 1]:
    box('Rail', 24, side*3, 4, 25, 2, 5, bone)
box('Brake', 36, 0, 4, 4, 10, 6, steel, 1)

section('Scatter cannon', 162)
grip(red)
box('Pump', 16, -4, 4, 13, 5, 8, oxide, 1)
for x in range(12, 22, 3):
    box('Rib', x, -4, 5, 1, 4, 2, zinc)
for y in [-1, 4]:
    box('Chamber', 21, y, 3, 14, 4, 7, steel)
    box('Vent', 21, y, 4, 10, 1, 2, black)
plate('Choke', [(23,-5), (30,-7), (30,8), (23,6)], 5, 10, red, 1)
box('Rim', 30, .5, 5, 3, 16, 11, iron, 1)

section('Salvage walker', 226)
for side in [-1, 1]:
    x = side*18
    box('Jack', x, 17, 6, 12, 24, 17, black, 3)
    box('Piston', x, 14, 9, 7, 18, 6, zinc)
    box('Greave', x, 10, 11, 15, 11, 18, copper, 2, 1)
    box('Tread', x, 4, 12, 23, 7, 19, iron, 2)
    for u in [-7, 0, 7]:
        disc('Roller', x+u, 4, 13, 2.5, 3, steel)
    disc('Drive', x, 24, 10, 9, 13, iron)
    disc('Wheel', x, 24, 12, 6, 4, zinc)
    disc('Hub', x, 24, 13, 3, 2, black)
box('Belly', 0, 19, 8, 32, 19, 28, steel, 5, 1)
plate('Apron', [(-16,18), (12,18), (19,30), (-21,33)], 14, 6, gold, 1)
caution(-1, 25, 15, 3)
box('Fuel', -21, 37, 1, 12, 18, 15, oxide, 3, 1)
box('Stack', -21, 49, 0, 6, 11, 6, steel)
box('Hood', -21, 55, 1, 9, 4, 8, black)
for y in [34, 40]:
    box('Strap', -21, y, 3, 14, 2, 17, zinc)
box('Floodlight', 19, 31, 12, 9, 7, 8, iron, 2)
box('Lens', 20, 32, 13, 5, 3, 2, mint)

section('Rotary cannon', 288)
grip(steel)
for y in [-4, 3]:
    box('Auger', 22, y, 5, 18, 6, 11, iron, 2)
    box('Insulation', 21, y, 6, 8, 5, 6, gold)
    box('Muzzle', 31, y, 6, 5, 7, 11, zinc, 1)
    box('Bore', 32, y, 7, 3, 4, 4, black)
disc('Magazine', 7, 0, 6, 9, 11, black)
disc('Hub', 7, 0, 7, 6, 2, copper)
disc('Bolt', 7, 0, 8, 3, 2, iron)

section('Fragmentation grenade', 337)
disc('Shell', 0, 0, 2, 5.5, 6, iron, 8)
for x in [-3, 0, 3]:
    for y in [-3, 0, 3]:
        box('Fragment', x, y, 3, 2.5, 2.5, 3, khaki if y > 0 else olive, .5)
box('Fuse', 0, 6, 2, 5, 3, 5, zinc)
box('Lever', 2, 7, 3, 7, 1.5, 4, gold)
box('Igniter', -2, 7, 4, 2, 2, 3, fire)

section('Pillbox', 397)
box('Bastion', 0, 17, 10, 42, 34, 26, iron, 4, 1)
box('Turret', 4, 38, 6, 34, 17, 21, olive, 5, 1)
box('Sight', 0, 41, 8, 21, 5, 4, black)
box('Glass', -3, 41, 9, 12, 2, 3, fire)
box('Barrel', -23, 32, 7, 34, 5, 8, steel)
box('Muzzle brake', -37, 32, 9, 9, 8, 11, iron, 1)
for x in [-28, -23, -18]:
    box('Cooling rib', x, 32, 8, 2, 7, 9, black)
for x in [-18, 18]:
    box('Brace', x, 16, 13, 9, 33, 12, steel, 2, 1)
    box('Foot', x, 3, 15, 15, 7, 20, black, 1)
    for y in [10, 26]:
        disc('Bolt', x, y, 14, 2, 3, zinc, 6)
box('Mantlet', 0, 25, 13, 29, 16, 8, olive, 3, 1)
caution(0, 25, 14, 3)
box('Cooling port', 0, 10, 13, 25, 12, 5, black, 2)
for x in range(-9, 10, 4):
    box('Heat sink', x, 10, 14, 2, 7, 2, fire)

section('Pulse mine', 463)
box('Skid', 0, 4, 4, 35, 7, 16, black, 2)
box('Ceramic guard', 0, 11, 6, 27, 15, 18, red, 4, 1)
for x in [-11, 11]:
    box('Electrode', x, 10, 7, 5, 18, 13, zinc, 1)
disc('Dynamo', 0, 10, 9, 9, 6, iron)
disc('Anode', 0, 10, 10, 6, 3, fire)
disc('Core', 0, 10, 11, 3, 3, bone)

section('Laser winch', 524)
for x in [-11, 11]:
    box('Suspension', x, 67, -2, 4, 123, 6, iron)
    for y in range(14, 120, 27):
        box('Clamp', x, y, 0, 6, 7, 8, steel)
box('Housing', 0, 6, 7, 41, 20, 19, steel, 5, 1)
caution(0, 9, 8, 4)
box('Head', 0, -3, 8, 23, 12, 16, iron, 3)
box('Lens', 0, -7, 9, 11, 5, 12, fire, 2)
for x in [-16, 16]:
    box('Shield', x, -4, 9, 7, 14, 17, red, 2, 1)

section('Sniper perch', 592)
for x in [-19, 19]:
    box('Scaffold', x, 34, 1, 6, 68, 11, steel)
    box('Shoe', x, 3, 3, 15, 7, 14, black)
    for y in [16, 47]:
        box('Collar', x, y, 3, 10, 6, 13, copper)
for y in [5, 33]:
    plate('Girder', [(-18,y), (-18,y+6), (19,y+32), (19,y+26)], -2, 4, iron)
box('Gantry', 0, 63, 5, 64, 10, 20, iron, 2)
caution(0, 64, 6, 6)

section('Field kit', 663)
box('Handle', 0, 8, 1, 11, 6, 5, steel, 2)
box('Case', 0, 0, 6, 24, 16, 13, olive, 3, 1)
for x in [-9, 9]:
    box('Latch', x, 0, 7, 3, 15, 14, iron)
for w, h in [(11, 4), (4, 11)]:
    box('Cross', 0, 0, 8, w, h, 2, mint)

section('Flamethrower', 708)
grip(oxide)
box('Pressure tank', 6, 4, 6, 23, 8, 10, red, 3, .7)
for x in [0, 12]:
    box('Tank band', x, 4, 7, 3, 9, 12, zinc, 1)
plate('Feed hose', [(7,-2), (11,-10), (22,-10), (26,-2), (23,-2), (20,-7), (13,-7), (10,-2)], 5, 3, copper)
box('Pipe', 22, 0, 3, 19, 5, 6, steel)
plate('Heat shield', [(22,3), (30,6), (30,-6), (22,-3)], 5, 9, gold, .6)
for x in (24, 27):
    box('Slots', x, 0, 6, 1.5, 5, 2, oxide)
box('Burner', 31, 0, 6, 3, 12, 12, iron, 1)
box('Pilot light', 33, -2, 4, 3, 4, 5, fire)

section('Rocket launcher', 770)
grip(olive)
plate('Backblast cone', [(-13,7), (-5,4), (-5,-4), (-13,-7)], 5, 12, iron, 1)
box('Launch tube', 11, 1, 5, 41, 12, 12, olive, 3, 1)
box('Upper rail', 12, 6, 6, 35, 2, 3, khaki)
box('Sight', 7, 9, 3, 12, 5, 6, black, 1)
box('Lock indicator', 12, 9, 4, 3, 3, 4, mint)
for x in (-7, 21, 33):
    box('Reinforcing ring', x, 1, 7, 4, 15, 15, zinc if x == 21 else steel, 1)
box('Arming strip', 28, 1, 6, 4, 12, 11, red)
caution(5, 0, 7, 2)

section('Combat knife', 825)
box('Wrap', -1, 0, 2, 9, 4, 4, black, 1)
box('Guard', 3, 0, 3, 2, 9, 5, copper)
plate('Blade', [(4,3), (20,3), (14,-2), (4,-2)], 2, 2, zinc)
plate('Honed edge', [(4,0), (14,0), (20,3), (14,-2), (4,-2)], 3, 1, mint)

# Enemy torsos share the articulated shin and weapon mounts of the infantry.
def helmet(shell, visor):
    box('Gorget', 0, 29, 6, 18, 8, 14, black, 2)
    plate('Helmet', [(-9,33), (-8,42), (-3,46), (6,45), (11,40), (7,32)], 7, 15, shell, 1)
    plate('Brow', [(-3,40), (12,41), (9,37), (-2,36)], 9, 4, black)
    box('Optics', 5, 38, 10, 9, 2, 3, visor)
    box('Rebreather', 6, 33, 8, 8, 6, 11, steel, 2)
    disc('Valve', 7, 33, 9, 3, 3, zinc, 6)


section('Jetpack raider', 868)
box('Flight suit', 1, 22, 5, 15, 19, 12, iron, 3)
plate('Ballistic vest', [(-7,28), (10,30), (8,18), (2,15), (-6,20)], 7, 13, cold, .8)
helmet(bone, glow)
plate('Fin', [(-19,22), (-22,49), (-13,42), (-7,29)], 1, 5, red, .8)
box('Turbine', -12, 25, 8, 12, 25, 18, steel, 4, 1)
box('Intake', -12, 32, 9, 11, 8, 6, cold, 2)
for y in [29, 32, 35]:
    box('Vane', -12, y, 10, 8, 1, 2, mint)
plate('Exhaust', [(-16,17), (-9,17), (-6,10), (-19,10)], 9, 18, black)
box('Thruster', -12, 10, 10, 12, 3, 17, glow)
disc('Pauldron', 0, 25, 10, 6, 7, bone, 8)
disc('Insignia', 0, 25, 11, 3, 2, red, 6)

section('Demolition trooper', 922)
box('Blast suit', 0, 22, 7, 22, 23, 17, oxide, 4, 1)
helmet(gold, fire)
box('Brim', 1, 41, 9, 24, 4, 17, gold, 1)
box('Flak collar', -4, 31, 10, 17, 7, 19, steel, 2)
box('Charge rack', -12, 22, 4, 14, 26, 13, black, 3)
for y in (16, 27):
    disc('Charge', -14, y, 8, 6, 9, red, 8)
    disc('Hub', -14, y, 9, 3, 4, gold, 6)
disc('Shield', -1, 24, 12, 8, 5, gold, 8)
caution(0, 24, 13, 1)
box('Roller chute', 10, 12, 10, 15, 13, 16, steel, 3)
disc('Drum', 11, 12, 11, 5, 3, black)
disc('Fuse', 11, 12, 12, 3, 3, fire)

section('Rolling charge', 966)
disc('Tire', 0, 0, 4, 9, 8, black)
disc('Case', 0, 0, 5, 7, 5, red, 8)
for x in (-5, 5):
    box('Clamp', x, 0, 6, 2, 8, 2, zinc)
disc('Detonator', 0, 0, 7, 3, 4, fire, 8)

save('Arsenal')
