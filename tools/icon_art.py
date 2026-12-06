"""Icon designs for every element, drawn with icon_lib (Style A "Crisp Outline").

Each entry maps an element id to a function returning its layers (bottom to top).
A hand-made gfx/icons/<id>.png always wins over the design here.
Rule: every icon must show the thing itself - no letters, no abstract badges.
"""
import math

from icon_lib import (C, E, L, Ln, P, R, RR, arc, cut, flake, gust, hwave, leaf, rot_rect,
                      spiral, star, vwave)

ICONS = {}


def icon(fn):
    key = fn.__name__.rstrip("_")
    assert key not in ICONS, f"two designs for {key}"
    ICONS[key] = fn
    return fn


def load_all():
    """Every part of the icon designs (this file holds the first 100 and the shared helpers)."""
    import icon_art_creatures, icon_art_life, icon_art_people, icon_art_places, icon_art_things, icon_art_world  # noqa
    return ICONS


# --- Palette -----------------------------------------------------------------------
RED, ORANGE, YELLOW, GOLD = "#E2452B", "#F6A524", "#FFE680", "#F6D24A"
BLUE, DEEP, LIGHTBLUE, SHINE, ICE = "#2F7FE0", "#2460B8", "#7FB8F0", "#E6F2FF", "#BFE6FF"
GREY, ROCK, PALE, CLOUD = "#8C8C9C", "#7C7C8C", "#9FB3C8", "#E6ECF4"
SOIL, BROWN, TAN, SAND, BARK = "#7B4A2A", "#8A5A32", "#B98D62", "#E0BE7A", "#A0703A"
GREEN, LEAF, DARKLEAF, LIME = "#3F9A3A", "#4FAF45", "#2F7A3A", "#8FD16A"
DARK, WHITE = "#2A2030", "#F4F6FA"

# Materials: anything made of wood, metal or building stone uses these, so it matches from icon to icon.
# Each is a part's base colour (the renderer derives its light and shadow); pick the tone for the part's role.
WOOD_DEEP, WOOD_DARK, WOOD, WOOD_LIGHT = "#5A3A1A", "#8A5A2E", BARK, "#C8944A"  # grain/rims, frames, logs and handles, cut planks
IRON, STEEL, STEEL_HI = "#6E7686", "#8C96A8", "#D0D8E4"                         # dark metal, steel, its shine
STONE_W = "#B8B4C4"                                                             # dressed building stone


def mound(x0, x1, top, bottom=29):
    """A pile: the top of an ellipse, flat at the bottom."""
    return [E(x0, top, x1, top + 2 * (bottom - top)), cut(R(0, bottom, 32, 32))]


def flame(cx, base, s=1.0):
    """The Fire icon's flame, scaled to height ~28*s, bottom at `base`."""
    def tf(pts):
        return [(cx + (x - 16) * s, base + (y - 29.5) * s) for x, y in pts]
    outer = [E(cx - 9 * s, base - 16.5 * s, cx + 9 * s, base),
             P(tf([(7.4, 21), (8.5, 10), (12.5, 14.5), (16, 1.8), (19.8, 12), (23, 7), (24.6, 21)]))]
    mid = [E(cx - 5.5 * s, base - 12 * s, cx + 5.5 * s, base - 1.5 * s),
           P(tf([(10.8, 23), (12.5, 14.5), (15, 18), (17, 9.5), (19.3, 17), (21.2, 23)]))]
    core = [E(cx - 2.8 * s, base - 8 * s, cx + 2.8 * s, base - 2.5 * s)]
    return [L(RED, *outer), L(ORANGE, *mid), L(YELLOW, *core, shade="flat")]


def cloud_ops(cx, cy, w=1.0):
    return [C(cx - 7 * w, cy + 2.5 * w, 5 * w), C(cx - 1.5 * w, cy - 2 * w, 6.5 * w), C(cx + 6 * w, cy + 0.5 * w, 5.5 * w),
            RR(cx - 12 * w, cy + 1 * w, cx + 12.5 * w, cy + 7.5 * w, 3.5 * w)]


def drop(cx, cy, s=1.0):
    """Water drop, point up, centre of the round part at (cx, cy)."""
    return [C(cx, cy, 4 * s), P((cx - 3.7 * s, cy - 1.2 * s), (cx, cy - 8 * s), (cx + 3.7 * s, cy - 1.2 * s))]


def house_ops(x0, y0, x1, y1, roof_h):
    walls = R(x0, y0, x1, y1)
    roof = P((x0 - 2, y0 + 1), ((x0 + x1) / 2, y0 - roof_h), (x1 + 2, y0 + 1))
    return walls, roof


def pine(cx, top, h, w):
    return P((cx, top), (cx - w * 0.6, top + h * 0.45), (cx - w * 0.3, top + h * 0.45),
             (cx - w, top + h), (cx + w, top + h), (cx + w * 0.3, top + h * 0.45), (cx + w * 0.6, top + h * 0.45))


# === Base elements ====================================================================
# Fire, Water, Steam and Life began as the hand-made Phase 0 references (art/phase0/style_A_crisp_outline);
# these are the same shapes, so they're shaded like every other icon.
@icon
def fire():  # a flame: outer flame, inner flame, hot core
    return [
        L(RED, E(7, 13, 25, 29.5), P((7.4, 21), (8.5, 10), (12.5, 14.5), (16, 1.8), (19.8, 12), (23, 7), (24.6, 21))),
        L(ORANGE, E(10.5, 17.5, 21.5, 28), P((10.8, 23), (12.5, 14.5), (15, 18), (17, 9.5), (19.3, 17), (21.2, 23))),
        L(YELLOW, E(13.2, 21.5, 18.8, 27)),
    ]


@icon
def water():  # a drop, with a shine
    return [
        L(BLUE, E(7.5, 12, 24.5, 29.5), P((8.1, 17.5), (16, 1.8), (23.9, 17.5))),
        L(ICE, E(10.5, 16, 13.5, 22), shade="flat"),
    ]


@icon
def steam():  # a low cloud with wisps rising off it
    return [
        L(PALE, E(2.5, 18, 13, 28.5), E(8, 13.5, 19.5, 25), E(15, 14.5, 26.5, 26), E(20, 19, 29.5, 28.5), E(4, 20, 28, 29.5)),
        L("#D7E4F0", Ln(vwave(9.5, 12, 3, 1.5, 1), 2.2), Ln(vwave(16.5, 11, 2.6, 1.5, 1, math.pi), 2.2),
          Ln(vwave(23, 12.5, 4, 1.5, 1), 2.2), shade="flat"),
    ]


