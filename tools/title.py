"""Paint the title and interface sprites at 1:1. Requires Pillow."""
from math import cos, sin
from random import Random

from PIL import Image, ImageDraw, ImageFilter

from letters import ASSETS, bone, letter, palette


rng = Random(107)
r = rng.randint
logo = Image.new('RGBA', (256, 96))
mask = Image.new('L', logo.size)
pen = ImageDraw.Draw(mask)

# Fan the outer letters out, with the two bowls tucked under their shoulders.
pen.polygon([(7, 65), (9, 14), (23, 10), (34, 30), (41, 8), (56, 6), (58, 59),
             (43, 61), (44, 35), (36, 55), (32, 56), (22, 38), (23, 63)], 255)
pen.polygon([(59, 18), (67, 8), (92, 5), (102, 14), (102, 46), (94, 57),
             (71, 59), (61, 51)], 255)
pen.polygon([(75, 23), (78, 20), (85, 19), (88, 22), (88, 42), (85, 45),
             (78, 46), (75, 43)], 0)
pen.polygon([(105, 5), (140, 4), (149, 12), (148, 31), (140, 38), (151, 57),
             (133, 57), (125, 40), (120, 40), (120, 57), (105, 57)], 255)
pen.polygon([(120, 17), (131, 17), (134, 20), (133, 26), (130, 28), (120, 28)], 0)
pen.polygon([(153, 5), (185, 7), (194, 16), (193, 29), (187, 34), (195, 40),
             (194, 53), (186, 61), (153, 58)], 255)
for y in (18, 38):
    pen.polygon([(168, y), (177, y+1), (180, y+3), (179, y+8),
                 (177, y+10), (168, y+9)], 0)
pen.polygon([(192, 8), (210, 10), (217, 31), (230, 12), (249, 15),
             (225, 46), (225, 65), (208, 63), (209, 44)], 255)

# Knock chunks out of the castings before beveling them.
for chip in [[(8, 24), (15, 27), (8, 28)], [(25, 34), (21, 43), (18, 45)],
             [(68, 56), (73, 52), (72, 59)], [(91, 4), (88, 11), (94, 6)],
             [(100, 34), (110, 30), (104, 35)], [(127, 3), (130, 10), (132, 2)],
             [(145, 52), (139, 49), (148, 58)], [(168, 60), (171, 53), (174, 62)],
             [(196, 48), (190, 48), (196, 45)], [(212, 19), (207, 22), (214, 21)],
             [(228, 43), (222, 42), (230, 39)]]:
    pen.polygon(chip, 0)
for i in range(90):
    x, y = r(7, 248), r(4, 64)
    if not mask.getpixel((x, y)):
        pen.line((x, y, x+r(-3, 3), y+r(-2, 2)), 0, r(1, 2))

face = palette('ffffdf fff5a9 ffdb65 ffb632 fd8522 ec5219 b93618 822420 461921 1d111a')
steel = palette('fff5c3 eca053 d55628 8b3530 541f2b 33202c 1b1420 090b15')


def surround(radius, drop, color):
    edge = mask.filter(ImageFilter.MaxFilter(2*radius+1))
    logo.paste(color, (0, drop, logo.width, logo.height+drop), edge)


# Black silhouette, red cast iron sides and a broken brass lip.
surround(4, 7, steel[7])
surround(4, 0, steel[7])
surround(3, 6, steel[3])
surround(3, 4, steel[4])
surround(3, 1, steel[2])
surround(2, 0, steel[6])
edge = mask.filter(ImageFilter.MaxFilter(5)).load()
ink, pixels = mask.load(), logo.load()
for y in range(4, 74):
    for x in range(3, 253):
        if edge[x, y-4] and not edge[x, y]:
            # Light on the vertical flanks of the extrusion.
            side = 3 if not edge[x-1, y-4] else 4 if edge[x+2, y-4] else 5
            pixels[x, y] = steel[side + (r(0, 7) == 0)]
        if not ink[x, y]:
            continue
        # A dirty, broken band of ochre paint follows the arch of the word.
        height = y - .00063*(x-128)**2 + 1.5*sin(x*.32) + r(-2, 2)
        tone = 1 if height < 16 else 2 if height < 29 else 3 if height < 39 else 4 if height < 50 else 5
        if not ink[x, y-1] or not ink[x-1, y]:
            tone = 0 if y < 38 else 1
        elif not ink[x, y+1] or not ink[x+1, y]:
            tone = 7
        elif not ink[x+2, y+3]:
            tone = 5 if y < 33 else 6
        elif not ink[x-2, y-2]:
            tone = 1 if y < 40 else 2
        elif r(0, 12) == 0:
            tone += r(-1, 1)
        pixels[x, y] = face[tone]

