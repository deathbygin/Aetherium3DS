"""Icon designs, part 7: buildings and places, transport, and machines.

Same rules and tools as tools/icon_art.py; tools/gen_icons.py loads every part.
"""
from icon_art import *  # noqa: F401,F403
from icon_lib import scaled

WALL, ROOF = "#E8D4A8", "#C84A3A"
STONE_D = "#8A8698"
GLASS_B = "#7FC0F0"
TYRE = "#2A2A3A"


def bricks(x0, y0, x1, y1, h=3.5, w=6):
    """Mortar lines for a brick or stone wall."""
    ops, row, y = [], 0, y0 + h
    while y < y1:
        ops.append(Ln([(x0, y), (x1, y)], 0.8))
        y += h
    y, row = y0, 0
    while y < y1:
        x = x0 + (w / 2 if row % 2 else w)
        while x < x1:
            ops.append(Ln([(x, y), (x, min(y + h, y1))], 0.8))
            x += w
        y += h
        row += 1
    return ops


def wheel_at(cx, cy, r, rim=TYRE, hub=STEEL):
    return [L(rim, C(cx, cy, r)), L(hub, C(cx, cy, r * 0.45), shade="flat")]


def windows(xs, ys, w=2.4, h=2.4):
    return [R(x, y, x + w, y + h) for x in xs for y in ys]


# === Buildings and places ============================================================
@icon
def wall():
    return [
        L("#C8603A", R(2, 8, 30, 28)),
        L("#E8A080", *bricks(2, 8, 30, 28, 4, 7), shade="flat", clip=0),
    ]


@icon
def tower():
    return [
        L(STONE_W, R(9, 8, 23, 29.5), *[R(x, 4, x + 3, 9) for x in (8, 14.5, 21)]),
        L(STONE_D, *bricks(9, 9, 23, 29.5, 4, 5), shade="flat", clip=0),
        L(DARK, RR(14, 13, 18, 19, 2), RR(13.5, 23, 18.5, 29.5, 2.5), shade="flat"),
    ]


@icon
def castle():
    return [
        L(STONE_W, R(8, 14, 24, 29.5), *[R(x, 10.5, x + 2.6, 14.5) for x in (8, 12.5, 17, 21.4)]),
        L(STONE_W, R(2, 9, 9, 29.5), R(23, 9, 30, 29.5)),
        L("#2F5FC0", P((1.5, 9.5), (5.5, 2), (9.5, 9.5)), P((22.5, 9.5), (26.5, 2), (30.5, 9.5))),
        L(DARK, RR(13, 21, 19, 29.5, 3), RR(4.5, 14, 6.5, 18, 1), RR(25.5, 14, 27.5, 18, 1), shade="flat"),
        L(RED, P((16, 5), (16, 10.5), (16, 5), (21, 6.5), (16, 8))),
        L(DARK, Ln([(16, 5), (16, 10.5)], 0.9), shade="flat"),
    ]


@icon
def road():
    return [
        L(GREEN, R(2, 6, 30, 29)),
        L("#4A4A5A", P((12, 6), (20, 6), (29, 29), (3, 29))),
        L(WHITE, P((15.5, 8), (16.5, 8), (16.6, 11), (15.4, 11)), P((15.2, 14), (16.8, 14), (17, 18), (15, 18)),
          P((14.9, 21.5), (17.1, 21.5), (17.4, 27), (14.6, 27)), shade="flat"),
    ]


@icon
def bridge():
    return [
        L(BLUE, R(2, 23, 30, 29.5)),
        L(LIGHTBLUE, Ln(hwave(4, 28, 26.5, 0.6, 2), 1.0), shade="flat"),
        L(STONE_W, P((2, 12), (30, 12), (30, 27), (25, 27)) if False else R(2, 12, 30, 17), R(2, 17, 6, 27), R(26, 17, 30, 27),
          cut(E(6, 18, 26, 36))),
        L(STONE_W, P((2, 17), (2, 27), (6, 27), (6, 22), (9, 19)), P((30, 17), (30, 27), (26, 27), (26, 22), (23, 19))),
        L(STONE_D, *bricks(2, 12, 30, 17, 2.5, 5), shade="flat", clip=2),
        L("#8A8698", R(2, 10, 30, 12)),
    ]


@icon
def tunnel():
    return [
        L(ROCK, P((1.5, 29.5), (8, 6), (16, 2.5), (24, 6), (30.5, 29.5))),
        L(WHITE, P((12, 4.5), (16, 2.5), (20, 4.5), (17, 6), (15, 6)), shade="flat"),
        L(STONE_W, E(7, 12, 25, 40), cut(R(0, 29.5, 32, 32))),
        L("#1E1420", E(10, 15, 22, 40), cut(R(0, 29.5, 32, 32)), shade="flat"),
        L("#4A4A5A", P((12, 29.5), (14.5, 22), (17.5, 22), (20, 29.5)), shade="flat"),
    ]


@icon
def mine():  # a timbered entrance with a cart track
    return [
        L(SOIL, mound(1.5, 30.5, 4)),
        L("#1E1420", R(8, 12, 24, 29.5), shade="flat"),
        L(BARK, R(6, 11, 9, 29.5), R(23, 11, 26, 29.5), R(5, 9, 27, 12.5)),
        L(STEEL, Ln([(11, 29.5), (13.5, 21)], 1.0), Ln([(21, 29.5), (18.5, 21)], 1.0), shade="flat"),
        L(WOOD_DARK, Ln([(11.5, 27), (20.5, 27)], 1.0), Ln([(12.5, 24), (19.5, 24)], 1.0), shade="flat"),
        L(GOLD, C(16, 17, 1.6)),
    ]


@icon
def lighthouse():
    return [
        L("#FFF4A0", P((18, 6), (30, 2), (30, 12)), P((14, 6), (2, 2), (2, 12)), shade="flat"),
        L(WHITE, P((11, 29.5), (13, 11), (19, 11), (21, 29.5))),
        L(RED, P((12.4, 17), (19.6, 17), (20.2, 22.5), (11.8, 22.5)), P((13, 11), (19, 11), (19.3, 13.5), (12.7, 13.5)), clip=1),
        L(DARK, R(12.5, 4.5, 19.5, 11)),
        L(YELLOW, R(13.7, 5.5, 18.3, 10), shade="flat"),
        L(RED, P((11.5, 5), (16, 1.5), (20.5, 5))),
        L(ROCK, E(5, 26, 27, 31)),
    ]