@icon
def life():  # a sprout in a little mound of soil
    return [
        L(SOIL, E(6, 24.5, 26, 31)),
        L(GREEN, Ln([(16, 27), (16, 21), (15.5, 15)], 2.6), leaf((16, 19.5), (4.5, 11.5), 4.2), leaf((16, 15.5), (27.5, 4.5), 5.2)),
        L(LIME, Ln([(16.5, 15), (24, 7.5)], 1.2), shade="flat"),
    ]


@icon
def earth():  # a chunk of dirt
    return [
        L(BROWN, P((3, 19), (5, 12), (10, 8.5), (14, 9.5), (18, 6.5), (24, 8), (28.5, 13), (28, 19), (29, 23),
                   (24, 27.5), (17, 26.5), (11, 28), (5, 25))),
        L("#5E3A20", P((3.5, 21), (5, 25), (11, 28), (17, 26.5), (24, 27.5), (29, 23), (28.5, 21), (23, 24),
                       (16, 23), (10, 24.5)), shade="flat"),
        L("#6A4224", Ln([(9, 13), (12, 15)], 1.3), Ln([(20, 11), (22, 14.5)], 1.3), Ln([(14, 19), (17, 18)], 1.3),
          shade="flat"),
        L(TAN, E(15, 13, 19, 16), E(6.5, 16, 10, 18.5), E(22, 17, 25.5, 19.5), cast=True),
    ]


@icon
def air():  # a pale orb of swirling wind
    return [
        L(PALE, C(16, 16, 12.5)),
        L("#EEF4FA", Ln(gust(6, 18, 14, up=True, r=4), 2), Ln(gust(9, 21, 20, up=False, r=3.6), 2), shade="flat"),
    ]


@icon
def mud():  # a wet, glossy splat of mud with a bubble
    return [
        L("#5E3E24", E(2, 15, 30, 29.5), E(4, 13, 14, 21), E(17, 12, 27, 20)),
        L("#6E4A2B", E(17, 8, 25, 16), cut(R(0, 13.5, 32, 32)), cast=True),
        L("#A87A54", Ln([(7, 18.5), (11, 17)], 1.6), Ln([(15, 23), (21, 22.5)], 1.6), Ln([(19.5, 10), (21, 9.4)], 1.3),
          shade="flat"),
        L("#5E3E24", C(5, 9, 1.8), C(27.5, 9, 1.4)),
    ]


# === Tier 1-2 ===========================================================================
@icon
def lava():
    return [
        L(RED, E(2.5, 13, 29.5, 29)),
        L(ORANGE, E(6, 16.5, 26, 26.5)),
        L(YELLOW, E(10, 19, 19, 23.5), shade="flat"),
        L("#4A3438", E(4, 14, 11, 19), E(19.5, 22, 27, 27), E(21, 14, 26, 17.5), cast=True),
        L(ORANGE, C(12, 8, 2.6), C(19, 5, 2)),
    ]


@icon
def dust():
    return [
        L("#C8AA80", *cloud_ops(15, 15, 0.95)),
        L("#9A7E58", C(9, 18, 1.2), C(15, 13, 1.2), C(21, 17, 1.2), C(13, 20, 1.0), C(19, 21, 1.0), shade="flat"),
        L("#C8AA80", C(26, 25, 1.7), C(21, 27.5, 1.3), C(6, 26, 1.5), C(27.5, 7, 1.3)),
    ]


@icon
def energy():
    return [
        L(ORANGE, star(16, 16, 14, 4.2, n=4, rot=-90)),
        L(GOLD, star(16, 16, 9, 3.2, n=4, rot=-45), shade="flat"),
        L(YELLOW, C(16, 16, 3.8), shade="flat"),
    ]


@icon
def mist():
    return [
        L("#C8D6E4", Ln(hwave(4, 26, 9, 1.4), 3.2), Ln(hwave(6, 28, 16, 1.4, phase=2), 3.2),
          Ln(hwave(3, 25, 23, 1.4, phase=1), 3.2)),
    ]


@icon
def stone():
    return [
        L(GREY, E(3, 10, 29, 28), E(6, 7, 21, 22)),
        L("#6A6A7C", Ln([(19, 12), (16.5, 16), (19, 20)], 1.4), Ln([(9, 21), (12, 23)], 1.3), shade="flat"),
    ]


@icon
def sand():
    return [
        L(SAND, *mound(3, 29, 11)),
        L("#B8935A", C(10, 21, 1.1), C(16, 17, 1.0), C(21, 23, 1.1), C(14, 25, 1.0), C(23, 18, 1.0), C(7, 26, 1.0),
          shade="flat"),
    ]


@icon
def cloud():
    return [L(CLOUD, *cloud_ops(16, 14))]


@icon
def rain():
    return [
        L(PALE, *cloud_ops(16, 10, 0.95)),
        L(BLUE, *drop(9.5, 25, 0.62), *drop(16.5, 27, 0.62), *drop(23.5, 25, 0.62)),
    ]


@icon
def sea():
    back = [(2, 26)] + hwave(2, 30, 11, 1.8, periods=2) + [(30, 26)]
    front = [(2, 29)] + hwave(2, 30, 18, 1.8, periods=2, phase=2.5) + [(30, 29)]
    return [
        L(DEEP, P(back)),
        L(BLUE, P(front)),
        L(SHINE, Ln(hwave(5, 13, 17.5, 1.0, periods=0.5, phase=2.5), 1.6),
          Ln(hwave(19, 27, 17.5, 1.0, periods=0.5, phase=2.5), 1.6), shade="flat"),
    ]


@icon
def pressure():  # a pressure gauge
    ticks = [Ln([(16 + 7 * math.cos(a), 17 + 7 * math.sin(a)),
                 (16 + 8.6 * math.cos(a), 17 + 8.6 * math.sin(a))], 1.3)
             for a in [math.radians(d) for d in (150, 195, 240, 285, 330, 15)]]
    return [
        L(GREY, R(13, 2, 19, 7), C(16, 17, 12.5)),
        L("#F0F2F6", C(16, 17, 9.8)),
        L("#4A4A5A", *ticks, shade="flat"),
        L(RED, Ln([(16, 17), (22.5, 10.5)], 2.2), shade="flat"),
        L("#4A4A5A", C(16, 17, 2), shade="flat"),
    ]


@icon
def volcano():
    return [
        L(ORANGE, C(12.5, 5.5, 2.3), C(19.5, 4.5, 2.6), C(16, 3, 1.8)),
        L("#7A5038", P((2.5, 29), (11.5, 10), (20.5, 10), (29.5, 29))),
        L(RED, P((11.5, 10), (20.5, 10), (19, 13), (13, 13)), Ln([(15, 11), (14, 17), (15.5, 22)], 2.6),
          Ln([(18.5, 11), (20, 16)], 2.2)),
    ]


