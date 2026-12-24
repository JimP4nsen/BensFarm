"""Draw the original Drowned Mill sprites for comparison in build/art-preview."""

import argparse
from math import cos, sin, tau
from pathlib import Path
from random import Random

from PIL import Image, ImageDraw


INK = "#231e2b"
COAT = ("#333044", "#49465d", "#625b76", "#81748a")
LINEN = ("#625950", "#948578", "#bcb09a", "#ded2b4", "#f3e7c9")
SKIN = ("#633b37", "#945247", "#c18162", "#dfa584", "#efbf96")
OAK = ("#392621", "#594031", "#80583c", "#ad794d", "#d9a367")
IRON = ("#2b2b35", "#454452", "#71717c", "#aba5a2")
BRASS = ("#544035", "#956038", "#c79354", "#eed08b")
WATER = ("#1a333d", "#233f49", "#2a4d56", "#335a61", "#42716f", "#689387", "#8db4a0")
STONE = ("#282832", "#434049", "#5a555b", "#746c6a", "#918479", "#afa08c")


def canvas(width, height):
    image = Image.new("RGBA", (width, height))
    return image, ImageDraw.Draw(image)


def doubled(image):
    return image.resize((image.width * 2, image.height * 2), Image.Resampling.NEAREST)


def miller():
    # Idle, heave, brace, swat, hurt, idle breath, swat anticipation.
    sheet, _ = canvas(56 * 7, 60)
    for pose, (head_x, head_y, waist_x, arms) in enumerate((
        (27, 16, 28, (((14, 33), (9, 43)), ((42, 33), (46, 43)))),
        (27, 13, 28, (((10, 23), (12, 9)), ((45, 22), (42, 7)))),
        (25, 16, 26, (((13, 35), (24, 53)), ((41, 36), (32, 53)))),
        (30, 21, 28, (((15, 35), (14, 47)), ((43, 35), (51, 42)))),
        (26, 19, 28, (((11, 34), (11, 46)), ((44, 37), (38, 49)))),
        (27, 15, 28, (((14, 32), (9, 43)), ((42, 32), (46, 42)))),
        (24, 16, 26, (((12, 34), (11, 46)), ((44, 31), (50, 25)))),
    )):
        frame, d = canvas(56, 60)
        x, y = head_x, head_y

        def part(points, colour):
            d.polygon([(x + dx, y + dy) for dx, dy in points], fill=colour)

        for foot in (waist_x - 8, waist_x + 8):
            d.polygon([(foot - 5, 47), (foot + 4, 47), (foot + 5, 54),
                       (foot + 7, 56), (foot + 6, 59), (foot - 7, 59),
                       (foot - 8, 57), (foot - 5, 54)], fill=INK)
            d.line([(foot - 5, 56), (foot + 3, 56), (foot + 5, 57)], OAK[2])
            d.line([(foot - 4, 58), (foot + 5, 58)], OAK[1])

        for side, (elbow, fist) in zip((-1, 1), arms):
            shoulder = (x + side * 11, y + 11)
            points = [shoulder, elbow, fist]
            d.line(points, INK, 11, joint="curve")
            d.line(points, COAT[1], 9, joint="curve")
            d.line([(a - 2, b - 1) for a, b in points], COAT[2], 3, joint="curve")
            fx, fy = fist
            d.ellipse((fx - 4, fy - 4, fx + 4, fy + 4), fill=SKIN[1], outline=INK)
            d.polygon([(fx - 3, fy - 1), (fx - 2, fy - 3), (fx + 1, fy - 3),
                       (fx + 3, fy - 1), (fx + 1, fy + 2), (fx - 2, fy + 1)], fill=SKIN[3])
            d.line([(fx - 2, fy), (fx + 1, fy + 1)], SKIN[2])

        d.polygon([(x - 9, y + 7), (x + 9, y + 7), (x + 15, y + 12), (waist_x + 14, 43),
                   (waist_x + 12, 50), (waist_x - 13, 50), (waist_x - 16, 43), (x - 15, y + 13)],
                  fill=COAT[1], outline=INK)
        d.line([(x - 14, y + 14), (x - 13, y + 26), (waist_x - 14, 43)], COAT[2], 2)
        for side in (-1, 1):
            d.line([(x + side * 8, y + 8), (x + side * 5, y + 19)], LINEN[1], 3)
            d.line([(x + side * 8 - 1, y + 9), (x + side * 5 - 1, y + 18)], LINEN[3])
        apron = [(x - 7, y + 16), (x + 7, y + 17), (waist_x + 10, 35),
                 (waist_x + 12, 49), (waist_x + 7, 54), (waist_x - 11, 53), (waist_x - 13, 47)]
        d.polygon(apron, fill=LINEN[2], outline=LINEN[0])
        d.polygon([(x - 6, y + 18), (x - 4, y + 19), (waist_x - 7, 39),
                   (waist_x - 6, 49), (waist_x - 11, 50), (waist_x - 11, 45)], fill=LINEN[3])
        d.polygon([(waist_x + 5, 37), (waist_x + 9, 37), (waist_x + 11, 48),
                   (waist_x + 7, 52), (waist_x - 2, 52), (waist_x + 5, 48)], fill=LINEN[1])
        d.line([(waist_x - 10, 51), (waist_x + 5, 52), (waist_x + 9, 50)], LINEN[3])
        d.polygon([(waist_x - 4, 36), (waist_x + 5, 36), (waist_x + 4, 43), (waist_x - 3, 43)],
                  fill=LINEN[1], outline=LINEN[0])
        d.line([(waist_x - 3, 37), (waist_x + 4, 37)], LINEN[3])
        rng = Random(23)
        for _ in range(35):
            px, py = waist_x + rng.randrange(-11, 11), rng.randrange(y + 20, 51)
            if frame.getpixel((px, py))[3]:
                d.point((px, py), rng.choice(LINEN[1:4]))

        # A soft flour cap over thick brows, a broken nose and a heavy moustache.
        part([(-11, -4), (-11, -8), (-7, -13), (2, -13), (9, -10), (12, -6),
              (11, 3), (8, 9), (3, 12), (-5, 11), (-9, 8), (-12, 2)], INK)
        part([(-10, -5), (-9, -9), (-5, -12), (2, -12), (8, -9), (11, -6),
              (10, -3), (4, -5), (-3, -4), (-10, -2)], LINEN[2])
        part([(-9, -7), (-6, -10), (1, -11), (5, -9), (6, -7), (-1, -8),
              (-4, -6), (-9, -5)], LINEN[4])
        part([(-10, -3), (-3, -5), (4, -6), (10, -4), (9, -2), (-3, -3), (-10, 0)], LINEN[0])
        part([(-9, 0), (-6, -2), (5, -3), (9, 0), (9, 5), (6, 9), (0, 10),
              (-6, 8), (-10, 4)], SKIN[2])
        part([(-8, 0), (-3, -2), (2, -2), (4, 2), (-2, 6), (-7, 5)], SKIN[3])
        part([(5, 0), (8, 0), (8, 5), (6, 8), (1, 9), (5, 5)], SKIN[1])
        if pose in (2, 4):
            d.line([(x - 6, y + 1), (x - 3, y + 2)], INK, 2)
            d.line([(x + 3, y + 2), (x + 6, y + 1)], INK, 2)
        else:
            d.line([(x - 6, y), (x - 3, y + 1)], SKIN[0], 2)
            d.line([(x + 3, y + 1), (x + 6, y)], SKIN[0], 2)
            d.point((x - 4, y + 2), INK)
            d.point((x + 4, y + 2), INK)
        part([(-2, 3), (0, 1), (2, 4), (1, 5), (-2, 5)], SKIN[4])
        part([(-8, 7), (-5, 5), (-1, 5), (0, 6), (3, 5), (7, 6), (8, 8),
              (4, 9), (1, 8), (-2, 9), (-6, 9)], LINEN[0])
        d.line([(x - 7, y + 7), (x - 4, y + 6), (x - 2, y + 6)], LINEN[3])
        d.line([(x + 2, y + 6), (x + 5, y + 7), (x + 7, y + 7)], LINEN[2])
        if pose in (2, 4):
            d.line([(x - 2, y + 9), (x, y + 8), (x + 2, y + 9)], INK)
        if pose == 2:
            # Hands overlap the apron, either side of the taut chain.
            for fx, fy in (arms[0][1], arms[1][1]):
                d.ellipse((fx - 4, fy - 4, fx + 4, fy + 3), fill=SKIN[2], outline=INK)
                d.line([(fx - 2, fy - 2), (fx + 1, fy - 2), (fx + 2, fy - 1)], SKIN[4])
            d.line([(x + 10, y + 1), (x + 10, y + 3)], WATER[6])
        sheet.paste(frame, (pose * 56, 0))
    return doubled(sheet)