@icon
def windmill():
    sails = []
    for a in (45, 135, 225, 315):
        r = math.radians(a)
        sails.append(rot_rect(16 + 6.8 * math.cos(r), 12 + 6.8 * math.sin(r), 5.8, 2, a))
    return [
        L("#E8D8B8", P((10, 29.5), (12.5, 11), (19.5, 11), (22, 29.5))),
        L(ROOF, P((11.5, 12), (16, 6), (20.5, 12))),
        L(BROWN, RR(14, 23, 18, 29.5, 1.8), shade="flat"),
        L(PALE, *sails, cast=True),
        L(BARK, C(16, 12, 1.6)),
    ]


@icon
def watermill():
    spokes = [Ln([(9.5, 20), (9.5 + 7.5 * math.cos(math.radians(a)), 20 + 7.5 * math.sin(math.radians(a)))], 1.2) for a in range(0, 360, 45)]
    return [
        L(WALL, R(13, 12, 29, 29.5)),
        L(ROOF, P((11, 13), (21, 4), (31, 13)) if False else P((11.5, 13), (21, 5), (30.5, 13))),
        L(GLASS_B, R(21, 17, 25, 21), shade="flat"),
        L(BARK, C(9.5, 20, 8), cut(C(9.5, 20, 6))),
        L(WOOD_DARK, *spokes, shade="flat"),
        L(BLUE, R(2, 26, 30, 29.5)),
    ]


@icon
def barn():  # a wooden barn with a silo
    return [
        L(STONE_W, R(22, 8, 29, 29.5), E(22, 5, 29, 11)),
        L(STONE_D, Ln([(22, 14), (29, 14)], 0.9), Ln([(22, 20), (29, 20)], 0.9), shade="flat", clip=0),
        L(WOOD, P((2, 29.5), (2, 15), (12, 6), (22, 15), (22, 29.5))),
        L("#6A4420", *[Ln([(x, 15), (x, 29.5)], 0.8) for x in (5, 8, 16, 19)], shade="flat", clip=2),
        L(WHITE, R(9, 19, 15, 29.5), shade="flat"),
        L(WOOD, Ln([(9.5, 19.5), (14.5, 29)], 1.2), Ln([(14.5, 19.5), (9.5, 29)], 1.2), shade="flat"),
        L("#3A2414", P((10, 15), (12, 11), (14, 15)), shade="flat"),
    ]


@icon
def greenhouse():
    return [
        L("#B8E4F0", P((3, 29.5), (3, 14), (16, 4), (29, 14), (29, 29.5))),
        L(WHITE, Ln([(3, 14), (16, 4), (29, 14)], 1.4), Ln([(16, 4), (16, 29.5)], 1.2), Ln([(9.5, 9), (9.5, 29.5)], 1.0),
          Ln([(22.5, 9), (22.5, 29.5)], 1.0), Ln([(3, 20), (29, 20)], 1.0), shade="flat"),
        L(GREEN, C(7, 25, 2.6), C(13, 24, 2.4), C(19.5, 25, 2.6), C(25.5, 24, 2.4)),
        L("#E86AA0", C(13, 23, 1), C(25.5, 23, 1), shade="flat"),
    ]


@icon
def igloo():
    blocks = [Ln(arc(16, 27, r, 180, 360, 20), 0.8) for r in (6, 10)]
    return [
        L(WHITE, E(2, 8, 30, 46), cut(R(0, 27, 32, 32)), R(2, 27, 30, 29.5)),
        L("#B8D8F0", *blocks, Ln([(16, 9), (16, 13)], 0.8), Ln([(9, 13), (11, 17)], 0.8), Ln([(23, 13), (21, 17)], 0.8),
          Ln([(5, 20), (8, 22)], 0.8), Ln([(27, 20), (24, 22)], 0.8), shade="flat", clip=0),
        L("#3A4A6A", E(11, 20, 21, 34), cut(R(0, 29.5, 32, 32)), shade="flat"),
    ]


@icon
def hut():
    return [
        L(WOOD_LIGHT, R(7, 16, 25, 29.5)),
        L(WOOD_DARK, *[Ln([(x, 16), (x, 29.5)], 0.8) for x in (10, 13, 19, 22)], shade="flat", clip=0),
        L("#3A2414", RR(13.5, 21, 18.5, 29.5, 2), shade="flat"),
        L("#E0B850", P((2, 18), (16, 3), (30, 18))),
        L("#B8902E", *[Ln([(16, 4), (x, 17.5)], 0.8) for x in (6, 11, 21, 26)], shade="flat"),
    ]


@icon
def pyramid():
    return [
        L(SAND, R(1.5, 26, 30.5, 29.5)),
        L("#E0B870", P((2, 27), (16, 4), (22, 27))),
        L("#B8904A", P((16, 4), (22, 27), (30, 27)), shade="flat"),
        L("#C8A060", *[Ln([(16 - (y - 4) * 14 / 23, y), (16 + (y - 4) * 6 / 23, y)], 0.8) for y in (10, 15, 20, 25)],
          shade="flat", clip=1),
        L(YELLOW, C(26, 6, 3)),
    ]


@icon
def market():  # a stall with a striped awning
    return [
        L(BARK, R(5, 12, 7.5, 29.5), R(24.5, 12, 27, 29.5)),
        L(WALL, R(4, 20, 28, 29.5)),
        L(RED, C(9, 18, 2.2), C(14, 18, 2.2)),
        L(ORANGE, C(19, 18, 2.2), C(23.5, 18, 2.2)),
        L(WHITE, P((3, 12), (5, 5), (27, 5), (29, 12))),
        L("#E2452B", P((5, 5), (8.7, 5), (7.7, 12), (3, 12)), P((12.3, 5), (16, 5), (16, 12), (11.3, 12)),
          P((19.7, 5), (23.3, 5), (24, 12), (20.6, 12)), P((27, 5), (29, 12), (28, 12)), shade="flat", clip=4 if False else None),
        L("#E2452B", *[E(x - 2.1, 10.6, x + 2.1, 14) for x in (5.2, 9.5, 13.8, 18.1, 22.4, 26.8)]),
    ]


