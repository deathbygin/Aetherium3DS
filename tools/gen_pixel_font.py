"""Builds the game's pixel font (an original design) for small text.

Glyphs are 7 px caps, 5 px x-height and 2 px descenders, drawn here by hand, with 2 rows of
headroom above the caps for the accents of capitals (À, É, Ñ ...).
The game draws text of size 16 and below with it at 1:1, and element names at 2x (source/gfx.c).

Writes:
  gfx/font_px.png   256x128 atlas of 8x12 cells, white on clear
  gfx/font_px.t3s   tex3ds script for it
  source/pxfont_glyphs.h  glyph widths and the code point table
  source/pxfont_bits.h    every glyph as a bitmap (text drawn into the shared PNG card)
  art/font_px_preview.png  the atlas at 4x, for review

Usage: python tools/gen_pixel_font.py        (Windows python: needs Pillow)
"""
import os
import unicodedata

from PIL import Image

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CELL_W, CELL_H, COLS = 8, 12, 32
HEAD = 2     # rows above the caps, for capitals' accents
GLYPH_H = 9  # 7 cap rows + 2 descender rows
ROWS = HEAD + GLYPH_H

G = {}
H = {}  # headroom rows (accents over capitals)


def g(ch, *rows):
    G[ch] = list(rows)


def mirror(src, dst):
    G[dst] = [r[::-1] for r in G[src]]


# --- capitals ---------------------------------------------------------------
g("A", ".###.", "#...#", "#...#", "#####", "#...#", "#...#", "#...#")
g("B", "####.", "#...#", "#...#", "####.", "#...#", "#...#", "####.")
g("C", ".###.", "#...#", "#....", "#....", "#....", "#...#", ".###.")
g("D", "####.", "#...#", "#...#", "#...#", "#...#", "#...#", "####.")
g("E", "#####", "#....", "#....", "####.", "#....", "#....", "#####")
g("F", "#####", "#....", "#....", "####.", "#....", "#....", "#....")
g("G", ".###.", "#...#", "#....", "#.###", "#...#", "#...#", ".####")
g("H", "#...#", "#...#", "#...#", "#####", "#...#", "#...#", "#...#")
g("I", "###", ".#.", ".#.", ".#.", ".#.", ".#.", "###")
g("J", "..###", "...#.", "...#.", "...#.", "#..#.", "#..#.", ".##..")
g("K", "#...#", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "#...#")
g("L", "#....", "#....", "#....", "#....", "#....", "#....", "#####")
g("M", "#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#")
g("N", "#...#", "#...#", "##..#", "#.#.#", "#..##", "#...#", "#...#")
g("O", ".###.", "#...#", "#...#", "#...#", "#...#", "#...#", ".###.")
g("P", "####.", "#...#", "#...#", "####.", "#....", "#....", "#....")
g("Q", ".###.", "#...#", "#...#", "#...#", "#.#.#", "#..#.", ".##.#")
g("R", "####.", "#...#", "#...#", "####.", "#.#..", "#..#.", "#...#")
g("S", ".####", "#....", "#....", ".###.", "....#", "....#", "####.")
g("T", "#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#..")
g("U", "#...#", "#...#", "#...#", "#...#", "#...#", "#...#", ".###.")
g("V", "#...#", "#...#", "#...#", "#...#", "#...#", ".#.#.", "..#..")
g("W", "#...#", "#...#", "#...#", "#.#.#", "#.#.#", "#.#.#", ".#.#.")
g("X", "#...#", "#...#", ".#.#.", "..#..", ".#.#.", "#...#", "#...#")
g("Y", "#...#", "#...#", ".#.#.", "..#..", "..#..", "..#..", "..#..")
g("Z", "#####", "....#", "...#.", "..#..", ".#...", "#....", "#####")

