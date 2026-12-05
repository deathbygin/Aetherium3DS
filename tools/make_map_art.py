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

Each building's outline, traced by hand round its silhouette, is SHAPES below. From it the tool
writes source/map_shapes.h: the building's own pixels (a locked place is shaded over them) and the
two rings of pixels just outside it (the glow round the highlighted place), as rows of runs.

Usage: python tools/make_map_art.py [--boxes]       (Windows python: needs Pillow)
       python tools/make_map_art.py --shapes-only   (just map_shapes.h, after changing SHAPES)
Then:  python tools/gen_ui_art.py (writes the atlas list) and make.
"""
import os
import sys
from collections import Counter

from PIL import Image, ImageDraw, ImageEnhance, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "art", "map_source.jpg")
OUT = os.path.join(ROOT, "gfx", "ui", "map.png")
BOXES = os.path.join(ROOT, "art", "map_boxes.png")
SHAPES_H = os.path.join(ROOT, "source", "map_shapes.h")
GW, GH = 320, 240
MAIN = 56
# Small coloured details, in the source: (box, colours kept)
KEEP = [
    ((165, 225, 232, 318), 6),    # the tower's violet spire
    ((800, 225, 880, 285), 3),    # the Shack's lit windows and lanterns
    ((900, 500, 1110, 620), 5),   # the Scrying Pool's water and glow
    ((678, 552, 722, 572), 3),    # the market's red awning
    ((742, 562, 784, 584), 3),    # ... and its blue one
]
# The buildings as buttons, in screen pixels: x, y, w, h, then where the name's centre goes
BUILDINGS = {
    "aetherium": (25, 54, 57, 91, (53, 152)),
    "shack": (213, 43, 40, 37, (233, 88)),
    "market": (162, 145, 55, 41, (189, 192)),
    "pool": (236, 124, 68, 50, (270, 182)),
}
# Each building's silhouette as a polygon in screen pixels (pixel corners), in g_places order
SHAPES = {
    "aetherium": [  # the tower, its spire and the little roof on its right
        (50, 55), (51, 55), (53, 60), (56, 70), (59, 75), (61, 79), (63, 81), (63, 84), (62, 85),
        (63, 86), (63, 94), (60, 96), (60, 105), (64, 107), (67, 113), (67, 120), (65, 123),
        (60, 124), (60, 130), (57, 132), (45, 132), (42, 130), (42, 96), (40, 94), (40, 86),
        (39, 84), (39, 81), (41, 79), (44, 75), (46, 70), (48, 64), (50, 58)],
    "shack": [  # the house and its chimney
        (226, 49), (232, 47), (238, 46), (239, 43), (243, 43), (243, 52), (245, 55), (247, 58),
        (247, 72), (244, 76), (241, 79), (222, 79), (220, 76), (219, 72), (219, 60), (222, 55),
        (224, 51)],
    "market": [  # three stalls, the log pile and the cart
        (180, 147), (193, 147), (197, 149), (203, 148), (210, 152), (210, 160), (213, 161),
        (213, 170), (215, 172), (215, 180), (208, 182), (203, 180), (200, 184), (190, 184),
        (186, 181), (182, 184), (179, 183), (176, 180), (168, 180), (164, 177), (164, 172),
        (170, 170), (176, 170), (177, 163), (178, 152)],
    "pool": [  # the ring of standing stones round the water
        (244, 129), (248, 128), (250, 133), (256, 133), (257, 126), (262, 126), (263, 131),
        (275, 131), (276, 125), (281, 125), (282, 132), (285, 132), (286, 128), (290, 128),
        (292, 134), (295, 132), (299, 133), (300, 145), (302, 145), (302, 160), (299, 163),
        (298, 166), (292, 166), (290, 170), (285, 170), (282, 172), (278, 172), (276, 168),
        (264, 168), (262, 173), (256, 173), (255, 168), (250, 168), (245, 168), (244, 165),
        (241, 163), (240, 159), (237, 158), (237, 140), (238, 135), (241, 135), (242, 130)],
}


def prep(img):
    img = ImageEnhance.Contrast(img).enhance(1.08)
    return ImageEnhance.Color(img).enhance(1.1)


def silhouette(poly):
    """The polygon as a 320x240 mask: a pixel is in when at least half of it is covered."""
    s = 4
    big = Image.new("L", (GW * s, GH * s), 0)
    ImageDraw.Draw(big).polygon([(x * s, y * s) for x, y in poly], fill=255)
    return big.resize((GW, GH), Image.BOX).point(lambda v: 255 if v >= 128 else 0)


def runs(mask, without=None):
    """The rows of `mask` (minus `without`) as (x, y, w) runs."""
    m, o = mask.load(), without.load() if without else None
    out = []
    for y in range(GH):
        x = 0
        while x < GW:
            if m[x, y] and not (o and o[x, y]):
                x0 = x
                while x < GW and m[x, y] and not (o and o[x, y]):
                    x += 1
                out.append((x0, y, x - x0))
            else:
                x += 1
    return out


def write_shapes():
    def arr(name, rs):
        rows = ", ".join(f"{{{x}, {y}, {w}}}" for x, y, w in rs)
        return f"static const MapRun {name}[] = {{ {rows} }};\n"

    body = []
    table = []
    for i, (name, poly) in enumerate(SHAPES.items()):
        m = silhouette(poly)
        r1 = m.filter(ImageFilter.MaxFilter(3))
        r2 = r1.filter(ImageFilter.MaxFilter(3))
        parts = [runs(m), runs(r1, m), runs(r2, r1)]
        for tag, rs in zip(("BODY", "RIM1", "RIM2"), parts):
            body.append(arr(f"MAP_{tag}_{name.upper()}", rs))
        table.append("    { " + ", ".join(f"MAP_{t}_{name.upper()}" for t in ("BODY", "RIM1", "RIM2")) + ", "
                     + ", ".join(str(len(p)) for p in parts) + " },  // " + name + "\n")
    with open(SHAPES_H, "w", encoding="utf-8", newline="\n") as f:
        f.write("// The buildings on the Map: written by tools/make_map_art.py from its SHAPES. Do not edit.\n"
                "// For each place (in PlaceId order): its own pixels, then the rings 1 and 2 px outside it,\n"
                "// as runs of pixels along rows, in screen pixels.\n"
                "#pragma once\n\n"
                "typedef struct { short x, y, w; } MapRun;\n"
                "typedef struct { const MapRun *body, *rim1, *rim2; short n_body, n_rim1, n_rim2; } MapShape;\n\n")
        f.writelines(body)
        f.write("\nstatic const MapShape MAP_SHAPES[] = {\n")
        f.writelines(table)
        f.write("};\n")
    print(SHAPES_H)


def main():
    write_shapes()
    if "--shapes-only" in sys.argv:
        return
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
        for poly in SHAPES.values():
            d.polygon([(x * 3, y * 3) for x, y in poly], outline=(255, 230, 120))
        d.rectangle((120 * 3, 212 * 3, 200 * 3, 234 * 3), outline=(255, 255, 0), width=2)  # Close
        big.save(BOXES)
        print(BOXES)


if __name__ == "__main__":
    main()