@icon
def library():
    return [
        L(WOOD_DARK, R(3, 4, 29, 29.5)),
        L(WOOD_DEEP, R(3, 11.5, 29, 13), R(3, 21, 29, 22.5), shade="flat"),
        L(RED, R(5, 5, 8, 11.5), R(18, 14.5, 21, 21), R(9, 23, 12, 29.5)),
        L(BLUE, R(8.5, 6, 11, 11.5), R(21.5, 14, 24, 21), R(19, 23.5, 22, 29.5)),
        L(GREEN, R(11.5, 5, 14, 11.5), R(5, 14, 8, 21), R(24, 22.5, 27, 29.5)),
        L(GOLD, R(14.5, 6.5, 17, 11.5), R(8.5, 15, 11.5, 21), R(12.5, 23, 15, 29.5)),
        L("#7A3AA0", rot_rect(21, 8.3, 3, 1.4, -60), R(25, 5, 27.5, 11.5), R(12, 14, 14.5, 21)),
    ]


@icon
def museum():  # a columned front
    return [
        L(STONE_W, P((3, 11), (16, 3), (29, 11)), R(3, 11, 29, 13.5), R(2, 26, 30, 29.5)),
        L("#E8E6F0", *[R(x, 13.5, x + 3, 26) for x in (5, 11, 18, 24)]),
        L(STONE_D, *[Ln([(x + 1.5, 15), (x + 1.5, 25)], 0.7) for x in (5, 11, 18, 24)], shade="flat"),
        L(GOLD, C(16, 8.3, 1.6), shade="flat"),
    ]


@icon
def hospital():
    return [
        L(WHITE, R(4, 8, 28, 29.5)),
        L(GLASS_B, *windows((7, 11.5, 18.5, 23), (12, 17.5), 2.6, 3), shade="flat"),
        L(GLASS_B, RR(13, 23, 19, 29.5, 1), shade="flat"),
        L("#E2352B", R(13.8, 3, 18.2, 15), R(10, 6.8, 22, 11.2)),
    ]


@icon
def factory():
    return [
        L("#8A8698", R(21, 3, 25, 14), R(14, 6, 17.5, 14)),
        L("#E8EEF4", C(23, 2.8, 1.6), shade="flat"),
        L("#B8604A", P((3, 29.5), (3, 14), (10, 10), (10, 14), (17, 10), (17, 14), (24, 10), (24, 14), (29, 14), (29, 29.5))),
        L(GOLD, *windows((6, 12, 18, 24), (18,), 2.6, 3), shade="flat"),
        L("#5A3A2A", RR(13, 23, 19, 29.5, 1), shade="flat"),
    ]


@icon
def harbor():
    return [
        L(BLUE, R(2, 22, 30, 29.5)),
        L(BARK, R(2, 18, 15, 21), R(4, 21, 6, 28), R(11, 21, 13, 28)),
        L("#F4F0E4", P((22, 4), (22, 16), (29, 16))),
        L("#5A3A2A", R(21, 3, 22.5, 19)),
        L(ROOF, P((16, 18), (30, 18), (27, 23), (18, 23))),
        L(LIGHTBLUE, Ln(hwave(3, 29, 26.5, 0.6, 2.5), 1.0), shade="flat"),
        L("#E8D4A8", R(4, 11, 12, 18)),
        L(ROOF, P((3, 12), (8, 7), (13, 12))),
    ]


@icon
def park():  # a bench under a tree
    return [
        L(GREEN, R(2, 26, 30, 29.5)),
        L(SOIL, R(7.5, 14, 10.5, 27)),
        L(LEAF, C(9, 9, 6.5), C(4.5, 13, 3.5), C(13.5, 13, 3.5)),
        L(BARK, R(16, 22, 17.5, 27), R(26.5, 22, 28, 27)),
        L(WOOD_LIGHT, R(14.5, 15.5, 29.5, 18), R(14.5, 20.5, 29.5, 22.5), cast=True),
    ]


@icon
def fountain():
    return [
        L(STONE_W, E(2, 20, 30, 29.5), R(13.5, 12, 18.5, 22), E(9, 10, 23, 14)),
        L(BLUE, E(4, 21, 28, 26)),
        L(LIGHTBLUE, Ln([(16, 11), (16, 3)], 2), Ln(arc(11, 9, 5, 180, 270), 1.4), Ln(arc(21, 9, 5, 270, 360), 1.4),
          Ln([(6, 9), (5, 18)], 1.2), Ln([(26, 9), (27, 18)], 1.2)),
        L(SHINE, C(16, 3, 1.4), shade="flat"),
    ]


@icon
def chimney():  # a brick stack on a tiled roof, smoke curling off the top
    return [
        L(CLOUD, C(16.5, 4.5, 2.8), C(21.5, 3, 2.2), C(26, 4, 1.7)),
        L("#C8603A", R(10, 9, 20, 26)),
        L("#E8A080", *bricks(10, 11, 20, 26, 3.2, 4), shade="flat", clip=1),
        L("#A8402A", R(8.5, 7, 21.5, 10.5)),
        L("#3A2A2A", R(11, 6.5, 19, 7.5), shade="flat"),
        L(ROOF, P((2, 29.5), (2, 27), (30, 15), (30, 29.5))),
        L("#9A3428", *[Ln([(2, 27 + k * 3.5 - 0), (30, 15 + k * 3.5)], 0.9) for k in (1, 2, 3)], shade="flat", clip=5),
    ]


@icon
def skyscraper():
    wins = [R(x, y, x + 1.8, y + 2) for x in (11, 14.2, 17.4, 20.6) for y in range(8, 29, 4)]
    return [
        L("#8C96A8", R(3, 16, 9, 29.5), R(24, 12, 29.5, 29.5)),
        L("#4A6A9A", R(10, 5, 23, 29.5), P((10, 5), (16.5, 1.8), (23, 5))),
        L("#C8E4F8", *wins, shade="flat"),
        L(GOLD, *windows((4.5, 6.5), (18, 22, 26), 1.4, 1.8), *windows((25.5, 27.5), (14, 18, 22, 26), 1.4, 1.8), shade="flat"),
    ]


