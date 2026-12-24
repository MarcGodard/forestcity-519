#!/usr/bin/env python3
"""Draws the made-up ads and the game's own ones into ads/. Only needed again when one of them shall look or say otherwise.

  python3 tools/ads_art.py [name ...]

Every business in here is invented. Real ones never come from this file: their pictures go into ads/ as they are, see ads/README.md."""
import math, os, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
_conf = tempfile.NamedTemporaryFile("w", suffix=".conf", delete=False)  # the game's own fonts, nothing installed
_conf.write(f'<?xml version="1.0"?><fontconfig><dir>{ROOT}/linux/fonts</dir><cachedir>{tempfile.gettempdir()}/ads-fonts</cachedir></fontconfig>'); _conf.close()
os.environ["FONTCONFIG_FILE"] = _conf.name
import cairo
from PIL import Image

SIZE = {"billboard": (1000, 500), "bus-side": (960, 208), "bus-back": (640, 192), "shelter": (400, 576)}
IMPACT, SLAB, COND, BRUSH, MARK, COPPER, SKETCH = "Anton", "Arvo", "Barlow Condensed", "Kaushan Script", "Permanent Marker", "Marcellus SC", "Cabin Sketch"


class Pen:
    def __init__(o, w, h):
        o.w, o.h = w, h; o.s = cairo.ImageSurface(cairo.FORMAT_RGB24, w * 2, h * 2); o.c = cairo.Context(o.s); o.c.scale(2, 2); o.c.set_line_cap(1); o.c.set_line_join(1)
    def col(o, h, a=1): o.c.set_source_rgba((h >> 16) / 255, (h >> 8 & 255) / 255, (h & 255) / 255, a)
    def box(o, h, x, y, w, k, a=1): o.col(h, a); o.c.rectangle(x, y, w, k); o.c.fill()
    def disc(o, h, x, y, rx, ry=None, turn=0, a=1): o.c.new_path(); o.c.save(); o.c.translate(x, y); o.c.rotate(turn); o.c.scale(rx, ry or rx); o.c.arc(0, 0, 1, 0, 7); o.c.restore(); o.col(h, a); o.c.fill()
    def poly(o, h, p, a=1):
        o.c.new_path()
        for q in p: o.c.line_to(*q)
        o.c.close_path(); o.col(h, a); o.c.fill()
    def path(o, h, start, curves, lw=0):  # curves of 2 (line) or 6 numbers
        o.c.move_to(*start)
        for q in curves: o.c.line_to(*q) if len(q) == 2 else o.c.curve_to(*q)
        o.col(h); o.c.set_line_width(lw); o.c.stroke() if lw else o.c.fill()
    def width(o, s, font, size): o.c.select_font_face(font, 0, 1 if font == COND else 0); o.c.set_font_size(size); return o.c.text_extents(s)[4]
    def text(o, s, font, size, x, y, h, room=1e9, align=0, edge=None):  # y: middle of the capitals; shrunk to the room
        size *= min(1, room / max(1, o.width(s, font, size))); w = o.width(s, font, size); cap = -o.c.text_extents("H")[1]
        o.c.move_to(x - w * (align + 1) / 2, y + cap / 2)
        if edge: o.c.text_path(s); o.col(edge[0]); o.c.set_line_width(edge[1]); o.c.stroke_preserve(); o.col(h); o.c.fill()
        else: o.col(h); o.c.show_text(s)
        return size


def at(p, x, y, s, f, turn=0):  # f draws into a square from -1 to 1
    p.c.save(); p.c.translate(x, y); p.c.rotate(turn); p.c.scale(s, s); f(p); p.c.restore()


