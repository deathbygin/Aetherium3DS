"""Icon designs, part 2: land, rocks and minerals, water, weather and sky.

Same rules and tools as tools/icon_art.py (which holds the shared palette and helpers);
tools/gen_icons.py loads every part.
"""
from icon_art import *  # noqa: F401,F403  (palette, helpers, icon, L and the shape ops)

STONE_C, STONE_D = "#9A9AA8", "#6E6E7E"


def ingot(col, top, shine=WHITE):
    """A metal bar like the Metal icon, in another colour."""
    return [
        L(col, P((3, 26), (9, 14), (23, 14), (29, 26))),
        L(top, P((9, 14), (23, 14), (21, 10), (11, 10)), shade="flat"),
        L(shine, Ln([(8.5, 22), (11, 17)], 1.5), shade="flat"),
    ]


def slab(col, top):
    """A cut block of stone, seen from a little above."""
    return [
        L(col, P((3, 13), (21, 13), (29, 8), (29, 23), (21, 28.5), (3, 28.5))),
        L(top, P((3, 13), (11, 7.5), (29, 7.5), (21, 13)), shade="flat"),
    ]


# === Land =============================================================================
@icon
def hill():
    return [
        L(GREEN, mound(1.5, 30.5, 9)),
        L(LIME, Ln([(8, 16), (12, 13)], 1.4), Ln([(20, 12.5), (23, 14.5)], 1.4), shade="flat"),
        L(DARKLEAF, Ln([(14, 22), (15, 20)], 1.2), Ln([(24, 24), (25, 22)], 1.2), shade="flat"),
    ]


@icon
def valley():
    return [
        L(ROCK, P((1.5, 24), (8, 5), (14, 17), (18, 17), (24, 5), (30.5, 24))),
        L(WHITE, P((8, 5), (5.5, 11), (8, 10), (10.5, 11)), P((24, 5), (21.5, 11), (24, 10), (26.5, 11)), shade="flat"),
        L(GREEN, P((1.5, 29.5), (1.5, 21), (10, 17.5), (16, 22), (22, 17.5), (30.5, 21), (30.5, 29.5))),
        L(BLUE, Ln([(16, 20.5), (14, 24), (17, 27), (15.5, 29.5)], 2.6), shade="flat"),
    ]


@icon
def canyon():
    wall = "#C86A3A"
    return [
        L(BLUE, R(8, 25, 24, 29.5)),
        L(wall, P((1, 29.5), (1, 5), (9, 5), (10, 11), (8, 16), (11, 22), (10, 29.5)),
          P((31, 29.5), (31, 5), (23, 5), (22, 11), (24, 16), (21, 22), (22, 29.5))),
        L("#A04A28", Ln([(1, 11), (9.5, 11)], 1.2), Ln([(1, 18), (9, 18)], 1.2), Ln([(31, 11), (22.5, 11)], 1.2),
          Ln([(31, 18), (23, 18)], 1.2), shade="flat"),
        L("#E89A62", Ln([(2, 7), (8, 7)], 1.1), Ln([(24, 7), (30, 7)], 1.1), shade="flat"),
    ]


@icon
def cliff():
    return [
        L(BLUE, R(14, 22, 30.5, 29.5), cut(Ln(hwave(13, 32, 22, 1, 2), 1.4))),
        L("#B09A7A", P((1, 29.5), (1, 9), (17, 9), (19, 14), (16.5, 19), (19, 24), (17, 29.5))),
        L(GREEN, RR(1.5, 6, 18.5, 11, 2)),
        L(WHITE, Ln([(19.5, 24), (22, 23.5)], 1.2), Ln([(25, 25), (28, 24.5)], 1.2), shade="flat"),
        L("#8A7658", Ln([(4, 15), (9, 15)], 1.1), Ln([(6, 21), (12, 21)], 1.1), shade="flat"),
    ]


@icon
def dune():
    return [
        L(SAND, P((1.5, 29.5), (1.5, 24), (9, 15), (15, 11.5), (22, 15), (30.5, 24), (30.5, 29.5))),
        L("#C89A58", P((15, 11.5), (22, 15), (30.5, 24), (30.5, 29.5), (19, 29.5), (17, 20)), shade="flat"),
        L("#F4DCA0", Ln(hwave(4, 13, 24, 0.8, 1), 1.0), Ln(hwave(6, 14, 20, 0.7, 1), 1.0), shade="flat"),
    ]


@icon
def boulder():
    return [
        L(STONE_C, E(2, 8, 30, 34), cut(R(0, 29.5, 32, 32))),
        L(STONE_D, Ln([(14, 10), (16, 15), (14, 19)], 1.3), Ln([(22, 20), (25, 23)], 1.2), shade="flat"),
        L("#C4C4D0", Ln([(7, 15), (10, 11.5)], 1.6), shade="flat"),
    ]


@icon
def pebble():
    return [
        L("#B8A890", E(2, 18, 15, 28)),
        L("#8C96A0", E(13, 15, 30, 27.5)),
        L("#A87A62", E(9, 6, 21, 15)),
        L(WHITE, Ln([(16.5, 18), (19, 17)], 1.2), Ln([(12, 8), (14, 7.5)], 1.1), shade="flat"),
    ]


