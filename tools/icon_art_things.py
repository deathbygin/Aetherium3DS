"""Icon designs, part 6: crafts, tools and everyday things.

Same rules and tools as tools/icon_art.py; tools/gen_icons.py loads every part.
"""
from icon_art import *  # noqa: F401,F403

HANDLE = BARK
PAPER, PAPER_LINE = "#F4F0E4", "#C8C0A8"


# === Crafts and materials ============================================================
@icon
def rope():  # a coil
    return [
        L("#C8A060", Ln(spiral(16, 15, 2, 11, 2.2), 3)),
        L("#8A6A3A", *[Ln([(16 + r * math.cos(math.radians(a)), 15 + r * math.sin(math.radians(a))),
                            (16 + (r + 1.5) * math.cos(math.radians(a + 10)), 15 + (r + 1.5) * math.sin(math.radians(a + 10)))], 0.8)
                       for r in (5, 8, 10.5) for a in range(0, 360, 50)], shade="flat", clip=0),
        L("#C8A060", Ln([(26, 17), (28, 24), (25, 29)], 3)),
    ]


@icon
def thread():  # a wooden spool of red thread with a needle-end
    return [
        L(HANDLE, RR(8, 4, 24, 8, 1.5), RR(8, 24, 24, 28, 1.5)),
        L("#D8402E", R(10, 8, 22, 24)),
        L("#F28070", *[Ln([(10, y), (22, y + 1)], 0.8) for y in (10, 14, 18, 22)], shade="flat", clip=1),
        L("#D8402E", Ln([(22, 20), (26, 24), (28, 30)], 1.0)),
    ]


@icon
def fabric():  # a folded stack
    return [
        L("#3A7AC8", RR(4, 21, 28, 28, 2)),
        L("#E8A030", RR(5, 14, 27, 21, 2), cast=True),
        L("#C8402E", RR(4, 7, 28, 14, 2), cast=True),
        L("#F28070", Ln([(7, 10.5), (25, 10.5)], 0.8), shade="flat"),
        L("#FFD080", Ln([(8, 17.5), (24, 17.5)], 0.8), shade="flat"),
    ]


@icon
def clothes():  # a T-shirt
    return [
        L("#3AA08A", P((10, 4), (13, 6), (19, 6), (22, 4), (30, 9), (27, 15), (24, 13), (24, 29), (8, 29), (8, 13), (5, 15),
                       (2, 9))),
        L("#2A7A68", Ln(arc(16, 4.5, 3, 20, 160), 1.2), shade="flat"),
        L("#7AD0B8", Ln([(11, 16), (11, 25)], 1.1), shade="flat"),
    ]


@icon
def paper():
    return [
        L(PAPER, P((6, 3), (21, 3), (27, 9), (27, 29), (6, 29))),
        L(PAPER_LINE, P((21, 3), (21, 9), (27, 9)), shade="flat"),
        L(PAPER_LINE, *[Ln([(9, y), (24, y)], 1.0) for y in (14, 18, 22, 26)], shade="flat"),
    ]


@icon
def book():
    return [
        L(PAPER, RR(7, 6, 27, 29, 1.5)),
        L(PAPER_LINE, *[Ln([(8, y), (26, y)], 0.7) for y in (26.5, 27.8)], shade="flat"),
        L("#8A2A3A", RR(5, 3, 25, 26, 2)),
        L(GOLD, R(9, 8, 21, 10), R(9, 19, 21, 20.5), shade="flat"),
        L("#5A1A28", R(5, 3, 8, 26), shade="flat", clip=2),
    ]


@icon
def ink():  # an inkwell
    return [
        L("#2A3A6A", E(5, 13, 27, 30), cut(R(0, 28.5, 32, 32)), RR(11, 8, 21, 15, 1.5)),
        L(DARK, E(12, 7, 20, 10), shade="flat"),
        L("#5A7AC8", Ln([(9, 19), (10, 16.5)], 1.4), shade="flat"),
        L("#2A3A6A", drop(25, 6, 0.5)),
    ]


@icon
def pen():  # a quill
    return [
        L(WHITE, leaf((10, 22), (27, 3), 5.5)),
        L(STEEL_HI, Ln([(9, 23), (25, 5)], 1.0), shade="flat"),
        L(DARK, Ln([(4, 29), (10, 22)], 1.6)),
        L("#2A3A6A", Ln([(3, 30), (8, 29)], 1.0), shade="flat"),
    ]


@icon
def paint():  # a pot of it with a drip
    return [
        L("#8C96A8", Ln(arc(16, 12, 10, 180, 360), 1.2)),
        L(STEEL_HI, RR(6, 12, 26, 29.5, 2)),
        L("#3A7AE8", E(6, 10, 26, 15), R(9, 12, 12, 20), C(10.5, 20, 1.5), R(18, 12, 20.5, 17), C(19.25, 17, 1.25)),
        L("#8AB8FF", E(9, 11, 18, 13), shade="flat"),
    ]


@icon
def brush():
    return [
        L(HANDLE, Ln([(18, 14), (28, 4)], 3)),
        L(STEEL, rot_rect(15.5, 16.5, 3, 3, 45)),
        L("#E8C070", P((13, 15), (17, 19), (10, 27), (4, 28), (5, 22))),
        L("#E2452B", P((7.5, 24.5), (10, 27), (4, 28), (5, 22)), shade="flat"),
    ]


@icon
def painting():
    return [
        L(GOLD, RR(2, 4, 30, 28, 1.5)),
        L("#9FD8F4", R(5, 7, 27, 25)),
        L(GREEN, P((5, 25), (5, 19), (12, 14), (19, 20), (23, 17), (27, 20), (27, 25))),
        L(YELLOW, C(21, 11, 2.4)),
        L("#B8862A", Ln([(2, 4), (5, 7)], 1), Ln([(30, 28), (27, 25)], 1), shade="flat"),
    ]


