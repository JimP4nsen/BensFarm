"""Generate fallback previews of the flat cellar decorations.

    python tools/art/make_cellar_clutter.py [--output-dir DIR] [name ...]

Each sheet has one column per decoration and one row per floor, tinted to that floor's stone.
"""
from __future__ import annotations

import math
import random

from PIL import Image

from make_art import generate_missing

FRAME = 32
STAIN = (128, 96)

# The median floor colour of each atlas in CELLAR_ATLASES (cellar, slate, moss, sandstone, rootbed).
FLOORS = [(62, 52, 75), (51, 64, 73), (70, 73, 55), (76, 59, 49), (70, 49, 49)]

# The columns of cellar_clutter.png. MapView.CLUTTER names them too.
THINGS = ["pebbles", "rubble", "puddle", "moss", "shards", "bones", "leaves", "root", "buttons", "grain", "candle", "soil"]

Color = tuple[int, int, int]


def mix(a: Color, b: Color, t: float) -> Color:
    return tuple(round(a[i] + (b[i] - a[i]) * t) for i in range(3))


def shade(c: Color, f: float) -> Color:
    return tuple(max(0, min(255, round(v * f))) for v in c)


class Canvas:
    def __init__(self, img: Image.Image, ox: int, oy: int, w: int, h: int):
        self.img, self.ox, self.oy, self.w, self.h = img, ox, oy, w, h

    def put(self, x: int, y: int, c: Color, a: int = 255) -> None:
        if 0 <= x < self.w and 0 <= y < self.h:
            if a >= 255:
                self.img.putpixel((self.ox + x, self.oy + y), (*c, 255))
                return
            old = self.img.getpixel((self.ox + x, self.oy + y))
            if old[3] == 0:
                self.img.putpixel((self.ox + x, self.oy + y), (*c, a))
            else:
                t = a / 255
                self.img.putpixel((self.ox + x, self.oy + y), (*mix(old[:3], c, t), max(old[3], a)))

    def get(self, x: int, y: int) -> tuple[int, int, int, int]:
        if 0 <= x < self.w and 0 <= y < self.h:
            return self.img.getpixel((self.ox + x, self.oy + y))
        return (0, 0, 0, 0)


def stone(cv: Canvas, cx: float, cy: float, rx: float, ry: float, base: Color, rng: random.Random,
          outline: Color | None = None) -> None:
    """A rounded lump lit from the top left, with a dark rim at the bottom right and a contact shade below it."""
    dark = shade(base, 0.62)
    light = mix(base, (230, 225, 235), 0.28)
    outline = outline or shade(base, 0.42)
    wob = [rng.uniform(-0.12, 0.12) for _ in range(8)]
    cells = set()
    for y in range(int(cy - ry - 2), int(cy + ry + 3)):
        for x in range(int(cx - rx - 2), int(cx + rx + 3)):
            dx, dy = (x + 0.5 - cx) / rx, (y + 0.5 - cy) / ry
            ang = math.atan2(dy, dx)
            r = 1 + wob[int((ang + math.pi) / (2 * math.pi) * 8) % 8]
            if dx * dx + dy * dy <= r * r:
                cells.add((x, y))
    # Shade under it first, so the stone covers its top.
    for x, y in cells:
        if (x, y + 1) not in cells:
            cv.put(x, y + 1, (20, 16, 24), 90)
    for x, y in cells:
        dx, dy = (x + 0.5 - cx) / rx, (y + 0.5 - cy) / ry
        edge = any(n not in cells for n in ((x + 1, y), (x, y + 1), (x - 1, y), (x, y - 1)))
        lit = -dx * 0.7 - dy * 0.9
        if edge and (dx > -0.2 or dy > 0.1):
            c = outline
        elif lit > 0.55:
            c = light
        elif lit < -0.35:
            c = dark
        else:
            c = base
        cv.put(x, y, c)


