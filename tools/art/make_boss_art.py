"""Draw the fallback Rootmother with Pillow: a cellar basket grown big enough to eat a horse.

    python tools/art/make_boss_art.py [--output-dir DIR] [rootmother]

Five frames of 176 x 136 like every enemy sheet: resting, breathing, winding up (her eyes flare),
shoving (squashed wide, mouth open) and hurt (eyes shut, a little burnt). Her feet are the middle
of the lower edge. The roots that lash are drawn by the game; here are only the short ones she stands on.
"""
import math
from random import Random

from make_art import generate_missing
from make_farm_art import HERB, INK, LIME, OAK, canvas, carrot, grain, leaf

W, H = 176, 136
IDLE, BREATHE, WINDUP, SHOVE, HURT = range(5)
WICKER = ("#3a2219", "#6b4128", "#94603a", "#bd8650", "#e3b47a")
BARK = ("#2e1d17", "#523323", "#7a5434", "#a37a4e")
EMBER = ("#7a1c14", "#d8461c", "#ffb547", "#fff0a8")
PARSNIP = ("#8a7350", "#c9b28a", "#ece0c0")


def foot_root(d, x, y, angle, length, width):
    """A gnarled root she stands on, tapering towards its tip, which curls into the floor."""
    points = []
    for i in range(7):
        t = i / 6
        bend = math.sin(t * 2.2) * 0.35
        points.append((x + math.cos(angle + bend) * length * t, y + math.sin(angle + bend) * length * t * 0.45))
    for i in range(6):
        a, b = points[i], points[i + 1]
        w = max(1, round(width * (1 - i / 6)))
        d.line([a, b], BARK[0], w + 2)
    for i in range(6):
        a, b = points[i], points[i + 1]
        w = max(1, round(width * (1 - i / 6)))
        d.line([a, b], BARK[2], w)
        d.line([(a[0], a[1] - w / 3), (b[0], b[1] - w / 3)], BARK[3], 1)


