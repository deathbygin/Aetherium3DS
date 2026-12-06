#pragma once
// Shared drawing helpers: sprite sheet, text and simple shapes.
#include <citro2d.h>
#include <stdbool.h>

#include "layout.h"

#define RGBA(r, g, b, a) C2D_Color32((r), (g), (b), (a))
#define RGB(r, g, b)     C2D_Color32((r), (g), (b), 0xFF)

// Text alignment flags for gfx_text
#define TEXT_LEFT   0
#define TEXT_CENTER C2D_AlignCenter
#define TEXT_RIGHT  C2D_AlignRight

bool gfx_init(void);
void gfx_exit(void);

// Call once per frame before drawing any text.
void gfx_begin_frame(void);

// Outline the built-in element icons in white instead of the usual dark ink (the Icon outline setting).
// Woven elements keep the colours the player drew them in.
void gfx_set_icon_outline(bool white);

// Built-in icons only; woven elements (ids from ELEMENT_COUNT) draw from their own texture.
size_t gfx_icon_count(void);
// Sets woven element i's 32x32 sprite (pixels 0xRRGGBBAA, row by row).
void gfx_woven_set(int i, const uint32_t* px);
// Draws icon `index` with its top-left at (x, y), scaled by an integer factor.
void gfx_icon(size_t index, float x, float y, float scale);
// Draws icon `index` centred on (cx, cy).
void gfx_icon_centered(size_t index, float cx, float cy, float scale);
// Same, as a flat silhouette in `color` (for undiscovered elements).
void gfx_icon_silhouette(size_t index, float cx, float cy, float scale, u32 color);
// Same, faded to alpha (0..1).
void gfx_icon_fade(size_t index, float cx, float cy, float scale, float alpha);

// printf-style text in the pixel font. `size` is in pixels (the line box's height); above 16
// the font is drawn at 2x, above 28 at 3x.
void gfx_text(float x, float y, float size, u32 color, int align, const char* fmt, ...)
    __attribute__((format(printf, 6, 7)));

// Left-aligned text wrapped at word boundaries to `width` pixels.
void gfx_text_wrap(float x, float y, float size, u32 color, float width, const char* str);

// 0xRRGGBB -> citro2d colour
static inline u32 gfx_rgb24(u32 rgb)
{
    return C2D_Color32((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, 0xFF);
}

void gfx_rect(float x, float y, float w, float h, u32 color);
void gfx_vgradient(float x, float y, float w, float h, u32 top, u32 bottom);
// Rounded rectangle (radius r, pixel-exact corners), filled or as a t px outline.
void gfx_rrect(float x, float y, float w, float h, float r, u32 color);
void gfx_rrect_line(float x, float y, float w, float h, float r, float t, u32 color);
void gfx_circle(float cx, float cy, float r, u32 color);
void gfx_triangle(float x0, float y0, float x1, float y1, float x2, float y2, u32 color);
// Static UI art from ui_art.t3x (UI_ART_* in ui.h), drawn 1:1 with its top-left at (x, y).
void gfx_art(int index, float x, float y);
// The same, faded to alpha (0..1).
void gfx_art_fade(int index, float x, float y, float alpha);
// The part (sx, sy, w, h) of an art image, drawn with its top-left at (x, y).
void gfx_art_part(int index, float sx, float sy, float w, float h, float x, float y);
// Creature `index` (CreatureId; creatures.t3x) centred on cx and standing on `bottom`, scaled
// by sx, sy (a flinch squashes it), faded to alpha and mixed flash_amt (0..1) towards `flash`.
void gfx_creature(int index, float cx, float bottom, float sx, float sy, float alpha, u32 flash, float flash_amt);
// Its picture's size, or 0 x 0.
void gfx_creature_size(int index, int* w, int* h);
// Title logo `index` (logo.t3x, tools/gen_logo.py), centred on cx with its top at y.
// Returns its height.
float gfx_logo(int index, float cx, float y);
// Width in pixels of a single line of text at `size`.
float gfx_text_width(float size, const char* str);