def stone_colour(floor: Color) -> Color:
    """Loose stone: a little lighter and greyer than the floor it lies on."""
    return mix(shade(floor, 1.45), (120, 116, 122), 0.25)


def pebbles(cv: Canvas, floor: Color, rng: random.Random) -> None:
    base = stone_colour(floor)
    for cx, cy, r in ((11, 15, 3.2), (19, 12, 2.2), (17, 19, 2.6), (8, 21, 1.7), (23, 18, 1.5), (13, 9, 1.4)):
        tint = shade(base, rng.uniform(0.85, 1.1))
        stone(cv, cx + rng.uniform(-0.5, 0.5), cy, r * 1.15, r * 0.85, tint, rng)


def rubble(cv: Canvas, floor: Color, rng: random.Random) -> None:
    brick = mix((104, 62, 58), floor, 0.35)
    base = stone_colour(floor)
    # Grit first, then chunks of brick and stone.
    for _ in range(26):
        x, y = rng.randint(5, 26), rng.randint(9, 25)
        cv.put(x, y, shade(base, rng.uniform(0.6, 0.95)))
    for cx, cy, rx, ry, c in ((12, 15, 4.5, 3.0, brick), (20, 18, 3.4, 2.4, base), (15, 21, 2.6, 2.0, brick),
                              (22, 12, 2.0, 1.6, brick), (8, 20, 1.8, 1.4, base)):
        stone(cv, cx, cy, rx, ry, shade(c, rng.uniform(0.9, 1.08)), rng)
    # A mortar line across the largest chunk.
    for x in range(9, 16):
        if cv.get(x, 15)[3] and cv.get(x, 15)[:3] != shade(brick, 0.42):
            cv.put(x, 15, mix(brick, (170, 160, 150), 0.35))


def puddle(cv: Canvas, floor: Color, rng: random.Random, scale: float = 1.0) -> None:
    water = mix(shade(floor, 0.55), (30, 44, 66), 0.55)
    rim = mix(floor, (150, 170, 190), 0.25)
    glint = (176, 196, 214)
    mid = (cv.w / 2, cv.h / 2)
    cells = set()
    for (cx, cy, rx, ry) in ((-1, 0, 10, 5.5), (5, 3, 6, 4), (-7, 2, 5, 3.4)):
        cx, cy, rx, ry = mid[0] + cx * scale, mid[1] + cy * scale, rx * scale, ry * scale
        for y in range(cv.h):
            for x in range(cv.w):
                if ((x + 0.5 - cx) / rx) ** 2 + ((y + 0.5 - cy) / ry) ** 2 <= 1:
                    cells.add((x, y))
    for x, y in cells:
        top = (x, y - 1) not in cells
        bottom = (x, y + 1) not in cells
        side = (x - 1, y) not in cells or (x + 1, y) not in cells
        if bottom or (side and y > mid[1] + 1):
            cv.put(x, y, rim, 200)
        elif top:
            cv.put(x, y, shade(water, 0.8), 230)
        else:
            cv.put(x, y, water, 215)
    # Glints: the lights of the room on the water, a short streak and a dot.
    gx, gy = round(mid[0] - 4 * scale), round(mid[1] - 2 * scale)
    for i in range(round(3 * scale)):
        cv.put(gx + i, gy, glint, 230)
    cv.put(gx + 1, gy + 1, glint, 200)
    cv.put(round(mid[0] + 4 * scale), round(mid[1] + 1 * scale), glint, 150)


def moss(cv: Canvas, floor: Color, rng: random.Random) -> None:
    deep, mid, tip = (44, 66, 36), (70, 98, 48), (118, 142, 70)
    for _ in range(170):
        a = rng.uniform(0, math.tau)
        r = abs(rng.gauss(0, 1)) * 5.0
        x, y = round(16 + math.cos(a) * r * 1.5), round(17 + math.sin(a) * r)
        d = math.hypot((x - 16) / 1.5, y - 17)
        c = deep if d < 2.5 else mid if d < 5 else tip
        if rng.random() < 0.18:
            c = tip
        cv.put(x, y, c, 235)
    for _ in range(6):  # a few tufts that catch the light
        x, y = rng.randint(9, 23), rng.randint(13, 20)
        cv.put(x, y - 1, (150, 170, 90))
        cv.put(x, y, tip)


