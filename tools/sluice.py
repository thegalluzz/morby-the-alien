"""Floodgate machinery: blender -b --factory-startup --python-exit-code 1 -P tools/sluice.py"""
import sys
from math import cos, sin, tau, hypot
from pathlib import Path

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from geometry import box, plate, save, section

bpy.ops.wm.read_factory_settings(use_empty=True)
black, iron, steel, zinc = '10171e', '283335', '59676a', 'adb7a8'
concrete, ivory, ochre, sun = 'a29576', 'ffe9a8', 'd7973f', 'ffbd31'
oxide, copper, red, lamp = '723228', 'c87037', 'c43c25', 'ff501c'
pine, green, jade, blue = '1c3837', '3b6662', '689888', '65c7d7'
fern, moss = '52642e', 'a4ad4b'


def disc(name, x, y, z, radius, depth, paint, n=12):
    plate(name, [(x + radius*cos(i*tau/n), y + radius*sin(i*tau/n)) for i in range(n)], z, depth, paint)


def bar(name, x, y, u, v, z, w, depth, paint):
    scale = w / (2 * hypot(u-x, v-y))
    a, b = (y-v)*scale, (u-x)*scale
    plate(name, [(x+a,y+b), (x-a,y-b), (u-a,v-b), (u+a,v+b)], z, depth, paint)


def caution(x, y, z, n):
    box('Rubber', x, y, z, n*8+5, 8, 3, black)
    for i in range(n):
        x0 = x - n*4 + i*8
        plate('Safety yellow', [(x0-1,y-4), (x0+3,y-4), (x0+8,y+4), (x0+4,y+4)], z+1, 2, ochre)


def gauge(x, y, z, r):
    for i, paint in enumerate([black, copper, ivory]):
        disc('Manometer', x, y, z+i, r-i*1.6, 3, paint)
    bar('Needle', x-1, y-2, x+3, y+4, z+3, 2, 1, red)


def badge(x, y, z):
    plate('Enamel shield', [(x-12,y+10),(x+12,y+10),(x+10,y-4),(x,y-12),(x-10,y-4)], z, 3, red, 1)
    plate('Vark insignia', [(x-9,y+6),(x,y),(x+9,y+6),(x+6,y-2),(x,y-8),(x-6,y-2)], z+1, 2, ivory)
    plate('Eye', [(x-3,y+7),(x+3,y+7),(x,y+3)], z+1, 2, ivory)


# The deck's Y=0, Z=0 lip is also the collision plane. Rails sit on the
# far side so a running silhouette always reads against the scenery.
section('01   Inspection grating')
box('Underframe', 0, -6, -2, 96, 7, 17, black)
box('Fascia', 0, -6, -1, 96, 4, 3, green)
for i in [-44,-22,0,22,44]:
    box('Stanchion', i, 13, -17, 2, 29, 3, iron)
    box('Splice', i, -6, 0, 4, 6, 3, steel)
    box('Pin', i, -5, 1, 2, 2, 1, zinc)
for y in [15,26]:
    box('Handrail', 0, y, -16, 94, 2, 3, iron)
box('Rail cap', 0, 27, -16, 94, 1, 3, copper)
box('Safety edge', 0, -1.5, 0, 96, 3, 16, sun)
box('Enamel lip', 0, 0, .5, 96, 1.5, 3, ivory)
for x in [-42,42]:
    for dx in [-3,2]:
        bar('Stripe', x+dx, -8, x+dx+3, -3, 1, 2.5, 2, ochre)

section('02   Waterline trestle', 96)
for s in [-1,1]:
    bar('Footing', s*20, 1, s*14, 53, -4, 6, 10, iron)
    bar('Knee', s*13, 30, s*32, 50, -6, 4, 8, green)
    box('Flange', s*20, 4, -2, 13, 6, 17, steel, 1)
    box('Anchor', s*20, 7, -1, 7, 3, 10, copper)
bar('Cross brace', -17, 8, 16, 44, -7, 4, 6, steel)
box('Copper pipe', -12, 27, -2, 5, 48, 7, copper)
for y in [12,36]:
    box('Coupling', -12, y, -1, 8, 4, 10, oxide)
for y in [18,23,28]:
    box('Water mark', 17, y, -2, 6, 2, 4, ivory)

