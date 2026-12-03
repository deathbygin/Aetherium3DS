"""Builds the app's HOME menu art from the element icons:
  icon.png          48x48 SMDH icon (Homebrew Launcher and the CIA's HOME menu icon)
  cia/banner.png    256x128 HOME menu banner (CIA only)
  cia/banner.wav    the banner's jingle (CIA only; a copy of the discovery chime)

Usage: python tools/make_app_art.py     (Windows python: needs Pillow)
"""
import os
import shutil

from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUTLINE = (24, 18, 34, 255)


def icon_img(eid):
    for folder in ("icons", "icons_gen"):
        p = os.path.join(ROOT, "gfx", folder, f"{eid}.png")
        if os.path.exists(p):
            return Image.open(p).convert("RGBA")
    raise FileNotFoundError(eid)


def vgradient(w, h, top, bottom):
    img = Image.new("RGBA", (w, h))
    d = ImageDraw.Draw(img)
    for y in range(h):
        t = y / max(1, h - 1)
        d.line([(0, y), (w, y)], fill=tuple(int(a + (b - a) * t) for a, b in zip(top, bottom)) + (255,))
    return img


def glow(size, radius, color, steps=6):
    """Soft pixel glow: stacked translucent discs."""
    layer = Image.new("RGBA", size, (0, 0, 0, 0))
    d = ImageDraw.Draw(layer)
    cx, cy, r = radius
    for i in range(steps, 0, -1):
        rr = r * i / steps
        a = int(30 + 25 * (steps - i))
        d.ellipse([cx - rr, cy - rr, cx + rr, cy + rr], fill=color + (min(a, 255),))
    return layer


def make_icon():
    img = Image.new("RGBA", (48, 48), (0, 0, 0, 0))
    mask = Image.new("L", (48, 48), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, 47, 47], radius=9, fill=255)
    bg = vgradient(48, 48, (52, 46, 92), (20, 18, 38))
    img.paste(bg, (0, 0), mask)
    img.alpha_composite(glow((48, 48), (24, 26, 17), (238, 214, 150)))
    ImageDraw.Draw(img).rounded_rectangle([0, 0, 47, 47], radius=9, outline=(238, 214, 150, 255))
    img.alpha_composite(icon_img("fire"), (-1, 9))
    img.alpha_composite(icon_img("water"), (17, 9))
    img.save(os.path.join(ROOT, "icon.png"))


def make_banner():
    w, h = 256, 128
    img = vgradient(w, h, (40, 34, 70), (14, 12, 28))
    d = ImageDraw.Draw(img)
    for i, (x, y) in enumerate([(14, 12), (40, 96), (228, 18), (242, 104), (120, 10), (200, 116), (70, 30), (180, 40)]):
        s = 2 if i % 3 == 0 else 1
        d.rectangle([x, y, x + s - 1, y + s - 1], fill=(238, 230, 200, 255))
    img.alpha_composite(glow((w, h), (128, 84, 26), (238, 214, 150), steps=8))
    d = ImageDraw.Draw(img)
    d.ellipse([120, 76, 136, 92], fill=(255, 244, 214, 255))
    for eid, x in (("fire", 26), ("water", 66), ("earth", 158), ("air", 198)):
        big = icon_img(eid).resize((32, 32))
        img.alpha_composite(big, (x, 68))
    font = ImageFont.truetype(r"C:\Windows\Fonts\segoeuib.ttf", 34)
    d = ImageDraw.Draw(img)
    d.text((130, 36), "AETHERIUM", font=font, fill=(8, 6, 16, 255), anchor="mm")
    d.text((128, 34), "AETHERIUM", font=font, fill=(238, 214, 150, 255), anchor="mm")
    img.save(os.path.join(ROOT, "cia", "banner.png"))


def main():
    os.makedirs(os.path.join(ROOT, "cia"), exist_ok=True)
    make_icon()
    make_banner()
    shutil.copyfile(os.path.join(ROOT, "romfs", "audio", "discover.wav"), os.path.join(ROOT, "cia", "banner.wav"))
    print("wrote icon.png, cia/banner.png, cia/banner.wav")


if __name__ == "__main__":
    main()
