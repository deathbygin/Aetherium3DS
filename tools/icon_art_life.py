"""Icon designs, part 3: plants, fruit and vegetables, and the places they grow.

Same rules and tools as tools/icon_art.py; tools/gen_icons.py loads every part.
"""
from icon_art import *  # noqa: F401,F403

ORANGE_FRUIT = "#F28A1E"


def stalk(x0, y0, x1, y1, w=1.8, col=GREEN):
    return L(col, Ln([(x0, y0), (x1, y1)], w))


@icon
def sprout():
    return [
        L(SOIL, mound(6, 26, 22)),
        L(LIME, Ln([(16, 23), (16, 13)], 1.8), leaf((16, 14), (8, 9), 3.2), leaf((16, 13), (24.5, 8), 3.2)),
        L(GREEN, Ln([(16, 14), (11, 11)], 0.9), Ln([(16, 13), (21.5, 10)], 0.9), shade="flat"),
    ]


@icon
def vine():
    leaves = [leaf((14, 7), (7, 4), 2.6), leaf((18, 13), (25, 10), 2.6), leaf((14, 19), (7, 17), 2.6),
              leaf((18, 25), (25, 23), 2.6)]
    return [
        L(DARKLEAF, Ln(vwave(16, 2, 30, 2.5, 2), 1.8)),
        L(LEAF, *leaves),
        L(LIME, Ln(spiral(24, 17, 0.5, 2.5, 1.2), 0.9), Ln(spiral(8, 11, 0.5, 2.5, 1.2), 0.9), shade="flat"),
    ]


@icon
def bush():
    return [
        L(DARKLEAF, C(9, 19, 7), C(23, 19, 7), C(16, 13, 8), RR(4, 18, 28, 28, 4)),
        L(LEAF, C(12, 13, 3), C(20, 15, 3), C(9, 21, 2.4), shade="flat"),
    ]


@icon
def fern():
    fronds = []
    for ang, length in ((-90, 13), (-130, 12), (-50, 12), (-160, 10), (-20, 10)):
        a = math.radians(ang)
        fronds.append(leaf((16, 28), (16 + length * 1.1 * math.cos(a), 28 + length * 1.85 * math.sin(a)), 3.6, 20))
    return [
        L(GREEN, *fronds),
        L(DARKLEAF, Ln([(16, 28), (16, 6)], 0.9), Ln([(16, 28), (7, 11)], 0.9), Ln([(16, 28), (25, 11)], 0.9),
          shade="flat"),
    ]


@icon
def reed():
    return [
        L(BLUE, R(2, 24, 30, 30)),
        L("#7A9A3A", Ln([(9, 29), (9, 8)], 1.6), Ln([(16, 29), (16.5, 5)], 1.6), Ln([(23, 29), (23, 10)], 1.6),
          leaf((16, 25), (25, 15), 1.6), leaf((9, 26), (3, 16), 1.6)),
        L("#7A4A2A", RR(7.8, 6, 10.2, 13, 1.1), RR(15.3, 3, 17.7, 10, 1.1), RR(21.8, 8, 24.2, 15, 1.1)),
        L(LIGHTBLUE, Ln(hwave(3, 29, 26.5, 0.6, 2), 1.0), shade="flat"),
    ]


@icon
def bamboo():
    stems = []
    for x, top in ((9, 3), (17, 6), (25, 2)):
        stems += [RR(x - 2.2, top, x + 2.2, 30, 1)]
    joints = [Ln([(x - 2.4, y), (x + 2.4, y)], 1.2) for x, ys in ((9, (10, 18, 25)), (17, (12, 20, 26)), (25, (9, 16, 23)))
              for y in ys]
    return [
        L("#7AB83A", *stems),
        L("#4A8A2A", *joints, shade="flat"),
        L(LEAF, leaf((9, 10), (3, 6), 1.8), leaf((25, 16), (31, 12), 1.8)),
    ]


@icon
def lily():  # a water lily on its pad
    return [
        L(GREEN, E(2, 17, 30, 29), cut(P((16, 23), (30, 18), (30, 23)))),
        L("#F4E8F4", leaf((16, 21), (8, 10), 3.2), leaf((16, 21), (24, 10), 3.2), leaf((16, 21), (16, 6), 3.2)),
        L("#F0A0C8", leaf((16, 21), (10.5, 13), 2.2), leaf((16, 21), (21.5, 13), 2.2), shade="flat"),
        L(GOLD, C(16, 19, 2)),
    ]


