"""Generate the deeper cellar atlases from the original masonry and new pixel-art paving."""

import argparse
from pathlib import Path
from random import Random

from PIL import Image, ImageDraw


ART = Path(__file__).resolve().parents[2] / "godot" / "art"
SIZE = 32
THEMES = {
    # Name: midtone of the masonry, paving colour.
    "slate": ((53, 65, 77), (53, 66, 75)),
    "moss": ((65, 68, 51), (65, 68, 50)),
    "sandstone": ((82, 63, 54), (76, 59, 49)),
    "rootbed": ((72, 49, 51), (65, 44, 44)),
}


def shade(colour, amount):
    return tuple(max(0, min(255, channel + amount)) for channel in colour)


def masonry(colour, tile):
    """Keep the original hand-drawn stonework and use its value range in a new palette."""
    out = Image.new("RGB", tile.size)
    out.putdata([
        shade(colour, (r * 2 + g * 5 + b) // 8 - 52)
        for r, g, b in tile.getdata()
    ])
    return out


def slabs(colour, rng, courses):
    floor = Image.new("RGB", (SIZE, SIZE), shade(colour, -13))
    for top, height, widths in courses:
        draw = ImageDraw.Draw(floor)
        for left, right in zip(widths, widths[1:]):
            right -= 2
            bottom = top + height - 2
            tone = shade(colour, rng.randint(-4, 5))
            draw.polygon(
                [(left + 1, top), (right - 1, top), (right, top + 1),
                 (right, bottom - 1), (right - 1, bottom),
                 (left + 1, bottom), (left, bottom - 1), (left, top + 1)],
                fill=tone,
            )
            draw.line((left + 1, top, right - 1, top), shade(tone, 8))
            draw.line((left + 1, bottom, right - 1, bottom), shade(tone, -8))
            for _ in range((right - left) * height // 12):
                x = rng.randint(left + 1, right - 1)
                y = rng.randint(top + 1, bottom - 1)
                draw.line((x, y, min(right - 1, x + rng.randrange(3)), y),
                          shade(tone, rng.choice((-5, -3, 3, 5))))
    return floor


def paving(theme, colour, tile, variant, rng):
    if theme == "slate":
        split = (6, 9, 11, 8)[variant]
        floor = slabs(colour, rng, [(0, 8, (0, 16, 32)), (8, 8, (0, split, split + 16, 32)),
                                    (16, 8, (0, 16, 32)), (24, 8, (0, split, split + 16, 32))])
        draw = ImageDraw.Draw(floor)
        for y in (5, 14, 21):
            x = rng.randrange(2, 22)
            draw.line((x, y, x + rng.randrange(3, 8), y), (65, 82, 88))
        return floor
    if theme == "sandstone":
        split = (14, 19, 17, 12)[variant]
        floor = slabs(colour, rng, [(0, 16, (0, split, 32)), (16, 16, (0, 31 - split, 32))])
        draw = ImageDraw.Draw(floor)
        x = rng.randrange(4, split - 1)
        draw.line([(x, 14), (x + 1, 11), (x - 1, 9), (x - 1, 7)], shade(colour, -12))
        return floor
    if theme == "moss":
        floor = masonry(colour, tile)
        draw = ImageDraw.Draw(floor)
        for _ in range(7):
            x, y = rng.randrange(2, 29), rng.randrange(2, 29)
            for _ in range(rng.randrange(9, 20)):
                dx, dy = rng.randint(-3, 3), rng.randint(-2, 2)
                draw.point((x + dx, y + dy), rng.choice(((61, 70, 46), (73, 82, 50), (79, 87, 54))))
        return floor

    floor = masonry(colour, tile)
    draw = ImageDraw.Draw(floor)
    for _ in range(90):
        x, y = rng.randrange(SIZE), rng.randrange(SIZE)
        draw.point((x, y), shade(floor.getpixel((x, y)), rng.choice((-6, -4, 4, 7))))
    if variant in (0, 2):
        root = [(3, 25), (7, 21), (11, 20), (17, 14), (24, 13), (28, 8)]
        if variant == 2:
            root = [(y, x) for x, y in root]
        draw.line([(x, y + 1) for x, y in root], (46, 31, 32), width=3)
        draw.line(root, (85, 59, 47), width=2)
        draw.line(root[1:-1], (100, 71, 53))
        x, y = root[3]
        draw.line([(x, y), (x - 2, y - 5), (x - 5, y - 7)], (88, 59, 46))
    return floor


def atlas(source, theme, stone, floor_colour):
    image = Image.new("RGB", source.size)
    for row in range(4):
        y = row * SIZE
        rng = Random(458 + row)
        original_floor = source.crop((0, y, SIZE, y + SIZE))
        floor = paving(theme, floor_colour, original_floor, row, rng)
        image.paste(floor, (0, y))
        for column in (1, 2):
            x = column * SIZE
            tile = source.crop((x, y, x + SIZE, y + SIZE))
            image.paste(masonry(stone, tile), (x, y))
        # Preserve the spawn hole's original silhouette and blend its lip into the new surface.
        gate = source.crop((3 * SIZE, y, 4 * SIZE, y + SIZE))
        ink = masonry(floor_colour, gate)
        mask = gate.convert("L").point(lambda value: max(0, min(255, (52 - value) * 10)))
        image.paste(Image.composite(ink, floor, mask), (3 * SIZE, y))
    return image


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", nargs="?", type=Path, default=ART)
    output = parser.parse_args().output
    output.mkdir(parents=True, exist_ok=True)
    source = Image.open(ART / "cellar.png").convert("RGB")
    for theme, (stone, floor) in THEMES.items():
        atlas(source, theme, stone, floor).save(output / f"cellar_{theme}.png")
