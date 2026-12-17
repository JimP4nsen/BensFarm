"""Draw fallback art for the town: its four people, houses, and street furniture.

Usage: python tools/art/make_town_art.py [--output-dir DIR] [sprite ...]

People are painted ten times as large with rounded shading, then reduced, to come close to the look
of Ben's sheets. The houses are the cottage and the barn with other roofs, signs, and a forge.
"""

import colorsys
from random import Random

import numpy as np
from PIL import Image, ImageChops, ImageDraw, ImageFilter

from make_art import ART, generate_missing
from make_farm_art import (CLOTH, GOLD, HERB, INK, IRON, OAK, RUST, STONE, cabbage, canvas, carrot,
                           facet, grain, timber)

S = 10  # painted size of one pixel
FRAME = (80, 92)
MIDDLE = 40
OUTLINE = (30, 17, 20)


def ramp(*colours):
    return np.array([[int(c[i:i + 2], 16) for i in (1, 3, 5)] for c in colours], float)


SKIN = ramp("#7a3f2c", "#c27a52", "#eaa877", "#ffd0a0")
TAN = ramp("#54281e", "#8f5033", "#b87148", "#dd9c68")
PALE = ramp("#8a5246", "#cf9078", "#f0bd9c", "#ffe0c4")
WHITE = ramp("#6d6470", "#a9a0a2", "#dcd3c4", "#fff8e6")
BLACK = ramp("#150e16", "#2a1d28", "#493342", "#73525a")
SILVER = ramp("#59545f", "#8d8990", "#bfbab8", "#f0ebdf")
LEATHER = ramp("#2c1816", "#553026", "#7b4933", "#a86d48")
GREEN = ramp("#20362f", "#3a5c4a", "#5c8466", "#8bb083")
ORANGE = ramp("#7c3018", "#c05a20", "#ea8c32", "#ffc566")
WINE = ramp("#35121f", "#6a2233", "#973848", "#c8606a")
LILAC = ramp("#352a48", "#5c4a78", "#8671a5", "#b7a2cc")
MOSS = ramp("#1d2a25", "#34483a", "#50694e", "#7a9068")
BLUE = ramp("#1c2136", "#33405c", "#4e6182", "#7d93ae")
STEEL = ramp("#2c2c38", "#565a68", "#868d98", "#c9d2da")