@icon
def ruins():
    return [
        L(STONE_W, R(4, 10, 8.5, 28), R(13, 6, 17.5, 28), R(22, 16, 26.5, 28), P((3, 10), (11, 10), (10, 7.5), (6, 6.5))),
        L(STONE_D, Ln([(5.5, 11), (5.5, 27)], 0.8), Ln([(14.5, 8), (14.5, 27)], 0.8), Ln([(23.5, 17), (23.5, 27)], 0.8),
          P((17.5, 6), (15, 9), (17.5, 11)), shade="flat"),
        L(STONE_W, rot_rect(22, 27.5, 6, 1.8, -10)),
        L(GREEN, R(2, 27.5, 30, 29.5), Ln([(13, 18), (11, 22)], 1.2), Ln([(8.5, 14), (10, 17)], 1.2)),
    ]


@icon
def oven():  # a domed brick oven
    return [
        L("#C8603A", E(3, 4, 29, 38), cut(R(0, 25, 32, 32)), R(3, 21, 29, 29.5)),
        L("#E8A080", *bricks(3, 4, 29, 29.5, 3.5, 5), shade="flat", clip=0),
        L("#1E1420", E(9, 12, 23, 34), cut(R(0, 25, 32, 32)), shade="flat"),
        L(ORANGE, mound(11, 21, 19, 25)),
        L(YELLOW, mound(13.5, 18.5, 21, 25), shade="flat"),
    ]


@icon
def forge():
    return [
        L("#5A5A6A", P((2, 29.5), (4, 15), (28, 15), (30, 29.5))),
        L("#3A3444", R(9, 3, 23, 15), shade="flat"),
        L("#E2452B", E(6, 12, 26, 19)),
        L(ORANGE, E(9, 13, 23, 17.5), shade="flat"),
        L(YELLOW, C(12, 15, 1.4), C(18, 14.5, 1.6), shade="flat"),
        L(IRON, P((7, 23), (25, 23), (22, 27), (10, 27))),
    ]


@icon
def dam():  # from downstream: a curved wall across the valley, the lake behind it, the river let out below
    return [
        L(BLUE, E(2, 1.5, 30, 14)),
        L(LIGHTBLUE, Ln(hwave(8, 24, 5.5, 0.5, 1.5), 0.8), shade="flat"),
        L(GREEN, P((2, 9), (8, 6), (13, 29.5), (2, 29.5)), P((30, 9), (24, 6), (19, 29.5), (30, 29.5))),
        L(DARKLEAF, C(5, 20, 2), C(27, 21, 2), C(8, 26, 1.6), shade="flat"),
        L("#B4B4BC", P(arc(16, -14, 22, 130, 50, 24, 24) + arc(16, -10, 19, 50, 130, 24, 29))),
        L("#E0E0E8", Ln(arc(16, -14, 22, 128, 52, 24, 24), 1.0), shade="flat"),
        L("#8A8A94", Ln(arc(16, -12, 21, 128, 52, 24, 26.5), 0.7), shade="flat", clip=4),
        L(BLUE, P((13, 29.5), (14.5, 19), (17.5, 19), (19, 29.5))),
        L(ICE, Ln([(16, 18), (16, 22)], 2.6)),
        L(WHITE, C(14.6, 22.5, 1.6), C(17.4, 22.5, 1.6), C(16, 23.5, 1.4), shade="flat"),
    ]


@icon
def bakery():  # a shop with an awning and a loaf sign
    return [
        L(WALL, R(4, 10, 28, 29.5)),
        L(GLASS_B, R(7, 18, 15, 25), shade="flat"),
        L(BROWN, R(18, 17, 25, 29.5), shade="flat"),
        L("#D8A060", E(8.5, 20, 13.5, 24)),
        L(WHITE, P((3, 10), (29, 10), (27, 15), (5, 15))),
        L("#E86AA0", P((7, 10), (10, 10), (9.5, 15), (7, 15)), P((13, 10), (16, 10), (16, 15), (13, 15)),
          P((19, 10), (22, 10), (22.5, 15), (19.5, 15)), P((25, 10), (28, 10), (27, 15), (25.5, 15)), shade="flat"),
        L("#B8742E", E(10, 3, 22, 9.5)),
        L("#F4D898", Ln([(13, 5.5), (14, 7)], 1.0), Ln([(16, 5.5), (17, 7)], 1.0), Ln([(19, 5.5), (20, 7)], 1.0), shade="flat"),
    ]


@icon
def school():
    return [
        L("#C84A3A", R(3, 14, 29, 29.5)),
        L(WALL, R(12, 8, 20, 29.5), P((11, 9), (16, 3), (21, 9))),
        L(GOLD, C(16, 9, 1.8)),
        L(GLASS_B, *windows((5, 9), (17, 22), 2.6, 3), *windows((21, 25), (17, 22), 2.6, 3), shade="flat"),
        L(BROWN, RR(13.5, 20, 18.5, 29.5, 2), shade="flat"),
        L(WHITE, R(3, 14, 29, 15.5), shade="flat", clip=0),
    ]


@icon
def aquarium():
    return [
        L("#7FD0E8", RR(3, 7, 29, 28, 1.5)),
        L(DARK, R(2, 26, 30, 29.5), R(2, 5, 30, 7.5)),
        L(SAND, R(3.6, 23, 28.4, 26), shade="flat"),
        L(GREEN, Ln(vwave(7, 13, 23, 1, 1), 1.6), Ln(vwave(25, 15, 23, 1, 1, 1), 1.6)),
        L(ORANGE, E(11, 12, 19, 17), P((18, 14.5), (22, 12), (22, 17))),
        L(GOLD, E(16, 18.5, 21, 21.5), P((20.5, 20), (23, 18.5), (23, 21.5))),
        L(WHITE, C(13, 9.8, 0.8), C(14.5, 8.8, 0.6), shade="flat"),
    ]


@icon
def zoo():  # a giraffe peeking over the fence
    return [
        L("#F2C04A", Ln([(17, 22), (20, 8)], 3.6), E(17, 4, 26.5, 9.5)),
        L("#A8601A", C(18.5, 17, 1.2), C(19.5, 12.5, 1.1), shade="flat", clip=0),
        L(DARK, C(22.5, 6, 0.8), shade="flat"),
        L("#7A4A1A", Ln([(19, 5), (18.5, 2.5)], 1.0), Ln([(21, 4.5), (21, 2)], 1.0)),
        L(GREEN, C(7, 13, 5), C(5, 17, 3.5)),
        L(WOOD_LIGHT, R(2, 18, 30, 20.5), R(2, 25, 30, 27.5), *[R(x, 15, x + 3, 29.5) for x in (3, 10, 17, 24)], cast=True),
    ]


