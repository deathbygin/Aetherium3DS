"""Icon designs, part 5: people at work, and food and drink.

Same rules and tools as tools/icon_art.py; tools/gen_icons.py loads every part.
Each worker is the Human icon's figure with the hat, clothes and tool of the trade.
"""
from icon_art import *  # noqa: F401,F403

SKIN, HAIR = "#E8B48A", "#5A3A2A"
CREAM, CRUST = "#F4D898", "#B8742E"


def person(cx, shirt, hair=HAIR, skin=SKIN, hair_on=True):
    """Body, head, hair and eyes. Hats and tools go on top as more layers."""
    lay = [
        L(shirt, RR(cx - 7, 15, cx + 7, 30.5, 5.5), cut(R(0, 29.5, 32, 32))),
        L(skin, C(cx, 9.5, 5.2)),
    ]
    if hair_on:
        lay.append(L(hair, E(cx - 5.4, 3.6, cx + 5.4, 9.5), cut(R(0, 7.5, 32, 11)), E(cx - 5.4, 5, cx - 3.4, 10.5)))
    lay.append(L(DARK, C(cx - 2, 10.5, 0.8), C(cx + 2, 10.5, 0.8), shade="flat"))
    return lay


# === People ===========================================================================
@icon
def farmer():
    return [
        L(GOLD, Ln([(25, 29), (26, 12)], 1.4), leaf((26, 13), (26, 5), 2), leaf((26, 15), (29, 9), 1.6)),
        *person(14, "#F4F0E4"),
        L("#3A6AB8", R(8, 21, 20, 30), Ln([(9.5, 16), (10, 21)], 1.6), Ln([(18.5, 16), (18, 21)], 1.6), clip=2 if False else None),
        L("#E0B850", E(4, 5, 24, 9.5), E(9, 1.5, 19, 7)),
        L("#C84A3A", R(9, 5, 19, 6.5), shade="flat"),
    ]


@icon
def fisher():
    return [
        L(BARK, Ln([(21, 22), (29, 3)], 1.4)),
        L(STEEL_HI, Ln([(29, 3), (30, 14)], 0.8), shade="flat"),
        *person(13, "#F2C824", hair_on=False),
        L("#F2C824", P((6, 8), (13, 2.5), (20, 8), (22, 11), (4, 11))),
        L(SKIN, C(20.5, 22, 2)),
        L("#7FB8F0", E(26.5, 14, 31, 18.5)),
    ]


@icon
def sailor():
    return [
        *person(16, WHITE),
        L("#2A4A9A", P((9, 15), (23, 15), (20, 20), (16, 23), (12, 20))),
        L(WHITE, Ln([(12, 17), (16, 21), (20, 17)], 0.9), shade="flat"),
        L(RED, P((14.5, 21), (17.5, 21), (16, 25))),
        L(WHITE, E(9, 2, 23, 7.5), cut(R(0, 7, 32, 9))),
        L("#2A4A9A", R(10, 5, 22, 7)),
    ]


@icon
def miner():
    return [
        L(BARK, Ln([(5, 28), (21, 15)], 1.8)),
        *person(13, "#5A6A8A"),
        L("#8C96A8", Ln(arc(21, 18, 6, 200, 340), 2.4), cast=True),
        L(GOLD, E(7, 3, 19, 11), cut(R(0, 7.5, 32, 12)), RR(6, 6.5, 20, 8.5, 1)),
        L(YELLOW, C(13, 4.8, 1.5), shade="flat"),
        L("#FFF4A0", P((14.5, 4.5), (25, 2.5), (25, 7.5)), shade="flat"),
    ]