@icon
def glass():  # a drinking glass
    return [
        L("#A8D8F0", P((7.5, 6), (24.5, 6), (22, 28.5), (10, 28.5))),
        L("#5FA8D8", P((9.4, 18), (22.6, 18), (22, 28.5), (10, 28.5)), shade="flat"),
        L("#E4F6FF", E(7.5, 4, 24.5, 8.5), shade="flat"),
        L(WHITE, Ln([(11, 11), (12, 24)], 1.6), shade="flat"),
    ]


@icon
def lightning():
    return [L(GOLD, P((19, 2), (8.5, 17.5), (15, 17.5), (11, 30), (24.5, 12.5), (17.5, 12.5), (22.5, 2)))]


@icon
def storm():
    return [
        L("#5A6278", *cloud_ops(16, 10)),
        L(GOLD, P((17, 15), (11.5, 23.5), (16, 23.5), (13, 30), (22.5, 20), (18, 20), (21, 15))),
    ]


@icon
def swamp():
    return [
        L("#4E6A3A", E(2, 17, 30, 29.5)),
        L("#6A8A4A", E(6, 20, 26, 27), shade="flat"),
        L(LEAF, E(18, 21, 25.5, 24.5), shade="flat"),
        L(GREEN, Ln([(9, 23), (8, 9)], 2.2), Ln([(13.5, 22), (14.5, 12)], 2.2), Ln([(25, 20), (26, 12)], 2)),
        L("#7A4A2A", E(6.4, 6, 9.6, 13), E(13, 9, 16.2, 15.5), cast=True),
    ]


@icon
def clay():
    return [
        L("#C47048", RR(3, 9, 23, 27, 5)),
        L("#E09468", RR(3, 9, 23, 15, 4), shade="flat"),
        L("#A85A38", E(9, 10, 15.5, 13.5), shade="flat"),
        L("#C47048", C(25, 24, 4.2), cast=True),
    ]


@icon
def brick():
    return [
        L("#B5462E", R(3, 14, 23, 27)),
        L("#D2694A", P((3, 14), (9, 8), (29, 8), (23, 14)), shade="flat"),
        L("#8A3424", P((23, 14), (29, 8), (29, 21), (23, 27)), shade="flat"),
    ]


@icon
def plant():  # a leafy plant: more leaves than the Life sprout
    return [
        L(SOIL, E(6, 23.5, 26, 30)),
        L(GREEN, leaf((16, 26), (3.5, 15), 4.2), leaf((16, 26), (28.5, 15), 4.2),
          leaf((16, 26), (10, 4), 3.8), leaf((16, 26), (22.5, 3.5), 3.8)),
        L(LIME, Ln([(15, 22), (11, 9)], 1.2), Ln([(17, 22), (21.5, 8.5)], 1.2), shade="flat"),
    ]


@icon
def seed():
    return [
        L(BARK, leaf((7, 26), (21, 4), 6.2)),
        L("#D8B07A", Ln([(10, 22), (16, 11)], 1.5), shade="flat"),
        L("#8A5E30", leaf((16, 29), (28, 19), 3.6), cast=True),
    ]


@icon
def wave():
    curl_pts = [(2, 29), (2, 20), (6, 12), (12, 6.5), (19, 4.5), (25, 6.5), (28.5, 11.5), (27.5, 16), (24, 17),
                (23, 13.5), (20, 11.5), (16.5, 12.5), (14, 16.5), (15, 22.5), (19, 27), (29.5, 29.5)]
    return [
        L(BLUE, P(curl_pts)),
        L(SHINE, Ln([(5, 15), (9, 9.5), (15, 6.5), (21, 6), (26, 8.5), (27.5, 12)], 2), shade="flat"),
    ]


@icon
def metal():  # an ingot
    return [
        L("#8C96A8", P((3, 26), (9, 14), (23, 14), (29, 26))),
        L("#D0D8E4", P((9, 14), (23, 14), (21, 10), (11, 10)), shade="flat"),
        L(WHITE, Ln([(8.5, 22), (11, 17)], 1.5), shade="flat"),
    ]


@icon
def ash():
    return [
        L("#6A6A72", *mound(3, 29, 14)),
        L("#9A9AA4", E(8, 18, 12, 20), E(17, 16, 21, 18.5), E(20, 23, 25, 25), shade="flat"),
        L(ORANGE, C(12, 23.5, 1.3), C(17.5, 21, 1.2), C(23, 19.5, 1.0), shade="flat"),
        L("#9A9AA4", Ln(vwave(16, 4, 11, 1.2), 1.8)),
    ]


@icon
def geyser():
    return [
        L("#7A5038", *mound(3, 29, 22)),
        L(LIGHTBLUE, P((12.5, 25), (14, 9), (18, 9), (19.5, 25))),
        L("#D7ECFF", C(11.5, 8.5, 3.6), C(16, 5.5, 4), C(20.5, 8.5, 3.6)),
        L(LIGHTBLUE, C(7.5, 14, 1.6), C(24.5, 14, 1.6), C(9, 19, 1.3), C(23, 19, 1.3)),
    ]


# === Air, sky and weather =================================================================
@icon
def wind():
    # three gusts, staggered so no curl runs into another line
    return [
        L("#B8C8DA",
          Ln(gust(3, 15, 9.5, up=True, r=3.5), 2.4),
          Ln(gust(6, 26, 17, up=True, r=3.4), 2.4),
          Ln(gust(4, 18, 22.5, up=False, r=3.2), 2.4)),
    ]


@icon
def puddle():
    return [
        L(BLUE, E(3, 18, 29, 28.5)),
        L(LIGHTBLUE, Ln(arc(16, 23, 6, 0, 360, n=30, ry=2.2), 1.4), shade="flat"),
        L(BLUE, *drop(16, 11, 0.8)),
    ]


@icon
def mountain():
    return [
        L(ROCK, P((2, 29), (12, 7), (17, 14.5), (21, 9.5), (30, 29))),
        L("#F0F4FA", P((12, 7), (9.3, 13), (11.5, 12), (13.5, 13.8), (15, 12.4)),
          P((21, 9.5), (19.3, 12.6), (21, 12), (22.8, 12.8)), shade="flat"),
    ]


@icon
def sky():
    return [
        L("#5FA8E8", RR(3, 3, 29, 29, 7)),
        L(WHITE, C(11.5, 17, 4), C(17.5, 13.5, 5), C(22.5, 17.5, 3.8), E(7, 16, 26.5, 21.5)),
        L(GOLD, C(9, 8.5, 2.6), shade="flat"),
    ]