@icon
def palace():
    return [
        L(WHITE, R(4, 14, 28, 29.5), R(11, 10, 21, 14)),
        L(GOLD, E(10, 2, 22, 14), cut(R(0, 10.5, 32, 32)), C(16, 2, 1.2), E(3, 9, 9, 17), E(23, 9, 29, 17)),
        L(GOLD, Ln([(16, 2), (16, 0.6)], 0.8), shade="flat"),
        L(WHITE, R(4, 13, 8, 15), R(24, 13, 28, 15)),
        L(GLASS_B, RR(13, 20, 19, 29.5, 3), *windows((6, 22.5), (18,), 2.6, 4), shade="flat"),
    ]


@icon
def observatory():
    return [
        L(STONE_W, R(6, 17, 26, 29.5)),
        L("#E8E6F0", E(5, 4, 27, 30), cut(R(0, 17, 32, 32))),
        L(DARK, P((14, 5), (18, 4.4), (18.5, 17), (13.5, 17)), shade="flat"),
        L(STEEL, rot_rect(19, 6, 5, 1.6, -55)),
        L(BROWN, RR(13.5, 21, 18.5, 29.5, 2), shade="flat"),
        L(WHITE, star(5, 5, 2.2, 0.8, 4), C(28, 9, 0.8), shade="flat"),
    ]


@icon
def station():  # a train waiting under the platform canopy, the station clock hanging beside it
    return [
        L(STEEL, R(25.5, 9, 27.5, 26.5)),
        L("#2F6A3A", RR(2, 13, 22, 25, 2)),
        L(GLASS_B, *[R(x, 15.5, x + 3.4, 19) for x in (4, 9.5, 15)], shade="flat"),
        L(GOLD, Ln([(2.5, 21.5), (21.5, 21.5)], 1.0), shade="flat", clip=1),
        *wheel_at(7, 25.5, 2.2, TYRE, STEEL),
        *wheel_at(17, 25.5, 2.2, TYRE, STEEL),
        L(STEEL, Ln([(2, 28.5), (30, 28.5)], 1.2), shade="flat"),
        L(ROOF, P((2, 9), (8, 3.5), (24, 3.5), (30, 9), (30, 11), (2, 11))),
        L("#A8402A", R(2, 9.5, 30, 11), shade="flat", clip=9),
        L(WHITE, C(26.5, 14.5, 2.8)),
        L(DARK, Ln([(26.5, 14.5), (26.5, 12.6)], 0.7), Ln([(26.5, 14.5), (27.9, 15)], 0.7), shade="flat"),
    ]


@icon
def airport():  # the control tower, the runway, and a plane climbing away from it
    return [
        L("#4A4A58", R(2, 24.5, 30, 29.5)),
        L(WHITE, *[Ln([(x, 27), (x + 3, 27)], 1.0) for x in (13, 19, 25)], shade="flat"),
        L(STONE_W, R(5, 11, 9, 26)),
        L(GLASS_B, P((2.5, 11), (3.5, 7), (10.5, 7), (11.5, 11))),
        L(DARK, R(3, 5.5, 11, 7)),
        *[L(lay.color, *[scaled(op, 0.62, 0.62, 12, 0.5) for op in lay.ops], shade=lay.shade) for lay in plane()],
    ]


# === Transport =======================================================================
@icon
def cart():
    return [
        L(BARK, Ln([(20, 20), (30, 15)], 1.6)),
        L(WOOD_LIGHT, P((3, 11), (22, 11), (21, 21), (4, 21))),
        L(WOOD_DARK, Ln([(3.4, 15), (21.6, 15)], 0.8), shade="flat", clip=1),
        *wheel_at(9, 23, 5.5, BARK, WOOD_LIGHT),
        L(WOOD_DEEP, Ln([(9, 18.5), (9, 27.5)], 0.9), Ln([(4.5, 23), (13.5, 23)], 0.9), shade="flat"),
    ]


@icon
def carriage():
    return [
        L("#3A2A5A", RR(9, 5, 28, 22, 4), R(9, 14, 28, 22)),
        L(GOLD, Ln([(9, 13), (28, 13)], 1.0), C(18.5, 3.6, 1.4), shade="flat"),
        L(GLASS_B, RR(12, 7, 17.5, 12.5, 1.5), RR(20, 7, 25.5, 12.5, 1.5), shade="flat"),
        L(BARK, Ln([(9, 20), (2, 18)], 1.4)),
        *wheel_at(12, 24, 5, WOOD_DEEP, GOLD),
        *wheel_at(25, 25, 4, WOOD_DEEP, GOLD),
    ]


@icon
def bicycle():
    return [
        *wheel_at(7.5, 21, 6, TYRE, "#E8E4EC"),
        *wheel_at(24.5, 21, 6, TYRE, "#E8E4EC"),
        L("#E2352B", Ln([(7.5, 21), (13, 12), (23, 12), (24.5, 21)], 1.8), Ln([(13, 12), (16, 21), (23, 12)], 1.8),
          Ln([(16, 21), (7.5, 21)], 1.6), Ln([(13, 12), (12, 8.5)], 1.4), Ln([(23, 12), (22, 7.5)], 1.4)),
        L(DARK, RR(10, 7, 15, 9, 1), Ln([(20, 7.5), (25, 7)], 1.4)),
    ]


@icon
def engine():  # a steam engine: boiler and chimney, a piston rod driving a big spoked flywheel
    return [
        L(CLOUD, C(6, 4, 2.4), C(10.5, 2.8, 1.8), shade="flat"),
        L("#3A3444", R(4, 5, 8, 14)),
        L("#2F6A3A", RR(2, 13, 13, 26, 2)),
        L(GOLD, Ln([(2.5, 16.5), (12.5, 16.5)], 1.0), Ln([(2.5, 22.5), (12.5, 22.5)], 1.0), shade="flat", clip=2),
        L("#5A5A6A", C(21.5, 16.5, 8.5), cut(C(21.5, 16.5, 6.3))),
        L(STEEL, *[Ln([(21.5 - 7 * math.cos(math.radians(a)), 16.5 - 7 * math.sin(math.radians(a))),
                       (21.5 + 7 * math.cos(math.radians(a)), 16.5 + 7 * math.sin(math.radians(a)))], 1.0) for a in (0, 60, 120)],
          shade="flat"),
        L(STEEL, Ln([(13, 19.5), (25, 13)], 1.5)),
        L(GOLD, C(21.5, 16.5, 1.8), C(25, 13, 1.1)),
        L("#3A3444", R(2, 26, 30, 29.5)),
    ]


