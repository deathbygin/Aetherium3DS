"""Phase 0 art exploration: renders the same 5 sample element icons in 4 candidate
pixel-art styles, plus mock 3DS screens, so the styles can be compared at real size.

Usage:  python tools/art_explore.py
Output: art/phase0/
"""
import colorsys
import math
import os

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "art", "phase0")
SS = 8  # supersampling factor for shape rasterisation


# ----------------------------------------------------------------------------
# Icon shapes, in a 32x32 coordinate space. Each icon is a list of layers
# (bottom to top); each layer has a base colour and drawing ops.
# ----------------------------------------------------------------------------
def leaf(base, tip, width, n=16):
    bx, by = base
    tx, ty = tip
    dx, dy = tx - bx, ty - by
    length = math.hypot(dx, dy)
    px, py = -dy / length, dx / length
    side_a, side_b = [], []
    for i in range(n + 1):
        t = i / n
        w = width * math.sin(math.pi * t) * (1 - 0.25 * t)
        cx, cy = bx + dx * t, by + dy * t
        side_a.append((cx + px * w, cy + py * w))
        side_b.append((cx - px * w, cy - py * w))
    return side_a + side_b[::-1]


def wave(x0, y0, y1, amp, phase=0.0, n=12):
    pts = []
    for i in range(n + 1):
        t = i / n
        pts.append((x0 + amp * math.sin(phase + t * 2 * math.pi), y0 + (y1 - y0) * t))
    return pts


ICONS = {
    "fire": [
        ("#e2452b", [("ellipse", (7, 13, 25, 29.5)),
                     ("poly", [(7.4, 21), (8.5, 10), (12.5, 14.5), (16, 1.8),
                               (19.8, 12), (23, 7), (24.6, 21)])]),
        ("#f6a524", [("ellipse", (10.5, 17.5, 21.5, 28)),
                     ("poly", [(10.8, 23), (12.5, 14.5), (15, 18), (17, 9.5),
                               (19.3, 17), (21.2, 23)])]),
        ("#ffe680", [("ellipse", (13.2, 21.5, 18.8, 27))]),
    ],
    "water": [
        ("#2f7fe0", [("ellipse", (7.5, 12, 24.5, 29.5)),
                     ("poly", [(8.1, 17.5), (16, 1.8), (23.9, 17.5)])]),
        ("#bfe6ff", [("ellipse", (10.5, 16, 13.5, 22))]),
    ],
    "steam": [
        ("#9fb3c8", [("ellipse", (2.5, 18, 13, 28.5)), ("ellipse", (8, 13.5, 19.5, 25)),
                     ("ellipse", (15, 14.5, 26.5, 26)), ("ellipse", (20, 19, 29.5, 28.5)),
                     ("ellipse", (4, 20, 28, 29.5))]),
        ("#d7e4f0", [("line", wave(9.5, 12, 3, 1.5), 2.2),
                     ("line", wave(16.5, 11, 1.5, 1.5, math.pi), 2.2),
                     ("line", wave(23, 12.5, 4, 1.5), 2.2)]),
    ],
    "mud": [
        ("#6e4a2b", [("ellipse", (2, 18, 30, 29.5)), ("ellipse", (5, 14.5, 17.5, 24)),
                     ("ellipse", (14, 13, 27, 23.5))]),
        ("#94653d", [("ellipse", (7.5, 21, 11, 23.5)), ("ellipse", (19.5, 23.5, 24, 26)),
                     ("ellipse", (14, 19, 16.5, 21))]),
        ("#b98d62", [("ellipse", (19, 3.5, 26, 10.5)), ("cut", ("ellipse", (20.6, 5.1, 24.4, 8.9))),
                     ("ellipse", (10, 7, 13.5, 10.5)), ("cut", ("ellipse", (11.1, 8.1, 12.4, 9.4)))]),
    ],
    "life": [
        ("#7b4a2a", [("ellipse", (6, 24.5, 26, 31))]),
        ("#3f9a3a", [("line", [(16, 27), (16, 21), (15.5, 15)], 2.6),
                     ("poly", leaf((16, 19.5), (4.5, 11.5), 4.2)),
                     ("poly", leaf((16, 15.5), (27.5, 4.5), 5.2))]),
        ("#8fd16a", [("line", [(16.5, 15), (24, 7.5)], 1.2)]),
    ],
}
ICON_ORDER = ["fire", "water", "steam", "mud", "life"]
ICON_NAMES = {"fire": "Fire", "water": "Water", "steam": "Steam", "mud": "Mud", "life": "Life"}