@icon
def gravel():
    stones = [(6, 26, 3), (12, 27, 2.6), (18, 26.5, 3.2), (25, 27, 2.8), (9, 21, 2.8), (15.5, 21.5, 2.6),
              (21.5, 21, 3), (12.5, 16, 2.6), (18.5, 16, 2.6), (15.5, 11, 2.4)]
    cols = ["#9A9AA8", "#B8A890", "#7C7C8C", "#A88A70"]
    return [L(cols[i % 4], C(x, y, r)) for i, (x, y, r) in enumerate(stones)]


@icon
def soil():
    return [
        L(WOOD_DEEP, mound(2, 30, 12)),
        L("#3A2414", C(9, 22, 1.1), C(20, 19, 1.1), C(24, 25, 1.0), C(14, 26, 1.0), shade="flat"),
        L("#E89AA0", Ln([(4, 27), (7, 25.5), (10, 27)], 1.6), shade="flat"),
        L(GREEN, Ln([(16, 13), (16, 7)], 1.6), leaf((16, 8.5), (11, 4.5), 2.2), leaf((16, 8), (21.5, 4.5), 2.2)),
    ]


@icon
def peat():
    return [
        L("#4A3424", RR(3, 19, 16, 29.5, 1.5), RR(16.5, 19, 29.5, 29.5, 1.5)),
        L("#5E4430", RR(9, 8.5, 23, 19, 1.5), cast=True),
        L("#7A5A3E", Ln([(5, 23), (14, 22)], 1.0), Ln([(18.5, 25), (27.5, 24)], 1.0), Ln([(11, 13), (21, 12)], 1.0),
          shade="flat"),
        L(LIME, Ln([(12, 8.5), (11, 5)], 1.2), Ln([(16, 8.5), (17, 4.5)], 1.2), Ln([(20, 8.5), (21.5, 6)], 1.2)),
    ]


@icon
def sinkhole():
    return [
        L(GREEN, E(1, 9, 31, 29)),
        L(SOIL, E(6, 12.5, 26, 26)),
        L("#1E1420", E(8, 15, 24, 25.5), shade="flat"),
        L(LIME, Ln([(3, 13), (5, 11)], 1.2), Ln([(27, 12), (29, 14)], 1.2), shade="flat"),
    ]


@icon
def stalactite():
    spikes = [P((3, 6), (9, 6), (6, 21)), P((10, 6), (16, 6), (13, 27)), P((18, 6), (23, 6), (20.5, 17)),
              P((24, 6), (30, 6), (27, 23))]
    return [
        L("#B8A890", *spikes),
        L(ROCK, R(1.5, 2, 30.5, 7.5)),
        L(LIGHTBLUE, drop(13, 29.5, 0.45), shade="flat"),
    ]


@icon
def crater():
    return [
        L(STONE_C, E(1, 11, 31, 29)),
        L(STONE_D, E(6, 14, 26, 25), shade="flat"),
        L("#56566A", E(8, 16.5, 24, 25), shade="flat"),
        L("#C4C4D0", Ln(arc(16, 19.5, 10.5, 200, 340, ry=6), 1.2), shade="flat"),
        L(STONE_D, C(4.5, 9.5, 1.3), C(28, 9, 1.0), shade="flat"),
    ]


@icon
def fossil():
    return [
        L("#C8B898", RR(2, 4, 30, 28, 5)),
        L("#8A7A5E", Ln(spiral(16, 16, 1.2, 9, 1.8, a0=180), 1.8), shade="flat"),
        L("#A8987A", Ln([(16, 7), (16, 10)], 1.1), Ln([(23.5, 13), (21, 14)], 1.1), Ln([(19, 23.5), (18, 21)], 1.1),
          Ln([(9, 19), (11.5, 17.5)], 1.1), shade="flat"),
    ]


@icon
def ore():
    return [
        L(ROCK, E(2, 7, 30, 29), cut(R(0, 28, 32, 32))),
        L("#C8783A", P((8, 12), (12, 10.5), (11, 15)), P((19, 15), (24, 14), (22, 19)), P((10, 20), (15, 21), (12, 24.5))),
        L(GOLD, C(17.5, 10, 1.4), C(24.5, 23, 1.2), shade="flat"),
    ]


@icon
def iron():
    return ingot(IRON, "#A8B0BC")


@icon
def copper():
    return ingot("#C8703A", "#E8A070", "#FFD8B0")


@icon
def tin():
    return [
        L("#B4BCC4", R(7, 7, 25, 27), E(7, 24, 25, 30)),
        L("#E0E6EC", E(7, 4, 25, 10), shade="flat"),
        L("#C8CED6", E(9, 5.2, 23, 8.8), shade="flat"),
        L("#8A929C", Ln([(7, 13), (25, 13)], 1.0), Ln([(7, 17), (25, 17)], 1.0), Ln([(7, 21), (25, 21)], 1.0), shade="flat",
          clip=0),
    ]


@icon
def gold():
    return ingot("#E8B830", "#FFE680", "#FFF8D0")


@icon
def silver():  # a stack of bright bars: two below, one on top
    col, top = "#B8C0D0", "#E8EEF8"
    bars = []
    for x0, y0 in ((2, 20), (16, 20), (9, 11)):
        bars += [L(col, P((x0, y0 + 9), (x0 + 3, y0 + 3), (x0 + 11, y0 + 3), (x0 + 14, y0 + 9)), cast=True),
                 L(top, P((x0 + 3, y0 + 3), (x0 + 11, y0 + 3), (x0 + 10, y0), (x0 + 4, y0)), shade="flat"),
                 L(WHITE, Ln([(x0 + 3, y0 + 7.5), (x0 + 4.5, y0 + 4.5)], 1.1), shade="flat")]
    return bars + [L(WHITE, star(26, 7, 3.5, 1.2, 4), C(6, 9, 0.9), shade="flat")]


