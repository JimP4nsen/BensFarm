"""Draw the original M2 pixel art with Pillow.

Usage: python tools/art/make_farm_art.py [--output-dir DIR] [sprite ...]
"""

from random import Random

from PIL import Image, ImageDraw

from make_art import ART, generate_missing

INK = "#29212b"
OAK = ("#4b2a25", "#824831", "#ad6741", "#d68f56", "#ffd093")
IRON = ("#343140", "#505565", "#777e89", "#acb4b1", "#d9d9be")
STONE = ("#322c3b", "#494255", "#655c70", "#867a87", "#a99c98")
LIME = ("#253e35", "#3b6039", "#68843d", "#9aa946", "#d4cc64")
HERB = ("#203e36", "#315e43", "#4b814c", "#80a952", "#b9cb66")
RUST = ("#482434", "#833342", "#b64a43", "#e36c51", "#ffae6f")
GOLD = ("#503038", "#8d543c", "#be874a", "#ebba65", "#ffe29a")
CLOTH = ("#40313b", "#7d5153", "#ac7465", "#dcaa81", "#ffe0a6")


def canvas(w, h):
    image = Image.new("RGBA", (w, h))
    return image, ImageDraw.Draw(image)


def facet(d, points, base, edge=INK):
    d.polygon(points, fill=base, outline=edge)


def grain(image, box, palette, count, seed):
    """Add small, irregular pixel clusters within a painted surface."""
    rng = Random(seed)
    d = ImageDraw.Draw(image)
    x0, y0, x1, y1 = box
    for _ in range(count):
        x, y = rng.randrange(x0, x1), rng.randrange(y0, y1)
        if image.getpixel((x, y))[3] == 255:
            colour = rng.choice(palette)
            d.point((x, y), colour)
            if rng.randrange(3) == 0 and image.getpixel((x + 1, y))[3] == 255:
                d.point((x + 1, y), colour)


def leaf(d, start, tip, breadth, palette=HERB):
    x, y = start
    tx, ty = tip
    dx, dy = tx - x, ty - y
    length = max(abs(dx), abs(dy))
    shift = (-dy * breadth / length, dx * breadth / length)
    mid = (x + dx * .52, y + dy * .52)
    left = tuple(round(v + w) for v, w in zip(mid, shift))
    right = tuple(round(v - w) for v, w in zip(mid, shift))
    facet(d, [start, left, tip, right], palette[2], palette[0])
    light = min(left, right, key=lambda p: p[0] + p[1])
    d.polygon([start, light, tip], palette[3])
    d.line([start, (round(x + dx * .75), round(y + dy * .75))], palette[1])
    d.point(tip, palette[3])


def capsicum(d, x, y, size=1):
    points = [(0, 3), (3, 0), (7, 0), (10, 4), (9, 8), (6, 12),
              (0, 15), (-4, 14), (0, 10), (1, 6)]
    def at(a, b):
        return x + round(a * size), y + round(b * size)
    facet(d, [at(a, b) for a, b in points], RUST[2], RUST[0])
    d.polygon([at(2, 1), at(6, 1), at(7, 4), at(5, 9), at(1, 12), at(3, 7)], RUST[3])
    d.line([at(3, 2), at(3, 5)], RUST[4], max(1, round(size)))
    d.line([at(5, 1), at(5, -2), at(8, -4)], HERB[1], max(1, round(2 * size)))
    d.point(at(7, -3), HERB[3])


def carrot(d, x, y):
    facet(d, [(x-5,y), (x,y-2), (x+5,y), (x+5,y+5), (x+1,y+11),
              (x-7,y+16), (x-9,y+15), (x-6,y+9)], "#dc703a", "#632e32")
    d.polygon([(x-4,y+1), (x,y-1), (x+2,y+2), (x-1,y+8), (x-7,y+14)], "#f19a49")
    d.line([(x-4,y+2),(x,y+1)], "#ffd278")
    for a,b in [(-5,5),(0,5),(-4,10)]:
        d.line([(x+a,y+b),(x+a+2,y+b+1)], "#af4933")
    leaf(d,(x,y),(x+8,y-7),2)
    leaf(d,(x,y),(x+4,y-10),2)
    leaf(d,(x,y),(x-4,y-7),2)


