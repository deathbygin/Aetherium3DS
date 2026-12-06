"""The Battlefield's creatures: art/creatures/<id>_source.jpg -> gfx/creatures/<id>.png and
gfx/creatures.t3s (creatures.t3x, drawn by gfx_creature).

The sources are pixel art on a flat magenta background. The background is keyed out (softly, so
the art's own pinkish dust and smoke stay), the magenta that bled into the edges is taken back out,
stray specks are dropped, and each picture is cropped and scaled down to fit MAX_W x MAX_H. The
alpha ends up all or nothing, like the rest of the game's pixel art.

The order is CreatureId's (source/battle.h), then EXTRA's (the ghost: GFX_GHOST). Run with Windows Python (Pillow, numpy):
    python tools/make_creature_art.py [--preview out.png]
"""
import pathlib
import sys

import numpy as np
from PIL import Image

ROOT = pathlib.Path(__file__).resolve().parent.parent
SRC = ROOT / "art" / "creatures"
OUT = ROOT / "gfx" / "creatures"
T3S = ROOT / "gfx" / "creatures.t3s"

CREATURES = ["goblin", "serpent", "skeleton", "boar", "golem", "wraith",  # = CreatureId
             "spider", "scarecrow", "mimic", "treant", "sporeling", "scorpion", "ghoul", "ratking"]
# The first six were drawn on KEY's magenta; the rest on their own shades, read off their edges
OWN_KEY = {"spider", "scarecrow", "mimic", "treant", "sporeling", "scorpion", "ghoul", "ratking"}
# Thin straw and web strands, mixed with the magenta: take more of the pink back out
LOW_SPILL = {"spider": 6.0, "scarecrow": 6.0}
# The ghoul's lantern glow is the magenta lit orange (very red, bluer than green): it goes with the
# background, and battle_ui.c draws a glow of its own round the flame. The scarecrow's straw tips,
# half straw and half magenta, go too (salmon pink otherwise)
HALO = {"ghoul": (180, 10), "scarecrow": (140, 0)}  # (red above, blue above green by): background
MAX_W, MAX_H = 300, 126   # battle_ui.c's stage (CREATURE_MAX_W/H there)
KEY = np.array([238.0, 8.0, 228.0])  # the background's magenta
# After the creatures: Corvin, the ghost of the keeper before the player (battle_ui.c's welcome,
# GFX_GHOST). Smaller, his own shade of magenta, his sparkles kept, and his alpha soft (he's a ghost).
EXTRA = {"ghost": dict(max_w=150, max_h=150, key=(219.0, 12.0, 203.0), min_speck=6, soft=True)}
BG_FROM, FG_TO = 120.0, 50.0  # magenta-ness (min(r, b) - g): background above, art below
MIN_SPECK = 40            # source pixels: smaller separate bits are dropped
SPILL = 28.0              # kept colours are allowed this much magenta-ness (pink dust has ~10)


def key_out(rgb, key=KEY, spill=None):
    """Alpha (0..1) and the colour with the background unmixed from its edges."""
    r, g, b = rgb[..., 0], rgb[..., 1], rgb[..., 2]
    m = np.minimum(r, b) - g
    alpha = np.clip((BG_FROM - m) / (BG_FROM - FG_TO), 0.0, 1.0)
    a = np.maximum(alpha, 0.25)[..., None]
    col = np.clip((rgb - (1.0 - a) * np.asarray(key)) / a, 0, 255)
    col = np.where(alpha[..., None] >= 1.0, rgb, col)
    # Despill: what's still more magenta than SPILL comes off red and blue together
    excess = np.maximum(np.minimum(col[..., 0], col[..., 2]) - col[..., 1] - (SPILL if spill is None else spill), 0)[..., None]
    col = col - excess * np.array([1.0, 0.0, 1.0])
    return alpha, col