def shards(cv: Canvas, floor: Color, rng: random.Random) -> None:
    clay, light, dark = (150, 80, 52), (190, 116, 74), (88, 44, 34)
    pieces = [[(7, 14), (13, 11), (15, 15), (10, 18)], [(17, 17), (23, 15), (25, 20), (19, 21)],
              [(12, 21), (15, 20), (16, 24), (12, 24)], [(20, 9), (23, 9), (22, 12)]]
    for poly in pieces:
        xs, ys = [p[0] for p in poly], [p[1] for p in poly]
        inside = []
        for y in range(min(ys), max(ys) + 1):
            for x in range(min(xs), max(xs) + 1):
                if point_in(poly, x + 0.5, y + 0.5):
                    inside.append((x, y))
        cells = set(inside)
        for x, y in inside:
            if (x, y + 1) not in cells:
                cv.put(x, y + 1, (20, 16, 24), 90)
        for x, y in inside:
            if (x, y + 1) not in cells or (x + 1, y) not in cells:
                c = dark
            elif (x, y - 1) not in cells:
                c = light
            else:
                c = clay
            cv.put(x, y, c)
    # The glaze stripe that shows they were one pot.
    for x, y in ((9, 15), (10, 15), (11, 15), (19, 18), (20, 18), (21, 18)):
        cv.put(x, y, (70, 96, 102))


def point_in(poly: list[tuple[int, int]], x: float, y: float) -> bool:
    inside = False
    j = len(poly) - 1
    for i in range(len(poly)):
        xi, yi = poly[i]
        xj, yj = poly[j]
        if (yi > y) != (yj > y) and x < (xj - xi) * (y - yi) / (yj - yi) + xi:
            inside = not inside
        j = i
    return inside


def bones(cv: Canvas, floor: Color, rng: random.Random) -> None:
    bone, light, dark = (156, 146, 126), (182, 174, 154), (98, 88, 76)

    def shaft(x0: float, y0: float, x1: float, y1: float) -> None:
        n = int(max(abs(x1 - x0), abs(y1 - y0)) * 2) + 1
        for i in range(n + 1):
            t = i / n
            x, y = round(x0 + (x1 - x0) * t), round(y0 + (y1 - y0) * t)
            cv.put(x, y + 1, (20, 16, 24), 90)
            cv.put(x, y, bone)
            cv.put(x, y - 1, light)
        for ex, ey in ((x0, y0), (x1, y1)):  # the knobbly ends
            ex, ey = round(ex), round(ey)
            for dx, dy in ((-1, -1), (1, -1), (-1, 1), (1, 1), (0, 0)):
                cv.put(ex + dx, ey + dy + 1, (20, 16, 24), 70)
            for dx, dy in ((-1, -1), (1, -1), (-1, 0), (1, 0)):
                cv.put(ex + dx, ey + dy, bone)
            cv.put(ex - 1, ey - 2, light)
            cv.put(ex + 1, ey + 1, dark)

    shaft(8, 19, 20, 13)
    shaft(17, 22, 24, 21)
    for x, y in ((11, 24), (12, 24), (13, 23)):  # a chip
        cv.put(x, y, dark)
        cv.put(x, y - 1, bone)


