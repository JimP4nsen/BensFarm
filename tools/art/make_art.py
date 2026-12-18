"""Generate terrain, fences, lily pads, and launcher art with Pillow.

    python tools/art/make_art.py [--output-dir DIR] [name ...]
"""
import argparse
import random
from io import BytesIO
from pathlib import Path

from PIL import Image, ImageDraw

ART = Path(__file__).resolve().parents[2] / "godot" / "art"
PREVIEWS = ART.parents[1] / "build" / "art-preview"
T = 16
GRASS = "#86a046"
WOOD = "#906039"
WOOD_DARK = "#513a2a"


def generate_missing(pictures):
    parser = argparse.ArgumentParser(description="Generate preview PNGs without replacing existing files.")
    parser.add_argument("--output-dir", type=Path, default=PREVIEWS, help="PNG destination (default: build/art-preview)")
    parser.add_argument("names", nargs="*", help="sprite names without .png (default: all)")
    args = parser.parse_args()
    unknown = set(args.names) - {picture.__name__ for picture in pictures}
    if unknown:
        parser.error("unknown: " + ", ".join(sorted(unknown)))

    try:
        output_dir = args.output_dir.resolve()
        project_dir = ART.parent.resolve()
    except (OSError, RuntimeError) as error:
        parser.error(f"cannot resolve preview destination: {error}")
    if output_dir == project_dir or project_dir in output_dir.parents:
        parser.error("preview output must be outside the Godot project")

    output_dir.mkdir(parents=True, exist_ok=True)
    for picture in pictures:
        name = picture.__name__
        if args.names and name not in args.names:
            continue
        path = output_dir / f"{name}.png"
        if path.exists():
            print(f"kept {path.name}")
            continue
        png = BytesIO()
        picture().save(png, format="PNG")
        try:
            with path.open("xb") as file:
                file.write(png.getbuffer())
        except FileExistsError:
            print(f"kept {path.name}")
        else:
            print(f"created {path.name}")


def canvas(width, height):
    image = Image.new("RGBA", (width, height))
    return image, ImageDraw.Draw(image)


def tiles():
    """Columns are terrain types in MapView. Rows are their four variants."""
    size = 2 * T
    materials = (
        (GRASS, ("#82993f", "#91a648", "#a0ae4f", "#758d40")),
        ("#d5a159", ("#dba95e", "#c89250", "#e7b66b", "#bd9052")),
        ("#87543d", ("#925b41", "#9d684a", "#784834", "#714434")),
        ("#24647a", ("#286e84", "#28778d", "#21596f", "#2f7b8d")),
        ("#d6b38a", ("#ecc99c", "#be9874", "#e2bd91", "#d0a67d")),
        ("#a14431", ("#ca6039", "#873c32", "#bc6039", "#9a3e32")),
        (WOOD, ("#a17548", "#745038", "#b57f51", "#835636")),
    )
    image, _ = canvas(7 * size, 4 * size)
    for variant in range(4):
        rng = random.Random(170 + variant)
        for column, (base, palette) in enumerate(materials):
            tile = Image.new("RGBA", (size, size), base)
            d = ImageDraw.Draw(tile)
            for _ in range(18):
                x, y = rng.randrange(1, size-2), rng.randrange(1, size-2)
                width = rng.randrange(2, 9)
                color = rng.choice(palette)
                d.polygon([(x-2, y), (x, y-2), (x+width-2, y-2), (x+width, y),
                           (x+width-3, y+1), (x+1, y+2)], color)
                if column == 0 and rng.random() < 0.30:
                    d.line([(x, y), (x+1, y+2), (x+2, y-2)], "#a2b050")
                elif column == 1 and rng.random() < 0.35:
                    d.point([(x, y), (x+2, y-3)], "#efb96c")
            if column == 2:
                for y in (6, 21):
                    d.line((0, y, 31, y), "#704332")
                    d.line((1, y + 1, 29, y + 1), "#9c6547")
                    d.point([(2, y-1), (10, y+2), (17, y-2), (25, y+1)], "#b67d55")
            elif column == 3:
                for x, y, width in ((3, 5+variant, 6), (19, 16+variant, 10), (6+variant, 26, 5)):
                    d.line((x, y, x + width, y), "#3c93a2")
                    d.line((x+1, y+1, x+width+2, y+1), "#2c788c")
            elif column == 4:
                d.line((0, 0, 0, 31), WOOD_DARK, 4)
            elif column == 5:
                for y in (8, 20, 30):
                    d.line((0, y, 31, y), "#71392e", 2)
            elif column == 6:
                d.rectangle((3, 0, 28, 31), "#5e382d", outline=WOOD_DARK, width=2)
                d.rectangle((22, 16, 23, 17), "#e7b463")
            image.paste(tile, (column * size, variant * size))
    return image



