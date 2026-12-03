"""Renders UI style-direction mock-ups at the 3DS's native resolution.

Each direction is a Theme: tokens (colours, radii, depths) plus component painters
(panel, button, slot, toolbar...). The screen layouts below are shared and only call
theme components, which is the same split proposed for the C code (theme.h + ui.c).

Uses the game's real icons and pixel font. The 3DS system font (large text) is
approximated with Segoe UI, so large titles are close but not exact.

Writes art/ui_directions/<n>_<name>.png (1x: one image pixel = one screen pixel)
and art/ui_directions/compare_main_2x.png.

Usage: python tools/ui_mockups.py        (Windows python: needs Pillow)
"""
import csv
import math
import os
import random
import sys

from PIL import Image, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import gen_pixel_font as pf  # noqa: E402

OUT = os.path.join(ROOT, "art", "ui_directions")
TOP = (400, 240)
BOT = (320, 240)


# ---------------------------------------------------------------- data ------
def read(name):
    with open(os.path.join(ROOT, "data", name), newline="", encoding="utf-8") as f:
        return [{k: v.strip() for k, v in r.items()} for r in csv.DictReader(f)]


ELEMS = read("elements.csv")
NAMES = {e["id"]: e["name"] for e in ELEMS}
CATS = {c["id"]: c for c in read("categories.csv")}
ECAT = {e["id"]: e["category"] for e in ELEMS}
DESC = {e["id"]: e["description"] for e in ELEMS}
ORDER = [e["id"] for e in ELEMS]


def icon(eid):
    for folder in ("icons", "icons_gen"):
        p = os.path.join(ROOT, "gfx", folder, eid + ".png")
        if os.path.exists(p):
            return Image.open(p).convert("RGBA")
    raise SystemExit(eid)


def hx(h, a=255):
    h = h.lstrip("#")
    return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16), a)


def mix(c1, c2, t):
    return tuple(int(c1[i] + (c2[i] - c1[i]) * t) for i in range(3)) + (255,)


def with_a(c, a):
    return c[:3] + (a,)


# ---------------------------------------------------------------- text ------
_GLY = {}


def glyph(ch):
    if ch not in _GLY:
        c = ch if ch in pf.G else "?"
        w, bits = pf.bitmap(c)
        m = Image.new("L", (w, pf.GLYPH_H), 0)
        for y, row in enumerate(bits):
            for x, on in enumerate(row):
                if on:
                    m.putpixel((x, y), 255)
        _GLY[ch] = (w, m)
    return _GLY[ch]


def pw(s, scale=1, sp=1):
    if not s:
        return 0
    return (sum(glyph(c)[0] + sp for c in s) - sp) * scale


def ptext(img, x, y, s, color, align="l", scale=1, sp=1, shadow=None):
    """Pixel-font text; y is the top of the capitals."""
    w = pw(s, scale, sp)
    if align == "c":
        x = x - w // 2
    elif align == "r":
        x = x - w
    d = ImageDraw.Draw(img, "RGBA")
    for pass_ in ([(shadow, scale)] if shadow else []) + [(color, 0)]:
        col, off = pass_
        cx = x + off
        for ch in s:
            gw, m = glyph(ch)
            if scale != 1:
                m = m.resize((gw * scale, pf.GLYPH_H * scale), Image.NEAREST)
            d.bitmap((cx, y + off), m, fill=col)
            cx += (gw + sp) * scale
    return w


def pwrap(s, width, scale=1):
    lines, cur = [], ""
    for word in s.split():
        t = (cur + " " + word).strip()
        if pw(t, scale) > width and cur:
            lines.append(cur)
            cur = word
        else:
            cur = t
    if cur:
        lines.append(cur)
    return lines


def sysfont(size, bold=True):
    for name in (("seguisb.ttf", "segoeuib.ttf") if bold else ("segoeui.ttf",)):
        try:
            return ImageFont.truetype(os.path.join(r"C:\Windows\Fonts", name), size)
        except OSError:
            pass
    return ImageFont.load_default()


def stext(img, x, y, s, size, color, align="l", spacing=0, shadow=None, bold=True):
    """System-font stand-in for large text; y is the top of the line box."""
    f = sysfont(size, bold)
    d = ImageDraw.Draw(img, "RGBA")
    widths = [d.textlength(c, font=f) for c in s]
    total = sum(widths) + spacing * (len(s) - 1)
    if align == "c":
        x -= total / 2
    elif align == "r":
        x -= total
    for col, off in ([(shadow, 1)] if shadow else []) + [(color, 0)]:
        cx = x
        for c, w in zip(s, widths):
            d.text((cx + off, y + off), c, font=f, fill=col)
            cx += w + spacing
    return total


# --------------------------------------------------------------- shapes -----
def D(img):
    return ImageDraw.Draw(img, "RGBA")


def chamfer_pts(x0, y0, x1, y1, c):
    return [(x0 + c, y0), (x1 - c, y0), (x1, y0 + c), (x1, y1 - c), (x1 - c, y1), (x0 + c, y1), (x0, y1 - c),
            (x0, y0 + c)]


def vgrad(img, box, c0, c1):
    x0, y0, x1, y1 = box
    d = D(img)
    for y in range(y0, y1 + 1):
        t = (y - y0) / max(1, y1 - y0)
        d.line([(x0, y), (x1, y)], fill=mix(c0, c1, t))


def paste_icon(img, eid, cx, cy, scale=1):
    im = icon(eid)
    if scale != 1:
        im = im.resize((32 * scale, 32 * scale), Image.NEAREST)
    img.paste(im, (int(cx - im.width / 2), int(cy - im.height / 2)), im)


# ================================================================ themes =====
class Theme:
    slug = ""
    title = ""
    # tokens every theme sets (documented in UI_DIRECTIONS.md)
    ink = ink_dim = ink_on_panel = ink_on_panel_dim = accent = danger = None

    def item_label(self, img, x, y, s):
        ptext(img, x, y, s, self.ink_dim, "c", shadow=(0, 0, 0, 160))

    def scrim(self, img):
        D(img).rectangle([0, 0, img.width, img.height], fill=self.scrim_color)