class Large:
    """Draws the small features of a face on the large painting, for the portraits."""

    def __init__(self, image):
        self.d = ImageDraw.Draw(image)

    @staticmethod
    def flat(box):
        out = []
        for value in box:
            out.extend(value if isinstance(value, tuple) else (value,))
        return out

    def rectangle(self, box, fill=None, outline=None):
        x0, y0, x1, y1 = self.flat(box)
        self.d.rounded_rectangle((x0 * S, y0 * S, x1 * S + S, y1 * S + S), S * 0.4, fill, outline, S // 2)

    def ellipse(self, box, fill=None, outline=None):
        x0, y0, x1, y1 = self.flat(box)
        self.d.ellipse((x0 * S, y0 * S, x1 * S + S, y1 * S + S), fill, outline, S // 2)

    def line(self, box, fill=None, width=1):
        points = [v * S + S / 2 for v in self.flat(box)]
        self.d.line(points, fill, int(width * S * 0.7), joint="curve")

    def point(self, spots, fill=None):
        for x, y in spots if isinstance(spots, list) else [spots]:
            self.d.ellipse((x * S + 1, y * S + 1, x * S + S - 1, y * S + S - 1), fill)


PORTRAITS = {}  # name -> picture, filled when the figures are drawn


class Figure:
    """Parts are added from back to front, in final pixels."""

    def __init__(self, seed):
        self.image = Image.new("RGBA", (FRAME[0] * S, FRAME[1] * S))
        self.noise = np.random.default_rng(seed)

    def part(self, colours, draw, round_by=3.0, rough=0.07, edge=True):
        mask = Image.new("L", self.image.size)
        pen = ImageDraw.Draw(mask)
        draw(pen)
        height = np.asarray(mask.filter(ImageFilter.GaussianBlur(round_by * S / 2)), float) / 255
        down, right = np.gradient(height)
        light = (down * 1.2 + right) * round_by * S * 0.55  # from the top left
        grid = self.noise.normal(0, rough, (FRAME[1], FRAME[0]))
        shade = np.clip(0.52 + light + np.kron(grid, np.ones((S, S))), 0, 1) * (len(colours) - 1)
        low = np.minimum(shade.astype(int), len(colours) - 2)
        part = (shade - low)[..., None]
        rgb = colours[low] * (1 - part) + colours[low + 1] * part
        if edge:  # a dark line where it lies on something else
            inner = np.asarray(mask.filter(ImageFilter.MinFilter(9)), float)[..., None] / 255
            rgb = rgb * inner + colours[0] * 0.7 * (1 - inner)
        painted = Image.fromarray(rgb.astype("uint8"), "RGB").convert("RGBA")
        painted.putalpha(mask)
        self.image.alpha_composite(painted)

    def ball(self, colours, x, y, rx, ry, **more):
        self.part(colours, lambda d: d.ellipse([(x - rx) * S, (y - ry) * S, (x + rx) * S, (y + ry) * S], fill=255), **more)

    def shape(self, colours, points, **more):
        self.part(colours, lambda d: d.polygon([(x * S, y * S) for x, y in points], fill=255), **more)

    def limb(self, colours, points, width, **more):
        def draw(d):
            d.line([(x * S, y * S) for x, y in points], fill=255, width=int(width * S), joint="curve")
            for x, y in (points[0], points[-1]):
                r = width / 2
                d.ellipse([(x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S], fill=255)
        self.part(colours, draw, **more)

    def curls(self, colours, spots, size, **more):
        def draw(d):
            for x, y in spots:
                d.ellipse([(x - size) * S, (y - size) * S, (x + size) * S, (y + size) * S], fill=255)
        self.part(colours, draw, rough=0.2, **more)

    def face(self, skin, y, width=8.5, height=9.0, brows=None):
        x = MIDDLE
        self.ball(skin, x - width, y + 1, 2, 2.6)
        self.ball(skin, x + width, y + 1, 2, 2.6)
        self.ball(skin, x, y, width, height, round_by=5, rough=0.03)
        self.brows = brows
        self.eyes = y + 1

    def finish(self, features=None):
        self.paint_portrait(features)
        small = self.image.resize(FRAME, Image.BOX)
        alpha = small.getchannel("A").point(lambda a: 255 if a > 110 else 0)
        # Colours without the transparent part mixed in.
        rgb = Image.merge("RGB", small.split()[:3])
        rgb = rgb.quantize(56, dither=Image.Dither.NONE).convert("RGB")
        small = rgb.convert("RGBA")
        small.putalpha(alpha)
        d = ImageDraw.Draw(small)
        for side in (-1, 1):
            x = MIDDLE + side * 4 - (1 if side > 0 else 0)
            d.rectangle((x - 1, self.eyes, x + (1 if side < 0 else 0), self.eyes + 2), fill="#33202a")
            d.point((x - 1 if side < 0 else x - 1, self.eyes), "#fff4e0")
            if self.brows:
                d.line((x - 2, self.eyes - 3, x + 1, self.eyes - 3), fill=self.brows)
        if features:
            features(d)
        grown = alpha.filter(ImageFilter.MaxFilter(3))
        cross = ImageChops.lighter(ImageChops.lighter(ImageChops.offset(alpha, 1, 0), ImageChops.offset(alpha, -1, 0)),
                                   ImageChops.lighter(ImageChops.offset(alpha, 0, 1), ImageChops.offset(alpha, 0, -1)))
        line = Image.new("RGBA", FRAME, OUTLINE + (255,))
        line.putalpha(ImageChops.darker(grown, cross))
        line.alpha_composite(small)
        return line


def paint_portrait(self, features):
    """Head and shoulders, 128 x 128."""
    large = self.image.copy()
    d = Large(large)
    for side in (-1, 1):  # larger eyes than the sprite can have
        x, y = MIDDLE * S + side * 38, self.eyes * S + 14
        ImageDraw.Draw(large).ellipse((x - 15, y - 17, x + 15, y + 17), fill="#fff4e0", outline="#4a2c2c", width=3)
        ImageDraw.Draw(large).ellipse((x - 9, y - 11, x + 11, y + 13), fill="#33202a")
        ImageDraw.Draw(large).ellipse((x - 6, y - 8, x + 1, y - 1), fill="#ffffff")
        if self.brows:
            d.d.line((x - 18, y - 30 - side, x + 18, y - 30 + side), fill=self.brows, width=8)
    ImageDraw.Draw(large).arc((MIDDLE * S - 10, self.eyes * S + 18, MIDDLE * S + 10, self.eyes * S + 42), 20, 160,
                              fill="#8a4a38", width=5)
    if features:
        features(d)
    middle = self.eyes * S + 10
    box = (MIDDLE * S - 190, middle - 200, MIDDLE * S + 190, middle + 180)
    back = Image.new("RGBA", (380, 380), "#3d5a58")
    glow = Image.new("RGBA", back.size)
    ImageDraw.Draw(glow).ellipse((40, 20, 340, 320), fill=(150, 180, 140, 120))
    back.alpha_composite(glow.filter(ImageFilter.GaussianBlur(45)))
    person = large.crop(box)
    shadow = Image.new("RGBA", person.size, (20, 14, 20, 255))
    shadow.putalpha(person.getchannel("A").filter(ImageFilter.MaxFilter(9)))
    back.alpha_composite(shadow)
    back.alpha_composite(person)
    small = back.convert("RGB").resize((128, 128), Image.LANCZOS)
    self.portrait = small.quantize(72, dither=Image.Dither.NONE).convert("RGB")


Figure.paint_portrait = paint_portrait


def breathing(picture, hips):
    """Two frames: standing, and everything above the hips one pixel lower."""
    sheet = Image.new("RGBA", (FRAME[0] * 2, FRAME[1]))
    sheet.paste(picture, (0, 0))
    low = picture.copy()
    low.paste(picture.crop((0, 0, FRAME[0], hips)), (0, 1))
    low.paste(Image.new("RGBA", (FRAME[0], 1)), (0, 0))
    sheet.paste(low, (FRAME[0], 0))
    return sheet


def boots(f, colours, spread=6, y=90, size=5.5):
    for side in (-1, 1):
        x = MIDDLE + side * spread
        f.ball(colours, x + side, y - 3, size, 3.4)
        f.ball(colours, x, y - 7, size - 1.5, 4)


def marta():
    f = Figure(1)
    f.curls(BLACK, [(30, 21), (32, 15), (37, 11), (44, 11), (49, 14), (51, 20), (51, 26), (29, 27), (52, 12), (53, 9),
                    (49, 7), (46, 8)], 4.5)
    f.limb(LEATHER, [(60, 27), (49, 61)], 2.6)  # the shaft of the hammer, behind her
    boots(f, LEATHER, 7, 91, 6)
    f.shape(BLUE, [(28, 58), (52, 58), (56, 82), (50, 85), (40, 83), (30, 85), (24, 82)])
    f.shape(GREEN, [(27, 41), (34, 37), (46, 37), (53, 41), (53, 60), (27, 60)], round_by=6)
    f.shape(LEATHER, [(31, 43), (49, 43), (51, 56), (53, 78), (40, 81), (27, 78), (29, 56)], round_by=5, rough=0.14)
    f.limb(LEATHER, [(32, 44), (34, 38)], 2)
    f.limb(LEATHER, [(48, 44), (46, 38)], 2)
    f.limb(GREEN, [(27, 44), (23, 51)], 8.5)
    f.limb(TAN, [(23, 54), (25, 62)], 6)
    f.ball(TAN, 26, 64, 3.8, 3.6)
    f.limb(GREEN, [(53, 44), (58, 50)], 8.5)
    f.limb(TAN, [(58, 52), (54, 60)], 6)
    f.ball(TAN, 52, 59, 3.8, 3.6)
    f.shape(WHITE, [(43, 58), (50, 57), (51, 68), (46, 70)], rough=0.05)
    f.shape(STEEL, [(54, 20), (66, 24), (63, 34), (51, 30)], round_by=3)
    f.face(TAN, 29, 9, 9.5, "#1c1218")
    f.curls(BLACK, [(31, 20), (30, 25), (49, 21), (51, 25)], 3)
    f.shape(ORANGE, [(29, 22), (33, 15), (40, 13), (47, 15), (51, 22), (46, 20), (40, 19), (34, 20)], rough=0.16)
    f.shape(ORANGE, [(50, 20), (57, 18), (55, 23), (58, 28), (53, 26)])

    def features(d):
        d.line((37, 34, 42, 34), fill="#7c2f2a")
        d.point((43, 33), "#7c2f2a")
        d.point([(30, 33), (30, 34)], GOLD[3])
        d.point([(33, 33), (34, 33)], "#8a4a34")
        d.point([(47, 59), (48, 64)], "#b64a43")
    picture = f.finish(features)
    PORTRAITS["marta"] = f.portrait
    return breathing(picture, 62)


def iwan():
    f = Figure(2)
    boots(f, BLACK, 6, 91, 5.5)
    f.shape(BLUE, [(28, 68), (52, 68), (50, 85), (42, 85), (40, 77), (38, 85), (30, 85)])
    f.ball(WHITE, 40, 57, 17, 17, round_by=8, rough=0.05)
    f.shape(WINE, [(27, 44), (35, 40), (38, 64), (36, 72), (25, 66), (23, 54)], round_by=5)
    f.shape(WINE, [(53, 44), (45, 40), (42, 64), (44, 72), (55, 66), (57, 54)], round_by=5)
    f.shape(WHITE, [(26, 65), (54, 65), (53, 80), (40, 82), (27, 80)], rough=0.06)
    f.limb(LEATHER, [(25, 65), (55, 65)], 2)
    f.limb(WHITE, [(25, 46), (20, 57)], 8, rough=0.05)
    f.ball(SKIN, 20, 63, 3.8, 3.8)
    f.limb(WHITE, [(55, 46), (60, 55), (52, 59)], 8, rough=0.05)
    f.ball(SKIN, 49, 59, 3.8, 3.5)
    f.shape(RUST_CLOTH, [(54, 56), (61, 55), (62, 68), (56, 69)])
    f.curls(LEATHER, [(29, 29), (30, 33), (51, 29), (50, 33)], 3.6)
    f.face(SKIN, 29, 10, 11, "#553026")
    f.curls(LEATHER, [(33, 35), (36, 34), (40, 34.5), (44, 34), (47, 35)], 2.6)
    f.shape(WINE, [(35, 40), (40, 42), (45, 40), (45, 45), (40, 43), (35, 45)])

    def features(d):
        d.point([(33, 32), (34, 32), (46, 32), (47, 32)], "#d98a66")
        d.line((36, 22, 41, 21), fill="#ffdcb4")
        d.line((39, 37, 41, 37), fill="#7c2f2a")
        for y in (48, 53, 58):
            d.point((40, y), GOLD[3])
        d.line((57, 60, 61, 59), fill="#fff0d0")
        d.line((57, 64, 61, 63), fill="#fff0d0")
    picture = f.finish(features)
    PORTRAITS["iwan"] = f.portrait
    return breathing(picture, 64)


def grete():
    f = Figure(3)
    boots(f, LEATHER, 5, 91, 4.8)
    f.ball(SILVER, 40, 19, 6, 5.5, rough=0.16)  # the bun
    f.shape(LILAC, [(30, 56), (50, 56), (57, 84), (48, 87), (40, 86), (32, 87), (23, 84)], round_by=6)
    f.shape(LILAC, [(28, 50), (35, 46), (45, 46), (52, 50), (52, 64), (28, 64)], round_by=6)
    f.shape(WHITE, [(33, 60), (47, 60), (51, 80), (40, 83), (29, 80)], rough=0.05)
    f.limb(LILAC, [(29, 53), (25, 61)], 7.5)
    f.limb(LILAC, [(51, 53), (55, 61)], 7.5)
    f.limb(PALE, [(26, 63), (35, 66)], 5)
    f.limb(PALE, [(54, 63), (45, 66)], 5)
    f.ball(PALE, 40, 66.5, 4.5, 3.2)
    f.shape(ORANGE, [(26, 51), (33, 45), (40, 53), (47, 45), (54, 51), (48, 58), (40, 63), (32, 58)], rough=0.18)
    f.curls(SILVER, [(31, 32), (32, 27), (36, 24), (40, 23), (44, 24), (48, 27), (49, 32), (30, 36), (50, 36)], 4)
    f.face(PALE, 37, 8.8, 9, "#8d8990")
    f.curls(SILVER, [(34, 29), (38, 28), (43, 28), (46, 29)], 2.8)

    def features(d):
        for x in (35, 43):  # glasses
            d.rectangle((x - 2, 36, x + 3, 41), outline=GOLD[2])
        d.point([(39, 38), (40, 38)], GOLD[2])
        d.line((38, 44, 42, 44), fill="#a8433c")
        d.point([(37, 43), (43, 43)], "#a8433c")
        d.point([(32, 42), (33, 42), (47, 42), (48, 42)], "#e8937c")
        for x, y in ((31, 52), (35, 56), (40, 60), (45, 56), (49, 52)):
            d.point((x, y), "#b64a43")
    picture = f.finish(features)
    PORTRAITS["grete"] = f.portrait
    return breathing(picture, 66)


def lo():
    f = Figure(4)
    boots(f, BLACK, 5, 91, 5)
    f.shape(BLACK, [(33, 70), (47, 70), (47, 86), (41, 86), (40, 76), (39, 86), (33, 86)])
    f.shape(WHITE, [(35, 37), (45, 37), (44, 52), (36, 52)], rough=0.05)
    f.shape(MOSS, [(30, 41), (36, 37), (40, 50), (41, 78), (28, 79), (29, 56)], round_by=5)
    f.shape(MOSS, [(50, 41), (44, 37), (40, 50), (41, 78), (52, 79), (51, 56)], round_by=5)
    f.limb(MOSS, [(30, 44), (26, 56)], 7)
    f.limb(MOSS, [(50, 44), (55, 54), (48, 58)], 7)
    f.limb(MOSS, [(26, 56), (32, 60)], 6.5)
    f.shape(LEATHER, [(32, 54), (46, 52), (48, 65), (34, 67)], rough=0.12)  # the ledger
    f.ball(PALE, 33, 61, 3.4, 3.2)
    f.ball(PALE, 47, 59, 3.4, 3.2)
    f.curls(SILVER, [(31, 26), (49, 26), (32, 30), (48, 30)], 2.8)
    f.face(PALE, 26, 7.8, 10, "#59545f")
    f.curls(SILVER, [(35, 34), (38, 36), (42, 36), (45, 34)], 2.8)
    f.ball(BLUE, 40, 15, 11, 5.5, rough=0.14)
    f.shape(BLUE, [(29, 17), (40, 16), (51, 17), (52, 21), (40, 19.5), (28, 21)])

    def features(d):
        d.line((40, 27, 40, 30), fill="#cf9078")
        d.line((39, 30, 41, 30), fill="#b56e5a")
        d.line((38, 33, 42, 33), fill="#7c3a36")
        d.line((35, 56, 44, 55), fill=GOLD[2])
        d.line((36, 59, 43, 58), fill=GOLD[1])
    picture = f.finish(features)
    PORTRAITS["lo"] = f.portrait
    return breathing(picture, 68)


def walking(picture, hips):
    """Four frames: the two of breathing(), then a step with the left and with the right foot."""
    sheet = Image.new("RGBA", (FRAME[0] * 4, FRAME[1]))
    sheet.paste(breathing(picture, hips), (0, 0))
    for step in range(2):
        frame = Image.new("RGBA", FRAME)
        frame.paste(picture.crop((0, 1, FRAME[0], hips)), (0, 0))  # the body goes up a little
        for side in range(2):
            x = side * MIDDLE
            lift = 3 if side == step else 0
            leg = picture.crop((x, hips, x + MIDDLE, FRAME[1]))
            if lift:
                leg = leg.crop((0, 0, MIDDLE, leg.height)).resize((MIDDLE, leg.height - lift), Image.NEAREST)
            frame.paste(leg, (x, hips - 1 if lift else hips))
            if not lift:  # no gap below the raised body
                frame.paste(picture.crop((x, hips - 1, x + MIDDLE, hips)), (x, hips - 1))
        sheet.paste(frame, ((2 + step) * FRAME[0], 0))
    return sheet


def tobias():
    f = Figure(5)
    boots(f, LEATHER, 6, 91, 5.5)
    f.shape(BLUE, [(30, 64), (50, 64), (50, 86), (42, 86), (40, 73), (38, 86), (30, 86)], round_by=4)
    f.shape(ORANGE, [(27, 43), (34, 38), (46, 38), (53, 43), (52, 66), (28, 66)], round_by=6, rough=0.12)
    f.shape(BLUE, [(32, 52), (48, 52), (49, 68), (31, 68)], round_by=4)
    f.limb(BLUE, [(33, 53), (34, 40)], 2.4)
    f.limb(BLUE, [(47, 53), (46, 40)], 2.4)
    f.limb(ORANGE, [(28, 45), (23, 56)], 8, rough=0.12)
    f.limb(SKIN, [(23, 58), (25, 64)], 5.5)
    f.ball(SKIN, 25, 66, 3.6, 3.6)
    f.limb(ORANGE, [(52, 45), (57, 55)], 8, rough=0.12)
    f.limb(SKIN, [(57, 57), (54, 63)], 5.5)
    f.ball(SKIN, 53, 64, 3.6, 3.6)
    f.limb(OAK_RAMP, [(45, 66), (66, 57)], 3.2)  # the folding rule
    f.curls(GINGER, [(31, 20), (33, 15), (38, 12), (43, 12), (48, 15), (50, 20), (30, 25), (50, 25)], 4)
    f.face(SKIN, 27, 9, 10, "#7c3018")
    f.curls(GINGER, [(32, 33), (34, 37), (38, 39), (42, 39), (46, 37), (48, 33)], 3.2)
    f.curls(GINGER, [(34, 17), (39, 16), (45, 17)], 3)

    def features(d):
        d.line((38, 34, 42, 34), fill="#7c2f2a")
        for x, tip in ((31, 29), (48, 50)):  # a pencil behind each ear
            d.line((x, 29, tip, 18), fill="#28676e")
            d.point((tip, 17), OAK[4])
        for x in (50, 55, 60):
            d.point((x, 64 - (x - 50) // 2), OAK[0])
        d.point([(33, 54), (46, 54)], GOLD[3])
    picture = f.finish(features)
    PORTRAITS["tobias"] = f.portrait
    return walking(picture, 70)


def aas():
    f = Figure(6)
    boots(f, BLACK, 5, 91, 4.8)
    f.shape(BLACK, [(32, 70), (48, 70), (50, 86), (30, 86)])
    f.shape(TEAL, [(34, 40), (46, 40), (46, 62), (34, 62)])
    f.shape(WHITE, [(28, 44), (35, 39), (39, 52), (40, 82), (26, 83), (28, 60)], round_by=5, rough=0.05)
    f.shape(WHITE, [(52, 44), (45, 39), (41, 52), (40, 82), (54, 83), (52, 60)], round_by=5, rough=0.05)
    f.limb(WHITE, [(29, 46), (25, 59)], 7, rough=0.05)
    f.ball(PALE, 25, 64, 3.3, 3.4)
    f.limb(WHITE, [(51, 46), (56, 55), (53, 50)], 7, rough=0.05)
    f.ball(PALE, 54, 49, 3.3, 3.3)
    f.ball(GLASS, 56, 44, 4, 4.4, rough=0.03)  # the flask
    f.limb(GLASS, [(56, 40), (56, 37)], 2.6, rough=0.02)
    f.curls(STRAW, [(31, 21), (34, 15), (40, 12), (46, 15), (49, 21), (49, 28), (31, 28), (50, 35), (51, 42), (49, 48)], 4)
    f.face(PALE, 27, 8.5, 9.5, "#8d6a3a")
    f.curls(STRAW, [(34, 18), (39, 17), (45, 18)], 3)

    def features(d):
        for x in (35, 43):
            d.ellipse((x - 2, 25, x + 3, 31), outline=IRON[3])
        d.point([(39, 28), (40, 28)], IRON[3])
        d.line((38, 34, 41, 34), fill="#a8433c")
        d.line((54, 46, 58, 46), fill="#d4f0a0")
        d.rectangle((31, 60, 35, 65), outline="#a9a0a2")
        d.line((32, 58, 32, 61), fill="#b64a43")
    picture = f.finish(features)
    PORTRAITS["aas"] = f.portrait
    return walking(picture, 72)


def quill():
    f = Figure(7)
    boots(f, BLACK, 5, 91, 5)
    f.shape(BLACK, [(32, 68), (48, 68), (48, 86), (42, 86), (40, 76), (38, 86), (32, 86)])
    f.ball(BLUE, 40, 57, 14.5, 15, round_by=7)
    f.shape(WHITE, [(36, 42), (44, 42), (43, 60), (37, 60)], rough=0.04)
    f.shape(BLUE, [(28, 45), (36, 41), (39, 60), (36, 78), (27, 76)], round_by=4)
    f.shape(BLUE, [(52, 45), (44, 41), (41, 60), (44, 78), (53, 76)], round_by=4)
    f.limb(BLUE, [(28, 47), (24, 58)], 7.5)
    f.ball(PALE, 24, 63, 3.4, 3.4)
    f.limb(BLUE, [(52, 47), (56, 58)], 7.5)
    f.ball(PALE, 56, 63, 3.4, 3.4)
    f.limb(OAK_RAMP, [(58, 62), (60, 89)], 2.4)  # the cane
    f.limb(GOLDEN, [(30, 47), (48, 64)], 3, rough=0.04)  # the chain of office
    f.curls(WHITE, [(30, 29), (31, 33), (50, 29), (49, 33)], 3)
    f.face(PALE, 30, 8.8, 9.5, "#a9a0a2")
    f.curls(WHITE, [(35, 35), (39, 34.5), (42, 34.5), (46, 35)], 2.2)
    f.shape(BLACK, [(32, 5), (48, 5), (49, 21), (31, 21)], round_by=4)
    f.ball(BLACK, 40, 21.5, 13, 3)

    def features(d):
        d.line((32, 18, 48, 18), fill="#973848", width=2)
        d.line((39, 38, 41, 38), fill="#7c3a36")
        d.ellipse((46, 61, 51, 66), fill=GOLD[3], outline=GOLD[0])
        d.point((48, 63), GOLD[4])
        d.ellipse((58, 59, 61, 62), fill=GOLD[3], outline=GOLD[0])
    picture = f.finish(features)
    PORTRAITS["quill"] = f.portrait
    return walking(picture, 70)


def wick():
    f = Figure(8)
    boots(f, ORANGE, 5, 91, 4.6)
    f.shape(BLUE, [(32, 74), (48, 74), (47, 87), (41, 87), (40, 80), (39, 87), (33, 87)])
    f.shape(GOLDEN, [(29, 62), (35, 58), (45, 58), (51, 62), (53, 78), (27, 78)], round_by=6)  # a raincoat, too big
    f.limb(GOLDEN, [(30, 63), (25, 72)], 7)
    f.ball(SKIN, 25, 76, 2.8, 2.8)
    f.limb(GOLDEN, [(50, 63), (55, 70)], 7)
    f.ball(SKIN, 56, 73, 2.8, 2.8)
    f.curls(BLACK, [(30, 44), (32, 38), (37, 34), (43, 34), (48, 38), (50, 44), (49, 51), (31, 51), (40, 31)], 4.5)
    f.face(SKIN, 47, 8.8, 9, "#2a1d28")
    f.curls(BLACK, [(33, 39), (38, 38), (43, 39), (47, 40)], 3)

    def features(d):
        d.line((37, 53, 42, 53), fill="#7c2f2a")
        d.point((39, 54), "#fff8e6")
        d.point([(33, 51), (35, 52), (45, 52), (47, 51)], "#b56e4a")
        for y in (65, 70, 75):
            d.point((40, y), OAK[0])
        d.line((56, 72, 60, 60), fill=OAK[2], width=2)  # a stick, for monsters
    picture = f.finish(features)
    PORTRAITS["wick"] = f.portrait
    return walking(picture, 78)


def cat():
    """Four frames of 48 x 36, looking right: sitting, sitting with its tail up, two of walking."""
    fur = ramp("#7c3018", "#b5561f", "#e58a35", "#ffc57a")
    sheet = Image.new("RGBA", (192, 36))
    for pose in range(4):
        f = Figure(9)
        walks = pose >= 2
        if walks:
            swing = 3 if pose == 2 else -3
            for x, lean in ((30, swing), (33, -swing), (47, -swing), (50, swing)):
                f.limb(fur, [(x, 78), (x + lean, 89)], 3.4)
            f.limb(fur, [(28, 74), (22, 66), (20, 59)], 3.2)
            f.ball(fur, 40, 75, 13, 6)
            head = (53, 67)
        else:
            f.limb(fur, [(30, 87), (23, 84), (22, 76 if pose else 81)], 3.4)
            f.ball(fur, 37, 83, 8, 7)
            f.shape(fur, [(37, 72), (47, 72), (49, 90), (37, 90)], round_by=4)
            head = (43, 69)
        x, y = head
        f.shape(fur, [(x - 7, y - 3), (x - 6, y - 11), (x - 1, y - 6)])
        f.shape(fur, [(x + 7, y - 3), (x + 6, y - 11), (x + 1, y - 6)])
        f.ball(fur, x, y, 7.5, 6.5)
        small = f.image.resize(FRAME, Image.BOX)
        alpha = small.getchannel("A").point(lambda a: 255 if a > 110 else 0)
        small.putalpha(alpha)
        d = ImageDraw.Draw(small)
        for side in (-3, 3):
            d.rectangle((x + side, y - 1, x + side, y), fill="#2a3a20")
        d.point((x, y + 2), "#a8433c")
        d.point([(x - 1, y + 3), (x + 1, y + 3)], "#fff0d0")
        for stripe in (32, 37, 42):
            d.line((stripe, 70 if walks else 76, stripe + 1, 74 if walks else 80), fill="#b5561f")
        cross = ImageChops.lighter(ImageChops.lighter(ImageChops.offset(alpha, 1, 0), ImageChops.offset(alpha, -1, 0)),
                                   ImageChops.lighter(ImageChops.offset(alpha, 0, 1), ImageChops.offset(alpha, 0, -1)))
        line = Image.new("RGBA", FRAME, OUTLINE + (255,))
        line.putalpha(cross)
        line.alpha_composite(small)
        sheet.paste(line.crop((16, 56, 64, 92)), (pose * 48, 0))
    return sheet


def ben():
    """Only for his portrait."""
    f = Figure(10)
    f.shape(BLACK, [(26, 48), (34, 43), (46, 43), (54, 48), (55, 70), (25, 70)], round_by=6)
    for x in (30, 40, 50):
        f.limb(STRAW, [(x - 4, 50), (x, 57), (x + 4, 50)], 1.2)
        f.limb(STRAW, [(x - 4, 64), (x, 57), (x + 4, 64)], 1.2)
    f.curls(GINGER, [(30, 19), (33, 14), (38, 11), (43, 11), (48, 14), (51, 19), (52, 25), (28, 25), (30, 31), (50, 31)], 4.6)
    f.face(SKIN, 29, 9, 9.5, "#7c3018")
    f.curls(GINGER, [(32, 20), (35, 18), (39, 20), (43, 18), (47, 20), (49, 23), (31, 24)], 3.2)
    f.shape(CLARET, [(30, 41), (40, 46), (50, 41), (51, 47), (40, 51), (29, 47)], round_by=3)
    f.shape(CLARET, [(48, 44), (57, 42), (54, 47), (56, 53), (48, 49)])
    f.finish(lambda d: d.point([(33, 33), (35, 34), (45, 34), (47, 33)], "#d98a66"))
    PORTRAITS["ben"] = f.portrait


def portrait(name):
    def draw():
        if name not in PORTRAITS:
            globals()[name]()
        return PORTRAITS[name]
    draw.__name__ = "portrait_" + name
    return draw


TEAL = ramp("#14333a", "#22555c", "#3b8184", "#79b7ac")
GLASS = ramp("#3d6b3a", "#74a848", "#b4d86a", "#f0ffc0")
STRAW = ramp("#6b4a22", "#a87c38", "#d8ae5a", "#ffe29a")
GINGER = ramp("#5a2013", "#97401c", "#cf6a2a", "#f5a458")
GOLDEN = ramp("#7c4f18", "#bd8526", "#ecb93c", "#ffe68a")
OAK_RAMP = ramp(*OAK[:4])
CLARET = ramp("#5a1218", "#97221f", "#cf3a2c", "#f0705a")
RUST_CLOTH = ramp("#482434", "#833342", "#b64a43", "#e36c51")


# --- Houses ------------------------------------------------------------------------------------

def new_roof(image, below, hue, saturation, value):
    """Gives the red tiles above the line `below` (a function of x) another colour."""
    out = image.copy()
    found = set()
    for widest in (0.062, 0.1, 0.1):  # red tiles first, then the orange rims that lie among them
        new = set()
        for y in range(1, out.height - 1):
            for x in range(1, out.width - 1):
                r, g, b, a = image.getpixel((x, y))
                if a == 0 or y > below(x) or (x, y) in found:
                    continue
                h, s, v = colorsys.rgb_to_hsv(r / 255, g / 255, b / 255)
                if s < 0.5 or 0.95 > h > widest:
                    continue
                if found and sum((x + i, y + j) in found for i in (-1, 0, 1) for j in (-1, 0, 1)) < 3:
                    continue
                new.add((x, y))
                r, g, b = colorsys.hsv_to_rgb(hue + (h % 0.95) * 0.5, s * saturation, min(1, v * value))
                out.putpixel((x, y), (int(r * 255), int(g * 255), int(b * 255), a))
        found |= new
    return out


def sign(image, x, y, draw):
    """A board that hangs from an iron arm; x, y is the middle of the arm."""
    d = ImageDraw.Draw(image)
    d.line([(x - 17, y), (x + 17, y)], fill=IRON[0], width=3)
    d.line([(x - 16, y - 1), (x + 16, y - 1)], fill=IRON[2])
    for side in (-11, 11):
        d.line([(x + side, y + 2), (x + side, y + 6)], fill=IRON[1])
    facet(d, [(x - 16, y + 7), (x - 13, y + 5), (x + 13, y + 5), (x + 16, y + 7), (x + 16, y + 27), (x + 13, y + 30),
              (x - 13, y + 30), (x - 16, y + 27)], OAK[2])
    d.rectangle((x - 13, y + 8, x + 13, y + 27), fill=CLOTH[4], outline=OAK[1])
    d.line([(x - 14, y + 6), (x + 13, y + 6)], fill=OAK[4])
    grain(image, (x - 12, y + 9, x + 12, y + 26), (CLOTH[3],), 24, x)
    draw(d, x, y + 18)


def bowl(d, x, y):
    d.chord((x - 9, y - 8, x + 9, y + 8), 0, 180, fill=RUST[2], outline=RUST[0])
    d.ellipse((x - 9, y - 3, x + 9, y + 2), fill="#ea8844", outline=RUST[0])
    d.line([(x - 6, y + 3), (x - 4, y + 5)], fill=RUST[4])
    for dx in (-4, 2):
        d.line([(x + dx, y - 5), (x + dx + 1, y - 7), (x + dx, y - 8)], fill=STONE[2])


def hammer(d, x, y):
    d.line([(x - 6, y + 7), (x + 4, y - 4)], fill=OAK[0], width=4)
    d.line([(x - 6, y + 6), (x + 3, y - 4)], fill=OAK[3])
    facet(d, [(x - 3, y - 6), (x + 2, y - 9), (x + 10, y), (x + 6, y + 4)], IRON[2])
    d.line([(x - 1, y - 6), (x + 2, y - 7), (x + 7, y - 1)], fill=IRON[4])


def inn():
    house = Image.open(ART / "cottage.png").convert("RGBA")
    house = new_roof(house, lambda x: 112 if 60 < x < 165 else 125, 0.55, 0.55, 0.78)
    sign(house, 196, 96, bowl)
    d = ImageDraw.Draw(house)
    for x0, y0, x1, y1 in ((56, 121, 75, 137), (80, 78, 94, 90)):  # light in the windows
        for y in range(y0, y1):
            for x in range(x0, x1):
                r, g, b, a = house.getpixel((x, y))
                if r + g + b < 200:
                    house.putpixel((x, y), (255, 214 - (y - y0) * 3, 110, a))
    # Two lanterns beside the door.
    for x in (90, 143):
        facet(d, [(x - 3, 128), (x + 3, 128), (x + 4, 137), (x - 4, 137)], GOLD[4], IRON[0])
        d.line([(x - 3, 126), (x + 3, 126)], fill=IRON[0], width=2)
        d.line([(x, 130), (x, 135)], fill="#ffffff")
    return house


def shop():
    house = Image.open(ART / "cottage.png").convert("RGBA").transpose(Image.FLIP_LEFT_RIGHT)
    house = new_roof(house, lambda x: 112 if 115 < x < 220 else 125, 0.27, 0.62, 0.8)
    sign(house, 84, 96, lambda d, x, y: (carrot(d, x - 3, y - 4), cabbage(d, x + 6, y + 2, small=True)))
    return house


def smithy():
    house = Image.open(ART / "barn.png").convert("RGBA")
    house = new_roof(house, lambda x: 100, 0.62, 0.32, 0.72)
    d = ImageDraw.Draw(house)
    # The hay makes room for the forge.
    facet(d, [(40, 92), (154, 92), (154, 164), (40, 164)], "#241820", "#19131d")
    rng = Random(5)
    for row in range(9):
        y = 93 + row * 8
        for x in range(41 - (row % 2) * 7, 154, 14):
            box = (max(41, x), y, min(153, x + 12), y + 6)
            if box[2] - box[0] > 1:
                d.rectangle(box, fill=rng.choice(("#33242c", "#3b2a31", "#2e2029")))
    for radius, colour in ((46, (120, 44, 24, 60)), (34, (190, 76, 30, 70)), (22, (255, 140, 50, 80))):
        glow = Image.new("RGBA", house.size)
        ImageDraw.Draw(glow).ellipse((82 - radius, 128 - radius * 0.8, 82 + radius, 128 + radius * 0.8), fill=colour)
        inside = Image.new("L", house.size)
        ImageDraw.Draw(inside).rectangle((41, 93, 153, 163), fill=255)
        glow.putalpha(ImageChops.darker(glow.getchannel("A"), inside.point(lambda v: 255 if v else 0)))
        house.alpha_composite(glow)
    d = ImageDraw.Draw(house)
    facet(d, [(54, 164), (54, 134), (60, 127), (104, 127), (110, 134), (110, 164)], STONE[2])
    facet(d, [(66, 127), (72, 98), (92, 98), (98, 127)], STONE[1])
    for x, y, w in ((56, 137, 12), (97, 137, 11), (56, 146, 9), (100, 146, 8), (56, 155, 13), (96, 155, 12), (74, 101, 9),
                    (84, 108, 7), (72, 115, 9)):
        d.rectangle((x, y, x + w, y + 6), fill=STONE[3], outline=STONE[1])
        d.line([(x + 1, y + 1), (x + w - 2, y + 1)], fill=STONE[4])
    facet(d, [(70, 162), (70, 141), (76, 135), (88, 135), (94, 141), (94, 162)], "#3a1418", INK)
    facet(d, [(72, 162), (74, 150), (78, 154), (81, 140), (85, 152), (89, 146), (92, 162)], "#e2602c", "#a63a24")
    d.polygon([(76, 162), (78, 155), (82, 148), (85, 157), (88, 154), (89, 162)], fill="#ffb546")
    d.polygon([(80, 162), (82, 155), (85, 162)], fill="#fff0b0")
    # Tongs, a horseshoe, and a barrel of water.
    for x in (122, 130):
        d.line([(x, 100), (x + 2, 124)], fill=IRON[2], width=2)
    d.arc((138, 102, 149, 116), 150, 30, fill=IRON[3], width=3)
    facet(d, [(124, 163), (121, 150), (124, 138), (146, 138), (149, 150), (146, 163)], OAK[1])
    d.ellipse((124, 134, 146, 142), fill="#28778d", outline=OAK[0])
    for y in (146, 157):
        d.line([(122, y), (148, y)], fill=IRON[1], width=2)
    d.line([(130, 144), (130, 162)], fill=OAK[2])
    d.line([(139, 144), (139, 162)], fill=OAK[2])
    d.rectangle((40, 90, 154, 93), fill=OAK[1])
    d.line([(40, 90), (154, 90)], fill=OAK[3])
    sign(house, 102, 58, hammer)
    return house


# --- In the street --------------------------------------------------------------------------------

def board():
    im, d = canvas(64, 72)
    timber(d, 8, 12, 8, 59)
    timber(d, 48, 12, 8, 59)
    facet(d, [(3, 20), (60, 20), (60, 52), (3, 52)], OAK[1])
    for y in (28, 36, 44):
        d.line([(4, y), (59, y)], fill=OAK[0])
    grain(im, (4, 21, 59, 51), (OAK[0], OAK[2]), 60, 8)
    facet(d, [(0, 19), (8, 9), (56, 9), (63, 19)], RUST[1])
    d.line([(8, 11), (55, 11)], fill=RUST[3], width=2)
    for x, y, w, h, colour in ((8, 24, 14, 17, CLOTH[4]), (25, 23, 17, 13, "#fff4d8"), (45, 26, 11, 15, CLOTH[3]),
                               (27, 39, 14, 10, CLOTH[4])):
        d.rectangle((x, y, x + w, y + h), fill=colour, outline=OAK[0])
        for line in range(y + 3, y + h - 1, 3):
            d.line([(x + 2, line), (x + w - 3 - line % 4, line)], fill=CLOTH[1])
        d.point((x + w // 2, y + 1), RUST[2])
    return im


def signpost():
    im, d = canvas(60, 72)
    timber(d, 26, 8, 8, 63)
    facet(d, [(12, 14), (48, 12), (56, 20), (48, 28), (12, 29)], OAK[2])
    d.line([(14, 16), (47, 14), (53, 20)], fill=OAK[4])
    facet(d, [(48, 34), (14, 33), (5, 40), (14, 47), (48, 48)], OAK[2])
    d.line([(47, 36), (15, 35), (9, 40)], fill=OAK[4])
    grain(im, (14, 16, 46, 46), (OAK[1], OAK[3]), 34, 4)
    for x, y in ((18, 20), (25, 19), (32, 20), (39, 19), (18, 40), (25, 41), (32, 40), (39, 41)):
        d.line([(x, y), (x + 4, y)], fill=OAK[0], width=2)
    for x, y, tip in ((22, 70, -5), (36, 70, 5), (30, 71, 8)):
        d.line([(x, y), (x + tip, y - 7)], fill=HERB[2], width=2)
        d.point((x + tip, y - 8), HERB[4])
    return im


def lamp():
    im, d = canvas(36, 100)
    d.ellipse((9, 91, 26, 99), fill=STONE[1], outline=INK)
    d.ellipse((11, 91, 24, 96), fill=STONE[3])
    facet(d, [(15, 94), (16, 34), (20, 34), (21, 94)], IRON[1])
    d.line([(17, 35), (17, 92)], fill=IRON[3])
    for y in (46, 84):
        d.rectangle((14, y, 22, y + 3), fill=IRON[2], outline=INK)
    glow = Image.new("RGBA", im.size)
    ImageDraw.Draw(glow).ellipse((2, 6, 34, 40), fill=(255, 220, 130, 40))
    im.alpha_composite(glow)
    d = ImageDraw.Draw(im)
    facet(d, [(11, 14), (25, 14), (23, 33), (13, 33)], GOLD[3])
    d.polygon([(13, 16), (19, 16), (18, 31), (14, 31)], fill=GOLD[4])
    d.ellipse((15, 20, 20, 28), fill="#fffbe0")
    d.line([(18, 14), (18, 33)], fill=IRON[1])
    facet(d, [(8, 14), (14, 7), (22, 7), (28, 14)], IRON[1])
    d.line([(12, 11), (15, 8), (20, 8)], fill=IRON[3])
    d.ellipse((16, 3, 20, 7), fill=IRON[2], outline=INK)
    d.rectangle((12, 33, 24, 35), fill=IRON[0])
    return im


if __name__ == "__main__":
    faces = [portrait(name) for name in ("ben", "marta", "iwan", "grete", "lo", "tobias", "aas", "quill", "wick")]
    generate_missing((*faces, marta, iwan, grete, lo, tobias, aas, quill, wick, cat, inn, shop, smithy, board, signpost, lamp))