@icon
def rose():
    return [
        L(GREEN, Ln([(16, 17), (16, 30)], 2), leaf((16, 25), (9, 21), 2.6), leaf((16, 22), (23, 19), 2.6)),
        L("#C8203A", C(16, 10, 7.5)),
        L("#8A1028", Ln(spiral(16, 10, 0.5, 5.5, 1.6), 1.2), shade="flat"),
        L("#F25A6A", Ln(arc(16, 10, 6.4, 200, 250), 1.2), shade="flat"),
    ]


@icon
def sunflower():
    petals = [leaf((16 + 5 * math.cos(math.radians(a)), 12 + 5 * math.sin(math.radians(a))),
                   (16 + 11.5 * math.cos(math.radians(a)), 12 + 11.5 * math.sin(math.radians(a))), 2.6)
              for a in range(0, 360, 30)]
    return [
        L(GREEN, Ln([(16, 18), (16, 30)], 2.2), leaf((16, 27), (24, 22), 3)),
        L(GOLD, *petals),
        L(WOOD_DEEP, C(16, 12, 5.5)),
        L("#7A5028", C(14.5, 10.5, 1), C(17.5, 13.5, 1), C(17.5, 10.5, 1), C(14.5, 13.5, 1), shade="flat"),
    ]


@icon
def pine_():
    return [
        L(SOIL, R(14, 25, 18, 30)),
        L(DARKLEAF, pine(16, 2, 24, 11)),
        L(WHITE, P((16, 2), (13, 7), (19, 7)), shade="flat"),
    ]


@icon
def palm_tree():
    return [
        L(BARK, Ln([(13, 28.5), (15, 20), (19, 10)], 3)),
        L("#7A4A22", Ln([(12, 26), (15, 26)], 0.9), Ln([(13.6, 21), (16.4, 21.6)], 0.9), Ln([(16, 16), (18.6, 16.8)], 0.9),
          shade="flat"),
        L(GREEN, leaf((19, 9), (6, 10.5), 3.2), leaf((19, 9), (29, 13), 3.2), leaf((19, 9), (11, 3), 2.8),
          leaf((19, 9), (27, 3.5), 2.8)),
        L("#7A4A22", C(17, 12, 1.8), C(21, 12, 1.8)),
    ]


@icon
def willow():
    strands = [Ln(vwave(x, 8, 28 - abs(x - 16) * 0.4, 0.6, 1), 1.8) for x in (5, 9, 13, 19, 23, 27)]
    return [
        L(SOIL, R(14, 14, 18, 30)),
        L("#7AB84A", *strands),
        L("#5A9A3A", E(3, 2, 29, 14)),
    ]


@icon
def root():
    return [
        L(SOIL, Ln([(16, 3.5), (16, 13)], 4), Ln([(16, 11), (9, 18), (5, 28)], 2.4), Ln([(16, 12), (22, 19), (27, 28)], 2.4),
          Ln([(16, 13), (16, 22), (14, 29)], 2.2), Ln([(9, 18), (4, 19)], 1.4), Ln([(22, 19), (28, 18)], 1.4)),
        L("#A87A52", Ln([(15, 4), (15, 9)], 0.9), shade="flat"),
    ]


@icon
def leaf_():
    return [
        L("#E89A2A", leaf((5, 27), (28, 4), 9)),
        L("#B8601A", Ln([(5, 27), (25, 7)], 1.3), Ln([(12, 20), (11, 12)], 1.0), Ln([(17, 15), (16, 8)], 1.0),
          Ln([(13, 19), (21, 19)], 1.0), Ln([(18, 14), (24, 14)], 1.0), shade="flat"),
        L(BARK, Ln([(2, 30), (6, 26)], 1.4)),
    ]