@icon
def blacksmith():
    return [
        *person(13, "#C86A4A"),
        L(WOOD_DEEP, RR(8, 18, 18, 30.5, 2), cut(R(0, 29.5, 32, 32)), Ln([(9, 15), (10, 19)], 1.2), Ln([(17, 15), (16, 19)], 1.2)),
        L(BARK, Ln([(19, 21), (25, 10)], 2)),
        L(IRON, rot_rect(25.5, 8.5, 4.5, 2.6, 30)),
        L(SKIN, C(19.5, 20.5, 2)),
    ]


@icon
def baker():
    return [
        *person(16, WHITE, hair_on=False),
        L(WHITE, C(12, 5, 3.2), C(16, 4.6, 3.4), C(20, 5, 3.2), R(10.5, 5, 21.5, 8)),
        L(STEEL_HI, Ln([(13, 5.5), (13, 7.5)], 0.8), Ln([(19, 5.5), (19, 7.5)], 0.8), shade="flat"),
        L(STEEL_HI, C(16, 19, 0.8), C(16, 23, 0.8), C(16, 27, 0.8), shade="flat"),
        L(CRUST, E(18, 20, 30, 27)),
        L(CREAM, Ln([(21, 22.5), (22.5, 21)], 1.1), Ln([(24.5, 22.5), (26, 21)], 1.1), shade="flat"),
    ]


@icon
def builder():
    return [
        *person(16, "#F28A1E"),
        L("#E8E4EC", R(9, 22, 23, 24), shade="flat", clip=0),
        L("#4A6AB8", R(9, 15, 12, 30), R(20, 15, 23, 30), shade="flat", clip=0),
        L(GOLD, E(9.5, 2, 22.5, 11), cut(R(0, 7.5, 32, 12)), RR(8, 6.5, 24, 8.5, 1)),
        L("#C8A020", Ln([(16, 2.2), (16, 6.5)], 1.2), shade="flat"),
    ]


@icon
def hunter():
    return [
        *person(13, "#4A7A3A"),
        L("#3A5A2A", E(6, 3, 20, 9), cut(R(0, 7.5, 32, 12)), RR(5, 6, 21, 8, 1)),
        L(RED, leaf((18, 6), (24, 1.5), 1.4)),
        L(BARK, Ln(arc(18, 21, 9, -75, 75), 1.8)),
        L("#E8E4EC", Ln([(20.3, 12.3), (20.3, 29.7)], 0.7), shade="flat"),
    ]


@icon
def doctor():
    return [
        *person(16, WHITE),
        L("#4A6AB8", P((13, 15), (19, 15), (16, 20)), shade="flat", clip=0),
        L(DARK, Ln([(11, 16), (11, 22), (14, 25)], 0.9), Ln([(21, 16), (21, 22), (18, 25)], 0.9), shade="flat"),
        L("#8C96A8", C(16, 25.5, 1.6)),
        L(RED, R(19, 26, 24, 27.6), R(20.7, 24.3, 22.3, 29.3), shade="flat"),
    ]


@icon
def astronaut():
    return [
        L(WHITE, RR(8, 16, 24, 30.5, 5), cut(R(0, 29.5, 32, 32)), C(16, 10, 8)),
        L("#2A3A6A", E(10, 6, 22, 14)),
        L("#7FB8F0", Ln([(12, 8), (14.5, 7)], 1.2), shade="flat"),
        L(RED, R(10, 20, 14, 23), shade="flat"),
        L(STEEL_HI, RR(17, 20, 22, 25, 1), shade="flat"),
    ]


@icon
def pilot():
    return [
        *person(16, "#2A3A6A"),
        L(GOLD, R(9, 17, 12, 18.5), R(20, 17, 23, 18.5), P((13, 21), (19, 21), (17.5, 22.5), (14.5, 22.5)), shade="flat"),
        L(WHITE, P((14, 15), (18, 15), (16, 19)), shade="flat", clip=0),
        L("#2A3A6A", E(9, 2, 23, 8), RR(8, 6, 24, 8.5, 1)),
        L(GOLD, R(14.5, 3.5, 17.5, 5.5), shade="flat"),
        L(DARK, RR(9, 7.5, 23, 9.5, 1)),
    ]