def cabbage(d, x, y, small=False):
    if small:
        leaf(d,(x,y+5),(x-9,y-4),4)
        leaf(d,(x,y+5),(x+9,y-6),4,LIME)
        leaf(d,(x,y+5),(x,y-9),4,LIME)
        return
    facet(d, [(x-13,y+1),(x-12,y-5),(x-8,y-9),(x+1,y-11),(x+8,y-9),
              (x+12,y-4),(x+13,y+4),(x+8,y+8),(x,y+11),(x-8,y+8)], HERB[1])
    for dx,dy,w,palette in [(-11,-3,4,HERB),(9,-5,5,HERB),(12,1,4,HERB),
                            (-7,-8,4,LIME),(4,-9,4,LIME),(2,-6,5,LIME)]:
        leaf(d,(x,y+7),(x+dx,y+dy),w,palette)
    d.line([(x-4,y-3),(x-2,y-5),(x+1,y-5)], LIME[4])
    d.line([(x+3,y+6),(x+7,y+4),(x+9,y+1)], HERB[2])


def crops():
    sheet, _ = canvas(128, 108)
    for row in range(3):
        for stage in range(4):
            im, d = canvas(32, 36)
            if stage == 0:
                for x,y in [(8,25),(16,22),(23,26),(12,30),(20,30)]:
                    facet(d,[(x-3,y+1),(x-1,y-1),(x+2,y-1),(x+3,y+1),(x+1,y+2)], OAK[1], OAK[0])
                    d.point((x,y), ["#e6a95c","#d7c68c","#f2bb91"][row])
            elif stage == 1:
                for x,y in [(13,28),(22,25)]:
                    d.line([(x,y+2),(x,y-4)],HERB[1],2)
                    palette = [HERB,LIME,HERB][row]
                    leaf(d,(x,y-2),(x-5,y-7),2,palette)
                    leaf(d,(x,y-4),(x+4,y-9),2,palette)
            elif row == 0:
                if stage == 3:
                    for x, y in [(21, 21), (11, 24)]:
                        facet(d, [(x-5,y+1),(x-3,y-1),(x+3,y-1),(x+5,y+1),(x+4,y+5),
                                  (x+1,y+8),(x-2,y+9),(x-4,y+6)], "#e67b38", "#6a3328")
                        d.polygon([(x-4,y+1),(x+1,y),(x+2,y+3),(x-1,y+7),(x-3,y+6)], "#ffa84c")
                        d.line([(x-3,y+1),(x,y+1)], "#ffcf74")
                        d.line([(x+2,y+3),(x+4,y+2)], "#ab4c31")
                        d.point((x-2,y+5), "#c85c32")
                        for dx, dy in [(-8,-8),(-4,-14),(1,-16),(5,-12),(8,-8)]:
                            leaf(d, (x,y), (x+dx,y+dy), 2)
                        d.line([(x-2,y-1),(x+2,y-1)], HERB[3])
                else:
                    for x,y,size in [(10,28,3),(21,26,4)]:
                        for dx,dy in [(-size-2,-size-4),(-2,-size*2),(3,-size*2-2),(size+2,-size-4)]:
                            leaf(d,(x,y),(x+dx,y+dy),2)
            elif row == 1:
                cabbage(d,16,22,small=stage == 2)
            else:
                d.line([(16,32),(17,22),(15,12 if stage == 3 else 18)],HERB[0],3)
                d.line([(16,31),(16,21),(15,13 if stage == 3 else 19)],HERB[2])
                for x,y,tx,ty in [(16,28,6,22),(16,24,26,17),(16,21,5,15),(16,18,23,11)]:
                    leaf(d,(x,y),(tx,ty + (3 if stage == 2 else 0)),3)
                if stage == 3:
                    leaf(d,(15,18),(11,8),3)
                    capsicum(d,8,19,.65)
                    capsicum(d,21,20,.62)
                    capsicum(d,15,12,.55)
                else:
                    d.line([(23,20),(25,20),(24,22)], CLOTH[4])
                    d.point((24,20), GOLD[2])
            sheet.alpha_composite(im,(stage*32,row*36))
    return sheet


