"""Draws the "Aetherium" title logo in an original hand-drawn script.

The letters are not a font: each one is a hand-placed pen path (Catmull-Rom splines
through the points below), drawn with a choice of pen. The paths are the same for
every style; the styles change the pen, the colours, the extras and the shadow.

  gfx/logo/logo.png           the chosen style (CHOSEN below), RGBA with its drop shadow
  gfx/logo.t3s                tex3ds script for it
  art/logo_preview.png        every style on the desk at 2x, for comparison

The game uses "ink" (option C: broad nib, cream with an oxblood edge). The other styles
are kept so the choice can be revisited; art/logo_options.png shows all four in game.

Usage: python tools/gen_logo.py        (Windows python: needs Pillow)
"""
import math
import os

from PIL import Image, ImageChops, ImageDraw, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "gfx", "logo")
SS = 4          # supersampling
UNIT = 2.85     # final px per path unit (x-height = 10 units)
PAD = 6         # px of room round the letters for outline, glow and shadow

# --- The letters --------------------------------------------------------------------------
# Units: baseline y = 0, x-height y = -10, ascenders reach about -20 (screen y points down).
# Each list is one pen stroke; strokes meet at the sharp turns (cusps).
WORD = [
    # A: entry swash and left leg up to the apex
    [(-5, 1.5), (-3, 2.2), (-0.5, 1), (2.5, -5), (5.5, -13), (8, -19), (9.3, -20.6)],
    # A right leg, flowing into e and the upstroke of t
    [(9.3, -20.6), (10, -18), (10.8, -11), (11.6, -4), (12.6, -0.6), (14.2, 0), (16, -1.6),
     (18.5, -4.5), (20.6, -7.6), (20.3, -9.8), (18.8, -10.1), (17.6, -8.2), (17.4, -4.6),
     (18.4, -1), (20.4, 0.1), (22.6, -1.6), (24.4, -5.5), (25.6, -11), (26.2, -16.5)],
    # t down, into the loop of h
    [(26.2, -16.5), (25.8, -11), (25.4, -5), (25.8, -1.2), (27.2, 0.1), (29.2, -1.6), (31.2, -6),
     (33, -12.5), (33.8, -18), (33.2, -20.2), (31.9, -19.6), (31.3, -15), (31.2, -8), (31.2, -2),
     (31.2, 0)],
    # h shoulder, e, up to r
    [(31.2, 0), (31.5, -4.5), (32.8, -8.4), (34.8, -10.1), (36.4, -9.2), (36.8, -6.2), (36.7, -2.4),
     (37.6, -0.1), (39.6, -0.6), (41.6, -3.6), (43.6, -7.4), (43.4, -9.8), (41.9, -10.1),
     (40.7, -8.2), (40.4, -4.6), (41.3, -1), (43.3, 0.1), (45.4, -1.6), (46.8, -5.5), (47.6, -9.6)],
    # r: flag, down, up to i
    [(47.6, -9.6), (49, -9.2), (50.5, -9.8), (50.3, -8), (49.9, -4.5), (50.2, -1), (51.6, 0.1),
     (53.6, -1.6), (55, -5.6), (55.9, -9.8)],
    # i, up to u
    [(55.9, -9.8), (55.4, -6), (55.2, -2), (56.2, 0), (58.2, -0.8), (60.2, -4.5), (61.3, -9.8)],
    # u
    [(61.3, -9.8), (60.8, -6), (60.6, -2), (61.8, -0.1), (63.8, -0.5), (65.8, -3.8), (67.2, -9.8)],
    [(67.2, -9.8), (66.8, -6), (66.6, -2), (67.8, -0.1), (69.8, -0.9), (71.4, -4.5), (72.4, -9.4)],
    # m
    [(72.4, -9.4), (72.3, -5), (72.2, 0)],
    [(72.2, 0), (72.6, -5), (74, -8.8), (75.8, -10), (77.3, -8.9), (77.6, -5), (77.6, 0)],
    [(77.6, 0), (78, -5), (79.4, -8.8), (81.2, -10), (82.7, -8.9), (83, -5), (83, -1.6), (84.2, 0),
     (86.5, -0.6), (89, -3), (91, -6.5)],
]
A_BAR = [(2.8, -7), (6, -9), (10.5, -9.6), (15, -8.6)]
T_BAR = [(23.4, -10.6), (26, -11.2), (29.5, -11.6)]
I_DOT = (57.4, -14.6)
# Extra flourishes (style "flourish")
UNDERLINE = [(-6, 1.8), (-2, 5.2), (14, 5.4), (40, 4.4), (66, 4.6), (84, 3.4), (92, 0.5), (94, -2.6),
             (92.8, -4.4), (91.2, -3.2)]