@icon
def candle():
    return [
        L(STEEL_HI, E(5, 24, 27, 30)),
        L("#F4EEDC", R(11, 12, 21, 27)),
        L(WHITE, Ln([(13, 14), (13, 24)], 1.0), shade="flat"),
        L("#E8E0C0", RR(16, 12, 19, 17, 1.4)),
        L(DARK, Ln([(16, 12), (16, 9)], 0.9), shade="flat"),
        L(ORANGE, drop(16, 7.5, 0.75)),
        L(YELLOW, drop(16, 8, 0.4), shade="flat"),
    ]


@icon
def soap():
    return [
        L("#E8A0C8", RR(4, 13, 26, 27, 4)),
        L("#FFD0E8", RR(6, 13, 24, 18, 3), shade="flat"),
        L("#E4F2FF", C(22, 8, 4.4), C(28, 13, 2.4), C(11, 7, 2.6)),
        L(WHITE, C(20.6, 6.6, 1.1), C(10.3, 6.2, 0.7), shade="flat"),
    ]


@icon
def basket():
    return [
        L(WOOD, Ln(arc(16, 14, 10, 180, 360), 2)),
        L(WOOD_LIGHT, P((4, 13), (28, 13), (25, 29), (7, 29))),
        L(WOOD_DARK, *[Ln([(x, 13), (x - (x - 16) * 0.12, 29)], 0.9) for x in (9, 13, 16, 19, 23)],
          *[Ln([(4.6, y), (27.4, y)], 0.9) for y in (17, 21, 25)], shade="flat", clip=1),
        L(RED, C(12, 11, 3)),
        L(GREEN, C(19, 11, 3)),
    ]


@icon
def barrel():
    return [
        L(WOOD, E(6, 3, 26, 9), P((6, 6), (26, 6), (28, 16), (26, 26), (6, 26), (4, 16)), E(6, 23, 26, 29)),
        L(WOOD_DEEP, Ln([(10, 8), (9, 27)], 0.8), Ln([(16, 9), (16, 28)], 0.8), Ln([(22, 8), (23, 27)], 0.8),
          shade="flat", clip=0),
        L(STEEL, Ln([(5.2, 11), (26.8, 11)], 1.8), Ln([(5.2, 21), (26.8, 21)], 1.8), clip=0),
        L(WOOD_LIGHT, E(8, 3.8, 24, 8.2), shade="flat"),
    ]


@icon
def nail():
    return [
        L(STEEL, P((14, 8), (18, 8), (17.6, 24), (16, 30), (14.4, 24)), RR(9, 4, 23, 8.5, 1.5)),
        L(STEEL_HI, Ln([(15.5, 10), (15.5, 22)], 1.0), shade="flat"),
    ]


@icon
def chain():
    links = [E(2, 12, 14, 20), E(18, 12, 30, 20)]
    return [
        L(STEEL, *links, cut(E(5, 14.5, 11, 17.5)), cut(E(21, 14.5, 27, 17.5))),
        L(IRON, E(10, 13.5, 22, 18.5), cut(R(12.5, 14.8, 19.5, 17.2))),
        L(STEEL_HI, Ln([(5, 13.5), (9, 13)], 0.9), Ln([(21, 13.5), (25, 13)], 0.9), shade="flat"),
    ]


@icon
def wire():
    return [
        L("#C8703A", Ln(spiral(16, 15, 1.5, 11, 2.3), 1.8)),
        L("#C8703A", Ln([(26, 18), (29, 26)], 1.8)),
        L("#FFD0A0", Ln(arc(16, 15, 9.5, 200, 240), 0.9), shade="flat"),
    ]


@icon
def coin():
    return [
        L("#D8A020", C(16, 16, 12.5)),
        L(GOLD, C(16, 16, 9.5), shade="flat"),
        L("#D8A020", star(16, 16, 6, 2.6, 5), shade="flat"),
        L("#FFF0A0", Ln(arc(16, 16, 11, 200, 250), 1.2), shade="flat"),
    ]


@icon
def ring():
    return [
        L(GOLD, E(5, 11, 27, 30), cut(E(9, 15.5, 23, 26.5))),
        L("#9FE4F4", P((11, 9), (14, 5), (18, 5), (21, 9), (16, 15))),
        L("#E4FAFF", P((14, 5), (16, 9), (11, 9)), shade="flat"),
        L("#FFF0A0", Ln(arc(16, 20.5, 9.5, 200, 240, ry=8.5), 1.0), shade="flat"),
    ]


@icon
def necklace():
    pts = arc(16, 8, 12, 15, 165, 12, 15)
    return [
        L("#B8A890", Ln(arc(16, 8, 12, 0, 180, 20, 15), 0.8), shade="flat"),
        L("#F4F0F8", *[C(x, y, 2.2) for x, y in pts]),
        L("#E8C8D8", *[C(x + 0.6, y + 0.6, 0.9) for x, y in pts], shade="flat"),
    ]


@icon
def mirror():  # a hand mirror
    return [
        L(GOLD, Ln([(16, 20), (16, 29.5)], 3.4), E(5, 2, 27, 22)),
        L("#C8E4F8", E(8, 5, 24, 19)),
        L(WHITE, Ln([(11, 12), (15, 7.5)], 1.6), Ln([(14, 14), (17, 10.5)], 1.0), shade="flat"),
    ]


@icon
def bottle():
    return [
        L("#8AD0B8", RR(8, 13, 24, 29.5, 3), P((8, 15), (13, 9), (19, 9), (24, 15)), R(13, 4, 19, 10)),
        L("#3A9AD8", RR(8.6, 18, 23.4, 29, 2.5), shade="flat", clip=0),
        L(BARK, R(12.5, 2, 19.5, 5.5)),
        L(WHITE, Ln([(11, 16), (11, 26)], 1.2), shade="flat"),
    ]