def millstone():
    image, d = canvas(26, 26)
    d.ellipse((0, 0, 25, 25), fill=STONE[1], outline=STONE[0])
    d.ellipse((1, 1, 23, 23), fill=STONE[4], outline=STONE[2])
    d.arc((1, 1, 23, 23), 176, 285, fill=STONE[5])
    d.ellipse((3, 3, 21, 21), fill=STONE[3])
    rng = Random(12)
    for y in range(3, 22):
        for x in range(3, 22):
            if (x - 12) ** 2 + (y - 12) ** 2 < 84 and rng.randrange(3) == 0:
                d.point((x, y), rng.choice(STONE[2:5]))
    for ray in range(6):
        a = ray * tau / 6
        path = [(round(12 + r * cos(a + turn)), round(12 + r * sin(a + turn)))
                for r, turn in ((3, 0), (6, 0.17), (10, 0.37))]
        d.line([(x, y + 1) for x, y in path], STONE[5])
        d.line(path, STONE[1])
    d.polygon([(12, 8), (16, 12), (12, 16), (8, 12)], fill=IRON[2], outline=IRON[0])
    d.rectangle((11, 11, 13, 13), fill=INK)
    d.point((11, 11), IRON[3])
    for x, y in ((4, 5), (18, 3), (22, 16), (8, 22)):
        d.line([(x, y), (x + 1, y + 1)], STONE[2])
    return doubled(image)


