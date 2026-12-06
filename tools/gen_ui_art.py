"""Draws the static UI surfaces of the Workbench theme as pixel art.

  gfx/ui/wood.png    400x240  top-screen desk: walnut planks, grain, knots, candle-light vignette
  gfx/ui/felt.png    320x240  bottom-screen work mat: green felt with a brass stitched border
  gfx/ui/shelf.png   320x48   the toolbar shelf: a wooden ledge with a lit lip
  gfx/ui_art.t3s     tex3ds atlas script (RGB565, order = UI_ART_* in source/ui.h); it also lists
                     gfx/ui/mystic.png, the Mystic's portrait (tools/make_mystic_portrait.py), and
                     gfx/ui/map.png, the Map (tools/make_map_art.py),
                     gfx/ui/merchant.png, the Market's shopkeeper (tools/make_merchant_portrait.py),
                     and gfx/ui/map_battlefield.png, the Battlefield's patch (tools/make_map_art.py)

Drawing them once here keeps each one a single sprite at run time instead of
hundreds of rectangles a frame. Colours come from the same values as source/theme.h.

Usage: python tools/gen_ui_art.py        (Windows python: needs Pillow)
"""
import math
import os
import random

from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "gfx", "ui")

WOOD = (0x3A, 0x24, 0x17)
WOOD_ALT = (0x40, 0x29, 0x1A)
WOOD_SEAM = (0x23, 0x15, 0x09)
GRAIN = (0x4E, 0x33, 0x20)
GRAIN_DK = (0x31, 0x1E, 0x12)
FELT = (0x22, 0x36, 0x2D)
FELT_LT = (0x2A, 0x42, 0x36)
FELT_DK = (0x1C, 0x2E, 0x26)
BRASS = (0xD4, 0xA5, 0x45)
SHELF = (0x5A, 0x3A, 0x22)
SHELF_LIP = (0x7A, 0x52, 0x33)
SHELF_EDGE = (0xA0, 0x74, 0x46)
SHELF_GRAIN = (0x4A, 0x2F, 0x1D)


def mix(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


def vignette(img, strength, w, h):
    px = img.load()
    cx, cy = w / 2, h / 2 + 20
    for y in range(h):
        for x in range(w):
            dx, dy = (x - cx) / (w * 0.62), (y - cy) / (h * 0.7)
            d = min(1.0, math.sqrt(dx * dx + dy * dy))
            k = 1 - strength * d ** 2.4
            r, g, b = px[x, y][:3]
            px[x, y] = (int(r * k), int(g * k), int(b * k))


def wood():
    w, h = 400, 240
    img = Image.new("RGB", (w, h), WOOD)
    d = ImageDraw.Draw(img)
    rnd = random.Random(31)
    plank_h = 30
    for i, y in enumerate(range(0, h, plank_h)):
        base = WOOD if i % 2 == 0 else WOOD_ALT
        d.rectangle([0, y, w, y + plank_h - 1], fill=base)
        # long wavy grain lines
        for _ in range(7):
            gy = y + rnd.randrange(3, plank_h - 3)
            phase, amp = rnd.random() * 6.28, rnd.choice((0, 0, 1))
            x = rnd.randrange(-40, w)
            length = rnd.randrange(60, 220)
            col = GRAIN if rnd.random() < 0.6 else GRAIN_DK
            for k in range(length):
                xx = x + k
                yy = gy + int(round(amp * math.sin(phase + k / 18)))
                if 0 <= xx < w and y + 1 <= yy < y + plank_h - 1:
                    img.putpixel((xx, yy), col)
        # a knot now and then
        if rnd.random() < 0.5:
            kx, ky = rnd.randrange(30, w - 30), y + plank_h // 2
            d.ellipse([kx - 5, ky - 3, kx + 5, ky + 3], fill=GRAIN_DK)
            d.ellipse([kx - 3, ky - 2, kx + 3, ky + 2], fill=mix(GRAIN_DK, (0, 0, 0), 0.3))
            d.arc([kx - 8, ky - 5, kx + 8, ky + 5], 180, 360, fill=GRAIN)
        d.line([(0, y), (w, y)], fill=WOOD_SEAM)
        d.line([(0, y + 1), (w, y + 1)], fill=mix(base, (255, 220, 170), 0.06))
        # butt joints
        jx = rnd.randrange(60, w - 60)
        d.line([(jx, y + 1), (jx, y + plank_h - 1)], fill=WOOD_SEAM)
    vignette(img, 0.55, w, h)
    return img


def felt():
    w, h = 320, 240
    img = Image.new("RGB", (w, h), FELT)
    rnd = random.Random(12)
    px = img.load()
    for _ in range(1400):
        x, y = rnd.randrange(w), rnd.randrange(h)
        px[x, y] = FELT_LT if rnd.random() < 0.55 else FELT_DK
    vignette(img, 0.35, w, h)
    # brass stitching around the mat, 3 px in from the edge
    stitch = mix(BRASS, FELT, 0.45)
    for x in range(5, w - 5, 6):
        for k in range(3):
            px[x + k, 2] = stitch
            px[x + k, h - 3] = stitch
    for y in range(5, h - 5, 6):
        for k in range(3):
            px[2, y + k] = stitch
            px[w - 3, y + k] = stitch
    return img


def shelf():
    w, h = 320, 48
    img = Image.new("RGB", (w, h), SHELF)
    d = ImageDraw.Draw(img)
    rnd = random.Random(7)
    for _ in range(16):
        gy = rnd.randrange(6, h - 2)
        x = rnd.randrange(-20, w)
        d.line([(x, gy), (x + rnd.randrange(16, 70), gy)], fill=SHELF_GRAIN)
    d.rectangle([0, 0, w, 3], fill=SHELF_LIP)
    d.line([(0, 0), (w, 0)], fill=SHELF_EDGE)
    d.line([(0, 4), (w, 4)], fill=mix(SHELF, (0, 0, 0), 0.35))
    # darker toward the bottom edge of the screen
    for y in range(h - 10, h):
        t = (y - (h - 10)) / 10 * 0.3
        for x in range(w):
            r, g, b = img.getpixel((x, y))
            img.putpixel((x, y), (int(r * (1 - t)), int(g * (1 - t)), int(b * (1 - t))))
    return img


def main():
    os.makedirs(OUT, exist_ok=True)
    wood().save(os.path.join(OUT, "wood.png"))
    felt().save(os.path.join(OUT, "felt.png"))
    shelf().save(os.path.join(OUT, "shelf.png"))
    with open(os.path.join(ROOT, "gfx", "ui_art.t3s"), "w", newline="\n") as f:
        f.write("--atlas -f rgb565 -z auto\nui/wood.png\nui/felt.png\nui/shelf.png\nui/mystic.png\nui/map.png\n"
                "ui/merchant.png\nui/map_battlefield.png\n")
    print("ok")


if __name__ == "__main__":
    main()