@icon
def bronze():
    return [
        L("#3A6AC8", P((7, 2), (13, 2), (19, 13), (13, 13)), P((25, 2), (19, 2), (13, 13), (19, 13))),
        L("#B8783A", C(16, 20, 9)),
        L("#8A5020", C(16, 20, 5.5), shade="flat"),
        L("#E8B870", Ln(arc(16, 20, 7.2, 200, 260), 1.3), shade="flat"),
    ]


@icon
def steel():  # an I-beam
    return [
        L(STEEL, P((3, 10), (12, 6), (29, 6), (20, 10))),
        L(IRON, R(3, 10, 20, 13.5), R(3, 24.5, 20, 28.5), R(9.5, 13.5, 13.5, 24.5)),
        L(STEEL, P((20, 10), (29, 6), (29, 9.5), (20, 13.5)), P((20, 24.5), (29, 20.5), (29, 24.5), (20, 28.5)),
          shade="flat"),
        L(STEEL_HI, Ln([(5, 11.5), (17, 11.5)], 1.0), shade="flat"),
    ]


@icon
def rust():  # a rusty old gear
    teeth = [rot_rect(16 + 11 * math.cos(math.radians(a)), 16 + 11 * math.sin(math.radians(a)), 2.5, 2.4, a)
             for a in range(0, 360, 45)]
    return [
        L("#9A4A22", *teeth, C(16, 16, 10), cut(C(16, 16, 3.5))),
        L("#C8703A", C(10, 12, 2.2), C(20, 21, 2.6), C(21, 10, 1.4), shade="flat", clip=0),
        L("#6A2A12", C(14, 22, 1.4), C(23.5, 15, 1.2), shade="flat", clip=0),
    ]


@icon
def limestone():
    return [
        *slab("#D8D0B8", "#EEE8D4"),
        L("#B8AE94", Ln(hwave(4, 20, 18, 0.6, 1), 1.0), Ln(hwave(4, 20, 23, 0.6, 1.5), 1.0), shade="flat"),
        L("#A89E84", Ln(spiral(25, 18, 0.6, 2.4, 1.3), 0.9), shade="flat"),
    ]


@icon
def marble():
    return [
        L("#F0EEF4", RR(8, 6, 24, 28, 1), R(5, 25, 27, 30), R(5, 2, 27, 7)),
        L(STONE_W, Ln([(11, 9), (11, 24)], 1.2), Ln([(16, 9), (16, 24)], 1.2), Ln([(21, 9), (21, 24)], 1.2),
          shade="flat"),
        L(STONE_W, Ln([(6, 4), (12, 5.5)], 0.9), Ln([(20, 27), (25, 28)], 0.9), shade="flat"),
    ]


@icon
def chalk():
    return [
        L("#3A4A3E", RR(2, 2, 30, 30, 2)),
        L(WHITE, Ln([(5, 24), (9, 20), (13, 23), (17, 19)], 1.4), shade="flat"),
        L("#F4F2EC", rot_rect(20, 14, 7, 3.2, -40)),
        L("#C8C4BC", P((23.5, 7.5), (26.8, 5.4), (28.5, 8.6), (25.6, 11.4)), shade="flat"),
    ]


@icon
def cement():  # a paper sack of it, slit open, grey powder spilling into a heap with a trowel in it
    return [
        L("#D8B880", RR(3, 7, 20, 29.5, 3), P((3, 8), (3, 4.5), (7, 7)), P((20, 8), (20, 4.5), (16, 7))),
        L("#A8874E", Ln([(4, 9.5), (19, 9.5)], 0.8), shade="flat", clip=0),
        L("#B4B2BC", R(3, 15, 20, 21), shade="flat", clip=0),
        L("#3A3444", Ln([(12, 5.5), (12, 7)], 1.2), shade="flat"),
        L("#A8A8B0", mound(12, 30.5, 19)),
        L("#C8C8D0", C(9, 5, 1.6), C(14.5, 3.8, 1.2), shade="flat"),
        L(BARK, Ln([(27, 10), (29.5, 6.5)], 1.8)),
        L("#D0D8E4", P((22, 19), (25, 11), (28.5, 13))),
    ]


@icon
def concrete():
    return [
        *slab("#A8A8AC", "#C8C8CC"),
        L("#888890", C(8, 18, 0.9), C(13, 23, 1.0), C(18, 17, 0.9), C(9, 25, 0.8), C(25, 15, 0.9), C(24, 22, 1.0),
          shade="flat"),
    ]


@icon
def granite():  # a hard, angular chunk, speckled black and white
    return [
        L("#C8A8A0", P((3, 22), (6, 11), (14, 5), (25, 6.5), (29.5, 16), (27, 27.5), (17, 29.5), (6, 28.5))),
        L("#E0C8C0", P((6, 11), (14, 5), (25, 6.5), (21, 12), (11, 13.5)), shade="flat"),
        L("#A88A84", P((21, 12), (25, 6.5), (29.5, 16), (27, 27.5), (22, 20)), shade="flat"),
        L("#3A3038", *[R(x, y, x + 1.6, y + 1.3) for x, y in ((9, 16), (15, 10), (20, 17), (12, 23), (24, 22), (17, 26),
                                                             (6, 20), (25, 12), (18, 7.5))], shade="flat", clip=0),
        L(WHITE, *[R(x, y, x + 1.2, y + 1.2) for x, y in ((12, 18), (22, 14), (8, 25), (21, 25), (16, 13), (27, 18))],
          shade="flat", clip=0),
    ]


