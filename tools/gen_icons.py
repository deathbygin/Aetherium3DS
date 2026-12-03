"""Generates Style A placeholder icons for every element that has no final icon.

A final icon is gfx/icons/<id>.png (hand-made or hand-touched). Every other element
gets gfx/icons_gen/<id>.png: an orb in its category colour with the name's first
letter, shaded and outlined to the Style A rules so the game always has complete art.
Shape-based drafts per element replace these later (Milestone 7).

Usage: python tools/gen_icons.py [--force]
  --force  regenerate placeholders that already exist
Needs Pillow + numpy (Windows python), not run by `make`.
"""
import csv
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFont

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from art_explore import clean_isolated, lighting, outline_pixels, ramp, rasterize  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FINAL = os.path.join(ROOT, "gfx", "icons")
GEN = os.path.join(ROOT, "gfx", "icons_gen")
OUTLINE = (24, 18, 34, 255)
FONT = ImageFont.truetype(r"C:\Windows\Fonts\segoeuib.ttf", 16)


def read(name):
    with open(os.path.join(ROOT, "data", name), newline="", encoding="utf-8") as f:
        return [{k: v.strip() for k, v in r.items()} for r in csv.DictReader(f)]


def letter_mask(ch):
    img = Image.new("L", (32, 32), 0)
    d = ImageDraw.Draw(img)
    d.fontmode = "1"
    d.text((16, 16), ch, font=FONT, fill=255, anchor="mm")
    return np.array(img) > 0


def placeholder(name, color):
    orb = rasterize([("ellipse", (4.5, 4.5, 27.5, 27.5))], 32, 1.0)
    own = np.where(orb, 0, -1)
    d = lighting(orb, 2.2)
    tone = np.where(d > 0.62, 1, np.where(d < -0.10, -1, 0))
    tone = clean_isolated(tone, own)
    rp = ramp(color)

    rgba = np.zeros((32, 32, 4), np.uint8)
    for y, x in zip(*np.nonzero(orb)):
        rgba[y, x] = (*rp[int(tone[y, x])], 255)
    for y, x in zip(*np.nonzero(outline_pixels(orb))):
        rgba[y, x] = OUTLINE

    letter = letter_mask(name[0].upper()) & orb
    shadow = np.zeros_like(letter)
    shadow[1:, 1:] = letter[:-1, :-1]
    for y, x in zip(*np.nonzero(shadow & ~letter & orb)):
        rgba[y, x] = (*rp[-2], 255)
    for y, x in zip(*np.nonzero(letter)):
        rgba[y, x] = (*rp[2], 255)
    return Image.fromarray(rgba, "RGBA")


def main():
    force = "--force" in sys.argv[1:]
    cats = {c["id"]: c["color"] for c in read("categories.csv")}
    os.makedirs(GEN, exist_ok=True)
    made, removed = [], []
    for e in read("elements.csv"):
        out = os.path.join(GEN, f"{e['id']}.png")
        if os.path.exists(os.path.join(FINAL, f"{e['id']}.png")):
            if os.path.exists(out):  # a final icon now exists: drop the stale draft
                os.remove(out)
                removed.append(e["id"])
            continue
        if os.path.exists(out) and not force:
            continue
        placeholder(e["name"], cats[e["category"]]).save(out)
        made.append(e["id"])
    print(f"gen_icons: generated {len(made)}" + (f" ({', '.join(made)})" if made else "")
          + (f"; removed {len(removed)} superseded" if removed else ""))


if __name__ == "__main__":
    main()