@icon
def sun():
    rays = [P((16 + 9.6 * math.cos(math.radians(a - 13)), 16 + 9.6 * math.sin(math.radians(a - 13))),
              (16 + 14 * math.cos(math.radians(a)), 16 + 14 * math.sin(math.radians(a))),
              (16 + 9.6 * math.cos(math.radians(a + 13)), 16 + 9.6 * math.sin(math.radians(a + 13))))
            for a in range(0, 360, 45)]
    return [L(ORANGE, *rays), L(GOLD, C(16, 16, 8.5))]


@icon
def moon():
    return [
        L("#E8E0B8", C(15, 16, 12), cut(C(21, 12, 9.5))),
        L("#C4BA8E", C(8.5, 18, 1.8), C(12.5, 24, 1.4), C(7.5, 11.5, 1.2), shade="flat"),
    ]


@icon
def star_():
    return [L(GOLD, star(16, 16.5, 14, 5.8)), L(YELLOW, star(16, 16.5, 5.5, 2.4), shade="flat")]


@icon
def rainbow():
    bands = [(RED, 12.5), (ORANGE, 10.2), (GOLD, 7.9), (LEAF, 5.6)]
    layers = [L(col, Ln(arc(16, 23, r, 180, 360), 2.5), shade="flat") for col, r in bands]
    layers.append(L(WHITE, C(4.5, 24, 3), C(8, 25.5, 2.5), E(1.8, 24, 10, 28), C(27.5, 24, 3), C(24, 25.5, 2.5),
                    E(22, 24, 30.2, 28)))
    return layers


@icon
def cold():  # a thermometer reading low, with a snowflake
    return [
        L("#E8EEF4", RR(8, 3, 14, 23, 3), C(11, 24.5, 5.2)),
        L(BLUE, R(10, 13, 12, 24), C(11, 24.5, 3.3), shade="flat"),
        L("#BFDCF8", *flake(23, 11, 6, 2.1)),
    ]


@icon
def snow():
    return [L("#DCEBFA", *flake(16, 16, 13, 2.6)), L(WHITE, C(16, 16, 2.6), shade="flat")]


@icon
def ice():  # an ice cube
    return [
        L("#8FCBEA", R(5, 12, 22, 28.5)),
        L("#D4F0FF", P((5, 12), (11, 5.5), (28, 5.5), (22, 12)), shade="flat"),
        L("#5FA8D8", P((22, 12), (28, 5.5), (28, 22), (22, 28.5)), shade="flat"),
        L(WHITE, Ln([(8.5, 15.5), (8.5, 21)], 1.6), shade="flat"),
    ]


@icon
def tornado():
    return [
        L("#8C96A8", E(3, 3, 29, 9), E(6.5, 7.5, 25.5, 13), E(9.5, 11.5, 22.5, 17), E(12, 15.5, 20.5, 21),
          E(13.5, 19.5, 19, 25), E(14.5, 23.5, 18, 29.5)),
        L(STEEL_HI, Ln(hwave(8, 22, 9.5, 0.6, periods=0.5), 1.3), Ln(hwave(11, 20, 15, 0.6, periods=0.5), 1.3),
          shade="flat"),
        L("#7A5038", C(6, 20, 1.4), C(25, 16, 1.2), C(23.5, 24, 1.1)),
    ]


@icon
def blizzard():
    return [
        L("#DCEBFA", *flake(9.5, 9.5, 6.5, 2.1), *flake(23.5, 8.5, 5, 2.0)),
        L("#B8C8DA", Ln(gust(3, 21, 22, up=True, r=4), 2.4), Ln(gust(8, 25, 28, up=True, r=3), 2.2)),
    ]


@icon
def eclipse():
    return [
        L(GOLD, star(16, 16, 14.2, 10.5, n=12, rot=0)),
        L("#2E2848", C(16, 16, 9.5), shade="flat"),
        L("#4A4268", Ln(arc(16, 16, 7, 200, 260, n=8), 1.4), shade="flat"),
    ]


@icon
def meteor():
    return [
        L(ORANGE, P((2.5, 6), (6, 2.5), (23, 15), (15, 23))),
        L(YELLOW, P((6, 8), (8, 6), (20, 16), (16, 20)), shade="flat"),
        L("#7A5038", C(20, 20, 7.5)),
        L("#5A3A2A", C(17.5, 21.5, 1.8), C(22, 17.5, 1.4), C(22.5, 23.5, 1.2), shade="flat"),
    ]


# === Water and land =========================================================================
@icon
def river():
    return [
        L(LEAF, RR(3, 3, 29, 29, 7)),
        L(BLUE, Ln([(11, 4), (14, 8), (21, 12), (19, 18), (11, 21), (14, 28)], 5.2)),
        L(SHINE, Ln([(13, 7), (17.5, 10)], 1.4), Ln([(16, 19), (12.5, 21)], 1.4), shade="flat"),
    ]


@icon
def lake():
    return [
        L(LEAF, E(2, 9, 30, 28.5)),
        L(BLUE, E(6, 12.5, 26, 25)),
        L(SHINE, Ln([(10, 16.5), (14, 15.5)], 1.4), Ln([(17, 21), (21, 20)], 1.4), shade="flat"),
        L(DARKLEAF, Ln([(5, 15), (4.5, 7)], 1.8), Ln([(7.5, 14), (8, 5)], 1.8)),
    ]


@icon
def waterfall():
    return [
        L(BLUE, E(2.5, 22, 29.5, 29.5)),
        L(ROCK, R(3, 4, 29, 15), E(3, 12, 13, 19), E(20, 12, 29, 19)),
        L("#5FA8E8", R(11.5, 5, 20.5, 25)),
        L(SHINE, Ln([(14, 7), (14, 22)], 1.4), Ln([(18, 9), (18, 21)], 1.4), shade="flat"),
        L(WHITE, C(10.5, 25, 3.2), C(16, 26, 3.8), C(21.5, 25, 3.2)),
    ]


@icon
def beach():
    shore = [(2, 29.5)] + hwave(2, 30, 17, 1.5, periods=1) + [(30, 29.5)]
    return [
        L(BLUE, RR(2, 6, 30, 22, 4)),
        L(SHINE, Ln(hwave(3, 29, 16, 1.5, periods=1), 2.2), shade="flat"),
        L(SAND, P(shore)),
        L("#E2785A", star(22, 24, 3.6, 1.5), shade="flat"),
    ]


