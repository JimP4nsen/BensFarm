"""Draw wall-facing furniture and floor decorations for the house and cellars."""

from random import Random

from make_art import generate_missing
from make_farm_art import GOLD, HERB, INK, IRON, OAK, RUST, STONE, canvas, facet, grain, leaf, timber


def _jar(d, x, y, w, h, palette):
    facet(d, [(x + 3, y), (x + w - 4, y), (x + w - 2, y + 3), (x + w - 1, y + h - 4),
              (x + w - 4, y + h - 1), (x + 3, y + h - 1), (x, y + h - 4), (x + 1, y + 4)],
          palette[2])
    d.line([(x + 3, y + 4), (x + 2, y + h - 5), (x + 4, y + h - 3)], palette[3])
    d.line([(x + w - 3, y + 5), (x + w - 3, y + h - 4), (x + w - 5, y + h - 2)], palette[1])
    d.rectangle((x + 2, y, x + w - 3, y + 3), fill=palette[1], outline=INK)
    d.line([(x + 3, y + 1), (x + w - 4, y + 1)], palette[3])


def shelf(supplies=False):
    """A cellar shelf viewed square on. The boards follow the brick courses."""
    im, d = canvas(96, 80)
    d.rectangle((11, 12, 84, 70), fill="#302430", outline=INK)
    for y in (16, 29, 42, 55, 68):
        d.line([(12, y), (83, y)], "#49302a", width=2)
    grain(im, (13, 16, 82, 70), ("#49302a", "#3b2a2a", "#553729"), 140, 27)
    if supplies:
        _crate(d, 17, 22, 27, 19)
        _jar(d, 59, 17, 15, 24, IRON)
        _cask(d, 21, 47, 21, 23)
        _cask(d, 49, 50, 23, 20)
    else:
        _jar(d, 18, 19, 17, 22, GOLD)
        _jar(d, 37, 26, 12, 15, RUST)
        _jar(d, 65, 20, 13, 21, HERB)
        facet(d, [(52, 57), (58, 52), (70, 52), (75, 58), (78, 66), (74, 70),
                  (52, 70), (49, 66)], "#947959")
        d.line([(56, 55), (54, 59), (53, 65), (57, 67)], "#c1a17a", width=2)
        d.line([(58, 53), (70, 53)], "#544133", width=2)
        d.line([(68, 56), (71, 62), (69, 66)], "#715241")
        d.ellipse((18, 61, 43, 69), outline=OAK[1], width=3)
        d.arc((20, 62, 41, 66), 180, 350, fill=GOLD[2])
    for x in (11, 78):
        timber(d, x, 12, 7, 67)
    for y in (6, 40, 69):
        facet(d, [(12, y), (83, y), (88, y + 4), (88, y + 10), (7, y + 10),
                  (7, y + 4)], OAK[2])
        d.line([(9, y + 4), (86, y + 4)], OAK[3])
        d.line([(9, y + 8), (86, y + 8)], OAK[1])
        grain(im, (12, y + 5, 85, y + 8), (OAK[1], OAK[2], OAK[3]), 40, y)
        for x in (14, 81):
            d.point((x, y + 6), "#51414a")
    return im


def _crate(d, x, y, w, h):
    d.rectangle((x, y, x + w - 1, y + h - 1), fill=OAK[2], outline=INK)
    d.line((x + 2, y + 2, x + w - 3, y + 2), OAK[3])
    d.line((x + 2, y + h - 4, x + w - 3, y + h - 4), OAK[1])
    for plank in range(x + 5, x + w - 3, 5):
        d.line((plank, y + 4, plank, y + h - 3), OAK[1])
    d.line((x + 2, y + h - 4, x + w - 3, y + 4), OAK[3], width=2)


def _cask(d, x, y, w, h):
    facet(d, [(x + 3, y), (x + w - 4, y), (x + w - 1, y + 7),
              (x + w - 1, y + h - 6), (x + w - 4, y + h - 1),
              (x + 3, y + h - 1), (x, y + h - 6), (x, y + 7)], OAK[2])
    d.line((x + 5, y + 2, x + 3, y + 8, x + 3, y + h - 5), OAK[3])
    d.line((x + w - 6, y + 2, x + w - 4, y + 8, x + w - 4, y + h - 5), OAK[1])
    for strap in (y + 6, y + h - 6):
        d.line((x + 1, strap, x + w - 2, strap), IRON[0], width=3)
        d.line((x + 2, strap - 1, x + w - 3, strap - 1), IRON[2])