def seed_packet(d, row):
    facet(d,[(7,6),(11,4),(24,4),(25,9),(24,12),(27,25),(24,29),(8,29),
             (5,26),(7,13)],CLOTH[2])
    d.polygon([(8,7),(23,7),(22,12),(24,24),(21,26),(8,25),(9,14)],CLOTH[3])
    d.polygon([(8,7),(22,5),(23,8),(20,10),(9,10)],CLOTH[4])
    d.line([(8,11),(13,12),(20,11),(24,11)],RUST[1],2)
    d.line([(11,11),(14,11),(13,15)],RUST[3])
    d.line([(9,25),(13,27),(22,27)],CLOTH[1])
    if row == 0:
        facet(d,[(16,16),(21,18),(18,22),(12,24),(14,20)],"#ea8844",OAK[1])
        d.line([(18,17),(19,14),(22,14)],HERB[1])
    elif row == 1:
        d.ellipse((11,16,21,24),fill=HERB[1],outline=HERB[0])
        leaf(d,(15,22),(17,16),2,LIME)
        d.line([(13,20),(14,18)],LIME[4])
    else:
        d.polygon([(14,17),(21,16),(21,20),(17,24),(12,24),(15,21)],RUST[1])
        d.line([(15,18),(18,17),(18,20),(16,22)],RUST[3])
        d.point((20,15),HERB[1])


def oil_flask(d):
    """Iwan's pepper oil: a round glass flask, the oil glowing amber, a cork and a pepper on a string."""
    GLASS = ("#2c3440", "#4f6470", "#8fb2b4", "#d8f0e4")
    facet(d,[(13,6),(19,6),(19,11),(24,15),(26,21),(24,27),(19,30),(13,30),(8,27),(6,21),(8,15),(13,11)],GLASS[1])
    d.polygon([(9,18),(23,18),(25,22),(23,27),(18,29),(14,29),(9,27),(7,22)],"#d9662c")
    d.polygon([(18,24),(24,22),(23,27),(18,29)],"#a8402a")
    d.polygon([(10,19),(22,19),(23,21),(9,21)],GOLD[4])
    d.polygon([(10,22),(15,22),(14,27),(11,26)],"#ffa64a")
    d.line([(9,16),(8,20),(9,24)],GLASS[3])
    d.point((10,15),GLASS[3])
    d.line([(14,12),(14,9)],GLASS[2])
    facet(d,[(12,2),(20,2),(20,6),(12,6)],OAK[2],OAK[0])
    d.line([(13,3),(18,3)],OAK[4])
    d.line([(19,9),(23,10),(25,12)],CLOTH[3])
    capsicum(d,23,12,0.6)


def items():
    sheet, _ = canvas(320,32)
    for i in range(10):
        im,d = canvas(32,32)
        if i < 3:
            seed_packet(d,i)
        elif i == 3:
            facet(d,[(3,25),(7,17),(11,16),(13,11),(17,13),(20,12),(22,16),(26,19),
                     (29,25),(25,28),(11,29)],OAK[1])
            d.polygon([(6,24),(9,18),(14,18),(15,14),(19,15),(20,18),(25,21),(21,23),(14,23),(10,26)],OAK[2])
            grain(im,(6,17,26,27),(OAK[0],OAK[2],OAK[3]),36,63)
            leaf(d,(17,19),(23,8),3,LIME)
            leaf(d,(16,18),(9,12),2)
            d.line([(10,25),(13,23),(17,24),(19,23)],"#d68c71")
        elif i == 4:
            carrot(d,17,12)
        elif i == 5:
            cabbage(d,16,16)
        elif i == 6:
            capsicum(d,13,9,1.3)
        elif i == 7:
            facet(d,[(3,21),(6,12),(13,6),(22,7),(28,15),(28,23),(22,28),(11,27)],IRON[1])
            d.polygon([(7,12),(13,7),(21,8),(22,13),(15,17),(9,17)],STONE[3])
            d.polygon([(4,22),(11,18),(16,20),(16,25),(11,27)],STONE[2])
            d.polygon([(18,18),(27,15),(27,22),(22,27),(17,25)],IRON[0])
            for x,y in [(11,13),(20,11),(18,19),(8,22),(23,22)]:
                facet(d,[(x-2,y-1),(x+1,y-2),(x+3,y),(x,y+2)],GOLD[2],GOLD[1])
                d.point((x,y-1),GOLD[4])
        elif i == 8:
            oil_flask(d)
        else:
            d.ellipse((5,5,26,27),fill=GOLD[1],outline=GOLD[0])
            d.ellipse((5,4,24,24),fill=GOLD[3],outline=GOLD[0])
            d.ellipse((8,7,21,21),fill=GOLD[2],outline=GOLD[4])
            d.line([(13,17),(14,12),(17,10),(17,14),(14,17)],GOLD[0])
            d.point((16,12),GOLD[4])
            d.line([(11,24),(18,24),(22,22)],GOLD[2])
        sheet.alpha_composite(im,(i*32,0))
    return sheet