section('03   Pump house', 232)
box('Plinth', 0, 4, -6, 148, 18, 30, iron, 3)
box('Concrete', -4, 61, -9, 130, 116, 35, concrete, 6, 2)
box('Extension', 12, 97, -15, 73, 91, 48, green, 7, 2)
box('Coping', 12, 144, -9, 80, 6, 44, iron, 2)
for i in range(5):
    x = -16+i*14
    box('Window', x, 130, -8, 11, 12, 8, black, 1)
    box('Glass', x, 130, -7, 9, 9, 3, blue if i in (0,3) else steel)
    box('Mullion', x, 130, -6, 10, 2, 2, iron)
box('Machinery recess', -7, 56, -6, 110, 106, 9, pine, 5)
box('Intake', -18, 75, -4, 69, 65, 12, green, 6, 2)
disc('Collar', -18, 75, 0, 29, 7, oxide, 16)
disc('Rim', -18, 75, 1, 26, 5, concrete, 16)
disc('Vent', -18, 75, 2, 23, 4, black, 16)
for y in range(12,40,5):
    box('Louver', -18, y, -3, 61, 3, 6, steel)
for x in [25,41,59]:
    h = 92 if x == 59 else 111
    box('Pressure pipe', x, h*.5, 0, 12, h, 15, copper if x==41 else oxide, 3)
    box('Sunlight', x-3, h*.5, 1, 2, h-9, 4, ochre)
    for y in [18,45,87]:
        box('Flange', x, y, 3, 16, 5, 19, iron, 1)
box('Coping', -4, 117, 0, 137, 8, 30, iron, 2)
box('Fascia', -4, 115, 2, 132, 3, 4, oxide)
for x in [-61,-52,-44,27,34]:
    length = x*x%31+8
    bar('Vine', x, 119, x-4, 119-length, 5, 4, 5, fern)
    for dy in range(4,length,7):
        bar('Leaf', x-2, 119-dy, x+3, 115-dy, 6, 3, 3, moss)

section('04   Firing gallery', 381)
box('Bulkhead', 0, 29, -14, 91, 68, 27, green, 6, 2)
box('Recess', 0, 24, -10, 63, 54, 18, black, 5)
for s in [-1,1]:
    box('Frame', 33*s, 24, -6, 10, 58, 24, steel, 2, 1)
    box('Lift rod', 33*s, 24, -4, 4, 46, 8, zinc)
    for y in [6,41]:
        box('Retainer', 33*s, y, -3, 10, 7, 12, oxide, 1)
        disc('Bolt', 33*s, y, -2, 2, 3, ochre, 6)
    box('Drain', 41*s, 25, -10, 5, 49, 7, copper)
box('Rain hood', 0, 59, 1, 99, 14, 32, iron, 3, 1)
box('Fascia', 0, 62, 2, 96, 4, 8, jade)
box('Lamp housing', 0, 56, 3, 26, 6, 4, black)
for s in [-1,1]:
    caution(s*30, 56, 3, 2)
box('Sill', 0, 1, -3, 84, 6, 22, oxide, 2)

section('05   Telescoping shutter', 475)
box('Slat', 0, 9, 0, 56, 19, 5, iron, 2)
box('Pressing', 0, 9, 1, 53, 14, 3, green, 2, 1)
for x in [-21,21]:
    box('Runner', x, 10, 2, 4, 16, 3, steel)
box('Rib', 0, 15, 2, 49, 2, 3, jade)
box('Reflector', 0, 6, 2, 18, 3, 3, ochre)

section('06   Sluice lift', 593)
for s in [-1,1]:
    box('Tower', s*27, 105, -24, 12, 216, 18, iron)
    box('Rail', s*27, 105, -22, 6, 216, 10, copper)
    for y in [8,42,76,110,144,178,212]:
        box('Clip', s*27, y, -18, 13, 6, 15, steel)
box('Housing', 0, 172, 14, 76, 35, 44, pine, 5, 2)
box('Crown', 0, 188, 15, 82, 9, 39, steel, 2)
box('Brake', 0, 156, 17, 72, 10, 30, iron, 2)
caution(0, 156, 18, 7)
for s in [-1,1]:
    box('Signal', s*26, 172, 15, 14, 19, 7, black, 3)
    disc('Bulb', s*26, 172, 16, 5, 3, red)
badge(0, 173, 17)