# Wear in clusters, with a fleck of exposed metal on the lower edge.
for i in range(260):
    x, y = r(8, 247), r(7, 62)
    for j in range(r(1, 5)):
        u, v = x+r(-2, 2), y+r(-1, 1)
        if ink[u, v] and ink[u, v+1]:
            pixels[u, v] = face[r(4, 7) if i % 4 == 0 else r(2, 4)]
            if j == 1:
                pixels[u, v+1] = face[1]

draw = ImageDraw.Draw(logo)
for x, y, length in [(12, 57, 8), (49, 26, 6), (64, 34, 4), (91, 45, 9),
                     (108, 27, 8), (133, 17, 7), (154, 43, 12), (207, 28, 4), (218, 58, 7)]:
    for j in range(length):
        u, v = x+j, y-j*2//3
        if ink[u, v] and ink[u, v+1]:
            pixels[u, v] = face[6 if j < length*.6 else 4]
            pixels[u, v+1] = face[0]


def impact(x, y, size):
    for j in range(7):
        a = j*.91
        dx, dy = round(size*cos(a)), round(size*sin(a))
        draw.line((x, y, x+dx, y+dy, x+2*dx+r(-2, 2), y+2*dy+r(-1, 1)), face[7])
    for radius, drop, tone in [(size, 1, 0), (size, -1, 6), (size-1, 0, 9)]:
        draw.ellipse((x-radius, y-radius+drop, x+radius, y+radius+drop), face[tone])
    draw.line((x-1, y+1, x+1, y+1), face[8])


impact(18, 19, 3)
impact(187, 41, 2)
impact(233, 22, 3)

# The subtitle sits on a winged, enameled unit badge.
for side in [-1, 1]:
    for j in range(3):
        x, y = 110-j*10, 70+j*6
        for pad, color in [(2, steel[7]), (0, steel[2])]:
            draw.polygon([(128+side*u, v) for u, v in
                          [(60, y-pad), (x+pad*2, y-pad), (x-7+pad*2, y+4+pad), (60, y+4+pad)]], color)
        draw.line((128+side*64, y, 128+side*(x-1), y), steel[1])
        draw.line((128+side*64, y+4, 128+side*(x-7), y+4), steel[4])
        for i in range(6):
            draw.point((128+side*r(73, x-6), y+r(1, 3)), steel[r(1, 4)])
for inset, color in [(0, steel[7]), (2, steel[3]), (3, steel[2]), (4, steel[6])]:
    w, h = 75-inset, 15-inset
    draw.polygon([(128-w, 78-h), (128+w, 78-h), (128+w-6, 78+h), (128-w+6, 78+h)], color)
for x in (63, 193):
    draw.ellipse((x-2, 76, x+2, 80), steel[4])
    draw.ellipse((x-2, 75, x+1, 78), steel[1])
    draw.point((x-1, 76), steel[0])
for i in range(24):
    x, y = r(60, 195), rng.choice([66, 67, 89])
    draw.line((x, y, x+r(0, 3), y), steel[r(1, 6)])

subtitle = [letter(c, 2, bone) if c != ' ' else None for c in 'THE ALIEN']
x = 128 - sum(g.width if g else 8 for g in subtitle)//2
for glyph in subtitle:
    if glyph:
        logo.alpha_composite(glyph, (x, 69))
    x += glyph.width if glyph else 8


def swipe():
    """Dry brush running out of red paint at both ends of a stroke."""
    paint = Image.new('RGBA', (256, 36))
    brush = ImageDraw.Draw(paint)
    red = palette('401620 641823 8d1b20 b72a1e d64422 f96a23')
    for y in range(3, 34):
        rim = abs(18-y)
        x0 = r(4, 33) + max(0, rim-10)*5
        x1 = r(204, 235) - max(0, rim-10)*5
        shade = 0 if y > 29 else 3 if y < 7 else 2
        brush.line((x0, y+2, x1, y-2), red[shade])
        for _ in range(6):
            x = r(x0, x1-17)
            brush.line((x, y, x+r(1, 17), y), red[shade+r(0, 1)])
    for i in range(70):
        x, y = r(8, 211), r(3, 32)
        if x < 42 or x > 176 or y < 7 or y > 28:
            brush.line((x, y, x+r(1, 15), y), red[r(2, 5)] if i % 3 else (0, 0, 0, 0))
    return paint


def tracer():
    sprite = Image.new('RGBA', (40, 16))
    pen = ImageDraw.Draw(sprite)
    for j in range(7):
        y = 5+j
        pen.line((r(6, 12), y, 19, y), face[2+abs(3-j)])
    pen.polygon([(12, 1), (29, 1), (39, 7), (39, 9), (29, 15), (12, 15)], steel[7])
    for y, shade in enumerate((5, 2, 0, 1, 2, 3, 3, 4, 5, 6, 7), 3):
        end = 37-abs(y-8)*2
        pen.line((14, y, end, y), face[shade])
        for x in (16, 25):
            pen.line((x, y, x+1, y), steel[min(6, shade)])
            pen.point((x+2, y), steel[6])
    return sprite