@icon
def plastic():  # a toy brick
    return [
        L("#E2352B", P((3, 15), (17, 21), (17, 29), (3, 23))),
        L("#B8202A", P((17, 21), (29, 15), (29, 23), (17, 29)), shade="flat"),
        L("#F2604A", P((3, 15), (15, 9), (29, 15), (17, 21))),
        L("#F2604A", *[E(x - 3, y - 2, x + 3, y + 1.5) for x, y in ((10, 13), (16, 10), (16, 16), (22, 13))], cut(R(0, 0, 32, 0))),
        L("#FF9A8A", *[E(x - 3, y - 3, x + 3, y) for x, y in ((10, 13), (16, 10), (16, 16), (22, 13))], shade="flat"),
    ]


@icon
def rubber():  # a rubber duck
    return [
        L("#F6D024", E(3, 14, 25, 28), C(19, 11, 6.5), P((4, 18), (2.5, 13), (8, 16))),
        L(ORANGE, P((24, 10), (30, 11.5), (24, 14))),
        L("#E0B010", leaf((8, 19), (18, 22), 2.8), cast=True),
        L(DARK, C(21, 9.5, 1.1), shade="flat"),
    ]


@icon
def gunpowder():  # a powder keg
    return [
        L(DARK, Ln([(24, 6), (27, 2.5)], 1.2)),
        L(YELLOW, star(28, 2.5, 2.4, 0.9, 4), shade="flat"),
        L("#5A3A2A", E(5, 7, 27, 13), R(5, 10, 27, 26), E(5, 23, 27, 29)),
        L("#8A6A4A", E(7, 8, 25, 12), shade="flat"),
        L(STEEL, Ln([(5, 15), (27, 15)], 1.6), Ln([(5, 22), (27, 22)], 1.6), clip=2),
        L("#3A3444", C(16, 10, 2), shade="flat"),
    ]


@icon
def fireworks():
    rays = []
    for cx, cy, r, col in ((11, 11, 8, "#E86AA0"), (22, 17, 7, "#7FD0F0")):
        rays.append(L(col, *[Ln([(cx + r * 0.35 * math.cos(math.radians(a)), cy + r * 0.35 * math.sin(math.radians(a))),
                                 (cx + r * math.cos(math.radians(a)), cy + r * math.sin(math.radians(a)))], 1.4)
                             for a in range(0, 360, 30)], shade="flat"))
    return [
        *rays,
        L(GOLD, star(11, 11, 2.4, 1, 4), star(22, 17, 2, 0.8, 4), C(7, 26, 1), C(26, 5, 1), shade="flat"),
        L("#C8302A", RR(13.5, 24, 17.5, 30, 1)),
    ]


@icon
def porcelain():  # a blue-and-white vase
    return [
        L(WHITE, E(6, 9, 26, 29), R(12, 3, 20, 12), E(10, 2, 22, 5)),
        L("#2F5FC0", Ln(hwave(7, 25, 19, 1.5, 1.5), 1.2), C(16, 14, 2), C(11, 23, 1.4), C(21, 23, 1.4),
          Ln([(12, 6), (20, 6)], 1.0), shade="flat"),
        L("#C8D8F0", Ln([(9.5, 16), (9.5, 24)], 1.0), shade="flat"),
    ]


@icon
def charcoal():  # two burnt sticks, cracked into squares, one end still glowing
    cracks = "#5E5870"
    return [
        L("#2E2A36", rot_rect(15, 22, 12.5, 4.2, -10)),
        L(cracks, *[Ln([(x, 16), (x - 1.4, 28)], 0.8) for x in (8, 13, 18, 23)], Ln([(3, 23.5), (27, 19.5)], 0.8),
          shade="flat", clip=0),
        L("#3A3444", rot_rect(17, 11, 11, 3.8, 8), cast=True),
        L(cracks, *[Ln([(x, 5), (x - 1.2, 17)], 0.8) for x in (11, 16, 21)], Ln([(7, 10), (27, 12.6)], 0.8),
          shade="flat", clip=2),
        L("#6A4A3A", E(24.5, 14.5, 29.5, 24.5)),
        L(ORANGE, E(25.8, 16.8, 28.4, 22.4), shade="flat"),
        L(YELLOW, C(27, 19.5, 0.8), shade="flat"),
    ]


@icon
def plank():
    return [
        L(WOOD_LIGHT, P((2, 18), (22, 6), (30, 10), (10, 22))),
        L(WOOD, P((2, 18), (10, 22), (10, 26), (2, 22)), P((10, 22), (30, 10), (30, 14), (10, 26)), shade="flat"),
        L(WOOD_DARK, Ln([(6, 17), (20, 9)], 0.8), Ln([(10, 18.5), (25, 10)], 0.8), shade="flat"),
        L(WOOD_DARK, E(14, 13, 18, 15), shade="flat"),
    ]


# === Tools ===========================================================================
@icon
def axe():
    return [
        L(HANDLE, Ln([(8, 29), (20, 5)], 2.6)),
        L(STEEL, P((17, 6), (27, 2.5), (29, 10), (25, 15), (15, 11))),
        L(STEEL_HI, Ln([(27.5, 4), (28.5, 9.5)], 1.2), shade="flat"),
    ]


@icon
def saw():
    teeth = [P((x, 21), (x + 1.5, 24), (x + 3, 21)) for x in range(5, 25, 3)]
    return [
        L(STEEL, P((4, 12), (26, 12), (28, 21), (4, 21)), *teeth),
        L(STEEL_HI, Ln([(6, 14), (24, 14)], 1.0), shade="flat"),
        L("#C84A3A", RR(22, 9, 30, 22, 3), cut(RR(24.5, 12, 27.5, 19, 1.4))),
    ]