@icon
def desert():
    return [
        L(GOLD, C(23, 8, 4.2), shade="flat"),
        L("#C8955A", E(10, 13, 40, 44), cut(R(0, 29, 32, 32)), cut(R(30, 0, 32, 32))),
        L("#E0B068", E(-8, 17, 22, 46), cut(R(0, 29, 32, 32)), cut(R(0, 0, 2, 32))),
    ]


@icon
def oasis():
    return [
        L("#E0B068", E(2, 16, 30, 29.5)),
        L(BLUE, E(5.5, 20, 21, 27)),
        L(BROWN, Ln([(22, 24), (21.5, 15), (19, 8)], 2.4)),
        L(GREEN, leaf((19, 8), (9, 7), 3), leaf((19, 8), (28.5, 7.5), 3), leaf((19, 8), (12, 14), 2.6),
          leaf((19, 8), (27, 13.5), 2.6), leaf((19, 8), (18, 2), 2.4)),
    ]


@icon
def earthquake():
    return [
        L(BROWN, RR(3, 13, 29, 28.5, 3)),
        L(LEAF, RR(3, 10.5, 29, 15.5, 2)),
        L("#241C2E", P((15, 10.5), (18.5, 14.5), (14, 18.5), (18, 23), (15, 28.5), (17.5, 28.5), (20.5, 23),
                       (16.8, 18.5), (21, 14.5), (17.5, 10.5)), shade="flat"),
        L(BROWN, C(8, 5.5, 1.9), C(24.5, 4.5, 1.6), C(21, 7.5, 1.2)),
    ]


@icon
def cave():
    return [
        L(ROCK, *mound(2, 30, 5)),
        L("#241C2E", E(9.5, 14, 22.5, 40), cut(R(0, 29, 32, 32)), shade="flat"),
        L("#5A5A6A", P((12, 16.5), (13.5, 21), (15, 16)), P((17, 15.5), (18.5, 19), (20, 16.5)), shade="flat"),
    ]


@icon
def island():
    return [
        L(BLUE, E(2, 18, 30, 29.5)),
        L(SAND, E(6, 19.5, 26, 25.5)),
        L(LEAF, P((7.5, 23), (14, 8), (17.5, 13), (19.5, 11), (24.5, 23))),
        L(SHINE, Ln([(4.5, 26), (8, 27)], 1.4), Ln([(23, 27.5), (27, 26)], 1.4), shade="flat"),
    ]


@icon
def hot_spring():
    return [
        L(ROCK, E(2, 15, 30, 29.5)),
        L("#4FB8D8", E(6, 17.5, 26, 26)),
        L("#E6EEF6", Ln(vwave(10, 13, 3, 1.3, periods=1), 2.2), Ln(vwave(16, 13, 2, 1.3, periods=1, phase=3), 2.2),
          Ln(vwave(22, 13, 4, 1.3, periods=1), 2.2)),
    ]


@icon
def tide():
    front = [(2, 29.5)] + hwave(2, 30, 19, 1.8, periods=2) + [(30, 29.5)]
    return [
        L("#E8E0B8", C(15, 9, 6.5), cut(C(18.5, 6.5, 5.5))),
        L(BLUE, P(front)),
        L(SHINE, Ln(hwave(4, 28, 24, 0.8, periods=2, phase=1), 1.4), shade="flat"),
    ]


@icon
def salt():  # a salt shaker
    return [
        L("#E8EEF4", RR(9, 11, 23, 29.5, 3)),
        L(WHITE, R(11, 18, 21, 27.5), shade="flat"),
        L("#A8B0C0", RR(9, 4, 23, 12.5, 4)),
        L("#4A4A5A", C(13, 7.5, 0.9), C(16, 6.5, 0.9), C(19, 7.5, 0.9), shade="flat"),
    ]


@icon
def smoke():
    return [
        L("#5A5A64", C(16, 27, 2.5)),
        L("#9A9AA6", C(13.5, 21, 3.6), C(19, 14.5, 4.8), C(12.5, 7.5, 5.4)),
        L("#C4C4CE", Ln([(14.5, 24.5), (17, 18.5)], 1.6), shade="flat"),
    ]


@icon
def obsidian():
    return [
        L("#2E2438", P((8, 28), (4.5, 16), (12, 4.5), (22, 3), (27.5, 14), (24, 26))),
        L("#5A4A78", P((12, 4.5), (22, 3), (17, 13)), P((4.5, 16), (12, 4.5), (17, 13), (10, 20)), shade="flat"),
        L("#B8A8D8", Ln([(9, 12), (12, 7.5)], 1.4), shade="flat"),
    ]


@icon
def crystal():
    return [
        L(ROCK, E(3, 25, 29, 30)),
        L("#9E6ED8", P((5.5, 28), (5, 19), (8.5, 13.5), (12, 19), (11.5, 28)),
          P((20.5, 28), (21, 17), (25, 11.5), (28.5, 17), (26.5, 28))),
        L("#B88AF0", P((12.5, 28), (11.5, 11), (16, 3), (20.5, 11), (19.5, 28))),
        L("#E2D0FA", P((16, 3), (11.5, 11), (12.5, 28), (16, 28)), shade="flat"),
    ]


@icon
def glacier():
    return [
        L("#BFE6FF", P((2, 26), (3.5, 12), (9, 7), (14, 10), (19.5, 4.5), (25.5, 9), (30, 14), (30, 26))),
        L(LIGHTBLUE, Ln([(5, 16), (13, 15), (20, 17), (28, 15)], 1.6), Ln([(4, 21), (12, 21.5), (21, 20), (29, 22)],
                                                                          1.6), shade="flat"),
        L(BLUE, RR(2, 24.5, 30, 29.5, 2)),
    ]


@icon
def iceberg():
    return [
        L(BLUE, RR(2, 17, 30, 29.5, 3)),
        L("#6FA6DA", P((7, 17.5), (25, 17.5), (21, 27), (11, 26)), shade="flat"),
        L("#EAF6FF", P((6.5, 18.5), (11.5, 8), (14.5, 11), (19, 3.5), (26, 18.5))),
    ]


# === Life ================================================================================
@icon
def tree():
    return [
        L(SOIL, R(13.5, 18, 18.5, 29.5)),
        L(GREEN, C(16, 11, 8.5), C(9.5, 15.5, 6), C(22.5, 15.5, 6)),
    ]


@icon
def grass():
    return [
        L(DARKLEAF, P((7, 29.5), (9.5, 11), (12, 29.5)), P((17, 29.5), (20.5, 8), (22, 29.5))),
        L(LEAF, P((3, 29.5), (4.5, 16), (8, 29.5)), P((11, 29.5), (14.5, 4), (17.5, 29.5)),
          P((21, 29.5), (26.5, 13), (28.5, 29.5))),
    ]