def rasterize(ops, size, scale):
    """Draw ops at SS-times resolution, box-downsample, threshold -> bool mask."""
    big = size * SS
    img = Image.new("L", (big, big), 0)
    d = ImageDraw.Draw(img)

    def tp(p):
        return (((p[0] - 16) * scale + size / 2) * SS, ((p[1] - 16) * scale + size / 2) * SS)

    def draw(op, fill):
        kind = op[0]
        if kind == "ellipse":
            x0, y0, x1, y1 = op[1]
            a, b = tp((x0, y0)), tp((x1, y1))
            d.ellipse([a[0], a[1], b[0], b[1]], fill=fill)
        elif kind == "poly":
            d.polygon([tp(p) for p in op[1]], fill=fill)
        elif kind == "line":
            pts = [tp(p) for p in op[1]]
            w = max(1, int(op[2] * scale * SS))
            d.line(pts, fill=fill, width=w, joint="curve")
            r = w / 2
            for x, y in (pts[0], pts[-1]):
                d.ellipse([x - r, y - r, x + r, y + r], fill=fill)
        elif kind == "cut":
            draw(op[1], 0)

    for op in ops:
        draw(op, 255)
    small = img.resize((size, size), Image.BOX)
    return np.array(small) >= 128


def layer_masks(icon, size=32, scale=1.0):
    return [(col, rasterize(ops, size, scale)) for col, ops in ICONS[icon]]


# ----------------------------------------------------------------------------
# Colour ramps (hue-shifted: shadows lean blue/purple, lights lean yellow)
# ----------------------------------------------------------------------------
def hex_rgb(h):
    h = h.lstrip("#")
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def shift_hue(h, target, amount):
    diff = ((target - h + 0.5) % 1.0) - 0.5
    step = math.copysign(min(abs(diff), amount), diff)
    return (h + step) % 1.0


def ramp(hexcol):
    r, g, b = [c / 255 for c in hex_rgb(hexcol)]
    h, s, v = colorsys.rgb_to_hsv(r, g, b)
    blue, yellow = 240 / 360, 55 / 360

    def mk(hh, ss, vv):
        rr, gg, bb = colorsys.hsv_to_rgb(hh % 1, min(max(ss, 0), 1), min(max(vv, 0), 1))
        return (int(rr * 255), int(gg * 255), int(bb * 255))

    return {
        -3: mk(shift_hue(h, blue, 0.09), min(s + 0.15, 0.85), v * 0.32),   # outline
        -2: mk(shift_hue(h, blue, 0.06), s + 0.12, v * 0.58),
        -1: mk(shift_hue(h, blue, 0.03), s + 0.06, v * 0.80),
        0: mk(h, s, v),
        1: mk(shift_hue(h, yellow, 0.03), s - 0.12, v * 1.12 + 0.05),
        2: mk(shift_hue(h, yellow, 0.05), s * 0.35, 1.0),
    }


# ----------------------------------------------------------------------------
# Shading helpers
# ----------------------------------------------------------------------------
LIGHT = np.array([-1.0, -1.0, 1.1])
LIGHT /= np.linalg.norm(LIGHT)


def lighting(mask, blur):
    """Per-pixel dot(normal, light) for a domed version of the mask."""
    img = Image.fromarray((mask * 255).astype(np.uint8))
    h = np.array(img.filter(ImageFilter.GaussianBlur(blur))).astype(float) / 255
    gy, gx = np.gradient(h)
    k = 0.18
    n = np.stack([-gx, -gy, np.full_like(h, k)], axis=-1)
    n /= np.linalg.norm(n, axis=-1, keepdims=True)
    return n @ LIGHT


def owners(masks):
    own = np.full(masks[0][1].shape, -1)
    for i, (_, m) in enumerate(masks):
        own[m] = i
    return own


def clean_isolated(tone, own):
    """Remove single pixels whose tone matches none of their same-layer neighbours."""
    hgt, wid = tone.shape
    out = tone.copy()
    for y in range(hgt):
        for x in range(wid):
            if own[y, x] < 0:
                continue
            neigh = []
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < wid and 0 <= ny < hgt and own[ny, nx] == own[y, x]:
                    neigh.append(tone[ny, nx])
            if neigh and tone[y, x] not in neigh:
                out[y, x] = max(set(neigh), key=neigh.count)
    return out


def outline_pixels(union, diagonal=False):
    pad = np.pad(union, 1)
    nb = pad[:-2, 1:-1] | pad[2:, 1:-1] | pad[1:-1, :-2] | pad[1:-1, 2:]
    if diagonal:
        nb |= pad[:-2, :-2] | pad[:-2, 2:] | pad[2:, :-2] | pad[2:, 2:]
    return nb & ~union