@icon
def shovel():
    return [
        L(HANDLE, Ln([(21, 11), (27, 3)], 2.4), Ln([(25, 2), (29.5, 6)], 2)),
        L(STEEL, P((10, 14), (18, 22), (12, 28), (4, 29), (4, 20))),
        L(STEEL_HI, Ln([(7, 20), (10, 18)], 1.1), shade="flat"),
        L(IRON, Ln([(14, 18), (21, 11)], 2.2)),
    ]


@icon
def pickaxe():
    return [
        L(HANDLE, Ln([(7, 28), (20, 9)], 3)),
        L(STEEL, Ln(arc(18, 18, 13, 230, 330), 4.2), P((8, 11), (5, 17), (10, 13)), P((28, 11), (30, 17), (26, 13))),
        L(STEEL_HI, Ln(arc(18, 18, 13, 245, 280), 1.0), shade="flat"),
    ]


@icon
def scythe():
    return [
        L(HANDLE, Ln([(11, 29), (21, 3)], 2.8), Ln([(14, 20), (19, 21.5)], 2.4)),
        L(STEEL, P((21, 3), (10, 3), (2.5, 10), (11, 7.5), (21, 8))),
        L(STEEL_HI, Ln([(6, 6.5), (16, 5.5)], 0.8), shade="flat"),
    ]


@icon
def plow():  # an old hand plough: two handles, a long beam, and a curved blade turning the soil
    return [
        L("#7B4A2A", P((2, 25), (30, 25), (30, 30), (2, 30))),
        L(WOOD_DEEP, *[Ln([(x, 26.5), (x + 4, 29.5)], 1.0) for x in (3, 9, 15, 21, 27)], shade="flat", clip=0),
        L(HANDLE, Ln([(3, 5), (12, 20)], 2.4), Ln([(8, 4), (15, 16)], 2.0), Ln([(4.5, 7.5), (9.5, 6)], 1.2)),
        L(HANDLE, Ln([(11, 18), (30, 15)], 2.6)),
        L(STEEL, P((11, 19), (19, 16.5), (25, 21), (29, 26), (13, 26))),
        L(STEEL_HI, Ln([(14, 21), (20, 19)], 1.2), shade="flat"),
    ]


@icon
def fishing_rod():
    return [
        L(HANDLE, Ln([(4, 28), (26, 4)], 2.4)),
        L("#2A2A3A", Ln([(4, 28), (10, 21.5)], 3.6)),
        L("#8C96A8", C(11.5, 23, 3.2)),
        L(STEEL_HI, Ln([(26, 4), (28, 18)], 0.8), shade="flat"),
        L("#E2452B", E(26, 18, 30, 23)),
        L(WHITE, E(26, 20.5, 30, 23), shade="flat", clip=4),
    ]


@icon
def net():  # a fishing net, its mesh bag hanging from the hoop with a fish in it
    return [
        L("#4A6A80", P((3, 9), (22, 9), (17, 26), (12, 29), (8, 26)), shade="flat"),
        L("#F08A2A", E(7, 14, 16, 20), P((15, 17), (19, 14), (19, 20)), clip=0),
        L("#E8DCC0", *[Ln([(x, 8), (x + 12, 30)], 0.7) for x in (-6, -1, 4, 9, 14)],
          *[Ln([(x, 8), (x - 12, 30)], 0.7) for x in (10, 15, 20, 25, 30)], shade="flat", clip=0),
        L("#A8986A", E(2, 5, 23, 12), cut(E(4, 6.6, 21, 10.4))),
        L(HANDLE, Ln([(22, 8), (30, 2)], 2.4)),
    ]


@icon
def bow():  # drawn: the string pulled back to the arrow's nock, the arrow pointing out past the grip
    return [
        L("#E8E4EC", Ln([(14.5, 3.5), (6, 16), (14.5, 28.5)], 0.9), shade="flat"),
        L(HANDLE, Ln(arc(5, 16, 18, -58, 58, 20, 14.5), 2.8)),
        L("#7A4A22", RR(20.5, 12.5, 24.5, 19.5, 1.2)),
        L(HANDLE, Ln([(6, 16), (26, 16)], 1.5)),
        L(STEEL, P((25, 13), (30.5, 16), (25, 19))),
        L(RED, P((5, 13), (10, 16), (5, 19), (3, 19)), P((5, 13), (3, 13), (6, 16), (10, 16)), P((3, 19), (6, 16), (10, 16))),
    ]


@icon
def arrow():
    return [
        L(HANDLE, Ln([(6, 26), (24, 8)], 2.6)),
        L(STEEL, P((20.5, 6.5), (29.5, 2.5), (25.5, 11.5))),
        L(RED, P((9, 22), (4, 21), (2, 25), (6, 25)), P((10, 23), (11, 28), (7, 30), (7, 26))),
    ]


@icon
def knife():
    return [
        L(HANDLE, Ln([(4, 28), (11, 21)], 3.4)),
        L(DARK, rot_rect(12.5, 19.5, 1, 3.4, -45)),
        L(STEEL, P((13, 18), (27, 4), (24.5, 13), (15, 21))),
        L(STEEL_HI, Ln([(15, 18), (25, 7)], 1.0), shade="flat"),
    ]


@icon
def needle():
    return [
        L("#D8402E", Ln([(7, 6), (3.5, 13), (8, 21), (4, 29)], 1.8)),
        L(STEEL, P((5, 3), (9, 2.5), (28, 28), (27.5, 29.5))),
        L(DARK, rot_rect(7.2, 4.4, 1.6, 0.6, 52), shade="flat"),
        L(STEEL_HI, Ln([(10, 6), (20, 19)], 0.8), shade="flat"),
    ]