@icon
def lumberjack():
    return [
        *person(13, "#C8302A"),
        L("#5A1A14", *[Ln([(x, 15), (x, 30)], 0.9) for x in (9, 13, 17)], *[Ln([(6, y), (20, y)], 0.9) for y in (19, 24)],
          shade="flat", clip=0),
        L("#7A4A2A", E(8.5, 9, 17.5, 17), cut(R(0, 0, 32, 12))),
        L("#C8302A", E(7.5, 3, 18.5, 9), cut(R(0, 7.5, 32, 12))),
        L(BARK, Ln([(22, 29), (24, 11)], 1.8)),
        L("#8C96A8", P((23.5, 10), (29.5, 8), (29.5, 15), (23.5, 14))),
    ]


@icon
def shepherd():
    return [
        L(BARK, Ln([(24, 29.5), (24, 6), (26, 3), (28.5, 4), (28.5, 7)], 1.6)),
        *person(13, "#8A6A4A", hair_on=False),
        L("#D8C8A0", P((6.5, 11), (7, 5), (13, 2.8), (19, 5), (19.5, 11), (17, 8), (9, 8))),
        L("#7A5A3A", R(7.5, 6, 18.5, 7.2), shade="flat"),
        L(SKIN, C(21.5, 20, 2)),
    ]


@icon
def beekeeper():
    return [
        *person(16, WHITE),
        L("#8C96A8", E(10, 6, 22, 16), shade="flat"),
        L("#6A7486", *[Ln([(x, 7), (x, 15)], 0.7) for x in (13, 16, 19)], shade="flat", clip=1),
        L("#E8E0C8", E(6, 5.5, 26, 9.5), E(11, 1.5, 21, 7)),
        L("#F6C624", E(24, 18, 30, 22)),
        L(DARK, R(26, 18, 27.3, 22), shade="flat", clip=4),
    ]


@icon
def astronomer():
    return [
        *person(11, "#4A3A8A"),
        L(GOLD, star(8, 21, 1.8, 0.7, 5), star(14, 25, 1.6, 0.6, 5), shade="flat", clip=0),
        L("#8C96A8", Ln([(22, 29.5), (24, 21)], 1.2), Ln([(28, 29.5), (24, 21)], 1.2)),
        L("#B8742E", rot_rect(24, 15, 7, 2.2, -45)),
        L(GOLD, rot_rect(28.3, 10.7, 1.4, 2.8, -45), shade="flat"),
    ]


@icon
def artist():
    return [
        *person(13, "#3A8A8A"),
        L("#C8302A", E(6.5, 2.5, 19.5, 8), C(13, 2.4, 1)),
        L("#D8A860", E(17, 17, 30, 27), cut(C(21, 24, 1.6))),
        L(RED, C(20, 20, 1.3), shade="flat"),
        L(BLUE, C(24, 19.5, 1.3), shade="flat"),
        L(GOLD, C(27, 22, 1.3), shade="flat"),
        L(GREEN, C(26, 25, 1.2), shade="flat"),
    ]


@icon
def knight():
    return [
        L(STEEL, RR(8, 15, 24, 30.5, 5), cut(R(0, 29.5, 32, 32)), RR(10, 3, 22, 15, 4)),
        L(DARK, R(12, 8, 20, 9.6), Ln([(16, 9.5), (16, 13)], 1.0), shade="flat"),
        L(STEEL_HI, Ln([(16, 17), (16, 29)], 1.0), Ln([(10, 22), (22, 22)], 1.0), shade="flat", clip=0),
        L(RED, leaf((16, 4), (24, 3), 2.2)),
    ]


