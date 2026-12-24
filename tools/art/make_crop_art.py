"""Draw the seasonal crops, their seed bags and jars, and the bell by the field, with Pillow.

Usage: python tools/art/make_crop_art.py [--output-dir DIR] [sprite ...]
Sprites: crops_seasons, produce, bell. The young plants, the seed bags and the jars reuse the sheets in godot/art.
"""

from PIL import Image, ImageDraw

from make_art import ART, generate_missing

INK = "#29212b"
GREEN = ("#24462f", "#3c7a35", "#63a33d", "#a5cf52")
# In the order of Crop in core/farm.h, from the radish on.
NAMES = ("radish", "peas", "strawberry", "tomato", "cucumber", "corn", "beetroot", "leek", "pumpkin")


def canvas(w, h):
    image = Image.new("RGBA", (w, h))
    return image, ImageDraw.Draw(image)


def ball(d, x, y, rx, ry, dark, base, light):
    if rx < 2.5:  # too small for an outline
        d.ellipse((x - rx, y - ry, x + rx, y + ry), fill=base)
        return
    d.ellipse((x - rx, y - ry, x + rx, y + ry), fill=dark, outline=INK)
    d.ellipse((x - rx + 1, y - ry + 1, x + rx - 2, y + ry - 2), fill=base)
    if rx > 2:
        d.ellipse((x - rx * .55, y - ry * .6, x - rx * .05, y - ry * .1), fill=light)


def leaves(d, x, y, size=1.0, count=5):
    """A tuft that grows up from x, y."""
    for i in range(count):
        side = (i - (count - 1) / 2) / max(1, (count - 1) / 2)
        tip = (x + side * 9 * size, y - (11 - abs(side) * 4) * size)
        mid = (x + side * 5 * size, y - 6 * size)
        d.polygon([(x, y), (mid[0] - 2 * size, mid[1]), tip, (mid[0] + 2 * size, mid[1] + 1)],
                  fill=GREEN[1 + i % 2], outline=GREEN[0])
        d.line([(x, y), tip], fill=GREEN[3])


def fruit(d, name, x, y, s=1.0):
    """The crop itself, its middle at x, y; about 20 pixels high at s = 1."""
    if name == "radish":
        leaves(d, x, y - 2 * s, s, 4)
        ball(d, x, y + 3 * s, 6 * s, 6 * s, "#8a1f45", "#d43a63", "#f59ab0")
        d.polygon([(x - 2, y + 8 * s), (x + 2, y + 8 * s), (x, y + 12 * s)], fill="#f6e3dc")
    elif name == "peas":
        d.polygon([(x - 12 * s, y - 4 * s), (x - 5 * s, y - 7 * s), (x + 9 * s, y), (x + 12 * s, y + 6 * s), (x + 2 * s, y + 7 * s),
                   (x - 8 * s, y + 3 * s)], fill=GREEN[1], outline=INK)
        for i in range(4):
            ball(d, x + (-7 + i * 5) * s, y + (-2 + i * 2) * s, 3 * s, 3 * s, GREEN[1], "#8ccb4a", "#d5ef8e")
    elif name == "strawberry":
        d.polygon([(x - 8 * s, y - 4 * s), (x + 8 * s, y - 4 * s), (x + 6 * s, y + 4 * s), (x, y + 11 * s), (x - 6 * s, y + 4 * s)],
                  fill="#d92f38", outline=INK)
        d.line([(x - 6 * s, y - 1), (x - 4 * s, y + 4 * s)], fill="#f47a6c", width=max(1, round(2 * s)))
        for dx, dy in ((-3, 0), (3, 0), (0, 4), (4, 4), (-3, 6), (0, -2)):
            d.point((round(x + dx * s), round(y + dy * s)), fill="#ffd977")
        d.polygon([(x - 9 * s, y - 5 * s), (x, y - 9 * s), (x + 9 * s, y - 5 * s), (x + 3 * s, y - 2 * s), (x, y), (x - 3 * s, y - 2 * s)],
                  fill=GREEN[2], outline=GREEN[0])
    elif name == "tomato":
        ball(d, x, y + 1, 9 * s, 8 * s, "#9c2526", "#e04a30", "#ff9d74")
        d.polygon([(x - 6 * s, y - 6 * s), (x, y - 5 * s), (x + 6 * s, y - 6 * s), (x + 2 * s, y - 3 * s), (x, y), (x - 2 * s, y - 3 * s)],
                  fill=GREEN[1], outline=GREEN[0])
    elif name == "cucumber":
        d.line([(x - 8 * s, y + 7 * s), (x + 8 * s, y - 7 * s)], fill=INK, width=max(3, round(10 * s)))
        d.line([(x - 8 * s, y + 7 * s), (x + 8 * s, y - 7 * s)], fill="#3f8a3b", width=max(2, round(8 * s)))
        d.line([(x - 8 * s, y + 5 * s), (x + 6 * s, y - 7 * s)], fill="#85c455", width=max(1, round(2 * s)))
        d.line([(x + 9 * s, y - 8 * s), (x + 12 * s, y - 11 * s)], fill="#c9b04b", width=max(1, round(2 * s)))
    elif name == "corn":
        d.ellipse((x - 5 * s, y - 12 * s, x + 5 * s, y + 9 * s), fill="#e9b832", outline=INK)
        for row in range(-9, 7, 3):
            for col in (-2, 1):
                d.point((round(x + col * s), round(y + row * s)), fill="#fff0a0")
                d.point((round(x + (col + 1) * s), round(y + (row + 1) * s)), fill="#b9801f")
        for side in (-1, 1):
            d.polygon([(x, y + 12 * s), (x + side * 9 * s, y - 2 * s), (x + side * 2 * s, y + 3 * s)], fill=GREEN[2], outline=GREEN[0])
    elif name == "beetroot":
        leaves(d, x, y - 3 * s, s, 3)
        d.line([(x, y - 3 * s), (x, y - 11 * s)], fill="#c23a6a")
        ball(d, x, y + 3 * s, 7 * s, 6 * s, "#471632", "#80264f", "#bd5a83")
        d.line([(x, y + 9 * s), (x + 1, y + 12 * s)], fill="#80264f")
    elif name == "leek":
        d.polygon([(x - 3 * s, y + 11 * s), (x + 3 * s, y + 11 * s), (x + 3 * s, y - 2 * s), (x - 3 * s, y - 2 * s)], fill="#f0f0d2", outline=INK)
        d.line([(x, y + 9 * s), (x, y)], fill="#cfd8a0")
        for side in (-1, 0, 1):
            d.polygon([(x - 3 * s, y - 1), (x + 3 * s, y - 1), (x + side * 9 * s, y - 12 * s)], fill=GREEN[1 + (side + 1) % 2], outline=GREEN[0])
    elif name == "pumpkin":
        for dx, rx in ((-6, 5), (6, 5), (0, 6)):
            ball(d, x + dx * s, y + 2 * s, rx * s, 8 * s, "#a34a1c", "#e6812a", "#ffc063")
        d.line([(x, y - 6 * s), (x + 2 * s, y - 10 * s)], fill=GREEN[0], width=max(2, round(3 * s)))