@icon
def pinecone():
    scales = [E(x - 3.2, y - 2.2, x + 3.2, y + 2.2) for y, xs in ((9, (16,)), (13, (12.5, 19.5)), (17.5, (11, 16, 21)),
                                                                   (22, (12.5, 19.5)), (26, (16,)))
              for x in xs]
    return [
        L("#8A5A2A", E(8, 5, 24, 30)),
        L("#B8834A", *scales, shade="flat", clip=0),
        L("#5A3A1A", *[Ln([(x - 2.4, y + 1.6), (x + 2.4, y + 1.6)], 0.9) for y, xs in ((9, (16,)), (13, (12.5, 19.5)),
                                                                                    (17.5, (11, 16, 21)), (22, (12.5, 19.5)))
                       for x in xs], shade="flat"),
        L(GREEN, Ln([(16, 5), (16, 2)], 1.6)),
    ]


@icon
def seaweed():
    return [
        L(BLUE, R(2, 26, 30, 30)),
        L("#3A8A5A", Ln(vwave(9, 4, 28, 2, 1.5), 3), Ln(vwave(17, 8, 28, 2, 1.3, 1.5), 3), Ln(vwave(24, 3, 28, 1.8, 1.7), 3)),
        L("#6AC08A", C(9, 10, 1.4), C(24, 8, 1.4), C(17, 15, 1.2), shade="flat"),
    ]


@icon
def flytrap():
    return [
        L(GREEN, Ln([(16, 18), (16, 30)], 2), leaf((16, 28), (7, 24), 2.6), leaf((16, 27), (25, 23), 2.6)),
        L("#5FAF45", P((16, 18), (5, 13), (8, 6), (16, 12)), P((16, 18), (27, 13), (24, 6), (16, 12))),
        L("#D8403A", P((15, 16), (8, 12), (10, 8), (16, 13)), P((17, 16), (24, 12), (22, 8), (16, 13)), shade="flat"),
        L(WHITE, *[Ln([(x, y), (x - 1.5, y - 2.5)], 0.8) for x, y in ((6.5, 9), (9, 6.5))],
          *[Ln([(x, y), (x + 1.5, y - 2.5)], 0.8) for x, y in ((25.5, 9), (23, 6.5))], shade="flat"),
    ]


@icon
def pollen():
    return [
        L("#F6C624", C(9, 11, 4), C(21, 9, 3.2), C(15, 20, 4.6), C(24, 22, 3)),
        L("#D89A10", *[C(x + dx, y + dy, 0.7) for x, y in ((9, 11), (15, 20)) for dx, dy in ((-1.5, -1), (1.5, 1), (0, 1.8))],
          shade="flat"),
        L(YELLOW, C(5, 24, 1.2), C(27, 14, 1.2), C(28, 4, 1), shade="flat"),
    ]


@icon
def jungle():  # a thick canopy, vines hanging from it, big leaves below
    return [
        L(DARKLEAF, C(7, 8.5, 5), C(16, 7, 5.5), C(25, 8.5, 5), R(2.5, 8.5, 29.5, 13)),
        L(BARK, R(6.5, 12, 9.5, 30), R(22.5, 12, 25.5, 30)),
        L(LIME, Ln(vwave(13, 12, 23, 0.8, 1.5), 1.1), Ln(vwave(18.5, 12, 19, 0.8, 1.5, 1), 1.1),
          Ln(vwave(28, 12, 21, 0.7, 1), 1.1), Ln(vwave(4, 12, 17, 0.7, 1), 1.1), shade="flat"),
        L(GREEN, leaf((16, 29.5), (3.5, 20), 3.8), leaf((16, 29.5), (28.5, 20), 3.8), leaf((16, 29.5), (9.5, 15.5), 3.2),
          leaf((16, 29.5), (22.5, 15.5), 3.2)),
        L(DARKLEAF, Ln([(16, 30), (4, 21)], 0.7), Ln([(16, 30), (28, 21)], 0.7), Ln([(16, 30), (10.5, 17)], 0.7),
          Ln([(16, 30), (21.5, 17)], 0.7), shade="flat"),
        L(RED, C(5, 16, 1.6), C(27, 15, 1.4)),
        L(GOLD, C(5, 16, 0.6), C(27, 15, 0.6), shade="flat"),
    ]


@icon
def meadow():
    return [
        L(GREEN, mound(1.5, 30.5, 15)),
        L(LIME, *[Ln([(x, 26), (x + 1, 21)], 1.2) for x in (5, 11, 21, 27)], shade="flat"),
        L(WHITE, C(8, 19, 1.8), C(23, 21, 1.8)),
        L("#E86AA0", C(15, 23, 1.8), C(27, 25, 1.6)),
        L(GOLD, C(8, 19, 0.7), C(23, 21, 0.7), shade="flat"),
        L(YELLOW, C(17, 17, 1.6)),
    ]