def frame_post():
    image, d = canvas(24, 42)
    d.polygon([(1, 37), (9, 18), (14, 22), (7, 41), (2, 41)], fill=OAK[1], outline=INK)
    d.line([(3, 37), (10, 21)], OAK[3], 2)
    d.polygon([(13, 23), (17, 18), (23, 37), (22, 40), (18, 40)], fill=OAK[1], outline=INK)
    d.line([(16, 24), (21, 37)], OAK[2], 2)
    d.polygon([(6, 6), (17, 5), (18, 38), (16, 41), (6, 41)], fill=OAK[2], outline=INK)
    d.line([(7, 8), (7, 39)], OAK[3], 2)
    d.line([(15, 9), (16, 34), (15, 39)], OAK[1], 2)
    for x, y, length in ((9, 10, 10), (12, 8, 7), (10, 23, 11), (13, 28, 8)):
        d.line([(x, y), (x + 1, y + length)], OAK[1])
    for y in (10, 32):
        d.rectangle((5, y, 18, y + 4), fill=IRON[1], outline=IRON[0])
        d.line([(6, y + 1), (17, y + 1)], IRON[2])
        d.point((8, y + 2), IRON[3])
        d.point((15, y + 2), IRON[3])
    d.polygon([(3, 4), (6, 0), (18, 0), (21, 3), (20, 7), (4, 8)], fill=OAK[2], outline=INK)
    d.polygon([(5, 4), (7, 1), (17, 1), (19, 3), (17, 5), (6, 5)], fill=OAK[4])
    d.line([(8, 3), (16, 2), (17, 3), (11, 4)], OAK[2])
    d.line([(5, 6), (15, 6)], OAK[3])
    return doubled(image)


def beam():
    # Timber, end cap, and a brass rope eye. Each cell has the same centre.
    image, d = canvas(16 * 3, 16)
    d.rectangle((2, 0, 13, 15), fill=INK)
    d.rectangle((3, 0, 12, 15), fill=OAK[2])
    d.line([(4, 0), (4, 15)], OAK[3], 2)
    d.line([(11, 0), (12, 8), (11, 15)], OAK[1], 2)
    d.line([(7, 0), (7, 4), (8, 6), (8, 9), (7, 12), (7, 15)], OAK[1])
    d.line([(6, 5), (6, 12)], OAK[3])
    d.polygon([(18, 7), (20, 4), (27, 4), (29, 7), (29, 11), (18, 11)],
              fill=OAK[1], outline=INK)
    d.line([(20, 6), (26, 5), (28, 7)], OAK[4], 2)
    d.line([(20, 8), (26, 8)], OAK[3])
    d.rectangle((34, 3, 45, 7), fill=IRON[1], outline=IRON[0])
    d.line([(35, 4), (44, 4)], IRON[2])
    d.point((35, 6), IRON[3])
    d.point((44, 6), IRON[3])
    d.ellipse((35, 4, 44, 14), fill=BRASS[1], outline=INK)
    d.arc((36, 5, 43, 13), 170, 315, fill=BRASS[3], width=2)
    d.ellipse((38, 7, 41, 11), fill=(0, 0, 0, 0), outline=BRASS[0])
    return doubled(image)