def edges():
    """Fringes, convex corners, and occasional shoreline stones, rotated by column."""
    image, _ = canvas(4 * T, 6 * T)
    for row in range(3):
        edge, d = canvas(T, T)
        rng = random.Random(42)
        for x in range(T):
            depth = rng.choice((2, 2, 3, 3, 4))
            if row == 0:
                d.line((x, 0, x, depth), GRASS)
                d.point((x, depth), rng.choice(("#9aa84b", "#a2aa53", "#a99c52")))
            elif row == 1:
                d.line((x, 0, x, depth + 1), "#35879a")
                d.line((x, 0, x, depth - 1), "#646e57")
                d.point((x, 0), rng.choice(("#a09b69", "#b3a373", "#818751")))
            else:
                d.line((x, 0, x, depth - 1), "#786f51")
                d.point((x, depth - 1), rng.choice((GRASS, "#aab454", "#9da84b")))
        for side in range(4):
            region = edge.rotate(-90 * side)
            image.paste(region, (side * T, row * T))
    for row in (3, 4):
        corner, d = canvas(T, T)
        for y, width in enumerate((10, 9, 7, 6, 5, 4, 3, 3, 2, 1)):
            d.line((0, y, width - 1, y), GRASS)
            d.point((width, y), "#8f9b51" if row == 3 else "#817751")
        for side in range(4):
            image.paste(corner.rotate(-90 * side), (side * T, row * T))
    stone, d = canvas(T, T)
    d.polygon([(2, 0), (12, 0), (14, 3), (12, 6), (7, 7), (2, 5), (1, 2)],
              "#80796a", outline="#55594d")
    d.polygon([(3, 1), (10, 0), (12, 2), (10, 4), (5, 4), (2, 2)], "#b9a98c")
    d.line((2, 4, 5, 5), "#8a974f")
    for side in range(4):
        image.paste(stone.rotate(-90 * side), (side * T, 5 * T))
    return image


def fence():
    """One 32 × 48 frame per north, east, south, west connection mask."""
    image, _ = canvas(32 * 16, 48)
    for mask in range(16):
        tile, d = canvas(32, 48)
        d.ellipse((6, 28, 26, 47), "#687446")
        for bit, box in ((1, (12, 0, 21, 33)), (2, (16, 23, 31, 32)),
                         (4, (12, 32, 21, 47)), (8, (0, 23, 17, 32))):
            if mask & bit:
                x, y, right, bottom = box
                d.rectangle(box, WOOD)
                if bit in (2, 8):
                    d.line((x, y, right, y), "#e7b76c", 2)
                    d.line((x, bottom-1, right, bottom-1), "#735039", 2)
                    d.line((x+1, y+4, right-1, y+4), "#a87343")
                else:
                    d.line((x, y, x, bottom), "#c89658", 2)
                    d.line((right, y, right, bottom), WOOD_DARK, 2)
        d.polygon([(10, 42), (10, 18), (16, 11), (20, 13), (23, 19),
                   (23, 40), (20, 44), (12, 44)], "#b68048", outline=WOOD_DARK, width=2)
        d.polygon([(14, 17), (16, 14), (20, 17), (17, 20), (12, 20)], "#ebba74")
        d.line([(12, 40), (12, 23), (14, 21)], "#e1a95e", 2)
        d.line([(19, 23), (20, 31), (20, 41)], "#8e5c38", 2)
        d.line([(16, 32), (15, 35), (16, 41)], "#9c683f")
        d.point([(15, 22), (17, 34), (13, 30)], "#f2c389")
        d.ellipse((14, 23, 18, 27), "#695448", outline="#604432")
        d.line((15, 24, 16, 24), "#d8bd93")
        d.point((18, 28), "#6f513b")
        image.paste(tile, (mask * 32, 0))
    return image


LEAF = "#5f8a3a"
LEAF_LIGHT = "#8db552"
LEAF_DARK = "#3d5f2c"
BARK = "#6e4a2c"
BRAMBLE = "#7a3f3a"


def _leaves(d, rng, box, count):
    """Round tufts of leaves inside box, dark ones first, so the light ones sit on top."""
    left, top, right, bottom = box
    for colour, size in ((LEAF_DARK, 7), (LEAF, 6), (LEAF_LIGHT, 3)):
        for _ in range(count):
            x = rng.randint(left, right)
            y = rng.randint(top, bottom)
            r = rng.randint(size - 2, size)
            d.ellipse((x - r, y - r, x + r, y + r), colour)


