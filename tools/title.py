"""Paint the title and interface sprites at 1:1. Requires Pillow."""
from math import cos, sin
from random import Random

from PIL import Image, ImageDraw, ImageFilter

from letters import ASSETS, bone, caps, palette


rng = Random(107)
r = rng.randint
logo = Image.new('RGBA', (256, 96))
draw = ImageDraw.Draw(logo)
face = palette('ffffdf fff5a9 ffdb65 ffb632 fd8522 ec5219 b93618 822420 461921 1d111a')
steel = palette('fff5c3 eca053 d55628 8b3530 541f2b 33202c 1b1420 090b15')
chrome = palette('ffffff ffffe6 d8fff7 94e3eb 4699b7 22527c 192944 0e162a')


def word(text, widths, top, height, colors, reflection):
    """Re-cut the menu capitals along a shallow arch, then bevel at native resolution."""
    mask = Image.new('L', logo.size)
    pen = ImageDraw.Draw(mask)
    start = (logo.width - sum(widths) - 4*(len(text)-1)) // 2
    for c, width in zip(text, widths):
        scale = (width-1) / max(x for x, y in caps[c][0])
        for i, contour in enumerate(caps[c]):
            points = []
            for u, v in contour:
                x = round(start + u*scale + (6.5-v)*.52)
                y = round(top + height*v/13 + .00045*(x-128)**2)
                points.append((x, y))
            pen.polygon(points, 0 if i else 255)
        start += width + 4

    # Chip the paint along the edges, leaving the counters open.
    for _ in range(90):
        x, y = r(8, 246), r(top, top+height+6)
        if not mask.getpixel((x, y)):
            pen.line((x, y, x+r(-4, 4), y+r(-2, 2)), 0, r(1, 2))

    for radius, drop, color in [(3, 5, steel[7]), (3, 0, steel[7]), (2, 4, steel[3]),
                                (2, 2, steel[4]), (2, 0, steel[2]), (1, 0, steel[7])]:
        edge = mask.filter(ImageFilter.MaxFilter(2*radius+1))
        logo.paste(color, (0, drop, logo.width, logo.height+drop), edge)

    ink, pixels = mask.load(), logo.load()
    for y in range(top, top+height+8):
        for x in range(4, 252):
            if not ink[x, y]:
                continue
            level = (y-top - .00045*(x-128)**2 + sin(x*.29) + r(-1, 1)) / height
            tone = reflection[int(max(0, min(9, level*10)))]
            if not ink[x, y-1] or not ink[x-1, y]:
                tone = 0
            elif not ink[x, y+1] or not ink[x+1, y]:
                tone = 7
            elif not ink[x+2, y+2]:
                tone = 6
            elif not ink[x-2, y-2]:
                tone = 1
            elif r(0, 18) == 0:
                tone += r(-1, 1)
            pixels[x, y] = colors[tone]

    for _ in range(50):
        x, y = r(8, 238), r(top+2, top+height+4)
        for j in range(r(2, 8)):
            u, v = x+j, y-j*2//3
            if ink[u, v] and ink[u, v+1]:
                pixels[u, v] = colors[5]
                pixels[u, v+1] = colors[1]


def impact(x, y, size):
    for j in range(7):
        a = j*.91
        dx, dy = round(size*cos(a)), round(size*sin(a))
        draw.line((x, y, x+dx, y+dy, x+2*dx+r(-2, 2), y+2*dy+r(-1, 1)), face[7])
    for radius, drop, tone in [(size, 1, 0), (size, -1, 6), (size-1, 0, 9)]:
        draw.ellipse((x-radius, y-radius+drop, x+radius, y+radius+drop), face[tone])
    draw.line((x-1, y+1, x+1, y+1), face[8])


def star(x, y, radius):
    draw.polygon([(x, y-radius), (x+2, y-2), (x+radius, y), (x+2, y+2),
                  (x, y+radius), (x-2, y+2), (x-radius, y), (x-2, y-2)], chrome[3])
    draw.line((x, y-radius+2, x, y+radius-2), chrome[0])
    draw.line((x-radius+2, y, x+radius-2, y), chrome[0])


word('COSMIC', [28, 29, 28, 36, 16, 28], 4, 33, chrome, [1, 1, 2, 2, 3, 5, 4, 3, 2, 3])
word('BOUNTY', [35, 36, 35, 36, 35, 39], 41, 39, face, [1, 1, 2, 2, 3, 3, 4, 4, 5, 5])
impact(18, 60, 2)
impact(156, 69, 2)
impact(238, 53, 2)
star(23, 25, 9)
star(237, 28, 8)
star(66, 65, 6)
star(140, 7, 6)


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
rng.seed(107)  # Keep the menu selection sprites independent of logo wear.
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