T_BAR_LONG = [(23, -10.4), (27, -11.4), (34, -12.4), (40, -12.2)]


def catmull(points, steps=24):
    """Points along a Catmull-Rom spline through `points` (ends repeated)."""
    if len(points) < 2:
        return list(points)
    p = [points[0]] + list(points) + [points[-1]]
    out = []
    for i in range(1, len(p) - 2):
        p0, p1, p2, p3 = p[i - 1], p[i], p[i + 1], p[i + 2]
        n = max(4, int(steps * math.dist(p1, p2) / 3) + 4)
        for s in range(n):
            t = s / n
            t2, t3 = t * t, t * t * t
            out.append(tuple(0.5 * ((2 * p1[k]) + (-p0[k] + p2[k]) * t + (2 * p0[k] - 5 * p1[k] + 4 * p2[k] - p3[k]) * t2
                                    + (-p0[k] + 3 * p1[k] - 3 * p2[k] + p3[k]) * t3) for k in range(2)))
    out.append(points[-1])
    return out


# --- Pens ---------------------------------------------------------------------------------
# A pen returns the stroke radius (units) at each sample, from the direction of travel.
def pointed_pen(wmin, wmax):
    """Flexible pointed nib: thin hairlines up, swelling shades on the downstrokes."""
    def radius(d, along):
        down = max(0.0, d[1])
        return 0.5 * (wmin + (wmax - wmin) * down ** 1.4)
    return radius


def mono_pen(w, taper=0.12):
    """Even line with tapered ends, like a fine brush or a silver-point."""
    def radius(d, along):
        t = min(along / taper, (1 - along) / taper, 1.0)
        t = t * t * (3 - 2 * t)
        return 0.5 * w * (0.35 + 0.65 * t)
    return radius


class Canvas:
    def __init__(self, x0, y0, w, h):
        self.x0, self.y0 = x0, y0
        self.img = Image.new("L", (w * SS, h * SS), 0)
        self.draw = ImageDraw.Draw(self.img)

    def px(self, p):
        return ((p[0] * UNIT - self.x0) * SS, (p[1] * UNIT - self.y0) * SS)

    def stroke(self, points, pen):
        pts = catmull(points)
        total = sum(math.dist(pts[i], pts[i + 1]) for i in range(len(pts) - 1)) or 1
        run = 0
        for i, p in enumerate(pts):
            q = pts[min(i + 1, len(pts) - 1)] if i < len(pts) - 1 else p
            o = pts[i - 1] if i > 0 else p
            dx, dy = q[0] - o[0], q[1] - o[1]
            l = math.hypot(dx, dy) or 1
            if i > 0:
                run += math.dist(pts[i - 1], p)
            r = pen((dx / l, dy / l), run / total) * UNIT * SS
            x, y = self.px(p)
            self.draw.ellipse((x - r, y - r, x + r, y + r), fill=255)

    def broad(self, points, width, angle_deg, hair):
        """Broad-edged nib held at a fixed angle: the stroke is the nib swept along the path."""
        pts = catmull(points)
        a = math.radians(angle_deg)
        nx, ny = math.cos(a) * width / 2 * UNIT * SS, -math.sin(a) * width / 2 * UNIT * SS
        hr = hair / 2 * UNIT * SS
        for i in range(len(pts) - 1):
            x0, y0 = self.px(pts[i])
            x1, y1 = self.px(pts[i + 1])
            self.draw.polygon([(x0 - nx, y0 - ny), (x0 + nx, y0 + ny), (x1 + nx, y1 + ny), (x1 - nx, y1 - ny)], fill=255)
            self.draw.ellipse((x0 - hr, y0 - hr, x0 + hr, y0 + hr), fill=255)

    def dot(self, c, r):
        x, y = self.px(c)
        r *= UNIT * SS
        self.draw.ellipse((x - r, y - r, x + r, y + r), fill=255)

    def star(self, c, r, thin=0.22):
        """Four-pointed sparkle."""
        x, y = self.px(c)
        r *= UNIT * SS
        w = r * thin
        self.draw.polygon([(x, y - r), (x + w, y - w), (x + r, y), (x + w, y + w), (x, y + r), (x - w, y + w),
                           (x - r, y), (x - w, y - w)], fill=255)

    def diamond(self, c, r):
        x, y = self.px(c)
        r *= UNIT * SS
        self.draw.polygon([(x, y - r), (x + r * 0.7, y), (x, y + r), (x - r * 0.7, y)], fill=255)

    def final(self, w, h):
        return self.img.resize((w, h), Image.LANCZOS)