@icon
def explorer():
    return [
        *person(16, "#B8A070"),
        L("#8A7040", R(12, 16, 13.5, 30), R(18.5, 16, 20, 30), shade="flat", clip=0),
        L("#E0D0A0", E(8, 2, 24, 11), cut(R(0, 7.5, 32, 12)), E(6, 6.5, 26, 9)),
        L("#8A7040", R(9.5, 6, 22.5, 7.2), shade="flat"),
        L(DARK, RR(12, 20, 15.5, 25, 1), RR(16.5, 20, 20, 25, 1)),
    ]


# === Food and drink ===================================================================
@icon
def flour():  # a sack
    return [
        L("#E8DCC0", RR(6, 9, 26, 29.5, 5), P((9, 10), (11, 4), (21, 4), (23, 10))),
        L(BROWN, Ln([(10, 8.5), (22, 8.5)], 1.4)),
        L("#C8B890", Ln([(8, 14), (24, 14)], 1.0), shade="flat", clip=0),
        L(WHITE, mound(10, 22, 4, 9), shade="flat"),
        L(WHITE, C(4, 27, 1.4), C(27.5, 28, 1.2), shade="flat"),
    ]


@icon
def dough():
    return [
        L(BROWN, E(2, 18, 30, 29.5)),
        L("#F4E4C4", E(6, 9, 26, 25)),
        L(WHITE, Ln([(10, 14), (13, 12)], 1.4), shade="flat"),
        L("#D8C4A0", Ln(arc(16, 17, 6, 20, 100), 1.0), shade="flat"),
    ]


@icon
def cake():
    return [
        L("#8A4A2A", R(5, 14, 27, 29)),
        L("#F4E4C4", R(5, 19.5, 27, 21.5), R(5, 25, 27, 26.5), shade="flat", clip=0),
        L(WHITE, RR(4, 11, 28, 16, 2), C(7, 16, 1.6), C(13, 16.5, 1.6), C(20, 16, 1.6), C(25, 16.5, 1.6)),
        L(RED, C(16, 9, 2.6)),
        L(GREEN, Ln([(16, 6.5), (17.5, 4)], 1.0)),
    ]


@icon
def cookie():
    return [
        L("#D8A060", C(16, 16, 12)),
        L(WOOD_DEEP, C(11, 11, 1.8), C(20, 10, 1.6), C(15, 17, 1.8), C(22, 19, 1.8), C(10, 21, 1.6), C(17, 24, 1.4), shade="flat"),
        L("#F0C890", Ln(arc(16, 16, 10, 200, 250), 1.2), shade="flat"),
    ]


@icon
def pie():
    return [
        L(STEEL_HI, E(2, 18, 30, 28)),
        L(CRUST, E(4, 11, 28, 25), RR(4, 18, 28, 24, 3)),
        L("#E8A060", Ln([(9, 13), (23, 22)], 1.6), Ln([(15, 11.5), (27, 18)], 1.6), Ln([(23, 13), (9, 22)], 1.6),
          Ln([(16, 11.5), (5, 18)], 1.6), shade="flat", clip=1),
        L("#8A2A3A", C(10, 17, 1.4), C(16, 18, 1.4), C(22, 17, 1.4), C(16, 14, 1.2), shade="flat"),
    ]


@icon
def pizza():  # a slice
    return [
        L("#D8A050", Ln([(4, 6), (28, 6)], 4)),
        L(GOLD, P((5, 8), (27, 8), (16, 30))),
        L("#E2452B", C(12, 12, 2.4), C(20, 13, 2.4), C(16, 20, 2.2)),
        L(GREEN, leaf((18, 23), (21, 19), 1.2), leaf((9, 10), (8, 14), 1)),
    ]


@icon
def pasta():  # spaghetti on a plate
    return [
        L(WHITE, E(2, 14, 30, 30)),
        L("#F2D06A", E(7, 11, 25, 25)),
        L("#D8A830", Ln(spiral(16, 18, 1, 7, 2), 1.0), shade="flat", clip=1),
        L("#E2452B", E(11, 11, 21, 17)),
        L(GREEN, leaf((16, 11), (19, 7), 1.6)),
    ]


