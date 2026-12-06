// A spell's flight and burst: see spell_fx.h.
#include "spell_fx.h"

#include <citro2d.h>
#include <math.h>
#include <stdlib.h>

#include "gfx.h"
#include "layout.h"

#define TAU        6.2831853f
#define MAX_PARTS  220
#define RISE_TIME  0.42f   // the icons rise and meet
#define FUSE_TIME  0.14f   // they melt into the orb
#define FUSE_X     200.0f
#define FUSE_Y     214.0f
#define GRAVITY    260.0f

typedef enum {
    P_SPARK,    // a dot (trails, sparks)
    P_FLAME,    // a flickering tongue that rises
    P_DROP,     // a droplet under gravity
    P_ROCK,     // a tumbling chunk under gravity
    P_SWIRL,    // a dot circling out from the centre
    P_SHARD,    // a thin spike flying outwards
    P_LEAF,     // a swaying leaf
    P_STAR,     // a twinkling four-point star
    P_BOLT,     // a lightning zigzag from the sky
    P_CLAW,     // one slash of three
    P_RING,     // a dot on a widening ring
} PartKind;

typedef struct {
    PartKind kind;
    float x, y, vx, vy;
    float t, life;
    float size, rot, spin;
    float cx, cy;  // swirl and ring centre; bolt and claw: the far end
    u32 rgb;
    unsigned seed;
} Part;

static Part s_parts[MAX_PARTS];
static int s_count;
static bool s_flying;
static float s_t;
static ElementId s_a, s_b;
static int s_cat_a, s_cat_b;
static float s_tx, s_ty;
static float s_emit;  // trail particles owed

static float frand(float lo, float hi)
{
    return lo + (hi - lo) * (float)rand() / (float)RAND_MAX;
}

static u32 with_a(u32 rgb24, float a)
{
    if (a < 0)
        a = 0;
    if (a > 1)
        a = 1;
    return C2D_Color32((rgb24 >> 16) & 0xFF, (rgb24 >> 8) & 0xFF, rgb24 & 0xFF, (u8)(255 * a));
}

static u32 mix24(u32 a, u32 b, float t)
{
    int r = (int)(((a >> 16) & 0xFF) * (1 - t) + ((b >> 16) & 0xFF) * t);
    int g = (int)(((a >> 8) & 0xFF) * (1 - t) + ((b >> 8) & 0xFF) * t);
    int bl = (int)((a & 0xFF) * (1 - t) + (b & 0xFF) * t);
    return (u32)(r << 16 | g << 8 | bl);
}

static Part* add(PartKind k, float x, float y, float life, u32 rgb)
{
    if (s_count >= MAX_PARTS)
        return NULL;
    Part* p = &s_parts[s_count++];
    *p = (Part){ .kind = k, .x = x, .y = y, .life = life, .rgb = rgb, .size = 2, .seed = (unsigned)rand() };
    return p;
}

void spell_fx_clear(void)
{
    s_count = 0;
    s_flying = false;
}

void spell_fx_start(const GameState* g, ElementId a, ElementId b, float tx, float ty)
{
    s_a = a;
    s_b = b;
    s_cat_a = game_element_category(g, a);
    s_cat_b = game_element_category(g, b);
    s_tx = tx;
    s_ty = ty;
    s_t = 0;
    s_emit = 0;
    s_flying = true;
}

bool spell_fx_flying(void)
{
    return s_flying;
}