@icon
def scissors():
    return [
        L(STEEL, P((15, 15), (27, 3), (28, 4.5), (17, 17)), P((17, 15), (5, 3), (4, 4.5), (15, 17))),
        L("#E2452B", C(10, 23, 5), C(22, 23, 5), cut(C(10, 23, 2.8)), cut(C(22, 23, 2.8))),
        L("#E2452B", Ln([(13, 19.5), (16, 16)], 2.4), Ln([(19, 19.5), (16, 16)], 2.4)),
        L(DARK, C(16, 16, 1.1), shade="flat"),
    ]


@icon
def bucket():
    return [
        L(IRON, Ln(arc(16, 11, 11, 180, 360, ry=8), 1.3)),
        L(STEEL, P((5, 11), (27, 11), (24, 29), (8, 29))),
        L("#3A7FE0", E(5, 9, 27, 13.5)),
        L(STEEL_HI, Ln([(9, 15), (10, 26)], 1.1), shade="flat"),
        L(IRON, Ln([(5.5, 15), (26.5, 15)], 1.0), Ln([(7, 25), (25, 25)], 1.0), shade="flat", clip=1),
    ]


@icon
def well():
    return [
        L(BARK, R(6, 7, 8.5, 20), R(23.5, 7, 26, 20)),
        L("#C84A3A", P((3, 9), (16, 2), (29, 9))),
        L("#3A2A1A", Ln([(8, 10), (24, 10)], 1.2), Ln([(16, 10), (16, 15)], 0.8)),
        L(STEEL, RR(13.5, 14, 18.5, 18, 1)),
        L("#9A9AA8", RR(4, 19, 28, 29.5, 1.5)),
        L("#6E6E7E", Ln([(4, 24), (28, 24)], 0.9), Ln([(10, 19), (10, 24)], 0.9), Ln([(20, 19), (20, 24)], 0.9),
          Ln([(15, 24), (15, 29.5)], 0.9), Ln([(24, 24), (24, 29.5)], 0.9), shade="flat", clip=4),
    ]


@icon
def ladder():
    return [
        L(HANDLE, Ln([(9, 2.5), (6, 29.5)], 2.4), Ln([(23, 2.5), (26, 29.5)], 2.4)),
        L(WOOD_LIGHT, *[Ln([(9 - y * 0.11, y), (23 + y * 0.11, y)], 2) for y in (6, 12, 18, 24)]),
    ]


@icon
def lantern():
    return [
        L(DARK, Ln(arc(16, 7, 4, 180, 360), 1.3)),
        L("#3A3444", RR(9, 6, 23, 9.5, 1.5), RR(8, 26, 24, 29.5, 1.5)),
        L("#FFE0A0", R(10, 9, 22, 26)),
        L("#3A3444", R(9, 9, 10.8, 26), R(21.2, 9, 23, 26), shade="flat"),
        L(ORANGE, drop(16, 20, 0.9)),
        L(YELLOW, drop(16, 20.8, 0.45), shade="flat"),
    ]


@icon
def sundial():
    return [
        L("#9A9AA8", E(2, 13, 30, 27), R(2, 20, 30, 24), E(2, 21, 30, 30)),
        L("#C8C8D4", E(3, 13.5, 29, 26.5), shade="flat"),
        L("#6E6E7E", *[Ln([(16, 20), (16 + 10 * math.cos(math.radians(a)), 20 + 5 * math.sin(math.radians(a)))], 0.8)
                       for a in (180, 215, 250, 290, 325, 360)], shade="flat"),
        L(GOLD, P((16, 20), (16, 6), (25, 20))),
        L("#8A7A8A", P((16, 20), (7, 23), (9, 25)), shade="flat"),
    ]


@icon
def gear():
    teeth = [rot_rect(16 + 11.5 * math.cos(math.radians(a)), 16 + 11.5 * math.sin(math.radians(a)), 2.6, 2.4, a)
             for a in range(0, 360, 45)]
    return [
        L(STEEL, *teeth, C(16, 16, 10), cut(C(16, 16, 4))),
        L(IRON, C(16, 16, 6.5), cut(C(16, 16, 4)), shade="flat"),
        L(STEEL_HI, Ln(arc(16, 16, 8.5, 200, 250), 1.0), shade="flat"),
    ]


@icon
def clock():
    return [
        L(GOLD, C(9, 6, 3.6), C(23, 6, 3.6)),
        L("#C84A3A", C(16, 17, 12.5), Ln([(9, 27), (7, 30)], 2), Ln([(23, 27), (25, 30)], 2)),
        L(WHITE, C(16, 17, 9.5)),
        L(DARK, *[C(16 + 7.5 * math.cos(math.radians(a)), 17 + 7.5 * math.sin(math.radians(a)), 0.7) for a in range(0, 360, 90)],
          Ln([(16, 17), (16, 11)], 1.3), Ln([(16, 17), (20, 19)], 1.3), shade="flat"),
    ]


@icon
def compass():
    return [
        L(GOLD, C(16, 17, 13), R(14, 2.5, 18, 6)),
        L(WHITE, C(16, 17, 10)),
        L("#E2352B", P((16, 8.5), (19, 17), (13, 17))),
        L("#3A4A6A", P((16, 25.5), (19, 17), (13, 17))),
        L(GOLD, C(16, 17, 1.5), shade="flat"),
    ]


