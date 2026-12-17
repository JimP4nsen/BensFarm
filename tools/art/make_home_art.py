"""Draw fallback art for the inside of Ben's house and the watering can.

Usage: python tools/art/make_home_art.py [--output-dir DIR] [sprite ...]
"""

from random import Random

from PIL import Image, ImageDraw

from make_art import generate_missing
from make_farm_art import CLOTH, GOLD, HERB, INK, IRON, OAK, RUST, STONE, canvas, facet, grain, timber

PLASTER = ("#8c6f5a", "#b59a7c", "#dcc6a0", "#eedcb8", "#fff0d0")
QUILT = ("#482434", "#833342", "#b64a43", "#e3a35b", "#28676e")


def house():
    """Columns: floor, wall from above, wall front, door mat. Rows: four variants, 32 x 32."""
    sheet, _ = canvas(128, 128)
    for variant in range(4):
        rng = Random(40 + variant)
        floor, d = canvas(32, 32)
        for row in range(4):
            y = row * 8
            base = rng.choice(("#a2663f", "#9a5f3a", "#a86c44"))
            d.rectangle((0, y, 31, y + 7), fill=base)
            d.line([(0, y), (31, y)], fill="#bb7e50")
            d.line([(0, y + 7), (31, y + 7)], fill="#74432b")
            if (row + variant) % 2:
                x = rng.randrange(4, 28)
                d.line([(x, y), (x, y + 7)], fill="#74432b")
                d.point([(x - 2, y + 3), (x + 2, y + 3)], "#5c3323")
            for _ in range(4):
                x = rng.randrange(0, 26)
                d.line([(x, y + rng.randrange(2, 6)), (x + rng.randrange(2, 6), y + rng.randrange(2, 6))], fill="#8e5635")
        sheet.paste(floor, (0, variant * 32))

        top, d = canvas(32, 32)
        d.rectangle((0, 0, 31, 31), fill="#1d1519")
        sheet.paste(top, (32, variant * 32))

        front, d = canvas(32, 32)
        d.rectangle((0, 0, 31, 31), fill=PLASTER[2])
        grain(front, (0, 4, 31, 22), (PLASTER[1], PLASTER[3]), 26, variant)
        d.rectangle((0, 0, 31, 3), fill=OAK[1])
        d.line([(0, 3), (31, 3)], fill=OAK[0])
        d.line([(0, 0), (31, 0)], fill=OAK[3])
        d.rectangle((0, 22, 31, 31), fill=OAK[1])
        d.line([(0, 22), (31, 22)], fill=OAK[3])
        d.line([(0, 31), (31, 31)], fill=OAK[0])
        for x in range(7, 32, 8):
            d.line([(x, 24), (x, 30)], fill=OAK[0])
        if variant == 1:
            d.rectangle((13, 4, 18, 21), fill=OAK[1])
            d.line([(13, 4), (13, 21)], fill=OAK[3])
        sheet.paste(front, (64, variant * 32))

        mat = floor.copy()
        d = ImageDraw.Draw(mat)
        d.rectangle((0, 3, 31, 25), fill=RUST[1], outline=RUST[0])
        for y in range(6, 24, 4):
            d.line([(0, y), (31, y)], fill=RUST[2])
        sheet.paste(mat, (96, variant * 32))
    return sheet


def bed():
    im, d = canvas(60, 76)
    facet(d, [(4, 10), (10, 2), (49, 2), (55, 10), (55, 30), (4, 30)], OAK[2])
    d.line([(10, 4), (48, 4)], fill=OAK[4])
    for x in (17, 29, 41):
        d.line([(x, 8), (x, 28)], fill=OAK[1])
    facet(d, [(6, 20), (53, 20), (54, 70), (5, 70)], PLASTER[3])
    facet(d, [(12, 18), (47, 18), (50, 24), (47, 31), (12, 31), (9, 24)], "#fff8e6", PLASTER[0])
    d.line([(14, 28), (45, 28)], fill=PLASTER[2])
    facet(d, [(4, 36), (55, 36), (56, 70), (3, 70)], QUILT[1])
    colours = (QUILT[2], QUILT[3], QUILT[4], QUILT[2])
    for row in range(4):
        for column in range(6):
            x, y = 6 + column * 8, 41 + row * 7
            d.rectangle((x, y, x + 6, y + 5), fill=colours[(row * 2 + column) % 4])
            d.point((x + 1, y + 1), PLASTER[3])
    d.rectangle((4, 34, 55, 39), fill="#fff0d0", outline=PLASTER[0])
    facet(d, [(2, 66), (57, 66), (57, 75), (2, 75)], OAK[2])
    d.line([(3, 67), (56, 67)], fill=OAK[4])
    return im