def water_tiles():
    # Three staggered strips of ripples, seamless in x. Keep the centre subdued for combat cues.
    image, _ = canvas(16 * 8, 16 * 4)
    for phase in range(8):
        for banks in range(4):
            cell, d = canvas(16, 16)
            d.rectangle((0, 0, 15, 15), fill=WATER[2])
            for y, start, length, shade in ((1, 1, 7, 3), (3, 12, 8, 1), (5, 4, 9, 3),
                                            (7, 14, 5, 4), (9, 7, 8, 1), (11, 0, 8, 3),
                                            (12, 6, 3, 4), (14, 10, 7, 3)):
                for dx in range(length):
                    d.point(((start + dx + 2 * phase) % 16, y), WATER[shade])
            if banks & 1:
                d.line([(0, 0), (15, 0)], "#3d3a3b")
                d.line([(0, 1), (15, 1)], WATER[0])
                d.line([(0, 2), (15, 2)], WATER[1])
            if banks & 2:
                d.line([(0, 14), (15, 14)], WATER[1])
                d.line([(0, 15), (15, 15)], "#333337")
            for bank, y, start in ((1, 3, 2), (2, 13, 9)):
                if banks & bank:
                    for dx, dy in ((0, 0), (1, 0), (2, 0), (4, 0), (5, 1 if bank == 1 else -1)):
                        d.point(((start + dx + 2 * phase) % 16, y + dy), WATER[5 if dx < 3 else 4])
            image.paste(cell, (phase * 16, banks * 16))
    image = doubled(image)
    return image, image.crop((0, 0, 32, 32))


SHELL = ("#26303c", "#35505c", "#4b7476", "#6f9d90", "#a5c8ab")
SLUG = ("#4a3a3c", "#7c6350", "#a98d68", "#cdb88a")


def snail():
    # Looking right: resting, crawling, rearing to spit, spitting, on its back. Feet at the bottom.
    sheet, _ = canvas(34 * 5, 30)

    def shell(d, x, y, sign=1):
        d.ellipse((x - 10, y - 9, x + 9, y + 9), fill=SHELL[1], outline=INK)
        d.ellipse((x - 8, y - 7 - sign, x + 6, y + 6 - sign), fill=SHELL[2])  # lit from above
        d.arc((x - 8, y - 7, x + 7, y + 7), 150, 420, fill=SHELL[3], width=2)
        d.arc((x - 5, y - 4, x + 4, y + 5), 170, 460, fill=SHELL[0], width=2)
        d.arc((x - 3, y - 2, x + 2, y + 3), 150, 400, fill=SHELL[3])
        d.line([(x - 6, y - 6 * sign), (x - 2, y - 7 * sign)], SHELL[4], 2)
        # An iron band and a rivet: it grew around a piece of the mill.
        d.line([(x + 5, y - 7), (x + 7, y + 6)], IRON[1], 2)
        d.point((x + 6, y - 1), IRON[3])

    def head(d, x, y, mouth):
        for dx, top in ((-1, 7), (3, 6)):  # the eyes on their stalks
            d.line([(x + dx, y - 2), (x + dx + 1, y - top)], SLUG[1], 2)
            d.ellipse((x + dx - 1, y - top - 2, x + dx + 2, y - top + 1), fill=LINEN[4], outline=INK)
            d.point((x + dx + 1, y - top), INK)
        d.ellipse((x - 5, y - 4, x + 5, y + 4), fill=SLUG[2], outline=INK)
        d.line([(x - 3, y - 2), (x + 1, y - 3)], SLUG[3], 2)
        if mouth:
            d.ellipse((x + 2, y - 2, x + 6, y + 2), fill=WATER[1], outline=INK)
            d.point((x + 4, y - 1), WATER[6])

    for pose in range(5):
        frame, d = canvas(34, 30)
        if pose < 4:
            stretch = (0, 2, -2, 3)[pose]
            d.polygon([(3, 28), (7, 23), (24 + stretch, 22), (30 + stretch, 26), (28 + stretch, 28)],
                      fill=SLUG[1], outline=INK)
            d.line([(7, 26), (25 + stretch, 25)], SLUG[2], 2)
            head(d, 26 + stretch, (20, 21, 15, 19)[pose], pose >= 2)
            shell(d, (14, 13, 13, 14)[pose], (17, 18, 16, 17)[pose])
        else:  # the shell below, the soft foot up and waving
            shell(d, 16, 20, -1)
            d.polygon([(6, 13), (9, 8), (22, 7), (27, 11), (24, 15), (9, 16)], fill=SLUG[2], outline=INK)
            d.line([(10, 10), (22, 9)], SLUG[3], 2)
            d.line([(10, 13), (23, 12)], SLUG[1])
            for x in (12, 16, 20):
                d.point((x, 11), SLUG[0])
            d.line([(26, 12), (30, 15)], SLUG[1], 2)
            d.line([(25, 13), (28, 18)], SLUG[1], 2)
            d.point((30, 16), LINEN[4])
            d.point((28, 19), LINEN[4])
        sheet.paste(frame, (pose * 34, 0))
    return doubled(sheet)