@icon
def slate():
    return [
        L("#4A5268", rot_rect(16, 22, 13, 3, -6)),
        L("#5A6480", rot_rect(15, 15.5, 12, 3, 4)),
        L("#6A7494", rot_rect(16.5, 9, 11, 3, -3)),
        L("#9AA4C0", Ln([(8, 8.5), (14, 8)], 1.0), shade="flat"),
    ]


@icon
def sandstone():
    return [
        *slab("#D89A5A", "#ECBA7E"),
        L("#B8783E", Ln([(3, 18), (21, 18)], 1.2), Ln([(3, 23), (21, 23)], 1.2), Ln([(21, 18), (29, 13)], 1.2),
          Ln([(21, 23), (29, 18)], 1.2), shade="flat"),
    ]


@icon
def flint():
    return [
        L("#4A4A5A", P((4, 22), (8, 9), (17, 3.5), (27, 7), (29, 17), (21, 27), (9, 28.5))),
        L("#7A7A90", P((8, 9), (17, 3.5), (15, 13)), P((27, 7), (29, 17), (21, 14)), shade="flat"),
        L(YELLOW, star(27, 25, 4, 1.2, 4), shade="flat"),
    ]


@icon
def ruby():  # a round brilliant, top view
    pts = [(16 + 13 * math.cos(math.radians(a)), 16 + 13 * math.sin(math.radians(a))) for a in range(-90, 270, 45)]
    inner = [(16 + 6 * math.cos(math.radians(a)), 16 + 6 * math.sin(math.radians(a))) for a in range(-90, 270, 45)]
    return [
        L("#C8203A", P(pts)),
        L("#F25A6A", P(inner), shade="flat"),
        L("#8A1028", P(pts[2], pts[3], pts[4], inner[4], inner[3], inner[2]), shade="flat"),
        L("#FFD0D8", P(inner[6], inner[7], inner[0], (16, 16)), shade="flat"),
    ]


@icon
def sapphire():  # an oval cut
    return [
        L("#2050C8", E(4, 6, 28, 27)),
        L("#4A7AE8", E(9, 10, 23, 23), shade="flat"),
        L("#14308A", P((16, 16.5), (28, 16.5), (26, 23), (16, 27)), shade="flat", clip=0),
        L("#C8DCFF", P((10, 13), (14, 10.5), (16, 16.5)), shade="flat"),
    ]


@icon
def emerald():  # the step cut named after it
    return [
        L("#1E9A5A", P((8, 4), (24, 4), (28, 8), (28, 24), (24, 28), (8, 28), (4, 24), (4, 8))),
        L("#3FC07A", P((11, 8), (21, 8), (24, 11), (24, 21), (21, 24), (11, 24), (8, 21), (8, 11)), shade="flat"),
        L("#6AE0A0", R(12, 12, 20, 20), shade="flat"),
        L("#0E6A3A", P((24, 11), (28, 8), (28, 24), (24, 21)), P((11, 24), (21, 24), (24, 28), (8, 28)), shade="flat"),
        L(WHITE, Ln([(13, 14), (15.5, 14)], 1.0), shade="flat"),
    ]


@icon
def amethyst():  # a geode
    return [
        L("#8A7A70", E(2, 4, 30, 30)),
        L("#5A3A7A", E(6, 8, 26, 26), shade="flat"),
        L("#9E6ED8", P((8, 22), (11, 14), (14, 22)), P((13, 23), (16, 10), (19, 23)), P((18, 22), (21, 14), (24, 22)),
          P((10, 13), (14, 11), (12, 16)), P((19, 12), (22, 11), (21, 16))),
        L("#D8B8FA", Ln([(16, 12), (15.5, 20)], 1.0), Ln([(11, 16), (10.5, 20)], 0.9), shade="flat"),
    ]


@icon
def quartz():
    return [
        L(ROCK, E(4, 25, 28, 30)),
        L("#E4EEF4", P((6, 28), (6, 15), (9, 10), (12, 15), (12, 28)), P((20, 28), (21, 13), (24.5, 8), (27, 13), (25.5, 28))),
        L("#F4F8FC", P((12.5, 28), (12, 9), (16, 2.5), (20, 9), (19.5, 28))),
        L("#B8C8DC", P((16, 2.5), (20, 9), (19.5, 28), (16, 28)), shade="flat"),
    ]


@icon
def resin():  # sap running down bark
    return [
        L(BARK, R(3, 1, 18, 31)),
        L("#7A5028", Ln([(7, 2), (6.5, 30)], 1.2), Ln([(12, 2), (13, 30)], 1.2), shade="flat"),
        L("#F0A830", Ln([(16, 6), (19, 9), (20, 16)], 3), E(16.5, 15, 24.5, 25)),
        L("#FFE0A0", Ln([(18.5, 17.5), (19.5, 19)], 1.3), shade="flat"),
    ]


@icon
def amber():
    return [
        L("#E8901A", P((5, 14), (10, 5), (21, 3.5), (28, 11), (27, 22), (19, 29), (8, 26))),
        L("#3A2414", E(12, 13, 20, 18), Ln([(13, 15.5), (10, 13)], 0.9), Ln([(19, 15.5), (22, 13)], 0.9),
          Ln([(13, 16.5), (10, 19)], 0.9), Ln([(19, 16.5), (22, 19)], 0.9), shade="flat"),
        L("#FFD080", P((10, 5), (21, 3.5), (13, 9)), shade="flat"),
    ]


