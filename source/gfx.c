#include "gfx.h"

#include <stdarg.h>
#include <stdio.h>

#define TEXT_BUF_GLYPHS 4096
// The system font's glyphs are about 30 px tall at scale 1.0.
#define FONT_BASE_PX 30.0f

static C2D_SpriteSheet s_icons;
static C2D_TextBuf s_textBuf;

bool gfx_init(void)
{
    // Icon index == element id (see tools/gen_elements.py).
    s_icons = C2D_SpriteSheetLoad("romfs:/gfx/element_icons.t3x");
    if (!s_icons)
        return false;

    // Pixel art: sample with nearest-neighbour so 2x scaling stays crisp
    // and neighbouring atlas entries never bleed in.
    size_t n = C2D_SpriteSheetCount(s_icons);
    for (size_t i = 0; i < n; i++) {
        C2D_Image img = C2D_SpriteSheetGetImage(s_icons, i);
        C3D_TexSetFilter(img.tex, GPU_NEAREST, GPU_NEAREST);
    }

    s_textBuf = C2D_TextBufNew(TEXT_BUF_GLYPHS);
    return s_textBuf != NULL;
}

void gfx_exit(void)
{
    if (s_textBuf)
        C2D_TextBufDelete(s_textBuf);
    if (s_icons)
        C2D_SpriteSheetFree(s_icons);
    s_textBuf = NULL;
    s_icons = NULL;
}

void gfx_begin_frame(void)
{
    C2D_TextBufClear(s_textBuf);
}

size_t gfx_icon_count(void)
{
    return s_icons ? C2D_SpriteSheetCount(s_icons) : 0;
}

void gfx_icon(size_t index, float x, float y, float scale)
{
    if (index >= gfx_icon_count())
        return;
    C2D_Image img = C2D_SpriteSheetGetImage(s_icons, index);
    // Integer positions keep texels aligned to screen pixels.
    C2D_DrawImageAt(img, (int)x, (int)y, 0.5f, NULL, scale, scale);
}

void gfx_icon_centered(size_t index, float cx, float cy, float scale)
{
    float half = ICON_SIZE * scale / 2;
    gfx_icon(index, cx - half, cy - half, scale);
}

void gfx_icon_silhouette(size_t index, float cx, float cy, float scale, u32 color)
{
    if (index >= gfx_icon_count())
        return;
    C2D_Image img = C2D_SpriteSheetGetImage(s_icons, index);
    C2D_ImageTint tint;
    C2D_PlainImageTint(&tint, color, 1.0f);
    float half = ICON_SIZE * scale / 2;
    C2D_DrawImageAt(img, (int)(cx - half), (int)(cy - half), 0.5f, &tint, scale, scale);
}

void gfx_text(float x, float y, float size, u32 color, int align, const char* fmt, ...)
{
    char str[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(str, sizeof(str), fmt, args);
    va_end(args);

    C2D_Text text;
    C2D_TextParse(&text, s_textBuf, str);
    C2D_TextOptimize(&text);
    float s = size / FONT_BASE_PX;
    C2D_DrawText(&text, C2D_WithColor | align, x, y, 0.5f, s, s, color);
}

void gfx_text_wrap(float x, float y, float size, u32 color, float width, const char* str)
{
    C2D_Text text;
    C2D_TextParse(&text, s_textBuf, str);
    C2D_TextOptimize(&text);
    float s = size / FONT_BASE_PX;
    C2D_DrawText(&text, C2D_WithColor | C2D_WordWrap, x, y, 0.5f, s, s, color, width);
}

void gfx_rect(float x, float y, float w, float h, u32 color)
{
    C2D_DrawRectSolid(x, y, 0.5f, w, h, color);
}

void gfx_vgradient(float x, float y, float w, float h, u32 top, u32 bottom)
{
    C2D_DrawRectangle(x, y, 0.5f, w, h, top, top, bottom, bottom);
}

void gfx_panel(float x, float y, float w, float h, u32 fill, u32 border)
{
    gfx_rect(x, y, w, h, border);
    gfx_rect(x + 1, y + 1, w - 2, h - 2, fill);
}