def bounds(extra):
    xs, ys = [], []
    for s in WORD + extra:
        for x, y in s:
            xs.append(x)
            ys.append(y)
    return min(xs), min(ys), max(xs), max(ys)


def vgradient(w, h, top, bottom, y0=0, y1=None):
    y1 = h if y1 is None else y1
    g = Image.new("RGBA", (w, h))
    px = g.load()
    for y in range(h):
        t = min(max((y - y0) / max(1, y1 - y0), 0), 1)
        c = tuple(int(top[i] + (bottom[i] - top[i]) * t) for i in range(3)) + (255,)
        for x in range(w):
            px[x, y] = c
    return g


def solid(w, h, c):
    return Image.new("RGBA", (w, h), tuple(c) + (255,))


def layer(color_img, mask):
    out = color_img.copy()
    out.putalpha(ImageChops.multiply(mask, color_img.getchannel("A")))
    return out


def grow(mask, px):
    for _ in range(px):
        mask = mask.filter(ImageFilter.MaxFilter(3))
    return mask


def shadow(mask, dx, dy, blur, alpha):
    m = ImageChops.offset(mask, dx, dy).filter(ImageFilter.GaussianBlur(blur))
    m = m.point(lambda v: int(v * alpha))
    s = Image.new("RGBA", mask.size, (12, 6, 2, 255))
    s.putalpha(m)
    return s


