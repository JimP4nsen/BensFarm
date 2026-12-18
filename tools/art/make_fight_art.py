"""Draw fallback combat sprites with Pillow.

    python tools/art/make_fight_art.py [--output-dir DIR] [name ...]
"""
import math
import random

from PIL import Image, ImageDraw

from make_art import canvas, generate_missing

OUTLINE = "#2a1b1c"
TAU = math.tau

# Frames of every enemy sheet, all looking to the right: standing, walking, winding up,
# attacking, hurt.
IDLE, WALK, WINDUP, ATTACK, HURT = range(5)


def sheet(width, height, draw):
    image, _ = canvas(width * 5, height)
    for pose in range(5):
        frame, d = canvas(width, height)
        draw(d, pose, width // 2, height - 2)
        image.paste(frame, (pose * width, 0))
    return image


def eyes(d, x, y, gap, pose, colour="#ffd75a"):
    for side in (0, gap):
        if pose == HURT:
            d.line((x + side - 2, y - 2, x + side + 1, y + 1), OUTLINE, 1)
            d.line((x + side + 1, y - 2, x + side - 2, y + 1), OUTLINE, 1)
        else:
            d.rectangle((x + side - 2, y - 2, x + side + 1, y + 2), OUTLINE)
            d.rectangle((x + side, y - 1, x + side + 1, y + 1), "#ff6a3a" if pose in (WINDUP, ATTACK) else colour)
    if pose != HURT:  # cross brows
        d.line((x - 4, y - 5, x + 1, y - 3), OUTLINE, 2)
        d.line((x + gap + 3, y - 5, x + gap - 2, y - 3), OUTLINE, 2)


def legs(d, cx, ground, spread, pose, colour):
    step = 3 if pose in (WALK, ATTACK) else 0
    for side, lift in ((-1, 0), (1, step)):
        x = cx + side * spread
        d.line((x, ground - 8, x + side * 2, ground - lift), OUTLINE, 5)
        d.line((x, ground - 8, x + side * 2, ground - 1 - lift), colour, 3)


def turnip():
    def draw(d, pose, cx, ground):
        squash = {WINDUP: 6, ATTACK: -4}.get(pose, 0)
        w, h = 13 + squash // 2, 26 - squash
        top = ground - 6 - h
        legs(d, cx, ground, 7, pose, "#e9dcc0")
        for angle, length in ((-0.7, 13), (-0.2, 16), (0.3, 15), (0.8, 12)):
            lean = angle - (0.6 if pose == ATTACK else 0)
            x, y = cx + math.sin(lean) * length, top + 2 - math.cos(lean) * length
            d.line((cx, top + 4, x, y), OUTLINE, 6)
            d.line((cx, top + 4, x, y), "#4d8a3a", 4)
            d.ellipse((x - 4, y - 3, x + 4, y + 4), "#6fae48", outline=OUTLINE)
        d.ellipse((cx - w, top, cx + w, top + h), "#efe4cc", outline=OUTLINE, width=2)
        d.chord((cx - w + 2, top + 2, cx + w - 2, top + h - 2), 180, 360, "#a5569a")
        d.arc((cx - w + 3, top + h // 2 - 5, cx + w - 3, top + h // 2 + 5), 0, 180, "#c98abb", 2)
        d.ellipse((cx - w + 5, top + 4, cx - w + 11, top + 9), "#cf86c4")
        eyes(d, cx + 1, top + h // 2 + 3, 8, pose)
        if pose == ATTACK:
            d.rectangle((cx + 2, top + h - 8, cx + 9, top + h - 5), OUTLINE)
    return sheet(48, 56, draw)


def cask():
    def draw(d, pose, cx, ground):
        if pose == ATTACK:  # rolling: seen from the end
            r = 23
            cy = ground - r
            d.ellipse((cx - r, cy - r, cx + r, cy + r), "#8a5a34", outline=OUTLINE, width=3)
            d.ellipse((cx - r + 4, cy - r + 4, cx + r - 4, cy + r - 4), outline="#6f747c", width=4)
            for i in range(4):
                a = i * TAU / 8 + 0.3
                d.line((cx - math.cos(a) * 15, cy - math.sin(a) * 15, cx + math.cos(a) * 15, cy + math.sin(a) * 15),
                       "#5c3a24", 2)
            eyes(d, cx - 4, cy, 10, pose)
            return
        lean = {WINDUP: -4, HURT: 3}.get(pose, 0)
        legs(d, cx, ground, 11, pose, "#8d5f38")
        top, bottom = ground - 50, ground - 6
        body = [(cx - 17 + lean, top), (cx + 17 + lean, top), (cx + 23, (top + bottom) // 2), (cx + 18, bottom),
                (cx - 18, bottom), (cx - 23, (top + bottom) // 2)]
        d.polygon(body, "#a06a3c", outline=OUTLINE, width=2)
        for x in (-11, 0, 11):
            d.line((cx + x + lean, top + 2, cx + x * 5 // 4, bottom - 2), "#754a2b", 2)
        for x in (-16, -5):
            d.line((cx + x + lean, top + 4, cx + x * 5 // 4, bottom - 4), "#c08a52", 2)
        for y, half in ((top + 9, 20), (bottom - 10, 21)):
            d.rectangle((cx - half, y, cx + half, y + 4), "#767c86", outline=OUTLINE)
            d.line((cx - half + 2, y + 1, cx - 2, y + 1), "#aab2bd")
        d.ellipse((cx - 17 + lean, top - 5, cx + 17 + lean, top + 5), "#7b4e2d", outline=OUTLINE, width=2)
        eyes(d, cx, (top + bottom) // 2 + 1, 11, pose)
    return sheet(64, 64, draw)


def onion():
    def draw(d, pose, cx, ground):
        puff = {WINDUP: 4, ATTACK: -2}.get(pose, 0)
        legs(d, cx, ground, 6, pose, "#d9a86a")
        w, h = 13 + puff, 27 + puff // 2
        top = ground - 6 - h
        for x in (-4, 0, 4):
            d.line((cx, top + 6, cx + x, top - 12), OUTLINE, 5)
            d.line((cx, top + 6, cx + x, top - 11), "#b9c070", 3)
        d.polygon([(cx - 8, top + 5), (cx, top - 5), (cx + 8, top + 5)], "#d98a4a", outline=OUTLINE)
        d.ellipse((cx - w, top, cx + w, top + h), "#d98a4a", outline=OUTLINE, width=2)
        for x in (w - 4, w // 2):
            d.arc((cx - x, top + 1, cx + x, top + h - 1), 100, 260, "#b0622f", 1)
            d.arc((cx - x, top + 1, cx + x, top + h - 1), 280, 440, "#b0622f", 1)
        d.arc((cx - w + 4, top + 4, cx + w - 4, top + h - 4), 180, 250, "#f3bd84", 2)
        eyes(d, cx + 2, top + h // 2, 8, pose)
        mouth = 4 if pose in (WINDUP, ATTACK) else 2
        d.ellipse((cx + 5 - mouth, top + h - 8 - mouth // 2, cx + 5 + mouth, top + h - 6 + mouth), OUTLINE)
    return sheet(48, 60, draw)


def seed():
    image, d = canvas(16, 16)
    d.ellipse((1, 1, 14, 14), "#fff0b0", outline="#c8562e", width=2)
    d.ellipse((4, 3, 8, 7), "white")
    return image


def scythe():
    """Lies to the right; Ben holds it at the left end (8, 24)."""
    image, d = canvas(80, 48)
    d.line((4, 24, 62, 24), OUTLINE, 6)
    d.line((4, 24, 62, 24), "#8f5c36", 4)
    d.line((4, 23, 62, 23), "#b98350", 1)
    d.line((26, 24, 26, 16), OUTLINE, 5)
    d.line((26, 23, 26, 17), "#8f5c36", 3)
    blade = [(57, 22), (70, 24), (74, 32), (70, 42), (58, 47), (64, 38), (65, 31), (57, 28)]
    d.polygon(blade, "#c9d2da", outline=OUTLINE, width=2)
    d.line([(67, 26), (70, 32), (67, 40), (62, 44)], "#ffffff", 2)
    d.rectangle((55, 20, 62, 29), "#6f747c", outline=OUTLINE)
    return image


def hammer():
    """Marta's spare sledge. Lies to the right like the scythe; Ben holds it at the left end (8, 24)."""
    image, d = canvas(80, 48)
    d.line((4, 24, 58, 24), OUTLINE, 6)
    d.line((4, 24, 58, 24), "#7a4a2a", 4)
    d.line((4, 23, 58, 23), "#a8703f", 1)
    for x in (8, 12, 16):  # leather grip
        d.line((x, 21, x + 2, 27), "#4a2c1c", 2)
    d.rectangle((52, 9, 72, 39), "#6f747c", outline=OUTLINE, width=2)
    d.rectangle((54, 11, 70, 15), "#9aa3ad")
    d.rectangle((54, 33, 70, 37), "#4f545b")
    d.line((55, 16, 55, 31), "#c9d2da", 2)  # a worn, bright edge
    d.rectangle((48, 20, 52, 28), "#4f545b", outline=OUTLINE)  # the wedge through the head
    return image


def sword():
    """Forged by Marta: a plain blade, a crossguard of brass, the grip wound with leather. Lies to the right;
    Ben holds it at (8, 24)."""
    image, d = canvas(80, 48)
    d.line((3, 24, 16, 24), OUTLINE, 6)  # grip
    d.line((3, 24, 16, 24), "#4a2c1c", 4)
    for x in (5, 9, 13):
        d.line((x, 22, x + 2, 26), "#6b4128", 1)
    d.ellipse((0, 21, 5, 27), "#c8a040", outline=OUTLINE)  # pommel
    d.rectangle((16, 15, 20, 33), "#c8a040", outline=OUTLINE)  # crossguard
    d.line((17, 16, 17, 31), "#f0d070", 1)
    blade = [(20, 20), (66, 20), (76, 24), (66, 28), (20, 28)]
    d.polygon(blade, "#c9d2da", outline=OUTLINE, width=2)
    d.line((22, 24, 68, 24), "#8a939c", 1)  # the fuller
    d.line((22, 21, 66, 21), "#ffffff", 1)  # light from the top left
    return image


def spear():
    """Forged by Marta: an ash shaft as long as Ben is tall, a leaf-shaped head on an iron socket. Lies to the
    right; Ben holds it at (8, 24), so most of it reaches out in front of him."""
    image, d = canvas(80, 48)
    d.line((0, 24, 62, 24), OUTLINE, 5)
    d.line((0, 24, 62, 24), "#b98350", 3)
    d.line((0, 23, 62, 23), "#dcae78", 1)
    for x in (6, 10):  # a grip of cord
        d.line((x, 22, x + 1, 26), "#7c2020", 2)
    d.rectangle((58, 21, 64, 27), "#6f747c", outline=OUTLINE)  # socket
    head = [(63, 24), (68, 18), (79, 24), (68, 30)]
    d.polygon(head, "#c9d2da", outline=OUTLINE, width=2)
    d.line((66, 24, 77, 24), "#8a939c", 1)
    d.line((68, 20, 76, 23), "#ffffff", 1)
    return image


def post():
    image, d = canvas(32, 60)
    d.ellipse((3, 48, 29, 59), "#1c2c30")
    d.rectangle((9, 6, 22, 54), "#8a5834", outline=OUTLINE, width=2)
    d.line((12, 9, 12, 52), "#bf8850", 2)
    d.line((18, 12, 18, 50), "#6b4128", 1)
    d.ellipse((9, 2, 22, 11), "#c99660", outline=OUTLINE, width=2)
    for y in (20, 24, 28):  # the red rope: something to hook on to
        d.line((8, y + 1, 23, y - 1), "#7c2020", 4)
        d.line((9, y, 22, y - 2), "#d23c34", 2)
    return image


def cellar():
    """Columns: floor, wall seen from above, wall front, gate. Rows: four variants, 32 x 32."""
    size = 32
    image, _ = canvas(size * 4, size * 4)
    for variant in range(4):
        rng = random.Random(90 + variant)
        floor, d = canvas(size, size)
        d.rectangle((0, 0, 31, 31), "#20383f")
        split = (15, 11, 19, 15)[variant]
        slabs = [(0, 0, split, 14), (split + 2, 0, 31, 17), (0, 16, split - 4, 31), (split - 2, 19, 31, 31)]
        for box in slabs:
            shade = rng.choice(("#2f535a", "#335960", "#2c4d55", "#375e64"))
            d.rectangle(box, shade)
            d.line((box[0], box[1], box[2], box[1]), "#44717a")
            d.line((box[0], box[3], box[2], box[3]), "#274750")
            for _ in range(5):
                x, y = rng.randrange(box[0], box[2] + 1), rng.randrange(box[1] + 1, box[3])
                d.line((x, y, min(x + rng.randrange(1, 4), box[2]), y), rng.choice(("#3d666d", "#28474f")))
        image.paste(floor, (0, variant * size))

        top, d = canvas(size, size)
        d.rectangle((0, 0, 31, 31), "#17191f")
        for _ in range(3):
            x, y = rng.randrange(0, 20), rng.randrange(2, 28)
            d.line([(x, y), (x + 6, y - 2), (x + 13, y + 1)], "#3b2a26", 3)
            d.line([(x, y - 1), (x + 6, y - 3), (x + 13, y)], "#5a3d30", 1)
        image.paste(top, (size, variant * size))

        front, d = canvas(size, size)
        d.rectangle((0, 0, 31, 31), "#171c22")
        for row in range(3):
            shift = -8 if (row + variant) % 2 else 0
            for x in range(shift, 32, 16):
                d.rectangle((x, row * 10, x + 14, row * 10 + 8), rng.choice(("#4c4a4f", "#555257", "#454349")))
                d.line((x, row * 10, x + 14, row * 10), "#706a6b")
        d.rectangle((0, 29, 31, 31), "#10151a")
        if variant == 2:
            d.line([(6, 0), (9, 9), (5, 18), (8, 28)], "#5a3d30", 3)
        image.paste(front, (size * 2, variant * size))

        gate = floor.copy()
        d = ImageDraw.Draw(gate)
        d.ellipse((1, 7, 30, 27), "#3b2a26", outline="#17191f")
        d.ellipse((5, 10, 26, 24), "#0c0d11")
        for a in range(0, 360, 45):
            x, y = 16 + math.cos(math.radians(a)) * 14, 17 + math.sin(math.radians(a)) * 9
            d.ellipse((x - 2, y - 2, x + 2, y + 1), rng.choice(("#6b4a38", "#543a2e")))
        image.paste(gate, (size * 3, variant * size))
    return image


PICTURES = [turnip, cask, onion, seed, scythe, hammer, sword, spear, post, cellar]

if __name__ == "__main__":
    generate_missing(PICTURES)