# ---- pictures, each in a square from -1 to 1 ----
def squirrel(p):
    b, d = 0x1c1a1e, 0x34303a
    p.path(b, (.30, .85), [(1.05, .75, 1.05, -.15, .72, -.42), (.52, -.60, .62, -.86, .86, -.82), (.62, -1.05, .18, -.86, .22, -.42), (.26, -.05, .42, .20, .18, .48)])
    p.path(d, (.62, .55), [(.86, .30, .80, -.02, .58, -.28), (.42, -.46, .44, -.66, .56, -.76)], .05)
    p.disc(b, -.02, .42, .40, .50, .15); p.disc(b, .18, .70, .34, .24)
    p.disc(b, -.30, -.22, .30, .25, .15); p.disc(b, -.52, -.13, .15, .12)
    p.poly(b, [(-.30, -.38), (-.24, -.68), (-.08, -.36)]); p.poly(b, [(-.44, -.38), (-.42, -.64), (-.26, -.42)])
    p.disc(0xffffff, -.38, -.26, .065); p.disc(0x101010, -.395, -.26, .040); p.disc(0x57434a, -.66, -.15, .035)
    p.path(b, (-.12, .12), [(-.30, .10, -.44, .16, -.50, .24)], .13)
    p.disc(b, .02, .92, .30, .08)
    acorn(p, -.58, .24, .24)
def acorn(p, x, y, s):
    p.c.save(); p.c.translate(x, y); p.c.scale(s, s)
    p.path(0xc98a3a, (-.62, 0), [(-.62, .7, -.2, .95, 0, 1.15), (.2, .95, .62, .7, .62, 0)]); p.path(0xe8b468, (-.36, .12), [(-.36, .5, -.24, .7, -.14, .8)], .12)
    p.path(0x6b4320, (-.78, .06), [(-.78, -.72, .78, -.72, .78, .06)]); p.path(0x6b4320, (0, -.4), [(.02, -.7, .1, -.8, .16, -.9)], .16); p.c.restore()
def goose(p):
    p.disc(0x8a7458, .30, .42, .66, .38, -.12); p.disc(0xb09a78, .42, .34, .46, .22, -.14); p.poly(0x5a4a38, [(.70, .20), (1.05, .06), (.94, .44)]); p.disc(0xf0ead8, .52, .62, .36, .16, -.1)
    p.disc(0xe4d9c0, -.22, .44, .24, .30)
    p.path(0x17161a, (-.22, .30), [(-.36, -.10, -.02, -.34, -.24, -.60)], .22); p.disc(0x17161a, -.32, -.66, .22, .17)
    p.path(0xf6f2e6, (-.20, -.72), [(-.12, -.56, -.20, -.48, -.32, -.50), (-.36, -.60, -.28, -.66, -.20, -.72)])
    p.poly(0x2a282c, [(-.48, -.78), (-.86, -.76), (-.50, -.64)]); p.poly(0x2a282c, [(-.50, -.62), (-.80, -.50), (-.46, -.54)]); p.poly(0xc2404a, [(-.50, -.66), (-.74, -.62), (-.50, -.59)])
    p.disc(0xffffff, -.38, -.70, .042); p.disc(0x000000, -.39, -.70, .024); p.path(0x17161a, (-.46, -.80), [(-.32, -.75)], .035)
    for x in (.16, .42): p.path(0x26242a, (x, .76), [(x, .96), (x - .16, .98)], .06)
def train(p):
    for k, c in enumerate((0x8c3a2a, 0x4a6a50, 0x3a5578)):
        x = -1.35 + k * .92; p.box(c, x, -.34, .84, .62); p.box(0x000000, x, .28, .84, .06)
        for i in range(7): p.box(0x000000, x + .06 + i * .115, -.30, .025, .54, .22)
        p.box(0xffffff, x + .30, -.32, .24, .58, .13)
        for i in (.14, .28, .58, .72): p.disc(0x15151a, x + i, .40, .075); p.disc(0x70707a, x + i, .40, .030)
    p.box(0x55555c, -3, .47, 6, .035)