@icon
def pancake():
    return [
        L(WHITE, E(2, 20, 30, 30)),
        L("#D8A050", E(5, 18, 27, 26), E(5, 14, 27, 22), E(5, 10, 27, 18)),
        L("#E8C070", E(7, 10.5, 25, 16.5), shade="flat"),
        L("#B8601A", Ln([(5, 15), (27, 15)], 0.8), Ln([(5, 19), (27, 19)], 0.8), shade="flat", clip=1),
        L(GOLD, RR(12, 9, 20, 13, 1.2)),
        L("#A8601A", Ln([(10, 13), (8, 18)], 1.6), shade="flat"),
    ]


@icon
def sugar():  # a pile of cubes
    def cube(x, y):
        return [P((x, y + 2), (x + 4, y), (x + 8, y + 2), (x + 4, y + 4)), P((x, y + 2), (x + 4, y + 4), (x + 4, y + 9), (x, y + 7)),
                P((x + 8, y + 2), (x + 4, y + 4), (x + 4, y + 9), (x + 8, y + 7))]
    return [
        L(WHITE, *cube(4, 19), *cube(20, 19)),
        L("#E8EEF4", *cube(12, 19)),
        L(WHITE, *cube(8, 11), *cube(16, 11), cast=True),
        L(WHITE, *cube(12, 3), cast=True),
    ]


@icon
def cheese():
    return [
        L("#F6C84A", P((3, 14), (27, 6), (29, 12), (29, 26), (3, 26))),
        L("#FFE48A", P((3, 14), (27, 6), (29, 12)), shade="flat"),
        L("#D8A020", C(9, 19, 2.2), C(18, 21, 1.6), C(24, 16, 2), C(14, 15, 1.2), shade="flat"),
    ]


@icon
def butter():
    return [
        L(STEEL_HI, E(2, 20, 30, 30)),
        L("#F6E07A", P((5, 16), (11, 11), (27, 11), (27, 21), (21, 26), (5, 26))),
        L("#FFF0B0", P((5, 16), (11, 11), (27, 11), (21, 16)), shade="flat"),
        L("#D8B840", P((21, 16), (27, 11), (27, 21), (21, 26)), shade="flat"),
    ]


@icon
def ice_cream():
    return [
        L("#D8A050", P((9, 15), (23, 15), (16, 30))),
        L("#B8742E", Ln([(11, 17), (18, 25)], 0.8), Ln([(16, 16), (20, 20)], 0.8), Ln([(21, 17), (14, 25)], 0.8),
          Ln([(16, 16), (12, 20)], 0.8), shade="flat", clip=0),
        L("#F4B8C8", C(16, 9, 6.5), C(11, 13, 3.5), C(21, 13, 3.5)),
        L(RED, C(16, 3, 2)),
        L(WHITE, Ln([(12, 7), (14, 5)], 1.2), shade="flat"),
    ]


@icon
def sandwich():
    return [
        L("#F4D898", P((3, 20), (16, 12), (29, 20), (16, 28))),
        L(GREEN, Ln(hwave(3, 29, 18.5, 1, 3), 2)),
        L("#F6C84A", P((4, 17), (16, 10), (28, 17), (16, 24))),
        L("#E88A9A", Ln([(5, 15.5), (16, 9), (27, 15.5)], 1.6)),
        L(CRUST, P((3, 13), (16, 5), (29, 13), (16, 21))),
        L("#E8C080", P((6, 13), (16, 7), (26, 13), (16, 19)), shade="flat"),
    ]


@icon
def meat():  # a drumstick
    return [
        L("#F0E8D4", Ln([(21, 21), (27, 27)], 2.6), C(27, 28.5, 1.8), C(28.5, 27, 1.8)),
        L("#A8501A", E(3, 3, 23, 23), cut(P((20, 14), (24, 24), (14, 20)))),
        L("#D87A3A", Ln([(8, 8), (11, 6.5)], 1.6), shade="flat"),
    ]