// --- The bursts, by category ------------------------------------------------------------------
static void burst_category(int cat, float x, float y, float big)
{
    int n;
    switch (cat) {
    case CAT_FIRE:
        n = (int)(16 * big);
        for (int i = 0; i < n; i++) {
            Part* p = add(P_FLAME, x + frand(-26, 26) * big, y + frand(-10, 24), frand(0.5f, 0.9f),
                          i % 3 ? 0xFF8A1E : 0xFFD23C);
            if (p) {
                p->vx = frand(-20, 20);
                p->vy = frand(-110, -50);
                p->size = frand(5, 9) * (big > 1 ? 1.25f : 1);
            }
        }
        break;
    case CAT_WATER:
        n = (int)(18 * big);
        for (int i = 0; i < n; i++) {
            float a = frand(0, TAU), v = frand(60, 150) * big;
            Part* p = add(P_DROP, x, y, frand(0.6f, 0.9f), i % 2 ? 0x4FA8F0 : 0xA8DCFF);
            if (p) {
                p->vx = cosf(a) * v;
                p->vy = sinf(a) * v - 70;
                p->size = frand(2, 3.5f);
            }
        }
        break;
    case CAT_EARTH:
        n = (int)(12 * big);
        for (int i = 0; i < n; i++) {
            float a = frand(-TAU / 2, 0), v = frand(70, 160) * big;
            Part* p = add(P_ROCK, x + frand(-8, 8), y + frand(-8, 8), frand(0.7f, 1.0f), i % 2 ? 0x8A6A48 : 0x5E4A36);
            if (p) {
                p->vx = cosf(a) * v;
                p->vy = sinf(a) * v;
                p->size = frand(3, 6) * (big > 1 ? 1.3f : 1);
                p->spin = frand(-8, 8);
            }
        }
        break;
    case CAT_AIR:
        n = (int)(3 * big);
        for (int r = 0; r < n; r++)
            for (int i = 0; i < 9; i++) {
                Part* p = add(P_SWIRL, x, y, 0.8f, 0xDDF2F4);
                if (p) {
                    p->cx = x;
                    p->cy = y;
                    p->rot = i * TAU / 9 + r * 0.7f;
                    p->spin = (r % 2 ? -1 : 1) * frand(6, 8);
                    p->vx = 50 + 18 * r;  // how fast it widens
                    p->size = 2;
                }
            }
        break;
    case CAT_WEATHER:
        n = big > 1 ? 3 : 2;
        for (int i = 0; i < n; i++) {
            Part* p = add(P_BOLT, x + frand(-60, 60), 34, 0.38f, 0xFFF6B0);
            if (p) {
                p->cx = x + frand(-10, 10);
                p->cy = y;
                p->size = big > 1 ? 3 : 2;
            }
        }
        for (int i = 0; i < 8; i++) {
            Part* p = add(P_SPARK, x, y, frand(0.2f, 0.4f), 0xFFF6B0);
            if (p) {
                float a = frand(0, TAU);
                p->vx = cosf(a) * 140;
                p->vy = sinf(a) * 140;
            }
        }
        break;
    case CAT_MATERIAL:
        n = (int)(12 * big);
        for (int i = 0; i < n; i++) {
            float a = frand(0, TAU), v = frand(150, 240);
            Part* p = add(P_SHARD, x, y, frand(0.35f, 0.55f), i % 2 ? 0xC8D0DA : 0x8C96A4);
            if (p) {
                p->vx = cosf(a) * v;
                p->vy = sinf(a) * v;
                p->rot = a;
                p->size = frand(6, 11) * (big > 1 ? 1.3f : 1);
            }
        }
        break;
    case CAT_LIFE:
        n = (int)(12 * big);
        for (int i = 0; i < n; i++) {
            float a = frand(0, TAU), v = frand(40, 110) * big;
            Part* p = add(P_LEAF, x, y, frand(0.9f, 1.3f), i % 2 ? 0x5CB848 : 0x9AD86A);
            if (p) {
                p->vx = cosf(a) * v;
                p->vy = sinf(a) * v - 30;
                p->rot = frand(0, TAU);
                p->spin = frand(-6, 6);
                p->size = frand(3, 4.5f);
            }
        }
        break;
    case CAT_SKY:
        n = (int)(10 * big);
        for (int i = 0; i < n; i++) {
            float a = frand(0, TAU), v = frand(30, 90) * big;
            Part* p = add(P_STAR, x, y, frand(0.8f, 1.2f), i % 2 ? 0xFFF2A8 : 0xBFD8FF);
            if (p) {
                p->vx = cosf(a) * v;
                p->vy = sinf(a) * v;
                p->size = frand(3, 6);
                p->rot = frand(0, TAU);
            }
        }
        break;
    case CAT_ANIMAL:
        n = big > 1 ? 2 : 1;
        for (int k = 0; k < n; k++)
            for (int i = 0; i < 3; i++) {
                float off = (i - 1) * 11.0f, dir = k ? -1.0f : 1.0f;
                Part* p = add(P_CLAW, x - 30 * dir + off, y - 34, 0.45f, 0xFFE4DC);
                if (p) {
                    p->cx = x + 30 * dir + off;
                    p->cy = y + 34;
                    p->t = -0.05f * i - 0.15f * k;  // one after the other
                    p->size = 3;
                }
            }
        break;
    case CAT_PEOPLE:
        n = big > 1 ? 2 : 1;
        for (int r = 0; r < n; r++)
            for (int i = 0; i < 18; i++) {
                Part* p = add(P_RING, x, y, 0.7f, i % 2 ? 0xFFD86A : 0xFFF4C8);
                if (p) {
                    p->cx = x;
                    p->cy = y;
                    p->rot = i * TAU / 18;
                    p->vx = 120 + 50 * r;
                    p->t = -0.12f * r;
                    p->size = 2.5f;
                }
            }
        break;
    default:
        break;
    }
}

