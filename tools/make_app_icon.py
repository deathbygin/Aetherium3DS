"""Builds icon.png (48x48 SMDH icon for the Homebrew Launcher) from the element icons.

Usage: python tools/make_app_icon.py
"""
import os

from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def main():
    img = Image.new("RGBA", (48, 48), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([0, 0, 47, 47], radius=8, fill=(24, 18, 34, 255))
    d.rounded_rectangle([1, 1, 46, 46], radius=7, fill=(44, 40, 76, 255))
    fire = Image.open(os.path.join(ROOT, "gfx", "icons", "fire.png")).convert("RGBA")
    water = Image.open(os.path.join(ROOT, "gfx", "icons", "water.png")).convert("RGBA")
    img.alpha_composite(water, (14, 10))
    img.alpha_composite(fire, (2, 12))
    img.save(os.path.join(ROOT, "icon.png"))
    print("wrote icon.png")


if __name__ == "__main__":
    main()