@icon
def map_():
    return [
        L("#E8D8A8", P((2, 6), (11, 3), (21, 6), (30, 3), (30, 26), (21, 29), (11, 26), (2, 29))),
        L("#D0BE8A", P((11, 3), (21, 6), (21, 29), (11, 26)), shade="flat"),
        L("#4AA0D8", Ln([(2, 22), (8, 20), (13, 23)], 1.6), shade="flat"),
        L(GREEN, E(17, 9, 25, 15), shade="flat"),
        L("#C8302A", Ln([(5, 10), (10, 14), (14, 12), (19, 17)], 0.8), shade="flat"),
        L("#C8302A", Ln([(21, 18.5), (25, 22.5)], 1.4), Ln([(25, 18.5), (21, 22.5)], 1.4)),
    ]


@icon
def chair():
    return [
        L(HANDLE, R(8, 3, 11, 29.5), R(21, 16, 24, 29.5), R(14, 18, 16.5, 27.5)),
        L(WOOD_LIGHT, RR(8, 3, 23, 6, 1), R(8, 9, 23, 11), cast=True),
        L(WOOD_LIGHT, P((7, 15), (21, 15), (26, 18.5), (12, 18.5)), cast=True),
    ]


@icon
def bed():
    return [
        L(HANDLE, R(3, 10, 6, 29), R(26, 17, 29, 29)),
        L("#3A7AC8", RR(5, 17, 28, 25, 2)),
        L(WHITE, RR(6, 13, 14, 18.5, 2.5)),
        L("#5A9AE8", RR(13, 15.5, 28, 21, 2)),
        L(BARK, R(3, 24, 29, 27)),
    ]


@icon
def table():
    return [
        L(HANDLE, R(5, 14, 8, 29.5), R(24, 14, 27, 29.5), R(9, 17, 11.5, 27)),
        L(WOOD_LIGHT, P((3, 13), (8, 8), (29, 8), (29, 13), (25, 17), (3, 17)), cast=True),
        L("#E0B070", P((3, 13), (8, 8), (29, 8), (25, 13)), shade="flat"),
    ]


@icon
def door():
    return [
        L(BARK, RR(6, 2, 26, 30, 1), P((6, 9), (16, 2), (26, 9))),
        L(WOOD_DARK, RR(9, 7, 23, 30, 3)),
        L("#6A3E1E", Ln([(13.5, 8), (13.5, 30)], 0.9), Ln([(18.5, 8), (18.5, 30)], 0.9), shade="flat"),
        L(GOLD, C(20.5, 19, 1.4)),
    ]


@icon
def fence():
    posts = [P((x, 8), (x + 2.5, 5), (x + 5, 8), (x + 5, 29), (x, 29)) for x in (2.5, 13.5, 24.5)]
    return [
        L(WOOD_LIGHT, R(2, 11, 30, 14.5), R(2, 21, 30, 24.5)),
        L("#E8C08A", *posts, cast=True),
        L(WOOD, *[Ln([(x + 2.5, 10), (x + 2.5, 27)], 0.8) for x in (2.5, 13.5, 24.5)], shade="flat"),
    ]


@icon
def umbrella():
    return [
        L(DARK, Ln([(16, 12), (16, 25), (18.5, 28), (21, 26)], 1.6)),
        L("#E2452B", P([(3, 15)] + arc(16, 15, 13, 180, 360, 20, 12) + [(29, 15), (24.6, 13), (20.3, 15), (16, 13), (11.7, 15),
                                                                         (7.4, 13)])),
        L("#F28A70", P((16, 3), (12, 14.5), (20, 14.5)), shade="flat"),
        L(DARK, C(16, 3, 1), shade="flat"),
    ]


@icon
def kite():
    return [
        L("#C8B890", Ln([(16, 25), (13, 28), (19, 30), (22, 27)], 0.9), shade="flat"),
        L("#E2452B", P((16, 2), (27, 11), (16, 25), (5, 11))),
        L(GOLD, P((16, 2), (27, 11), (16, 11)), P((16, 11), (16, 25), (5, 11)), shade="flat"),
        L("#3A7AE8", leaf((14, 27), (10, 25), 1.3), leaf((19.5, 29), (23, 30), 1.3)),
    ]


@icon
def balloon():
    return [
        L("#C8B890", Ln([(16, 23), (14, 26), (17, 29.5)], 0.9), shade="flat"),
        L("#E2352B", E(6, 2, 26, 24), P((14.5, 23), (17.5, 23), (16, 25.5))),
        L(WHITE, Ln([(10, 9), (12, 6)], 1.6), shade="flat"),
    ]


@icon
def ball():
    return [
        L(WHITE, C(16, 16, 12.5)),
        L("#E2352B", E(10, 3.5, 22, 28.5), shade="flat", clip=0),
        L(GOLD, E(3.5, 3.5, 11, 28.5), E(21, 3.5, 28.5, 28.5), shade="flat", clip=0),
        L("#3A7AE8", E(14, 3.5, 18, 28.5), shade="flat", clip=0),
        L(WHITE, C(16, 5, 2.2), shade="flat"),
        L(WHITE, Ln(arc(16, 16, 10, 200, 240), 1.2), shade="flat"),
    ]


@icon
def drum():
    return [
        L(HANDLE, Ln([(20, 6), (29, 2)], 1.4), Ln([(12, 6), (3, 2)], 1.4)),
        L(WHITE, C(29, 2.5, 1.2), C(3, 2.5, 1.2), shade="flat"),
        L("#C8302A", E(4, 8, 28, 16), R(4, 12, 28, 25), E(4, 21, 28, 29)),
        L(GOLD, *[Ln([(x, 14), (x + 4, 25)], 0.9) for x in (6, 14, 22)], *[Ln([(x + 4, 14), (x, 25)], 0.9) for x in (6, 14, 22)],
          shade="flat", clip=2),
        L("#F4F0E4", E(5, 8.5, 27, 15.5)),
    ]