def stove():
    im, d = canvas(64, 92)
    facet(d, [(25, 0), (39, 0), (39, 34), (25, 34)], IRON[1])
    d.line([(28, 1), (28, 33)], fill=IRON[3])
    for y in (10, 24):
        d.rectangle((23, y, 41, y + 3), fill=IRON[2], outline=INK)
    facet(d, [(6, 34), (57, 34), (61, 43), (2, 43)], IRON[2])
    d.line([(7, 36), (56, 36)], fill=IRON[4])
    facet(d, [(4, 43), (59, 43), (58, 86), (5, 86)], IRON[1])
    d.line([(6, 45), (6, 84)], fill=IRON[2], width=2)
    facet(d, [(14, 52), (38, 52), (38, 76), (14, 76)], IRON[0], INK)
    facet(d, [(17, 55), (35, 55), (35, 73), (17, 73)], "#5a1c1a", INK)
    facet(d, [(18, 73), (20, 64), (23, 67), (26, 58), (29, 67), (32, 62), (34, 73)], "#e2602c", "#a63a24")
    d.polygon([(22, 73), (25, 66), (27, 70), (30, 73)], fill="#ffd45e")
    for x in (21, 26, 31):
        d.line([(x, 55), (x, 73)], fill=IRON[0])
    for y in (54, 64, 74):
        d.ellipse((46, y, 52, y + 5), fill=GOLD[2], outline=GOLD[0])
    for x in (8, 48):
        d.rectangle((x, 86, x + 7, 91), fill=IRON[0])
    # A kettle and a pan.
    facet(d, [(9, 38), (11, 29), (15, 26), (22, 26), (26, 30), (27, 38)], RUST[2])
    d.line([(13, 30), (16, 28)], fill=RUST[4])
    d.arc((11, 18, 25, 32), 190, 350, fill=IRON[0], width=2)
    facet(d, [(42, 34), (54, 34), (53, 39), (43, 39)], IRON[0])
    return im


def table():
    im, d = canvas(100, 70)
    for x in (12, 80):
        timber(d, x, 34, 8, 35)
    facet(d, [(8, 14), (91, 14), (97, 38), (2, 38)], OAK[2])
    d.line([(9, 16), (90, 16)], fill=OAK[4])
    grain(im, (8, 18, 90, 36), (OAK[1], OAK[3]), 70, 2)
    facet(d, [(2, 38), (97, 38), (96, 44), (3, 44)], OAK[1])
    # The letter, a bowl, a candle.
    facet(d, [(24, 21), (39, 19), (42, 30), (26, 32)], PLASTER[4], PLASTER[0])
    for y in (22, 25, 28):
        d.line([(28, y + 1), (37, y)], fill=PLASTER[0])
    d.chord((52, 14, 70, 32), 0, 180, fill=RUST[2], outline=RUST[0])
    d.ellipse((52, 20, 70, 27), fill=RUST[0], outline=RUST[3])
    d.rectangle((79, 14, 83, 27), fill=PLASTER[4], outline=PLASTER[0])
    d.ellipse((76, 25, 87, 30), fill=GOLD[2], outline=GOLD[0])
    d.polygon([(81, 5), (84, 11), (81, 14), (78, 11)], fill="#ffb546")
    d.point([(81, 10), (81, 11)], "#fff8d0")
    return im


def window():
    im, d = canvas(44, 32)
    facet(d, [(3, 2), (40, 2), (40, 24), (3, 24)], OAK[2])
    d.rectangle((6, 5, 37, 21), fill="#7cc0d8", outline=OAK[0])
    d.polygon([(7, 16), (14, 12), (21, 16), (28, 13), (36, 17), (36, 20), (7, 20)], fill=HERB[3])
    d.line([(9, 7), (14, 7)], fill="#d4f0f4", width=2)
    d.rectangle((20, 5, 22, 21), fill=OAK[2])
    for side in (3, 33):
        facet(d, [(side, 2), (side + 7, 2), (side + (4 if side == 3 else 7), 23), (side + (0 if side == 3 else 3), 23)], RUST[2])
    d.rectangle((1, 24, 42, 27), fill=OAK[3], outline=OAK[0])
    return im


def books():
    im, d = canvas(64, 56)
    facet(d, [(1, 1), (62, 1), (62, 54), (1, 54)], OAK[1])
    d.line([(2, 2), (61, 2)], fill=OAK[4])
    rng = Random(12)
    for shelf in range(3):
        y = 5 + shelf * 17
        d.rectangle((4, y, 59, y + 13), fill="#2a181c")
        x = 5
        while x < 54:
            width, tall = rng.randrange(3, 6), rng.randrange(8, 13)
            if rng.random() < 0.15:
                x += 4
                continue
            colour = rng.choice((RUST[2], HERB[2], GOLD[2], "#28676e", CLOTH[1], PLASTER[2]))
            d.rectangle((x, y + 13 - tall, x + width - 1, y + 13), fill=colour, outline=INK)
            if width > 3:
                d.point((x + width // 2, y + 16 - tall), PLASTER[4])
            x += width
        d.line([(3, y + 14), (60, y + 14)], fill=OAK[3], width=2)
    return im


def can():
    """The watering can, spout to the right. Ben's hand is at its handle, 13, 5."""
    im, d = canvas(40, 30)
    d.arc((5, 2, 21, 20), 170, 350, fill=IRON[0], width=4)
    d.arc((6, 3, 20, 19), 175, 345, fill=IRON[3], width=2)
    d.line([(20, 22), (33, 9)], fill=INK, width=6)
    d.line([(20, 21), (33, 8)], fill=IRON[3], width=3)
    facet(d, [(30, 4), (38, 11), (35, 14), (27, 7)], IRON[2])
    facet(d, [(4, 12), (22, 12), (24, 28), (2, 28)], IRON[2])
    d.line([(6, 14), (5, 26)], fill=IRON[4], width=3)
    d.line([(20, 14), (21, 26)], fill=IRON[1], width=2)
    d.line([(4, 19), (22, 19)], fill=IRON[1])
    return im


if __name__ == "__main__":
    generate_missing((house, bed, stove, table, window, books, can))