@icon
def flower():
    return [
        L(GREEN, Ln([(16, 16), (16, 29.5)], 2.4), leaf((16, 26), (8.5, 20.5), 3), leaf((16, 24), (24, 18.5), 3)),
        L("#E86AA0", C(16, 5.5, 4), C(22, 10, 4), C(19.8, 17, 4), C(12.2, 17, 4), C(10, 10, 4)),
        L(GOLD, C(16, 11.8, 3.6)),
    ]


@icon
def moss():
    return [
        L(GREY, E(3, 11, 29, 29)),
        L(LEAF, C(9, 15, 4.6), C(15.5, 12.5, 5), C(22, 14.5, 4.8), E(5, 13, 27, 19.5), E(4.5, 16, 9.5, 23)),
        L(LIME, C(9, 13.5, 1.2), C(16, 11, 1.2), C(22, 13, 1.2), shade="flat"),
    ]


@icon
def algae():
    return [
        L(GREEN, Ln(vwave(9, 29.5, 6, 1.8, periods=1.5), 2.6), Ln(vwave(16, 29.5, 3, 2, periods=1.5, phase=2), 2.6),
          Ln(vwave(23, 29.5, 8, 1.8, periods=1.2, phase=1), 2.6)),
        L(ICE, C(12.5, 6, 1.6), C(20.5, 4.5, 1.3), C(26, 13, 1.2)),
    ]


@icon
def cactus():
    return [
        L("#E0B068", E(4, 25, 28, 30)),
        L(GREEN, RR(12.5, 5, 19.5, 28, 3.5), RR(5.5, 9.5, 10.5, 19.5, 2.5), R(7, 15.5, 14, 19.5),
          RR(21.5, 7.5, 26.5, 16, 2.5), R(18, 12, 25, 16)),
        L(DARKLEAF, Ln([(16, 8), (16, 25)], 1.2), shade="flat"),
        L("#E86AA0", C(16, 4.2, 2.2), shade="flat"),
    ]


@icon
def mushroom():
    return [
        L("#EADCC4", RR(12, 15, 20, 29, 3)),
        L("#D8402E", E(3.5, 4, 28.5, 28), cut(R(0, 16.5, 32, 32))),
        L(WHITE, C(10.5, 10.5, 2), C(18.5, 7.5, 2.2), C(23.5, 12.5, 1.6), C(15, 13, 1.4), shade="flat"),
    ]


@icon
def forest():
    return [
        L(SOIL, R(7, 19, 9.5, 24), R(22.5, 19, 25, 24), R(14.8, 24, 17.2, 29.5)),
        L(DARKLEAF, pine(8, 6, 15, 6), pine(24, 6, 15, 6)),
        L(GREEN, pine(16, 3, 22, 8.5)),
    ]


@icon
def fruit():  # an apple
    return [
        L("#D8402E", C(12, 18, 7.5), C(20, 18, 7.5), C(16, 22, 7)),
        L(SOIL, Ln([(16, 12), (17, 5.5)], 2)),
        L(GREEN, leaf((17, 7.5), (25.5, 4.5), 2.6)),
        L(WHITE, Ln([(9.5, 15), (10.5, 13)], 1.5), shade="flat"),
    ]


@icon
def coral():
    return [
        L(ROCK, E(5, 25, 27, 30)),
        L("#F07A6A", Ln([(16, 27), (16, 17), (11, 11), (10, 5)], 3), Ln([(16, 17), (21.5, 10), (22.5, 4.5)], 3),
          Ln([(15.5, 22), (8, 18), (5, 12)], 3), Ln([(16.5, 21), (24.5, 18), (27, 12.5)], 3),
          Ln([(13.5, 14), (16, 9)], 2.4)),
    ]


# === Animals ==============================================================================
@icon
def insect():  # a beetle, from above
    legs = []
    for y, dx in ((14, 6), (19, 7), (24, 6)):
        legs += [Ln([(16 - 5, y), (16 - 5 - dx, y - 3)], 1.8), Ln([(16 + 5, y), (16 + 5 + dx, y - 3)], 1.8)]
    return [
        L(DARK, *legs, Ln([(14.5, 6), (11, 2.5)], 1.6), Ln([(17.5, 6), (21, 2.5)], 1.6)),
        L("#2F6A4A", C(16, 8, 3.8)),
        L("#3FAF8A", E(9, 10, 23, 29)),
        L("#2F6A4A", Ln([(16, 12), (16, 28)], 1.3), shade="flat"),
        L("#B8F0D8", Ln([(12, 14), (12, 18)], 1.4), shade="flat"),
    ]


@icon
def worm():
    return [
        L(SOIL, E(3, 24, 29, 30)),
        L("#E88A9A", Ln([(5, 24), (6, 17), (11, 13), (16, 16), (20, 21), (25, 18), (26.5, 11)], 4.2)),
        L("#C86A7A", Ln([(8.5, 14), (10.5, 17)], 1.2), Ln([(17, 15), (16, 19)], 1.2), Ln([(22, 18), (24, 21)], 1.2),
          shade="flat"),
        L(DARK, C(26, 10.2, 0.9), shade="flat"),
    ]


@icon
def fish():
    return [
        L("#F0903A", P((20, 16.5), (29.5, 8.5), (29.5, 24.5)), P((10, 10), (15.5, 4.5), (19, 10.5))),
        L("#F0903A", E(3, 9, 24, 24)),
        L(YELLOW, E(6, 17, 20, 22.5), shade="flat"),
        L(WHITE, C(9.5, 14.5, 2.2), shade="flat"),
        L(DARK, C(9.5, 14.5, 1.0), shade="flat"),
    ]


def egg_shape(cx, cy, rx, ry, k=0.2, n=48):
    """One smooth egg outline: an ellipse that narrows towards the top by k and swells at the
    bottom (cy is its middle, ry half its height)."""
    pts = []
    for i in range(n):
        t = 2 * math.pi * i / n
        up = math.cos(t)  # 1 at the top, -1 at the bottom
        pts.append((cx + rx * math.sin(t) * (1 - k * up), cy - ry * up))
    return P(*pts)


@icon
def egg():
    return [
        L("#F4E8D0", egg_shape(16, 16.5, 9.2, 12.5)),
        L("#C8A878", C(13, 11, 1.0), C(19, 15, 1.1), C(14, 20, 1.0), C(20, 23, 1.0), C(16.5, 7.5, 0.8), shade="flat"),
    ]