@icon
def flute():
    return [
        L("#C8A060", rot_rect(16, 16, 15, 2.2, -38)),
        L("#3A2414", *[C(16 + d * math.cos(math.radians(-38)), 16 + d * math.sin(math.radians(-38)), 0.9) for d in (-6, -2, 2, 6)],
          shade="flat"),
        L("#8A6A3A", Ln([(5, 22.5), (6.5, 24.5)], 1.0), Ln([(25, 7), (26.5, 9)], 1.0), shade="flat"),
    ]


@icon
def bell():
    return [
        L("#C8903A", P([(16, 4)] + [(16 + 6 * math.cos(math.radians(a)), 10 + 6 * math.sin(math.radians(a))) for a in range(180, 361, 20)]
                     + [(23, 16), (27, 25), (5, 25), (9, 16)]), RR(3, 23, 29, 27, 2)),
        L("#7A5020", C(16, 28, 2.6)),
        L("#F0C870", Ln([(12, 11), (10, 21)], 1.3), shade="flat"),
        L("#7A5020", Ln(arc(16, 4, 2, 180, 360), 1.2)),
    ]


@icon
def statue():
    return [
        L(STONE_W, RR(6, 24, 26, 30, 1)),
        L("#E8E6F0", C(16, 6.5, 4), RR(10.5, 11, 21.5, 24.5, 3), Ln([(11, 13), (7, 7)], 2), Ln([(21, 13), (24, 18)], 2)),
        L(STONE_W, Ln([(14, 15), (13, 24)], 0.9), Ln([(18, 15), (19, 24)], 0.9), shade="flat"),
    ]


@icon
def vase():
    return [
        L(GREEN, Ln([(12, 10), (8, 5)], 1.2), Ln([(16, 10), (16, 3.5)], 1.2), Ln([(20, 10), (24, 5)], 1.2)),
        L("#E86AA0", C(8, 4, 2.4), C(24, 4, 2.4)),
        L(GOLD, C(16, 3.5, 2.4)),
        L("#3A8AB8", E(7, 13, 25, 30), R(12, 9, 20, 15), E(10, 8, 22, 11)),
        L("#7FC8E8", Ln([(10, 18), (10, 25)], 1.1), shade="flat"),
    ]


@icon
def glasses():
    return [
        L(DARK, Ln([(13, 15), (19, 15)], 1.4), Ln([(4, 15), (1.8, 11)], 1.2), Ln([(28, 15), (30.2, 11)], 1.2)),
        L("#3A3444", C(9, 17, 6.5), C(23, 17, 6.5)),
        L("#C8E4F8", C(9, 17, 4.6), C(23, 17, 4.6)),
        L(WHITE, Ln([(7, 15), (9, 13.5)], 1.1), Ln([(21, 15), (23, 13.5)], 1.1), shade="flat"),
    ]


@icon
def lens():  # a magnifying glass
    return [
        L(HANDLE, Ln([(20, 20), (28, 28)], 3.4)),
        L("#3A3444", C(13, 13, 10)),
        L("#C8E4F8", C(13, 13, 7.6)),
        L(WHITE, Ln(arc(13, 13, 5, 200, 260), 1.4), shade="flat"),
    ]


@icon
def telescope():
    return [
        L("#5A5A6A", Ln([(15, 19), (8, 29.5)], 1.4), Ln([(15, 19), (22, 29.5)], 1.4), Ln([(15, 19), (15, 29.5)], 1.2)),
        L("#B8742E", rot_rect(15, 14, 11, 3.6, -30)),
        L(GOLD, rot_rect(24.5, 8.5, 1.6, 4.2, -30), rot_rect(10, 17, 1.2, 3.8, -30)),
        L("#3A2414", rot_rect(4.5, 20, 2.2, 2, -30)),
    ]


@icon
def microscope():
    return [
        L("#5A5A6A", RR(5, 26, 27, 30, 1.5), Ln(arc(18, 18, 8, -60, 90), 3)),
        L(STEEL_HI, R(9, 18, 22, 20.5)),
        L(WHITE, rot_rect(12, 10, 7, 2.4, -60)),
        L(DARK, rot_rect(9, 15.5, 1.5, 1.8, -60), rot_rect(15.5, 4, 1.4, 2.4, -60)),
    ]


@icon
def torch():
    return [
        L(HANDLE, Ln([(9, 29), (17, 15)], 3)),
        L("#7A5028", rot_rect(17.5, 14, 2.4, 3.2, 30)),
        *[lay for lay in flame(19.5, 15, 0.5)],
    ]


@icon
def flag():
    return [
        L(BARK, Ln([(6, 3), (6, 29.5)], 2)),
        L(GOLD, C(6, 3, 1.6)),
        L("#E2452B", P(hwave(7, 28, 5, 1.2, 1) + hwave(28, 7, 18, 1.2, 1, math.pi))),
        L(WHITE, star(16.5, 11.5, 3.6, 1.5, 5), shade="flat"),
    ]


@icon
def tent():
    return [
        L("#E8A030", P((2, 28), (16, 4), (30, 28))),
        L("#B87010", P((16, 4), (30, 28), (22, 28)), shade="flat"),
        L("#3A2414", P((12, 28), (16, 16), (20, 28)), shade="flat"),
        L(BARK, Ln([(16, 4), (16, 1.8)], 1.2)),
    ]


@icon
def anchor():
    return [
        L(IRON, C(16, 5, 3), cut(C(16, 5, 1.4)), Ln([(16, 7), (16, 27)], 2.6), Ln([(10, 11), (22, 11)], 2.2),
          Ln(arc(16, 18, 11, 20, 160), 2.6), P((4, 18), (6.5, 22), (3, 23)), P((28, 18), (25.5, 22), (29, 23))),
        L(STEEL, Ln([(15, 9), (15, 24)], 0.9), shade="flat"),
    ]