def timber(d, x, y, w, h):
    facet(d,[(x,y+1),(x+w-3,y),(x+w-1,y+2),(x+w-1,y+h-2),(x+1,y+h-1)],OAK[2])
    d.line([(x+2,y+2),(x+2,y+h-3)],OAK[3],2)
    d.line([(x+w-3,y+3),(x+w-3,y+h-2)],OAK[1],2)
    for dy in range(5,h-3,13):
        d.line([(x+4,y+dy),(x+3,y+dy+3),(x+4,y+dy+6)],OAK[1])


def wheel(image,x,y):
    # The space between spokes stays transparent.
    tire,d = canvas(31,31)
    d.ellipse((0,0,30,30),fill=OAK[0],outline=INK,width=2)
    d.ellipse((2,2,27,27),fill=OAK[2],outline=OAK[1])
    d.arc((3,3,26,26),180,290,fill=OAK[3],width=2)
    d.ellipse((6,6,24,24),fill=(0,0,0,0),outline=OAK[1])
    for dx,dy in [(0,10),(8,7),(10,0),(7,-8),(0,-10),(-7,-8),(-10,0),(-8,7)]:
        d.line([(15,15),(15+dx,15+dy)],OAK[1],3)
        d.line([(14,14),(14+dx,14+dy)],OAK[3])
    d.ellipse((11,11,19,19),fill=IRON[1],outline=INK)
    d.rectangle((13,13,15,15),fill=IRON[3])
    image.alpha_composite(tire,(x-15,y-15))


def stall():
    im,d = canvas(112,108)
    timber(d,13,23,10,57)
    timber(d,89,22,10,57)
    facet(d,[(8,63),(99,63),(104,70),(101,90),(10,90),(5,84)],OAK[1])
    for y in (70,78,85):
        d.line([(9,y),(100,y)],OAK[0],2)
        d.line([(10,y+2),(98,y+2)],OAK[2])
    grain(im,(10,72,100,88),(OAK[1],OAK[2]),75,18)
    timber(d,13,66,8,26)
    timber(d,84,66,8,26)
    wheel(im,24,92)
    wheel(im,87,92)
    d.rectangle((39,82,72,86),fill=OAK[0],outline=INK)
    facet(d,[(11,57),(92,57),(105,64),(103,71),(5,71),(3,65)],OAK[2])
    d.polygon([(12,58),(90,58),(101,64),(7,64)],OAK[3])
    d.line([(7,65),(101,65)],OAK[4])
    for x in (11,40,69):
        facet(d,[(x,53),(x+25,53),(x+23,63),(x+2,63)],OAK[1])
        d.line([(x+2,58),(x+23,58)],OAK[3],2)
        for a in (4,20):
            d.point((x+a,60),GOLD[4])
    for x,y in [(15,54),(24,53),(31,54)]:
        leaf(d,(x,y),(x-2,y-7),2)
        d.ellipse((x-3,y-2,x+3,y+3),fill="#ed9144",outline=OAK[1])
        d.point((x-1,y),"#ffcc6f")
    for x,y in [(47,51),(57,50)]:
        leaf(d,(x,y+6),(x-6,y-2),3)
        leaf(d,(x,y+6),(x+3,y-5),3,LIME)
    for x,y in [(74,49),(84,47)]:
        capsicum(d,x,y,.55)
    facet(d,[(2,34),(11,13),(18,9),(94,9),(101,14),(110,34),(108,41),(99,44),
             (8,44),(2,40)],RUST[0])
    # Six woven panels taper toward the ridge, then hang in rounded scallops.
    for i in range(6):
        x = 3 + i*18
        top = 14 + i*14
        dye = RUST if i%2 == 0 else CLOTH
        facet(d,[(x,33),(top,12),(top+15,12),(x+18,33),(x+18,39),(x+14,43),
                 (x+5,43),(x+1,40)],dye[2],dye[1])
        d.polygon([(x+3,31),(top+2,13),(top+10,13),(x+12,31)],dye[3])
        d.line([(x+4,30),(x+8,28),(x+13,28)],dye[2])
        d.line([(x+2,35),(x+15,35)],dye[3],2)
        d.line([(x+4,40),(x+13,41)],dye[4])
    d.line([(17,10),(93,10)],OAK[4])
    # The little merchant's sign carries a sprouting seed.
    facet(d,[(94,39),(103,41),(104,52),(99,56),(92,52),(92,41)],HERB[1])
    d.line([(95,43),(100,43),(101,51),(97,53)],HERB[3])
    d.line([(97,51),(97,47),(99,46)],GOLD[4])
    return im