@icon
def oil():  # a black drop
    return [
        L("#2A2430", C(16, 20, 9.5), P((7.2, 17), (16, 2), (24.8, 17))),
        L("#6A4A8A", Ln([(11, 19), (12, 15)], 1.6), shade="flat"),
        L("#3A6A8A", Ln([(13, 25), (17, 26.5)], 1.2), shade="flat"),
    ]


@icon
def tar():
    return [
        L("#1E1A24", E(2, 17, 30, 30), RR(9, 6, 21, 22, 6)),
        L("#3A3444", C(9, 22, 2), C(22, 20, 1.6), shade="flat"),
        L("#5A5468", Ln([(11.5, 9), (11.5, 14)], 1.4), Ln([(5, 23), (7, 21.5)], 1.1), shade="flat"),
    ]


@icon
def sulfur():
    return [
        L(ROCK, E(3, 22, 29, 30)),
        L("#E8D020", P((5, 26), (7, 16), (11, 13), (13, 26)), P((12, 26), (15, 9), (19, 5), (21, 26)),
          P((19, 26), (22, 14), (27, 15), (27, 26))),
        L("#FFF4A0", Ln([(16, 11), (15, 20)], 1.2), Ln([(9, 17), (8.5, 22)], 1.0), shade="flat"),
    ]


@icon
def pumice():
    holes = [(10, 13, 1.4), (16, 11, 1.1), (21, 14, 1.5), (12, 19, 1.1), (18, 18, 1.4), (24, 20, 1.0), (9, 24, 1.0),
             (15, 24, 1.3), (21, 24, 1.0)]
    return [
        L("#D8D0C4", E(3, 6, 29, 29)),
        L("#9A9286", *[C(x, y, r) for x, y, r in holes], shade="flat"),
        L(LIGHTBLUE, Ln(hwave(2.5, 29.5, 28, 0.8, 2), 1.6), shade="flat"),
    ]


@icon
def magnet():
    return [
        L("#D8402E", Ln(arc(16, 13, 8.5, 180, 360), 6), Ln([(7.5, 13), (7.5, 21)], 6), Ln([(24.5, 13), (24.5, 21)], 6)),
        L(STEEL_HI, R(4.5, 21, 10.5, 28), R(21.5, 21, 27.5, 28)),
        L("#FFA090", Ln(arc(16, 13, 8.5, 200, 250), 1.2), shade="flat"),
    ]


@icon
def bone():
    return [
        L("#F0E8D4", Ln([(9, 23), (23, 9)], 4.4), C(6, 23, 3.2), C(9, 26, 3.2), C(23, 6, 3.2), C(26, 9, 3.2)),
        L(WHITE, Ln([(11, 19), (19, 11)], 1.0), shade="flat"),
    ]


# === Water ============================================================================
@icon
def ocean():
    return [
        L(DEEP, R(1, 10, 31, 30)),
        L(BLUE, P(hwave(1, 31, 12, 1.8, 2.5) + [(31, 22), (1, 22)])),
        L(LIGHTBLUE, Ln(hwave(3, 29, 18, 1.2, 2.5), 1.4), Ln(hwave(5, 27, 25, 1.2, 2, 1), 1.4), shade="flat"),
        L(WHITE, Ln(hwave(1, 31, 11, 1.8, 2.5), 1.2), shade="flat"),
    ]


@icon
def reef():
    return [
        L(DEEP, RR(1, 3, 31, 30, 3)),
        L("#F07A5A", Ln([(8, 28), (8, 18), (5, 13)], 2.2), Ln([(8, 21), (12, 15)], 2.2)),
        L("#E86AA0", C(19, 21, 4), C(23, 17, 3)),
        L("#F6D24A", E(14, 7, 23, 12), P((22, 9.5), (26, 6.5), (26, 12.5))),
        L(GREEN, Ln(vwave(27, 29, 16, 1.2, 1.5), 1.6)),
        L(SAND, R(1, 27, 31, 30), clip=0),
        L(DARK, C(16, 9, 0.8), shade="flat"),
    ]


@icon
def lagoon():
    return [
        L(SAND, E(1, 8, 31, 30)),
        L("#3FC8D0", E(6, 12, 26, 26)),
        L("#8AF0F0", Ln([(10, 18), (14, 16)], 1.3), Ln([(17, 21), (21, 19)], 1.3), shade="flat"),
        L(BARK, Ln([(25, 13), (27, 4)], 1.6)),
        L(GREEN, leaf((27, 4), (21, 6), 2), leaf((27, 4), (31, 8), 2), leaf((27, 4), (25, 0.5), 1.6)),
    ]


@icon
def delta():  # from above: a river fanning out into many mouths across a fan of land, into the sea
    return [
        L(DEEP, R(2, 14, 30, 29.5)),
        L(LIGHTBLUE, Ln(hwave(3, 9, 27, 0.6, 1), 0.9), Ln(hwave(23, 29, 27, 0.6, 1), 0.9), shade="flat"),
        L(SAND, P((9, 2), (23, 2), (29.5, 17), (25, 24), (16, 27), (7, 24), (2.5, 17))),
        L(GREEN, P((10, 2), (22, 2), (28, 16.5), (24, 22.5), (16, 25), (8, 22.5), (4, 16.5))),
        L(BLUE, Ln([(16, 2), (16, 9)], 2.6), Ln([(16, 9), (11, 15), (6, 22)], 1.8), Ln([(16, 9), (16, 26)], 1.8),
          Ln([(16, 9), (21, 15), (26, 22)], 1.8), Ln([(11, 15), (11, 25)], 1.2), Ln([(21, 15), (21, 25)], 1.2)),
        L(DARKLEAF, C(8, 13, 1.4), C(24, 13, 1.4), C(13.5, 21, 1.2), C(18.5, 21, 1.2), shade="flat"),
    ]


