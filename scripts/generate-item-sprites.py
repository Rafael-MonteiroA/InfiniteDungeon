"""Draw inventory sprites on a 32 x 32 pixel grid. No external packages needed."""
import json
from pathlib import Path

SIZE = 32


class Sprite:
    def __init__(self):
        self.p = {}

    def dot(self, x, y, color):
        if 0 <= x < SIZE and 0 <= y < SIZE:
            self.p[x, y] = color

    def line(self, a, b, color):
        x, y = a
        tx, ty = b
        dx, dy = abs(tx-x), -abs(ty-y)
        sx, sy = (1 if x < tx else -1), (1 if y < ty else -1)
        err = dx + dy
        while True:
            self.dot(x, y, color)
            if (x, y) == (tx, ty):
                break
            e = 2 * err
            if e >= dy:
                err += dy
                x += sx
            if e <= dx:
                err += dx
                y += sy

    def poly(self, points, color):
        for y in range(SIZE):
            hits = []
            for (x1, y1), (x2, y2) in zip(points, points[1:] + points[:1]):
                if min(y1, y2) <= y < max(y1, y2):
                    hits.append(x1 + (y-y1) * (x2-x1) / (y2-y1))
            hits.sort()
            for left, right in zip(hits[::2], hits[1::2]):
                for x in range(max(0, round(left)), min(SIZE-1, round(right))+1):
                    self.dot(x, y, color)
        for a, b in zip(points, points[1:] + points[:1]):
            self.line(a, b, color)

    def finish(self):
        # One-pixel ink outline, with a soft dark offset under the silhouette.
        original = dict(self.p)
        outline = set()
        for x, y in original:
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    outline.add((x+dx, y+dy))
        result = {}
        for x, y in outline:
            if 0 <= x+1 < SIZE and 0 <= y+1 < SIZE:
                result[x+1, y+1] = 'z'
        for x, y in outline:
            if 0 <= x < SIZE and 0 <= y < SIZE:
                result[x, y] = 'o'
        result.update(original)
        return [''.join(result.get((x, y), '.') for x in range(SIZE)) for y in range(SIZE)]


def gem(s, x, y, r):
    s.poly([(x,y-r),(x+r,y-1),(x+r-1,y+1),(x,y+r),(x-r,y-1)], 'q')
    s.poly([(x,y-r),(x,y-1),(x-r,y-1)], 't')
    s.poly([(x,y-1),(x+r,y-1),(x,y+r)], 'r')
    s.dot(x-1, y-1, 'w')


def sword():
    s = Sprite()
    s.poly([(12,18),(24,5),(29,2),(27,10),(16,22)], 'd')
    s.poly([(13,17),(24,5),(29,2),(23,12),(16,20)], 'm')
    s.poly([(14,17),(24,6),(28,3),(21,13),(16,18)], 'h')
    s.line((18,14),(26,5),'w')
    s.line((17,19),(25,10),'d')
    s.poly([(6,26),(10,21),(13,23),(8,28)], 'l')
    s.line((7,26),(11,22),'c')
    s.line((8,27),(12,23),'b')
    s.poly([(3,27),(5,25),(8,27),(7,29),(4,29)], 'g')
    s.dot(5,27,'y')
    s.poly([(6,17),(9,18),(13,20),(17,23),(19,22),(18,25),(16,26),(12,23),(8,22),(5,20)], 'b')
    s.line((7,18),(16,23),'y')
    gem(s,12,21,2)
    return s.finish()


def dagger(s, mirror=False):
    def p(x, y):
        return (31-x if mirror else x, y)
    def poly(points, c):
        s.poly([p(x,y) for x,y in points], c)
    def line(a, b, c):
        s.line(p(*a), p(*b), c)
    poly([(4,3),(10,7),(17,17),(13,20),(7,13)], 'd')
    poly([(4,3),(9,7),(16,17),(13,18),(8,11)], 'm')
    poly([(4,3),(8,7),(13,15),(9,12)], 'h')
    line((5,5),(10,11),'w')
    poly([(15,19),(18,18),(23,25),(21,27)], 'l')
    line((18,21),(20,22),'c')
    line((19,24),(22,24),'b')
    poly([(11,18),(16,16),(20,16),(21,18),(17,20),(13,21)], 'b')
    line((12,18),(19,17),'y')
    poly([(20,26),(23,24),(25,26),(24,28),(22,28)], 'g')