# --- lower case -------------------------------------------------------------
g("a", ".....", ".....", ".###.", "....#", ".####", "#...#", ".####")
g("b", "#....", "#....", "####.", "#...#", "#...#", "#...#", "####.")
g("c", "....", "....", ".###", "#...", "#...", "#...", ".###")
g("d", "....#", "....#", ".####", "#...#", "#...#", "#...#", ".####")
g("e", ".....", ".....", ".###.", "#...#", "#####", "#....", ".###.")
g("f", "..##", ".#..", "####", ".#..", ".#..", ".#..", ".#..")
g("g", ".....", ".....", ".####", "#...#", "#...#", "#...#", ".####", "....#", ".###.")
g("h", "#....", "#....", "####.", "#...#", "#...#", "#...#", "#...#")
g("i", "#", ".", "#", "#", "#", "#", "#")
g("j", "..#", "...", "..#", "..#", "..#", "..#", "..#", "#.#", ".#.")
g("k", "#...", "#...", "#..#", "#.#.", "##..", "#.#.", "#..#")
g("l", "#.", "#.", "#.", "#.", "#.", "#.", ".#")
g("m", ".....", ".....", "##.#.", "#.#.#", "#.#.#", "#.#.#", "#.#.#")
g("n", ".....", ".....", "####.", "#...#", "#...#", "#...#", "#...#")
g("o", ".....", ".....", ".###.", "#...#", "#...#", "#...#", ".###.")
g("p", ".....", ".....", "####.", "#...#", "#...#", "#...#", "####.", "#....", "#....")
g("q", ".....", ".....", ".####", "#...#", "#...#", "#...#", ".####", "....#", "....#")
g("r", "....", "....", "#.##", "##..", "#...", "#...", "#...")
g("s", "....", "....", ".###", "#...", ".##.", "...#", "###.")
g("t", ".#..", ".#..", "####", ".#..", ".#..", ".#..", "..##")
g("u", ".....", ".....", "#...#", "#...#", "#...#", "#...#", ".####")
g("v", ".....", ".....", "#...#", "#...#", "#...#", ".#.#.", "..#..")
g("w", ".....", ".....", "#...#", "#...#", "#.#.#", "#.#.#", ".#.#.")
g("x", ".....", ".....", "#...#", ".#.#.", "..#..", ".#.#.", "#...#")
g("y", ".....", ".....", "#...#", "#...#", "#...#", "#...#", ".####", "....#", ".###.")
g("z", ".....", ".....", "#####", "...#.", "..#..", ".#...", "#####")

# --- digits -----------------------------------------------------------------
g("0", ".##.", "#..#", "#..#", "#..#", "#..#", "#..#", ".##.")
g("1", ".#.", "##.", ".#.", ".#.", ".#.", ".#.", "###")
g("2", ".##.", "#..#", "...#", "..#.", ".#..", "#...", "####")
g("3", "###.", "...#", "...#", ".##.", "...#", "...#", "###.")
g("4", "#..#", "#..#", "#..#", "####", "...#", "...#", "...#")
g("5", "####", "#...", "#...", "###.", "...#", "...#", "###.")
g("6", ".##.", "#...", "#...", "###.", "#..#", "#..#", ".##.")
g("7", "####", "...#", "...#", "..#.", "..#.", ".#..", ".#..")
g("8", ".##.", "#..#", "#..#", ".##.", "#..#", "#..#", ".##.")
g("9", ".##.", "#..#", "#..#", ".###", "...#", "...#", ".##.")

# --- punctuation ------------------------------------------------------------
g(" ", "...")
g("!", "#", "#", "#", "#", "#", ".", "#")
g('"', "#.#", "#.#")
g("#", ".....", ".#.#.", "#####", ".#.#.", "#####", ".#.#.")
g("$", "..#..", ".####", "#.#..", ".###.", "..#.#", "####.", "..#..")
g("%", "##..#", "##.#.", "...#.", "..#..", ".#...", ".#.##", "#..##")
g("&", ".##..", "#..#.", "#.#..", ".#...", "#.#.#", "#..#.", ".##.#")
g("'", "#", "#")
g("(", ".#", "#.", "#.", "#.", "#.", "#.", ".#")
mirror("(", ")")
g("*", "...", "#.#", ".#.", "#.#")
g("+", ".....", "..#..", "..#..", "#####", "..#..", "..#..")
g(",", "..", "..", "..", "..", "..", ".#", ".#", "#.")
g("-", "...", "...", "...", "###")
g(".", ".", ".", ".", ".", ".", ".", "#")
g("/", "..#", "..#", ".#.", ".#.", ".#.", "#..", "#..")
mirror("/", "\\")
g(":", ".", ".", "#", ".", ".", ".", "#")
g(";", "..", "..", ".#", "..", "..", ".#", ".#", "#.")
g("<", "...", "..#", ".#.", "#..", ".#.", "..#")
mirror("<", ">")
g("=", "....", "....", "####", "....", "####")
g("?", ".##.", "#..#", "...#", "..#.", ".#..", "....", ".#..")
g("@", ".###.", "#...#", "#.###", "#.#.#", "#.###", "#....", ".###.")
g("[", "##", "#.", "#.", "#.", "#.", "#.", "##")
mirror("[", "]")
g("^", ".#.", "#.#")
g("_", "....", "....", "....", "....", "....", "....", "....", "####")
g("`", "#.", ".#")
g("{", ".##", ".#.", ".#.", "#..", ".#.", ".#.", ".##")
mirror("{", "}")
g("|", "#", "#", "#", "#", "#", "#", "#")
g("~", "....", "....", ".#.#", "#.#.")
g("‹", "...", "...", "..#", ".#.", "#..", ".#.", "..#")  # single guillemets
mirror("‹", "›")
g("…", ".....", ".....", ".....", ".....", ".....", ".....", "#.#.#")  # ellipsis
g("×", "...", "...", "#.#", ".#.", "#.#")  # multiplication sign