# ---------------------------------------------------------------------------
class Workbench(Theme):
    """Warm illustrated: walnut desk, parchment sheets, brass and leather controls."""
    slug, title = "workbench", "1  Alchemist's Workbench  (warm, illustrated)"
    wood, wood2, wood_dk, wood_lt = hx("3A2417"), hx("40291A"), hx("231509"), hx("5A3A22")
    felt, felt_dot = hx("22362D"), hx("2A4236")
    parch, parch_edge, parch_rim = hx("E8D6AE"), hx("CDB386"), hx("8C6A3E")
    brass, brass_lt, brass_dk = hx("D4A545"), hx("F3D788"), hx("8A6424")
    leather, leather_dk = hx("5A3A24"), hx("442A19")
    ink, ink_dim = hx("F1E3C2"), hx("CDBB98")
    ink_on_panel, ink_on_panel_dim = hx("3A2A1C"), hx("7A634A")
    accent, danger = hx("8E2F22"), hx("B4493A")
    scrim_color = (24, 12, 4, 165)

    def bg_top(self, img):
        d = D(img)
        rnd = random.Random(3)
        for i, y in enumerate(range(0, img.height, 30)):
            d.rectangle([0, y, img.width, y + 29], fill=self.wood if i % 2 == 0 else self.wood2)
            d.line([(0, y), (img.width, y)], fill=self.wood_dk)
            for _ in range(10):
                gx, gy = rnd.randrange(img.width), y + rnd.randrange(4, 26)
                d.line([(gx, gy), (gx + rnd.randrange(12, 40), gy)], fill=with_a(hx("5A3B25"), 110))
        for i in range(8):  # candle-light vignette
            d.rectangle([i, i, img.width - 1 - i, img.height - 1 - i], outline=(10, 5, 2, 70 - i * 8))
        rnd = random.Random(9)
        for _ in range(14):  # dust motes
            x, y = rnd.randrange(img.width), rnd.randrange(img.height)
            d.point((x, y), fill=(255, 230, 170, rnd.randrange(60, 140)))

    def bg_bottom(self, img, workspace=True):
        d = D(img)
        d.rectangle([0, 0, img.width, img.height], fill=self.felt)
        rnd = random.Random(5)
        for _ in range(260):
            d.point((rnd.randrange(img.width), rnd.randrange(img.height)), fill=self.felt_dot)
        for x in range(4, img.width - 4, 6):  # stitching
            d.line([(x, 3), (x + 3, 3)], fill=with_a(self.brass, 90))
        for y in range(4, 186, 6):
            d.line([(3, y), (3, y + 3)], fill=with_a(self.brass, 90))
            d.line([(img.width - 4, y), (img.width - 4, y + 3)], fill=with_a(self.brass, 90))

    def ribbon(self, img, x0, y0, x1, y1, title, right):
        d = D(img)
        n = 6
        pts = [(x0, y0), (x1, y0), (x1 - n, (y0 + y1) // 2), (x1, y1), (x0, y1), (x0 + n, (y0 + y1) // 2)]
        d.polygon([(px + 1, py + 2) for px, py in pts], fill=(0, 0, 0, 90))
        d.polygon(pts, fill=self.parch, outline=self.parch_rim)
        d.line([(x0 + 8, y1 - 1), (x1 - 8, y1 - 1)], fill=self.parch_edge)
        ptext(img, x0 + 14, y0 + 5, title, self.accent, scale=1, sp=2)
        ptext(img, x1 - 14, y0 + 5, right, self.ink_on_panel_dim, "r")

    def progress(self, img, x0, y, x1, t):
        d = D(img)
        d.rounded_rectangle([x0, y, x1, y + 4], 2, fill=self.wood_dk, outline=self.brass_dk)
        fx = x0 + int((x1 - x0) * t)
        d.rounded_rectangle([x0 + 1, y + 1, fx, y + 3], 1, fill=self.brass)
        d.line([(x0 + 2, y + 1), (fx - 1, y + 1)], fill=self.brass_lt)

    def header(self, img, title, right, progress):
        self.ribbon(img, 8, 4, 392, 21, title, right)
        self.progress(img, 24, 25, 376, progress)

    def card(self, img, box, label=None, label_color=None):
        x0, y0, x1, y1 = box
        d = D(img)
        d.rounded_rectangle([x0 + 1, y0 + 3, x1 + 1, y1 + 3], 5, fill=(0, 0, 0, 100))
        d.rounded_rectangle(box, 5, fill=self.parch, outline=self.parch_rim)
        d.rounded_rectangle([x0 + 3, y0 + 3, x1 - 3, y1 - 3], 3, outline=self.parch_edge)
        f = 10  # dog-ear
        d.polygon([(x1 - f, y1), (x1, y1 - f), (x1, y1)], fill=self.wood)
        d.polygon([(x1 - f, y1), (x1, y1 - f), (x1 - f, y1 - f)], fill=self.parch_edge, outline=self.parch_rim)
        for rx in (x0 + 8, x1 - 8):  # brass pins
            d.ellipse([rx - 3, y0 - 2, rx + 3, y0 + 4], fill=self.brass, outline=self.brass_dk)
            d.point((rx - 1, y0), fill=self.brass_lt)
        if label:
            ptext(img, (x0 + x1) // 2, y0 + 9, label, label_color or self.ink_on_panel_dim, "c", sp=2)
        return (x0 + 8, y0 + 8, x1 - 8, y1 - 8)

    def icon_frame(self, img, cx, cy, eid):
        d = D(img)
        d.ellipse([cx - 38, cy - 38, cx + 38, cy + 38], fill=self.parch_edge)
        d.ellipse([cx - 38, cy - 38, cx + 38, cy + 38], outline=self.parch_rim)
        d.ellipse([cx - 33, cy - 33, cx + 33, cy + 33], outline=with_a(self.parch_rim, 120))
        paste_icon(img, eid, cx, cy, 2)

    def name(self, img, x, y, s):
        stext(img, x, y, s, 20, self.ink_on_panel)

    def chip(self, img, x, y, cat):
        col = hx(CATS[cat]["color"])
        w = pw(CATS[cat]["name"]) + 14
        d = D(img)
        d.rounded_rectangle([x, y, x + w, y + 12], 6, fill=mix(col, (40, 20, 10), 0.25), outline=mix(col, (0, 0, 0), .5))
        ptext(img, x + 7, y + 3, CATS[cat]["name"], hx("FFF4DE"))
        return w

    def button(self, img, box, label, state="normal", kind="normal", size=1):
        x0, y0, x1, y1 = box
        if state == "pressed":
            y0, y1 = y0 + 1, y1 + 1
        d = D(img)
        r = (y1 - y0) // 2
        rim = {"selected": self.brass_lt, "disabled": hx("6B5236"), "pressed": self.brass_dk}.get(state, self.brass)
        if kind == "danger" and state != "disabled":
            rim = hx("C2473A")
        if state != "pressed":
            d.rounded_rectangle([x0, y0 + 2, x1, y1 + 2], r, fill=(0, 0, 0, 110))
        fill = {"pressed": self.leather_dk, "disabled": hx("3E2C20")}.get(state, self.leather)
        d.rounded_rectangle([x0, y0, x1, y1], r, fill=fill, outline=rim, width=2 if state == "selected" else 1)
        if state not in ("pressed", "disabled"):
            d.line([(x0 + r, y0 + 2), (x1 - r, y0 + 2)], fill=with_a(self.brass_lt, 70))
        else:
            d.line([(x0 + r, y0 + 2), (x1 - r, y0 + 2)], fill=(0, 0, 0, 90))
        if state == "selected":  # glint
            gx = x0 + (x1 - x0) * 2 // 3
            d.line([(gx, y0 + 2), (gx + 4, y0 + 2)], fill=(255, 250, 220, 220))
        tc = {"disabled": hx("8C7A63")}.get(state, hx("F6E7C6"))
        if kind == "danger" and state != "disabled":
            tc = hx("F4C9B4")
        ptext(img, (x0 + x1) // 2, (y0 + y1) // 2 - 3, label, tc, "c", scale=size)

    def text_field(self, img, box, text, placeholder=True):
        x0, y0, x1, y1 = box
        d = D(img)
        d.rounded_rectangle(box, (y1 - y0) // 2, fill=self.parch, outline=self.parch_rim)
        d.line([(x0 + 6, y0 + 1), (x1 - 6, y0 + 1)], fill=self.parch_edge)
        ptext(img, x0 + 9, y0 + 7, text, self.ink_on_panel_dim if placeholder else self.ink_on_panel)

    def slot(self, img, box, eid=None, state="normal", marker=False):
        x0, y0, x1, y1 = box
        d = D(img)
        d.rounded_rectangle(box, 8, fill=hx("1E140D"), outline=self.brass_dk)
        d.line([(x0 + 6, y0 + 1), (x1 - 6, y0 + 1)], fill=hx("120B06"))
        d.line([(x0 + 6, y1 - 1), (x1 - 6, y1 - 1)], fill=hx("6B4A2E"))
        if state in ("hover", "selected"):
            d.rounded_rectangle(box, 8, outline=self.brass_lt, width=2)
        if state == "target":
            d.rounded_rectangle([x0 - 2, y0 - 2, x1 + 2, y1 + 2], 10, outline=with_a(self.brass_lt, 150), width=2)
            d.rounded_rectangle(box, 8, fill=with_a(self.brass, 50))
        if eid:
            paste_icon(img, eid, (x0 + x1) // 2, (y0 + y1) // 2 + (1 if state == "pressed" else 0))
        else:
            ptext(img, (x0 + x1) // 2, (y0 + y1) // 2 - 3, "+", with_a(self.brass, 120), "c")
        if marker:
            d.ellipse([x1 - 7, y0 + 3, x1 - 3, y0 + 7], fill=self.brass_lt, outline=self.brass_dk)

    def toolbar(self, img, slots, hover=-1, open_=False):
        d = D(img)
        y = 190
        d.rectangle([0, y - 3, img.width, y - 1], fill=(0, 0, 0, 80))
        d.rectangle([0, y, img.width, img.height], fill=self.wood_lt)
        d.rectangle([0, y, img.width, y + 2], fill=hx("7A5233"))
        d.line([(0, y), (img.width, y)], fill=hx("A07446"))
        rnd = random.Random(2)
        for _ in range(12):
            gx, gy = rnd.randrange(img.width), rnd.randrange(y + 6, 238)
            d.line([(gx, gy), (gx + rnd.randrange(10, 30), gy)], fill=with_a(hx("4A2F1D"), 120))
        for i, e in enumerate(slots):
            x = 13 + i * 50
            self.slot(img, (x, 196, x + 39, 235), e, "hover" if i == hover else "normal")
        self.palette_button(img, (262, 196, 307, 235), open_)

    def palette_button(self, img, box, active):
        x0, y0, x1, y1 = box
        d = D(img)
        d.rounded_rectangle([x0, y0 + 2, x1, y1 + 2], 8, fill=(0, 0, 0, 110))
        d.rounded_rectangle(box, 8, fill=self.brass if not active else self.brass_lt, outline=self.brass_dk)
        d.line([(x0 + 6, y0 + 1), (x1 - 6, y0 + 1)], fill=self.brass_lt)
        cols = ["fire", "water", "earth", "air", "life", "sky", "animal", "people", "material"]
        for i, c in enumerate(cols):
            cx, cy = x0 + 15 + (i % 3) * 8, y0 + 7 + (i // 3) * 7
            d.ellipse([cx - 2, cy - 2, cx + 2, cy + 2], fill=hx(CATS[c]["color"]), outline=self.brass_dk)
        ptext(img, (x0 + x1) // 2, y0 + 28, "Palette", self.ink_on_panel, "c")

    def scrollbar(self, img, x, y0, y1, t, frac):
        d = D(img)
        d.rounded_rectangle([x, y0, x + 4, y1], 2, fill=hx("1A2B23"))
        h = int((y1 - y0) * frac)
        ty = y0 + int((y1 - y0 - h) * t)
        d.rounded_rectangle([x, ty, x + 4, ty + h], 2, fill=self.brass, outline=self.brass_dk)

    def modal(self, img, box, title):
        x0, y0, x1, y1 = box
        inner = self.card(img, box)
        d = D(img)
        cx = (x0 + x1) // 2
        d.ellipse([cx - 13, y0 - 9, cx + 13, y0 + 17], fill=hx("A8322A"), outline=hx("6E1D17"))
        d.ellipse([cx - 9, y0 - 5, cx + 9, y0 + 13], outline=hx("C9554B"))
        ptext(img, cx, y0 + 1, "A", hx("F4C9B4"), "c")
        ptext(img, cx, y0 + 22, title, self.accent, "c", sp=2)
        return (inner[0], y0 + 36, inner[2], inner[3])

    def slider(self, img, x0, y, x1, label, t, selected=False):
        d = D(img)
        ptext(img, x0, y, label, self.ink_on_panel)
        sx0, sx1 = x0 + 52, x1
        d.rounded_rectangle([sx0, y + 2, sx1, y + 5], 2, fill=hx("6B4A2E"))
        fx = sx0 + int((sx1 - sx0) * t)
        d.rounded_rectangle([sx0, y + 2, fx, y + 5], 2, fill=self.brass)
        for i in range(11):
            tx = sx0 + (sx1 - sx0) * i // 10
            d.line([(tx, y + 8), (tx, y + 9)], fill=self.parch_rim)
        d.ellipse([fx - 5, y - 2, fx + 5, y + 8], fill=self.brass_lt if selected else self.brass, outline=self.brass_dk)

    def title_top(self, img):
        self.bg_top(img)
        d = D(img)
        cx, cy = 200, 150
        for r, a in ((46, 40), (34, 70), (22, 110)):
            d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(255, 200, 110, a))
        d.ellipse([cx - 10, cy - 10, cx + 10, cy + 10], fill=hx("FFF1C8"))
        d.ellipse([cx - 120, cy - 34, cx + 120, cy + 34], outline=with_a(self.brass, 120))
        for eid, ang in (("fire", 0.3), ("water", 1.9), ("earth", 3.4), ("air", 4.9)):
            ex, ey = cx + math.cos(ang) * 120, cy + math.sin(ang) * 34
            paste_icon(img, eid, ex, ey, 2 if math.sin(ang) > 0.5 else 1)
        self.ribbon(img, 70, 26, 330, 64, "", "")
        stext(img, 200, 30, "AETHERIUM", 26, self.accent, "c", spacing=5)
        ptext(img, 200, 76, "Combine the elements. Discover the world.", self.ink, "c", shadow=(0, 0, 0, 180))

    def title_bottom(self, img):
        self.bg_bottom(img)
        inner = self.card(img, (50, 60, 270, 160))
        self.button(img, (78, 76, 242, 104), "Continue", "selected", size=2)
        ptext(img, 160, 112, "Tap or press A", self.ink_on_panel_dim, "c")
        self.progress(img, 80, 132, 240, 0.4)
        ptext(img, 160, 142, "40 of 100 elements discovered", self.ink_on_panel, "c")
        ptext(img, 8, 226, "v1.0.0", self.ink_dim)
        ptext(img, 312, 226, "START: quit", self.ink_dim, "r")


# ---------------------------------------------------------------------------
class Orrery(Theme):
    """Spatial glass HUD: a teal night sky, frosted glass lenses joined by orbit rails."""
    slug, title = "orrery", "2  Celestial Orrery  (spatial glass HUD)"
    sky0, sky1 = hx("061218"), hx("0D2730")
    rim, rim_lt = hx("6FCBC4"), hx("C8F5EE")
    gold, mint, ember = hx("F4CF6A"), hx("7BE0B8"), hx("F07A5A")
    ink, ink_dim = hx("E6F4F1"), hx("8FB3B0")
    ink_on_panel, ink_on_panel_dim = hx("E6F4F1"), hx("9CC2BE")
    accent, danger = gold, ember
    scrim_color = (2, 8, 10, 170)

    def stars(self, img, seed, n, area=None):
        d = D(img)
        rnd = random.Random(seed)
        w, h = img.size
        for _ in range(n):
            x, y = rnd.randrange(w), rnd.randrange(h)
            a = rnd.randrange(60, 230)
            col = (255, 236, 180, a) if rnd.random() < 0.15 else (200, 240, 236, a)
            d.point((x, y), fill=col)
            if a > 210:
                d.point((x + 1, y), fill=with_a(col, a // 3))
                d.point((x, y + 1), fill=with_a(col, a // 3))

    def nebula(self, img, seed):
        layer = Image.new("RGBA", img.size, (0, 0, 0, 0))
        d = ImageDraw.Draw(layer)
        rnd = random.Random(seed)
        for _ in range(5):
            x, y = rnd.randrange(img.width), rnd.randrange(img.height)
            r = rnd.randrange(60, 140)
            for k in range(6):
                rr = r - k * r // 7
                d.ellipse([x - rr, y - rr * 0.6, x + rr, y + rr * 0.6],
                          fill=(30, 110, 115, 6) if rnd.random() < .7 else (60, 140, 110, 6))
        img.paste(Image.alpha_composite(img.convert("RGBA"), layer).convert("RGB"))

    def bg_top(self, img):
        vgrad(img, (0, 0, img.width - 1, img.height - 1), self.sky0, self.sky1)
        self.nebula(img, 4)
        self.stars(img, 7, 90)

    def bg_bottom(self, img, workspace=True):
        vgrad(img, (0, 0, img.width - 1, img.height - 1), hx("050F14"), hx("0A1E25"))
        d = D(img)
        for r in (60, 110, 160, 215):
            d.ellipse([160 - r, 214 - r * 0.55, 160 + r, 214 + r * 0.55], outline=(111, 203, 196, 16))
        self.stars(img, 11, 40)

    def glass(self, img, box, r=8, strong=False, rim=None, fill_a=None):
        x0, y0, x1, y1 = box
        d = D(img)
        d.rounded_rectangle([x0 - 1, y0 - 1, x1 + 1, y1 + 1], r + 1, outline=(111, 203, 196, 22))
        d.rounded_rectangle(box, r, fill=(120, 210, 205, fill_a if fill_a is not None else (40 if strong else 22)),
                            outline=rim or (111, 203, 196, 150))
        d.line([(x0 + r, y0 + 1), (x1 - r, y0 + 1)], fill=(220, 255, 250, 70))
        d.line([(x0 + r, y1 - 1), (x1 - r, y1 - 1)], fill=(0, 0, 0, 60))
        d.point((x0 + r // 2, y0 + r // 2 - 1), fill=(230, 255, 250, 200))

    def header(self, img, title, right, progress):
        stext(img, 12, 3, title, 13, self.gold, spacing=3)
        ptext(img, 388, 8, right, self.ink_dim, "r")

    def card(self, img, box, label=None, label_color=None, progress=None):
        x0, y0, x1, y1 = box
        self.glass(img, box, 10)
        d = D(img)
        if progress is not None:  # the card's top rim doubles as the progress rail
            fx = x0 + 10 + int((x1 - x0 - 20) * progress)
            d.line([(x0 + 10, y0), (fx, y0)], fill=self.gold, width=1)
            d.line([(x0 + 10, y0 - 1), (fx, y0 - 1)], fill=with_a(self.gold, 90))
            d.ellipse([fx - 2, y0 - 2, fx + 2, y0 + 2], fill=hx("FFF3C4"))
            d.ellipse([fx - 4, y0 - 4, fx + 4, y0 + 4], outline=with_a(self.gold, 70))
        if label:
            ptext(img, (x0 + x1) // 2, y0 + 9, label, label_color or self.mint, "c", sp=2)
        return (x0 + 8, y0 + 8, x1 - 8, y1 - 8)

    def icon_frame(self, img, cx, cy, eid):
        d = D(img)
        d.ellipse([cx - 40, cy - 40, cx + 40, cy + 40], fill=(120, 210, 205, 20), outline=(111, 203, 196, 140))
        d.ellipse([cx - 34, cy - 34, cx + 34, cy + 34], outline=(111, 203, 196, 50))
        d.arc([cx - 40, cy - 40, cx + 40, cy + 40], 200, 250, fill=self.rim_lt)
        for a in (0.6, 2.5, 4.4):
            px, py = cx + math.cos(a) * 46, cy + math.sin(a) * 46
            d.ellipse([px - 1, py - 1, px + 1, py + 1], fill=self.gold)
        paste_icon(img, eid, cx, cy, 2)

    def name(self, img, x, y, s):
        stext(img, x, y, s, 20, self.ink, spacing=1)

    def chip(self, img, x, y, cat):
        col = hx(CATS[cat]["color"])
        w = pw(CATS[cat]["name"]) + 18
        d = D(img)
        d.rounded_rectangle([x, y, x + w, y + 12], 6, fill=with_a(col, 50), outline=mix(col, (255, 255, 255), .3))
        d.ellipse([x + 4, y + 4, x + 8, y + 8], fill=mix(col, (255, 255, 255), .3))
        ptext(img, x + 11, y + 3, CATS[cat]["name"], self.ink)
        return w

    def button(self, img, box, label, state="normal", kind="normal", size=1):
        x0, y0, x1, y1 = box
        d = D(img)
        r = (y1 - y0) // 2
        if state == "pressed":
            x0, y0, x1, y1 = x0 + 1, y0 + 1, x1 - 1, y1 - 1
            d.rounded_rectangle([box[0] - 3, box[1] - 3, box[2] + 3, box[3] + 3], r + 3, outline=(123, 224, 184, 70))
        rim = {"selected": self.gold, "disabled": (111, 203, 196, 50), "pressed": self.mint}.get(state, (111, 203, 196, 140))
        if kind == "danger" and state != "disabled":
            rim = self.ember
        fill_a = {"pressed": 70, "selected": 34, "disabled": 8}.get(state, 22)
        if state == "selected":
            d.rounded_rectangle([x0 - 2, y0 - 2, x1 + 2, y1 + 2], r + 2, outline=with_a(self.gold, 60))
        self.glass(img, (x0, y0, x1, y1), r, rim=rim, fill_a=fill_a)
        tc = {"selected": self.gold, "disabled": hx("5E7F7C"), "pressed": hx("FFFFFF")}.get(state, self.ink)
        if kind == "danger" and state != "disabled":
            tc = hx("F7B7A3")
        ptext(img, (x0 + x1) // 2, (y0 + y1) // 2 - 3, label, tc, "c", scale=size, sp=1 if size == 1 else 1)

    def text_field(self, img, box, text, placeholder=True):
        x0, y0, x1, y1 = box
        self.glass(img, box, (y1 - y0) // 2, fill_a=10)
        d = D(img)
        d.ellipse([x0 + 7, y0 + 6, x0 + 13, y0 + 12], outline=self.rim)
        d.line([(x0 + 12, y0 + 11), (x0 + 15, y0 + 14)], fill=self.rim)
        ptext(img, x0 + 20, y0 + 7, text, self.ink_dim if placeholder else self.ink)

    def slot(self, img, box, eid=None, state="normal", marker=False, round_=True):
        x0, y0, x1, y1 = box
        cx, cy = (x0 + x1) // 2, (y0 + y1) // 2
        r = (x1 - x0) // 2
        d = D(img)
        if state == "pressed":
            r -= 2
        if round_:
            d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(120, 210, 205, 18), outline=(111, 203, 196, 120))
            d.arc([cx - r, cy - r, cx + r, cy + r], 200, 245, fill=self.rim_lt)
        else:
            self.glass(img, box, 7, fill_a=16, rim=(111, 203, 196, 90))
        if state in ("hover", "selected"):
            if round_:
                d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=self.gold)
                d.ellipse([cx - r - 3, cy - r - 3, cx + r + 3, cy + r + 3], outline=with_a(self.gold, 70))
            else:
                d.rounded_rectangle(box, 7, outline=self.gold)
        if state == "target":
            for k in range(0, 360, 30):
                d.arc([cx - r - 3, cy - r - 3, cx + r + 3, cy + r + 3], k, k + 16, fill=self.mint)
        if eid:
            paste_icon(img, eid, cx, cy)
        else:
            ptext(img, cx, cy - 3, "+", with_a(self.mint, 150), "c")
        if marker:
            d.ellipse([x1 - 7, y0 + 2, x1 - 3, y0 + 6], fill=self.gold)

    def arc_y(self, x):
        return 213 + 9 * ((x - 160) / 140) ** 2 * -1 + 0  # edges rise

    def toolbar(self, img, slots, hover=-1, open_=False):
        d = D(img)
        pts = [(x, self.arc_y(x) + 4) for x in range(0, 321, 4)]
        d.line(pts, fill=(111, 203, 196, 90), width=1)
        d.line([(x, y + 1) for x, y in pts], fill=(111, 203, 196, 30), width=1)
        xs = [28 + i * 53 for i in range(6)]
        for i, e in enumerate(slots):
            cx = xs[i]
            cy = int(self.arc_y(cx))
            self.slot(img, (cx - 18, cy - 18, cx + 18, cy + 18), e, "hover" if i == hover else "normal")
        cx = xs[5]
        cy = int(self.arc_y(cx)) - 3
        self.palette_button(img, (cx - 20, cy - 20, cx + 20, cy + 20), open_)

    def palette_button(self, img, box, active):
        x0, y0, x1, y1 = box
        cx, cy = (x0 + x1) // 2, (y0 + y1) // 2
        d = D(img)
        r = (x1 - x0) // 2
        d.ellipse([cx - r - 3, cy - r - 3, cx + r + 3, cy + r + 3], outline=with_a(self.gold, 60 if not active else 140))
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(244, 207, 106, 40 if not active else 80), outline=self.gold)
        cols = ["fire", "water", "earth", "air", "life", "sky", "animal", "people", "material"]
        for i, c in enumerate(cols):
            a = i * 2 * math.pi / 8
            px, py = (cx, cy - 3) if i == 8 else (cx + math.cos(a) * 9, cy - 3 + math.sin(a) * 9)
            d.ellipse([px - 2, py - 2, px + 2, py + 2], fill=hx(CATS[c]["color"]))
        ptext(img, cx, cy + 10, "Palette", self.gold, "c")

    def scrollbar(self, img, x, y0, y1, t, frac):
        d = D(img)
        d.line([(x + 2, y0), (x + 2, y1)], fill=(111, 203, 196, 60))
        h = int((y1 - y0) * frac)
        ty = y0 + int((y1 - y0 - h) * t)
        d.rounded_rectangle([x, ty, x + 4, ty + h], 2, fill=with_a(self.gold, 200))

    def modal(self, img, box, title):
        x0, y0, x1, y1 = box
        D(img).rounded_rectangle(box, 12, fill=(6, 22, 28, 238))  # frosted: blur stand-in
        self.glass(img, box, 12, strong=True, fill_a=40)
        stext(img, (x0 + x1) // 2, y0 + 5, title, 12, self.gold, "c", spacing=4)
        return (x0 + 10, y0 + 28, x1 - 10, y1 - 8)

    def slider(self, img, x0, y, x1, label, t, selected=False):
        d = D(img)
        ptext(img, x0, y, label, self.ink)
        sx0, sx1 = x0 + 52, x1
        d.line([(sx0, y + 3), (sx1, y + 3)], fill=(111, 203, 196, 70))
        fx = sx0 + int((sx1 - sx0) * t)
        d.line([(sx0, y + 3), (fx, y + 3)], fill=self.mint, width=2)
        k = self.gold if selected else self.ink
        d.polygon([(fx, y - 3), (fx + 5, y + 3), (fx, y + 9), (fx - 5, y + 3)], fill=k)

    def title_top(self, img):
        self.bg_top(img)
        d = D(img)
        cx, cy = 200, 150
        for r, a in ((50, 25), (36, 45), (24, 80)):
            d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(244, 207, 106, a))
        d.ellipse([cx - 10, cy - 10, cx + 10, cy + 10], fill=hx("FFF6D8"))
        d.ellipse([cx - 125, cy - 36, cx + 125, cy + 36], outline=(111, 203, 196, 90))
        d.ellipse([cx - 160, cy - 52, cx + 160, cy + 52], outline=(111, 203, 196, 35))
        for eid, ang in (("fire", 0.3), ("water", 1.9), ("earth", 3.4), ("air", 4.9)):
            ex, ey = cx + math.cos(ang) * 125, cy + math.sin(ang) * 36
            paste_icon(img, eid, ex, ey, 2 if math.sin(ang) > 0.5 else 1)
        stext(img, 200, 30, "AETHERIUM", 28, self.gold, "c", spacing=7)
        ptext(img, 200, 72, "Combine the elements. Discover the world.", self.mint, "c")

    def title_bottom(self, img):
        self.bg_bottom(img)
        self.glass(img, (50, 60, 270, 160), 14, strong=True)
        self.button(img, (78, 76, 242, 104), "Continue", "selected", size=2)
        ptext(img, 160, 112, "Tap or press A", self.ink_dim, "c")
        d = D(img)
        d.line([(80, 133), (240, 133)], fill=(111, 203, 196, 70))
        d.line([(80, 133), (144, 133)], fill=self.gold, width=1)
        d.ellipse([142, 131, 146, 135], fill=hx("FFF3C4"))
        ptext(img, 160, 142, "40 of 100 elements discovered", self.ink, "c")
        ptext(img, 8, 226, "v1.0.0", self.ink_dim)
        ptext(img, 312, 226, "START: quit", self.ink_dim, "r")


# ---------------------------------------------------------------------------
class Arcade(Theme):
    """High-contrast retro: chunky outlined plates like the icons, element colours as signals."""
    slug, title = "arcade", "3  Elemental Arcade  (high-contrast retro)"
    bg0, stripe = hx("141317"), hx("1A191E")
    plate, plate_lt, plate_dk = hx("26252D"), hx("3A3944"), hx("15141A")
    line = hx("050507")
    cream, cream_dim = hx("FFF1D0"), hx("B9B2A3")
    gold, fire, water, earth, air = hx("FFC94A"), hx("E2452B"), hx("2F7FE0"), hx("B07A45"), hx("9FB3C8")
    ink, ink_dim = cream, cream_dim
    ink_on_panel, ink_on_panel_dim = cream, cream_dim
    accent, danger = gold, fire
    scrim_color = (0, 0, 0, 170)

    def stripes(self, img, h=None):
        d = D(img)
        w = img.width
        h = h or img.height
        for k in range(-h, w, 7):
            d.line([(k, h), (k + h, 0)], fill=self.stripe)

    def bg_top(self, img):
        D(img).rectangle([0, 0, img.width, img.height], fill=self.bg0)
        self.stripes(img)

    def bg_bottom(self, img, workspace=True):
        d = D(img)
        d.rectangle([0, 0, img.width, img.height], fill=hx("111014"))
        for y in range(16, 186, 16):
            for x in range(16, img.width, 16):
                d.point((x, y), fill=hx("26252C"))
                d.point((x + 1, y), fill=hx("1D1C22"))

    def plate_(self, img, box, fill, c=3, shadow=2, outline=None, bevel=True):
        x0, y0, x1, y1 = box
        d = D(img)
        if shadow:
            d.polygon(chamfer_pts(x0 + shadow, y0 + shadow, x1 + shadow, y1 + shadow, c), fill=(0, 0, 0, 255))
        d.polygon(chamfer_pts(x0, y0, x1, y1, c), fill=outline or self.line)
        d.polygon(chamfer_pts(x0 + 1, y0 + 1, x1 - 1, y1 - 1, max(1, c - 1)), fill=fill)
        if bevel:
            d.line([(x0 + c, y0 + 1), (x1 - c, y0 + 1)], fill=mix(fill, (255, 255, 255), .22))
            d.line([(x0 + c, y1 - 1), (x1 - c, y1 - 1)], fill=mix(fill, (0, 0, 0), .35))

    def segbar(self, img, x0, y, x1, t, n=20, h=4):
        d = D(img)
        cols = [self.fire, self.gold, self.water, self.air]
        w = (x1 - x0 + 1) / n
        for i in range(n):
            sx = int(x0 + i * w)
            ex = int(x0 + (i + 1) * w) - 2
            on = i < round(t * n)
            col = cols[i * len(cols) // n]
            d.rectangle([sx, y, ex, y + h - 1], fill=col if on else mix(col, self.bg0, .8))

    def header(self, img, title, right, progress, tab_color=None):
        tab = tab_color or self.gold
        w = pw(title, 1, 2) + 18
        self.plate_(img, (6, 3, 6 + w, 19), tab, c=3)
        ptext(img, 15, 8, title, self.line, sp=2)
        ptext(img, 394, 5, right, self.cream, "r", shadow=(0, 0, 0, 255))
        self.segbar(img, 394 - 160, 15, 394, progress, 20, 4)

    def card(self, img, box, label=None, label_color=None):
        x0, y0, x1, y1 = box
        self.plate_(img, box, self.plate, c=5, shadow=3)
        if label:
            w = pw(label, 1, 1) + 12
            self.plate_(img, (x0 + 10, y0 - 6, x0 + 10 + w, y0 + 7), label_color or self.gold, c=2, shadow=1)
            ptext(img, x0 + 16, y0 - 2, label, self.line)
        return (x0 + 8, y0 + 10, x1 - 8, y1 - 8)

    def icon_frame(self, img, cx, cy, eid):
        col = hx(CATS[ECAT[eid]]["color"])
        self.plate_(img, (cx - 38, cy - 38, cx + 38, cy + 38), mix(col, self.plate_dk, .72), c=8, shadow=2)
        d = D(img)
        for (sx, sy) in ((-34, -34), (34, -34), (-34, 34), (34, 34)):  # corner studs
            d.rectangle([cx + sx - 1, cy + sy - 1, cx + sx, cy + sy], fill=mix(col, (255, 255, 255), .2))
        paste_icon(img, eid, cx, cy, 2)

    def name(self, img, x, y, s):
        ptext(img, x, y + 4, s, self.cream, scale=2, shadow=(0, 0, 0, 255))

    def chip(self, img, x, y, cat):
        col = hx(CATS[cat]["color"])
        w = pw(CATS[cat]["name"]) + 12
        self.plate_(img, (x, y, x + w, y + 12), col, c=2, shadow=1)
        lum = 0.3 * col[0] + 0.59 * col[1] + 0.11 * col[2]
        ptext(img, x + 6, y + 3, CATS[cat]["name"], self.line if lum > 140 else self.cream)
        return w

    def button(self, img, box, label, state="normal", kind="normal", size=1, color=None):
        x0, y0, x1, y1 = box
        col = color or self.plate_lt
        if kind == "danger":
            col = self.fire
        if state == "disabled":
            col = hx("2E2D34")
        depth = 0 if state == "pressed" else 2
        d = D(img)
        # base (the key's well)
        d.polygon(chamfer_pts(x0, y0 + 2, x1, y1 + 2, 3), fill=self.line)
        if depth:
            d.polygon(chamfer_pts(x0 + 1, y0 + 2, x1 - 1, y1 + 1, 2), fill=mix(col, (0, 0, 0), .45))
        fy0, fy1 = y0 + (2 - depth), y1 - depth + (2 - depth) * 0
        self.plate_(img, (x0, fy0, x1, fy1), col, c=3, shadow=0)
        lum = 0.3 * col[0] + 0.59 * col[1] + 0.11 * col[2]
        tc = self.line if lum > 150 else self.cream
        if state == "disabled":
            tc = hx("6E6A75")
        ptext(img, (x0 + x1) // 2, (fy0 + fy1) // 2 - 3 * size, label, tc, "c", scale=size,
              shadow=None if tc == self.line or state == "disabled" else (0, 0, 0, 200))
        if state == "selected":
            self.brackets(img, (x0 - 3, y0 - 3, x1 + 3, y1 + 5))

    def brackets(self, img, box, col=None, n=4):
        x0, y0, x1, y1 = box
        col = col or self.cream
        d = D(img)
        for (x, y, dx, dy) in ((x0, y0, 1, 1), (x1, y0, -1, 1), (x0, y1, 1, -1), (x1, y1, -1, -1)):
            d.line([(x, y), (x + dx * n, y)], fill=col, width=2)
            d.line([(x, y), (x, y + dy * n)], fill=col, width=2)

    def text_field(self, img, box, text, placeholder=True):
        x0, y0, x1, y1 = box
        d = D(img)
        d.polygon(chamfer_pts(x0, y0, x1, y1, 3), fill=self.line)
        d.polygon(chamfer_pts(x0 + 1, y0 + 1, x1 - 1, y1 - 1, 2), fill=hx("0C0B0F"))
        d.line([(x0 + 3, y1 - 1), (x1 - 3, y1 - 1)], fill=self.plate_lt)
        ptext(img, x0 + 8, y0 + 7, text, self.cream_dim if placeholder else self.cream)
        d.rectangle([x0 + 8 + pw(text) + 2, y0 + 6, x0 + 8 + pw(text) + 3, y0 + 13], fill=self.gold)

    def slot(self, img, box, eid=None, state="normal", marker=False):
        x0, y0, x1, y1 = box
        d = D(img)
        d.polygon(chamfer_pts(x0, y0, x1, y1, 4), fill=self.line)
        d.polygon(chamfer_pts(x0 + 1, y0 + 1, x1 - 1, y1 - 1, 3), fill=hx("1E1D24"))
        d.line([(x0 + 4, y0 + 1), (x1 - 4, y0 + 1)], fill=hx("0C0B0F"))
        d.line([(x0 + 1, y0 + 4), (x0 + 1, y1 - 4)], fill=hx("0C0B0F"))
        d.line([(x0 + 4, y1 - 1), (x1 - 4, y1 - 1)], fill=self.plate_lt)
        if state == "target":
            d.polygon(chamfer_pts(x0 + 2, y0 + 2, x1 - 2, y1 - 2, 3), fill=mix(self.gold, hx("1E1D24"), .75))
        if eid:
            paste_icon(img, eid, (x0 + x1) // 2, (y0 + y1) // 2 + (1 if state == "pressed" else 0))
        else:
            ptext(img, (x0 + x1) // 2, (y0 + y1) // 2 - 3, "+", self.plate_lt, "c")
        if state in ("hover", "selected", "target"):
            self.brackets(img, (x0 - 2, y0 - 2, x1 + 2, y1 + 2), self.gold, 5)
        if marker:
            d.rectangle([x1 - 6, y0 + 3, x1 - 3, y0 + 6], fill=self.gold)

    def toolbar(self, img, slots, hover=-1, open_=False):
        d = D(img)
        y = 190
        d.rectangle([0, y, img.width, img.height], fill=hx("1B1A20"))
        d.rectangle([0, y, img.width, y + 1], fill=self.line)
        cols = [self.fire, self.water, self.earth, self.air]
        for i in range(4):
            d.rectangle([i * 80, y + 2, i * 80 + 79, y + 3], fill=cols[i])
        for i, e in enumerate(slots):
            x = 13 + i * 50
            self.slot(img, (x, 197, x + 39, 236), e, "hover" if i == hover else "normal")
        self.palette_button(img, (262, 197, 307, 236), open_)

    def palette_button(self, img, box, active):
        x0, y0, x1, y1 = box
        d = D(img)
        d.polygon(chamfer_pts(x0 + 2, y0 + 2, x1 + 2, y1 + 2, 4), fill=(0, 0, 0, 255))
        d.polygon(chamfer_pts(x0, y0, x1, y1, 4), fill=self.line)
        mx = (x0 + x1) // 2
        d.polygon(chamfer_pts(x0 + 1, y0 + 1, x1 - 1, y1 - 1, 3), fill=self.gold if active else self.plate_lt)
        # four element-coloured gems across the top
        cols = [self.fire, self.water, self.earth, self.air]
        for i, col in enumerate(cols):
            gx = x0 + 6 + i * 9
            d.rectangle([gx, y0 + 5, gx + 6, y0 + 13], fill=self.line)
            d.rectangle([gx + 1, y0 + 6, gx + 5, y0 + 12], fill=col)
            d.point((gx + 2, y0 + 7), fill=mix(col, (255, 255, 255), .6))
        ptext(img, mx, y0 + 22, "Palette", self.line, "c")
        if active:
            self.brackets(img, (x0 - 2, y0 - 2, x1 + 2, y1 + 2), self.gold, 5)

    def scrollbar(self, img, x, y0, y1, t, frac):
        d = D(img)
        d.rectangle([x, y0, x + 4, y1], fill=self.line)
        h = int((y1 - y0) * frac)
        ty = y0 + int((y1 - y0 - h) * t)
        d.rectangle([x + 1, ty, x + 3, ty + h], fill=self.gold)

    def modal(self, img, box, title):
        x0, y0, x1, y1 = box
        self.plate_(img, box, self.plate, c=6, shadow=4)
        w = pw(title, 2, 1) + 20
        cx = (x0 + x1) // 2
        self.plate_(img, (cx - w // 2, y0 - 9, cx + w // 2, y0 + 12), self.gold, c=3, shadow=2)
        ptext(img, cx, y0 - 5, title, self.line, "c", scale=2)
        return (x0 + 10, y0 + 22, x1 - 10, y1 - 8)

    def slider(self, img, x0, y, x1, label, t, selected=False):
        ptext(img, x0, y, label, self.cream)
        sx0 = x0 + 52
        n = 10
        d = D(img)
        bw = (x1 - sx0) // n
        for i in range(n):
            col = self.gold if i < round(t * n) else self.plate_dk
            d.rectangle([sx0 + i * bw, y - 1, sx0 + i * bw + bw - 2, y + 7], fill=self.line)
            d.rectangle([sx0 + i * bw + 1, y, sx0 + i * bw + bw - 3, y + 6], fill=col)
        if selected:
            ptext(img, sx0 - 6, y, "\u2039", self.gold, "r")

    def item_label(self, img, x, y, s):
        w = pw(s) + 6
        D(img).rectangle([x - w // 2, y - 2, x - w // 2 + w, y + 8], fill=(0, 0, 0, 150))
        ptext(img, x, y, s, self.cream, "c")

    def title_top(self, img):
        self.bg_top(img)
        d = D(img)
        cx, cy = 200, 154
        for r, col in ((40, hx("2A2416")), (28, hx("4A3A16")), (16, hx("8A6A1E"))):
            d.polygon(chamfer_pts(cx - r, cy - r, cx + r, cy + r, r // 2), fill=col)
        d.polygon(chamfer_pts(cx - 7, cy - 7, cx + 7, cy + 7, 3), fill=self.gold)
        for k in range(0, 360, 12):
            a = math.radians(k)
            d.point((cx + math.cos(a) * 125, cy + math.sin(a) * 36), fill=self.plate_lt)
        for eid, ang in (("fire", 0.3), ("water", 1.9), ("earth", 3.4), ("air", 4.9)):
            ex, ey = cx + math.cos(ang) * 125, cy + math.sin(ang) * 36
            paste_icon(img, eid, ex, ey, 2 if math.sin(ang) > 0.5 else 1)
        ptext(img, 200, 28, "AETHERIUM", self.gold, "c", scale=4, sp=1, shadow=hx("8E2F22"))
        self.segbar(img, 100, 66, 300, 1.0, 20, 3)
        ptext(img, 200, 76, "Combine the elements. Discover the world.", self.cream, "c")

    def title_bottom(self, img):
        self.bg_bottom(img)
        self.card(img, (50, 60, 270, 160), "SAVE 1", self.water)
        self.button(img, (78, 76, 242, 104), "Continue", "selected", size=2, color=self.gold)
        ptext(img, 160, 114, "Tap or press A", self.cream_dim, "c")
        self.segbar(img, 80, 130, 240, 0.4, 20, 4)
        ptext(img, 160, 142, "40 of 100 elements discovered", self.cream, "c")
        ptext(img, 8, 226, "v1.0.0", self.cream_dim)
        ptext(img, 312, 226, "START: quit", self.cream_dim, "r")


# ============================================================= layouts ======
TOOLBAR = ["fire", "water", "earth", "air", "steam"]
WS = [("fire", 30, 40), ("water", 95, 40), ("steam", 160, 40), ("lava", 225, 40),
      ("cloud", 60, 110), ("stone", 130, 110), ("rain", 200, 110)]


def top_main(t):
    img = Image.new("RGB", TOP)
    t.bg_top(img)
    is_orrery = isinstance(t, Orrery)
    t.header(img, "AETHERIUM", "40 / 100 discovered", 0.4)
    box = (14, 32, 385, 204) if not is_orrery else (14, 26, 385, 204)
    kw = {"progress": 0.4} if is_orrery else {}
    if isinstance(t, Arcade):
        inner = t.card(img, (14, 34, 385, 204), "LATEST DISCOVERY", hx(CATS["weather"]["color"]))
    else:
        inner = t.card(img, box, "LATEST DISCOVERY", **kw)
    detail(t, img, inner, "snow", "Cloud + Cold")
    ptext(img, 200, 219, "Welcome back! 40 of 100 elements discovered.", t.accent if not isinstance(t, Workbench)
          else t.brass_lt, "c", shadow=(0, 0, 0, 200))
    return img


def detail(t, img, inner, eid, recipe, right_note=None):
    x0, y0, x1, y1 = inner
    cx, cy = x0 + 54, (y0 + y1) // 2 + 6
    t.icon_frame(img, cx, cy, eid)
    x = x0 + 112
    t.name(img, x, y0 + 16, NAMES[eid])
    t.chip(img, x, y0 + 46, ECAT[eid])
    if right_note:
        ptext(img, x1 - 4, y0 + 49, right_note, t.accent, "r")
    rc = t.mint if isinstance(t, Orrery) else (t.accent if isinstance(t, Workbench) else t.gold)
    ptext(img, x, y0 + 66, recipe, rc)
    for i, line in enumerate(pwrap(DESC[eid], x1 - x - 8)):
        ptext(img, x, y0 + 84 + i * 12, line, t.ink_on_panel_dim if not isinstance(t, Arcade) else t.cream_dim)


def bottom_main(t, hover=-1):
    img = Image.new("RGB", BOT)
    t.bg_bottom(img)
    if isinstance(t, Arcade):
        t.button(img, (4, 4, 96, 22), "Encyclopedia", color=t.water)
        t.button(img, (102, 4, 162, 22), "Hint: 1", color=t.gold)
        t.button(img, (262, 4, 316, 22), "Clear", kind="danger")
    else:
        t.button(img, (4, 5, 96, 23), "Encyclopedia")
        t.button(img, (102, 5, 162, 23), "Hint: 1", "selected")
        t.button(img, (262, 5, 316, 23), "Clear", kind="danger")
    for eid, x, y in WS:
        img.paste(icon(eid), (x, y), icon(eid))
        t.item_label(img, x + 16, y + 35, NAMES[eid])
    t.toolbar(img, TOOLBAR, hover)
    return img


def top_palette(t):
    img = Image.new("RGB", TOP)
    t.bg_top(img)
    if isinstance(t, Arcade):
        t.header(img, "PALETTE", "40 / 100 discovered", 0.4, tab_color=t.earth)
        inner = t.card(img, (14, 34, 385, 150), "FIRE", hx(CATS["fire"]["color"]))
    elif isinstance(t, Orrery):
        t.header(img, "PALETTE", "40 / 100 discovered", 0.4)
        inner = t.card(img, (14, 26, 385, 150), progress=0.4)
    else:
        t.header(img, "PALETTE", "40 / 100 discovered", 0.4)
        inner = t.card(img, (14, 32, 385, 150))
    x0, y0, x1, y1 = inner
    cx, cy = x0 + 54, (y0 + y1) // 2
    t.icon_frame(img, cx, cy, "fire")
    x = x0 + 112
    t.name(img, x, y0 + 12, "Fire")
    t.chip(img, x, y0 + 42, "fire")
    ptext(img, x1 - 4, y0 + 45, "In toolbar slot 1", t.accent if not isinstance(t, Workbench) else t.accent, "r")
    for i, line in enumerate(pwrap(DESC["fire"], x1 - x - 8)):
        ptext(img, x, y0 + 62 + i * 12, line, t.ink_on_panel_dim if not isinstance(t, Arcade) else t.cream_dim)
    msg = t.accent if not isinstance(t, Workbench) else t.brass_lt
    ptext(img, 200, 166, "Tap to add to the workspace. Hold and drag to the toolbar.", t.ink, "c", shadow=(0, 0, 0, 200))
    ptext(img, 200, 196, "D-pad: browse   A: add   X: put in toolbar   Y: sort", t.ink_dim, "c", shadow=(0, 0, 0, 200))
    ptext(img, 200, 209, "SELECT: search   B: close", t.ink_dim, "c", shadow=(0, 0, 0, 200))
    return img


def bottom_palette(t):
    img = Image.new("RGB", BOT)
    t.bg_bottom(img)
    if isinstance(t, Orrery):
        t.glass(img, (4, 26, 316, 188), 10, fill_a=12)
    elif isinstance(t, Workbench):
        t.card(img, (6, 28, 314, 186))
    else:
        t.plate_(img, (6, 28, 314, 186), hx("1A1920"), c=4, shadow=2)
    t.text_field(img, (4, 4, 182, 22), "Search...")
    if isinstance(t, Arcade):
        t.button(img, (186, 3, 264, 21), "Sort: Found", color=t.plate_lt)
        t.button(img, (268, 3, 316, 21), "Close", color=t.plate_lt)
    else:
        t.button(img, (186, 4, 264, 22), "Sort: Found")
        t.button(img, (268, 4, 316, 22), "Close")
    ids = ORDER[:28]
    for i, eid in enumerate(ids):
        c, r = i % 7, i // 7
        x, y = 16 + c * 40, 32 + r * 38
        st = "selected" if i == 0 else ("target" if i == 9 and False else "normal")
        if isinstance(t, Orrery):
            t.slot(img, (x + 2, y + 2, x + 37, y + 35), eid, st, marker=eid in TOOLBAR, round_=False)
        else:
            t.slot(img, (x + 2, y + 2, x + 37, y + 35), eid, st, marker=eid in TOOLBAR)
    t.scrollbar(img, 302, 34, 182, 0.0, 0.42)
    t.toolbar(img, TOOLBAR, -1, True)
    return img


def bottom_pause(t):
    img = bottom_main(t)
    t.scrim(img)
    inner = t.modal(img, (60, 36, 260, 226), "PAUSED")
    x0, y0, x1, y1 = inner
    t.button(img, (x0 + 4, y0, x1 - 4, y0 + 20), "Resume", "selected")
    t.slider(img, x0 + 6, y0 + 32, x1 - 8, "Music", 0.6, True)
    t.slider(img, x0 + 6, y0 + 52, x1 - 8, "Sounds", 0.8)
    t.button(img, (x0 + 4, y0 + 72, x1 - 4, y0 + 92), "Reduce motion: Off")
    t.button(img, (x0 + 4, y0 + 100, x1 - 4, y0 + 120), "Start over", kind="danger")
    t.button(img, (x0 + 4, y0 + 128, x1 - 4, y0 + 148), "Save & quit")
    return img


def states(t):
    img = Image.new("RGB", TOP)
    t.bg_top(img)
    lab = t.ink if not isinstance(t, Workbench) else t.ink
    ptext(img, 12, 8, "COMPONENT STATES", t.accent if not isinstance(t, Workbench) else t.brass_lt, sp=2,
          shadow=(0, 0, 0, 200))
    names = ["normal", "selected", "pressed", "disabled"]
    for i, s in enumerate(names):
        x = 12 + i * 96
        ptext(img, x, 26, s, t.ink_dim, shadow=(0, 0, 0, 200))
        if isinstance(t, Arcade):
            t.button(img, (x, 38, x + 84, 58), "Button", s if s != "selected" else "selected", color=t.water)
        else:
            t.button(img, (x, 38, x + 84, 58), "Button", s)
    snames = ["empty", "filled", "hover", "drop target"]
    for i, s in enumerate(snames):
        x = 12 + i * 96
        ptext(img, x, 78, s, t.ink_dim, shadow=(0, 0, 0, 200))
        st = {"hover": "hover", "drop target": "target"}.get(s, "normal")
        t.slot(img, (x + 20, 92, x + 59, 131), None if s == "empty" else ("lava" if s != "drop target" else "rain"), st)
    ptext(img, 12, 150, "danger", t.ink_dim, shadow=(0, 0, 0, 200))
    t.button(img, (12, 162, 120, 182), "Start over", kind="danger")
    ptext(img, 140, 150, "chip", t.ink_dim, shadow=(0, 0, 0, 200))
    t.chip(img, 140, 166, "life")
    t.chip(img, 200, 166, "sky")
    ptext(img, 270, 150, "slider", t.ink_dim, shadow=(0, 0, 0, 200))
    if isinstance(t, Workbench):
        t.card(img, (264, 158, 392, 190))
        t.slider(img, 272, 170, 384, "Music", 0.6, True)
    else:
        t.slider(img, 270, 168, 390, "Music", 0.6, True)
    ptext(img, 200, 212, "Motion is described in UI_DIRECTIONS.md", t.ink_dim, "c", shadow=(0, 0, 0, 200))
    return img


def title_pair(t):
    a = Image.new("RGB", TOP)
    t.title_top(a)
    b = Image.new("RGB", BOT)
    t.title_bottom(b)
    return a, b


def stack(top, bottom):
    im = Image.new("RGB", (400, 480), (0, 0, 0))
    im.paste(top, (0, 0))
    im.paste(bottom, (40, 240))
    return im


def sheet(t):
    cols = [("Title screen", stack(*title_pair(t))),
            ("Main: discovery + workspace", stack(top_main(t), bottom_main(t, hover=1))),
            ("Palette page", stack(top_palette(t), bottom_palette(t))),
            ("States + pause menu", stack(states(t), bottom_pause(t)))]
    gap, head, cap = 14, 46, 20
    W = gap + len(cols) * (400 + gap)
    H = head + cap + 480 + gap
    out = Image.new("RGB", (W, H), (14, 14, 16))
    d = ImageDraw.Draw(out)
    d.text((gap, 10), t.title, font=sysfont(24), fill=(240, 236, 226))
    for i, (name, im) in enumerate(cols):
        x = gap + i * (400 + gap)
        d.text((x, head), name, font=sysfont(14, False), fill=(170, 168, 160))
        out.paste(im, (x, head + cap))
    return out, cols


def main():
    os.makedirs(OUT, exist_ok=True)
    themes = [Workbench(), Orrery(), Arcade()]
    mains = []
    for i, t in enumerate(themes, 1):
        s, cols = sheet(t)
        s.save(os.path.join(OUT, f"{i}_{t.slug}.png"))
        mains.append((t.title, cols[1][1]))
    gap = 16
    W = gap + 3 * (800 + gap)
    out = Image.new("RGB", (W, 960 + 60), (14, 14, 16))
    d = ImageDraw.Draw(out)
    for i, (title, im) in enumerate(mains):
        x = gap + i * (800 + gap)
        d.text((x, 14), title, font=sysfont(22), fill=(240, 236, 226))
        out.paste(im.resize((800, 960), Image.NEAREST), (x, 52))
    out.save(os.path.join(OUT, "compare_main_2x.png"))
    print("ok", sorted(os.listdir(OUT)))


if __name__ == "__main__":
    main()