@icon
def spring():
    return [
        L(ROCK, E(2, 20, 30, 30), cut(E(8, 22, 24, 27))),
        L(BLUE, E(8, 22, 24, 27)),
        L(LIGHTBLUE, Ln([(16, 23), (16, 10)], 2.6), Ln([(16, 12), (11, 8), (9, 13)], 2), Ln([(16, 12), (21, 8), (23, 13)], 2)),
        L(SHINE, drop(9, 17, 0.4), drop(23, 17, 0.4), drop(16, 6, 0.5), shade="flat"),
    ]


@icon
def pond():
    return [
        L(GREEN, E(1, 10, 31, 29)),
        L(BLUE, E(4, 13, 28, 27)),
        L(LIGHTBLUE, Ln([(9, 17), (14, 16)], 1.3), shade="flat"),
        L(LIME, C(20, 21, 3), cut(P((20, 21), (24, 19), (24, 23)))),
        L(DARKLEAF, Ln([(5, 14), (4, 7)], 1.2), Ln([(7, 14), (8, 6)], 1.2), Ln([(27, 14), (28, 8)], 1.2)),
        L(BROWN, RR(3.2, 4, 4.8, 9, 0.8), RR(26.6, 4, 28.4, 8, 0.8)),
    ]


@icon
def tsunami():
    curl = Ln(spiral(13, 14, 2, 9, 0.75, a0=90), 4)
    return [
        L(DEEP, P((1, 30), (1, 17), (6, 8), (14, 4.5), (23, 7), (29, 14), (31, 30))),
        L(BLUE, curl, P((1, 30), (4, 20), (12, 22), (22, 18), (31, 22), (31, 30))),
        L(WHITE, Ln(arc(14, 14, 10, 200, 330), 1.6), C(24, 9, 1.2), C(27, 12, 1.0), shade="flat"),
        L("#E8D4A8", R(25, 25, 29, 29.5), shade="flat"),
    ]


@icon
def flood():
    w, r = house_ops(9, 9, 23, 20, 8)
    return [
        L("#E8D4A8", w),
        L("#C84A3A", r, cast=True),
        L("#7FC0F0", R(18, 11.5, 21, 14.5), shade="flat"),
        L("#5A8AB8", P(hwave(1, 31, 18, 1.2, 2.5) + [(31, 30), (1, 30)])),
        L(LIGHTBLUE, Ln(hwave(3, 29, 23, 0.8, 2.5), 1.2), shade="flat"),
    ]


@icon
def whirlpool():
    return [
        L(DEEP, E(1, 6, 31, 28)),
        L(BLUE, Ln(spiral(16, 17, 1, 13, 2.2), 2.2), shade="flat", clip=0),
        L(SHINE, Ln(spiral(16, 17, 2, 12, 1.0, a0=60), 1.2), shade="flat", clip=0),
        L("#0E2050", E(13.5, 15.5, 18.5, 18.5), shade="flat"),
    ]


@icon
def dew():
    return [
        L(LEAF, leaf((3, 28), (29, 6), 8)),
        L(DARKLEAF, Ln([(5, 26.5), (26, 8)], 1.2), shade="flat"),
        L("#BFE6FF", C(11, 17, 2.8), C(19, 15, 2.2), C(16, 23, 1.8)),
        L(WHITE, C(10, 16, 0.8), C(18.3, 14.3, 0.7), shade="flat"),
    ]


@icon
def frost():  # a leaf rimed white at the edges, ice needles bristling off it
    rim = leaf((6, 27), (26, 5), 9.5)
    pts = rim[1][3:15:3] + rim[1][20:32:3]
    needles = []
    for x, y in pts:
        dx, dy = x - 16, y - 16
        n = (dx * dx + dy * dy) ** 0.5
        needles.append(Ln([(x, y), (x + dx / n * 2.6, y + dy / n * 2.6)], 0.9))
    return [
        L(ICE, *needles, shade="flat"),
        L(WHITE, rim, shade="flat"),
        L("#5A9A8A", leaf((6, 27), (26, 5), 7.2)),
        L(WHITE, Ln([(6, 27), (24, 7)], 0.9), Ln([(12, 20), (10, 14)], 0.8), Ln([(16, 16), (21, 18)], 0.8),
          Ln([(18, 13), (16, 8)], 0.8), Ln([(13, 18.5), (18, 21.5)], 0.8), shade="flat"),
    ]


@icon
def hail():
    return [
        L(GREY, cloud_ops(16, 10, 1.0)),
        L(ICE, C(7, 22, 2.8), C(16, 26, 3.2), C(25, 21, 2.6), C(12, 18.5, 2), C(21, 28, 1.8)),
        L(WHITE, C(6.2, 21.2, 0.8), C(15, 25, 0.9), shade="flat"),
    ]


