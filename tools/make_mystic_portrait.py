"""The Mystic's portrait for the Mystic's Shack, traced from art/mystic_source.jpg.

Crops the hooded figure (head, shoulders and the crystal staff), and traces it as pixel art:
  1. a little more contrast and colour, and a soft vignette so the shelves behind fall back;
  2. a palette of 36 colours from the whole crop plus 8 kept for the crystal (which is too
     small a part of the picture to survive a shared palette);
  3. each pixel of the 72-wide grid takes the most common palette colour in its cell (the
     cell's centre counts double, keeping thin bright details), so edges stay hard.
The result is enlarged 2x with no smoothing (the size of the element pictures' pixels) to
gfx/ui/mystic.png, one image of the ui_art atlas (UI_ART_MYSTIC). It also prints where the
crystal and the hood's opening are, for MYSTIC_* in source/shack.c.

Usage: python tools/make_mystic_portrait.py        (Windows python: needs Pillow)
Then:  python tools/gen_ui_art.py (writes the atlas list) and make.
"""
import os
from collections import Counter

from PIL import Image, ImageEnhance

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "art", "mystic_source.jpg")
OUT = os.path.join(ROOT, "gfx", "ui", "mystic.png")

BOX = (100, 235, 620, 777)      # the portrait, in the source
CRYSTAL = (130, 300, 210, 400)  # the staff's crystal, in the source
GRID_W = 72                     # art pixels across
SCALE = 2
MAIN, KEEP = 36, 8              # palette: shared colours, crystal colours


def prep(img):
    img = ImageEnhance.Contrast(img).enhance(1.12)
    img = ImageEnhance.Color(img).enhance(1.15)
    px = img.load()
    cx, cy = img.width * 0.52, img.height * 0.45
    for y in range(img.height):
        for x in range(img.width):
            d = (((x - cx) / (img.width * 0.62)) ** 2 + ((y - cy) / (img.height * 0.7)) ** 2) ** 0.5
            f = 1.0 if d < 0.55 else max(0.55, 1.0 - (d - 0.55) * 0.9)
            r, g, b = px[x, y]
            px[x, y] = (int(r * f), int(g * f), int(b * f))
    return img


def main():
    src = Image.open(SRC).convert("RGB")
    crop = prep(src.crop(BOX))
    shared = crop.quantize(colors=MAIN, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    gem = prep(src.crop(CRYSTAL)).quantize(colors=KEEP, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    pal = shared.getpalette()[:MAIN * 3] + gem.getpalette()[:KEEP * 3]
    pal += [0] * (768 - len(pal))
    palimg = Image.new("P", (1, 1))
    palimg.putpalette(pal)
    q = crop.quantize(palette=palimg, dither=Image.Dither.NONE).load()

    w = GRID_W
    h = round(w * crop.height / crop.width)
    art = Image.new("RGB", (w, h))
    cw, ch = crop.width / w, crop.height / h
    gem_cells, void_cells = [], []
    for y in range(h):
        for x in range(w):
            x0, x1, y0, y1 = int(x * cw), int((x + 1) * cw), int(y * ch), int((y + 1) * ch)
            cnt = Counter(q[i, j] for j in range(y0, y1) for i in range(x0, x1))
            for j in range((y0 + y1) // 2 - 1, (y0 + y1) // 2 + 1):
                for i in range((x0 + x1) // 2 - 1, (x0 + x1) // 2 + 1):
                    cnt[q[i, j]] += 1
            k = cnt.most_common(1)[0][0]
            rgb = tuple(pal[k * 3:k * 3 + 3])
            art.putpixel((x, y), rgb)
            if k >= MAIN and rgb[2] > 150 and x < w // 3:
                gem_cells.append((x, y))
            if sum(rgb) < 40 and w * 0.3 < x < w * 0.7 and y < h * 0.5:
                void_cells.append((x, y))

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    art.resize((w * SCALE, h * SCALE), Image.NEAREST).save(OUT)
    print(f"{OUT}: {w}x{h} art pixels, {w * SCALE}x{h * SCALE} on screen, "
          f"{len(set(art.getdata()))} colours")
    for name, cells in (("crystal", gem_cells), ("hood opening", void_cells)):
        if cells:
            xs = [c[0] for c in cells]
            ys = [c[1] for c in cells]
            print(f"{name}: x {min(xs)}..{max(xs)}, y {min(ys)}..{max(ys)}, "
                  f"centre ({sum(xs) / len(xs):.1f}, {sum(ys) / len(ys):.1f}) art pixels")


if __name__ == "__main__":
    main()