@icon
def car():
    return [
        L("#E2352B", P((2.5, 23), (2.5, 17), (8, 15.5), (11, 9.5), (22, 9.5), (26, 15.5), (29.5, 17), (29.5, 23))),
        L(GLASS_B, P((12, 11), (16, 11), (16, 15.5), (9.6, 15.5)), P((17.5, 11), (21.5, 11), (24.2, 15.5), (17.5, 15.5)),
          shade="flat"),
        L(YELLOW, R(27, 17.5, 29.5, 19.5), shade="flat"),
        *wheel_at(9, 23, 4, TYRE, STEEL_HI),
        *wheel_at(23, 23, 4, TYRE, STEEL_HI),
    ]


@icon
def railway():
    return [
        L(GREEN, R(2, 3, 30, 29.5)),
        L(WOOD_DARK, *[P((10 - y * 0.12, y), (22 + y * 0.12, y), (22 + y * 0.12, y + 2.4), (10 - y * 0.12, y + 2.4)) for y in (5, 11, 17, 23)]),
        L(STEEL, Ln([(12.5, 3), (8.5, 29.5)], 1.6), Ln([(19.5, 3), (23.5, 29.5)], 1.6)),
    ]


@icon
def train():
    return [
        L("#3A3444", R(6, 2.5, 10, 9)),
        L("#2F6A3A", R(3, 9, 20, 24), R(18, 4, 29, 24), P((3, 24), (1.5, 28), (6, 24))),
        L(GOLD, R(20.5, 7, 26.5, 13), shade="flat"),
        L(GOLD, Ln([(3, 13), (18, 13)], 1.0), C(6, 18, 1.2), shade="flat"),
        L(RED, R(3, 22, 29, 24.5)),
        *wheel_at(9, 25, 3.6, TYRE, "#C8302A"),
        *wheel_at(17, 25, 3.6, TYRE, "#C8302A"),
        *wheel_at(25, 25, 3.6, TYRE, "#C8302A"),
    ]


@icon
def ship():  # a steamship
    return [
        L(CLOUD, C(17, 3.5, 2), C(21.5, 2.8, 1.6), shade="flat"),
        L("#E2452B", R(14, 5, 19, 13)),
        L(DARK, R(14, 5, 19, 7), shade="flat", clip=1),
        L(WHITE, R(8, 12, 25, 18)),
        L(GLASS_B, *[C(x, 15, 1.1) for x in (11, 15, 19, 23)], shade="flat"),
        L("#2A3A6A", P((2, 18), (30, 18), (26, 27), (5, 27))),
        L(BLUE, R(2, 27, 30, 29.5)),
    ]


@icon
def submarine():
    return [
        L("#F2C824", E(3, 12, 29, 25), RR(12, 6, 20, 14, 1.5), Ln([(16, 6), (16, 2.5), (19, 2.5)], 1.2)),
        L(GLASS_B, C(10, 18.5, 1.8), C(16, 18.5, 1.8), C(22, 18.5, 1.8)),
        L("#C89A10", P((3, 18.5), (1.5, 14), (1.5, 23)), shade="flat"),
        L(LIGHTBLUE, C(27, 8, 1.4), C(29, 4.5, 1), shade="flat"),
    ]


@icon
def plane():
    return [
        L(WHITE, rot_rect(16, 16, 13, 2.6, -40)),
        L(STEEL_HI, P((14, 14), (9, 3.5), (12, 3), (20, 13)), P((18, 18), (28.5, 23), (29, 20), (19, 12)) if False else
          P((18, 18), (28.5, 23), (29, 20), (20, 14))),
        L(STEEL_HI, P((8, 22), (4, 19.5), (5, 18), (10, 20)), P((10, 24), (12.5, 28), (11, 28.5), (8.5, 25))),
        L(GLASS_B, rot_rect(24, 7.5, 1.6, 1.4, -40), shade="flat"),
        L("#E2352B", P((4, 27), (6, 21.5), (9, 25)), shade="flat"),
    ]


@icon
def helicopter():
    return [
        L(DARK, Ln([(4, 5), (28, 5)], 1.6), Ln([(16, 5), (16, 9)], 1.4), Ln([(8, 27), (24, 27)], 1.4), Ln([(11, 23), (11, 27)], 1.2),
          Ln([(20, 23), (20, 27)], 1.2)),
        L("#3A8AE8", E(7, 9, 25, 24), Ln([(9, 15), (2, 13)], 2.4)),
        L("#3A8AE8", P((3, 9), (5, 9), (4, 15), (2, 15))),
        L(GLASS_B, E(15, 10.5, 24, 19), shade="flat"),
    ]


@icon
def rocket():
    return [
        L(ORANGE, P((12, 24), (16, 30), (20, 24))),
        L(YELLOW, P((14, 24), (16, 27.5), (18, 24)), shade="flat"),
        L("#E2352B", P((10, 17), (7, 25), (11.5, 24)), P((22, 17), (25, 25), (20.5, 24))),
        L(WHITE, P((16, 2), (20.5, 9), (21, 24), (11, 24), (11.5, 9))),
        L("#E2352B", P((16, 2), (19.3, 7), (12.7, 7))),
        L(GLASS_B, C(16, 13, 2.6)),
        L("#3A5A8A", C(16, 13, 1.4), shade="flat"),
    ]


@icon
def satellite():
    return [
        L("#2A4A9A", rot_rect(7, 9, 6, 3, 45), rot_rect(25, 23, 6, 3, 45)),
        L("#5A8AE8", Ln([(5, 6), (10, 11)], 0.7), Ln([(4, 8.5), (9, 13.5)], 0.7) if False else Ln([(22, 21), (27, 26)], 0.7),
          shade="flat"),
        L(STEEL, Ln([(10, 12), (22, 20)], 1.6)),
        L(GOLD, rot_rect(16, 16, 4.2, 4.2, 45)),
        L(WHITE, E(14, 3.5, 24, 9), Ln([(19, 7), (17, 12)], 1.2)),
    ]