def basket(image, d, cx, cy, rx, ry, pose):
    """The woven body: rows of wicker over upright stakes, lit from the top left, with an outline."""
    for y in range(int(cy - ry), int(cy + ry) + 1):
        for x in range(int(cx - rx), int(cx + rx) + 1):
            u, v = (x - cx) / rx, (y - cy) / ry
            # Wider at the shoulder than at the foot, like a real basket.
            u *= 1.0 + max(0.0, v) * 0.22
            edge = u * u + v * v
            if edge > 1:
                continue
            if edge > 1 - 3.0 / min(rx, ry):
                image.putpixel((x, y), (0x29, 0x21, 0x2b, 255))
                continue
            row = int((y - cy + ry) // 5)
            stake = int((x - cx + rx + (3 if row % 2 else 0)) // 7)
            over = (row + stake) % 2 == 0
            light = 0.55 - 0.35 * u - 0.35 * v + (0.12 if over else -0.12)
            if (y - cy + ry) % 5 == 0:
                light -= 0.25  # the gap between two rows
            light *= 0.75 if pose == HURT else 1.0
            shade = WICKER[max(0, min(4, int(light * 5)))]
            image.putpixel((x, y), tuple(bytes.fromhex(shade[1:])) + (255,))


def rim(d, cx, y, rx):
    """The braided rim round the top."""
    d.ellipse((cx - rx - 2, y - 9, cx + rx + 2, y + 9), INK)
    d.ellipse((cx - rx, y - 7, cx + rx, y + 7), WICKER[2])
    d.ellipse((cx - rx + 8, y - 4, cx + rx - 8, y + 4), WICKER[0])
    for i in range(0, 2 * rx, 6):
        x = cx - rx + i
        d.line([(x, y + 3), (x + 4, y - 3)], WICKER[4] if i % 12 else WICKER[3], 2)


def mouth(d, cx, cy, pose):
    """A torn hole in the weave: her face. Ember eyes in the dark."""
    open_ = 14 if pose == SHOVE else 8
    hole = [(cx - 22, cy - 6), (cx - 12, cy - 12), (cx - 3, cy - 8), (cx + 6, cy - 13), (cx + 20, cy - 7),
            (cx + 16, cy + 4), (cx + 9, cy + open_), (cx + 2, cy + 6), (cx - 6, cy + open_ + 2), (cx - 14, cy + 4)]
    d.polygon(hole, "#120b10", outline=INK)
    for x in range(cx - 18, cx + 17, 5):  # broken withies hanging into the hole
        d.line([(x, cy - 10 + (x % 3)), (x + 1, cy - 5 + (x % 4))], WICKER[1], 1)
    for side in (-1, 1):
        ex, ey = cx + side * 9, cy - 3
        if pose == HURT:
            d.line([(ex - 4, ey - 2), (ex + 4, ey + 1)], EMBER[1], 2)
            continue
        size = 4 if pose == WINDUP else 3
        if pose == WINDUP:
            d.ellipse((ex - size - 3, ey - size - 3, ex + size + 3, ey + size + 3), EMBER[0])
        d.polygon([(ex - size - 1, ey + side), (ex, ey - size), (ex + size + 1, ey - side), (ex, ey + size - 1)],
                  EMBER[1] if pose != WINDUP else EMBER[2])
        d.point((ex, ey), EMBER[3])
        d.point((ex - side, ey - 1), EMBER[3])


def parsnip(d, x, y, angle, length):
    tip = (x + math.cos(angle) * length, y + math.sin(angle) * length)
    d.line([(x, y), tip], INK, 9)
    d.line([(x, y), tip], PARSNIP[1], 6)
    d.line([(x - 1, y - 1), (tip[0] - 1, tip[1] - 1)], PARSNIP[2], 2)
    d.ellipse((x - 5, y - 5, x + 5, y + 5), PARSNIP[1], outline=INK)
    leaf(d, (round(x), round(y)), (round(x - 6), round(y - 16)), 3)
    leaf(d, (round(x), round(y)), (round(x + 8), round(y - 14)), 3, LIME)


def rootmother():
    sheet, _ = canvas(W * 5, H)
    for pose in range(5):
        frame, d = canvas(W, H)
        cx, ground = W // 2, H - 2
        breath = 2 if pose == BREATHE else 0
        squash = 8 if pose == SHOVE else -4 if pose == WINDUP else 0
        rx, ry = 60 + squash, 38 - squash // 2 + breath
        cy = ground - 8 - ry
        d.ellipse((cx - rx - 8, ground - 12, cx + rx + 8, ground + 1), (18, 12, 16, 110))  # her shadow
        rng = Random(7)
        for side in (-1, 1):  # the short roots she stands on
            for k in range(3):
                angle = (0.25 + k * 0.42) if side > 0 else math.pi - (0.25 + k * 0.42)
                foot_root(d, cx + side * (18 + k * 14), ground - 9, angle, 28 + rng.randrange(10), 10 - 2 * k)
        # Greens and roots above the rim first, so the rim covers their ends.
        top = cy - ry + 6
        for dx, height, palette in [(-40, 26, HERB), (-24, 34, LIME), (-6, 30, HERB), (14, 36, LIME), (34, 28, HERB),
                                    (48, 20, LIME)]:
            sway = 3 if pose == WINDUP else 0
            leaf(d, (cx + dx, top), (cx + dx - 6 + sway, top - height), 5, palette)
            leaf(d, (cx + dx, top), (cx + dx + 9 - sway, top - height + 8), 4, palette)
        parsnip(d, cx - 10, top - 4, -2.1, 22)
        parsnip(d, cx + 22, top - 2, -1.2, 18)
        carrot(d, cx - 30, top - 10)
        carrot(d, cx + 40, top - 8)
        basket(frame, d, cx, cy, rx, ry, pose)
        rim(d, cx, cy - ry + 8, rx - 4)
        grain(frame, (cx - rx, cy - ry + 14, cx + rx, cy + ry), WICKER[1:4], 90, 11)
        mouth(d, cx + 4, cy + 10, pose)
        if pose == HURT:  # scorched where a burning root broke off
            for x, y in [(cx - 30, cy + 22), (cx + 34, cy + 18)]:
                d.ellipse((x - 9, y - 5, x + 9, y + 5), "#1d1214")
                d.point((x, y), EMBER[1])
        sheet.paste(frame, (pose * W, 0))
    return sheet


PICTURES = [rootmother]

if __name__ == "__main__":
    generate_missing(PICTURES)
