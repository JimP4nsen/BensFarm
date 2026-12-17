"""Draws the placeholder art into godot/art/.  Needs Python with Pillow.

    python tools/art/make_art.py [name ...]      (no name: everything)

Once a picture is replaced by real art, delete its function here, or it will be overwritten.
Sizes and layouts are the contract with the game: see "Art" in README.md.
"""
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw

ART = Path(__file__).resolve().parents[2] / "godot" / "art"
T = 16


def noise(d, x, y, colours, count, seed):
    rnd = random.Random(seed)
    for _ in range(count):
        d.point((x + rnd.randrange(T), y + rnd.randrange(T)), rnd.choice(colours))


def tiles():
    """One row of 16 x 16 tiles; the order is TILES in godot/scripts/map_view.gd."""
    img = Image.new("RGBA", (T * 9, T))
    d = ImageDraw.Draw(img)

    def base(i, colour, specks, count=18):
        d.rectangle((i * T, 0, i * T + T - 1, T - 1), colour)
        noise(d, i * T, 0, specks, count, i)

    base(0, "#4f8a4a", ["#62a058", "#437a42"])           # grass
    base(1, "#b08a5a", ["#c49c68", "#9a7649"])           # path
    base(2, "#6e4a34", ["#7d5740", "#5c3c2a"])           # soil
    for y in (3, 8, 13):
        d.line((2 * T, y, 3 * T - 1, y), "#5c3c2a")
    base(3, "#3a6ea5", ["#3f78b2"])                      # water
    d.line((3 * T + 2, 5, 3 * T + 6, 5), "#7fb2dc")
    d.line((3 * T + 9, 11, 3 * T + 13, 11), "#7fb2dc")
    base(4, "#4f8a4a", ["#62a058", "#437a42"])           # rock on grass
    d.ellipse((4 * T + 2, 4, 4 * T + 13, 14), "#7d8290", "#4a4e5c")
    d.line((4 * T + 5, 6, 4 * T + 8, 6), "#a9aebb")
    base(5, "#4f8a4a", ["#62a058", "#437a42"])           # fence on grass
    for x in (2, 11):
        d.rectangle((5 * T + x, 2, 5 * T + x + 2, 14), "#8a5f3c", "#5a3b28")
    for y in (5, 10):
        d.line((5 * T, y, 6 * T - 1, y), "#a8784c")
    base(6, "#9a7650", ["#8a6846"])                      # wall: weathered boards
    for x in (3, 7, 11, 15):
        d.line((6 * T + x, 0, 6 * T + x, 15), "#6e5238")
    base(7, "#8e4038", ["#a04c40"], 8)                   # roof with missing shingles
    for y in (3, 7, 11, 15):
        d.line((7 * T, y, 8 * T - 1, y), "#662c2c")
    d.rectangle((7 * T + 9, 4, 7 * T + 12, 6), "#3c2424")
    base(8, "#9a7650", ["#8a6846"])                      # door
    d.rectangle((8 * T + 2, 0, 8 * T + 13, 15), "#4e3222", "#2e1c14")
    d.point((8 * T + 11, 8), "#f0c860")
    return img


def tree():
    """24 x 36, stands on the bottom middle."""
    img = Image.new("RGBA", (24, 36))
    d = ImageDraw.Draw(img)
    d.rectangle((10, 24, 14, 35), "#6e4a34", "#3e281e")
    d.ellipse((1, 6, 22, 28), "#2f6238", "#1e4030")
    d.ellipse((4, 1, 19, 18), "#3f7c42", "#1e4030")
    d.ellipse((7, 4, 13, 9), "#5c9c50")
    return img


def player():
    """16 x 24 frames, feet at the bottom middle. Rows: down, up, left, right. Column 0 stands,
    columns 0-3 are the walk."""
    img = Image.new("RGBA", (16 * 4, 24 * 4))
    d = ImageDraw.Draw(img)
    ink, skin, hair, shirt, trousers = "#22182a", "#e8b48c", "#6e3c28", "#b84a3c", "#3c4a78"
    for row in range(4):
        for col in range(4):
            x, y = col * 16, row * 24
            bob = col % 2
            step = {0: 0, 1: 1, 2: 0, 3: -1}[col]
            for leg, lift in ((5, max(0, step)), (8, max(0, -step))):
                d.rectangle((x + leg, y + 18, x + leg + 2, y + 23 - 2 * lift), trousers)
                d.line((x + leg, y + 23 - 2 * lift, x + leg + 2, y + 23 - 2 * lift), ink)
            y -= bob
            d.rectangle((x + 4, y + 11, x + 11, y + 18), shirt, ink)
            for arm in ([3, 12] if row < 2 else [7]):
                d.line((x + arm, y + 12, x + arm, y + 16), skin)
            d.rectangle((x + 3, y + 2, x + 12, y + 10), skin, ink)
            d.rectangle((x + 3, y + 1, x + 12, y + 4), hair)
            if row == 0:
                d.point([(x + 6, y + 7), (x + 9, y + 7)], ink)
            elif row == 1:
                d.rectangle((x + 4, y + 4, x + 11, y + 9), hair)
            elif row == 2:
                d.rectangle((x + 8, y + 4, x + 12, y + 8), hair)
                d.point((x + 5, y + 7), ink)
            else:
                d.rectangle((x + 3, y + 4, x + 7, y + 8), hair)
                d.point((x + 10, y + 7), ink)
    return img


def _sprout(size, margin, background):
    """A sword planted like a sprout."""
    small = Image.new("RGBA", (24, 24))
    d = ImageDraw.Draw(small)
    d.rectangle((11, 3, 12, 15), "#d8dee8")
    d.line((12, 3, 12, 15), "#8f98ac")
    d.rectangle((8, 16, 15, 17), "#f0c860")
    d.rectangle((11, 18, 12, 21), "#6e4a34")
    d.ellipse((4, 8, 10, 12), "#7fc05c")
    d.ellipse((13, 5, 19, 9), "#62a058")
    scale = (size - 2 * margin) // 24
    img = Image.new("RGBA", (size, size), background)
    big = small.resize((24 * scale, 24 * scale), Image.NEAREST)
    at = (size - 24 * scale) // 2
    img.alpha_composite(big, (at, at))
    return img


def icon():
    return _sprout(192, 12, "#2c4438")


def icon_foreground():
    return _sprout(432, 84, (0, 0, 0, 0))


def icon_background():
    return Image.new("RGBA", (432, 432), "#2c4438")


def icon_monochrome():
    alpha = icon_foreground().getchannel("A")
    img = Image.new("RGBA", (432, 432), "white")
    img.putalpha(alpha)
    return img


PICTURES = [tiles, tree, player, icon, icon_foreground, icon_background, icon_monochrome]

if __name__ == "__main__":
    names = sys.argv[1:]
    unknown = set(names) - {p.__name__ for p in PICTURES}
    if unknown:
        sys.exit("unknown: " + ", ".join(sorted(unknown)))
    ART.mkdir(parents=True, exist_ok=True)
    for picture in PICTURES:
        if not names or picture.__name__ in names:
            picture().save(ART / (picture.__name__ + ".png"))
            print(picture.__name__)