static void land(void)
{
    u32 ca = g_categories[s_cat_a].color, cb = g_categories[s_cat_b].color;
    for (int i = 0; i < 20; i++) {  // the flash of the burst itself
        Part* p = add(P_SPARK, s_tx, s_ty, frand(0.25f, 0.5f), mix24(i % 2 ? ca : cb, 0xFFFFFF, 0.4f));
        if (p) {
            float a = frand(0, TAU), v = frand(60, 180);
            p->vx = cosf(a) * v;
            p->vy = sinf(a) * v;
            p->size = frand(2, 3);
        }
    }
    if (s_cat_a == s_cat_b) {
        burst_category(s_cat_a, s_tx, s_ty, 1.7f);
    } else {
        burst_category(s_cat_a, s_tx, s_ty, 1.0f);
        burst_category(s_cat_b, s_tx, s_ty, 1.0f);
    }
}

void spell_fx_dust(float x, float y, float w, float h, unsigned rgb24, int count)
{
    for (int i = 0; i < count; i++) {
        Part* p = add(P_SPARK, x + frand(-w / 2, w / 2), y + frand(-h / 2, h / 2), frand(0.6f, 1.2f), rgb24);
        if (p) {
            p->vx = frand(-20, 20);
            p->vy = frand(-50, -15);
            p->size = frand(2, 4);
        }
    }
}

// --- The flight -------------------------------------------------------------------------------
static float ease(float t)
{
    return t < 0 ? 0 : t > 1 ? 1 : t * t * (3 - 2 * t);
}

// Where the orb is at flight time t (after the fuse).
static void orb_at(float t, float* x, float* y)
{
    float k = ease(t);
    *x = FUSE_X + (s_tx - FUSE_X) * k;
    *y = FUSE_Y + (s_ty - FUSE_Y) * k - sinf(k * 3.14159f) * 30;  // a small arc
}

bool spell_fx_update(float dt)
{
    bool landed = false;
    if (s_flying) {
        s_t += dt;
        s_emit += dt * 60;
        // Trails: the icons' colours behind them, then the orb's
        while (s_emit >= 1) {
            s_emit -= 1;
            float x, y;
            int cat = rand() % 2 ? s_cat_a : s_cat_b;
            if (s_t < RISE_TIME) {
                float k = ease(s_t / RISE_TIME);
                bool left = cat == s_cat_a;
                x = left ? 150 + (FUSE_X - 150) * k : 250 + (FUSE_X - 250) * k;
                y = 262 + (FUSE_Y - 262) * k;
            } else {
                float ft = (s_t - RISE_TIME - FUSE_TIME) / (SPELL_FLY_TIME - RISE_TIME - FUSE_TIME);
                orb_at(ft, &x, &y);
            }
            Part* p = add(P_SPARK, x + frand(-4, 4), y + frand(-4, 4), frand(0.2f, 0.4f), g_categories[cat].color);
            if (p) {
                p->vx = frand(-15, 15);
                p->vy = frand(-15, 15);
            }
        }
        if (s_t >= SPELL_FLY_TIME) {
            s_flying = false;
            land();
            landed = true;
        }
    }
    for (int i = 0; i < s_count;) {
        Part* p = &s_parts[i];
        p->t += dt;
        if (p->t >= p->life) {
            s_parts[i] = s_parts[--s_count];
            continue;
        }
        if (p->t >= 0) {
            switch (p->kind) {
            case P_DROP:
            case P_ROCK:
                p->vy += GRAVITY * dt;
                break;
            case P_LEAF:
                p->vy += 40 * dt;
                p->vx *= 1 - 1.5f * dt;
                break;
            case P_FLAME:
            case P_STAR:
            case P_SPARK:
                p->vx *= 1 - 2 * dt;
                p->vy *= 1 - 1.2f * dt;
                break;
            default:
                break;
            }
            p->x += p->vx * dt;
            p->y += p->vy * dt;
            p->rot += p->spin * dt;
        }
        i++;
    }
    return landed;
}

