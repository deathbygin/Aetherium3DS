"""The shopkeeper's portrait for the Market, traced from art/merchant_source.jpg.

Crops his head and shoulders and traces them as pixel art, the same way as the Mystic
(tools/make_mystic_portrait.py):
  1. a little more contrast and colour, and a soft vignette so the stall behind him falls back;
  2. a palette of 40 colours from the crop;
  3. each pixel of the 72-wide grid takes the most common palette colour in its cell (the
     cell's centre counts double), so edges stay hard.
The result is enlarged 2x with no smoothing to gfx/ui/merchant.png (UI_ART_MERCHANT).

Usage: python tools/make_merchant_portrait.py        (Windows python: needs Pillow)
Then:  python tools/gen_ui_art.py (writes the atlas list) and make.
"""
import os
from collections import Counter

from PIL import Image, ImageEnhance

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "art", "merchant_source.jpg")
OUT = os.path.join(ROOT, "gfx", "ui", "merchant.png")

BOX = (163, 262, 403, 512)  # the portrait, in the source (72:75, like the Mystic's)
GRID_W = 72                 # art pixels across
SCALE = 2
MAIN = 48


def prep(img):
    img = ImageEnhance.Contrast(img).enhance(1.1)
    img = ImageEnhance.Color(img).enhance(1.12)
    px = img.load()
    cx, cy = img.width * 0.5, img.height * 0.42
    for y in range(img.height):
        for x in range(img.width):
            d = (((x - cx) / (img.width * 0.62)) ** 2 + ((y - cy) / (img.height * 0.7)) ** 2) ** 0.5
            f = 1.0 if d < 0.6 else max(0.6, 1.0 - (d - 0.6) * 0.9)
            r, g, b = px[x, y]
            px[x, y] = (int(r * f), int(g * f), int(b * f))
    return img


def trace():
    src = Image.open(SRC).convert("RGB")
    crop = prep(src.crop(BOX))
    pal = crop.quantize(colors=MAIN, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE).getpalette()[:MAIN * 3]
    pal += [0] * (768 - len(pal))
    palimg = Image.new("P", (1, 1))
    palimg.putpalette(pal)
    q = crop.quantize(palette=palimg, dither=Image.Dither.NONE).load()
    w = GRID_W
    h = round(w * crop.height / crop.width)
    art = Image.new("RGB", (w, h))
    cw, ch = crop.width / w, crop.height / h
    for y in range(h):
        for x in range(w):
            x0, x1, y0, y1 = int(x * cw), int((x + 1) * cw), int(y * ch), int((y + 1) * ch)
            cnt = Counter(q[i, j] for j in range(y0, y1) for i in range(x0, x1))
            for j in range((y0 + y1) // 2 - 1, (y0 + y1) // 2 + 1):
                for i in range((x0 + x1) // 2 - 1, (x0 + x1) // 2 + 1):
                    cnt[q[i, j]] += 1
            k = cnt.most_common(1)[0][0]
            art.putpixel((x, y), tuple(pal[k * 3:k * 3 + 3]))
    return art


def main():
    art = trace()
    w, h = art.size
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    art.resize((w * SCALE, h * SCALE), Image.NEAREST).save(OUT)
    print(f"{OUT}: {w}x{h} art pixels, {w * SCALE}x{h * SCALE} on screen")


if __name__ == "__main__":
    main()
