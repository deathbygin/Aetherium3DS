#include "sprite.h"

#include <string.h>

#define RGB_(hex) (((uint32_t)(hex) << 8) | 0xFFu)

const uint32_t g_sprite_swatches[SPRITE_SWATCHES] = {
    // neutrals and earth
    RGB_(0x181222), RGB_(0x4A4458), RGB_(0x8A8498), RGB_(0xC8C4D0),
    RGB_(0xFFFFFF), RGB_(0x5A3A28), RGB_(0x8E5A34), RGB_(0xD0A06A),
    // warm
    RGB_(0x7A1E2A), RGB_(0xD23A3A), RGB_(0xF07A2A), RGB_(0xF8B030),
    RGB_(0xFCE860), RGB_(0xFFF4C0), RGB_(0xF0C8A0), RGB_(0xF09AB8),
    // greens and blues
    RGB_(0x1E5A34), RGB_(0x3A9A3A), RGB_(0x8AD048), RGB_(0x2A8A8A),
    RGB_(0x5AD0D0), RGB_(0x1E2E6A), RGB_(0x3A64D0), RGB_(0x7AB4F8),
    // violets and the rest
    RGB_(0x3A1E6A), RGB_(0x7654C4), RGB_(0xC4B0FF), RGB_(0xB03AA0),
    RGB_(0xE05A8A), RGB_(0xD8F0FF), RGB_(0x6A7A2A), RGB_(0xA04A1E),
};

void sprite_reset(SpriteCanvas* c)
{
    memset(c->px, 0, sizeof(c->px));
    c->n_undo = c->n_redo = 0;
}

static void push(uint32_t (*stack)[SPRITE_PIXELS], int* n, const uint32_t* px)
{
    if (*n == SPRITE_HISTORY) {  // drop the oldest
        memmove(stack[0], stack[1], sizeof(stack[0]) * (SPRITE_HISTORY - 1));
        (*n)--;
    }
    memcpy(stack[(*n)++], px, sizeof(stack[0]));
}

void sprite_checkpoint(SpriteCanvas* c)
{
    push(c->undo, &c->n_undo, c->px);
    c->n_redo = 0;
}

bool sprite_undo(SpriteCanvas* c)
{
    if (c->n_undo == 0)
        return false;
    push(c->redo, &c->n_redo, c->px);
    memcpy(c->px, c->undo[--c->n_undo], sizeof(c->px));
    return true;
}

bool sprite_redo(SpriteCanvas* c)
{
    if (c->n_redo == 0)
        return false;
    push(c->undo, &c->n_undo, c->px);
    memcpy(c->px, c->redo[--c->n_redo], sizeof(c->px));
    return true;
}

static bool inside(int x, int y)
{
    return x >= 0 && y >= 0 && x < SPRITE_SIZE && y < SPRITE_SIZE;
}

uint32_t sprite_get(const uint32_t* px, int x, int y)
{
    return inside(x, y) ? px[y * SPRITE_SIZE + x] : 0;
}

void sprite_plot(uint32_t* px, int x, int y, int size, uint32_t color)
{
    if (size < 1)
        size = 1;
    if (size > 3)
        size = 3;
    int x0 = size == 3 ? x - 1 : x, y0 = size == 3 ? y - 1 : y;
    for (int dy = 0; dy < size; dy++)
        for (int dx = 0; dx < size; dx++)
            if (inside(x0 + dx, y0 + dy))
                px[(y0 + dy) * SPRITE_SIZE + x0 + dx] = color;
}

void sprite_line(uint32_t* px, int x0, int y0, int x1, int y1, int size, uint32_t color)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
    int dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        sprite_plot(px, x0, y0, size, color);
        if (x0 == x1 && y0 == y1)
            break;
        int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

bool sprite_fill(uint32_t* px, int x, int y, uint32_t color)
{
    if (!inside(x, y))
        return false;
    uint32_t from = px[y * SPRITE_SIZE + x];
    if (from == color)
        return false;
    static int16_t stack[SPRITE_PIXELS];  // each pixel is pushed at most once
    int n = 0;
    px[y * SPRITE_SIZE + x] = color;
    stack[n++] = (int16_t)(y * SPRITE_SIZE + x);
    while (n > 0) {
        int i = stack[--n], cx = i % SPRITE_SIZE, cy = i / SPRITE_SIZE;
        static const int dirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (int d = 0; d < 4; d++) {
            int nx = cx + dirs[d][0], ny = cy + dirs[d][1];
            if (inside(nx, ny) && px[ny * SPRITE_SIZE + nx] == from) {
                px[ny * SPRITE_SIZE + nx] = color;
                stack[n++] = (int16_t)(ny * SPRITE_SIZE + nx);
            }
        }
    }
    return true;
}

bool sprite_blank(const uint32_t* px)
{
    for (int i = 0; i < SPRITE_PIXELS; i++)
        if (px[i] & 0xFF)
            return false;
    return true;
}

void sprite_placeholder(uint32_t* px, int seed)
{
    // A diamond gem: outline, a body in one of the violet/blue swatches, a lit facet.
    static const int bodies[] = {25, 22, 27, 19, 24};
    uint32_t body = g_sprite_swatches[bodies[(seed < 0 ? -seed : seed) % 5]];
    uint32_t light = g_sprite_swatches[26], outline = g_sprite_swatches[0];
    memset(px, 0, sizeof(uint32_t) * SPRITE_PIXELS);
    for (int y = 0; y < SPRITE_SIZE; y++)
        for (int x = 0; x < SPRITE_SIZE; x++) {
            int d = (x < 16 ? 15 - x : x - 16) + (y < 16 ? 15 - y : y - 16);  // diamond distance
            if (d > 13)
                continue;
            uint32_t c = d == 13 ? outline : body;
            if (d < 13 && x < 16 && y < 16 && d > 3 && x + y > 18)
                c = light;
            px[y * SPRITE_SIZE + x] = c;
        }
}