# --- accented letters ------------------------------------------------------------------------
# Marks, two rows, by the width of the letter they sit on. Over capitals they go in the headroom;
# over lower case in the two rows above the x-height.
MARKS = {
    "grave":  {5: [".#...", "..#.."], 4: [".#..", "..#."], 3: ["#..", ".#."]},
    "acute":  {5: ["...#.", "..#.."], 4: ["..#.", ".#.."], 3: ["..#", ".#."]},
    "circ":   {5: ["..#..", ".#.#."], 4: [".##.", "#..#"], 3: [".#.", "#.#"]},
    "diaer":  {5: [".#.#.", "....."], 4: ["#..#", "...."], 3: ["#.#", "..."]},
    "tilde":  {5: [".##.#", "#.##."], 4: [".#.#", "#.#."]},
    "ring":   {5: ["..#..", ".#.#."]},  # closes onto the letter's round top
}
ACCENTS = {"grave": "ÀÈÌÒÙàèìòù", "acute": "ÁÉÍÓÚÝáéíóúý", "circ": "ÂÊÎÔÛâêîôû",
           "diaer": "ÄËÏÖÜäëïöüÿ", "tilde": "ÃÑÕãñõ", "ring": "Åå"}
BASE = {}
for name, chars in ACCENTS.items():
    for ch in chars:
        BASE[ch] = (unicodedata.normalize("NFD", ch)[0], name)

DOTLESS_I = [".#.", ".#.", ".#.", ".#.", ".#."]  # i without its dot, 3 wide to carry a mark


def accent(ch):
    base, mark = BASE[ch]
    if base == "i":
        body = ["...", "..."] + DOTLESS_I
    else:
        body = list(G[base])
    w = max(len(r) for r in body)
    m = MARKS[mark][w]
    if base.isupper():
        G[ch] = body
        H[ch] = m
    else:
        assert all(c == "." for r in body[:2] for c in r), ch  # room above the x-height
        blank = "." * w
        if mark == "ring":    # closes onto the round top of the a
            G[ch] = m + body[2:]
        elif mark == "diaer":  # one row of dots, a row clear of the letter
            G[ch] = [m[0], blank] + body[2:]
        else:                 # raised one row into the headroom, a row clear of the letter
            H[ch] = [m[0]]
            G[ch] = [m[1], blank] + body[2:]


for ch in BASE:
    accent(ch)
G["Ç"] = G["C"] + ["..#..", ".##.."]  # cedilla
G["ç"] = G["c"] + [".#..", "##.."]
g("ß", ".##..", "#..#.", "#..#.", "#.##.", "#...#", "#...#", "#.##.")
g("Æ", ".#####", "#.#...", "#.#...", "#####.", "#.#...", "#.#...", "#.####")
g("æ", ".......", ".......", ".##.##.", "...#..#", ".######", "#..#...", ".##.###")
g("Ø", ".###.", "#..##", "#.#.#", "#.#.#", "#.#.#", "##..#", ".###.")
g("ø", ".....", ".....", ".###.", "#..##", "#.#.#", "##..#", ".###.")
g("Œ", ".#####", "#.#...", "#.#...", "#.###.", "#.#...", "#.#...", ".#####")
g("œ", "......", "......", ".#.##.", "#.#..#", "#.####", "#.#...", ".#.###")
g("¡", ".", ".", "#", ".", "#", "#", "#", "#", "#")  # hang below the line, as Spanish sets them
g("¿", "....", "....", "..#.", "....", "..#.", ".#..", "#...", "#..#", ".##.")

ACCENTED = sorted(BASE) + ["Ç", "ç", "ß", "Æ", "æ", "Ø", "ø", "Œ", "œ", "¡", "¿"]
CHARS = [chr(c) for c in range(32, 127)] + ["‹", "›", "…", "×"] + ACCENTED


def bitmap(ch):
    """The glyph's width and its ROWS rows of pixels: HEAD rows of headroom, then the glyph."""
    head = H.get(ch, [])
    rows = G[ch]
    w = max(len(r) for r in rows + head)
    bits = [[False] * w for _ in range(HEAD - len(head))]
    bits += [[c == "#" for c in r.ljust(w, ".")] for r in head + rows]
    bits += [[False] * w for _ in range(ROWS - len(bits))]
    return w, bits