def leaves(cv: Canvas, floor: Color, rng: random.Random) -> None:
    colours = [((112, 74, 44), (140, 96, 56), (72, 46, 32)), ((100, 86, 50), (126, 112, 66), (64, 54, 34)),
               ((118, 62, 42), (146, 84, 54), (74, 38, 30))]
    for cx, cy, ang in ((11, 14, 0.5), (20, 18, -0.6), (13, 21, 2.2), (22, 11, 1.4)):
        base, light, dark = rng.choice(colours)
        ca, sa = math.cos(ang), math.sin(ang)
        for y in range(-4, 5):
            for x in range(-6, 7):
                u, v = x * ca + y * sa, -x * sa + y * ca
                if (u / 5.2) ** 2 + (v / 2.4) ** 2 <= 1:
                    c = dark if abs(v) < 0.5 else light if v < -1.2 else base
                    cv.put(cx + x, cy + y, c)
        for i in range(2):  # stalk
            cv.put(round(cx - ca * (6 + i)), round(cy + sa * (6 + i)), (70, 46, 30))


def root(cv: Canvas, floor: Color, rng: random.Random) -> None:
    """A thin root that breaks through the floor, in the colours of the roots on the walls."""
    dark, mid, light, tip = (34, 24, 30), (58, 37, 40), (88, 56, 52), (168, 78, 56)
    crack = shade(floor, 0.45)
    for x, y in ((14, 18), (15, 18), (16, 19), (13, 19), (17, 19)):
        cv.put(x, y, crack)

    def strand(x: float, y: float, ang: float, length: int, width: float) -> None:
        for i in range(length):
            ang += rng.uniform(-0.35, 0.35)
            x += math.cos(ang)
            y += math.sin(ang) * 0.7
            w = width * (1 - i / length)
            px, py = round(x), round(y)
            cv.put(px, py + 1, (20, 16, 24), 80)
            cv.put(px, py, mid if w > 0.6 else tip if i > length - 3 else light)
            if w > 1.0:
                cv.put(px, py - 1, light)
                cv.put(px + 1, py, dark)
            if i > 3 and rng.random() < 0.18 and width > 1:
                strand(x, y, ang + rng.choice((-1, 1)) * 0.9, length // 2, width * 0.5)

    strand(15, 18, -2.6, 11, 1.8)
    strand(15, 18, -0.3, 10, 1.6)
    strand(15, 18, 1.2, 6, 1.0)


def buttons(cv: Canvas, floor: Color, rng: random.Random) -> None:
    """Small pale toadstools that grow flat in the damp."""
    cap, light, dark, stem = (160, 150, 130), (186, 178, 160), (106, 94, 82), (140, 130, 112)
    for cx, cy, r in ((12, 16, 2.6), (17, 19, 2.0), (20, 14, 1.6), (9, 21, 1.4), (15, 23, 1.2)):
        cv.put(round(cx), round(cy + r + 1), (20, 16, 24), 100)
        cv.put(round(cx), round(cy + r), stem)
        for y in range(int(cy - r), int(cy + 1)):
            for x in range(int(cx - r - 1), int(cx + r + 2)):
                dx, dy = (x + 0.5 - cx) / (r + 0.5), (y + 0.5 - cy) / r
                if dx * dx + dy * dy <= 1:
                    c = light if dx < -0.2 and dy < -0.2 else dark if dy > 0.4 or dx > 0.6 else cap
                    cv.put(x, y, c)


def grain(cv: Canvas, floor: Color, rng: random.Random) -> None:
    """Spilled from a torn sack: grain and a few husks."""
    corn, light, husk = (196, 150, 72), (228, 190, 104), (140, 102, 52)
    for _ in range(46):
        a = rng.uniform(0, math.tau)
        r = abs(rng.gauss(0, 1)) * 4.2
        x, y = round(15 + math.cos(a) * r * 1.6), round(17 + math.sin(a) * r)
        cv.put(x, y + 1, (20, 16, 24), 60)
        cv.put(x, y, light if rng.random() < 0.3 else corn)
    for _ in range(5):
        x, y = rng.randint(7, 24), rng.randint(12, 23)
        cv.put(x, y, husk)
        cv.put(x + 1, y, husk)


def candle(cv: Canvas, floor: Color, rng: random.Random) -> None:
    """A burnt-down stub in a puddle of old wax. No flame: it does not light the room."""
    wax, light, dark = (166, 156, 134), (190, 182, 162), (112, 102, 88)
    for y in range(18, 23):
        for x in range(9, 24):
            if ((x + 0.5 - 16) / 7.2) ** 2 + ((y + 0.5 - 20.5) / 2.4) ** 2 <= 1:
                cv.put(x, y, light if y < 20 and x < 14 else wax if y < 22 else dark, 235)
    for x, y in ((8, 21), (23, 19), (24, 20)):  # drips
        cv.put(x, y, wax)
    for y in range(13, 20):
        for x in range(14, 19):
            cv.put(x, y, light if x == 14 else dark if x == 18 else wax)
    for x in range(14, 19):
        cv.put(x, 12, dark if x in (14, 18) else (146, 134, 114))
    cv.put(16, 11, (40, 30, 30))  # the wick
    cv.put(16, 10, (30, 22, 24))


def soil(cv: Canvas, floor: Color, rng: random.Random) -> None:
    """Earth pushed up by something below: a low heap with clods round it."""
    earth = mix((88, 60, 44), floor, 0.3)
    stone(cv, 16, 18, 8.5, 4.6, earth, rng, outline=shade(earth, 0.5))
    for _ in range(9):
        x, y = rng.randint(5, 27), rng.randint(12, 26)
        stone(cv, x, y, 1.2, 0.9, shade(earth, rng.uniform(0.8, 1.15)), rng)
    for _ in range(14):  # crumbs on top of the heap
        x, y = rng.randint(11, 21), rng.randint(15, 19)
        cv.put(x, y, shade(earth, rng.uniform(0.7, 1.3)))


DRAW = [pebbles, rubble, puddle, moss, shards, bones, leaves, root, buttons, grain, candle, soil]


def dither(x: int, y: int) -> float:
    """4 x 4 Bayer threshold, so the stains' edges fade in whole pixels."""
    m = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]
    return (m[y % 4][x % 4] + 0.5) / 16


