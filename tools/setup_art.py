#!/usr/bin/env python3
"""Pictures of the two installers, in the colours and letters of the title: windows/setup.bmp (side of the setup) and scripts/dmg.png, scripts/dmg@2x.png
(behind the icons in the disk image, with the steps an unsigned app needs). Needs Pillow; run again after a change of words. Icon places: scripts/dmg.py."""
import os
from PIL import Image, ImageDraw, ImageFont
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
SILVER, FOREST, WHITE = (0xE0, 0xEB, 0xE6), (0x06, 0x2C, 0x23), (0xF6, 0xFA, 0xF7)
def font(n, s): return ImageFont.truetype(f"linux/fonts/{n}.ttf", s)
def slope(w, h, a, b):
    im = Image.new("RGB", (w, h)); d = ImageDraw.Draw(im)
    for y in range(h): d.line([(0, y), (w, y)], fill=tuple(int(p + (q - p) * y / h) for p, q in zip(a, b)))
    return im
def pine(d, x, y, h):  # Front::emblem
    d.rounded_rectangle((x, y, x + h, y + h), h * .095, SILVER)
    d.rounded_rectangle((x + h * .04, y + h * .04, x + h * .96, y + h * .96), h * .07, SILVER, FOREST, max(1, int(h * .03)))
    c = x + h / 2
    for i in range(3):
        r, t = h * (.17 + i * .04), y + h * (.15 + i * .14)
        d.polygon([(c, t), (c + r, t + h * .27), (c - r, t + h * .27)], FOREST)
    d.rectangle((c - h * .04, y + h * .5, c + h * .04, y + h * .82), FOREST); d.rectangle((c - h * .26, y + h * .79, c + h * .26, y + h * .84), FOREST)

S = 4  # drawn big, then made small: smooth edges
im = slope(246 * S, 471 * S, (0x0B, 0x3A, 0x2E), (0x04, 0x1F, 0x19)); d = ImageDraw.Draw(im)
pine(d, 63 * S, 96 * S, 120 * S)
for i, t in enumerate(("FOREST", "CITY")): d.text((123 * S, (262 + i * 52) * S), t, SILVER, font("BarlowCondensed-ExtraBold", 62 * S), "mm")
d.text((123 * S, 358 * S), "LONDON, ONTARIO", WHITE, font("BarlowCondensed-Bold", 19 * S), "mm")
im.resize((246, 471), Image.LANCZOS).quantize(128, dither=Image.Dither.NONE).save("windows/setup.bmp")

W, H = 720, 520
im = slope(W * S, H * S, (0xF6, 0xFA, 0xF7), (0xD3, 0xE3, 0xDB)); d = ImageDraw.Draw(im)
def text(x, y, t, s, f="BarlowCondensed-Bold", c=FOREST, a="lm"): d.text((x * S, y * S), t, c, font(f, s * S), a)
text(W / 2, 32, "FOREST CITY", 34, "BarlowCondensed-ExtraBold", a="mm")
d.line([(305 * S, 150 * S), (390 * S, 150 * S)], FOREST, 7 * S); d.polygon([(388 * S, 134 * S), (412 * S, 150 * S), (388 * S, 166 * S)], FOREST)
STEPS = (("1", "Drag Forest City onto Applications."),
         ("2", "Open it there. The Mac says no, because the game is not signed: click Done."),
         ("3", "In System Settings, Privacy & Security, scroll down and click Open Anyway."))
for i, (n, t) in enumerate(STEPS):
    y = 262 + i * 34
    d.ellipse(((36) * S, (y - 13) * S, (62) * S, (y + 13) * S), FOREST); text(49, y, n, 19, c=WHITE, a="mm"); text(74, y, t, 20)
text(74, 362, "macOS 14 and older: hold Control and click the game, choose Open, then Open again.", 17, "BarlowCondensed-Bold", (0x3A, 0x5C, 0x50))
for k, n in ((1, "dmg.png"), (2, "dmg@2x.png")): im.resize((W * k, H * k), Image.LANCZOS).quantize(64, dither=Image.Dither.NONE).save(f"scripts/{n}", optimize=True)