def main():
    missing = [c for c in CHARS if c not in G]
    assert not missing, missing
    for c, rows in G.items():
        assert len(rows) <= GLYPH_H, c
        assert all(set(r) <= {"#", "."} for r in rows), c

    assert len(CHARS) <= COLS * (128 // CELL_H)
    assert len(set(CHARS)) == len(CHARS)
    img = Image.new("RGBA", (256, 128), (0, 0, 0, 0))
    px = img.load()
    widths = []
    for i, ch in enumerate(CHARS):
        w, bits = bitmap(ch)
        assert w <= CELL_W
        widths.append(w)
        ox = (i % COLS) * CELL_W
        oy = (i // COLS) * CELL_H
        for y, row in enumerate(bits):
            for x, on in enumerate(row):
                if on:
                    px[ox + x, oy + y] = (255, 255, 255, 255)
    img.save(os.path.join(ROOT, "gfx", "font_px.png"))
    with open(os.path.join(ROOT, "gfx", "font_px.t3s"), "w", newline="\n") as f:
        f.write("-f rgba8888 -z auto\nfont_px.png\n")

    def arr(ws):
        return ", ".join(str(w) for w in ws)

    extra = ", ".join(f"0x{ord(c):04X}" for c in CHARS[95:])
    with open(os.path.join(ROOT, "source", "pxfont_glyphs.h"), "w", newline="\n") as f:
        f.write(f"""#pragma once
// Generated by tools/gen_pixel_font.py: do not edit.
// Glyph i sits in the {CELL_W}x{CELL_H} cell (i % {COLS}, i / {COLS}) of font_px.png: FONT_PX_HEAD rows of
// headroom (accents over capitals), then the cap top. Glyphs 0..94 are ASCII 32..126; then the
// extra code points below.

#define FONT_PX_CELL_W  {CELL_W}
#define FONT_PX_CELL_H  {CELL_H}
#define FONT_PX_COLS    {COLS}
#define FONT_PX_HEAD    {HEAD}
#define FONT_PX_GLYPH_H {GLYPH_H}  // from the cap top
#define FONT_PX_ROWS    {ROWS}  // headroom + glyph
#define FONT_PX_ASCENT  7  // cap height; rows 7-8 are descenders
#define FONT_PX_COUNT   {len(CHARS)}

static const unsigned FONT_PX_EXTRA[] = {{ {extra} }};
static const unsigned char FONT_PX_W[FONT_PX_COUNT] = {{ {arr(widths)} }};

// Decodes one UTF-8 character at *s into a glyph index, advancing *s. Characters the font
// doesn't have come back as '?'.
static inline int font_px_next(const char** s)
{{
    const unsigned char* p = (const unsigned char*)*s;
    unsigned cp = *p++;
    if (cp >= 0xF0 && p[0] && p[1] && p[2]) {{
        cp = '?';
        p += 3;
    }} else if (cp >= 0xE0 && p[0] && p[1]) {{
        cp = ((cp & 0x0F) << 12) | ((p[0] & 0x3F) << 6) | (p[1] & 0x3F);
        p += 2;
    }} else if (cp >= 0xC0 && p[0]) {{
        cp = ((cp & 0x1F) << 6) | (p[0] & 0x3F);
        p += 1;
    }}
    *s = (const char*)p;
    if (cp >= 32 && cp < 127)
        return (int)cp - 32;
    for (int i = 0; i < (int)(sizeof(FONT_PX_EXTRA) / sizeof(FONT_PX_EXTRA[0])); i++)
        if (FONT_PX_EXTRA[i] == cp)
            return 95 + i;
    return '?' - 32;
}}
""")
    # Every glyph as row bitmaps (bit 7 = leftmost pixel) for code that draws text without the GPU
    rows = []
    for ch in CHARS:
        w, bits = bitmap(ch)
        rows.append("{ " + ", ".join(str(sum(128 >> x for x, on in enumerate(r) if on)) for r in bits) + " }")
    with open(os.path.join(ROOT, "source", "pxfont_bits.h"), "w", newline=chr(10)) as f:
        f.write(f"""#pragma once
// Generated by tools/gen_pixel_font.py: do not edit.
// The pixel font's glyphs (indices as in pxfont_glyphs.h) as bitmaps: {ROWS} rows each (headroom,
// then the glyph), bit 7 = leftmost pixel. For text drawn without the GPU (the shared element's
// PNG card, share_qr.c). Widths: FONT_PX_W.
#include "pxfont_glyphs.h"

#define FONT_PX_BITS_H {ROWS}

static const unsigned char FONT_PX_BITS[FONT_PX_COUNT][{ROWS}] = {{
    {(","+chr(10)+"    ").join(rows)}
}};
""")
    bg = Image.new("RGBA", img.size, (28, 26, 46, 255))
    big = Image.alpha_composite(bg, img).resize((1024, 512), Image.NEAREST)
    big.save(os.path.join(ROOT, "art", "font_px_preview.png"))
    print("ok", len(CHARS), "glyphs")


if __name__ == "__main__":
    main()
