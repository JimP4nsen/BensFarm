"""Draw fallback later-wave enemies and training-room props with Pillow.

    python tools/art/make_training_art.py [--output-dir DIR] [name ...]
"""
import math
from random import Random

from PIL import Image

from make_art import generate_missing
from make_farm_art import CLOTH, GOLD, HERB, INK, IRON, OAK, RUST, STONE, canvas, facet, grain, leaf, timber

# Frames of an enemy sheet, all looking to the right.
IDLE, WALK, WINDUP, ATTACK, HURT = range(5)
PUFF = ("#5a4650", "#8d7474", "#bfa592", "#dfcdb0", "#f6ecd2")
SPUD = ("#4e3029", "#7d5034", "#a87443", "#c9985a", "#e8c283")
SPORE = ("#6c7a3a", "#9aa946", "#d4cc64")
CHALK = "#a79fb4"


def ball(image, cx, cy, rx, ry, palette):
    """An egg lit from the top left, in steps of the palette, with an outline."""
    for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
        for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
            if not (0 <= x < image.width and 0 <= y < image.height):
                continue
            u, v = (x - cx) / rx, (y - cy) / ry
            edge = math.hypot(u, v)
            if edge > 1:
                continue
            if edge > 1 - 1.4 / min(rx, ry):
                image.putpixel((x, y), tuple(bytes.fromhex(INK[1:])) + (255,))
                continue
            light = 0.62 - 0.42 * u - 0.5 * v - 0.28 * edge + (0.05 if (x + y) % 2 else -0.05)
            shade = palette[max(0, min(4, int(light * 5)))]
            image.putpixel((x, y), tuple(bytes.fromhex(shade[1:])) + (255,))


def feet(d, cx, ground, spread, pose, colour):
    for side in (-1, 1):
        lift = 4 if pose in (WALK, ATTACK) and side == 1 else 0
        x = cx + side * spread + (3 if lift else 0)
        d.ellipse((x - 5, ground - 6 - lift, x + 5, ground - lift), colour, outline=INK)


def face(d, x, y, gap, pose):
    """Two angry eyes; x is the left one."""
    for eye in (x, x + gap):
        if pose == HURT:
            d.line((eye - 2, y - 2, eye + 1, y + 1), INK, 2)
            d.line((eye + 1, y - 2, eye - 2, y + 1), INK, 2)
        else:
            d.rectangle((eye - 1, y - 2, eye + 1, y + 2), INK)
            d.point((eye + 1, y - 1), "#ffffff")
    if pose != HURT:
        d.line((x - 3, y - 5, x + 2, y - 3), INK, 2)
        d.line((x + gap + 3, y - 5, x + gap - 2, y - 3), INK, 2)