@icon
def garden():
    return [
        L(SOIL, R(2, 22, 30, 29)),
        L(BROWN, *[R(x, 18, x + 2, 30) for x in (2.5, 8, 13.5, 19, 24.5)], R(2, 20, 30, 22), cast=True),
        L(GREEN, Ln([(7, 18), (7, 9)], 1.4), Ln([(16, 18), (16, 6)], 1.4), Ln([(25, 18), (25, 10)], 1.4)),
        L("#E86AA0", C(7, 8, 3)),
        L(GOLD, C(16, 5, 3)),
        L("#9A6ED8", C(25, 9, 3)),
    ]


@icon
def orchard():
    trees = []
    for x in (8, 24):
        trees += [C(x, 11, 6.5)]
    return [
        L(SOIL, R(6.5, 16, 9.5, 28), R(22.5, 16, 25.5, 28)),
        L(GREEN, *trees),
        L(RED, C(6, 9, 1.3), C(10, 13, 1.3), C(9, 7.5, 1.1), C(22, 13, 1.3), C(26, 9, 1.3), C(24, 6.5, 1.1)),
        L(LIME, R(2, 27, 30, 30)),
    ]


@icon
def savanna():
    return [
        L("#E0B850", mound(1.5, 30.5, 22)),
        L("#B8902E", *[Ln([(x, 28), (x + 0.6, 24)], 1.0) for x in (4, 9, 21, 26)], shade="flat"),
        L(BARK, Ln([(16, 27), (16, 13)], 2), Ln([(16, 16), (11, 12)], 1.4), Ln([(16, 16), (21, 12)], 1.4)),
        L("#6A9A3A", E(4, 6, 28, 14), cut(R(0, 11.5, 32, 32))),
        L("#6A9A3A", RR(4, 9, 28, 12.5, 2)),
    ]


@icon
def tundra():  # flat, mossy and cold: snow patches, a few rocks and low red shrubs, peaks far behind
    return [
        L(PALE, P((2, 17), (9, 7), (15, 14), (21, 5), (30, 17))),
        L(WHITE, P((7, 9.5), (9, 7), (11, 9.5), (9.5, 10.5)), P((18.5, 8), (21, 5), (23.5, 8), (21, 9)), shade="flat"),
        L("#8A9A5E", R(2, 16, 30, 29.5)),
        L(WHITE, E(3, 18, 13, 21.5), E(17, 24, 28, 27.5), E(21, 17.5, 28, 19.5), shade="flat"),
        L(ROCK, E(13, 19, 18.5, 23.5), E(5, 24, 9, 27)),
        L("#B85A3A", C(24, 22, 1.6), C(11, 26, 1.4), C(28.5, 24, 1.2), C(18, 27.5, 1.2)),
        L("#A87AB8", C(14, 26.5, 0.8), C(26, 21, 0.8), shade="flat"),
    ]


@icon
def hay():  # a round bale
    return [
        L("#E0B850", C(16, 18, 12), cut(R(0, 29.5, 32, 32))),
        L("#B8902E", Ln(spiral(16, 18, 0.6, 9, 2.2), 1.2), shade="flat", clip=0),
        L(YELLOW, Ln([(6, 10), (4, 7)], 1.0), Ln([(25, 9), (28, 7)], 1.0), shade="flat"),
    ]


@icon
def herb():  # a sprig in a little pot
    return [
        L("#C56A3A", P((9, 19), (23, 19), (21, 30), (11, 30))),
        L("#A84A2A", R(8, 18, 24, 21.5)),
        L("#5FAF45", leaf((16, 18), (8, 8), 3.2), leaf((16, 18), (24, 7), 3.2), leaf((16, 18), (16, 3), 3)),
        L(DARKLEAF, Ln([(16, 18), (16, 6)], 0.9), shade="flat"),
    ]