def casting(colors):
    """Seventeen-pixel frame with eight fixed pixels on either side of the stretch."""
    sprite = Image.new('RGBA', (17, 17))
    pen = ImageDraw.Draw(sprite)
    dark, side, base, rim, shine, chip = palette(colors)
    pen.polygon([(3, 0), (13, 0), (16, 3), (16, 13), (13, 16), (3, 16),
                 (0, 13), (0, 3)], dark)
    pen.polygon([(3, 1), (13, 1), (15, 3), (15, 12), (13, 14), (3, 14),
                 (1, 12), (1, 3)], side)
    pen.polygon([(3, 2), (13, 2), (14, 3), (14, 11), (12, 13), (4, 13),
                 (2, 11), (2, 3)], base)
    pen.line((1, 11, 1, 3, 3, 1, 13, 1, 15, 3), rim)
    pen.line((1, 5, 1, 3, 3, 1, 6, 1), shine)
    pen.line((9, 14, 13, 14, 15, 12), chip)
    for x, y in [(4, 2), (11, 1), (14, 5), (2, 9), (3, 11), (10, 13), (5, 12)]:
        pen.point((x, y), side)
    pen.point((12, 1), shine)
    pen.point((13, 12), rim)
    return sprite


def icon(kind):
    sprite = Image.new('RGBA', (20, 16))
    pen = ImageDraw.Draw(sprite)
    if kind == 'pause':
        for x in (5, 12):
            pen.rectangle((x, 2, x+3, 12), bone[2])
            pen.line((x, 12, x+3, 12), bone[5])
            pen.line((x, 3, x+3, 3), bone[0])
            pen.line((x+3, 4, x+3, 11), bone[4])
    elif kind in ('minus', 'plus', 'close'):
        mask = Image.new('1', sprite.size)
        edge = ImageDraw.Draw(mask)
        if kind == 'close':
            edge.line((6, 3, 14, 11), 1, 3)
            edge.line((14, 3, 6, 11), 1, 3)
        else:
            edge.rectangle((4, 6, 15, 9), 1)
            if kind == 'plus':
                edge.rectangle((8, 2, 11, 13), 1)
        ink = mask.load()
        for y in range(2, 14):
            for x in range(4, 16):
                if ink[x, y]:
                    shade = 0 if not ink[x, y-1] else 5 if not ink[x, y+1] else 2 if ink[x+1, y] else 4
                    pen.point((x, y), bone[shade])
    else:
        pen.polygon([(2, 5), (5, 5), (9, 2), (10, 2), (10, 13), (9, 13), (5, 10), (2, 10)], bone[2])
        pen.line((2, 5, 5, 5, 9, 2), bone[0])
        pen.line((2, 10, 5, 10, 9, 13), bone[5])
        pen.line((5, 6, 5, 9), bone[4])
        if kind == 'mute':
            for width, color in [(3, steel[7]), (1, '#ff7042')]:
                for start, end in [(5, 10), (10, 5)]:
                    pen.line((13, start, 18, end), color, width)
            pen.rectangle((15, 7, 16, 8), '#ffb452')
        else:
            pen.line((13, 5, 14, 6, 14, 9, 13, 10), '#9aebbb')
            pen.line((15, 3, 17, 5, 17, 10, 15, 12), '#76ba96')
    return sprite