def nearest_owner(own, x, y):
    best, bd = 0, 1e9
    hgt, wid = own.shape
    for yy in range(max(0, y - 2), min(hgt, y + 3)):
        for xx in range(max(0, x - 2), min(wid, x + 3)):
            if own[yy, xx] >= 0:
                dd = (xx - x) ** 2 + (yy - y) ** 2
                if dd < bd:
                    best, bd = own[yy, xx], dd
    return best


def to_image(rgba):
    return Image.fromarray(rgba.astype(np.uint8), "RGBA")


# ----------------------------------------------------------------------------
# Style A: Crisp Outline -- flat colour, one shadow + one light tone, dark outline
# ----------------------------------------------------------------------------
def style_crisp(icon):
    masks = layer_masks(icon)
    own = owners(masks)
    union = own >= 0
    tone = np.zeros(own.shape, int)
    for i, (_, m) in enumerate(masks):
        d = lighting(m, 2.2)
        t = np.where(d > 0.62, 1, np.where(d < -0.10, -1, 0))
        tone[own == i] = t[own == i]
    tone = clean_isolated(tone, own)
    rgba = np.zeros((32, 32, 4))
    for y, x in zip(*np.nonzero(union)):
        rgba[y, x] = (*ramp(masks[own[y, x]][0])[tone[y, x]], 255)
    ol = outline_pixels(union)
    for y, x in zip(*np.nonzero(ol)):
        rgba[y, x] = (24, 18, 34, 255)
    return to_image(rgba)


# ----------------------------------------------------------------------------
# Style B: Soft Shaded -- 5-tone hue-shifted shading, coloured selective outline
# ----------------------------------------------------------------------------
def style_soft(icon):
    masks = layer_masks(icon)
    own = owners(masks)
    union = own >= 0
    tone = np.zeros(own.shape, int)
    for i, (_, m) in enumerate(masks):
        d = lighting(m, 3.0)
        t = np.select([d > 0.80, d > 0.42, d > -0.05, d > -0.45], [2, 1, 0, -1], -2)
        tone[own == i] = t[own == i]
    tone = clean_isolated(tone, own)
    rgba = np.zeros((32, 32, 4))
    for y, x in zip(*np.nonzero(union)):
        rgba[y, x] = (*ramp(masks[own[y, x]][0])[tone[y, x]], 255)
    ol = outline_pixels(union)
    for y, x in zip(*np.nonzero(ol)):
        o = nearest_owner(own, x, y)
        lit = (x + y) < 30  # upper-left side gets a lighter outline (selout)
        rgba[y, x] = (*ramp(masks[o][0])[-2 if lit else -3], 255)
    return to_image(rgba)


# ----------------------------------------------------------------------------
# Style C: Rune Badge -- emblem silhouette on a bevelled coloured badge
# ----------------------------------------------------------------------------
BADGE_COLOURS = {"fire": "#c8452f", "water": "#2f6fc8", "steam": "#6f8aa6",
                 "mud": "#8a5a32", "life": "#3c8f3c"}