# --- Styles -------------------------------------------------------------------------------
def build(style):
    extra = []
    if style == "flourish":
        extra = [UNDERLINE, T_BAR_LONG]
    bx0, by0, bx1, by1 = bounds(extra + [[I_DOT], [(I_DOT[0], I_DOT[1] - 3)]])
    x0 = int(math.floor(bx0 * UNIT)) - PAD
    y0 = int(math.floor(by0 * UNIT)) - PAD
    w = int(math.ceil(bx1 * UNIT)) + PAD - x0
    h = int(math.ceil(by1 * UNIT)) + PAD - y0
    cv = Canvas(x0, y0, w, h)
    deco = Canvas(x0, y0, w, h)  # sparkles drawn in a second colour

    if style == "gilded":
        pen = pointed_pen(0.3, 1.7)
        for s in WORD:
            cv.stroke(s, pen)
        cv.stroke(A_BAR, mono_pen(0.5))
        cv.stroke(T_BAR, mono_pen(0.55))
        cv.dot(I_DOT, 0.75)
        m = cv.final(w, h)
        fill = vgradient(w, h, (255, 236, 170), (196, 140, 52), y0=int(-19 * UNIT - y0), y1=int(1 * UNIT - y0))
        rim = grow(m, 1)
        img = Image.new("RGBA", (w, h))
        img.alpha_composite(shadow(rim, 2, 2, 1.1, 0.75))
        img.alpha_composite(layer(solid(w, h, (58, 30, 12)), rim))
        img.alpha_composite(layer(fill, m))
        return img

    if style == "moonlit":
        pen = mono_pen(0.62, 0.1)
        for s in WORD:
            cv.stroke(s, pen)
        cv.stroke(A_BAR, mono_pen(0.45))
        cv.stroke(T_BAR, mono_pen(0.5))
        deco.star(I_DOT, 1.9)
        deco.star((-2.2, -12.5), 1.3)
        deco.star((88.5, -14), 1.6)
        deco.star((84.6, -17.6), 0.9)
        deco.star((15.5, -19), 1.0)
        m = cv.final(w, h)
        d = deco.final(w, h)
        both = ImageChops.lighter(m, d)
        img = Image.new("RGBA", (w, h))
        img.alpha_composite(shadow(both, 1, 2, 1.0, 0.7))
        glow = both.filter(ImageFilter.GaussianBlur(2.6)).point(lambda v: min(255, int(v * 1.6)))
        img.alpha_composite(layer(solid(w, h, (150, 170, 255)), glow.point(lambda v: int(v * 0.55))))
        img.alpha_composite(layer(solid(w, h, (40, 34, 70)), grow(m, 1).point(lambda v: int(v * 0.6))))
        img.alpha_composite(layer(vgradient(w, h, (255, 255, 255), (214, 220, 255)), m))
        img.alpha_composite(layer(solid(w, h, (255, 250, 225)), d))
        return img

    if style == "ink":
        for s in WORD:
            cv.broad(s, 1.55, 38, 0.3)
        cv.broad(A_BAR, 1.1, 38, 0.25)
        cv.broad(T_BAR, 1.1, 38, 0.25)
        cv.diamond(I_DOT, 1.05)
        m = cv.final(w, h)
        rim = grow(m, 1)
        img = Image.new("RGBA", (w, h))
        img.alpha_composite(shadow(rim, 2, 2, 1.0, 0.8))
        img.alpha_composite(layer(solid(w, h, (110, 29, 23)), rim))
        img.alpha_composite(layer(vgradient(w, h, (250, 238, 210), (226, 204, 160)), m))
        return img

    if style == "flourish":
        pen = pointed_pen(0.28, 1.6)
        for s in WORD:
            cv.stroke(s, pen)
        cv.stroke(A_BAR, mono_pen(0.45))
        cv.stroke(T_BAR_LONG, mono_pen(0.55, 0.2))
        cv.stroke(UNDERLINE, mono_pen(0.6, 0.18))
        deco.star(I_DOT, 1.8)
        deco.star((93.6, -7.4), 1.5)
        deco.star((-7.2, -3.0), 1.1)
        deco.star((41.6, -15.2), 1.0)
        for c, r in (((-4.5, -9), 0.3), ((96.0, -11.5), 0.3), ((38.6, -17.6), 0.25), ((12.5, -23), 0.3)):
            deco.dot(c, r)
        m = cv.final(w, h)
        d = deco.final(w, h)
        both = ImageChops.lighter(m, d)
        rim = grow(both, 1)
        img = Image.new("RGBA", (w, h))
        img.alpha_composite(shadow(rim, 2, 2, 1.1, 0.75))
        glow = both.filter(ImageFilter.GaussianBlur(2.2))
        img.alpha_composite(layer(solid(w, h, (255, 200, 110)), glow.point(lambda v: int(v * 0.35))))
        img.alpha_composite(layer(solid(w, h, (58, 30, 12)), rim))
        img.alpha_composite(layer(vgradient(w, h, (255, 240, 184), (205, 150, 60), y0=int(-19 * UNIT - y0),
                                            y1=int(5 * UNIT - y0)), both))
        return img
    raise ValueError(style)


STYLES = ["gilded", "moonlit", "ink", "flourish"]
CHOSEN = "ink"
NAMES = {"gilded": "A  Gilded copperplate", "moonlit": "B  Moonlit silver-point",
         "ink": "C  Alchemist's broad nib", "flourish": "D  Gilded flourish & stars"}


def main():
    os.makedirs(OUT, exist_ok=True)
    imgs = {}
    for s in STYLES:
        imgs[s] = build(s)
    imgs[CHOSEN].save(os.path.join(OUT, "logo.png"))
    print(CHOSEN, imgs[CHOSEN].size)
    with open(os.path.join(ROOT, "gfx", "logo.t3s"), "w", newline="\n") as f:
        f.write("--atlas -f rgba8 -z auto\nlogo/logo.png\n")

    # Preview: each style on the desk at 1x, then 2x.
    wood = Image.open(os.path.join(ROOT, "gfx", "ui", "wood.png")).convert("RGBA").crop((0, 0, 400, 100))
    sheet = Image.new("RGBA", (800 + 20, len(STYLES) * 210), (30, 20, 12, 255))
    for i, s in enumerate(STYLES):
        tile = wood.copy()
        im = imgs[s]
        tile.alpha_composite(im, ((400 - im.width) // 2, (100 - im.height) // 2))
        sheet.alpha_composite(tile.resize((800, 200), Image.NEAREST), (10, i * 210))
    sheet.save(os.path.join(ROOT, "art", "logo_preview.png"))


if __name__ == "__main__":
    main()
