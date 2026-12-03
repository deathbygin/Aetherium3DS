"""Draws art/element_recipes.png: every element's icon, name and category, and the
pairs of elements that make it, as one sheet (in element order).

Usage: python tools/make_recipe_sheet.py        (Windows python: needs Pillow)
"""
import csv
import os

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "art", "element_recipes.png")

BG = (28, 26, 46)
ROW_A = (38, 36, 60)
ROW_B = (33, 31, 53)
HEAD_BG = (52, 48, 82)
TEXT = (236, 232, 246)
DIM = (160, 154, 186)
GOLD = (232, 190, 92)
CHIP = (24, 22, 40)

COLS = 2
ROW_H = 76
COL_W = 1262
NAME_W = 250
CHIP_W = 300
MARGIN = 20
TITLE_H = 70
HEAD_H = 34


def read(name):
    with open(os.path.join(ROOT, "data", name), newline="", encoding="utf-8") as f:
        return [{k: v.strip() for k, v in r.items()} for r in csv.DictReader(f)]


def font(name, size):
    for path in (os.path.join(r"C:\Windows\Fonts", name), name):
        try:
            return ImageFont.truetype(path, size)
        except OSError:
            pass
    return ImageFont.load_default()


def icon(eid):
    for folder in ("icons", "icons_gen"):
        p = os.path.join(ROOT, "gfx", folder, eid + ".png")
        if os.path.exists(p):
            return Image.open(p).convert("RGBA")
    raise SystemExit(f"no icon for {eid}")


def hex_rgb(h):
    h = h.lstrip("#")
    return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))


def main():
    elements = read("elements.csv")
    cats = {c["id"]: c for c in read("categories.csv")}
    names = {e["id"]: e["name"] for e in elements}
    makes = {}
    for r in read("recipes.csv"):
        makes.setdefault(r["result"], []).append((r["a"], r["b"]))

    icons = {e["id"]: icon(e["id"]) for e in elements}
    big = {k: v.resize((64, 64), Image.NEAREST) for k, v in icons.items()}

    f_title = font("segoeuib.ttf", 30)
    f_sub = font("segoeui.ttf", 16)
    f_head = font("segoeuib.ttf", 15)
    f_name = font("segoeuib.ttf", 20)
    f_cat = font("segoeui.ttf", 14)
    f_small = font("segoeui.ttf", 13)
    f_plus = font("segoeuib.ttf", 18)

    per_col = (len(elements) + COLS - 1) // COLS
    width = MARGIN * 2 + COLS * COL_W + (COLS - 1) * MARGIN
    height = TITLE_H + HEAD_H + per_col * ROW_H + MARGIN
    sheet = Image.new("RGB", (width, height), BG)
    d = ImageDraw.Draw(sheet)

    d.text((MARGIN, 14), "Aetherium: elements and recipes", font=f_title, fill=GOLD)
    d.text((MARGIN + 470, 26), f"{len(elements)} elements, "
           f"{sum(len(v) for v in makes.values())} recipes", font=f_sub, fill=DIM)

    for c in range(COLS):
        x0 = MARGIN + c * (COL_W + MARGIN)
        y0 = TITLE_H
        d.rectangle([x0, y0, x0 + COL_W - 1, y0 + HEAD_H - 1], fill=HEAD_BG)
        d.text((x0 + 10, y0 + 8), "#", font=f_head, fill=DIM)
        d.text((x0 + 120, y0 + 8), "Element", font=f_head, fill=TEXT)
        d.text((x0 + 44 + 64 + NAME_W - 20, y0 + 8), "Made from", font=f_head, fill=TEXT)

    for i, e in enumerate(elements):
        c, r = divmod(i, per_col)
        x0 = MARGIN + c * (COL_W + MARGIN)
        y0 = TITLE_H + HEAD_H + r * ROW_H
        d.rectangle([x0, y0, x0 + COL_W - 1, y0 + ROW_H - 1], fill=ROW_A if r % 2 == 0 else ROW_B)

        d.text((x0 + 10, y0 + ROW_H // 2 - 9), str(i + 1), font=f_cat, fill=DIM)
        sheet.paste(big[e["id"]], (x0 + 40, y0 + 6), big[e["id"]])

        cat = cats[e["category"]]
        tx = x0 + 40 + 64 + 12
        d.text((tx, y0 + 14), e["name"], font=f_name, fill=TEXT)
        d.rectangle([tx, y0 + 46, tx + 10, y0 + 56], fill=hex_rgb(cat["color"]))
        d.text((tx + 16, y0 + 42), cat["name"], font=f_cat, fill=DIM)

        cx = x0 + 40 + 64 + NAME_W - 20
        pairs = makes.get(e["id"], [])
        if e["base"] == "1":
            d.text((cx + 6, y0 + ROW_H // 2 - 10), "Starting element", font=f_sub, fill=GOLD)
        elif not pairs:
            d.text((cx + 6, y0 + ROW_H // 2 - 10), "(no recipe)", font=f_sub, fill=DIM)
        for k, (a, b) in enumerate(pairs):
            px = cx + k * (CHIP_W + 8)
            d.rounded_rectangle([px, y0 + 14, px + CHIP_W, y0 + ROW_H - 14], radius=6, fill=CHIP)
            half = (CHIP_W - 24) // 2
            for j, eid in enumerate((a, b)):
                ix = px + 8 + j * (half + 24)
                sheet.paste(icons[eid], (ix, y0 + 22), icons[eid])
                label = names[eid]
                while d.textlength(label, font=f_small) > half - 36 and len(label) > 3:
                    label = label[:-2] + "\u2026" if not label.endswith("\u2026") else label[:-2] + "\u2026"
                d.text((ix + 36, y0 + 29), label, font=f_small, fill=TEXT)
            d.text((px + 8 + half + 4, y0 + 25), "+", font=f_plus, fill=GOLD)

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    sheet.save(OUT)
    print(f"wrote {OUT} ({width}x{height})")


if __name__ == "__main__":
    main()