@icon
def bacon():
    return [
        L("#D8603A", P(hwave(3, 29, 9, 2, 1.5) + hwave(29, 3, 22, 2, 1.5, 0))),
        L("#F4C8A8", Ln(hwave(4, 28, 12.5, 2, 1.5), 1.5), Ln(hwave(4, 28, 18, 2, 1.5), 1.5), shade="flat"),
        L("#A8401A", Ln(hwave(4, 28, 15.3, 2, 1.5), 1.0), shade="flat"),
    ]


@icon
def burger():
    return [
        L(CRUST, E(4, 3, 28, 17), cut(R(0, 13, 32, 32)), RR(4, 11, 28, 13.5, 1)),
        L(WHITE, C(10, 7, 0.7), C(15, 5.5, 0.7), C(20, 7, 0.7), C(17, 9.5, 0.7), shade="flat"),
        L(GREEN, P(hwave(3, 29, 14.5, 1, 3) + [(29, 16.5), (3, 16.5)])),
        L(GOLD, P((4, 15.5), (28, 15.5), (25, 19.5), (7, 18))),
        L("#6A3418", RR(4, 17.5, 28, 22.5, 2.5)),
        L(CRUST, RR(4, 22, 28, 28.5, 3)),
    ]


@icon
def omelette():
    return [
        L(WHITE, E(2, 10, 30, 28)),
        L("#F6D24A", E(6, 12, 26, 26), cut(Ln(hwave(5, 27, 19, 1.5, 1), 1.2)), E(6, 18, 26, 26)),
        L(GREEN, C(11, 15, 1), C(19, 22, 1), C(21, 15, 1), shade="flat"),
        L("#E2452B", C(14, 22, 1.1), C(23, 19, 1), shade="flat"),
    ]


@icon
def soup():
    return [
        L(STEEL_HI, Ln(vwave(11, 2, 9, 1, 1), 1.2), Ln(vwave(17, 1.5, 8.5, 1, 1, 2), 1.2), shade="flat"),
        L("#E8801E", E(3, 11, 29, 18)),
        L("#3A6AC8", P((3, 14.5), (29, 14.5), (25, 27), (7, 27)), R(11, 26, 21, 29)),
        L("#F28A3A", C(10, 14, 1.2), C(19, 13.5, 1.2), shade="flat"),
        L(GREEN, C(14.5, 14, 1), C(23, 14.5, 1), shade="flat"),
        L(WHITE, Ln([(6, 18), (8, 22)], 1.0), shade="flat"),
    ]


@icon
def salad():
    return [
        L(LEAF, leaf((16, 16), (5, 7), 4), leaf((16, 16), (27, 7), 4), leaf((16, 16), (16, 4), 3.4)),
        L("#E2452B", C(10, 13, 2.6), C(22, 13, 2.6)),
        L(WHITE, P((3, 15), (29, 15), (25, 27), (7, 27)), R(11, 26, 21, 29)),
        L("#8FD16A", Ln([(6, 19), (26, 19)], 1.0), shade="flat"),
    ]


@icon
def juice():
    return [
        L("#E4EEF4", P((8, 6), (24, 6), (22, 29), (10, 29))),
        L(ORANGE, P((8.6, 12), (23.4, 12), (22, 28), (10, 28)), shade="flat"),
        L("#F2E040", Ln([(13, 11), (19, 2)], 1.6)),
        L(ORANGE, C(23.5, 7, 4), cut(C(23.5, 7, 2.6))),
        L("#FFD08A", Ln([(11, 15), (11.5, 24)], 1.1), shade="flat"),
    ]


