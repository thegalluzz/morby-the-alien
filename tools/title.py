"""Draw the title lettering at game resolution. Run with Python and Pillow."""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter


mask = Image.new('L', (234, 64))
pen = ImageDraw.Draw(mask)


def stroke(x, points, ink=255):
    pen.polygon([(x + u + (45-v)//5, v+6) for u, v in points], ink)


stroke(6, [(0, 0), (12, 0), (21, 17), (30, 0), (42, 0), (42, 44),
           (31, 44), (31, 20), (22, 36), (20, 36), (11, 20), (11, 44), (0, 44)])
stroke(52, [(0, 7), (7, 0), (30, 0), (37, 7), (37, 37), (30, 44), (7, 44), (0, 37)])
stroke(52, [(12, 12), (14, 10), (23, 10), (25, 12), (25, 32), (23, 34), (14, 34), (12, 32)], 0)
stroke(93, [(0, 0), (31, 0), (38, 7), (38, 22), (31, 28), (39, 44),
            (25, 44), (18, 30), (12, 30), (12, 44), (0, 44)])
stroke(93, [(12, 10), (24, 10), (26, 12), (26, 18), (24, 20), (12, 20)], 0)
stroke(136, [(0, 0), (30, 0), (37, 7), (37, 17), (32, 21), (38, 26),
             (38, 37), (31, 44), (0, 44)])
for y in (9, 26):
    stroke(136, [(12, y), (23, y), (25, y+2), (25, y+7), (23, y+9), (12, y+9)], 0)
stroke(176, [(0, 0), (14, 0), (21, 15), (29, 0), (42, 0), (27, 28), (27, 44), (15, 44), (15, 28)])

title = Image.new('RGBA', mask.size)
for radius, drop, color in [(5, 6, '#101327'), (4, 0, '#101327'), (3, 5, '#a33822'),
                            (2, 4, '#661e26'), (2, 0, '#351624')]:
    title.paste(color, (0, drop, title.width, title.height+drop), mask.filter(ImageFilter.MaxFilter(2*radius+1)))

for y in range(6, 51):
    paint = next(color for edge, color in [(9, '#fff8cb'), (15, '#ffe780'), (24, '#ffcd45'),
                                           (27, '#ffb02c'), (29, '#ff6521'), (39, '#ff8123'),
                                           (46, '#ff9e26'), (51, '#ffbe37')] if y < edge)
    for x in range(title.width):
        if mask.getpixel((x, y)):
            color = paint
            if not mask.getpixel((x+1, y+2)):
                color = '#dd4116'
            elif not mask.getpixel((x-1, y-2)):
                color = '#fffbc7'
            title.putpixel((x, y), (*bytes.fromhex(color[1:]), 255))
title.save(Path(__file__).resolve().parents[1] / 'assets/title.png', optimize=True)