@icon
def blimp():
    return [
        L(STEEL_HI, E(3, 4, 27, 18), P((5, 11), (1.5, 5), (1.5, 17))),
        L("#E2452B", R(3, 9.5, 27, 12), shade="flat", clip=0),
        L(WHITE, Ln([(8, 7), (16, 5.5)], 1.2), shade="flat"),
        L(DARK, Ln([(13, 17), (13, 21)], 0.8), Ln([(19, 17), (19, 21)], 0.8), shade="flat"),
        L("#3A3444", RR(11, 20, 21, 24, 1.5)),
        L(GLASS_B, R(13, 21, 15, 23), R(17, 21, 19, 23), shade="flat"),
    ]


@icon
def sled():
    return [
        L(WHITE, mound(1.5, 30.5, 25, 30)),
        L(RED, Ln([(3, 23), (26, 23), (29, 19)], 1.6), Ln([(8, 23), (8, 19)], 1.4), Ln([(20, 23), (20, 19)], 1.4)),
        L(WOOD_LIGHT, RR(4, 15, 26, 19.5, 1.5)),
        L(WOOD_DARK, Ln([(9, 15), (9, 19.5)], 0.8), Ln([(15, 15), (15, 19.5)], 0.8), Ln([(21, 15), (21, 19.5)], 0.8), shade="flat"),
    ]


@icon
def raft():
    return [
        L(BLUE, R(2, 24, 30, 29.5)),
        L(WOOD, *[RR(x, 18, x + 4.4, 26, 2) for x in (3, 8, 13, 18, 23)]),
        L("#C8A060", Ln([(3, 20), (28, 20)], 1.0), Ln([(3, 24), (28, 24)], 1.0), shade="flat"),
        L(BARK, R(15, 3, 17, 19)),
        L("#F4F0E4", P((17, 4), (27, 9), (17, 15))),
    ]


@icon
def tractor():
    return [
        L("#3AA04A", R(9, 13, 26, 22), R(7, 5, 16, 14)),
        L(GLASS_B, R(9, 7, 14, 12.5), shade="flat"),
        L(DARK, R(22, 7, 23.5, 13)),
        *wheel_at(10, 22, 7, TYRE, GOLD),
        *wheel_at(25, 25, 4, TYRE, GOLD),
    ]


@icon
def canoe():
    return [
        L(BLUE, R(2, 23, 30, 29.5)),
        L("#C8743A", P((2, 16), (30, 16), (26, 23), (6, 23))),
        L("#E8A060", P((2, 16), (30, 16), (28, 18), (4, 18)), shade="flat"),
        L(BARK, Ln([(9, 26), (21, 6)], 1.6)),
        L(WOOD_LIGHT, leaf((20, 8), (23, 2.5), 2)),
        L(LIGHTBLUE, Ln(hwave(3, 29, 26.5, 0.6, 2), 1.0), shade="flat"),
    ]


@icon
def motorcycle():  # side on, facing right: fork and handlebars at the front, tank, seat, exhaust
    return [
        *wheel_at(7, 23, 5, TYRE, STEEL),
        *wheel_at(25, 23, 5, TYRE, STEEL),
        L(STEEL, Ln([(25, 23), (21.5, 10)], 1.6), Ln([(8, 22.5), (14, 20)], 1.4)),
        L(DARK, Ln([(19, 9), (23.5, 8.5)], 1.6)),
        L(STEEL, Ln([(9, 21), (2.5, 19.5)], 1.4), R(12, 16.5, 19, 22)),
        L("#E2452B", E(12, 11, 22, 17.5), P((2.5, 16), (12, 13.5), (12, 17), (4, 18))),
        L(DARK, RR(5.5, 11.5, 13.5, 14.5, 1.5)),
        L(GOLD, C(23.5, 13.5, 1.6)),
        L(WHITE, Ln([(14.5, 13), (17.5, 12.5)], 1.0), shade="flat"),
    ]


@icon
def bus():
    return [
        L("#F2C824", RR(2, 6, 30, 24, 2.5)),
        L(GLASS_B, *[R(x, 9, x + 4, 14) for x in (4, 9.5, 15, 20.5)], R(26, 9, 28.5, 19), shade="flat"),
        L(DARK, Ln([(2, 17), (25, 17)], 1.0), shade="flat", clip=0),
        *wheel_at(9, 24, 3.6, TYRE, STEEL),
        *wheel_at(23, 24, 3.6, TYRE, STEEL),
    ]


# === Power and machines ==============================================================
@icon
def electricity():  # a plug on its cable
    return [
        L(DARK, Ln([(16, 22), (16, 26), (10, 29), (4, 27)], 2)),
        L(STEEL, R(11.5, 2.5, 13.5, 9), R(18.5, 2.5, 20.5, 9)),
        L("#E8E4EC", RR(8, 8, 24, 20, 3), P((12, 20), (20, 20), (18, 23), (14, 23))),
        L(YELLOW, P((17.5, 10), (13, 15), (16, 15), (14.5, 19), (19, 13.5), (16, 13.5)), shade="flat"),
    ]


@icon
def battery():
    return [
        L(STEEL, R(13, 2.5, 19, 6)),
        L(DARK, RR(9, 5, 23, 29.5, 2)),
        L(GOLD, R(9, 5, 23, 13), shade="flat", clip=1),
        L(WHITE, R(15.2, 15.5, 16.8, 22.5), R(12.5, 18.2, 19.5, 19.8), shade="flat"),
    ]


@icon
def light_bulb():
    return [
        L("#FFF4A0", C(16, 12, 9), P((10, 17), (22, 17), (19.5, 23), (12.5, 23))),
        L(ORANGE, Ln([(13.5, 18), (14.5, 12), (16, 15), (17.5, 12), (18.5, 18)], 0.9), shade="flat"),
        L(STEEL, R(12.5, 23, 19.5, 28)),
        L(IRON, Ln([(12.5, 24.8), (19.5, 25.8)], 0.8), Ln([(12.5, 26.6), (19.5, 27.6)], 0.8), shade="flat"),
        L(DARK, P((14, 28), (18, 28), (16, 30))),
        L(WHITE, Ln(arc(16, 12, 6, 200, 250), 1.4), shade="flat"),
    ]