@icon
def thunder():
    rings = [Ln(arc(16, 16, r, -40, 40), 1.6) for r in (6, 10, 14)] + [Ln(arc(16, 16, r, 140, 220), 1.6) for r in (6, 10, 14)]
    return [
        L("#B8A0F0", *rings, shade="flat"),
        L(YELLOW, P((18, 2), (11, 17), (16, 17), (13, 30), (22, 13), (17, 13), (20, 2))),
    ]


@icon
def drought():
    return [
        L("#C8925A", R(1, 16, 31, 30)),
        L("#7A4A2A", Ln([(4, 18), (8, 23), (6, 28)], 1.2), Ln([(8, 23), (14, 21), (18, 26), (17, 30)], 1.2),
          Ln([(14, 21), (16, 17)], 1.2), Ln([(18, 26), (25, 24), (29, 28)], 1.2), Ln([(25, 24), (26, 17)], 1.2),
          shade="flat"),
        L(ORANGE, C(24, 7, 5.5)),
        L(YELLOW, C(24, 7, 3.5), shade="flat"),
        L("#B8A060", Ln([(6, 16), (5, 11)], 1.2), Ln([(5, 13), (3, 11)], 1.0)),
    ]


@icon
def hurricane():
    return [
        L("#D8E0EC", Ln(spiral(16, 16, 2, 12, 1.2), 4.5), Ln(spiral(16, 16, 2, 12, 1.2, a0=180), 4.5)),
        L(PALE, Ln(spiral(16, 16, 2, 12, 1.0, a0=40), 1.2), Ln(spiral(16, 16, 2, 12, 1.0, a0=220), 1.2), shade="flat"),
        L("#5A6A8A", C(16, 16, 2.6), shade="flat"),
    ]


@icon
def sandstorm():
    return [
        # a rolling wall of sand: round at the front (right), trailing off low at the back
        L("#DDB070", C(20, 13, 8.5), C(12, 16, 6.5), C(26, 19, 4.5), C(6, 20, 4), C(16, 21, 5)),
        # its swirls, dark enough to read at 1x (flat: inside the outline)
        L("#A87638", Ln(spiral(20, 13, 0.8, 5.2, 1.15, a0=200), 1.6), Ln(spiral(10.5, 18, 0.6, 3.6, 1.1, a0=200), 1.5),
          shade="flat"),
        # the dune it blows over
        L(SAND, P((1, 30), (1, 27), (8, 24.5), (15, 24.5), (22, 26), (31, 27.5), (31, 30))),
    ]


@icon
def avalanche():
    return [
        L(ROCK, P((1, 30), (12, 4), (31, 30))),
        L(WHITE, P((12, 4), (7, 15), (10, 13), (13, 16), (16, 12), (20, 18), (25, 22), (31, 30), (18, 30))),
        L(SHINE, C(23, 24, 2.6), C(27, 27, 2), C(19, 27, 2), C(29, 23, 1.4), cast=True),
    ]


@icon
def icicle():
    return [
        L("#BFE6FF", P((5, 5), (10, 5), (7.5, 21)), P((11, 5), (18, 5), (14.5, 26)), P((19, 5), (24, 5), (21.5, 17)),
          P((24, 5), (28, 5), (26, 13))),
        L(WHITE, Ln([(13.5, 7), (14, 18)], 1.0), Ln([(7, 7), (7.3, 12)], 0.9), shade="flat"),
        L(BROWN, R(2, 2, 30, 5.5)),
        L(LIGHTBLUE, drop(14.5, 29.5, 0.3), shade="flat"),
    ]


@icon
def snowball():
    return [
        L(WHITE, C(16, 17, 12)),
        L("#C8D8EC", C(11, 21, 1.6), C(20, 23, 1.3), C(22, 13, 1.1), C(15, 26, 1.0), shade="flat"),
    ]


@icon
def snowman():
    return [
        L(WHITE, C(16, 23, 7.5), C(16, 12, 5.5)),
        L(DARK, RR(10, 4.5, 22, 7, 1), R(12, 1.5, 20, 5.5)),
        L(ORANGE, P((16, 12), (21, 13.2), (16, 14))),
        L(DARK, C(14, 10.5, 0.8), C(18, 10.5, 0.8), C(16, 20, 0.8), C(16, 24, 0.8), shade="flat"),
        L(RED, R(11, 15.5, 21, 17.5), Ln([(18, 17), (19.5, 21)], 2)),
        L(BROWN, Ln([(9, 21), (3, 16)], 1.2), Ln([(23, 21), (29, 16)], 1.2)),
    ]


@icon
def wildfire():
    trees = [pine(7, 12, 17, 5.5), pine(25, 10, 19, 6)]
    return [
        L(DARKLEAF, *trees),
        L(SOIL, R(5.5, 28, 8.5, 30), R(23.5, 28, 26.5, 30)),
        *flame(16, 30, 0.95),
    ]


@icon
def fog():
    return [
        L(CLOUD, RR(2, 6, 25, 11, 2.5), RR(7, 13.5, 30, 18.5, 2.5), RR(1, 21, 22, 26, 2.5)),
        L(PALE, RR(25, 21, 31, 26, 2.5), RR(1, 13.5, 5, 18.5, 2), shade="flat"),
    ]


# === Sky ==============================================================================
@icon
def sunset():
    return [
        L("#F27A3A", C(16, 22, 10), cut(R(0, 22, 32, 32))),
        L(YELLOW, C(16, 22, 6), cut(R(0, 22, 32, 32)), shade="flat"),
        L("#8A3A7A", R(1, 22, 31, 29.5)),
        L("#F2A0A0", Ln([(6, 25), (26, 25)], 1.2), Ln([(10, 27.5), (22, 27.5)], 1.2), shade="flat"),
        L("#B8487A", RR(2, 6, 14, 10, 2), RR(19, 3, 30, 7, 2)),
    ]