def fader(height):
    knob = Image.new('RGBA', (7, height), steel[7])
    pen = ImageDraw.Draw(knob)
    pen.rectangle((1, 1, 5, height-2), face[3])
    pen.line((1, height-4, 1, 2, 5, 2), face[1])
    pen.line((1, height-2, 5, height-2, 5, 3), face[5])
    pen.line((3, height//2-2, 3, height//2+2), face[7])
    return knob


def grenade():
    sprite = Image.new('RGBA', (20, 16))
    pen = ImageDraw.Draw(sprite)
    pen.ellipse((4, 4, 15, 15), '#0e1016')
    pen.ellipse((5, 5, 14, 14), '#434c2f')
    for row, shades in enumerate([['#ffef9a', '#d2db72', '#9caa4c'],
                                  ['#d2da72', '#a8bb59', '#809135'],
                                  ['#909e45', '#6e812d', '#655c2b']]):
        for i, tint in enumerate(shades):
            x, y = 6+3*i, 6+3*row
            pen.rectangle((x, y, x+1, y+1), tint)
    pen.rectangle((7, 2, 12, 4), '#a4a8a2')
    pen.line((7, 1, 13, 1, 16, 5, 16, 10), '#ffc854')
    pen.ellipse((3, 0, 7, 4), outline='#ffebe0')
    pen.line((9, 3, 12, 3), '#504337')
    return sprite


def firearm(i):
    sprite = Image.new('RGBA', (34, 16))
    pen = ImageDraw.Draw(sprite)
    color = ['#52e9e9', '#ffc742', '#6dd5ff', '#fff2c7', '#ff5635', '#efa543', '#ff8635', '#bfcd68'][i]
    pen.polygon([(1, 5), (10, 5), (10, 8), (2, 11)], '#bc8f54')
    pen.polygon([(7, 7), (15, 7), (10, 15), (6, 15)], '#635246')
    pen.rectangle((7, 4, 21, 10), '#666a6b')
    pen.line((8, 4, 21, 4), '#e0eddf')
    pen.rectangle((14, 5, 20, 9), color)
    pen.rectangle((11, 6, 19, 7), '#1f2629')
    if i == 3:
        pen.rectangle((8, 1, 16, 2), '#d5d9cb')
        pen.point((16, 2), '#ff591c')
    if i in (1, 5):
        pen.ellipse((10, 7, 17, 14), '#b97731')
        pen.ellipse((12, 9, 15, 12), '#252936')
    else:
        pen.rectangle((14, 10, 17, 13), '#95815c')
    for y in ([5, 7, 9] if i in (1, 5) else [5, 9] if i else [6, 7]):
        pen.line((20, y, 32, y), '#a8aeb6' if i != 2 else '#4cafff')
    if i == 6:
        pen.rounded_rectangle((1, 2, 17, 7), 2, '#c5361d')
        pen.line((3, 2, 15, 2), '#ffad53')
        for x in (5, 13):
            pen.rectangle((x, 2, x+1, 7), '#d5d9cb')
        pen.arc((12, 5, 24, 14), 0, 180, '#dc7938', 2)
        pen.polygon([(22, 6), (29, 3), (29, 11), (22, 9)], color)
        pen.line((29, 3, 29, 11), '#ffc85f')
        pen.polygon([(30, 7), (33, 5), (32, 9), (30, 9)], '#ff4b1b')
    elif i == 7:
        pen.rectangle((1, 4, 32, 10), '#788340')
        pen.line((1, 4, 32, 4), color)
        for x in (2, 22, 31):
            pen.rectangle((x-1, 3, x+1, 11), '#abb5a2')
            pen.point((x, 3), '#ffffdb')
        pen.rectangle((8, 1, 15, 3), '#50545c')
        pen.line((15, 1, 15, 2), '#53ffed')
        pen.rectangle((26, 4, 28, 10), '#ff5131')
        for x in (10, 15):
            pen.line((x, 9, x+2, 6), '#ffbc47', 2)
    elif i == 2:
        for x in range(22, 32, 4):
            pen.rectangle((x, 4, x+1, 10), '#62ffff')
    else:
        w = [3, 2, 0, 2, 7, 5][i]
        pen.rectangle((31-w, 4, 30, 10), color)
        pen.line((31-w, 4, 30, 4), '#fff3d4')
    return sprite


sheet = Image.new('RGBA', (320, 165))
sheet.paste(logo, (0, 0))
sheet.paste(swipe(), (0, 96))
sheet.paste(tracer(), (0, 132))
for i, kind in enumerate(['speaker', 'mute', 'pause', 'minus', 'plus', 'close']):
    sheet.paste(icon(kind), (40+i*20, 132))
for i, ramp in enumerate(['0b0c12 202022 3a3b32 716c57 b49f72 534938',
                          '180e17 792718 b94419 ed8225 ffd462 c05b1d',
                          '0a0c11 24221f 11130ff0 594f39 9e8960 43382b']):
    sheet.paste(casting(ramp), (160+i*17, 132))
sheet.paste(fader(11), (211, 132))
sheet.paste(fader(17), (218, 132))
sheet.paste(grenade(), (0, 149))
for i in range(8):
    sheet.paste(firearm(i), (20+i*34, 149))
pen = ImageDraw.Draw(sheet)
for i, row in enumerate(['  ####        ####  ', ' ######      ###### ',
                         '##    ##    ##    ##', '##     ######     ##',
                         '##      ####      ##', '##     ######     ##',
                         '##    ##    ##    ##', ' ######      ###### ',
                         '  ####        ####  ']):
    for j, pixel in enumerate(row):
        if pixel == '#':
            pen.point((292+j, 152+i), '#b8fff6' if i < 5 else '#5ecfbb')
sheet.save(ASSETS/'title.png', optimize=True)