def cup(p):
    p.poly(0xf7f1e4, [(-.42, -.50), (.42, -.50), (.30, .86), (-.30, .86)]); p.poly(0x7a4426, [(-.385, -.10), (.385, -.10), (.335, .46), (-.335, .46)]); p.box(0x2a1c16, -.47, -.64, .94, .15); p.box(0x3c2a20, -.38, -.74, .76, .11)
    p.c.save(); p.c.rectangle(-.36, -.08, .72, .52); p.c.clip(); at(p, .1, .16, .28, train); p.c.restore()
    for x in (-.2, 0, .2): p.path(0xffffff, (x, -.86), [(x - .10, -1.0, x + .10, -1.08, x, -1.22)], .045)
def plane(p):
    p.path(0xffffff, (-.95, .12), [(-.5, -.12, .5, -.16, .82, -.02), (1.0, .06, .9, .18, .7, .20), (.3, .24, -.5, .22, -.95, .12)]); p.poly(0xd8262e, [(-.95, .12), (-1.05, -.34), (-.84, -.34), (-.58, .02)])
    p.poly(0xcfd8e2, [(.12, .10), (-.34, .56), (-.18, .56), (.44, .12)]); p.poly(0xe6ecf2, [(.10, -.06), (-.16, -.38), (-.04, -.38), (.36, -.08)])
    for i in range(9): p.disc(0x2a3a5a, -.44 + i * .12, .03, .028)
    p.path(0x2a3a5a, (.70, -.04), [(.80, -.02), (.84, .04), (.70, .04)])
def cone(p):
    p.poly(0xf26a1b, [(-.14, -.90), (.14, -.90), (.52, .72), (-.52, .72)]); p.poly(0xffffff, [(-.245, -.46), (.245, -.46), (.33, -.10), (-.33, -.10)]); p.poly(0xffffff, [(-.385, .14), (.385, .14), (.45, .40), (-.45, .40)])
    p.path(0xd9560f, (-.78, .72), [(.78, .72), (.86, .92), (-.86, .92)]); p.poly(0x000000, [(.06, -.90), (.14, -.90), (.52, .72), (.24, .72)], .10)
def shovel(p):
    p.path(0xeaf3fb, (-1.3, 1), [(-1.2, .30, -.7, .20, -.4, .42), (-.1, .10, .4, .16, .6, .44), (.9, .30, 1.2, .5, 1.3, 1)]); p.path(0xc6dbec, (-1.3, 1), [(-.9, .66, -.4, .82, .1, .70), (.6, .60, 1.0, .8, 1.3, 1)])
    p.c.save(); p.c.rotate(.22); p.path(0x9a6a3a, (.0, .42), [(.0, -.86)], .09); p.path(0x2a2a30, (-.16, -.92), [(.16, -.92)], .10); p.path(0xc22a2a, (-.32, .16), [(.32, .16), (.36, .66), (.1, .78, -.1, .78, -.36, .66)]); p.path(0x8e1a1c, (0, .2), [(0, .66)], .035); p.c.restore()
    p.path(0xffffff, (-.6, 1), [(-.4, .56, .0, .60, .1, .74), (.3, .56, .7, .66, .8, 1)])
    for x, y in ((-.8, -.6), (-.5, -.1), (.8, -.7), (.62, -.2), (-.95, .05), (.98, .05), (-.35, -.8)): p.disc(0xffffff, x, y, .045)
def tart(p):
    p.disc(0x000000, 0, .62, .92, .16, a=.18); p.path(0xd8a052, (-.90, -.02), [(-.62, .74), (-.3, .86, .3, .86, .62, .74), (.90, -.02)])
    for i in range(9): x = -.8 + i * .2; p.path(0xb87c34, (x, .10), [(x * .74, .74)], .03)
    for i in range(16): a = i * math.tau / 16; p.disc(0xe8b868, math.cos(a) * .86, -.06 + math.sin(a) * .34, .15, .11)
    p.disc(0x8a4412, 0, -.06, .78, .28); p.disc(0xb8641c, -.04, -.09, .66, .21); p.disc(0xf0b050, -.24, -.16, .24, .05, -.1, .7)
    for x, y in ((-.36, .0), (.1, -.14), (.4, -.02), (0, .06), (-.12, -.2), (.28, .08), (-.52, -.10)): p.disc(0x3a1a10, x, y, .065, .045, x * 2)