@icon
def oar():
    return [
        L(HANDLE, Ln([(5, 27), (20, 12)], 2.6)),
        L(WOOD_LIGHT, P((17, 14), (23, 3), (29, 3), (29, 9), (18.5, 16))),
        L(WOOD, Ln([(21, 12), (27, 5)], 0.8), shade="flat"),
        L(DARK, Ln([(3, 29), (6, 26)], 2.4)),
    ]


@icon
def abacus():
    beads = []
    for row, y in enumerate((9, 15, 21)):
        for k, x in enumerate((8, 11, 14, 22, 25) if row != 1 else (8, 17, 20, 23)):
            beads.append(E(x - 1.6, y - 2, x + 1.6, y + 2))
    return [
        L(HANDLE, RR(3, 3, 29, 28, 1.5), cut(R(6, 5.5, 26, 25.5))),
        L("#C8B890", *[Ln([(6, y), (26, y)], 0.7) for y in (9, 15, 21)], shade="flat"),
        L("#E2452B", *beads[:5]),
        L(GOLD, *beads[5:9]),
        L("#3A7AE8", *beads[9:]),
    ]


@icon
def armor():  # a breastplate
    return [
        L(STEEL, P((6, 5), (12, 3), (16, 6), (20, 3), (26, 5), (28, 12), (24, 14), (24, 27), (16, 29.5), (8, 27), (8, 14),
                       (4, 12))),
        L(STEEL_HI, Ln([(16, 7), (16, 28)], 1.0), Ln(arc(16, 18, 7, 20, 160), 1.0), shade="flat"),
        L(IRON, C(11, 9, 0.9), C(21, 9, 0.9), shade="flat"),
    ]


@icon
def sword():
    return [
        L(STEEL, P((14.5, 18), (14.5, 5), (16, 2), (17.5, 5), (17.5, 18))),
        L(STEEL_HI, Ln([(16, 5), (16, 17)], 0.8), shade="flat"),
        L(GOLD, RR(9, 18, 23, 20.5, 1), C(16, 29, 1.8)),
        L(WOOD_DEEP, R(14.6, 20.5, 17.4, 28)),
    ]


@icon
def shield():
    return [
        L(STEEL, P((4, 4), (28, 4), (28, 14), (24, 22), (16, 29.5), (8, 22), (4, 14))),
        L("#2F5FC0", P((6.5, 6.5), (25.5, 6.5), (25.5, 14), (22, 20.5), (16, 26.5), (10, 20.5), (6.5, 14))),
        L(GOLD, P((16, 9), (18, 14), (23, 14), (19, 17), (20.5, 22), (16, 19), (11.5, 22), (13, 17), (9, 14), (14, 14)),
          shade="flat"),
    ]


@icon
def medicine():  # a medicine bottle and a pill
    return [
        L("#C86A2A", RR(6, 10, 20, 29.5, 2.5)),
        L(WHITE, RR(5, 4, 21, 10, 1.5)),
        L(WHITE, R(6.6, 15, 19.4, 24), shade="flat"),
        L(RED, R(11.5, 16.5, 14.5, 22.5), R(10, 18, 16, 21), shade="flat"),
        L(WHITE, rot_rect(25, 23, 4.5, 2.4, -50)),
        L("#3A9AD8", rot_rect(23.5, 24.8, 2.3, 2.4, -50), shade="flat"),
    ]


@icon
def bandage():
    return [
        L("#E8C8A0", rot_rect(16, 16, 14, 5, -40)),
        L(WHITE, rot_rect(16, 16, 5, 4.4, -40)),
        L("#C8A888", *[C(16 + dx, 16 + dy, 0.6) for dx, dy in ((-2, -1), (1, -2), (-1, 2), (2, 1))], shade="flat"),
    ]


@icon
def crown():
    return [
        L(GOLD, P((4, 26), (4, 10), (10, 17), (16, 6), (22, 17), (28, 10), (28, 26))),
        L("#C89A20", R(4, 22, 28, 26), shade="flat"),
        L("#E2352B", C(16, 18, 2.4)),
        L("#3A7AE8", C(9, 21, 1.6), C(23, 21, 1.6)),
        L(WHITE, C(4, 9, 1.6), C(16, 5, 1.6), C(28, 9, 1.6)),
    ]


@icon
def key():
    return [
        L(GOLD, C(9, 11, 6.5), cut(C(9, 11, 2.6)), Ln([(13, 15), (27, 29)], 3), Ln([(22, 24), (25.5, 20.5)], 2.4),
          Ln([(25.5, 27.5), (28.5, 24.5)], 2.4)),
        L("#FFF0A0", Ln(arc(9, 11, 5, 200, 250), 1.0), shade="flat"),
    ]


@icon
def hourglass():
    return [
        L("#C8E4F8", P((9, 5), (23, 5), (17, 16), (23, 27), (9, 27), (15, 16))),
        L(SAND, P((11, 7.5), (21, 7.5), (16.5, 14), (15.5, 14)), P((16, 18), (21, 26), (11, 26)), shade="flat"),
        L(SAND, Ln([(16, 15), (16, 22)], 0.7), shade="flat"),
        L(HANDLE, RR(6, 2.5, 26, 5.5, 1), RR(6, 26.5, 26, 29.5, 1)),
    ]


@icon
def letter():  # an envelope with a seal
    return [
        L(PAPER, R(3, 8, 29, 26)),
        L(PAPER_LINE, Ln([(3, 8), (16, 18), (29, 8)], 1.2), Ln([(3, 26), (12.5, 16.5)], 1.0), Ln([(29, 26), (19.5, 16.5)], 1.0),
          shade="flat"),
        L("#C8202A", C(16, 18, 3)),
    ]