@icon
def jam():
    return [
        L("#C8203A", RR(7, 10, 25, 29.5, 3)),
        L("#E8D4A8", RR(6, 5, 26, 11, 1.5)),
        L(RED, Ln([(6.5, 7), (25.5, 7)], 1.0), shade="flat"),
        L(WHITE, RR(10, 15, 22, 23, 1)),
        L("#C8203A", C(16, 19, 2.2), shade="flat"),
        L("#F25A6A", Ln([(9, 24), (9, 27)], 1.1), shade="flat"),
    ]


@icon
def wine():
    return [
        L("#2F6A3A", RR(4, 12, 13, 29.5, 3), R(6.5, 3, 10.5, 13)),
        L("#E8D4A8", R(6.5, 7, 10.5, 12), shade="flat"),
        L("#E4EEF4", E(15, 7, 29, 19), R(21, 18, 23, 27), E(17, 26, 27, 29.5)),
        L("#8A1A3A", E(15.6, 11, 28.4, 18.6), shade="flat", clip=1),
    ]


@icon
def popcorn():
    return [
        L(WHITE, C(10, 9, 3.6), C(16, 6, 3.8), C(22, 9, 3.6), C(13, 12, 3.4), C(19, 12, 3.4)),
        L("#FFE680", C(11, 8, 1), C(17, 5, 1), C(21, 11, 1), shade="flat"),
        L(WHITE, P((7, 12), (25, 12), (22, 30), (10, 30))),
        L(RED, P((9.5, 12), (12.5, 12), (13, 30), (11, 30)), P((14.5, 12), (17.5, 12), (17.5, 30), (14.5, 30)),
          P((19.5, 12), (22.5, 12), (21, 30), (19, 30)), shade="flat", clip=2),
    ]


@icon
def sushi():
    return [
        L(WHITE, RR(3, 15, 15, 26, 3), RR(17, 15, 29, 26, 3)),
        L("#F28A5A", RR(3, 11, 15, 18, 3)),
        L("#FFC0A0", Ln([(6, 13), (8, 16)], 0.9), Ln([(10, 13), (12, 16)], 0.9), shade="flat"),
        L("#2A3A2A", R(8, 11, 10, 26), shade="flat"),
        L("#C8203A", RR(17, 11, 29, 18, 3)),
        L("#F25A6A", Ln([(20, 13), (22, 16)], 0.9), Ln([(24, 13), (26, 16)], 0.9), shade="flat"),
    ]


@icon
def candy():  # a wrapped sweet
    return [
        L("#E86AA0", P((10, 16), (3, 9), (2, 23)), P((22, 16), (29, 9), (30, 23))),
        L("#E2452B", C(16, 16, 7.5)),
        L(WHITE, Ln(arc(16, 16, 4.5, 200, 340), 1.4), Ln(arc(16, 16, 4.5, 20, 160), 1.4), shade="flat"),
    ]


@icon
def syrup():
    return [
        L("#B8601A", RR(9, 11, 23, 29.5, 3), R(13, 5, 19, 11), E(8, 13, 13, 19)),
        L("#E8D4A8", R(9, 16, 23, 24), shade="flat", clip=0),
        L("#B8601A", leaf((16, 23), (16, 17), 2.4), shade="flat"),
        L(RED, RR(12, 2, 20, 6, 1)),
        L("#F0A050", Ln([(11, 26), (11, 28)], 1.1), shade="flat"),
    ]


@icon
def tea():
    return [
        L(STEEL_HI, Ln(vwave(13, 2, 9, 1, 1), 1.2), Ln(vwave(19, 1.5, 8.5, 1, 1, 2), 1.2), shade="flat"),
        L(WHITE, Ln(arc(25, 18, 3.5, -90, 90), 2)),
        L(WHITE, P((5, 12), (26, 12), (23, 25), (8, 25))),
        L("#A8601A", E(6, 11, 25, 14.5), shade="flat"),
        L(WHITE, E(2, 24, 29, 29)),
        L("#7FB8F0", Ln([(7, 17), (24, 17)], 1.2), shade="flat", clip=2),
    ]