def ring(p):
    p.disc(0xffffff, 0, 0, .98); p.disc(0x1c4fa0, 0, 0, .92)
    for k in range(3):
        p.c.save(); p.c.rotate(k * math.tau / 3); p.c.arc(0, 0, .52, -2.6, -1.15); p.col(0xffffff); p.c.set_line_width(.17); p.c.set_line_cap(0); p.c.stroke(); p.c.set_line_cap(1); a = -1.15; x, y = .52 * math.cos(a), .52 * math.sin(a); t = a + math.pi / 2
        p.poly(0xffffff, [(x + .34 * math.cos(t), y + .34 * math.sin(t)), (x + .24 * math.cos(a), y + .24 * math.sin(a)), (x - .24 * math.cos(a), y - .24 * math.sin(a))]); p.c.restore()
def leaf(p, c=0xd8481c):
    h = [(0, -1), (.17, -.66), (.38, -.76), (.32, -.26), (.60, -.50), (.66, -.34), (.98, -.38), (.86, -.08), (1, .02), (.52, .40), (.58, .56), (.06, .50), (.05, .98)]
    p.poly(c, h + [(-x, y) for x, y in reversed(h[1:])])
def bags(p):
    for x, y, c, r in ((-.7, -.55, 0xd8481c, -.5), (.1, -.82, 0xe8a01c, .3), (.72, -.45, 0xb8301c, .7), (-.2, -.28, 0xe87a1c, .1)): at(p, x, y, .24, lambda q: leaf(q, c), r)
    for x, w in ((-.92, .54), (-.30, .60), (.38, .54)):
        p.poly(0xb98a56, [(x, .06), (x + w, .06), (x + w - .03, .94), (x + .03, .94)]); p.poly(0x9a6f40, [(x + w * .72, .06), (x + w, .06), (x + w - .03, .94), (x + w * .74, .94)]); p.poly(0xcfa270, [(x + i * w / 6, .06 - (i % 2) * .05) for i in range(7)] + [(x + w, .14), (x, .14)])
        at(p, x + w * .36, .52, .15, lambda q: leaf(q, 0x7a5228))
def skyline(p):  # some town at dusk, a road into it
    p.disc(0xffc34a, .1, .0, .52)
    for i, (w, h) in enumerate(((.22, .5), (.16, .9), (.26, .66), (.18, 1.15), (.24, .8), (.2, 1.0), (.3, .55), (.2, .75))):
        x = -1.05 + i * .265; p.box(0x1c1838, x, .5 - h, w, h)
        for a in range(2):
            for b in range(int(h / .16)):
                if (a * 7 + b * 5 + i * 3) % 4: p.box(0xffd878, x + .04 + a * w * .46, .5 - h + .06 + b * .15, w * .22, .06)
    p.box(0x16203a, -1.2, .5, 2.4, .5); p.poly(0x34344a, [(-.08, .5), (.08, .5), (.7, 1), (-.7, 1)]); p.poly(0xf6d23a, [(-.008, .52), (.008, .52), (.03, .70), (-.03, .70)]); p.poly(0xf6d23a, [(-.035, .76), (.035, .76), (.06, 1), (-.06, 1)])
def tank(p):
    p.path(0x4d5a34, (-.95, .30), [(-.80, .02), (.72, .02), (.98, .26), (.90, .36), (-.90, .36)]); p.path(0x5d6c3e, (-.42, .04), [(-.42, -.30, -.2, -.36, .0, -.36), (.28, -.36, .42, -.24, .44, .04)]); p.path(0x4d5a34, (.38, -.16), [(1.2, -.22)], .09); p.path(0x4d5a34, (1.14, -.215), [(1.22, -.22)], .13); p.box(0x3c4728, -.14, -.46, .26, .11)
    p.path(0x23261c, (-.84, .50), [(.84, .50)], .36)
    for i in range(6): p.disc(0x6b7a48, -.75 + i * .30, .50, .125); p.disc(0x2c3020, -.75 + i * .30, .50, .045)
