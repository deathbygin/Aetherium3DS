"""The Map's picture (gfx/ui/map.png, 320x240), traced from art/map_source.jpg.

Crops the source to the bottom screen's 4:3 shape and traces it as pixel art, one art pixel per
screen pixel (like the desk and felt, the other full-screen surfaces):
  1. a touch more contrast and colour;
  2. a palette of 56 colours from the whole map, plus a few kept for small coloured details that
     a shared palette would merge away (the tower's violet spire, the lit windows, the pool's
     glow);
  3. each pixel takes the most common palette colour in its cell (its centre counts double), so
     edges stay hard.
The buildings are part of the picture. Their boxes, in screen pixels, are BUILDINGS below: they
must match g_places in source/places.c, which makes them the map's buttons. With --boxes it also
writes art/map_boxes.png, the map with the boxes and name spots drawn on, to check them.

Usage: python tools/make_map_art.py [--boxes]       (Windows python: needs Pillow)
Then:  python tools/gen_ui_art.py (writes the atlas list) and make.
"""
import os
import sys
from collections import Counter

from PIL import Image, ImageDraw, ImageEnhance

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "art", "map_source.jpg")
OUT = os.path.join(ROOT, "gfx", "ui", "map.png")
BOXES = os.path.join(ROOT, "art", "map_boxes.png")
GW, GH = 320, 240
MAIN = 56
# Small coloured details, in the source: (box, colours kept)
KEEP = [
    ((165, 225, 232, 318), 6),    # the tower's violet spire
    ((800, 225, 880, 285), 3),    # the Shack's lit windows and lanterns
    ((900, 500, 1110, 620), 5),   # the Scrying Pool's water and glow
]
# The buildings as buttons, in screen pixels: x, y, w, h, then where the name's centre goes
BUILDINGS = {
    "aetherium": (25, 54, 57, 91, (53, 152)),
    "shack": (213, 43, 40, 37, (233, 88)),
    "pool": (236, 124, 68, 50, (270, 182)),
}


def prep(img):
    img = ImageEnhance.Contrast(img).enhance(1.08)
    return ImageEnhance.Color(img).enhance(1.1)


def main():
    src = Image.open(SRC).convert("RGB")
    w = round(src.height * GW / GH)
    x0 = (src.width - w) // 2
    crop = prep(src.crop((x0, 0, x0 + w, src.height)))

    pal = crop.quantize(colors=MAIN, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE).getpalette()[:MAIN * 3]
    for (bx0, by0, bx1, by1), n in KEEP:
        part = prep(src.crop((bx0, by0, bx1, by1)))
        pal += part.quantize(colors=n, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE).getpalette()[:n * 3]
    count = len(pal) // 3
    pal += [0] * (768 - len(pal))
    palimg = Image.new("P", (1, 1))
    palimg.putpalette(pal)
    q = crop.quantize(palette=palimg, dither=Image.Dither.NONE).load()

    out = Image.new("RGB", (GW, GH))
    cw, ch = crop.width / GW, crop.height / GH
    for y in range(GH):
        for x in range(GW):
            a0, a1, b0, b1 = int(x * cw), int((x + 1) * cw), int(y * ch), int((y + 1) * ch)
            cnt = Counter(q[i, j] for j in range(b0, b1) for i in range(a0, a1))
            cnt[q[(a0 + a1) // 2, (b0 + b1) // 2]] += 2
            k = cnt.most_common(1)[0][0]
            out.putpixel((x, y), tuple(pal[k * 3:k * 3 + 3]))
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    out.save(OUT)
    print(f"{OUT}: {GW}x{GH}, {count} colours in the palette")

    if "--boxes" in sys.argv:
        big = out.resize((GW * 3, GH * 3), Image.NEAREST)
        d = ImageDraw.Draw(big)
        for name, (x, y, bw, bh, (nx, ny)) in BUILDINGS.items():
            d.rectangle((x * 3, y * 3, (x + bw) * 3, (y + bh) * 3), outline=(255, 0, 255), width=2)
            d.rectangle(((nx - 25) * 3, (ny - 6) * 3, (nx + 25) * 3, (ny + 6) * 3), outline=(0, 255, 255), width=2)
        d.rectangle((140 * 3, 212 * 3, 220 * 3, 234 * 3), outline=(255, 255, 0), width=2)  # Close
        big.save(BOXES)
        print(BOXES)


if __name__ == "__main__":
    main()