def _landscape():
    im, d = canvas(40, 56)
    d.rectangle((3, 10, 36, 36), fill="#533423", outline=INK)
    d.rectangle((5, 11, 34, 33), fill=OAK[3])
    d.rectangle((7, 13, 32, 31), fill=OAK[1])
    d.rectangle((9, 15, 30, 29), fill="#809d9e")
    d.polygon([(9, 24), (15, 19), (20, 23), (25, 18), (30, 23), (30, 29), (9, 29)], "#53695c")
    d.polygon([(9, 27), (15, 23), (20, 27), (26, 24), (30, 26), (30, 29), (9, 29)], "#8f9458")
    d.line([(25, 27), (21, 28), (20, 29)], "#d2bd85")
    d.rectangle((13, 25, 16, 28), fill="#cfa979")
    d.line([(12, 25), (14, 23), (17, 25)], "#824833")
    d.line([(10, 16), (12, 16)], "#c5c6a9")
    return im


def _pan_rack():
    im, d = canvas(48, 56)
    d.rectangle((3, 12, 44, 21), fill=OAK[2], outline=OAK[0])
    d.line([(4, 13), (43, 13)], OAK[3])
    d.line([(5, 18), (42, 18)], OAK[1])
    for x in (8, 24, 39):
        d.line([(x, 16), (x, 26)], IRON[0], width=2)
        d.point((x, 17), GOLD[3])
    d.ellipse((2, 24, 16, 38), fill=IRON[1], outline=INK, width=2)
    d.arc((5, 27, 13, 35), 185, 348, fill=IRON[2], width=2)
    d.ellipse((15, 26, 32, 42), fill="#ab673f", outline="#573338", width=2)
    d.ellipse((19, 30, 29, 39), fill="#734839", outline="#cd9060")
    d.line([(39, 23), (38, 41)], GOLD[1], width=3)
    d.ellipse((34, 36, 42, 47), fill=OAK[3], outline=OAK[1])
    d.line([(37, 39), (36, 43)], GOLD[3])
    return im


def _side_cabinet():
    im, d = canvas(36, 76)
    # This view shows the short end and the narrow top. Its long edge follows the side wall.
    facet(d, [(2, 9), (24, 9), (27, 12), (27, 68), (24, 73), (2, 73)], OAK[1])
    facet(d, [(23, 12), (31, 16), (31, 64), (24, 69), (24, 16)], OAK[2])
    facet(d, [(2, 8), (23, 8), (27, 13), (27, 60), (23, 65), (2, 65)], "#a9754d")
    d.line([(5, 11), (22, 11), (24, 15), (24, 60), (21, 62), (5, 62)], OAK[3])
    for x in (6, 13, 20):
        d.line([(x, 14), (x, 60)], "#82513a")
    grain(im, (4, 15, 23, 60), ("#9f6b46", "#b98454", "#c38d5e"), 90, 8)
    d.line([(29, 22), (29, 61)], "#c08855")
    for y in (28, 51):
        d.line([(28, y), (31, y - 2)], GOLD[0], width=2)
        d.point((30, y - 1), GOLD[3])
    facet(d, [(4, 66), (26, 66), (23, 72), (4, 72)], OAK[0])
    return im


def _fern():
    im, d = canvas(32, 48)
    _jar(d, 7, 32, 19, 15, RUST)
    for end, width in [((3, 14), 3), ((7, 6), 3), ((15, 3), 3), ((24, 8), 3), ((29, 17), 3),
                       ((29, 25), 3), ((3, 23), 3)]:
        leaf(d, (16, 34), end, width)
    return im


def _stool():
    im, d = canvas(36, 38)
    for x in (8, 24):
        timber(d, x, 16, 5, 22)
    d.line([(10, 28), (26, 28)], OAK[0], width=3)
    d.ellipse((2, 5, 33, 25), fill=OAK[1], outline=INK)
    d.ellipse((2, 3, 33, 20), fill=OAK[2], outline=OAK[0])
    d.arc((4, 5, 31, 18), 193, 340, fill=OAK[3], width=2)
    grain(im, (7, 7, 29, 16), (OAK[1], OAK[3]), 29, 38)
    return im


