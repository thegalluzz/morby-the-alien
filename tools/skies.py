"""Pixel scenery for the film. Rebuild with Python and Pillow.

Each strip has 256 pixels of horizontal travel. The forest and salvage
yard have a second, transparent strip, panned at a different speed.
"""
from math import cos, floor, hypot, pi, sin, sqrt
from pathlib import Path
from random import Random

from PIL import Image, ImageDraw


W, H = 768, 288
atlas = Image.new('RGBA', (W, H * 7))
rng = Random(393)
r = rng.randint
tile = [[rng.random() - .5 for x in range(128)] for y in range(128)]


def noise(x, y):
    a, b = floor(x), floor(y)
    u, v = x-a, y-b
    c, d = tile[b % 128], tile[(b+1) % 128]
    return ((1-u)*c[a % 128] + u*c[(a+1) % 128]) * (1-v) + \
           ((1-u)*d[a % 128] + u*d[(a+1) % 128]) * v


def strip():
    global image, draw
    image = Image.new('RGBA', (W, H))
    draw = ImageDraw.Draw(image)


def finish(index):
    atlas.paste(image, (0, index * H))


def colors(hexes):
    return [tuple(bytes.fromhex(c)) + (255,) for c in hexes.split()]


def oval(x, y, w, h, color):
    draw.ellipse((x-w, y-h, x+w, y+h), color)


def block(x, y, w, h, color):
    draw.rectangle((x, y, x+w-1, y+h-1), color)


def ramp(palette, y, end):
    """Stepped gradient, with narrow bands of checkerboard dithering."""
    for j in range(H):
        f = max(0, min(len(palette)-1, (j-y) * (len(palette)-1) / (end-y)))
        block(0, j, W, 1, palette[int(f)])
        if f % 1 > .78:
            for x in range(j % 2, W, 2):
                draw.point((x, j), palette[int(f)+1])


def orbit(hot):
    strip()
    night, day = colors('b36243 ffc15c')
    if hot:
        sky = colors('080b20 10122d 201836 35203e 4b243e 6e303e')
        rim = colors('7d263a bd3530 ff6329 ffb638 fff6b0 ff8d21 c13723')
        sea = colors('160f24 21132a 301833 412038 62253a 93343d')
        island = colors('30152c 47192c 652333 882737 b53230 eb4922')
        cloud = colors('421c32 602238 8e2c36 c4432d fa6b2c fca039')
    else:
        sky = colors('070d23 0b1632 102449 133362 1a4a78 217194')
        rim = colors('175584 1c79a5 32adcf 6be1e6 fffbca 8de8eb 46b3c9')
        sea = colors('08122d 0c1e41 143561 19517d 1b7194 389faf')
        island = colors('111d37 1a3249 215160 348079 72a578 b2c47a')
        cloud = colors('1d3356 294c6f 3f7699 75a8be b7d9d4 fff3cb')

    def edge(x):
        return 95 + .00051 * (x-602)**2

    pixels = image.load()
    for x in range(W):
        for y in range(H):
            d = y-edge(x)
            screen = .15 if (x+y) % 2 else -.15
            if d < -14:
                light = 5 + d/23 + .35 * sin(.023*x+.04*y)
                ink = sky[max(0, min(5, int(light+screen)))]
            elif d < 6:
                ink = rim[sum(d > c for c in (-8, -5, -3, -1, 1, 3))]
            else:
                # Compress the surface towards the horizon. Two scales of
                # broken streaks follow the curvature of the atmosphere.
                u, v = x/65, sqrt(d)*.8
                coast = noise(u, v) + .43*noise(u*3, v*3) + .21*noise(u*10, v*10)
                wind = v*3 + sin(u*1.6+v*.45) + .42*noise(x/17, d/7)
                wisp = noise(u*1.5, wind) + .38*noise(u*6, wind*3) + .16*noise(u*21, wind*7)
                light = 5.7 - d/41 - abs(x-555)/176 + screen
                value = max(0, min(5, int(light + coast*1.45)))
                ink = (island if coast > .05 else sea)[value]
                if wisp > .17:
                    ink = cloud[min(5, max(0, int(light+3*wisp-.58)))]
                if hot and abs(coast-.05) < .024 and wisp < .23:
                    ink = rim[2+(abs(coast-.05) < .009)]
                if not hot and .05 < coast < .165 and value < 3 and r(0, 25) == 1:
                    ink = day if value else night
            pixels[x, y] = ink
    for i in range(590):
        x, y = r(0, W-1), r(0, 255)
        if y >= edge(x)-18:
            continue
        if not i % 23:
            block(x-1, y, 3, 1, '#86a2c6')
            block(x, y-2, 1, 5, '#617caf')
        draw.point((x, y), rng.choice(['#50729d', '#6588ad', '#b0c9d9', '#fdf9cc']))

    # A thin sunlit crescent above the limb of the larger world.
    mx, my, radius = (311, 64, 15) if hot else (210, 74, 25)
    for j in range(-radius, radius+1):
        for i in range(-radius, radius+1):
            if hypot(i, j) > radius:
                continue
            ridge = noise(i/5, j/4)
            depth = hypot(i+10, j+4) - radius
            tone = 0 if depth < 1 else min(5, int(1+depth*.41+ridge))
            pixels[mx+i, my+j] = cloud[tone] if tone else sky[1]
    finish(int(hot))