section('07   Reinforced dam gate', 691)
box('Shutter', 0, 81, 5, 48, 164, 32, black, 4)
for i in range(4):
    y = 21+i*40
    box('Armor', 0, y, 8, 44, 37, 14, green, 3, 1)
    box('Recess', 0, y, 10, 32, 27, 4, pine, 2)
    bar('Truss', -15, y-11, 15, y+11, 11, 7, 5, steel)
    for s in [-1,1]:
        disc('Rivet', s*15, y+s*11, 12, 2, 3, zinc, 6)
for s in [-1,1]:
    box('Piston', s*22, 81, 15, 7, 162, 16, copper, 1)
    box('Edge', s*22-2, 81, 16, 2, 160, 4, ochre)
    for y in [9,56,104,152]:
        box('Clamp', s*22, y, 17, 10, 8, 20, iron, 1)
caution(0, 8, 17, 5)
disc('Stop', 0, 78, 13, 17, 6, black)
disc('Stop', 0, 78, 14, 14, 4, red)
box('No entry', 0, 78, 15, 20, 5, 3, ivory)

section('08   Shear pin', 762)
box('Bracket', 10, 0, -5, 47, 33, 19, oxide, 4)
for y in [-13,13]:
    box('Ear', 14, y, -1, 31, 6, 16, copper, 1)
    disc('Bolt', 23, y, 0, 2, 3, zinc, 6)
for j, paint in enumerate([black, ochre, iron, red]):
    disc('Ring', 0, 0, j*2, 20-2.5*j, 7, paint)
for s in [-1,1]:
    bar('Cross', -7, s*7, 7, -s*7, 8, 4, 4, ivory)

section('09   Dredger', 873)
box('Crawler track', 1, 10, 11, 80, 21, 32, black, 9)
for x in [-27,-13,1,15,29]:
    disc('Wheel', x, 10, 13, 8, 5, steel, 10)
    disc('Hub', x, 10, 14, 5, 3, iron, 8)
    disc('Axle', x, 10, 15, 2, 3, copper, 6)
for x in range(-32,34,8):
    box('Cleat', x, 2, 14, 5, 3, 24, steel)
box('Base', 0, 21, 15, 84, 10, 37, oxide, 3, 1)
box('Fender', 0, 24, 16, 84, 4, 38, ochre, 1)
box('Boiler', 26, 44, 9, 26, 45, 28, copper, 8, 2)
for y in [32,53]:
    box('Band', 26, y, 11, 29, 6, 33, iron, 2)
box('Exhaust', 31, 64, 5, 10, 31, 13, steel, 2)
box('Cap', 31, 79, 6, 15, 5, 15, black, 1)
plate('Cab', [(-34,25),(-34,47),(-22,65),(4,65),(17,48),(17,25)], 12, 28, pine, 2)
box('Roof', -10, 65, 13, 34, 7, 30, jade, 2)
plate('Visor', [(-33,47),(-24,60),(0,60),(5,47)], 14, 6, black)
bar('Scan light', -27, 52, -7, 52, 16, 4, 3, lamp)
box('Intake armor', 6, 37, 16, 53, 36, 20, green, 6, 2)
disc('Rim', 10, 38, 17, 21, 8, copper, 16)
disc('Bore', 10, 38, 18, 18, 6, black, 16)
for i in range(8):
    a = tau*i/8
    disc('Bolt', 10+19*cos(a), 38+19*sin(a), 19, 1.5, 3, zinc, 6)
gauge(33, 40, 16, 9)
plate('Scoop', [(-50,3),(-38,22),(-29,22),(-35,3)], 21, 43, copper, 1)
box('Lip', -43, 4, 22, 19, 5, 45, zinc, 1)
caution(-13, 24, 18, 3)

section('10   Dredger ram', 974)
box('Cylinder', -13, 0, 4, 37, 11, 14, zinc, 2, 1)
box('Shroud', -11, 0, 6, 19, 16, 17, iron, 3, 1)
for x in [-16,-11,-6]:
    box('Rib', x, 0, 7, 3, 15, 17, copper, 1)
box('Muzzle', -33, 0, 7, 11, 18, 19, steel, 2, 1)
box('Bore', -37, 0, 8, 4, 12, 20, black)
disc('Pivot', 0, 0, 9, 8, 9, green)
disc('Bolt', 0, 0, 10, 4, 3, ivory, 6)