def anvil():
    im,d = canvas(64,56)
    facet(d,[(23,30),(37,27),(48,32),(48,49),(44,54),(19,55),(14,51),(15,35)],OAK[1])
    d.polygon([(16,35),(24,31),(38,31),(45,35),(40,40),(20,40)],OAK[3])
    d.line([(20,36),(25,34),(36,34),(39,36),(36,38),(25,38)],OAK[1])
    for x,y,length in [(17,39,10),(21,42,10),(25,40,11),(31,42,11),(38,40,11),(45,37,11)]:
        d.line([(x,y),(x-1,y+length-3),(x+1,y+length)],OAK[0])
        d.line([(x+1,y+1),(x+2,y+length-1)],OAK[2])
    d.line([(16,47),(22,50),(42,49),(47,46)],IRON[0],3)
    d.point((23,49),IRON[3])
    facet(d,[(4,17),(16,13),(22,11),(55,12),(59,16),(57,25),(43,25),(39,29),
             (44,35),(40,38),(23,38),(19,35),(24,30),(22,24),(12,23),(5,20)],IRON[1])
    d.polygon([(5,17),(23,12),(54,13),(57,16),(50,20),(22,20),(10,19)],IRON[3])
    d.polygon([(22,21),(42,21),(38,25),(35,31),(38,35),(25,35),(27,29)],IRON[2])
    d.line([(23,14),(50,14),(54,15)],IRON[4])
    d.line([(41,23),(55,22)],IRON[0],2)
    d.line([(25,36),(37,36)],IRON[3])
    # Hammer across the face.
    d.line([(30,14),(50,7)],OAK[0],5)
    d.line([(32,12),(49,6)],OAK[3],2)
    facet(d,[(22,6),(29,3),(34,5),(37,12),(31,16),(25,14)],IRON[2])
    d.polygon([(23,7),(29,4),(33,6),(27,9)],IRON[3])
    d.line([(27,10),(30,14),(34,12)],IRON[0],2)
    return im


def brick(d, pts, palette, seed):
    rng = Random(seed)
    base = palette[rng.choice((1,2,2,3))]
    facet(d,pts,base,palette[0])
    a,b = pts[:2]
    d.line([(a[0]+1,a[1]+1),(b[0]-1,b[1]+1)],palette[3])
    if b[0]-a[0] > 4:
        d.point((a[0]+2,a[1]+1),palette[4])