def clouds(x, y, spans, palette):
    """Billows in descending bands with a flat, wind-sheared base."""
    for j, tint in enumerate(palette):
        for dx, size in spans:
            oval(x+dx-j*3, y+j*6, size, size-j*2, tint)
            oval(x+dx+size*.7, y+5+j*4, size*.64, size*.66, tint)
            oval(x+dx-size*.63, y-size*.38+j*7, size*.55, size*.48, tint)
            for i in range(4):
                oval(x+dx+size*sin(i*1.7), y+j*5-size*.38, size*.28, size*.23, tint)
    for i in range(32):
        u = x + r(spans[0][0]-30, spans[-1][0]+15)
        block(u, y+r(-3, 16), r(9, 69), r(1, 3), rng.choice(palette[-2:]))


def ridge(points, shade, detail=8):
    path = []
    for (x1, y1), (x2, y2) in zip(points, points[1:]):
        for x in range(x1, x2):
            y = y1 + (y2-y1) * (x-x1) / (x2-x1)
            path.append((x, y + detail*(noise(x/14, 2)+.55*noise(x/5, 6)+.25*noise(x, 2))))
    draw.polygon([*path, (points[-1][0], H), (points[0][0], H)], shade)


def jungle():
    strip()
    ramp(colors('174361 21587b 287293 3b8ca6 60aab6 87c6c3 afd9c4 d8e7c4 fbeac0'), 8, 149)
    for i in range(38):
        block(r(0, W-1), r(38, 118), r(12, 72), 1, '#add6c6')
    oval(506, 83, 34, 34, '#ffefbc')
    oval(506, 83, 30, 30, '#fffee0')
    white = colors('fffbdb ffe5aa f4c393 b4c9bd 85b3b3')
    clouds(52, 94, [(0, 27), (32, 47), (74, 23), (118, 17), (159, 32), (187, 14)], white)
    clouds(337, 123, [(0, 16), (22, 32), (58, 19), (102, 14)], white)
    clouds(628, 95, [(-73, 16), (-42, 28), (0, 56), (48, 34), (93, 46), (134, 25)], white)
    for x, y, w in [(425, 93, 84), (465, 88, 52), (480, 98, 96), (223, 66, 94), (34, 44, 66)]:
        block(x, y, w, 2, '#fff0bd')
    ridge([(0, 125), (100, 103), (185, 157), (299, 89), (323, 123), (374, 151),
           (433, 121), (465, 143), (594, 103), (660, 154), (768, 106)], '#91b2ab')
    for x, y, w in [(299, 89, 46), (594, 103, 55), (433, 121, 32)]:
        draw.polygon([(x, y), (x+w, y+56), (x+18, y+42), (x+10, y+21), (x+4, y+28)], '#b3c5ac')
        draw.polygon([(x, y), (x+15, y+18), (x+6, y+13), (x+3, y+17),
                      (x, y+7), (x-12, y+16)], '#f7e9c2')
    ridge([(0, 155), (140, 123), (234, 172), (306, 130), (401, 178), (560, 145),
           (631, 112), (661, 109), (700, 161), (768, 140)], '#639999')
    for x, y, w in [(184, 137, 147), (255, 133, 71), (360, 153, 114), (481, 140, 79), (580, 128, 132)]:
        oval(x, y, w//2, 2, '#b8cfb4')
    ridge([(0, 120), (92, 161), (149, 155), (256, 200), (342, 184), (478, 194),
           (601, 159), (685, 164), (768, 140)], '#417e80', 17)
    for x, y, w in [(180, 161, 41), (317, 169, 57), (393, 184, 29), (540, 155, 61)]:
        for i in range(w):
            height = int(24 + 14*sin(i*pi/w) + r(-5, 5))
            block(x+i, y+26-height, 1, height, '#548e80' if i < w*.6 else '#6e9f80')
            if i % 4 == 2:
                oval(x+i, y+26-height, 4, 3, '#699e83')
        block(x+w-13, y+1, 4, 28, '#a2cbb3')
        block(x+w-20, y+3, 2, 28, '#91bdab')
    block(0, 197, W, 91, '#82b9ab')
    for i in range(44):
        block(r(0, W), r(196, 243), r(6, 90), 1, '#57918b')
    for i in range(98):
        y = r(198, 250)
        block(488 - (y-200)*4 + r(-88, 88), y, r(4, 53), 1, '#fbe8b6')
    finish(2)

    strip()
    # Flat limestone shelves and overhanging tree crowns frame the spillway.
    for x, y, w in [(0, 132, 140), (137, 172, 105), (591, 148, 112), (700, 113, 84),
                    (204, 207, 123), (445, 222, 130), (564, 206, 156)]:
        block(x, y, w, H, '#214953')
        for dx in range(0, w, 5):
            block(x+dx, y+r(0, 5), r(3, 8), r(23, 105), rng.choice(['#33645f', '#46766a', '#295052']))
        for dx in range(0, w, 28):
            block(x+dx, y, 25, 5, '#8a986d')
            block(x+dx+2, y+6, 21, 2, '#75917b')
        for dx in range(8, w-15, 41):
            block(x+dx, y+7, 16, H, '#4d8c8a')
            for j in range(10):
                block(x+dx+r(1, 13), y+r(6, 15), r(1, 2), r(15, 85),
                      rng.choice(['#72ae9e', '#93c6b0', '#b4d7b6']))
        for dx in range(0, w, 6):
            h = r(6, 19)
            px, py = x+dx, y-h+r(1, 6)
            oval(px, py, h, h, '#234c49')
            oval(px+3, py-4, h, h-2, '#397353')
            for j in range(10):
                oval(px+r(-h, h), py-h+r(-3, 4), r(2, 5), r(1, 3), rng.choice(['#649348', '#91b257']))
            for j in range(3):
                block(px+r(0, 7), y-5, r(1, 2), r(3, 23), '#356144')
    for i in range(480):
        x, y = r(0, W-1), r(99, 215)
        if image.getpixel((x, y))[:3] in [(57, 115, 83), (35, 76, 73)]:
            oval(x, y, r(1, 4), 2, '#4d8149')
            block(x+1, y-1, r(1, 4), 1, '#91ac56')
    finish(3)


def boneyard():
    strip()
    ramp(colors('385a78 537d94 7198a4 a4b3b2 c3beb2 e7c6a9 f9d49b ffdf99'), 12, 150)
    oval(361, 114, 51, 51, '#ffe2a2')
    oval(361, 114, 46, 46, '#fff3bb')
    for i in range(96):
        x, y = r(0, W), r(51, 154)
        block(x, y, r(4, 126), r(1, 3), '#f2ce9f' if y > 87 else '#a7b3b1')
    for i in range(2):
        for x, w, height in [(12, 63, 45), (111, 32, 87), (178, 80, 68), (267, 24, 55),
                             (412, 37, 46), (521, 73, 88), (606, 48, 66), (692, 76, 80)]:
            x += i*73
            y = 176 - height + i*47
            shadow, lit, scar = colors('997681 e39d75 f3be8a' if not i else '745973 b9695b d58668')
            draw.polygon([(x-65, 225), (x-7, y+29), (x, y), (x+w, y), (x+w+8, y+46),
                          (x+w+76, 225)], shadow)
            draw.polygon([(x-24, y+61), (x, y), (x+w, y), (x+11, y+8), (x+6, y+43)], lit)
            for j in range(18):
                dx = r(0, w)
                block(x+dx, y-r(0, 4), r(2, 6), r(3, 22), scar if dx < w*.4 else shadow)
            for j in range(6):
                dx = r(0, w)
                block(x+dx, y+r(7, 24), 1, r(6, 26), lit)
                block(x+dx-2, y+r(16, 23), r(4, 8), 1, lit)
            block(x-2, y+10, w+3, 2, lit)
        block(0, 166+i*31, W, 65, '#d78a6a' if not i else '#e3a06a')
    for i in range(200):
        block(r(0, W), r(199, 236), r(9, 74), r(1, 2), rng.choice(['#f8c17b', '#a85e54']))
    finish(4)

    strip()
    # A derelict's broken ribs recede into the sand behind its turbine.
    for j in range(6, -1, -1):
        x, y = 213 + j*35, 162 + j*7
        radius = 89 - 9*j
        for a, ink in [(0, '#533944'), (6, '#935245'), (10, '#cf8055')]:
            s = radius-a
            draw.arc((x-s, y-s, x+s, y+s), 121, 251+j*4, ink, 7 if not a else 3)
        for i in range(4):
            a = (175+21*i)*pi/180
            block(x+cos(a)*(radius-6), y+sin(a)*(radius-6), 7, 8, '#5e4149')
    x, y = 92, 134
    for radius, ink in [(111, '#432e3d'), (106, '#ae5941'), (100, '#6d3e40'), (93, '#df8d59'),
                        (89, '#543440'), (82, '#a95842'), (78, '#312739')]:
        oval(x, y, radius, radius, ink)
    for i in range(24):
        a = i*pi/12

        def spoke(radius, da):
            return (x+cos(a+da)*radius, y+sin(a+da)*radius)

        draw.polygon([spoke(23, -.3), spoke(77, 0), spoke(77, .12), spoke(23, -.12)], '#68404a')
        draw.line([spoke(23, -.3), spoke(77, 0)], '#b9654b', 2)
        draw.line([spoke(88, 0), spoke(110, 0)], '#422936', 3)
        oval(*spoke(96, .12), 2, 2, '#ffac60')
    for radius, ink in [(36, '#372837'), (31, '#94473b'), (27, '#dc7342'), (23, '#392639')]:
        oval(x, y, radius, radius, ink)
    ridge([(0, 114), (164, 174), (230, 184), (398, 224), (480, 231), (564, 192),
           (632, 198), (768, 176)], '#af614c')
    ridge([(0, 118), (164, 184), (230, 190), (400, 229), (480, 236), (564, 198),
           (632, 201), (768, 179)], '#ed9b50', 5)
    for i in range(2):
        for j in range(12):
            x, y = 451+27*j+i*9, 171+r(-22, 32)+i*25
            w, h = r(14, 26), r(15, 53)
            side = '#623943' if i else '#915047'
            block(x, y-h, w, h+54, side)
            block(x, y-h, w//4, h, '#c77849')
            block(x-2, y-h, w+5, 3, '#4e3441')
            block(x+5, y-h-7, w-8, 7, side)
            block(x+6, y-h-r(7, 29), 1, 21, '#433443')
            for dx in range(4, w-2, 5):
                block(x+dx, y-h+6, 3, 5, '#ffb759')
    for j in range(290):
        x = r(0, W-1)
        y = 239 - .22*abs(x-365) + r(-8, 33)
        block(x, y, r(4, 29), r(3, 8), rng.choice(['#5f3740', '#874343', '#c26145', '#ef965a']))
    ridge([(0, 207), (187, 238), (410, 260), (581, 223), (693, 233), (768, 204)], '#75404a', 14)
    ridge([(0, 222), (187, 249), (410, 262), (588, 235), (768, 222)], '#422b3d', 7)
    finish(5)


def inferno():
    strip()
    ramp(colors('39142c 612036 96283b c53536 ef4a26 ff771e ffaa32 ffc652'), 1, 172)
    oval(396, 128, 75, 75, '#ffa329')
    oval(396, 128, 69, 69, '#ffe380')
    for i in range(60):
        block(r(0, W), r(48, 157), r(12, 119), r(1, 2), rng.choice(['#e84423', '#f56b24']))
    ridge([(0, 117), (107, 79), (205, 132), (278, 111), (313, 150), (386, 112),
           (454, 140), (499, 98), (595, 127), (701, 52), (768, 108)], '#aa3335', 22)
    for x, y in [(230, 99), (625, 112)]:
        for i in range(26, -1, -1):
            size = 6+i
            dx, dy = x+i*4+r(-9, 9), y-i*4
            oval(dx, dy+4, size, size-2, '#f45f21')
            oval(dx, dy, size, size, '#8d2b37')
            oval(dx+3, dy-3, size-2, size-2, '#5d2036')
        ridge([(x-246, 202), (x-83, y+48), (x-22, y), (x+16, y), (x+79, y+52),
               (x+181, 187)], '#632039', 12)
        oval(x-2, y+1, 20, 3, '#ffe26f')
        for direction in [-1, 1, 2]:
            path = [(x+direction*(5+1.6*i)+r(-4, 4), y+i*2) for i in range(39)]
            for width, ink in [(7, '#ac2930'), (3, '#f7441d'), (1, '#ffb525')]:
                draw.line(path, ink, width)
    ridge([(0, 133), (88, 78), (161, 182), (207, 155), (292, 203), (398, 159),
           (501, 198), (670, 138), (735, 101), (768, 127)], '#381a33', 24)
    block(0, 209, W, 79, '#e63316')
    for j in range(306):
        x, y = r(0, W), r(209, H)
        block(x, y, r(3, 47), r(1, 4), rng.choice(['#921927', '#631727', '#ff6517', '#ffbc25']))
    for x in range(12, W, 63):
        block(x, 189, 12, 62, '#211429')
        draw.polygon([(x-17, 190), (x+30, 190), (x+5, 213)], '#211429')
        for i in range(3):
            dx = x+r(-35, 35)
            h = r(16, 57)
            block(dx, 189-h, r(5, 12), h, '#291629')
            block(dx-1, 189-h, 12, 2, '#642338')
            block(dx+3, 193-h, 2, 10, '#ff6221')
    block(0, 185, W, 9, '#211429')
    block(0, 185, W, 1, '#ff9027')
    for x in range(0, W, 7):
        block(x, 188, 3, 1, '#e34b1b')
    for x in range(12, W, 63):
        block(x, 202, 2, 47, '#ad3020')
        block(x-3, 231, 18, 5, '#36142a')
        block(x-9, 239, 30, 2, '#ff8b1f')
        block(x+2, 182, 6, 4, '#fa8329')
    finish(6)


orbit(False)
orbit(True)
jungle()
boneyard()
inferno()
atlas.save(Path(__file__).resolve().parents[1] / 'assets/skies.png', optimize=True)