def two(p):  # two cars nose to tail
    for x, y, c, d in ((-.42, .34, 0xd8302a, 0x9a1c1a), (.40, -.18, 0x2a86d8, 0x1a5a9a)):
        p.path(c, (x - .56, y + .16), [(x - .58, y - .04), (x - .34, y - .08), (x - .20, y - .30), (x + .18, y - .30), (x + .34, y - .08), (x + .58, y - .02), (x + .58, y + .16)]); p.path(0xd4ecf6, (x - .25, y - .08), [(x - .15, y - .24), (x - .02, y - .24), (x - .02, y - .08)]); p.path(0xd4ecf6, (x + .03, y - .08), [(x + .03, y - .24), (x + .15, y - .24), (x + .25, y - .08)])
        p.box(d, x - .56, y + .08, 1.14, .08)
        for w in (-.34, .34): p.disc(0x15151a, x + w, y + .16, .13); p.disc(0xb8bcc4, x + w, y + .16, .06)


# name: background, second colour, picture, size of it, head lines, line below, what it is called, colours of the letters (head, below, name), fonts (head, name)
ADS = {
    "acorn-and-forget": (0xf4b91e, 0xe59c10, squirrel, 1.0, ["WE BURIED", "YOUR MONEY."], "Somewhere. Probably the park.", "Acorn & Forget Savings", (0x1c1a1e, 0x4a2c08, 0x1c1a1e), (IMPACT, SLAB)),
    "angry-gander": (0x12706a, 0x0d5852, goose, 1.0, ["HE STARTED", "IT."], "Goose damage. River path or parking lot.", "Angry Gander Insurance", (0xffffff, 0xbfe8dc, 0xffd24a), (IMPACT, COPPER)),
    "long-freight": (0x3a2018, 0x2a1610, cup, .86, ["TRAIN'S", "COMING."], "You have time for a large.", "Long Freight Coffee", (0xf8e8cc, 0xe8b878, 0xffffff), (SLAB, BRUSH)),
    "wrong-london": (0x2a6fc4, 0x1d56a0, plane, 1.0, ["NO, THE", "OTHER ONE."], "London to London. Return, please.", "Wrong London Travel", (0xffffff, 0xd4e8ff, 0xffe04a), (IMPACT, COPPER)),
    "year-round-cones": (0x24262c, 0x181a1e, cone, .95, ["ROAD WORK", "SEASON IS HERE."], "January to December.", "Year Round Cone Rental", (0xff8a2a, 0xffffff, 0xffffff), (IMPACT, COND)),
    "second-windrow": (0x2b4a7e, 0x1e3862, shovel, 1.19, ["THE PLOW", "COMES BACK."], "So does your back pain.", "Second Windrow Shovels", (0xffffff, 0xcfe2f6, 0xff6a5a), (IMPACT, SLAB)),
    "dots-tarts": (0xf6dfe0, 0xeec6ca, tart, .95, ["RAISINS.", "NO APOLOGY."], "Settling butter tart fights since breakfast.", "Dot's Butter Tarts", (0x8c1c34, 0x5a3038, 0x8c1c34), (SLAB, BRUSH)),
    "still-in-there": (0x1d7a45, 0x146236, ring, .82, ["STILL IN", "THERE?"], "Roundabout lessons. We come and get you.", "Second Exit Driving School", (0xffffff, 0xd4f0dc, 0xffe04a), (IMPACT, COND)),
    "nine-bags": (0xf3e6c8, 0xe6d2a4, bags, .95, ["ONE TREE.", "NINE BAGS."], "We rake. You point.", "Nine Bags Leaf Removal", (0xa8361a, 0x5a4420, 0x3a2a12), (IMPACT, SLAB)),
    "forest-city-online": (0x3a2a6a, 0x271b4c, skyline, 1.19, ["PLAY IT WITH", "FRIENDS."], "One town, everybody in it.", "forestcity519.ca", (0xffffff, 0xf6c8e0, 0xffd24a), (IMPACT, COND)),
    "forest-city-tank": (0xe8dcc0, 0xd6c69e, tank, .95, ["PARKING WAS", "NEVER EASIER."], "Forest City. The game you are in.", "forestcity519.ca", (0x2c3020, 0x4a4a34, 0xb8301c), (IMPACT, COND)),
    "forest-city-race": (0xffffff, 0xe4e8ee, two, .95, ["RACE YOU TO", "THE RIVER."], "Shared worlds, free. Bring a friend.", "forestcity519.ca", (0x1a1c24, 0x4a5060, 0xd8302a), (IMPACT, COND)),
}