@icon
def aurora():
    return [
        L("#1E2448", RR(1, 1, 31, 31, 3)),
        L("#3FE0A0", P(hwave(2, 30, 8, 2.5, 1.2) + hwave(30, 2, 18, 2, 1.2)), shade="flat"),
        L("#B07AF0", P(hwave(2, 30, 15, 2, 1.2, 1) + hwave(30, 2, 21, 1.5, 1.2, 1)), shade="flat"),
        L(DARK, P((1, 31), (1, 25), (7, 23), (13, 26), (20, 22), (31, 25), (31, 31)), shade="flat"),
        L(WHITE, C(6, 4, 0.7), C(25, 5, 0.7), C(15, 3, 0.6), shade="flat"),
    ]


@icon
def planet():
    return [
        L("#D89A5A", C(16, 16, 9.5)),
        L("#B8703A", Ln([(7, 13), (25, 13)], 1.6), Ln([(7.5, 19), (24.5, 19)], 1.6), shade="flat", clip=0),
        L("#E8D0A0", Ln(arc(16, 16, 13.5, 0, 180, ry=4.5), 2), shade="flat"),
        L("#E8D0A0", Ln(arc(16, 16, 13.5, 180, 360, ry=4.5), 2), clip=0, shade="flat"),
    ]


@icon
def comet():
    return [
        L("#7FB8F0", P((2, 4), (6, 2), (25, 19), (19, 25))),
        L(SHINE, P((5, 6), (7, 5), (23, 20), (20, 23)), shade="flat"),
        L("#BFE6FF", C(23, 23, 6.5)),
        L(WHITE, C(21.5, 21.5, 2), shade="flat"),
    ]


@icon
def space():
    return [
        L("#1A1838", RR(1, 1, 31, 31, 4)),
        L(WHITE, star(8, 8, 3, 1, 4), star(23, 12, 2.2, 0.8, 4), star(13, 22, 2.6, 0.9, 4), C(26, 25, 0.8),
          C(5, 18, 0.7), C(18, 5, 0.7), C(20, 28, 0.6), shade="flat"),
        L("#B07AF0", C(24, 20, 2.4)),
    ]


@icon
def galaxy():
    return [
        L("#6A4AB8", Ln(spiral(16, 16, 1.5, 14, 1.1), 3), Ln(spiral(16, 16, 1.5, 14, 1.1, a0=180), 3)),
        L("#C8A8F8", Ln(spiral(16, 16, 1.5, 12, 1.0, a0=10), 1.2), Ln(spiral(16, 16, 1.5, 12, 1.0, a0=190), 1.2),
          shade="flat"),
        L(YELLOW, C(16, 16, 3.2)),
        L(WHITE, C(5, 6, 0.7), C(27, 26, 0.7), shade="flat"),
    ]


@icon
def nebula():
    return [
        L("#B048A0", C(12, 13, 8), C(21, 18, 8), C(10, 22, 5)),
        L("#F07AB0", C(13, 12, 4.5), C(20, 19, 4.5), shade="flat"),
        L("#5A6AE8", C(24, 9, 4)),
        L(WHITE, star(17, 15, 3, 0.9, 4), C(8, 22, 0.8), C(25, 23, 0.8), shade="flat"),
    ]


@icon
def black_hole():
    return [
        L("#F6A524", C(16, 16, 11)),
        L("#110C18", C(16, 16, 7.5), shade="flat"),
        L("#F27A3A", Ln(arc(16, 16, 13.5, 0, 180, ry=3.5), 2.8), Ln([(2.5, 16), (6, 16)], 2.8), Ln([(26, 16), (29.5, 16)], 2.8)),
        L(YELLOW, Ln(arc(16, 16, 9.2, 200, 340), 1.3), shade="flat"),
    ]


@icon
def constellation():
    pts = [(4, 22), (10, 15), (16, 18), (22, 9), (28, 12), (25, 25)]
    return [
        L("#1E2448", RR(1.5, 2, 30.5, 30, 3)),
        L("#7FB8F0", Ln(pts[:5], 1.3), Ln([pts[2], pts[5]], 1.3), shade="flat"),
        L(GOLD, *[star(x, y, 3.6, 1.3, 4) for x, y in pts]),
    ]


@icon
def asteroid():
    return [
        L("#8A7A6A", P((3, 16), (7, 6), (17, 3), (27, 8), (29, 19), (22, 28), (10, 28))),
        L("#6A5A4C", C(11, 12, 2.4), C(20, 19, 3), C(21, 9, 1.4), C(10, 22, 1.6), shade="flat"),
        L("#B8A890", Ln([(7, 9), (11, 5)], 1.3), shade="flat"),
    ]


@icon
def night():
    return [
        L("#2A2A5A", RR(1, 1, 31, 31, 4)),
        L("#E8E0B8", C(20, 13, 8), cut(C(24, 10, 6.5))),
        L(WHITE, star(7, 8, 2.4, 0.8, 4), C(26, 25, 0.8), C(10, 18, 0.7), shade="flat"),
        L(DARK, P((1, 31), (1, 25), (6, 22), (12, 26), (18, 21), (24, 26), (31, 23), (31, 31)), shade="flat"),
        L(GOLD, R(17, 26, 19, 28), shade="flat"),
    ]