@icon
def coffee():
    return [
        L(STEEL_HI, Ln(vwave(14, 2, 9, 1, 1), 1.2), Ln(vwave(20, 1.5, 8.5, 1, 1, 2), 1.2), shade="flat"),
        L("#8A4A2A", Ln(arc(24, 19, 4, -90, 90), 2.2)),
        L("#8A4A2A", RR(7, 11, 24, 28, 3)),
        L("#3A1E10", E(8, 10, 23, 14), shade="flat"),
        L("#D8B07A", E(10.5, 11, 20.5, 13), shade="flat"),
        L("#B87A5A", Ln([(10, 16), (10, 24)], 1.2), shade="flat"),
    ]


@icon
def chocolate():
    sq = [RR(x, y, x + 6.5, y + 5.5, 1) for x in (6, 13.5) for y in (6, 13, 20)]
    return [
        L("#5A3018", RR(4, 4, 23, 28, 2)),
        L("#7A4A28", *sq, shade="flat"),
        L(WHITE if False else STEEL_HI, P((20, 4), (28, 4), (28, 28), (20, 28), (22, 24), (19, 20), (22, 16), (19, 12), (22, 8))),
        L(STEEL, Ln([(24, 8), (24, 24)], 1.0), shade="flat"),
    ]


@icon
def fries():
    sticks = [RR(x, y, x + 3.2, 24, 1) for x, y in ((8, 6), (11.5, 3), (15, 5), (18.5, 2.5), (22, 6))]
    return [
        L(GOLD, *sticks),
        L(YELLOW, *[Ln([(x + 1, y + 2), (x + 1, y + 5)], 0.9) for x, y in ((8, 6), (11.5, 3), (15, 5), (18.5, 2.5), (22, 6))],
          shade="flat"),
        L("#E2352B", P((6, 13), (26, 13), (24, 30), (8, 30))),
        L("#FFE680", C(16, 21, 3)),
        L("#E2352B", cut(C(16, 21, 1.4)), C(16, 21, 1.2), shade="flat"),
    ]


@icon
def roast():  # a roast chicken
    return [
        L(WHITE, E(2, 20, 30, 30)),
        L("#C8742E", E(5, 9, 25, 26), C(23, 20, 4.5), C(9, 21, 4.5)),
        L("#F0E8D4", C(27, 18, 1.6), C(5, 18, 1.6)),
        L("#E8A050", Ln([(9, 13), (13, 11)], 1.6), shade="flat"),
        L(GREEN, leaf((16, 25), (10, 27), 1.4), leaf((16, 25), (22, 27), 1.4)),
    ]


@icon
def stew():  # a cooking pot
    return [
        L(DARK, Ln([(3, 13), (6, 13)], 2.4), Ln([(26, 13), (29, 13)], 2.4)),
        L("#5A5A6A", RR(5, 10, 27, 27, 4), R(8, 26, 11, 29.5), R(21, 26, 24, 29.5)),
        L("#A8501A", E(6, 8, 26, 13)),
        L("#F28A3A", C(11, 10, 1.4), C(19, 9.5, 1.2), shade="flat"),
        L("#E8D4A8", C(15, 10.5, 1.2), C(22, 11, 1), shade="flat"),
        L(STEEL_HI, Ln(vwave(12, 1.5, 6.5, 0.8, 1), 1.1), Ln(vwave(20, 1.5, 6, 0.8, 1, 2), 1.1), shade="flat"),
    ]


@icon
def toast():
    return [
        L("#C8803A", RR(5, 6, 27, 29, 3), C(9.5, 8.5, 5), C(22.5, 8.5, 5)),
        L("#F0C070", RR(8, 11, 24, 26.5, 2), C(11, 11, 3.2), C(21, 11, 3.2), shade="flat"),
        L("#F6E07A", RR(11, 14, 21, 21, 1.5)),
    ]
