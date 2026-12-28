#!/usr/bin/env python3
"""Paints the five Layer 2 pictures, the inks of the text and the key cap.
Every shape here is our own.

usage: tools/art/paint.py [SHEET.png]

It writes data/views.bin (the pictures, 320 x 256, column by column),
gfx/palettes/views.nxp and src/setup/inks.h. SHEET.png gets all five together.

A picture is painted in ramps: a colour is a ramp and a level, and a level
between two steps goes to the nearest. So each surface has clean bands of the
Next's own colours, with no dither.
"""
import math
import os
import random
import sys

from PIL import Image, ImageDraw

TOP = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
W, H = 320, 256
S = 4                           # shapes are cut at 4 times the size
VIEWS = ('title', 'studio', 'question', 'desk', 'card')

# Ramps from dark to light, as the Next's 3 bits for red, green and blue.
RAMPS = {
    'night': [(0, 0, 0), (0, 0, 1), (0, 0, 2), (0, 0, 3), (0, 1, 3), (0, 1, 4), (0, 2, 5), (1, 3, 6)],
    'beam': [(0, 0, 2), (0, 0, 3), (0, 1, 3), (0, 1, 4), (0, 2, 4), (1, 2, 5), (1, 3, 5), (2, 4, 6), (3, 5, 6), (5, 6, 7), (7, 7, 7)],
    'floor': [(0, 0, 0), (0, 0, 1), (0, 0, 2), (0, 1, 3), (1, 2, 4), (2, 3, 5), (3, 4, 5), (4, 5, 6), (6, 6, 7), (7, 7, 7)],
    'leather': [(0, 0, 0), (1, 0, 0), (1, 1, 1), (2, 1, 1), (2, 2, 2), (3, 2, 2), (4, 3, 3), (5, 5, 5), (7, 7, 7)],
    'chrome': [(1, 1, 1), (2, 2, 2), (3, 3, 4), (4, 4, 5), (5, 5, 6), (6, 6, 7), (7, 7, 7)],
    'red': [(1, 0, 0), (2, 0, 0), (3, 0, 0), (4, 0, 0), (5, 0, 0), (6, 1, 0), (7, 1, 1), (7, 3, 2)],
    'wood': [(1, 0, 0), (1, 1, 0), (2, 1, 0), (3, 1, 0), (3, 2, 1), (4, 2, 1), (5, 3, 1), (6, 4, 2)],
    'paper': [(4, 4, 3), (5, 5, 4), (6, 6, 5), (7, 7, 5), (7, 7, 6), (7, 7, 7)],
    'gold': [(2, 1, 0), (3, 2, 0), (4, 3, 0), (5, 4, 1), (6, 5, 1), (7, 6, 2), (7, 7, 4)],
    'green': [(0, 1, 0), (0, 2, 1), (0, 3, 1), (1, 4, 2), (2, 5, 3), (4, 6, 4)],
    'pale': [(3, 4, 6), (4, 5, 6), (5, 6, 7)],
}
FIRST, COLOURS = {}, []
for name, ramp in RAMPS.items():
    FIRST[name] = len(COLOURS)
    COLOURS += ramp
assert len(COLOURS) < 227


