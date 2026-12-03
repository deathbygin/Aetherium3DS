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

size_t gfx_icon_count(void);
// Draws icon `index` with its top-left at (x, y), scaled by an integer factor.
void gfx_icon(size_t index, float x, float y, float scale);
// Draws icon `index` centred on (cx, cy).
void gfx_icon_centered(size_t index, float cx, float cy, float scale);
// Same, as a flat silhouette in `color` (for undiscovered elements).
void gfx_icon_silhouette(size_t index, float cx, float cy, float scale, u32 color);

// printf-style text. `size` is in pixels (approximate line height).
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
// Filled panel with a 1 px border.
void gfx_panel(float x, float y, float w, float h, u32 fill, u32 border);
