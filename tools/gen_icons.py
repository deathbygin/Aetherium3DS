"""Draws the Style A icon for every element that has no hand-made final icon.

Final icons: gfx/icons/<id>.png (hand-made or hand-touched; always win).
Drawn icons: gfx/icons_gen/<id>.png, from the designs in tools/icon_art*.py.
Every element must have one or the other: there is no letter placeholder any more.

Also writes art/icons_preview.png: every icon at 1x and 3x on the game's
workspace colour, with names, for reviewing the whole set at once.

Usage: python tools/gen_icons.py        (Windows python: needs Pillow + numpy)
"""
import csv
import os
import sys

from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from icon_art import load_all  # noqa: E402
from icon_lib import render  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FINAL = os.path.join(ROOT, "gfx", "icons")
GEN = os.path.join(ROOT, "gfx", "icons_gen")
PREVIEW = os.path.join(ROOT, "art", "icons_preview.png")
WORK_BG = (28, 26, 46)
PANEL_BG = (226, 222, 236)


def read(name):
    with open(os.path.join(ROOT, "data", name), newline="", encoding="utf-8") as f:
        return [{k: v.strip() for k, v in r.items()} for r in csv.DictReader(f)]


def preview(entries):
    """entries: [(name, image, is_final)]"""
    cols, cell_w, cell_h = 10, 132, 150
    rows = (len(entries) + cols - 1) // cols
    sheet = Image.new("RGB", (cols * cell_w, rows * cell_h), WORK_BG)
    d = ImageDraw.Draw(sheet)
    font = ImageFont.truetype(r"C:\Windows\Fonts\segoeui.ttf", 13)
    for i, (name, img, final) in enumerate(entries):
        x, y = (i % cols) * cell_w, (i // cols) * cell_h
        big = img.resize((96, 96), Image.NEAREST)
        sheet.paste(big, (x + 4, y + 6), big)
        sheet.paste(img, (x + 100, y + 6), img)               # 1x on the dark workspace
        d.rectangle([x + 98, y + 44, x + 133, y + 79], fill=PANEL_BG)
        sheet.paste(img, (x + 100, y + 46), img)              # 1x on a light panel
        d.text((x + 6, y + 106), name + (" *" if final else ""), font=font, fill=(236, 232, 245))
        d.text((x + 6, y + 124), f"#{i}", font=font, fill=(140, 136, 160))
    return sheet


def main():
    ICONS = load_all()
    os.makedirs(GEN, exist_ok=True)
    made, problems, entries = 0, [], []
    for e in read("elements.csv"):
        eid = e["id"]
        out = os.path.join(GEN, f"{eid}.png")
        final = os.path.join(FINAL, f"{eid}.png")
        if os.path.exists(final):
            if os.path.exists(out):
                os.remove(out)  # superseded by the final icon
            entries.append((e["name"], Image.open(final).convert("RGBA"), True))
            continue
        if eid not in ICONS:
            problems.append(f"{eid}: no design in tools/icon_art*.py and no gfx/icons/{eid}.png")
            continue
        img, warnings = render(ICONS[eid]())
        problems += [f"{eid}: {w}" for w in warnings]
        img.save(out)
        made += 1
        entries.append((e["name"], img, False))
    known = {e["id"] for e in read("elements.csv")}
    for stale in sorted(set(f[:-4] for f in os.listdir(GEN) if f.endswith(".png")) - known):
        os.remove(os.path.join(GEN, stale + ".png"))
    preview(entries).save(PREVIEW)
    for p in problems:
        print("problem:", p)
    print(f"gen_icons: drew {made} icons ({len(entries) - made} final); preview: {PREVIEW}")
    return 1 if any("no design" in p or "outline colour" in p for p in problems) else 0


if __name__ == "__main__":
    sys.exit(main())