@icon
def bird():
    return [
        L(DARK, Ln([(12, 23), (11, 28)], 1.6), Ln([(16, 23), (16, 28)], 1.6)),
        L("#4F8FD8", P((8, 15), (2, 11), (3, 19.5)), E(5, 10, 23, 24.5), C(20.5, 10, 5.5)),
        L("#D8E8F8", E(10, 17, 22, 23.5), shade="flat"),
        L("#2F6FB8", leaf((8.5, 14.5), (19, 19), 3.4), cast=True),
        L(ORANGE, P((25, 8.5), (30, 10.5), (25, 12.5))),
        L(DARK, C(21.5, 9, 1.0), shade="flat"),
    ]


@icon
def lizard():
    legs = [Ln([(14, 11), (9, 9), (8, 6.5)], 2), Ln([(18, 11), (23, 9), (24, 6.5)], 2),
            Ln([(14, 19), (9, 21), (8, 24)], 2), Ln([(18, 19), (23, 21), (24, 24)], 2)]
    return [
        L("#3F9A3A", *legs),
        L("#5FC04A", E(12.5, 7, 19.5, 23), C(16, 5, 3.6), Ln([(16, 21), (16.5, 25.5), (20, 28), (25, 27.5)], 2.8)),
        L("#3F8A32", C(15, 10.5, 1.1), C(17.5, 14.5, 1.1), C(15, 18, 1.1), shade="flat"),
        L(DARK, C(14.4, 4, 0.8), C(17.6, 4, 0.8), shade="flat"),
    ]


@icon
def turtle():
    return [
        L("#9AC870", C(26, 19, 3.6), R(7.5, 20, 11.5, 26.5), R(18.5, 20, 22.5, 26.5), P((5, 21), (2.5, 23), (6, 23))),
        L("#3F8A45", E(5, 8, 25, 32), cut(R(0, 21, 32, 32))),
        L("#C8B070", RR(4.5, 19.5, 25.5, 22.5, 1.5), shade="flat"),
        L("#7AC060", P((12, 12), (18, 12), (19.5, 16), (10.5, 16)), C(8.5, 17.5, 1.6), C(21.5, 17.5, 1.6),
          shade="flat"),
        L(DARK, C(27.2, 18, 0.8), shade="flat"),
    ]


@icon
def frog():
    return [
        L("#5FAF45", E(5, 12, 27, 28.5), C(10, 9.5, 4.5), C(22, 9.5, 4.5), E(2.5, 24, 10, 29), E(22, 24, 29.5, 29)),
        L("#C8E890", E(10, 18, 22, 27.5), shade="flat"),
        L(WHITE, C(10, 9.2, 2.6), C(22, 9.2, 2.6), shade="flat"),
        L(DARK, C(10.4, 9.4, 1.2), C(22.4, 9.4, 1.2), Ln(arc(16, 13, 5, 30, 150, n=10, ry=2.5), 1.2), shade="flat"),
    ]


@icon
def bee():
    return [
        L("#C8E4F8", E(9, 3.5, 16.5, 12.5), E(16, 4, 23.5, 12)),
        L("#F6C624", E(6.5, 11, 27, 25)),
        L(DARK, R(12, 10, 15, 26), R(18.5, 10, 21.5, 26), shade="flat", clip=1),
        L(DARK, C(6.5, 18, 4), P((26, 16.5), (30, 18), (26, 19.5))),
        L(WHITE, C(5.5, 16.8, 1.0), shade="flat"),
    ]


@icon
def butterfly():
    return [
        L("#F08A3A", E(3, 4, 15.5, 17.5), E(16.5, 4, 29, 17.5)),
        L("#B05AC8", E(5, 15, 15.5, 27.5), E(16.5, 15, 27, 27.5)),
        L(YELLOW, C(8.5, 10, 2.2), C(23.5, 10, 2.2), shade="flat"),
        L(DARK, RR(14.4, 6, 17.6, 26, 1.6), Ln([(15, 7), (12, 2.5)], 1.4), Ln([(17, 7), (20, 2.5)], 1.4)),
    ]


@icon
def animal():  # a deer
    return [
        L(SOIL, Ln([(23, 6), (21, 2.5)], 1.7), Ln([(22, 4), (19, 3)], 1.5), Ln([(26, 6), (28, 2.5)], 1.7),
          Ln([(27, 4.2), (29.5, 4)], 1.5)),
        L("#B8763A", Ln([(9, 20), (8.5, 29.5)], 2.4), Ln([(13, 21), (13, 29.5)], 2.4), Ln([(18, 21), (18.5, 29.5)], 2.4),
          Ln([(22, 20), (23, 29.5)], 2.4), E(5, 12, 25, 23), Ln([(21, 16), (24, 9)], 4.6), E(21, 5, 29, 11),
          P((6, 14), (3, 12), (4, 16))),
        L("#E8C898", E(9, 18, 21, 22.5), shade="flat"),
        L(DARK, C(26, 7.6, 0.9), C(28.4, 9.2, 0.9), shade="flat"),
    ]


@icon
def whale():
    return [
        L(ICE, Ln([(11, 12), (11, 6.5)], 2), C(8, 4.5, 2.2), C(14, 4.5, 2.2)),
        L("#4F7FC0", E(2.5, 11, 25, 27), P((21, 19), (29.5, 11), (28.5, 17.5), (30, 23), (23, 22))),
        L("#BFD8F0", E(5, 20, 21, 26.5), shade="flat"),
        L(DARK, C(8, 17, 1.0), shade="flat"),
    ]


# === People ===============================================================================
@icon
def human():
    return [
        L("#B07ACF", RR(8.5, 14.5, 23.5, 30, 6), cut(R(0, 29.5, 32, 32))),
        L("#E8B48A", C(16, 9, 5.5)),
        L("#5A3A2A", E(10.5, 2.5, 21.5, 9), cut(R(10, 7, 22, 10)), E(10.5, 4, 12.5, 10)),
        L(DARK, C(14, 10, 0.8), C(18, 10, 0.8), shade="flat"),
    ]


@icon
def coal():
    return [
        L("#2E2A36", E(3.5, 14, 18, 28), E(12, 10, 28.5, 26), E(8, 19, 25, 29.5)),
        L("#5A5870", P((14, 12), (20, 11), (17, 15)), P((5.5, 18), (10, 16), (8, 20.5)), P((14, 21), (19, 21), (16, 24)),
          shade="flat"),
    ]


@icon
def diamond():
    return [
        L("#9FE4F4", P((4.5, 11), (10, 4.5), (22, 4.5), (27.5, 11), (16, 28.5))),
        L("#E4FAFF", P((10, 4.5), (16, 11), (4.5, 11)), P((16, 11), (22, 4.5), (27.5, 11)), shade="flat"),
        L("#5FB8D8", P((16, 11), (27.5, 11), (16, 28.5)), shade="flat"),
    ]