def style_badge(icon):
    rp = ramp(BADGE_COLOURS[icon])
    # badge = rounded square
    big = Image.new("L", (32 * SS, 32 * SS), 0)
    ImageDraw.Draw(big).rounded_rectangle([1 * SS, 1 * SS, 31 * SS - 1, 31 * SS - 1],
                                          radius=7 * SS, fill=255)
    badge = np.array(big.resize((32, 32), Image.BOX)) >= 128
    rgba = np.zeros((32, 32, 4))
    yy, xx = np.mgrid[0:32, 0:32]
    edge = outline_pixels(~badge) & badge  # inner rim
    for y, x in zip(*np.nonzero(badge)):
        rgba[y, x] = (*(rp[0] if y < 15 else rp[-1]), 255)
    for y, x in zip(*np.nonzero(edge)):
        rgba[y, x] = (*(rp[1] if (x + y) < 31 else rp[-2]), 255)
    ol = outline_pixels(badge)
    for y, x in zip(*np.nonzero(ol)):
        rgba[y, x] = (*rp[-3], 255)
    # emblem
    masks = layer_masks(icon, 32, 0.64)
    own = owners(masks)
    emb = own >= 0
    cream = (255, 244, 214)
    shadow = np.zeros_like(emb)
    shadow[1:, 1:] = emb[:-1, :-1]
    for y, x in zip(*np.nonzero(shadow & ~emb)):
        rgba[y, x] = (*rp[-2], 255)
    # internal detail: pixels on a boundary between two layers
    for y, x in zip(*np.nonzero(emb)):
        o = own[y, x]
        boundary = any(0 <= y + dy < 32 and 0 <= x + dx < 32 and own[y + dy, x + dx] >= 0
                       and own[y + dy, x + dx] < o for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
        rgba[y, x] = (*(rp[1] if boundary else cream), 255)
    return to_image(rgba)


# ----------------------------------------------------------------------------
# Style D: Chunky Retro -- drawn at 16x16 with a shared 16-colour palette, 2x
# ----------------------------------------------------------------------------
RETRO_PALETTE = ["#140c1c", "#442434", "#30346d", "#4e4a4e", "#854c30", "#346524",
                 "#d04648", "#757161", "#597dce", "#d27d2c", "#8595a1", "#6daa2c",
                 "#d2aa99", "#6dc2ca", "#dad45e", "#deeed6"]
RETRO_RGB = [hex_rgb(c) for c in RETRO_PALETTE]


def quantize(c):
    return min(RETRO_RGB, key=lambda p: sum((a - b) ** 2 for a, b in zip(p, c)))


def style_retro(icon):
    masks = layer_masks(icon, 16, 0.5)
    own = owners(masks)
    union = own >= 0
    tone = np.zeros(own.shape, int)
    for i, (_, m) in enumerate(masks):
        d = lighting(m, 1.2)
        t = np.where(d > 0.55, 1, 0)
        tone[own == i] = t[own == i]
    rgba = np.zeros((16, 16, 4))
    for y, x in zip(*np.nonzero(union)):
        rgba[y, x] = (*quantize(ramp(masks[own[y, x]][0])[tone[y, x]]), 255)
    for y, x in zip(*np.nonzero(outline_pixels(union))):
        rgba[y, x] = (*RETRO_RGB[0], 255)
    return to_image(rgba).resize((32, 32), Image.NEAREST)


STYLES = [
    ("A", "Crisp Outline", "Flat colour, 1 shadow + 1 light tone, dark outline. Clean and readable.", style_crisp),
    ("B", "Soft Shaded", "5 hue-shifted tones, coloured selective outline. Richest look, most work per icon.", style_soft),
    ("C", "Rune Badge", "Cream emblem on a bevelled colour badge. Very uniform; icons read as a set.", style_badge),
    ("D", "Chunky Retro", "Drawn at 16x16, shown 2x, shared 16-colour palette. Fastest to draw, very retro.", style_retro),
]


# ----------------------------------------------------------------------------
# Mock 3DS screens
# ----------------------------------------------------------------------------
def font(size, bold=False):
    name = "segoeuib.ttf" if bold else "segoeui.ttf"
    return ImageFont.truetype(os.path.join(r"C:\Windows\Fonts", name), size)


def text(d, xy, s, f, fill, anchor="la"):
    d.fontmode = "1"
    d.text(xy, s, font=f, fill=fill, anchor=anchor)


def vgrad(w, h, top, bottom):
    a = np.linspace(0, 1, h)[:, None, None]
    arr = np.array(top)[None, None, :] * (1 - a) + np.array(bottom)[None, None, :] * a
    return Image.fromarray(np.repeat(arr, w, axis=1).astype(np.uint8), "RGB")


def mock_top(icons):
    img = vgrad(400, 240, (34, 30, 58), (16, 14, 30))
    d = ImageDraw.Draw(img)
    text(d, (10, 6), "AETHERIUM", font(14, True), (238, 214, 150))
    text(d, (390, 6), "5 / 100 discovered", font(12), (190, 190, 215), "ra")
    d.line([(10, 26), (390, 26)], fill=(70, 64, 110))
    # discovery panel
    d.rounded_rectangle([40, 48, 360, 196], radius=10, fill=(44, 40, 76), outline=(98, 88, 150))
    text(d, (200, 58), "NEW DISCOVERY", font(11, True), (238, 214, 150), "ma")
    big = icons["steam"].resize((64, 64), Image.NEAREST)
    img.paste(big, (68, 92), big)
    text(d, (152, 92), "Steam", font(22, True), (245, 245, 255))
    text(d, (152, 124), "Water + Fire", font(12), (170, 200, 230))
    text(d, (152, 146), "Water that got too hot", font(12), (200, 200, 220))
    text(d, (152, 162), "and floated away.", font(12), (200, 200, 220))
    text(d, (10, 222), "X: Encyclopedia    Y: Hint (2)", font(11), (140, 140, 170))
    return img


def mock_bottom(icons):
    img = Image.new("RGB", (320, 240), (28, 26, 46))
    d = ImageDraw.Draw(img)
    for y in range(8, 190, 12):
        for x in range(8, 320, 12):
            d.point((x, y), fill=(44, 42, 70))
    f = font(10)
    placed = [("fire", 40, 40), ("water", 120, 30), ("mud", 210, 60), ("life", 70, 120)]
    for name, x, y in placed:
        img.paste(icons[name], (x, y), icons[name])
        text(d, (x + 16, y + 34), ICON_NAMES[name], f, (210, 210, 230), "ma")
    # dragged item with shadow + highlight ring
    sx, sy = 180, 118
    d.ellipse([sx + 4, sy + 30, sx + 30, sy + 36], fill=(18, 16, 30))
    d.ellipse([sx - 6, sy - 6, sx + 38, sy + 38], outline=(238, 214, 150))
    img.paste(icons["steam"], (sx, sy), icons["steam"])
    # tray
    d.rectangle([0, 192, 320, 240], fill=(46, 42, 78))
    d.line([(0, 192), (320, 192)], fill=(98, 88, 150))
    text(d, (10, 207), "<", font(16, True), (200, 200, 230))
    text(d, (304, 207), ">", font(16, True), (200, 200, 230))
    for i, name in enumerate(ICON_ORDER):
        x = 40 + i * 50
        d.rounded_rectangle([x - 3, 197, x + 34, 235], radius=5, fill=(60, 56, 98))
        img.paste(icons[name], (x + 1, 200), icons[name])
    return img


def mock_device(icons, label):
    w, h = 440, 520
    img = Image.new("RGB", (w, h), (12, 12, 16))
    d = ImageDraw.Draw(img)
    text(d, (w // 2, 6), label, font(14, True), (235, 235, 245), "ma")
    img.paste(mock_top(icons), (20, 30))
    img.paste(mock_bottom(icons), (60, 275))
    return img


# ----------------------------------------------------------------------------
# Sheets
# ----------------------------------------------------------------------------
def icon_sheet(all_icons):
    row_h = 200
    w, h = 1320, 60 + row_h * len(STYLES)
    img = Image.new("RGB", (w, h), (20, 20, 26))
    d = ImageDraw.Draw(img)
    text(d, (20, 16), "Aetherium - Phase 0 icon styles  (left: actual 32x32 on dark/light,  right: 4x zoom)",
         font(16, True), (240, 240, 250))
    for r, (key, title, desc, _) in enumerate(STYLES):
        y0 = 60 + r * row_h
        icons = all_icons[key]
        text(d, (20, y0), f"{key}. {title}", font(16, True), (238, 214, 150))
        text(d, (20, y0 + 22), desc, font(12), (190, 190, 205))
        d.rectangle([20, y0 + 50, 230, y0 + 100], fill=(28, 26, 46))
        d.rectangle([20, y0 + 104, 230, y0 + 154], fill=(226, 222, 210))
        for i, n in enumerate(ICON_ORDER):
            img.paste(icons[n], (28 + i * 40, y0 + 59), icons[n])
            img.paste(icons[n], (28 + i * 40, y0 + 113), icons[n])
        for i, n in enumerate(ICON_ORDER):
            x = 260 + i * 210
            d.rectangle([x, y0 + 46, x + 135, y0 + 181], fill=(28, 26, 46))
            z = icons[n].resize((128, 128), Image.NEAREST)
            img.paste(z, (x + 4, y0 + 50), z)
            text(d, (x + 142, y0 + 105), ICON_NAMES[n], font(12), (200, 200, 215))
    return img


def main():
    os.makedirs(OUT, exist_ok=True)
    all_icons = {}
    for key, title, _, fn in STYLES:
        sub = os.path.join(OUT, f"style_{key}_{title.replace(' ', '_').lower()}")
        os.makedirs(sub, exist_ok=True)
        all_icons[key] = {}
        for n in ICON_ORDER:
            im = fn(n)
            all_icons[key][n] = im
            im.save(os.path.join(sub, f"{n}.png"))
    icon_sheet(all_icons).save(os.path.join(OUT, "icons_comparison.png"))
    devices = [mock_device(all_icons[k], f"{k}. {t}") for k, t, _, _ in STYLES]
    grid = Image.new("RGB", (880, 1040), (12, 12, 16))
    for i, dv in enumerate(devices):
        grid.paste(dv, ((i % 2) * 440, (i // 2) * 520))
    grid.save(os.path.join(OUT, "screens_comparison.png"))
    for (k, t, _, _), dv in zip(STYLES, devices):
        dv.resize((dv.width * 2, dv.height * 2), Image.NEAREST).save(
            os.path.join(OUT, f"screens_{k}_2x.png"))
    print("written to", OUT)


if __name__ == "__main__":
    main()