def _rug():
    im, d = canvas(148, 88)
    for x in range(10, 140, 3):
        length = 4 + x % 4
        d.line([(x, 7), (x, 7 - length)], "#b79869")
        d.line([(x, 80), (x, 80 + length)], "#c8a572")
    d.rectangle((3, 7, 144, 81), fill="#416364", outline="#3d363c", width=2)
    d.rectangle((6, 10, 141, 78), outline="#c08f61", width=2)
    d.rectangle((10, 14, 137, 74), outline="#77918a")
    d.rectangle((15, 18, 132, 70), outline="#365256", width=2)
    for x in range(26, 132, 24):
        for y in range(26, 72, 18):
            d.polygon([(x - 6, y), (x, y - 4), (x + 6, y), (x, y + 4)], "#56767a")
            d.line([(x - 2, y), (x + 2, y)], "#b18f65")
    rng = Random(23)
    for y in range(9, 81, 2):
        for x in range(6 + y % 3, 141, 4):
            if rng.randrange(5) == 0:
                d.point((x, y), "#79857b")
    return im


def house_furniture():
    im, _ = canvas(192, 168)
    for picture, at in [(_landscape(), (0, 0)), (_pan_rack(), (40, 0)), (_side_cabinet(), (88, 0)),
                        (_fern(), (124, 0)), (_stool(), (156, 0)), (_rug(), (0, 80))]:
        im.paste(picture, at)
    return im


def _chains():
    im, d = canvas(40, 68)
    for x in (8, 27):
        d.rectangle((x - 3, 35, x + 3, 41), fill=IRON[0], outline=INK)
        d.point((x, 37), IRON[2])
        for i in range(3 if x == 8 else 4):
            y = 39 + i * 4
            shaft = x + i // 2
            d.ellipse((shaft - 2, y, shaft + 3, y + 7), outline=INK, width=2)
            d.line([(shaft - 1, y + 2), (shaft - 1, y + 4)], IRON[2])
        d.arc((shaft - 5, y + 5, shaft + 8, y + 13), 15, 326, fill=INK, width=3)
        d.arc((shaft - 4, y + 5, shaft + 7, y + 12), 30, 264, fill=IRON[2], width=1)
    return im


def _grate():
    im, d = canvas(46, 68)
    facet(d, [(5, 64), (5, 48), (9, 40), (15, 36), (30, 36), (37, 41), (40, 48), (40, 64)], STONE[2])
    facet(d, [(10, 62), (10, 49), (13, 44), (18, 41), (28, 41), (34, 46), (35, 62)], "#201b27")
    for x, top in [(13, 48), (19, 43), (25, 42), (31, 46)]:
        d.line([(x, top), (x, 61)], IRON[1], width=3)
        d.line([(x - 1, top + 1), (x - 1, 60)], IRON[2])
    d.rectangle((11, 53, 34, 56), fill=IRON[0])
    for x in (13, 19, 25, 31):
        d.point((x, 54), IRON[2])
    d.rectangle((3, 62, 42, 66), fill=STONE[1], outline=INK)
    d.line([(4, 62), (41, 62)], STONE[3])
    return im


def _side_shelf(supplies=False):
    im, d = canvas(40, 76)
    # End-on storage fixed to the side wall. The two shelves recede along the vertical run.
    facet(d, [(2, 9), (21, 9), (24, 16), (24, 69), (21, 74), (2, 74)], "#55392f")
    if supplies:
        _crate(d, 8, 24, 17, 14)
        _cask(d, 9, 48, 16, 20)
    else:
        for y in (19, 49):
            _jar(d, 11, y, 14, 18, GOLD if y == 19 else HERB)
    for y in (14, 42, 69):
        facet(d, [(2, y - 6), (19, y - 6), (28, y), (28, y + 4), (2, y + 4)], OAK[1])
        d.line([(3, y + 1), (27, y + 1)], OAK[2])
    timber(d, 25, 16, 6, 60)
    d.line([(4, 17), (4, 66)], OAK[2])
    return im


def cellar_furniture():
    im, _ = canvas(126, 76)
    for picture, at in [(_chains(), (0, 0)), (_grate(), (40, 0)), (_side_shelf(), (86, 0))]:
        im.paste(picture, at)
    return im


def supply_shelf():
    im, _ = canvas(136, 80)
    im.paste(shelf(supplies=True), (0, 0))
    im.paste(_side_shelf(supplies=True), (96, 0))
    return im


if __name__ == "__main__":
    generate_missing((house_furniture, cellar_furniture, shelf, supply_shelf))