@icon
def tool():  # a hammer
    return [
        L(BARK, Ln([(7, 27.5), (19, 11)], 3.2)),
        L("#8C96A8", rot_rect(20.5, 9.5, 8.5, 3.6, 37)),
    ]


@icon
def wood():  # a log
    return [
        L(BROWN, RR(3, 10, 26, 24, 7)),
        L("#6A4224", Ln([(6, 14), (14, 14)], 1.3), Ln([(9, 20), (19, 20)], 1.3), shade="flat"),
        L("#D8B07A", E(20.5, 9.5, 29, 24.5)),
        L("#A8784A", Ln(arc(24.75, 17, 2.6, 0, 360, n=20, ry=4.4), 1.2), shade="flat"),
    ]


@icon
def campfire():
    return [
        L(SOIL, Ln([(4, 28), (28, 21.5)], 3.6), Ln([(4, 21.5), (28, 28)], 3.6)),
        *flame(16, 25.5, 0.78),
    ]


@icon
def pottery():  # an amphora
    return [
        L("#C56A3A", Ln([(11, 8), (7, 9.5), (8, 15)], 2), Ln([(21, 8), (25, 9.5), (24, 15)], 2)),
        L("#C56A3A", E(7.5, 10, 24.5, 29.5), R(12, 5, 20, 13), E(10, 3, 22, 7.5)),
        L(DARK, R(0, 16.5, 32, 19), shade="flat", clip=1),
        L("#E8A070", C(12, 17.7, 0.9), C(16, 17.7, 0.9), C(20, 17.7, 0.9), shade="flat"),
    ]


@icon
def wheel():
    return [
        L(BROWN, C(16, 16, 13.5), cut(C(16, 16, 9.8))),
        L(BARK, Ln([(16, 7), (16, 25)], 2.4), Ln([(7, 16), (25, 16)], 2.4), Ln([(9.7, 9.7), (22.3, 22.3)], 2.2),
          Ln([(22.3, 9.7), (9.7, 22.3)], 2.2)),
        L("#6A6A72", C(16, 16, 3)),
    ]


@icon
def house():
    walls, roof = house_ops(7, 16, 25, 29.5, 12)
    return [
        L(GREY, R(20.5, 5, 24, 13)),
        L("#E8D4A8", walls),
        L("#C84A3A", roof, cast=True),
        L(BROWN, R(13.5, 21, 18.5, 29.5), shade="flat"),
        L("#7FC0F0", R(20, 19.5, 23, 22.5), R(9, 19.5, 12, 22.5), shade="flat"),
    ]


@icon
def boat():
    return [
        L(BLUE, E(2, 24, 30, 30)),
        L("#5A3A2A", R(15, 3, 17, 21)),
        L("#F4F0E4", P((18, 4), (18, 18.5), (27.5, 18.5)), P((14, 7), (14, 18.5), (6.5, 18.5))),
        L(BROWN, P((3.5, 19.5), (28.5, 19.5), (24.5, 27), (7.5, 27))),
    ]


@icon
def farm():  # a barn
    return [
        L("#C8402E", P((4, 29.5), (4, 14), (9, 7.5), (23, 7.5), (28, 14), (28, 29.5))),
        L("#F4F0E4", R(10.5, 17.5, 21.5, 29.5), shade="flat"),
        L("#C8402E", Ln([(11.5, 18.5), (20.5, 28.5)], 1.6), Ln([(20.5, 18.5), (11.5, 28.5)], 1.6), shade="flat"),
        L("#F4F0E4", R(13.5, 10, 18.5, 14), shade="flat"),
        L("#8A2A20", Ln([(4, 14), (9, 7.5), (23, 7.5), (28, 14)], 1.6), shade="flat"),
    ]


@icon
def wheat():
    heads = []
    for (bx, by, tx, ty) in ((16, 29.5, 16, 4), (16, 29.5, 8, 8), (16, 29.5, 24, 8)):
        heads.append(leaf((bx + (tx - bx) * 0.55, by + (ty - by) * 0.55), (tx, ty), 3.2))
    return [
        L("#B88A30", Ln([(16, 29.5), (16, 6)], 1.8), Ln([(16, 29.5), (9, 10)], 1.8), Ln([(16, 29.5), (23, 10)], 1.8)),
        L("#E8C050", *heads),
        L("#B88A30", Ln([(16, 9), (16, 16)], 1.0), Ln([(10, 12), (12, 17)], 1.0), Ln([(22, 12), (20, 17)], 1.0),
          shade="flat"),
    ]


@icon
def bread():
    return [
        L("#B8742E", E(3, 8, 29, 28), RR(3, 17, 29, 27, 3)),
        L("#F4D898", Ln([(8, 16), (11.5, 11)], 2.2), Ln([(14, 16), (17.5, 11)], 2.2), Ln([(20, 16), (23.5, 11)], 2.2),
          shade="flat"),
    ]


@icon
def window():
    return [
        L(BROWN, RR(5, 3, 27, 27, 2), R(3, 25, 29, 29)),
        L("#9FD8F4", R(8, 6, 15, 14), R(17, 6, 24, 14), R(8, 16, 15, 24), R(17, 16, 24, 24)),
        L(WHITE, Ln([(10, 8.5), (12.5, 8.5)], 1.4), Ln([(18.5, 8.5), (20, 8.5)], 1.4), shade="flat"),
    ]


@icon
def village():
    w1, r1 = house_ops(4, 18, 14, 29.5, 8)
    w2, r2 = house_ops(17, 14, 28, 29.5, 9)
    return [
        L("#E8D4A8", w1, w2),
        L("#C84A3A", r1, cast=True),
        L("#4A6AB8", r2, cast=True),
        L(BROWN, R(7.5, 23, 10.5, 29.5), R(21, 22, 24, 29.5), shade="flat"),
    ]


@icon
def city():
    wins = [R(x, y, x + 2, y + 2) for x in (12.5, 16) for y in (8, 12, 16, 20, 24)]
    wins += [R(x, y, x + 1.6, y + 1.6) for x in (4.5, 7.5) for y in (15, 19, 23)]
    wins += [R(x, y, x + 1.6, y + 1.6) for x in (21, 24) for y in (12, 16, 20, 24)]
    return [
        L("#6A7A9A", R(3, 12, 11, 29.5), R(19.5, 9, 28, 29.5)),
        L("#8A9AB8", R(10.5, 4, 19.5, 29.5), cast=True),
        L(GOLD, *wins, shade="flat"),
    ]