def drop_specks(mask, min_speck=MIN_SPECK):
    """Clears connected parts of mask (4-neighbour) smaller than min_speck."""
    h, w = mask.shape
    seen = np.zeros_like(mask, dtype=bool)
    out = mask.copy()
    ys, xs = np.nonzero(mask)
    for y0, x0 in zip(ys, xs):
        if seen[y0, x0]:
            continue
        stack, part = [(y0, x0)], []
        seen[y0, x0] = True
        while stack:
            y, x = stack.pop()
            part.append((y, x))
            for ny, nx in ((y - 1, x), (y + 1, x), (y, x - 1), (y, x + 1)):
                if 0 <= ny < h and 0 <= nx < w and mask[ny, nx] and not seen[ny, nx]:
                    seen[ny, nx] = True
                    stack.append((ny, nx))
        if len(part) < min_speck:
            for y, x in part:
                out[y, x] = False
    return out


def edge_key(rgb):
    """The background's colour: the median of the picture's border pixels."""
    border = np.concatenate([rgb[0], rgb[-1], rgb[:, 0], rgb[:, -1]])
    return np.median(border, axis=0)


def make(name, max_w=MAX_W, max_h=MAX_H, key=KEY, min_speck=MIN_SPECK, soft=False):
    rgb = np.asarray(Image.open(SRC / f"{name}_source.jpg").convert("RGB")).astype(float)
    if name in OWN_KEY:
        key = edge_key(rgb)
    alpha, col = key_out(rgb, key, LOW_SPILL.get(name))
    if name in HALO:
        r, g, b = rgb[..., 0], rgb[..., 1], rgb[..., 2]
        red, over = HALO[name]
        alpha = np.where((r > red) & (b > g + over), 0.0, alpha)
    keep = drop_specks(alpha > 0.5, min_speck)
    alpha = np.where(keep | ((alpha > 0) & np.roll(keep, 1, 0)) | ((alpha > 0) & np.roll(keep, 1, 1)), alpha, 0)
    ys, xs = np.nonzero(alpha > 0.5)
    y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
    alpha, col = alpha[y0:y1, x0:x1], col[y0:y1, x0:x1]
    h, w = alpha.shape
    f = max(w / max_w, h / max_h)
    tw, th = max(1, round(w / f)), max(1, round(h / f))
    # Scale premultiplied, so the edges don't darken or pick up the cleared colour
    pre = np.dstack([col * alpha[..., None], alpha * 255]).astype(np.float32)
    chans = [np.asarray(Image.fromarray(pre[..., i], "F").resize((tw, th), Image.BOX)) for i in range(4)]
    a = chans[3] / 255.0
    solid = a >= (0.12 if soft else 0.5)
    rgbo = np.dstack([c / np.maximum(a, 1e-6) for c in chans[:3]])
    out = np.zeros((th, tw, 4), np.uint8)
    out[..., :3] = np.clip(np.round(rgbo), 0, 255).astype(np.uint8)
    # soft: in four steps (the wisps fade out); else all or nothing
    out[..., 3] = np.where(solid, np.clip(np.ceil(a * 4) / 4, 0, 1) * 255 if soft else 255, 0)
    out[~solid, :3] = 0
    return Image.fromarray(out, "RGBA")


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    pics = []
    for name in CREATURES:
        im = make(name)
        im.save(OUT / f"{name}.png")
        pics.append(im)
        print(f"{name}: {im.size[0]}x{im.size[1]}")
    for name, opts in EXTRA.items():
        im = make(name, **opts)
        im.save(OUT / f"{name}.png")
        pics.append(im)
        print(f"{name}: {im.size[0]}x{im.size[1]}")
    with open(T3S, "w", newline="\n") as f:
        f.write("--atlas -f rgba8888 -z auto\n")
        for name in CREATURES + list(EXTRA):
            f.write(f"creatures/{name}.png\n")
    if "--preview" in sys.argv:
        path = sys.argv[sys.argv.index("--preview") + 1]
        cw, ch = MAX_W + 8, MAX_H + 8
        rows = (len(pics) + 2) // 3
        sheet = Image.new("RGBA", (cw * 3, ch * rows), (40, 34, 52, 255))
        for i, im in enumerate(pics):
            x = (i % 3) * cw + (cw - im.size[0]) // 2
            y = (i // 3) * ch + ch - 4 - im.size[1]
            sheet.alpha_composite(im, (x, y))
        sheet.resize((sheet.size[0] * 2, sheet.size[1] * 2), Image.NEAREST).save(path)


if __name__ == "__main__":
    main()