def pump():
    # The Miller's brass wheel in Tobias's frame, a quarter of a paddle's turn per frame; the gutter runs left.
    sheet, _ = canvas(40 * 4, 40)
    for turn in range(4):
        frame, d = canvas(40, 40)
        cx, cy, r = 24, 23, 12
        for foot in (12, 36):
            d.line([(foot, 38), (cx, 9)], INK, 5)
            d.line([(foot, 38), (cx, 9)], OAK[2], 3)
            d.line([(foot - 1, 37), (cx - 1, 10)], OAK[3])
        for k in range(8):
            a = (k + turn / 4) * tau / 8
            x, y = cx + r * cos(a), cy + r * sin(a)
            d.line([(cx, cy), (x, y)], OAK[1], 2)
            side = (-sin(a) * 3, cos(a) * 3)
            d.line([(x - side[0], y - side[1]), (x + side[0], y + side[1])], OAK[3], 2)
        d.ellipse((cx - 10, cy - 10, cx + 10, cy + 10), outline=INK, width=3)
        d.ellipse((cx - 9, cy - 9, cx + 9, cy + 9), outline=BRASS[2])
        d.arc((cx - 9, cy - 9, cx + 9, cy + 9), 190, 300, fill=BRASS[3])
        d.ellipse((cx - 3, cy - 3, cx + 3, cy + 3), fill=BRASS[2], outline=INK)
        d.point((cx - 1, cy - 1), BRASS[3])
        # Gutter: water spills from it at the left end.
        d.polygon([(0, 13), (20, 8), (20, 13), (0, 18)], fill=OAK[2], outline=INK)
        d.line([(1, 14), (19, 9)], WATER[5], 2)
        for k in range(3):
            x = 3 + (k * 6 + turn * 3 // 2) % 15
            d.point((x, 14 - x // 4), WATER[6])
        for y in range(17, 37, 4):
            d.line([(1, y + turn), (1, y + turn + 2)], WATER[5 if (y // 4) % 2 else 6])
        d.line([(10, 38), (37, 38)], OAK[0], 2)
        d.line([(19, 36), (30, 36)], WATER[4], 2)
        sheet.paste(frame, (turn * 40, 0))
    return doubled(sheet)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir", type=Path, default=Path("build/art-preview"))
    output = parser.parse_args().output_dir
    output.mkdir(parents=True, exist_ok=True)
    race, furrow = water_tiles()
    for name, image in (("miller", miller()), ("millstone", millstone()), ("mill_frame", frame_post()),
                        ("mill_beam", beam()), ("race", race), ("mill_furrow", furrow), ("snail", snail()),
                        ("pump", pump())):
        image.save(output / f"{name}.png")


if __name__ == "__main__":
    main()