def daggers():
    s = Sprite()
    dagger(s)
    dagger(s, True)
    return s.finish()


def staff():
    s = Sprite()
    s.poly([(13,12),(17,12),(16,28),(13,30),(12,27)], 'l')
    s.line((14,15),(14,27),'c')
    for y in (17,21,25):
        s.line((13,y),(16,y-1),'g')
        s.dot(15,y+1,'b')
    s.poly([(8,5),(11,3),(12,6),(10,9),(13,12),(17,12),(21,8),(20,4),
            (23,6),(23,10),(19,15),(12,15),(8,11),(7,8)], 'b')
    s.line((8,6),(8,9),'y')
    s.line((10,11),(14,13),'g')
    s.line((18,13),(22,9),'y')
    gem(s,16,7,4)
    s.poly([(12,28),(16,27),(16,29),(13,30)],'g')
    return s.finish()


def helmet():
    s = Sprite()
    s.poly([(7,11),(10,6),(15,4),(21,6),(25,11),(26,22),(22,26),
            (18,25),(16,22),(12,26),(7,24),(5,18)], 'd')
    s.poly([(7,12),(11,7),(16,5),(21,7),(24,11),(23,18),(7,18)], 'm')
    s.poly([(8,11),(12,7),(16,6),(13,11),(8,14)], 'h')
    s.line((11,8),(14,7),'w')
    s.poly([(16,5),(18,7),(17,16),(15,18),(14,15)], 'g')
    s.line((16,7),(15,13),'y')
    s.poly([(6,15),(13,14),(16,16),(23,14),(25,15),(24,19),(18,20),
            (16,18),(12,20),(7,20)], 'b')
    s.line((7,15),(13,15),'y')
    s.poly([(8,18),(13,17),(14,18),(12,20),(8,20)],'o')
    s.poly([(18,18),(22,17),(24,18),(22,20),(18,20)],'o')
    s.poly([(14,17),(17,16),(18,23),(16,25),(14,23)],'g')
    s.line((15,18),(16,22),'y')
    s.line((8,21),(10,24),'m')
    s.line((21,21),(21,24),'m')
    return s.finish()


def armor():
    s = Sprite()
    s.poly([(11,4),(20,4),(22,7),(27,8),(29,14),(24,18),(22,17),
            (22,25),(18,28),(13,28),(9,25),(9,17),(7,18),(3,14),(5,8),(10,7)],'d')
    s.poly([(10,9),(14,7),(18,7),(22,9),(21,23),(18,26),(13,26),(10,23)],'m')
    s.poly([(11,9),(15,8),(17,9),(14,15),(10,17)],'h')
    s.poly([(18,9),(21,9),(20,22),(17,24),(16,17)],'d')
    s.poly([(5,9),(9,8),(10,12),(7,16),(4,14)],'m')
    s.poly([(5,10),(8,9),(8,11),(5,13)],'h')
    s.poly([(22,8),(26,9),(28,14),(25,16),(22,12)],'m')
    s.line((23,9),(26,11),'h')
    s.poly([(11,5),(13,4),(14,6),(18,6),(20,4),(21,6),(19,9),(13,9)],'g')
    s.line((13,7),(18,7),'y')
    for y in (15,19,23):
        s.line((11,y),(15,y+2),'h')
        s.line((16,y+2),(20,y),'m')
    s.poly([(9,22),(21,22),(21,24),(10,25)],'b')
    s.line((10,22),(19,22),'g')
    gem(s,16,13,2)
    return s.finish()