def enemy(width, height, draw):
    sheet, _ = canvas(width * 5, height)
    for pose in range(5):
        frame, d = canvas(width, height)
        draw(frame, d, pose, width // 2, height - 2)
        sheet.paste(frame, (pose * width, 0))
    return sheet


def puffball():
    def draw(im, d, pose, cx, ground):
        rx, ry = {WINDUP: (23, 20), ATTACK: (19, 13), HURT: (19, 11)}.get(pose, (18, 16))
        feet(d, cx, ground, 8, pose, PUFF[2])
        cy = ground - 4 - ry
        ball(im, cx, cy, rx, ry, PUFF)
        rng = Random(3)
        for _ in range(11):  # warts
            a, r = rng.uniform(math.pi, math.tau), rng.uniform(0.35, 0.8)
            x, y = round(cx + math.cos(a) * rx * r), round(cy + math.sin(a) * ry * r)
            d.rectangle((x, y, x + 2, y + 1), PUFF[1])
            d.point((x, y), PUFF[4])
        top = cy - ry
        if pose == ATTACK:  # torn open, with a cloud above
            facet(d, [(cx - 11, top + 4), (cx - 14, top - 5), (cx - 5, top), (cx, top - 6), (cx + 5, top),
                      (cx + 14, top - 5), (cx + 11, top + 4), (cx, top + 7)], PUFF[3])
            d.ellipse((cx - 8, top, cx + 8, top + 6), "#40313b")
            for _ in range(60):
                a, r = rng.uniform(-math.pi * 0.95, -0.15), rng.uniform(3, 22)
                x, y = cx + math.cos(a) * r, top + math.sin(a) * r * 0.75
                d.rectangle((x, y, x + rng.randrange(3), y + 1), rng.choice(SPORE))
        else:
            d.ellipse((cx - 4, top - 1, cx + 4, top + 3), PUFF[0], outline=INK)
            if pose == WINDUP:  # it already leaks
                for x, y in ((-5, -5), (0, -8), (4, -4), (7, -8), (-2, -3)):
                    d.rectangle((cx + x, top + y, cx + x + 1, top + y + 1), SPORE[2])
                for side in (-1, 1):
                    d.line([(cx + side * 13, cy - 10), (cx + side * 16, cy - 2), (cx + side * 14, cy + 5)], SPORE[1])
        face(d, cx + 4, cy + 3, 8, pose)
        if pose in (WINDUP, IDLE, WALK):
            d.line((cx + 6, cy + 9, cx + 10, cy + 8), INK, 2)
    return enemy(60, 60, draw)


def lid(d, x, y, half, high, tilt=0):
    """A pot lid held as a shield, seen a little from the side."""
    d.ellipse((x - half, y - high, x + half, y + high), IRON[2], outline=INK, width=2)
    d.arc((x - half + 2, y - high + 2, x + half - 2, y + high - 2), 120, 280, IRON[4], 2)
    d.arc((x - half + 2, y - high + 2, x + half - 2, y + high - 2), 300, 80, IRON[1], 2)
    d.rectangle((x + half - 3, y - 3 + tilt, x + half + 3, y + 3 + tilt), OAK[2], outline=INK)
    d.line((x - 2, y + high // 2, x + 1, y + high // 2 + 4), IRON[1])


def spud():
    def draw(im, d, pose, cx, ground):
        cx -= 6
        lean = {WINDUP: -4, ATTACK: 5}.get(pose, 0)
        feet(d, cx, ground, 8, pose, SPUD[2])
        cy = ground - 23 + (3 if pose in (WINDUP, HURT) else 0)
        ball(im, cx + lean, cy, 16, 19, SPUD)
        for x, y in ((-9, -8), (-4, 10), (-11, 3), (2, -13), (-6, -2)):  # its eyes, the potato kind
            d.line((cx + lean + x, cy + y, cx + lean + x + 3, cy + y), SPUD[0])
            d.point((cx + lean + x + 1, cy + y + 1), SPUD[4])
        for dx, dy in ((-5, -8), (1, -10), (6, -7)):  # sprouts
            leaf(d, (cx + lean, cy - 17), (cx + lean + dx, cy - 17 + dy), 2)
        face(d, cx + lean + 3, cy - 5, 8, pose)
        if pose == HURT:  # the lid hangs down: now it can be hit
            d.line((cx + 12, cy + 2, cx + 18, cy + 12), INK, 5)
            d.line((cx + 12, cy + 2, cx + 18, cy + 12), SPUD[2], 3)
            d.ellipse((cx + 6, ground - 10, cx + 32, ground - 1), IRON[2], outline=INK, width=2)
            d.arc((cx + 8, ground - 8, cx + 30, ground - 3), 160, 300, IRON[4], 2)
            return
        reach = {WINDUP: 10, ATTACK: 22}.get(pose, 16)
        d.line((cx + lean + 8, cy + 5, cx + reach, cy + 5), INK, 6)
        d.line((cx + lean + 8, cy + 5, cx + reach, cy + 5), SPUD[2], 4)
        lid(d, cx + reach, cy + 5, 6 if pose != WINDUP else 8, 15)
        if pose == ATTACK:
            for y in (-8, 2, 12):
                d.line((cx - 22, cy + y, cx - 15, cy + y), CLOTH[4])
    return enemy(68, 60, draw)


def banner():
    """Hangs on the wall: a scythe on red cloth."""
    im, d = canvas(48, 76)
    d.rectangle((3, 4, 44, 8), OAK[2], outline=INK)
    d.line((4, 5, 43, 5), OAK[3])
    for x in (2, 43):
        d.ellipse((x - 2, 3, x + 4, 9), GOLD[3], outline=INK)
    facet(d, [(8, 8), (40, 8), (40, 64), (32, 56), (24, 68), (16, 56), (8, 64)], RUST[1])
    d.polygon([(10, 9), (18, 9), (17, 53), (10, 60)], RUST[2])
    for x in (21, 29, 35):  # folds
        d.line([(x, 10), (x - 1, 34), (x, 54)], RUST[0])
    for edge in ((10, 9, 10, 59), (38, 9, 38, 59)):
        d.line(edge, GOLD[2])
    d.line((17, 46, 30, 22), INK, 4)
    d.line((17, 46, 30, 22), GOLD[3], 2)
    d.line([(31, 21), (24, 18), (16, 21), (12, 28)], INK, 5)
    d.line([(31, 21), (24, 19), (17, 22), (13, 27)], GOLD[4], 2)
    grain(im, (10, 10, 38, 54), (RUST[0], RUST[2]), 50, 4)
    return im


def tool_rack():
    """Hay fork, spade and rake lean on a rail: 3 tiles wide."""
    im, d = canvas(96, 84)
    for x in (8, 80):
        timber(d, x, 24, 8, 58)
    timber(d, 4, 34, 88, 8)
    timber(d, 4, 66, 88, 8)
    for x, top in ((26, 22), (48, 24), (68, 20)):
        d.line((x, top, x, 78), INK, 5)
        d.line((x, top, x, 78), OAK[3], 3)
        d.line((x - 1, top, x - 1, 78), OAK[4])
    for x in (18, 26, 34):  # fork
        d.line((x, 4, x, 18), INK, 4)
        d.line((x, 5, x, 18), IRON[3], 2)
    d.line((17, 20, 35, 20), INK, 5)
    d.line((18, 20, 34, 20), IRON[2], 2)
    facet(d, [(41, 8), (55, 8), (56, 22), (48, 30), (40, 22)], IRON[2])  # spade
    d.polygon([(43, 10), (47, 10), (47, 26), (42, 21)], IRON[3])
    d.line((43, 10, 53, 10), IRON[4])
    d.rectangle((57, 15, 79, 19), OAK[2], outline=INK)  # rake
    for x in range(59, 79, 4):
        d.line((x, 9, x, 15), INK, 3)
        d.line((x, 9, x, 15), IRON[3])
    for x in (26, 48, 68):  # held by rope
        d.line((x - 4, 38, x + 4, 36), RUST[3], 2)
    return im


def crates():
    im, d = canvas(68, 72)
    for x, y, w, h in ((4, 36, 34, 33), (10, 8, 28, 28)):
        d.rectangle((x, y, x + w, y + h), OAK[1], outline=INK, width=2)
        for row in range(y + 2, y + h - 3, 7):
            d.rectangle((x + 2, row, x + w - 2, row + 5), OAK[2])
            d.line((x + 2, row, x + w - 2, row), OAK[3])
        d.line((x + 4, y + h - 4, x + w - 4, y + 4), INK, 6)
        d.line((x + 4, y + h - 4, x + w - 4, y + 4), OAK[3], 4)
        for a, b in ((x + 4, y + 4), (x + w - 4, y + h - 4)):
            d.rectangle((a - 1, b - 1, a, b), IRON[3])
    grain(im, (6, 10, 38, 68), (OAK[0], OAK[3]), 40, 9)
    facet(d, [(38, 69), (35, 58), (40, 46), (46, 42), (56, 42), (62, 48), (66, 60), (63, 69)], CLOTH[2])
    d.polygon([(39, 64), (39, 57), (44, 47), (51, 45), (48, 62)], CLOTH[3])
    facet(d, [(45, 43), (42, 35), (50, 38), (58, 34), (57, 43)], CLOTH[3])
    d.line((45, 43, 57, 43), RUST[2], 2)
    for x, y in ((53, 54), (57, 60), (50, 63)):
        d.line((x, y, x + 4, y + 1), CLOTH[1])
    return im


def garlic():
    """Two braids on a nail, high on the wall."""
    im, d = canvas(32, 68)
    d.rectangle((14, 2, 18, 6), IRON[3], outline=INK)
    for x, last in ((10, 5), (22, 4)):
        d.line((16, 6, x, 14), CLOTH[3], 2)
        d.line((x, 14, x, 14 + last * 9), CLOTH[1], 3)
        for i in range(last):
            ball(im, x + (2 if i % 2 else -2), 16 + i * 9, 6, 5, PUFF)
            d.line((x, 12 + i * 9, x, 14 + i * 9), RUST[1])
    return im


def dummy():
    """A straw man to practise on."""
    im, d = canvas(56, 80)
    timber(d, 25, 30, 6, 48)
    timber(d, 4, 33, 48, 6)
    straw = (GOLD[2], GOLD[3], GOLD[4])
    rng = Random(5)
    for x in (4, 51):
        for _ in range(9):
            d.line((x, 36, x + rng.randrange(-4, 5), 36 + rng.randrange(-7, 9)), rng.choice(straw))
    facet(d, [(16, 30), (40, 30), (43, 46), (38, 62), (18, 62), (13, 46)], CLOTH[2])
    d.polygon([(18, 32), (26, 32), (24, 60), (19, 59), (15, 46)], CLOTH[3])
    for _ in range(26):
        x = rng.randrange(17, 40)
        d.line((x, 61, x + rng.randrange(-3, 4), 66 + rng.randrange(5)), rng.choice(straw))
    d.line((14, 49, 42, 49), INK, 4)
    d.line((15, 49, 41, 49), RUST[2], 2)
    ball(im, 28, 18, 12, 13, CLOTH)
    d.line((19, 29, 37, 29), RUST[2], 3)
    for x in (24, 32):
        d.line((x - 2, 15, x + 2, 19), INK, 2)
        d.line((x + 2, 15, x - 2, 19), INK, 2)
    d.line([(22, 24), (25, 23), (28, 25), (31, 23), (34, 24)], INK)
    for a, b in (((21, 36), (30, 44)), ((34, 38), (26, 45))):  # cuts, with straw in them
        d.line((*a, *b), INK, 3)
        d.line((*a, *b), GOLD[3])
    for dx in (-6, -2, 3, 7):
        d.line((28, 7, 28 + dx, 1), straw[abs(dx) % 3], 2)
    return im


def straw():
    im, d = canvas(60, 40)
    rng = Random(8)
    for i in range(110):
        a, r = rng.uniform(0, math.tau), rng.uniform(0, 1) ** 0.7
        x, y = 30 + math.cos(a) * r * 22, 20 + math.sin(a) * r * 13
        b, length = rng.uniform(0, math.pi), rng.uniform(3, 8)
        d.line((x, y, x + math.cos(b) * length, y + math.sin(b) * length * 0.6),
               (GOLD[0], GOLD[1], GOLD[1], GOLD[2], GOLD[3])[i * 5 // 110])
    return im


def drain():
    im, d = canvas(40, 36)
    d.rounded_rectangle((2, 3, 37, 33), 4, STONE[0], outline=INK)
    d.rounded_rectangle((5, 6, 34, 30), 3, "#15121b")
    for x in range(8, 34, 6):
        d.line((x, 6, x, 30), IRON[1], 3)
        d.line((x - 1, 6, x - 1, 30), IRON[2])
    d.line((5, 18, 34, 18), IRON[1], 2)
    d.line((3, 4, 36, 4), STONE[2])
    for x, y in ((4, 28), (33, 8), (30, 32)):
        d.rectangle((x, y, x + 3, y + 1), HERB[1])
    return im


def cracks():
    im, d = canvas(64, 48)
    dark, light = "#211a2c", "#5c5069"
    for path in ([(6, 12), (17, 17), (25, 15), (34, 24), (46, 26), (58, 37)], [(25, 15), (28, 6), (36, 3)],
                 [(34, 24), (29, 33), (32, 43)], [(46, 26), (54, 20)], [(17, 17), (12, 26)]):
        d.line([(x, y + 1) for x, y in path], light)
        d.line(path, dark, 2)
    for x, y in ((31, 19), (40, 30), (22, 20), (50, 33)):
        facet(d, [(x, y), (x + 4, y - 1), (x + 5, y + 2), (x + 1, y + 3)], STONE[1], dark)
    return im


def chalk_ring():
    """The fighting circle, worn off in places. 12 x 8 tiles."""
    im, d = canvas(384, 256)
    rng = Random(11)
    soft = tuple(bytes.fromhex(CHALK[1:]))
    for rx, ry, keep in ((186, 122, 0.72), (174, 112, 0.4)):
        gap = 1.0
        for i in range(2600):
            if i % 45 == 0:
                gap = rng.uniform(0.25, 1.1)
            if rng.random() > keep * gap:
                continue
            a = i * math.tau / 2600
            x, y = 192 + math.cos(a) * rx + rng.randrange(-1, 2), 128 + math.sin(a) * ry + rng.randrange(-1, 2)
            d.rectangle((x, y, x + 1, y + 1), soft + (rng.randrange(50, 120),))
    return im


PICTURES = [puffball, spud, banner, tool_rack, crates, garlic, dummy, straw, drain, cracks, chalk_ring]

if __name__ == "__main__":
    generate_missing(PICTURES)