def draw(name, where):
    bg, bg2, pic, s, head, below, who, (c1, c2, c3), (f1, f2) = ADS[name]; w, h = SIZE[where]; p = Pen(w, h); p.box(bg, 0, 0, w, h)
    if where == "billboard":
        p.poly(bg2, [(w * .60, 0), (w, 0), (w, h), (w * .52, h)]); at(p, w * (.785 if s < 1.1 else .86), h * .50, h * .42 * s, pic)
        y, m, k = h * .22, w * .52, min(124, *(150 * w * .52 / p.width(t, f1, 150) for t in head))
        for i, t in enumerate(head): p.text(t, f1, k, w * .045, y + i * k * 1.02, c1, m, -1)
        p.text(below, COND, 42, w * .045, h * .675, c2, w * .50, -1); p.text(who, f2, 56, w * .045, h * .855, c3, w * .50, -1)
    elif where == "bus-side":
        p.poly(bg2, [(0, 0), (w * .27, 0), (w * .22, h), (0, h)]); at(p, w * .125, h * .5, h * .43 * min(s, 1.1), pic)
        p.text(" ".join(head), f1, 92, w * .285, h * .36, c1, w * .685, -1)
        a = p.width(who, f2, 40); k = min(1, w * .42 / a); p.text(who, f2, 40, w * .97, h * .80, c3, w * .42, 1); p.text(below, COND, 36, w * .285, h * .80, c2, w * .66 - a * k, -1)
    elif where == "bus-back":
        p.poly(bg2, [(0, 0), (w * .34, 0), (w * .28, h), (0, h)]); at(p, w * .155, h * .5, h * .43 * min(s, 1.1), pic)
        p.text(" ".join(head), f1, 72, w * .36, h * .36, c1, w * .61, -1); p.text(who, f2, 44, w * .36, h * .76, c3, w * .61, -1)
    else:
        p.poly(bg2, [(0, h * .40), (w, h * .33), (w, h * .80), (0, h * .80)]); k = min(104, *(104 * w * .88 / p.width(t, f1, 104) for t in head))
        for i, t in enumerate(head): p.text(t, f1, k, w / 2, h * .115 + i * k * 1.05, c1, w * .88)
        at(p, w / 2, h * .575, w * .36 * min(s, 1), pic); p.text(below, COND, 32, w / 2, h * .85, c2, w * .90); p.text(who, f2, 44, w / 2, h * .935, c3, w * .90)
    im = Image.frombuffer("RGBA", (w * 2, h * 2), p.s.get_data(), "raw", "BGRA", p.s.get_stride(), 1).convert("RGB").resize((w, h), Image.LANCZOS)
    im.quantize(128, Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE).save(f"{ROOT}/ads/{name}-{where}.png", optimize=True)


if __name__ == "__main__":
    for n in sys.argv[1:] or ADS:
        for q in SIZE: draw(n, q)
    os.unlink(_conf.name)