def hedge():
    """The fence on the pond side, five 32 × 48 frames like fence.png, feet at the bottom:
    broken, broken with living wood planted along it, the hedge it grows into, the little gate cut into
    it (walkable, a vertical line of the fence seen from above), and Lunch's spoon (feet at 16, 44)."""
    rng = random.Random(5)
    image, _ = canvas(32 * 5, 48)
    frames = []

    # 0 and 1: a post snapped off, a rail fallen across, brambles holding the rest up.
    for planted in (False, True):
        tile, d = canvas(32, 48)
        d.ellipse((4, 34, 28, 47), "#687446")
        d.polygon([(11, 45), (11, 36), (13, 33), (15, 36), (17, 32), (20, 35), (21, 45)], "#9c683f",
                  outline=WOOD_DARK, width=2)
        d.line([(13, 43), (13, 37)], "#e1a95e", 1)
        d.line([(4, 22), (28, 40)], WOOD_DARK, 6)
        d.line([(5, 21), (27, 38)], WOOD, 3)
        d.line([(6, 20), (26, 37)], "#e7b76c", 1)
        d.line([(24, 8), (19, 30)], WOOD_DARK, 5)
        d.line([(24, 9), (19, 29)], "#a87343", 2)
        for _ in range(9):
            x, y = rng.randint(3, 28), rng.randint(16, 44)
            d.arc((x - 5, y - 4, x + 5, y + 4), rng.randint(0, 180), rng.randint(200, 340), BRAMBLE, 1)
            d.point((x, y - 3), "#c86a52")
        if planted:
            for x, lean in ((8, -2), (16, 1), (24, -1)):
                d.line([(x, 45), (x + lean, 24)], BARK, 3)
                d.line([(x + 1, 45), (x + lean + 1, 26)], "#a2794c", 1)
                d.ellipse((x + lean - 3, 19, x + lean + 3, 25), LEAF_LIGHT, outline=LEAF_DARK)
                d.point((x + lean + 2, 32), LEAF_LIGHT)
                d.point((x - 1, 38), LEAF_LIGHT)
        frames.append(tile)

    # 2: the hedge. Stems of living wood, a dense crown, rounded at the top.
    tile, d = canvas(32, 48)
    d.ellipse((3, 36, 29, 47), "#4f5e35")
    for x in (10, 16, 22):
        d.line([(x, 46), (x + rng.randint(-3, 3), 14)], BARK, 3)
    _leaves(d, rng, (8, 12, 24, 40), 14)
    d.line([(10, 45), (12, 38)], "#a2794c", 2)
    d.line([(21, 46), (20, 39)], BARK, 3)
    d.point([(12, 18), (20, 24), (14, 31)], "#d9e88e")
    frames.append(tile)

    # 3: the gate. A post of living wood at the north end, the little gate swung open towards the pond.
    tile, d = canvas(32, 48)
    g = 14  # down into its own tile: the hedge above covers the top of the frame
    d.ellipse((8, 18 + g, 24, 26 + g), "#4f5e35")
    d.rectangle((13, 4 + g, 18, 23 + g), BARK, outline=WOOD_DARK)
    d.line([(14, 6 + g), (14, 21 + g)], "#a2794c", 1)
    _leaves(d, rng, (12, 4 + g, 19, 9 + g), 3)
    for y in (12, 18):
        d.rectangle((18, y + g, 31, y + 3 + g), WOOD, outline=WOOD_DARK)
        d.line([(19, y + g), (30, y + g)], "#e7b76c", 1)
    d.line([(20, 13 + g), (29, 21 + g)], WOOD_DARK, 2)
    d.rectangle((29, 10 + g, 31, 23 + g), "#a87343", outline=WOOD_DARK)
    frames.append(tile)

    # 4: Lunch's spoon, held upright.
    tile, d = canvas(32, 48)
    d.line([(16, 44), (16, 30)], "#9aa3ab", 2)
    d.ellipse((13, 23, 19, 31), "#c9d2da", outline="#6f7880")
    d.point((15, 25), "#ffffff")
    frames.append(tile)

    for i, frame in enumerate(frames):
        image.paste(frame, (i * 32, 0))
    return image


def pondlife():
    image, d = canvas(32, 32)
    d.arc((1, 11, 30, 28), 5, 170, "#4b99a1")
    d.polygon([(3, 19), (7, 14), (17, 13), (23, 17), (24, 22), (15, 25), (7, 24)],
              "#7d9d49", outline="#3d7246")
    d.line([(6, 19), (12, 16), (20, 17)], "#abba54")
    d.line([(15, 19), (23, 17)], "#4f8246")
    d.ellipse((20, 7, 30, 12), "#9eb14a", outline="#5b8547")
    d.line((25, 10, 29, 9), "#698e43")
    return image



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


PICTURES = [
    tiles, edges, fence, hedge, pondlife,
    icon, icon_foreground, icon_background, icon_monochrome,
]

if __name__ == "__main__":
    generate_missing(PICTURES)