// --- Drawing ----------------------------------------------------------------------------------
static void zigzag(float x0, float y0, float x1, float y1, unsigned seed, float w, u32 c)
{
    const int segs = 7;
    float px = x0, py = y0;
    unsigned s = seed;
    for (int i = 1; i <= segs; i++) {
        s = s * 1103515245u + 12345u;
        float k = (float)i / segs;
        float nx = x0 + (x1 - x0) * k + (i < segs ? (float)((s >> 16) % 21) - 10 : 0);
        float ny = y0 + (y1 - y0) * k;
        C2D_DrawLine(px, py, c, nx, ny, c, w, 0.5f);
        px = nx;
        py = ny;
    }
}

static void draw_part(const Part* p)
{
    if (p->t < 0)
        return;
    float k = p->t / p->life, fade = k > 0.6f ? (1 - k) / 0.4f : 1;
    switch (p->kind) {
    case P_SPARK:
        gfx_rect((int)p->x, (int)p->y, (int)p->size, (int)p->size, with_a(p->rgb, fade));
        break;
    case P_FLAME: {
        float s = p->size * (1 - 0.6f * k), sway = sinf(p->t * 18 + p->seed) * 2;
        u32 c = with_a(mix24(p->rgb, 0xC0301A, k), fade);
        gfx_triangle(p->x - s / 2, p->y, p->x + s / 2, p->y, p->x + sway, p->y - s * 1.8f, c);
        gfx_circle(p->x, p->y, s / 2, c);
        break;
    }
    case P_DROP:
        gfx_circle(p->x, p->y, p->size, with_a(p->rgb, fade));
        gfx_rect((int)p->x - 1, (int)(p->y - p->size), 1, 1, with_a(0xFFFFFF, fade));
        break;
    case P_ROCK: {
        float s = p->size, c = cosf(p->rot) * s * 0.7f, sn = sinf(p->rot) * s * 0.7f;
        u32 col = with_a(p->rgb, fade);
        gfx_triangle(p->x - c, p->y - sn, p->x + sn, p->y - c, p->x + c, p->y + sn, col);
        gfx_triangle(p->x - c, p->y - sn, p->x + c, p->y + sn, p->x - sn, p->y + c, col);
        break;
    }
    case P_SWIRL: {
        float r = p->vx * p->t, a = p->rot + p->spin * p->t;
        gfx_rect((int)(p->cx + cosf(a) * r), (int)(p->cy + sinf(a) * r * 0.6f), 2, 2, with_a(p->rgb, fade));
        float a2 = a - 0.25f;  // a short tail
        gfx_rect((int)(p->cx + cosf(a2) * r), (int)(p->cy + sinf(a2) * r * 0.6f), 1, 1, with_a(p->rgb, fade * 0.6f));
        break;
    }
    case P_SHARD: {
        float c = cosf(p->rot), s = sinf(p->rot), l = p->size;
        gfx_triangle(p->x + c * l, p->y + s * l, p->x - s * 1.5f, p->y + c * 1.5f, p->x + s * 1.5f, p->y - c * 1.5f,
                     with_a(p->rgb, fade));
        break;
    }
    case P_LEAF: {
        float c = cosf(p->rot) * p->size, s = sinf(p->rot) * p->size;
        u32 col = with_a(p->rgb, fade);
        gfx_triangle(p->x - c, p->y - s, p->x + s * 0.5f, p->y - c * 0.5f, p->x + c, p->y + s, col);
        gfx_triangle(p->x - c, p->y - s, p->x - s * 0.5f, p->y + c * 0.5f, p->x + c, p->y + s, col);
        break;
    }
    case P_STAR: {
        float tw = 0.6f + 0.4f * sinf(p->t * 20 + p->seed);
        float l = p->size * tw;
        u32 col = with_a(p->rgb, fade);
        gfx_triangle(p->x - l, p->y, p->x + l, p->y, p->x, p->y - 1, col);
        gfx_triangle(p->x - l, p->y, p->x + l, p->y, p->x, p->y + 1, col);
        gfx_triangle(p->x, p->y - l, p->x, p->y + l, p->x - 1, p->y, col);
        gfx_triangle(p->x, p->y - l, p->x, p->y + l, p->x + 1, p->y, col);
        break;
    }
    case P_BOLT:
        if (fmodf(p->t, 0.1f) < 0.07f) {  // flickers
            zigzag(p->x, p->y, p->cx, p->cy, p->seed, p->size + 2, with_a(0xFFE070, 0.5f * fade));
            zigzag(p->x, p->y, p->cx, p->cy, p->seed, p->size, with_a(p->rgb, fade));
        }
        break;
    case P_CLAW: {
        float g = p->t / 0.12f;  // the slash draws in, then fades
        if (g > 1)
            g = 1;
        float ex = p->x + (p->cx - p->x) * g, ey = p->y + (p->cy - p->y) * g;
        C2D_DrawLine(p->x, p->y, with_a(0xC02828, fade * 0.8f), ex, ey, with_a(0xC02828, fade * 0.8f), p->size + 2, 0.5f);
        C2D_DrawLine(p->x, p->y, with_a(p->rgb, fade), ex, ey, with_a(p->rgb, fade), p->size - 1, 0.5f);
        break;
    }
    case P_RING: {
        float r = p->vx * p->t;
        gfx_circle(p->cx + cosf(p->rot) * r, p->cy + sinf(p->rot) * r * 0.7f, p->size, with_a(p->rgb, fade));
        break;
    }
    }
}

