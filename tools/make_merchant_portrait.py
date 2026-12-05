"""The shopkeeper's portrait for the Market, traced from art/merchant_source.jpg.

Crops his head and shoulders and traces them as pixel art, the same way as the Mystic
(tools/make_mystic_portrait.py):
  1. a little more contrast and colour, and a soft vignette so the stall behind him falls back;
  2. a palette of 40 colours from the crop;
  3. each pixel of the 72-wide grid takes the most common palette colour in its cell (the
     cell's centre counts double), so edges stay hard.
The result is enlarged 2x with no smoothing to gfx/ui/merchant.png (UI_ART_MERCHANT).

For his small animations it also writes two patches, drawn over the portrait (market_ui.c):
  - gfx/ui/merchant_blink.png: his eyes closed (UI_ART_MERCHANT_BLINK), at BLINK_AT;
  - gfx/ui/merchant_talk.png: his mouth open (UI_ART_MERCHANT_TALK), at TALK_AT.
Their places (art pixels) are EYES and MOUTH below, found by looking at the traced portrait;
the script prints where each patch goes, for MERCHANT_* in source/market_ui.c.

Usage: python tools/make_merchant_portrait.py        (Windows python: needs Pillow)
Then:  python tools/gen_ui_art.py (writes the atlas list) and make.
"""
import os
import sys
from collections import Counter

from PIL import Image, ImageEnhance

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "art", "merchant_source.jpg")
OUT = os.path.join(ROOT, "gfx", "ui", "merchant.png")
OUT_BLINK = os.path.join(ROOT, "gfx", "ui", "merchant_blink.png")
OUT_TALK = os.path.join(ROOT, "gfx", "ui", "merchant_talk.png")

BOX = (163, 262, 403, 512)  # the portrait, in the source (72:75, like the Mystic's)
GRID_W = 72                 # art pixels across
SCALE = 2
MAIN = 48

# In art pixels (x, y, w, h): each eye behind its glasses, and his mouth in the beard.
EYES = [(29, 31, 3, 2), (39, 31, 3, 2)]
MOUTH = (34, 39, 6, 1)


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


def darker(c, f):
    return tuple(int(v * f) for v in c)


def patches(art):
    px = art.load()
    # Blink: each eye takes the colour of the lid just above it, with a dark lash line below.
    bx0 = min(x for x, _, _, _ in EYES) - 1
    by0 = min(y for _, y, _, _ in EYES) - 1
    bx1 = max(x + w for x, _, w, _ in EYES) + 1
    by1 = max(y + h for _, y, _, h in EYES) + 1
    blink = art.crop((bx0, by0, bx1, by1))
    bp = blink.load()
    for x, y, w, h in EYES:
        skin = [px[i, j] for j in range(y - 2, y + h + 2) for i in range(x - 1, x + w + 1) if sum(px[i, j]) > 330]
        lid = Counter(skin).most_common(1)[0][0] if skin else px[x, y - 1]
        for j in range(h):
            for i in range(w):
                bp[x + i - bx0, y + j - by0] = lid
        for i in range(w):
            bp[x + i - bx0, y + h - 1 - by0] = darker(lid, 0.55)
    # Talking: the mouth opens, a dark gap with a shade of lip above it.
    mx, my, mw, mh = MOUTH
    talk = art.crop((mx - 1, my - 1, mx + mw + 1, my + mh + 2))
    tp = talk.load()
    for i in range(mw):
        tp[i + 1, 1] = (38, 20, 16)
        tp[i + 1, 2] = (62, 30, 24) if 0 < i < mw - 1 else tp[i + 1, 2]
        tp[i + 1, 0] = darker(px[mx + i, my - 1], 0.8)
    return (blink, (bx0, by0)), (talk, (mx - 1, my - 1))


def main():
    art = trace()
    w, h = art.size
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    art.resize((w * SCALE, h * SCALE), Image.NEAREST).save(OUT)
    print(f"{OUT}: {w}x{h} art pixels, {w * SCALE}x{h * SCALE} on screen")
    if "--grid" in sys.argv:  # a big copy with a grid, to find EYES and MOUTH
        from PIL import ImageDraw
        g = art.resize((w * 12, h * 12), Image.NEAREST)
        d = ImageDraw.Draw(g)
        for x in range(0, w, 1):
            d.line((x * 12, 0, x * 12, g.height), fill=(255, 0, 255) if x % 5 == 0 else (90, 90, 90))
        for y in range(0, h, 1):
            d.line((0, y * 12, g.width, y * 12), fill=(255, 0, 255) if y % 5 == 0 else (90, 90, 90))
        g.save(sys.argv[sys.argv.index("--grid") + 1])
    for (img, (x, y)), path in zip(patches(art), (OUT_BLINK, OUT_TALK)):
        img.resize((img.width * SCALE, img.height * SCALE), Image.NEAREST).save(path)
        print(f"{path}: at art ({x}, {y}), {img.width}x{img.height}")


if __name__ == "__main__":
    main()