@icon
def solar_panel():
    return [
        L(STEEL, Ln([(16, 20), (16, 29.5)], 2), R(11, 28, 21, 29.5)),
        L("#2A4A9A", P((2, 20), (8, 5), (30, 5), (24, 20))),
        L("#5A8AE8", Ln([(13, 5), (8.5, 20)], 0.8), Ln([(19, 5), (14.5, 20)], 0.8), Ln([(25, 5), (20, 20)], 0.8),
          Ln([(5, 12.5), (27, 12.5)], 0.8), shade="flat", clip=1),
        L(YELLOW, C(5, 4, 2.4)),
    ]


@icon
def wind_turbine():
    blades = [rot_rect(16 + 5.5 * math.cos(math.radians(a)), 12 + 5.5 * math.sin(math.radians(a)), 5, 1.3, a) for a in (-90, 30, 150)]
    return [
        L("#E8EEF4", P((15, 12), (17, 12), (18, 29.5), (14, 29.5))),
        L(WHITE, *blades, cast=True),
        L(STEEL_HI, C(16, 12, 1.8)),
        L(GREEN, R(4, 28, 28, 29.5)),
    ]


@icon
def radio():
    return [
        L(STEEL, Ln([(20, 11), (27, 2.5)], 1.2)),
        L("#C8742E", RR(3, 10, 29, 28, 3)),
        L(WOOD_DEEP, C(11, 19, 5.5), shade="flat"),
        L(WOOD_DARK, *[Ln([(7, y), (15, y)], 0.8) for y in (16, 19, 22)], shade="flat", clip=2),
        L("#F4E8C8", R(19, 14, 26, 18)),
        L(DARK, C(20.5, 23, 1.6), C(25, 23, 1.6)),
    ]


@icon
def telephone():
    return [
        L(DARK, Ln([(6, 23), (3, 27), (6, 29.5), (10, 28)], 1.0), shade="flat"),
        L("#C8302A", P((6, 15), (26, 15), (29, 29), (3, 29))),
        L("#C8302A", RR(2, 7, 30, 12, 2.5), RR(2, 6, 8, 15, 2), RR(24, 6, 30, 15, 2)),
        L(WHITE, C(16, 22, 4.4), shade="flat"),
        L(DARK, *[C(16 + 2.8 * math.cos(math.radians(a)), 22 + 2.8 * math.sin(math.radians(a)), 0.7) for a in range(-90, 270, 45)],
          shade="flat"),
    ]


@icon
def television():
    return [
        L(DARK, Ln([(13, 7), (9, 2.5)], 1.0), Ln([(19, 7), (23, 2.5)], 1.0), shade="flat"),
        L(WOOD_DARK, RR(2, 7, 30, 26, 3), R(6, 26, 9, 29.5), R(23, 26, 26, 29.5)),
        L("#5AA0D8", RR(5, 10, 23, 23, 2)),
        L(WHITE, Ln([(8, 13), (11, 12)], 1.2), shade="flat"),
        L(GOLD, C(26.5, 13, 1.4), C(26.5, 18, 1.4)),
    ]


@icon
def computer():
    return [
        L(STEEL_HI, RR(3, 3, 29, 21, 2), P((12, 21), (20, 21), (21, 25), (11, 25)), RR(4, 25, 28, 29.5, 1.5)),
        L("#2A4A7A", R(5.5, 5.5, 26.5, 18.5)),
        L("#7FE0A0", Ln([(8, 9), (17, 9)], 1.0), Ln([(8, 12), (21, 12)], 1.0), Ln([(8, 15), (14, 15)], 1.0), shade="flat"),
        L("#8C96A8", *[R(x, 26.5, x + 2, 28) for x in (6, 9, 12, 15, 18, 21, 24)], shade="flat"),
    ]


@icon
def robot():
    return [
        L(STEEL, Ln([(16, 7), (16, 3)], 1.2), Ln([(5, 16), (3, 23)], 2.2), Ln([(27, 16), (29, 23)], 2.2), R(10.5, 26, 14, 29.5),
          R(18, 26, 21.5, 29.5)),
        L("#E2452B", C(16, 3, 1.6)),
        L(STEEL_HI, RR(8, 6, 24, 15, 2.5), RR(6, 15, 26, 27, 2)),
        L(GLASS_B, C(12, 10.5, 2), C(20, 10.5, 2)),
        L(DARK, R(12, 12.8, 20, 13.6), shade="flat"),
        L(GOLD, R(11, 18, 21, 23), shade="flat"),
        L("#E2452B", C(13.5, 20.5, 1), C(18.5, 20.5, 1), shade="flat"),
    ]


@icon
def camera():
    return [
        L("#3A3444", RR(2, 10, 30, 27, 3), RR(10, 6, 20, 11, 1.5)),
        L(STEEL, C(16, 18.5, 7)),
        L("#2A3A6A", C(16, 18.5, 4.6)),
        L(WHITE, C(14.5, 17, 1.2), shade="flat"),
        L("#E2452B", R(24, 12.5, 27, 14.5), shade="flat"),
    ]


@icon
def fridge():
    return [
        L(WHITE, RR(7, 2.5, 25, 29.5, 3)),
        L(STEEL_HI, Ln([(7.5, 12), (24.5, 12)], 1.0), shade="flat"),
        L(STEEL, R(9.5, 6, 11, 10), R(9.5, 15, 11, 21)),
        L("#7FC0F0", flake(19, 20, 3, 1.0), shade="flat"),
    ]


@icon
def power_plant():
    return [
        L(CLOUD, C(9, 4.5, 3), C(13.5, 3, 2.2), C(22, 6, 2.6)),
        L(STONE_W, P((4, 29.5), (6, 8), (14, 8), (16, 29.5)), P((17, 29.5), (19, 11), (25, 11), (27, 29.5))),
        L(STONE_W, Ln([(5, 15), (15, 15)], 1.0), Ln([(18.5, 17), (25.5, 17)], 1.0), shade="flat", clip=1),
        L("#5A5A6A", R(20, 22, 30, 29.5)),
        L(YELLOW, P((26, 23), (23.5, 26), (25.5, 26), (24, 29)), shade="flat"),
    ]


@icon
def laser():
    return [
        L("#E2352B", R(14, 14, 30, 17.5), shade="flat"),
        L("#FFB0A0", R(14, 15, 30, 16.5), shade="flat"),
        L("#3A3444", RR(2, 10, 15, 21, 2), R(6, 21, 10, 27)),
        L(STEEL, R(12, 12.5, 16, 18.5)),
        L(GOLD, R(4.5, 13, 9, 15), shade="flat"),
    ]