def door():
    sheet,_ = canvas(128,80)
    for state in range(2):
        im,d = canvas(64,80)
        facet(d,[(3,78),(5,32),(9,21),(17,13),(26,8),(38,8),(47,12),(54,19),
                 (60,30),(61,78)],STONE[0])
        inner = [(13,77),(13,32),(17,25),(23,19),(31,16),(39,17),(46,23),(50,31),(51,77)]
        facet(d,inner,"#201723","#19131d")
        if state == 0:
            skin,sd = canvas(64,80)
            sd.polygon(inner,OAK[1])
            for x in (16,23,30,37,44):
                sd.rectangle((x,17,x+5,77),fill=OAK[2])
                sd.line([(x,18),(x,75)],OAK[0])
                sd.line([(x+1,23),(x+1,70)],OAK[3])
            grain(skin,(16,24,50,77),(OAK[1],OAK[2],OAK[3]),86,17)
            mask = Image.new("L", im.size)
            ImageDraw.Draw(mask).polygon(inner,fill=255)
            im.paste(skin,mask=mask)
            for y in (32,60):
                facet(d,[(14,y),(18,y-2),(47,y),(49,y+4),(45,y+6),(14,y+4)],IRON[1])
                d.line([(16,y),(20,y-1),(45,y+1)],IRON[2])
                for x in (19,30,43):
                    d.point((x,y+2),IRON[4])
            d.ellipse((36,43,44,51),fill=GOLD[1],outline=INK)
            d.arc((37,45,43,51),180,350,fill=GOLD[4])
            d.point((40,46),INK)
        else:
            d.polygon([(14,33),(21,24),(25,23),(25,66),(16,77),(14,77)],"#382a36")
            for y in (35,46,57):
                d.line([(15,y),(24,y-6)],STONE[1])
            for i,y in enumerate((55,61,68,76)):
                a = 28-3*i
                b = 36+4*i
                facet(d,[(a,y-4),(b-1,y-4),(b,y),(a-2,y)],["#494052","#625363","#756675","#938079"][i],STONE[0])
                d.line([(a,y-4),(b-1,y-4)],["#5f4b51","#8c6558","#b78967","#bc9579"][i])
            d.rectangle((31,37,35,48),fill=GOLD[0])
            d.rectangle((32,40,34,45),fill=GOLD[4])
            d.point((33,38),GOLD[2])
        for i,pts in enumerate([
            [(6,32),(12,32),(13,43),(4,44)],[(5,45),(12,44),(12,56),(4,57)],
            [(5,58),(12,57),(12,69),(4,69)],[(4,70),(12,70),(15,77),(4,78)],
            [(51,32),(58,31),(60,44),(51,43)],[(52,44),(60,45),(60,57),(52,56)],
            [(52,57),(60,58),(61,70),(52,69)],[(52,70),(61,71),(61,78),(49,77)],
            [(7,30),(12,22),(18,25),(13,32)],[(13,21),(19,15),(25,20),(19,25)],
            [(20,15),(26,11),(30,17),(25,20)],[(27,10),(36,9),(39,16),(31,16)],
            [(37,10),(46,13),(44,20),(39,17)],[(47,14),(54,20),(49,26),(45,20)],
            [(55,21),(59,30),(52,32),(49,26)]
        ]):
            brick(d,pts,STONE,i+10)
        d.line([(6,62),(9,60),(11,60)],"#74775d")
        d.line([(54,72),(57,73),(59,72)],"#74775d")
        sheet.alpha_composite(im,(state*64,0))
    return sheet


def chest():
    sheet,_ = canvas(112,52)
    for state in range(2):
        im,d = canvas(56,52)
        if state == 0:
            facet(d,[(4,29),(7,19),(15,13),(36,11),(47,14),(52,22),(52,32),(7,34)],OAK[1])
            d.polygon([(8,21),(15,14),(36,12),(46,15),(48,20),(21,23)],OAK[3])
            d.polygon([(10,24),(22,24),(50,21),(51,28),(12,32)],OAK[2])
            for x in (12,40):
                facet(d,[(x,18),(x+4,15),(x+8,15),(x+7,20),(x+5,25),(x+5,33),
                         (x,34)],IRON[2])
                d.line([(x+1,21),(x+3,18),(x+7,16)],IRON[4])
        else:
            facet(d,[(8,26),(9,10),(16,5),(44,4),(51,8),(51,26),(45,33),(10,34)],OAK[0])
            facet(d,[(13,24),(13,12),(18,8),(43,7),(48,11),(48,24)],OAK[1])
            d.line([(16,12),(43,10),(46,12)],OAK[3])
            d.line([(16,18),(46,16)],OAK[0])
            d.polygon([(9,28),(48,23),(51,29),(44,36),(10,35)],"#1f1923")
            for x,y in [(16,26),(23,27),(29,24),(36,25),(43,24)]:
                d.ellipse((x,y,x+7,y+4),fill=GOLD[2],outline=GOLD[0])
                d.line([(x+2,y+1),(x+5,y+1)],GOLD[4])
        facet(d,[(5,31),(12,34),(51,28),(51,45),(45,49),(13,51),(5,47)],OAK[1])
        d.polygon([(12,35),(50,30),(49,43),(45,46),(13,49)],OAK[2])
        d.line([(13,42),(49,37)],OAK[0])
        d.line([(14,43),(46,39)],OAK[3])
        d.line([(13,35),(48,30)],OAK[4])
        for x,y in [(14,34),(41,30)]:
            facet(d,[(x,y),(x+5,y-1),(x+5,y+15),(x,y+16)],IRON[1])
            d.line([(x+1,y+1),(x+1,y+13)],IRON[3])
            d.point((x+3,y+11),IRON[4])
        facet(d,[(26,32),(32,31),(34,34),(33,39),(26,41),(24,37)],GOLD[2])
        d.line([(26,34),(31,33)],GOLD[4])
        d.line([(29,35),(29,37)],GOLD[0],2)
        sheet.alpha_composite(im,(state*56,0))
    return sheet