class View:
    def __init__(self):
        self.im = Image.new('P', (W, H), 0)
        self.im.putpalette([v * 255 // 7 for c in COLOURS for v in c] + [0] * (768 - 3 * len(COLOURS)))
        self.px = self.im.load()

    def dot(self, x, y, ramp, level):
        if 0 <= x < W and 0 <= y < H:
            top = len(RAMPS[ramp]) - 1
            self.px[x, y] = FIRST[ramp] + max(0, min(top, int(level + 0.5)))

    def fill(self, shape, ramp, level):
        """shape: a mask. level: a number, or a function of x and y."""
        mask, box = shape
        if not box:
            return
        m = mask.load()
        for y in range(max(0, box[1]), min(H, box[3])):
            for x in range(max(0, box[0]), min(W, box[2])):
                if m[x, y]:
                    self.dot(x, y, ramp, level(x, y) if callable(level) else level)


def shape(draw):
    """A mask from drawing at a larger size: a pixel is in when half of it is."""
    big = Image.new('L', (W * S, H * S), 0)
    draw(ImageDraw.Draw(big))
    small = big.resize((W, H), Image.BOX).point(lambda v: 255 if v >= 128 else 0)
    return small, small.getbbox()


def big(points):
    return [(x * S, y * S) for x, y in points]


def poly(points):
    return shape(lambda d: d.polygon(big(points), fill=255))


def rect(x0, y0, x1, y1, r=0):
    return shape(lambda d: d.rounded_rectangle([x0 * S, y0 * S, x1 * S - 1, y1 * S - 1], r * S, fill=255))


def oval(x0, y0, x1, y1):
    return shape(lambda d: d.ellipse([x0 * S, y0 * S, x1 * S - 1, y1 * S - 1], fill=255))


def line(points, width):
    def draw(d):
        d.line(big(points), fill=255, width=int(width * S), joint='curve')
        for x, y in big(points):
            r = width * S / 2
            d.ellipse([x - r, y - r, x + r, y + r], fill=255)
    return shape(draw)


def curve(*p, n=16):
    """Points of a Bezier curve."""
    out = []
    for i in range(n + 1):
        t, q = i / n, list(p)
        while len(q) > 1:
            q = [((1 - t) * a[0] + t * b[0], (1 - t) * a[1] + t * b[1]) for a, b in zip(q, q[1:])]
        out.append(q[0])
    return out


def chair(v, cx, base, k):
    """The black chair of leather and chrome. base is the floor, k the size:
    1 is 100 pixels high."""
    def at(x, y):
        return cx + x * k, base - y * k

    def pts(*p):
        return [at(*q) for q in p]

    def lit(x0, y0, across, up, low, high):
        """Light from the top left: a level from the place in the cushion."""
        def level(x, y):
            u, w = ((x - cx) / k - x0) / across, ((base - y) / k - y0) / up
            return low + (high - low) * max(0, min(1, 0.62 * w + 0.38 * (1 - u)))
        return level

    # the star foot and the column
    for x, y, d in ((-34, 3, 3), (34, 3, 3), (-17, -3, 4), (17, -3, 4), (0, 6, 3)):
        v.fill(line(pts((0, 11), (x, y)), d * k), 'chrome', 2.4 if x > 0 else 4)
        v.fill(line(pts((0, 12.3), (x * 0.94, y + 1.3)), 1.1 * k), 'chrome', 6 if x <= 0 else 4)
        a, b = at(x, y)
        v.fill(oval(a - 3 * k, b - 1.6 * k, a + 3 * k, b + 2.2 * k), 'leather', 1)
    v.fill(poly(pts((-3.4, 10), (3.4, 10), (3.4, 27), (-3.4, 27))), 'chrome',
           lambda x, y: 5.5 - abs((x - cx) / k + 1.2) * 1.4)
    # the back: a shell, then three cushions
    v.fill(poly(curve(at(-31, 40), at(-36, 76), at(-30, 100), at(-18, 101)) +
                curve(at(18, 101), at(30, 100), at(36, 76), at(31, 40))), 'leather', lit(-34, 40, 68, 60, 0.4, 2.6))
    for y0, y1, w0, w1 in ((44, 60, 27.5, 28.5), (61, 78, 28.5, 28), (79, 97.5, 28, 22)):
        v.fill(poly(curve(at(-w0, y0 + 2), at(-w0 - 1.5, (y0 + y1) / 2), at(-w1, y1 - 2)) +
                    curve(at(-w1 + 1, y1 - 1), at(0, y1 + 2), at(w1 - 1, y1 - 1)) +
                    curve(at(w1, y1 - 2), at(w0 + 1.5, (y0 + y1) / 2), at(w0, y0 + 2)) +
                    curve(at(w0 - 1, y0 + 1), at(0, y0 - 1.5), at(-w0 + 1, y0 + 1))),
               'leather', lit(-w0, y0, 2 * w0, y1 - y0, 0.9, 5.6))
        v.fill(line(curve(at(-w1 + 5, y1 - 2.6), at(-6, y1 + 0.2), at(w1 * 0.35, y1 - 1.8)), 1.5 * k), 'leather', 7)
        for x in (-10, 10):             # buttons
            a, b = at(x, (y0 + y1) / 2)
            v.fill(oval(a - 1.7 * k, b - 1.4 * k, a + 1.7 * k, b + 1.4 * k), 'leather', 0)
            v.fill(oval(a - 1.4 * k, b - 1.3 * k, a + 0.2 * k, b - 0.1 * k), 'leather', 6)
    # the seat
    v.fill(poly(curve(at(-35, 30), at(-37, 42), at(-30, 45)) + curve(at(30, 45), at(37, 42), at(35, 30)) +
                curve(at(33, 25), at(0, 21), at(-33, 25))), 'leather', lit(-36, 22, 72, 24, 0.5, 5.4))
    v.fill(line(curve(at(-30, 42.5), at(0, 45), at(20, 43)), 1.6 * k), 'leather', 7)
    v.fill(line(curve(at(-34, 31), at(0, 27.5), at(34, 31)), 1 * k), 'leather', 0)
    # the arms: chrome under a pad
    for s in (-1, 1):
        v.fill(line(curve(at(s * 33, 30), at(s * 47, 30), at(s * 46, 44), at(s * 45, 57)), 3 * k), 'chrome', 4 if s < 0 else 2.4)
        v.fill(line(curve(at(s * 33, 31), at(s * 46, 31), at(s * 45, 44), at(s * 44, 57)), 1 * k), 'chrome', 6 if s < 0 else 4)
        a = [at(s * 38 - 8, 56), at(s * 38 - 8, 63), at(s * 38 + 9, 63), at(s * 38 + 9, 56)]
        v.fill(poly(curve(a[0], (a[0][0] - 2 * k, a[0][1] - 4 * k), a[1]) + curve(a[2], (a[2][0] + 2 * k, a[2][1] + 4 * k), a[3])),
               'leather', lit(s * 38 - 8, 56, 17, 7, 0.8, 5.5))
        v.fill(line([at(s * 38 - 6, 62), at(s * 38 + 4, 62)], 1.3 * k), 'leather', 7)


def lamp(v, x, y, s):
    """A studio lamp that looks down and to the middle."""
    v.fill(line([(x, 0), (x, y - 3)], 3), 'chrome', 1)
    a, c = math.sin(s), math.cos(s)

    def at(u, w):
        return x + u * c + w * a, y - u * a + w * c
    v.fill(poly([at(-6, -4), at(6, -4), at(10, 12), at(-10, 12)]), 'chrome', lambda px, py: 2.6 - (px - x) * 0.14)
    v.fill(poly([at(-10, 12), at(10, 12), at(9, 15), at(-9, 15)]), 'beam', 10)


def hall(v, cx, floor, half, dim, low=0):
    """The dark studio with one beam of light on cx. half: the beam's half width
    at the floor."""
    for y in range(floor):
        for x in range(W):
            panel = abs((x - cx) % 40 - 20)
            level = 1.5 + 1.3 * (1 - y / floor) - (1.2 if panel > 18.5 else 0)
            level -= abs(x - cx) / 150
            v.dot(x, y, 'night', level)
    for y in range(floor, H):
        for x in range(W):
            dx, dy = (x - cx) / half, (y - floor - 22) / (half * 0.26)
            r = math.hypot(dx, dy)
            v.dot(x, y, 'floor', max(low + 0.8, 8.6 - r * r * 6.2 - max(0, r - 0.8) * 2) if r < 1.35 else low + 0.8 - (y - floor) / 90)
    for y in range(0, floor + 24):
        w = 14 + (half - 14) * y / (floor + 24)
        for x in range(int(cx - w), int(cx + w) + 1):
            e = abs(x - cx) / w
            step = 1 if e < 0.36 else 0.62 if e < 0.7 else 0.3
            if y < floor:
                v.dot(x, y, 'beam', dim * step)


def heads(v, base, seed, ramp='night', level=0.4, size=13):
    """People who watch, from behind."""
    rnd = random.Random(seed)
    x = -4
    while x < W + 10:
        r = size * (0.82 + rnd.random() * 0.3)
        y = base + rnd.random() * 7
        body = poly(curve((x - r * 1.9, H + 4), (x - r * 1.7, y + r * 1.3), (x - r * 0.4, y + r * 1.15)) +
                    curve((x + r * 0.4, y + r * 1.15), (x + r * 1.7, y + r * 1.3), (x + r * 1.9, H + 4)))
        head = oval(x - r * 0.72, y - r * 0.9, x + r * 0.72, y + r * 0.95)
        for s in (body, head):
            v.fill(s, ramp, level + 2.2)
        moved = 1.6 if x < W / 2 else -1.6      # the light comes from the middle
        v.fill(poly(curve((x - r * 1.9 - moved, H + 4), (x - r * 1.7 - moved, y + r * 1.3 + 2), (x - r * 0.4, y + r * 1.15 + 2)) +
                    curve((x + r * 0.4, y + r * 1.15 + 2), (x + r * 1.7 - moved, y + r * 1.3 + 2), (x + r * 1.9 - moved, H + 4))), ramp, level)
        v.fill(oval(x - r * 0.72 - moved, y - r * 0.9 + 1.6, x + r * 0.72 - moved, y + r * 0.95 + 1), ramp, level)
        x += r * 2.35


def board(v, x0, y0, x1, y1, ramp, level, r=5, edge='chrome'):
    """A panel with a metal edge that has light from above."""
    v.fill(rect(x0 + 3, y0 + 4, x1 + 3, y1 + 4, r), 'night', 0)
    v.fill(rect(x0, y0, x1, y1, r), edge, lambda x, y: 5 - 3.4 * (y - y0) / (y1 - y0))
    v.fill(rect(x0 + 2, y0 + 2, x1 - 2, y1 - 2, r - 1), 'night', 0)
    v.fill(rect(x0 + 3, y0 + 3, x1 - 3, y1 - 3, r - 2), ramp, level)


def shade(y0, y1, high, low):
    return lambda x, y: high + (low - high) * (y - y0) / (y1 - y0)


def view_title():
    v = View()
    hall(v, 116, 206, 92, 4.4)
    # the red house of the publisher: its name comes from the tape
    v.fill(poly([(6, 101), (34, 52), (286, 52), (314, 101)]), 'red', shade(52, 101, 5, 2.4))
    v.fill(poly([(34, 52), (286, 52), (287, 54), (33, 54)]), 'red', 7)
    v.fill(poly([(6, 101), (314, 101), (314, 104), (6, 104)]), 'red', 0.6)
    for x, y, w in ((222, 41, 30), (230, 24, 14)):
        v.fill(rect(x, y, x + w, y + 12 if w == 30 else 42), 'red', lambda a, b: 5 if a < x + w * 0.62 else 2.6)
    v.fill(rect(235, 10, 239, 25), 'red', 4)
    v.fill(oval(233, 6, 241, 12), 'red', 6)
    # three signs
    board(v, 34, 107, 198, 128, 'night', shade(107, 128, 5, 3))
    board(v, 34, 137, 198, 177, 'night', shade(137, 177, 4, 2))
    board(v, 203, 104, 293, 164, 'red', shade(104, 164, 3.4, 1.4))
    board(v, 203, 186, 293, 206, 'night', shade(186, 206, 4, 2))
    chair(v, 116, 246, 0.62)
    return v


def view_studio():
    v = View()
    hall(v, 160, 218, 104, 3.2)
    lamp(v, 160, 6, 0)
    lamp(v, 38, 14, 0.7)
    lamp(v, 282, 14, -0.7)
    board(v, 78, 32, 242, 56, 'night', shade(32, 56, 4, 2.4))
    chair(v, 160, 249, 0.5)
    return v


def view_question():
    v = View()
    hall(v, 160, 236, 150, 1.6)
    board(v, 78, 32, 242, 56, 'night', shade(32, 56, 4, 2.4))
    board(v, 26, 58, 294, 121, 'night', shade(58, 121, 3.4, 1.6))
    board(v, 26, 124, 294, 147, 'night', shade(124, 147, 3, 2))
    board(v, 26, 149, 220, 206, 'night', shade(149, 206, 2.6, 1.2))
    board(v, 223, 149, 294, 206, 'red', shade(149, 206, 2.4, 0.8))
    v.fill(rect(228, 165, 289, 202, 2), 'night', 0)
    heads(v, 226, 5, level=0)
    return v


def grain(v, light):
    rnd = random.Random(3)
    waves = [(rnd.uniform(0.01, 0.03), rnd.uniform(0, 6), rnd.uniform(1.5, 4)) for _ in range(4)]
    plank = [rnd.uniform(-0.6, 0.6) for _ in range(12)]
    for y in range(H):
        for x in range(W):
            n, inside = divmod(y, 43)
            bend = y + sum(a * math.sin(x * f + p + n * 2) for f, p, a in waves)
            level = 2.6 + plank[n] + 0.75 * math.sin(bend * 0.62) * math.sin(bend * 0.17 + n)
            level += light * (1 - math.hypot((x - 60) / 260, (y - 20) / 230))
            if inside == 0:
                level = 0
            elif inside == 1:
                level += 0.8
            v.dot(x, y, 'wood', level)


def view_desk():
    """The table of the person who makes the quiz: a green blotter to write on."""
    v = View()
    grain(v, 1.6)
    v.fill(rect(29, 62, 302, 226, 4), 'wood', 0)
    v.fill(rect(24, 57, 296, 220, 4), 'leather', shade(57, 220, 3.6, 1.6))
    v.fill(rect(29, 62, 291, 215, 2), 'green', lambda x, y: 2.4 - math.hypot((x - 90) / 150, (y - 70) / 110))
    for x, y, sx, sy in ((24, 57, 1, 1), (296, 57, -1, 1), (24, 220, 1, -1), (296, 220, -1, -1)):
        v.fill(poly([(x, y), (x + 26 * sx, y), (x, y + 26 * sy)]), 'gold', lambda a, b: 4.6 - (abs(a - x) + abs(b - y)) / 9)
    board(v, 62, 30, 258, 53, 'night', shade(30, 53, 4, 2.4), edge='gold')
    # a fountain pen under the blotter
    v.fill(line([(92, 243), (214, 236)], 8), 'wood', 0)
    v.fill(line([(90, 239), (212, 232)], 8), 'leather', 2)
    v.fill(line([(92, 237), (210, 230.4)], 1.6), 'leather', 7)
    v.fill(line([(146, 235.8), (149, 235.6)], 8), 'gold', 5)
    v.fill(poly([(216, 228), (238, 230.6), (216, 236)]), 'gold', 5)
    v.fill(line([(218, 232), (234, 230.8)], 1), 'gold', 1)
    return v


def view_card():
    """Cards for the question, its answer and the notes, on the same table."""
    v = View()
    grain(v, 1.6)

    def paper(x0, y0, x1, y1, rule=None):
        v.fill(rect(x0 + 4, y0 + 5, x1 + 4, y1 + 5, 3), 'wood', 0)
        v.fill(rect(x0, y0, x1, y1, 3), 'paper', 1)
        v.fill(rect(x0, y0, x1 - 1, y1 - 1, 3), 'paper', lambda x, y: 4.4 - (x + y - x0 - y0) / 260)
        for y in range(7, H, 8):
            if rule and rule < y < y1 - 3:
                v.fill(rect(x0 + 3, y, x1 - 3, y + 1), 'pale', 1)
    paper(60, 34, 262, 50)
    paper(22, 53, 298, 126, 70)
    paper(22, 132, 298, 173, 140)
    paper(22, 176, 298, 215)
    v.fill(rect(25, 67, 295, 68), 'red', 6)
    # a paper clip on the first card
    for n, c in ((0, 2), (-1, 5)):
        v.fill(line([(276, 48 + n), (276, 68 + n), (282, 70 + n), (282, 44 + n), (272, 44 + n), (272, 64 + n)], 1.6), 'chrome', c)
    # a pencil below the cards
    v.fill(line([(96, 238), (226, 232)], 7), 'wood', 0)
    v.fill(line([(94, 234), (222, 228)], 7), 'gold', 4)
    v.fill(line([(94, 232), (222, 226)], 2), 'gold', 6)
    v.fill(line([(94, 236.4), (222, 230.4)], 2), 'gold', 2)
    v.fill(poly([(222, 224), (240, 227), (222, 232)]), 'paper', 2)
    v.fill(poly([(234, 226), (241, 227), (234, 229)]), 'leather', 0)
    v.fill(line([(90, 234.2), (96, 234)], 7), 'red', 5)
    v.fill(line([(98, 233.8), (101, 233.6)], 7), 'chrome', 4)
    return v


# --- text inks: 8 colours from the top row to the bottom one, and the shadow --

def rgb(c):
    return c[0] << 5 | c[1] << 2 | c[2] >> 1


def ramp8(*stops):
    out = []
    for i in range(8):
        at = i * (len(stops) - 1) / 7
        a, b = stops[int(at)], stops[min(len(stops) - 1, int(at) + 1)]
        out.append(tuple(round(p + (q - p) * (at - int(at))) for p, q in zip(a, b)))
    return out


BLACK, CREAM = (0, 0, 0), (5, 5, 4)
INKS = [
    (ramp8((7, 7, 7), (7, 7, 7), (5, 6, 7)), BLACK),            # text
    (ramp8((7, 7, 5), (7, 6, 1), (6, 4, 0)), BLACK),            # title
    (ramp8((6, 7, 7), (4, 6, 7), (3, 5, 7)), BLACK),            # prompt
    (ramp8((7, 7, 4), (7, 7, 1), (7, 6, 0)), BLACK),            # typed
    (ramp8((6, 7, 5), (3, 7, 3), (1, 6, 2)), BLACK),            # good
    (ramp8((7, 6, 4), (7, 4, 1), (7, 2, 0)), BLACK),            # bad
    (ramp8((3, 0, 0), (2, 0, 0)), (6, 6, 5)),                   # key cap
    (ramp8((0, 1, 4), (0, 0, 3)), CREAM),                       # card
    (ramp8((5, 0, 0), (4, 0, 0)), CREAM),                       # card heading
    (ramp8((1, 1, 1), (0, 0, 0)), CREAM),                       # typed on a card
    ([(7, 7, 7)] * 8, (2, 0, 0)),                               # logo
    (ramp8((7, 7, 5), (7, 7, 3)), (2, 1, 0)),                   # score, top row
    (ramp8((7, 7, 2), (7, 5, 0)), (2, 1, 0)),
    (ramp8((7, 5, 0), (7, 3, 0)), (2, 1, 0)),
    (ramp8((7, 5, 1), (7, 6, 2), (7, 5, 1)), BLACK),            # cursor
    (ramp8((5, 5, 6), (4, 4, 5)), BLACK),                       # dim
]

CAP = [(0, 0, 0), (0, 0, 0), (7, 7, 7), (7, 7, 6), (6, 6, 5), (5, 5, 4), (4, 4, 3), (3, 2, 2)]
CAP_ROWS = [  # left end: how far the cap is in, and its colour, for each row
    (3, 2), (1, 2), (1, 3), (0, 3), (0, 3), (0, 3), (0, 4), (0, 4), (0, 4), (0, 4), (0, 5), (1, 5), (1, 6), (2, 6), (2, 7), (4, 7)]


def cap_tile(end):
    out = bytearray()
    for inset, c in CAP_ROWS:
        row = [c] * 16
        for i in range(inset):
            row[i if end < 0 else 15 - i] = 0 if end else c
        if end and inset < 4:
            row[inset if end < 0 else 15 - inset] = 7 if end > 0 else max(2, c - 1)
        out += bytes(a << 4 | b for a, b in zip(row[::2], row[1::2]))
    return out


def header():
    def rows(data):
        return ',\n'.join('    ' + ', '.join(f'0x{b:02X}' for b in data[i:i + 16]) for i in range(0, len(data), 16))
    table = bytearray()
    for ramp, shadow in INKS:
        table += bytes([0] + [rgb(c) for c in ramp] + [rgb(shadow)] + [0] * 6)
    cap = bytes(rgb(c) for c in CAP) + bytes(8)
    tiles = cap_tile(-1) + cap_tile(0) + cap_tile(1)
    with open(os.path.join(TOP, 'src', 'setup', 'inks.h'), 'w') as f:
        f.write('/* Written by tools/art/paint.py. */\n#ifndef INKS_H\n#define INKS_H\n\n'
                f'static const uint8_t inks[256] = {{\n{rows(table)}\n}};\n\n'
                f'static const uint8_t cap_colours[16] = {{\n{rows(cap)}\n}};\n\n'
                f'/* The left end, the middle and the right end of a key cap. */\n'
                f'static const uint8_t cap_patterns[384] = {{\n{rows(tiles)}\n}};\n\n#endif\n')


def main():
    header()
    pal = bytearray()
    for r, g, b in COLOURS + [(0, 0, 0)] * (256 - len(COLOURS)):
        pal += bytes([r << 5 | g << 2 | b >> 1, b & 1])
    with open(os.path.join(TOP, 'gfx', 'palettes', 'views.nxp'), 'wb') as f:
        f.write(pal)
    data = bytearray()
    sheet = Image.new('RGB', (W * 2 + 8, H * 3 + 16), (60, 60, 60))
    for n, name in enumerate(VIEWS):
        v = globals()['view_' + name]()
        data += v.im.transpose(Image.TRANSPOSE).tobytes()
        sheet.paste(v.im.convert('RGB'), (n % 2 * (W + 8), n // 2 * (H + 8)))
    with open(os.path.join(TOP, 'data', 'views.bin'), 'wb') as f:
        f.write(data)
    if len(sys.argv) > 1:
        sheet.save(sys.argv[1])


main()