@icon
def cotton():
    return [
        L(BARK, Ln([(16, 30), (16, 18)], 1.8), Ln([(16, 22), (24, 17)], 1.4)),
        L(WHITE, C(12, 11, 5), C(20, 11, 5), C(16, 6.5, 4.6), C(16, 14, 4.6), C(25.5, 15, 3.4)),
        L("#7A4A22", P((10, 16), (16, 19.5), (22, 16), (16, 15.5)), P((23, 18), (28, 18), (25.5, 16)), shade="flat"),
    ]


@icon
def sugarcane():
    stems = [RR(x - 2, top, x + 2, 30, 1) for x, top in ((9, 6), (16, 3), (23, 8))]
    joints = [Ln([(x - 2.2, y), (x + 2.2, y)], 1.1) for x, ys in ((9, (13, 21)), (16, (10, 18, 25)), (23, (15, 23))) for y in ys]
    return [
        L("#C8B060", *stems),
        L("#8A7A3A", *joints, shade="flat"),
        L(GREEN, leaf((16, 4), (7, 2), 1.6), leaf((16, 4), (26, 3), 1.6), leaf((23, 9), (30, 6), 1.4)),
    ]


@icon
def mold():  # an old slice of bread, gone fuzzy green, with spore stalks sticking up
    crust = [C(9, 11, 6.5), C(23, 11, 6.5), R(4, 11, 28, 29.5)]
    return [
        L("#5AA060", Ln([(9, 9), (8, 2.5)], 0.8), Ln([(13, 8), (14, 1.8)], 0.8), Ln([(20, 9), (21, 3)], 0.8), shade="flat"),
        L("#C8E8B0", C(8, 2.5, 1.2), C(14, 2, 1.2), C(21, 3, 1.2), shade="flat"),
        L("#B8742E", *crust),
        L("#F4D898", C(9, 11.5, 4.5), C(23, 11.5, 4.5), R(6.5, 11.5, 25.5, 27), shade="flat"),
        L("#4E8A4A", C(10, 11, 4.5), C(15, 9, 3), C(9, 18, 3), C(20, 21, 4.5), C(24, 17, 2.4), C(13, 25, 2), clip=2),
        L("#8AC878", C(9, 9.5, 1.3), C(14, 8, 1), C(19, 19.5, 1.5), C(8, 17, 1), C(23, 16, 0.9), shade="flat"),
    ]


@icon
def apple():
    return [
        L("#8FC23A", C(12, 18, 7.5), C(20, 18, 7.5), C(16, 22, 7)),
        L(SOIL, Ln([(16, 12), (15, 5.5)], 2)),
        L(GREEN, leaf((15.5, 7.5), (7, 4.5), 2.6)),
        L("#D8402E", C(21, 21, 3.4), shade="flat", clip=0),
        L(WHITE, Ln([(9.5, 15), (10.5, 13)], 1.5), shade="flat"),
    ]


@icon
def coconut():
    return [
        L("#7A4A22", C(13, 17, 11)),
        L("#F4F0E4", C(22, 20, 7.5), cut(C(22, 20, 6))),
        L(WHITE, C(22, 20, 6), shade="flat"),
        L(WOOD_DEEP, C(9, 13, 1.2), C(12, 10, 1.2), C(12, 15, 1.2), shade="flat"),
        L("#A87A52", Ln([(5, 20), (8, 25)], 1.0), shade="flat"),
    ]


@icon
def berry():  # blueberries
    return [
        L("#3A4AB8", C(10, 19, 6), C(21, 21, 6), C(16, 12, 6)),
        L("#1E2A7A", P((16, 7.5), (14.5, 9), (17.5, 9)), P((10, 14.5), (8.5, 16), (11.5, 16)), P((21, 16.5), (19.5, 18), (22.5, 18)),
          shade="flat"),
        L(GREEN, leaf((16, 6), (23, 2.5), 2)),
        L("#9AA8F0", C(13.5, 10.5, 1), C(7.5, 17.5, 1), C(18.5, 19.5, 1), shade="flat"),
    ]


@icon
def grape():
    pos = [(10, 10), (16, 10), (22, 10), (13, 15), (19, 15), (10, 20) if False else (16, 20), (13, 25), (19, 25) if False
           else (16, 28)]
    pos = [(9, 11), (15, 11), (21, 11), (12, 16.5), (18, 16.5), (24, 15), (15, 22), (21, 21.5), (17.5, 27)]
    return [
        L(BARK, Ln([(15, 8), (17, 2)], 1.6)),
        L(GREEN, leaf((17, 4), (26, 3), 2.8)),
        L("#7A3AA0", *[C(x, y, 3.4) for x, y in pos]),
        L("#C8A0E8", *[C(x - 1, y - 1, 0.8) for x, y in pos], shade="flat"),
    ]