def crops_seasons():
    old = Image.open(ART / "crops.png").convert("RGBA")
    out, _ = canvas(128, 36 * len(NAMES))
    for row, name in enumerate(NAMES):
        young = row % 3
        for col in range(3):
            out.paste(old.crop((col * 32, young * 36, col * 32 + 32, young * 36 + 36)), (col * 32, row * 36))
        frame, d = canvas(32, 36)
        if name in ("radish", "beetroot", "leek"):  # they stick out of the ground
            fruit(d, name, 16, 23, 1.0)
        elif name == "pumpkin":
            leaves(d, 16, 24, 1.3, 5)
            fruit(d, name, 16, 25, .95)
        elif name == "corn":
            d.line([(16, 35), (16, 4)], fill=GREEN[1], width=3)
            for side, y in ((-1, 26), (1, 21), (-1, 14), (1, 9)):
                d.polygon([(16, y + 4), (16 + side * 8, y - 5), (16 + side * 13, y + 2)], fill=GREEN[2], outline=GREEN[0])
            fruit(d, name, 13, 19, .6)
            fruit(d, name, 20, 13, .55)
        else:  # fruits on the half grown pepper or cabbage bush
            bush = 1 if name == "strawberry" else 2
            frame.alpha_composite(old.crop((64, bush * 36, 96, bush * 36 + 36)))
            for x, y in ((9, 23), (17, 17), (23, 25)):
                fruit(d, name, x, y, .45)
        out.paste(frame, (96, row * 36))
    return out


def produce():
    """Nine seed bags, nine crops, two jars: the order of Item in core/farm.h from RadishSeed on."""
    items = Image.open(ART / "items.png").convert("RGBA")
    jars = Image.open(ART / "preserves.png").convert("RGBA")
    out, _ = canvas(32 * 20, 32)
    for i, name in enumerate(NAMES):
        bag = items.crop((32, 0, 64, 32))
        d = ImageDraw.Draw(bag)
        d.rectangle((11, 17, 21, 27), fill="#f3e3bd", outline="#7a5436")
        fruit(d, name, 16, 22, .42)
        out.paste(bag, (i * 32, 0))
        icon, d = canvas(32, 32)
        fruit(d, name, 16, 16, 1.15)
        out.paste(icon, ((9 + i) * 32, 0))
    for i, name in enumerate(("strawberry", "cucumber")):
        jar = jars.crop((i * 32, 0, i * 32 + 32, 32))
        d = ImageDraw.Draw(jar)
        d.rectangle((10, 17, 21, 27), fill="#f3e3bd", outline="#7a5436")
        fruit(d, name, 16, 22, .42)
        out.paste(jar, ((18 + i) * 32, 0))
    return out


def bell():
    image, d = canvas(48, 72)
    for x in (7, 36):
        d.rectangle((x, 14, x + 5, 70), fill="#824831", outline=INK)
        d.line([(x + 1, 16), (x + 1, 68)], fill="#ad6741")
    d.polygon([(2, 16), (24, 3), (46, 16), (43, 19), (24, 9), (5, 19)], fill="#ad6741", outline=INK)
    d.line([(6, 15), (24, 5)], fill="#d68f56")
    d.rectangle((10, 18, 38, 22), fill="#824831", outline=INK)
    d.polygon([(20, 24), (28, 24), (31, 34), (35, 41), (13, 41), (17, 34)], fill="#be874a", outline=INK)
    d.line([(20, 27), (18, 36)], fill="#ffe29a", width=2)
    d.ellipse((21, 40, 27, 46), fill="#8d543c", outline=INK)
    d.line([(24, 46), (24, 58)], fill="#d9c39a")
    return image


if __name__ == "__main__":
    generate_missing((crops_seasons, produce, bell))