section('11   Twin-fan troop carrier', 1110)
plate('Fuselage', [(-64,-4),(-55,12),(-33,20),(35,20),(53,10),(58,-5),(32,-15),(-44,-15)], 3, 27, green, 2)
plate('Glass', [(-58,0),(-51,10),(-34,17),(-21,17),(-25,0)], 5, 6, black)
plate('Sunlight', [(-54,5),(-48,11),(-34,15),(-27,15),(-30,9)], 6, 2, blue)
bar('Windshield', -46, 0, -39, 15, 7, 3, 3, iron)
box('Bay', 6, 1, 5, 50, 29, 10, iron, 5, 1)
box('Troop deck', 6, 0, 7, 44, 23, 7, black, 3)
for x in [-9,6,21]:
    box('Helmet', x, -1, 8, 11, 11, 8, steel, 3, 1)
    box('Visor', x-2, 0, 9, 8, 3, 4, lamp)
box('Chin', -47, -10, 8, 22, 8, 12, oxide, 2)
box('Lamp', -54, -10, 9, 7, 4, 3, ivory)
for s in [-1,1]:
    x = 38*s
    box('Pylon', x, 19, 3, 17, 20, 23, iron, 3)
    box('Nacelle', x, 25, 8, 41, 12, 34, copper, 4, 1)
    box('Fan', x, 29, 9, 42, 4, 38, black)
    box('Winch', x, -14, 9, 18, 9, 19, iron, 2)
    caution(x, -13, 10, 2)
badge(42, 2, 8)

section('12   Hoisted demolition pack', 1240)
box('Hook', 0, 15, 3, 14, 11, 9, steel, 3)
box('Casing', 0, 0, 8, 42, 28, 22, oxide, 4, 1)
box('Charge', 0, 0, 10, 38, 19, 22, red, 3, 1)
for x in [-14,14]:
    box('Band', x, 0, 12, 5, 28, 27, iron, 1)
for s in [-1,1]:
    bar('Cross', -6, 6*s, 6, -6*s, 13, 3, 5, ivory)
caution(0, -11, 13, 2)

# At the spill channels the service road opens onto steel latticework.
# All the road tiles still meet at X = +/-48, Y = 0.
section('13   Riveted bridge span', 1340)
box('Deck', 0, -4, 17, 96, 9, 60, iron)
box('Running surface', 0, -.5, 16, 96, 1, 58, steel)
box('Box girder', 0, -9, 19, 96, 8, 24, pine)
box('Capping', 0, -6, 20, 96, 2, 4, copper)
box('Lower chord', 0, -36, 16, 96, 6, 14, iron)
box('Trim', 0, -35, 18, 96, 2, 3, green)
for x in [-36,-12,12,36]:
    box('Tread plate', x, 0, 15, 22, 1, 54, zinc if x == 12 else steel)
    bar('Web', x-12, -34 if x in (-36,12) else -11, x+12, -11 if x in (-36,12) else -34, 15, 6, 12, green)
for x in [-24,24]:
    box('Joint', x, -12, 21, 12, 11, 8, oxide, 2)
    for s in [-1,1]:
        disc('Rivet', x+3*s, -11, 22, 1.5, 3, zinc, 6)
    box('Post', x, 12, -32, 4, 32, 6, iron)
    box('Cap', x, 27, -31, 5, 6, 7, copper)
for y in [13,26]:
    box('Barrier', 0, y, -33, 96, 2, 4, green)
caution(0, -9, 21, 3)

section('14   Hydraulic jack', 1440)
box('Shaft', 0, 25, -5, 11, 50, 11, zinc)
box('Reflection', -3, 25, -4, 3, 50, 4, ivory)
box('Return line', 10, 25, -10, 4, 50, 6, copper)
box('Bearing', 0, 47, -1, 25, 7, 18, iron)
box('Rod end', 0, 44, -2, 17, 3, 16, oxide)

section('15   Jack cylinder', 1490)
box('Housing', 0, 17, -2, 23, 38, 22, green, 4, 1)
for y in [3,30]:
    box('Collar', 0, y, 0, 28, 8, 24, iron, 2)
    box('Coupling', 0, y+1, 1, 28, 3, 6, copper)
box('Indicator', 0, 17, 0, 14, 17, 5, black, 2)
for y in [12,18]:
    for s in [-1,1]:
        bar('Up', 0, y+4, 5*s, y, 1, 3, 2, sun)

save('Sluice')