def rope():
    im,d = canvas(64,140)
    d.polygon([(26,0),(39,0),(53,123),(58,129),(50,135),(14,135),(6,130),(13,124)],
              (220,175,114,27))
    d.polygon([(29,0),(35,0),(44,126),(49,130),(43,133),(20,133),(14,130),(20,125)],
              (249,213,151,31))
    d.line([(16,134),(27,136),(43,135),(50,133)],(240,191,126,37))
    d.line([(32,0),(32,69),(33,99),(31,119),(33,128)],RUST[0],6)
    d.line([(31,0),(31,69),(32,99),(30,119),(32,127)],RUST[2],4)
    for y in range(1,124,4):
        x = 31 if y < 72 or y > 105 else 32
        d.line([(x-2,y+2),(x+1,y)],RUST[3])
        d.point((x-2,y+1),RUST[4])
    d.ellipse((26,113,37,120),fill=RUST[1],outline=RUST[0])
    d.arc((26,113,37,119),180,335,fill=RUST[4])
    d.line([(30,118),(29,124),(27,126)],RUST[0],3)
    d.line([(29,119),(28,125)],RUST[2])
    for x,y in [(19,54),(41,101),(23,94),(40,62),(17,117),(49,120)]:
        d.point((x,y),(248,214,158,105))
    return im


def well_broken():
    # Keep the original framing and every stone, post and bearing from the repaired well.
    well = Image.open(ART / "well.png").convert("RGBA")
    broken = well.copy()
    # Replace the hanging end with samples from beside it inside the shaft.
    for y in range(43, 64):
        for x in range(57, 65):
            broken.putpixel((x, y), well.getpixel((x + 8, y)))

    d = ImageDraw.Draw(broken)
    d.line([(60, 40), (58, 44), (57, 45)], "#7d241b", 2)
    d.line([(61, 41), (61, 45), (63, 47)], "#b43821", 2)
    d.line([(59, 41), (59, 43), (58, 44)], "#ee6a32")
    d.line([(62, 42), (63, 44)], "#ff9550")

    boards, d = canvas(*well.size)
    facet(d, [(24,58),(29,54),(37,55),(45,57),(52,56),(62,59),(88,62),(93,61),(99,64),
              (95,68),(90,69),(90,71),(83,71),(38,64),(31,64),(30,62),(25,62)],
          "#a66b42", "#4b2d26")
    d.polygon([(27,57),(30,55),(37,56),(45,58),(52,57),(65,60),(88,63),(93,62),
               (97,64),(91,66),(83,66),(40,60)], "#d59b60")
    d.line([(27,59),(35,59),(42,61),(56,62),(62,64),(87,68)], "#75482f")
    d.line([(38,57),(45,59),(53,59),(66,62),(81,64)], "#edbb82")
    grain(boards, (28, 57, 95, 69), ("#9f663f", "#c48a57", "#d9a367"), 34, 214)

    facet(d, [(26,57),(28,54),(37,53),(41,52),(57,50),(77,46),(90,46),(93,44),(99,45),
              (97,49),(99,50),(95,54),(87,54),(70,56),(61,56),(47,59),(35,60),(31,62),
              (27,61)], "#a06940", "#4b2d26")
    d.polygon([(28,55),(39,54),(58,51),(78,47),(90,47),(94,45),(97,46),(95,49),
               (79,52),(57,54),(41,57),(30,58)], "#d09b64")
    d.line([(31,55),(47,53),(57,53),(75,49),(88,48),(94,46)], "#f0bf89")
    d.line([(34,59),(46,58),(55,56),(64,56),(73,54),(89,52),(94,52)], "#75482f")
    d.line([(55,54),(59,52),(65,52),(67,53),(63,54),(60,54)], "#95613e")
    d.point((62, 53), "#5b392c")
    grain(boards, (28, 49, 96, 60), ("#a47146", "#bf8b58", "#ddaa72"), 32, 215)
    for x, y in [(32, 57), (92, 49), (32, 61), (92, 66)]:
        d.rectangle((x, y, x + 2, y + 2), fill="#5b4235")
        d.point((x, y), "#c0aa8c")
        d.point((x + 1, y + 1), "#777074")

    broken.alpha_composite(boards)
    broken.putalpha(well.getchannel("A"))
    return broken