def boots():
    s = Sprite()
    s.poly([(11,4),(22,5),(23,9),(21,16),(22,21),(27,23),(29,26),
            (28,28),(7,28),(5,26),(6,22),(10,18)],'l')
    s.poly([(12,8),(20,9),(19,17),(20,22),(14,24),(8,24),(11,18)],'c')
    s.poly([(12,9),(15,9),(13,18),(10,21),(8,22),(11,16)],'e')
    s.poly([(18,10),(21,10),(19,18),(20,21),(17,22),(17,17)],'l')
    s.poly([(10,4),(22,4),(24,6),(23,10),(10,9),(9,7)],'b')
    s.line((11,5),(21,5),'y')
    s.poly([(7,22),(12,20),(17,22),(20,21),(26,23),(28,25),(26,26),(8,26)],'c')
    s.line((8,23),(12,22),'e')
    s.poly([(5,26),(28,26),(29,27),(27,29),(7,29)],'b')
    s.line((8,27),(25,27),'g')
    for y in (12,16):
        s.line((12,y),(20,y+1),'b')
        s.dot(15,y,'y')
    s.poly([(16,5),(20,5),(21,7),(19,9),(16,8)],'g')
    gem(s,18,7,2)
    s.line((8,25),(14,25),'e')
    s.dot(22,24,'e')
    return s.finish()


def accessory():
    s = Sprite()
    chain = [(7,4),(6,9),(8,15),(12,18),(16,19),(20,18),(24,15),(26,9),(25,4)]
    for a,b in zip(chain,chain[1:]):
        s.line(a,b,'b')
        s.line((a[0]-1,a[1]),(b[0]-1,b[1]),'g')
    for x,y in [(7,5),(6,9),(8,13),(11,16),(21,16),(24,13),(25,9),(25,5)]:
        s.dot(x-1,y,'y')
        s.dot(x,y+1,'b')
    s.poly([(13,16),(18,16),(23,20),(21,25),(16,29),(11,25),(9,20)],'b')
    s.poly([(13,17),(18,17),(21,20),(19,24),(16,27),(12,24),(11,20)],'g')
    s.line((12,19),(15,17),'y')
    gem(s,16,22,3)
    return s.finish()


sprites = {name: draw() for name, draw in [
    ('weapon',sword),('daggers',daggers),('staff',staff),('helmet',helmet),
    ('armor',armor),('boots',boots),('accessory',accessory)]}
target = Path(__file__).resolve().parents[1] / 'companion/src/itemSprites.json'
target.write_text(json.dumps(sprites, ensure_ascii=True, indent=1) + '\n', encoding='utf-8')

# Share the same material palette and a 16px version of the weapons with the board.
codes = 'zowbgylcedmhqrt'
palettes = json.loads((target.parent / 'itemPalettes.json').read_text(encoding='utf-8'))
common = json.loads((target.parent / 'itemMaterials.json').read_text(encoding='utf-8'))
rarities = ['Common','Uncommon','Rare','Epic','Legendary','Mythic','Secret','Cosmic']


def rgb565(hex_color):
    r,g,b = (int(hex_color[i:i+2], 16) for i in (1,3,5))
    return ((r & 0xf8) << 8) | ((g & 0xfc) << 3) | (b >> 3)


header = ['// Generated by scripts/generate-item-sprites.py', '#pragma once',
          '#include <cstdint>', 'namespace dungeon {',
          f'inline constexpr char ItemPixelCodes[]="{codes}";',
          'inline constexpr uint16_t ItemPixelColors[8][15]={']
for rarity in rarities:
    d,m,h,q,r,t = palettes[rarity]
    colors = dict(common, d=d,m=m,h=h,q=q,r=r,t=t)
    header.append(' {' + ','.join(f'0x{rgb565(colors[c]):04x}' for c in codes) + '},')
header.append('};')
header.append('inline constexpr const char* WeaponPixels[3][16]={')
for kind in ('weapon','daggers','staff'):
    header.append(' {')
    for y in range(0,32,2):
        row = ''
        for x in range(0,32,2):
            block = [sprites[kind][y+dy][x+dx] for dy in range(2) for dx in range(2)]
            # Preserve the silhouette and bright details when two colors tie.
            row += max(dict.fromkeys(block), key=lambda c: (block.count(c), c not in '.zo', c == 'w'))
        header.append(f'  "{row}",')
    header.append(' },')
header += ['};', '}']
header_path = target.parents[2] / 'firmware/src/ItemPixels.h'
header_path.write_text('\n'.join(header) + '\n', encoding='utf-8')