void spell_fx_draw(void)
{
    for (int i = 0; i < s_count; i++)
        draw_part(&s_parts[i]);
    if (!s_flying)
        return;
    u32 ca = g_categories[s_cat_a].color, cb = g_categories[s_cat_b].color;
    if (s_t < RISE_TIME + FUSE_TIME) {  // the two icons rise and meet
        float k = ease(s_t / RISE_TIME);
        float f = s_t > RISE_TIME ? (s_t - RISE_TIME) / FUSE_TIME : 0;  // melting into the orb
        float y = 262 + (FUSE_Y - 262) * k;
        float ax = 150 + (FUSE_X - 150) * k - 14 * (1 - f) * k, bx = 250 + (FUSE_X - 250) * k + 14 * (1 - f) * k;
        float sc = 2.0f * (1 - f) < 0.2f ? 0 : 2.0f * (1 - f) >= 1 ? 2.0f : 1.0f;  // whole steps: crisp
        gfx_circle(ax, y, 20, with_a(ca, 0.35f));
        gfx_circle(bx, y, 20, with_a(cb, 0.35f));
        if (sc > 0) {
            gfx_icon_centered(s_a, ax, y, sc);
            gfx_icon_centered(s_b, bx, y, sc);
        }
        if (f > 0)
            gfx_circle(FUSE_X, FUSE_Y, 6 + 10 * f, with_a(0xFFFFFF, 0.8f * f));
        return;
    }
    float ft = (s_t - RISE_TIME - FUSE_TIME) / (SPELL_FLY_TIME - RISE_TIME - FUSE_TIME);
    float x, y;
    orb_at(ft, &x, &y);
    float pulse = 1 + 0.15f * sinf(s_t * 40);
    gfx_circle(x, y, 15 * pulse, with_a(ca, 0.35f));
    gfx_circle(x, y, 11 * pulse, with_a(cb, 0.55f));
    gfx_circle(x, y, 7, with_a(mix24(ca, cb, 0.5f), 0.95f));
    gfx_circle(x - 1, y - 1, 3.5f, with_a(0xFFFFFF, 0.95f));
}