def stain(cv: Canvas, colour: Color, alpha: int, rng: random.Random, speckle: Color | None = None) -> None:
    blobs = [(rng.uniform(44, 84), rng.uniform(36, 60), rng.uniform(20, 36), rng.uniform(14, 22)) for _ in range(5)]
    for y in range(STAIN[1]):
        for x in range(STAIN[0]):
            v = 0.0
            for cx, cy, rx, ry in blobs:
                d = ((x + 0.5 - cx) / rx) ** 2 + ((y + 0.5 - cy) / ry) ** 2
                v = max(v, 1 - d)
            if v <= 0:
                continue
            if v > dither(x, y) * 0.9:
                cv.put(x, y, colour, alpha if v > 0.45 else alpha * 2 // 3)
                if speckle and rng.random() < 0.06 * v:
                    cv.put(x, y, speckle, alpha + 40)


def stains(cv: Canvas, kind: int, floor: Color, rng: random.Random) -> None:
    if kind == 0:  # damp: darker and a little blue
        stain(cv, mix(shade(floor, 0.55), (24, 34, 52), 0.35), 160, rng)
    elif kind == 1:  # worn: lighter, where feet went for years
        stain(cv, mix(shade(floor, 1.4), (150, 144, 150), 0.2), 105, rng, speckle=shade(floor, 1.7))
    elif kind == 2:  # soot from an old fire
        stain(cv, (26, 22, 26), 150, rng, speckle=(60, 52, 50))
    else:  # moss creeping between the stones
        stain(cv, mix((54, 78, 40), floor, 0.35), 160, rng, speckle=(92, 120, 56))


STAIN_KINDS = 4

# Larger heaps, 2 x 2 tiles, that lean against the side and bottom walls. Flat enough to walk over.
HEAP = 64
HEAPS = ["rubble heap", "broken barrel", "empty sack", "big puddle", "root mat", "planks"]


def heap_rubble(cv: Canvas, floor: Color, rng: random.Random) -> None:
    brick = mix((104, 62, 58), floor, 0.35)
    base = stone_colour(floor)
    for _ in range(90):
        a, r = rng.uniform(0, math.tau), abs(rng.gauss(0, 1)) * 11
        cv.put(round(32 + math.cos(a) * r * 1.5), round(40 + math.sin(a) * r * 0.8), shade(base, rng.uniform(0.55, 0.9)))
    chunks = []
    for _ in range(16):
        a, r = rng.uniform(0, math.tau), abs(rng.gauss(0, 1)) * 8
        chunks.append((32 + math.cos(a) * r * 1.6, 40 + math.sin(a) * r * 0.7, rng.uniform(2.0, 4.8)))
    for cx, cy, s in sorted(chunks, key=lambda c: c[1]):  # back to front
        c = brick if rng.random() < 0.5 else base
        stone(cv, cx, cy - (6 - abs(cx - 32) / 4) * 0.6, s * 1.2, s * 0.8, shade(c, rng.uniform(0.85, 1.1)), rng)


def heap_barrel(cv: Canvas, floor: Color, rng: random.Random) -> None:
    """A barrel that burst long ago: loose curved staves, a hoop lying flat, the round lid."""
    wood, light, dark, iron = (112, 74, 46), (146, 102, 62), (66, 42, 30), (74, 72, 78)
    for a in range(0, 360, 4):  # the hoop, under the rest
        r = math.radians(a)
        cv.put(round(31 + math.cos(r) * 13), round(40 + math.sin(r) * 6), shade(iron, 1.4) if a > 180 else iron)
    for cx, cy, ang, length in ((20, 36, 0.25, 16), (38, 46, -0.2, 18), (27, 47, 0.1, 15), (44, 33, 0.5, 13),
                                (14, 44, -0.4, 12)):
        ca, sa = math.cos(ang), math.sin(ang)
        for t in range(length):
            bow = math.sin(t / (length - 1) * math.pi) * 1.6  # staves are curved
            x, y = cx + ca * (t - length / 2), cy + sa * (t - length / 2) - bow
            for w in (0, 1, 2):
                px, py = round(x), round(y) + w
                cv.put(px, py + 1, (20, 16, 24), 80)
                cv.put(px, py, light if w == 0 else dark if w == 2 else wood)
    for y in range(24, 33):  # the lid, leaning on the pile
        for x in range(22, 38):
            if ((x + 0.5 - 30) / 8) ** 2 + ((y + 0.5 - 28.5) / 4.5) ** 2 <= 1:
                cv.put(x, y + 1, (20, 16, 24), 80)
    for y in range(24, 33):
        for x in range(22, 38):
            if ((x + 0.5 - 30) / 8) ** 2 + ((y + 0.5 - 28.5) / 4.5) ** 2 <= 1:
                cv.put(x, y, dark if y >= 31 or x in (26, 30, 34) else light if y <= 25 else wood)


def heap_sack(cv: Canvas, floor: Color, rng: random.Random) -> None:
    """An empty sack, slumped, its grain gone to the rats."""
    cloth, light, dark, seam = (140, 122, 92), (166, 150, 118), (96, 82, 64), (70, 58, 46)
    grain(Canvas(cv.img, cv.ox + 2, cv.oy + 26, 32, 32), floor, rng)
    cells = set()
    for y in range(64):
        for x in range(64):
            dx, dy = (x + 0.5 - 32) / 15, (y + 0.5 - 40) / 7.5
            if dx * dx + dy * dy <= 1:
                cells.add((x, y))
            if ((x + 0.5 - 48) / 5) ** 2 + ((y + 0.5 - 37) / 3.5) ** 2 <= 1:  # the tied neck
                cells.add((x, y))
    for x, y in cells:
        if (x, y + 1) not in cells:
            cv.put(x, y + 1, (20, 16, 24), 100)
    # Two soft creases where it slumped, lit from the top left.
    creases = [(26, 37, 34, 44), (36, 35, 40, 42)]
    for x, y in cells:
        c = cloth
        if (x, y - 1) not in cells or (x - 1, y) not in cells:
            c = light
        elif (x, y + 1) not in cells or (x + 1, y) not in cells:
            c = dark
        elif y < 37 and x < 32:
            c = light
        cv.put(x, y, c)
    for x0, y0, x1, y1 in creases:
        for t in range(9):
            px, py = round(x0 + (x1 - x0) * t / 8), round(y0 + (y1 - y0) * t / 8)
            if (px, py) in cells and (px + 1, py) in cells:
                cv.put(px, py, dark)
                cv.put(px - 1, py, light)
    for y in range(35, 40):
        cv.put(44, y, seam)


def heap_puddle(cv: Canvas, floor: Color, rng: random.Random) -> None:
    puddle(cv, floor, rng, 2.0)


def heap_roots(cv: Canvas, floor: Color, rng: random.Random) -> None:
    for ox, oy in ((6, 16), (26, 20), (14, 28), (30, 30)):
        root(Canvas(cv.img, cv.ox + ox, cv.oy + oy, 32, 32), floor, rng)
    soil(Canvas(cv.img, cv.ox + 20, cv.oy + 20, 32, 32), floor, rng)


def heap_planks(cv: Canvas, floor: Color, rng: random.Random) -> None:
    """Old boards dropped in a pile, one leaning, a few nails."""
    wood, light, dark = (120, 86, 56), (150, 112, 72), (70, 50, 36)
    for x0, y0, length, slope in ((8, 44, 44, -0.08), (12, 39, 40, 0.06), (14, 47, 36, 0.02), (20, 34, 30, -0.12)):
        for t in range(length):
            x, y = x0 + t, round(y0 + slope * t)
            cv.put(x, y + 3, (20, 16, 24), 90)
            cv.put(x, y, light)
            cv.put(x, y + 1, wood)
            cv.put(x, y + 2, dark)
            if t % 13 == 5:
                cv.put(x, y + 1, dark)  # grain
        for nx in (x0 + 3, x0 + length - 4):
            cv.put(nx, round(y0 + slope * (nx - x0)) + 1, (60, 60, 66))


DRAW_HEAPS = [heap_rubble, heap_barrel, heap_sack, heap_puddle, heap_roots, heap_planks]


def cellar_heaps() -> Image.Image:
    heaps = Image.new("RGBA", (HEAP * len(DRAW_HEAPS), HEAP * len(FLOORS)), (0, 0, 0, 0))
    for row, floor in enumerate(FLOORS):
        for col, draw in enumerate(DRAW_HEAPS):
            draw(Canvas(heaps, col * HEAP, row * HEAP, HEAP, HEAP), floor, random.Random(row * 31 + col * 5))
    return heaps


def cellar_clutter() -> Image.Image:
    sheet = Image.new("RGBA", (FRAME * len(DRAW), FRAME * len(FLOORS)), (0, 0, 0, 0))
    for row, floor in enumerate(FLOORS):
        for col, draw in enumerate(DRAW):
            draw(Canvas(sheet, col * FRAME, row * FRAME, FRAME, FRAME), floor, random.Random(row * 101 + col * 7))
    return sheet


def cellar_stains() -> Image.Image:
    big = Image.new("RGBA", (STAIN[0] * STAIN_KINDS, STAIN[1] * len(FLOORS)), (0, 0, 0, 0))
    for row, floor in enumerate(FLOORS):
        for kind in range(STAIN_KINDS):
            stains(Canvas(big, kind * STAIN[0], row * STAIN[1], *STAIN), kind, floor, random.Random(row * 13 + kind))
    return big


if __name__ == "__main__":
    generate_missing([cellar_clutter, cellar_heaps, cellar_stains])