@icon
def orange():
    return [
        L(ORANGE_FRUIT, C(16, 18, 11)),
        L("#C86A10", C(12, 20, 0.6), C(19, 23, 0.6), C(21, 14, 0.6), C(14, 25, 0.6), shade="flat"),
        L(GREEN, leaf((16, 8), (24, 4), 2.6)),
        L(SOIL, C(16, 7.8, 1.2)),
        L("#FFD09A", Ln([(9, 15), (10.5, 12)], 1.5), shade="flat"),
    ]


@icon
def pumpkin():
    return [
        L("#E8801E", E(3, 10, 17, 29), E(15, 10, 29, 29), E(9, 9, 23, 29.5)),
        L("#B85A10", Ln([(10, 11), (9.5, 28)], 1.0), Ln([(22, 11), (22.5, 28)], 1.0), shade="flat"),
        L(DARKLEAF, R(14.5, 4, 17.5, 11)),
        L(GREEN, leaf((17, 8), (25, 5), 2.4)),
    ]


@icon
def tomato():
    return [
        L("#E23A2B", E(4, 9, 28, 29)),
        L(GREEN, star(16, 10, 6, 2, 5), Ln([(16, 9), (16, 4)], 1.6)),
        L("#FF9A8A", Ln([(9, 15), (10, 13)], 1.5), shade="flat"),
    ]


@icon
def carrot():
    return [
        L(LEAF, leaf((19, 10), (22, 1.5), 2.2), leaf((19, 10), (29, 5), 2.2), leaf((19, 10), (14, 2), 2)),
        L("#F2821E", P((14, 8.5), (24, 12), (6, 30))),
        L("#B85A10", Ln([(14, 14), (17, 15)], 1.0), Ln([(11, 19), (14, 20)], 1.0), Ln([(9, 24), (11, 25)], 1.0), shade="flat"),
    ]


@icon
def potato():
    return [
        L("#C8A060", E(3, 8, 28, 27), E(10, 15, 30, 29)),
        L("#8A6A3A", C(10, 13, 1), C(18, 18, 1), C(24, 23, 1), C(12, 21, 0.9), C(21, 11, 0.9), shade="flat"),
    ]


@icon
def corn():
    kern = [C(x, y, 1.2) for y in range(7, 25, 3) for x in (13.5, 16.5, 19.5) if not (y > 21 and x != 16.5)]
    return [
        L(GREEN, leaf((16, 30), (6, 9), 4), leaf((16, 30), (26, 9), 4)),
        L(GOLD, E(11.5, 3, 20.5, 27)),
        L(YELLOW, *kern, shade="flat"),
        L(LEAF, leaf((16, 30), (11, 15), 2.8), leaf((16, 30), (21, 15), 2.8), cast=True),
    ]


@icon
def rice():  # a bowl of it
    return [
        L(WHITE, E(5, 6, 27, 18)),
        L(STEEL_HI, *[E(x, y, x + 2.8, y + 1.6) for x, y in ((9, 9), (14, 8), (19, 9.5), (11, 12.5), (17, 12))], shade="flat"),
        L("#3A6AC8", P((3, 15), (29, 15), (24, 27), (8, 27)), R(11, 26, 21, 29)),
        L("#E8EEF8", Ln([(6, 19), (26, 19)], 1.0), shade="flat"),
    ]


@icon
def bean():  # a pod, opened
    return [
        L("#6AAF3A", E(3, 10, 29, 22), P((28, 15), (31, 12), (29, 18))),
        L("#C8E08A", E(5.5, 12.5, 26.5, 19.5), shade="flat"),
        L("#7A3A2A", E(7, 13, 12, 19), E(13.5, 13, 18.5, 19), E(20, 13, 25, 19)),
        L("#C88A7A", C(9, 14.8, 0.8), C(15.5, 14.8, 0.8), C(22, 14.8, 0.8), shade="flat"),
    ]