def winch_shaft():
    im,d = canvas(248,380)
    d.rounded_rectangle((1,1,246,378),radius=6,fill="#211a29",outline="#59434a",width=2)
    d.polygon([(38,6),(206,6),(222,374),(25,374)],"#272030")
    d.polygon([(88,7),(157,7),(175,376),(70,376)],"#2e2634")
    # Soft, broken silhouettes of old courses behind the bucket.
    for y in range(18,373,30):
        d.line([(46,y),(196,y),(202,y+3)],"#373039",2)
        for x in range(62 + (y//30%2)*18,195,36):
            d.line([(x,y),(x-2,y+28)],"#352d3a",2)
    for y in range(18,367,28):
        for side in (0,1):
            offset = (y//28*11 + side*8)%9
            edge = 41 + offset
            pts = [(3,y),(edge-4,y),(edge,y+5),(edge-2,y+25),(8,y+28),(3,y+24)]
            if side:
                pts = [(247-x,py) for x,py in pts[::-1]]
            brick(d,pts,STONE,y+side)
            x = 14 if side == 0 else 222
            d.line([(x,y+10),(x+8,y+10),(x+11,y+12)],STONE[1])
            d.point((x+4,y+17),STONE[3])
    grain(im,(9,22,32,370),(STONE[1],STONE[2],STONE[3]),120,80)
    grain(im,(216,16,242,370),(STONE[0],STONE[1],STONE[2]),120,81)
    facet(d,[(59,6),(180,6),(188,12),(183,23),(62,23),(57,17)],OAK[1])
    d.line([(62,9),(175,9),(181,12)],OAK[3],2)
    for x in range(101,148,5):
        d.line([(x,7),(x+4,19)],RUST[0],5)
        d.line([(x-1,8),(x+3,18)],RUST[3],2)
    d.rectangle((64,12,73,18),fill=IRON[0],outline=OAK[0])
    d.rectangle((169,12,178,18),fill=IRON[0],outline=OAK[0])
    d.point((68,14),IRON[3])
    d.point((173,14),IRON[3])
    return im


def winch_bucket():
    im,d = canvas(56,48)
    facet(d,[(2,13),(9,8),(46,8),(53,13),(48,42),(40,46),(15,46),(8,42)],OAK[1])
    d.ellipse((2,7,53,22),fill=OAK[0],outline=INK,width=2)
    d.polygon([(5,20),(17,23),(50,19),(47,40),(39,44),(15,44),(10,40)],OAK[2])
    for x,y,w in [(7,10,13),(17,6,16),(33,8,15),(23,11,15)]:
        brick(d,[(x,y+5),(x+4,y),(x+w-3,y),(x+w,y+4),(x+w-2,y+9),(x+3,y+10)],STONE,x+23)
    for x in (11,20,30,39,47):
        d.line([(x,23),(x-1 if x>35 else x+1,41)],OAK[1],2)
    d.line([(6,23),(17,26),(39,26),(50,22)],IRON[0],5)
    d.line([(8,22),(17,24),(36,24),(48,22)],IRON[3],2)
    d.line([(10,37),(20,40),(39,40),(47,37)],IRON[0],4)
    d.line([(13,37),(23,39),(37,38)],IRON[2])
    for x,y in [(13,24),(26,25),(44,23),(21,39),(40,38)]:
        d.point((x,y),IRON[4])
    for x,y in [(5,16),(50,16)]:
        d.line([(27,1),(x,y)],RUST[0],4)
        d.line([(27,2),(x,y-1)],RUST[3],2)
        d.point((x,y),GOLD[3])
    return im


if __name__ == "__main__":
    generate_missing((crops, items, stall, anvil, door, chest, rope, well_broken, winch_shaft, winch_bucket))
