// The Map's small signs of life: see map_fx.h. Positions are the map picture's own pixels
// (gfx/ui/map.png, which fills the bottom screen); everything is drawn a pixel at a time, or in
// tiny soft puffs, to sit in the picture's pixel art.
#include "map_fx.h"

#include <math.h>

#include "gfx.h"
#include "theme.h"
#include "visitor_art.h"
#include "visitors.h"

#define TAU 6.2831853f
#define PI  3.1415927f

// Where things are on the picture
#define POOL_X  270   // the Scrying Pool's water: its middle and half-sizes
#define POOL_Y  150
#define POOL_RX 22
#define POOL_RY 8
#define CHIMNEY_X 240  // the top of the Shack's chimney
#define CHIMNEY_Y 40
#define SPIRE_X 51     // the tip of the Aetherium's spire
#define SPIRE_Y 55
#define FOG_X  70      // the fog bank over the hidden Battlefield (as map.c's MP_FOG_*)
#define FOG_Y  196
#define FOG_RX 54
#define FOG_RY 20
#define CRATER_X 57    // the Battlefield's crater
#define CRATER_Y 193

// How often
#define GUST_SLOT   9.0f   // at most one gust in each slot of this long...
#define GUST_CHANCE 0.45f  // ... with this chance (one every 20 s or so)
#define GUST_TIME   2.8f
#define FLOCK_SLOT   24.0f // likewise the birds: about one flock a minute
#define FLOCK_CHANCE 0.45f
#define FLOCK_TIME   16.0f // to cross the map

// --- Helpers --------------------------------------------------------------------------------------
static uint32_t mix(uint32_t x)
{
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}

// A steady random number in [0, 1) for (what, which).
static float rnd(uint32_t seed, uint32_t what, uint32_t which)
{
    return (mix(seed ^ mix(what * 0x9E3779B9u + which * 0x85EBCA6Bu)) >> 8) / 16777216.0f;
}

static float clamp01(float x)
{
    return x < 0 ? 0 : x > 1 ? 1 : x;
}

// 0 at the ends of u's 0..1, 1 in the middle.
static float bump(float u)
{
    return u <= 0 || u >= 1 ? 0 : sinf(u * PI);
}

static float frac(float x)
{
    return x - floorf(x);
}

static uint8_t A(float a)
{
    return (uint8_t)(255 * clamp01(a));
}

static void px(float x, float y, u32 c)
{
    gfx_rect(floorf(x), floorf(y), 1, 1, c);
}

// A bird three pixels wide. flap's whole part picks the wings: up, level, down, level.
static void bird(float x, float y, float flap, u32 c)
{
    int f = (int)floorf(flap) & 3;
    int wy = f == 0 ? -1 : f == 2 ? 1 : 0;
    px(x, y, c);
    px(x - 1, y + wy, c);
    px(x + 1, y + wy, c);
}

// --- The Scrying Pool -----------------------------------------------------------------------------
static void pool(float t, uint32_t s)
{
    for (int i = 0; i < 10; i++) {  // wisps rising off the water, swaying, fading
        float ph = t / (3.5f + 2 * rnd(s, 1, i)) + rnd(s, 2, i);
        uint32_t cyc = (uint32_t)floorf(ph);
        float u = ph - cyc;
        float ang = TAU * rnd(s, 3, cyc * 16 + i), d = sqrtf(rnd(s, 4, cyc * 16 + i));
        float x = POOL_X + cosf(ang) * d * POOL_RX + sinf(u * 5 + i) * 2 * u;
        float y = POOL_Y + sinf(ang) * d * POOL_RY - u * 20;
        float a = bump(u) * (1 - u * 0.4f) * 0.9f;
        bool lilac = i & 1;
        px(x, y, lilac ? T_MAP_WISP2_A(A(a)) : T_MAP_WISP_A(A(a)));
        px(x, y + 1, lilac ? T_MAP_WISP2_A(A(a * 0.35f)) : T_MAP_WISP_A(A(a * 0.35f)));
    }
    for (int i = 0; i < 2; i++) {  // now and then, light catches the water
        float ph = t / (1.7f + 0.6f * i) + rnd(s, 5, i);
        uint32_t cyc = (uint32_t)floorf(ph);
        if (rnd(s, 6, cyc * 4 + i) > 0.5f)
            continue;
        float a = bump(clamp01((ph - cyc) * 3));
        if (a <= 0)
            continue;
        float x = POOL_X + (rnd(s, 7, cyc * 4 + i) - 0.5f) * 1.8f * POOL_RX;
        float y = POOL_Y + (rnd(s, 8, cyc * 4 + i) - 0.5f) * 1.6f * POOL_RY;
        px(x, y, T_MAP_GLINT_A(A(a)));
        if (a > 0.6f) {
            u32 dim = T_MAP_GLINT_A(A(a * 0.4f));
            px(x - 1, y, dim);
            px(x + 1, y, dim);
            px(x, y - 1, dim);
            px(x, y + 1, dim);
        }
    }
}

// --- Smoke, the stream, the spire -----------------------------------------------------------------
// Puffs rising from (x, y) and drifting right with the wind.
static void smoke(float t, float x0, float y0, int n, float period, float rise, float grow, float alpha, bool ash)
{
    for (int i = 0; i < n; i++) {
        float u = frac(t / period + (float)i / n);
        float x = x0 + u * rise * 0.4f + sinf(u * 4 + i) * 1.2f;
        float y = y0 - u * rise;
        float a = (1 - u) * clamp01(u * 6) * alpha;
        gfx_circle(x, y, 0.8f + u * grow, ash ? T_MAP_ASH_A(A(a)) : T_MAP_SMOKE_A(A(a)));
    }
}

static const float STREAM[][2] = { { 113, 22 }, { 112, 30 }, { 109, 37 }, { 108, 44 }, { 110, 51 }, { 110, 58 } };
#define STREAM_N (int)(sizeof STREAM / sizeof STREAM[0])

// Glints of light running down the mountain stream.
static void stream(float t, uint32_t s)
{
    float len = 0;
    for (int i = 1; i < STREAM_N; i++)
        len += hypotf(STREAM[i][0] - STREAM[i - 1][0], STREAM[i][1] - STREAM[i - 1][1]);
    for (int g = 0; g < 3; g++) {
        float d = frac(t * 0.12f + g / 3.0f + rnd(s, 10, g)) * len;
        for (int i = 1; i < STREAM_N; i++) {
            float seg = hypotf(STREAM[i][0] - STREAM[i - 1][0], STREAM[i][1] - STREAM[i - 1][1]);
            if (d <= seg) {
                float k = d / seg;
                float a = 0.45f + 0.35f * sinf(t * 9 + g * 2.1f);
                px(STREAM[i - 1][0] + (STREAM[i][0] - STREAM[i - 1][0]) * k,
                   STREAM[i - 1][1] + (STREAM[i][1] - STREAM[i - 1][1]) * k, T_MAP_GLINT_A(A(a)));
                break;
            }
            d -= seg;
        }
    }
}

// A twinkle of magic on the Aetherium's spire, every few seconds.
static void spire(float t, uint32_t s)
{
    float a = bump(clamp01(frac(t / 5.5f + rnd(s, 11, 0)) * 4));
    if (a <= 0)
        return;
    px(SPIRE_X, SPIRE_Y, T_MAP_SPARK_A(A(a)));
    if (a > 0.3f) {
        u32 arm = T_MAP_SPARK_A(A(a * 0.55f)), tip = T_MAP_SPARK_A(A(a * 0.2f));
        px(SPIRE_X - 1, SPIRE_Y, arm);
        px(SPIRE_X + 1, SPIRE_Y, arm);
        px(SPIRE_X, SPIRE_Y - 1, arm);
        px(SPIRE_X, SPIRE_Y + 1, arm);
        px(SPIRE_X - 2, SPIRE_Y, tip);
        px(SPIRE_X + 2, SPIRE_Y, tip);
        px(SPIRE_X, SPIRE_Y - 2, tip);
        px(SPIRE_X, SPIRE_Y + 2, tip);
    }
}

// --- Wind and birds ---------------------------------------------------------------------------------
// The event (if any) in time t's slot: its slot number, and how far through it is (0..1).
static bool slot_event(float t, uint32_t s, uint32_t what, float slot, float chance, float dur, uint32_t* k, float* u)
{
    float tt = t + slot * rnd(s, what, 0xFFFF);  // the slots fall differently each time the Map opens
    *k = (uint32_t)floorf(tt / slot);
    if (rnd(s, what, *k) > chance)
        return false;
    float start = rnd(s, what + 1, *k) * (slot - dur);
    *u = (tt - *k * slot - start) / dur;
    return *u >= 0 && *u < 1;
}

// A point along a gust's path (s 0..1): a gentle wave with a curl two-thirds of the way along.
static void gust_point(float sp, float x0, float y0, float len, float* x, float* y)
{
    float th = TAU * clamp01((sp - 0.5f) / 0.22f), r = 6;
    *x = x0 + len * sp - r * sinf(th);
    *y = y0 + 2.5f * sinf(sp * 9) - r * (1 - cosf(th));
}

static void gust(float t, uint32_t s)
{
    uint32_t k;
    float u;
    if (!slot_event(t, s, 20, GUST_SLOT, GUST_CHANCE, GUST_TIME, &k, &u))
        return;
    float x0 = 10 + 120 * rnd(s, 22, k), y0 = 60 + 150 * rnd(s, 23, k), len = 140 + 40 * rnd(s, 24, k);
    float head = u * 1.25f, fade = bump(u);
    for (int i = 0; i < 22; i++) {  // a streak with a fading tail
        float sp = head - i * 0.012f, x, y;
        if (sp < 0 || sp > 1)
            continue;
        gust_point(sp, x0, y0, len, &x, &y);
        px(x, y, T_MAP_GUST_A(A((1 - i / 22.0f) * 0.55f * fade)));
    }
    for (int j = 0; j < 2; j++) {  // a leaf or two, tumbling along behind
        float sp = head - 0.06f - j * 0.1f, x, y;
        if (sp < 0 || sp > 1)
            continue;
        gust_point(sp, x0, y0, len, &x, &y);
        bool turn = ((int)(t * 8) + j) & 1;
        u32 c = j ? T_MAP_LEAF2_A(A(fade)) : T_MAP_LEAF_A(A(fade));
        px(x, y + (j * 2 - 1) * 2, c);
        if (turn)
            px(x + 1, y + (j * 2 - 1) * 2, c);
    }
}

static void flock(float t, uint32_t s)
{
    uint32_t k;
    float u;
    if (!slot_event(t, s, 30, FLOCK_SLOT, FLOCK_CHANCE, FLOCK_TIME, &k, &u))
        return;
    float dir = rnd(s, 32, k) < 0.5f ? 1 : -1;
    float y0 = 75 + 120 * rnd(s, 33, k), slope = (rnd(s, 34, k) - 0.5f) * 0.3f;
    float hx = dir > 0 ? -12 + 344 * u : 332 - 344 * u;
    float hy = y0 + slope * (hx - 160);
    int n = 3 + (int)(5 * rnd(s, 35, k));
    for (int b = 0; b < n; b++) {  // a loose V behind the leader
        int row = (b + 1) / 2, side = b & 1 ? 1 : -1;
        float x = hx - dir * row * 5 + (rnd(s, 36, k * 8 + b) - 0.5f) * 2;
        float y = hy + side * row * 3 + (rnd(s, 37, k * 8 + b) - 0.5f) * 2 + sinf(t * 1.3f + b) * 0.8f;
        float flap = sinf(t * 0.9f + b) > 0.6f ? 1 : t * 7 + b * 1.7f;  // flapping, now and then gliding
        px(x + 4, y + 16, T_MAP_BIRD_A(40));  // its shadow on the ground far below
        bird(x, y, flap, T_MAP_BIRD_A(230));
    }
}

// --- The Battlefield ------------------------------------------------------------------------------
// Hidden: the fog bank breathes and drifts, and curls of it wander off to the east.
static void fog(float t, uint32_t s, float alpha)
{
    for (int i = 0; i < 7; i++) {
        float x = FOG_X + (rnd(s, 40, i) - 0.5f) * 2 * FOG_RX + sinf(t * 0.15f + i) * 8;
        float y = FOG_Y + (rnd(s, 41, i) - 0.5f) * 2 * FOG_RY + sinf(t * 0.11f + i * 2) * 3;
        float r = 7 + 4 * rnd(s, 42, i);
        float a = (0.5f + 0.5f * sinf(t * 0.4f + i * 1.3f)) * alpha;
        gfx_circle(x, y, r * 1.3f, T_FOG_A(A(a * 0.16f)));
        gfx_circle(x, y, r, T_FOG_A(A(a * 0.22f)));
    }
    for (int i = 0; i < 2; i++) {
        float ph = t / 9 + i * 0.5f;
        uint32_t cyc = (uint32_t)floorf(ph);
        float u = ph - cyc;
        float x = FOG_X + FOG_RX * 0.8f + u * 26, y = FOG_Y + (rnd(s, 43, cyc * 2 + i) - 0.5f) * FOG_RY - u * 6;
        float a = bump(u) * alpha;
        gfx_circle(x, y, 5 + u * 5, T_FOG_A(A(a * 0.30f)));
    }
}

// Revealed: smoke and the odd ember off the crater, and a crow circling over it.
static void battlefield(float t, uint32_t s, float alpha)
{
    smoke(t, CRATER_X, CRATER_Y, 3, 5, 14, 1.4f, 0.5f * alpha, true);
    float ph = t / 3 + rnd(s, 50, 0);
    uint32_t cyc = (uint32_t)floorf(ph);
    if (rnd(s, 51, cyc) < 0.5f) {
        float u = ph - cyc;
        float x = CRATER_X + (rnd(s, 52, cyc) - 0.5f) * 8 + sinf(u * 6) * 1.5f, y = CRATER_Y - u * 9;
        float a = bump(u) * (0.6f + 0.4f * sinf(t * 23)) * alpha;
        px(x, y, T_MAP_EMBER_A(A(a)));
    }
    float ang = t * 0.5f + TAU * rnd(s, 53, 0);
    float flap = sinf(t * 0.7f) > 0.3f ? t * 6 : 1;  // mostly gliding
    bird(CRATER_X + 2 + cosf(ang) * 18, CRATER_Y - 10 + sinf(ang) * 6, flap, T_MAP_BIRD_A(A(0.9f * alpha)));
}

// --- Travellers -------------------------------------------------------------------------------------
// The roads, traced from the picture: points along each one's middle, from the Aetherium's gates
// (or the Market) to a place's door. The third number marks a stretch, from that point to the
// next, that runs under the forest: a traveller fades out under the trees and back in after.
typedef struct {
    short x, y, hidden;
} RoadPoint;
typedef struct {
    const RoadPoint* p;
    int n;
} Road;

static const RoadPoint ROAD_SHACK[] = {  // the Aetherium's north gate to the Shack's door
    { 64, 101, 0 }, { 75, 102, 0 }, { 85, 96, 0 }, { 92, 95, 0 }, { 100, 84, 0 }, { 106, 78, 0 },
    { 112, 75, 0 }, { 122, 71, 0 }, { 135, 70, 0 }, { 150, 74, 0 }, { 160, 78, 0 }, { 170, 84, 0 },
    { 180, 86, 0 }, { 190, 86, 0 }, { 200, 88, 0 }, { 210, 84, 0 }, { 220, 79, 0 }, { 226, 76, 0 },
};
static const RoadPoint ROAD_POOL[] = {  // the east gate, under the forest, to the Scrying Pool
    { 62, 128, 0 }, { 80, 130, 0 }, { 100, 129, 0 }, { 112, 129, 1 }, { 150, 132, 0 },
    { 165, 134, 0 }, { 180, 136, 0 }, { 195, 138, 0 }, { 210, 149, 0 }, { 225, 150, 0 },
    { 236, 151, 0 },
};
static const RoadPoint ROAD_MARKET[] = {  // the south gate, round the woods, to the Market
    { 53, 141, 0 }, { 56, 146, 0 }, { 63, 150, 0 }, { 80, 150, 0 }, { 95, 150, 0 }, { 106, 156, 0 },
    { 116, 161, 0 }, { 126, 168, 0 }, { 136, 172, 0 }, { 150, 174, 0 }, { 160, 172, 0 },
    { 171, 172, 0 },
};
static const RoadPoint ROAD_LINK[] = {  // the Market up to the Pool's road, and on to the Pool
    { 171, 172, 0 }, { 165, 166, 0 }, { 165, 154, 0 }, { 167, 144, 0 }, { 172, 140, 0 },
    { 180, 136, 0 }, { 195, 138, 0 }, { 210, 149, 0 }, { 225, 150, 0 }, { 236, 151, 0 },
};
#define ROAD(a) { a, (int)(sizeof a / sizeof a[0]) }
static const Road ROADS[] = { ROAD(ROAD_SHACK), ROAD(ROAD_POOL), ROAD(ROAD_MARKET), ROAD(ROAD_LINK) };
#define ROAD_COUNT (int)(sizeof ROADS / sizeof ROADS[0])

#define TRAVEL_LANES   3      // at most this many on the roads at once
#define TRAVEL_SLOT    45.0f  // each lane: a walk (if any) in each slot of this long
#define TRAVEL_CHANCE  0.85f
#define TRAVEL_SPEED   5.0f   // pixels a second: an unhurried walk
#define TRAVEL_FADE    6.0f   // pixels to fade in out of a door, or out at the end
#define TRAVEL_STEP    0.22f  // seconds a step

static uint8_t s_who[VISITOR_COUNT];
static int s_n_who;
static u32 s_hat[VISITOR_COUNT];  // each one's hat colour (its brim's most common), 0 if none

void map_fx_set_travellers(const uint8_t* who, int n)
{
    s_n_who = n < 0 ? 0 : n > VISITOR_COUNT ? VISITOR_COUNT : n;
    for (int i = 0; i < s_n_who; i++) {
        s_who[i] = who[i];
        s_hat[i] = 0;
        const char* const* hat = g_vis_hats[who[i]];
        if (!hat[0])
            continue;
        int count[128] = { 0 }, best = 0;
        for (int r = VIS_HAT_ROWS - 1; r >= VIS_HAT_ROWS - 2; r--)  // the brim, then the row above
            for (const char* c = hat[r]; *c; c++)
                if (*c != '.' && ++count[(unsigned char)*c & 127] > count[best])
                    best = (unsigned char)*c & 127;
        s_hat[i] = best ? g_vis_colours[best] | 0xFF000000u : 0;
    }
}

static float road_length(const Road* r)
{
    float len = 0;
    for (int i = 1; i < r->n; i++)
        len += hypotf(r->p[i].x - r->p[i - 1].x, r->p[i].y - r->p[i - 1].y);
    return len;
}

// The point d pixels along road r; *a: how visible (under the trees, near the ends); *dx, *dy: the way.
static void road_at(const Road* r, float d, float len, float* x, float* y, float* a, float* dx, float* dy)
{
    *a = clamp01(d / TRAVEL_FADE) * clamp01((len - d) / TRAVEL_FADE);
    *x = r->p[0].x;
    *y = r->p[0].y;
    *dx = *dy = 0;
    for (int i = 1; i < r->n; i++) {
        float sx = r->p[i].x - r->p[i - 1].x, sy = r->p[i].y - r->p[i - 1].y, seg = hypotf(sx, sy);
        if (d <= seg || i == r->n - 1) {
            float k = clamp01(d / seg);
            *x = r->p[i - 1].x + sx * k;
            *y = r->p[i - 1].y + sy * k;
            *dx = sx;
            *dy = sy;
            if (r->p[i - 1].hidden)  // under the trees: gone, fading at the forest's edges
                *a *= 1 - clamp01(fminf(d, seg - d) / 3);
            return;
        }
        d -= seg;
    }
}

static u32 with_alpha(uint32_t rgb, float a)
{
    return RGBA((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, A(a));
}

// A visitor at the Map's scale, 5x6 (5x5 bare-headed), feet on (x, y): hat brim, head, eyes
// (none from behind, walking away up the map), scarf, body, and feet that step.
static void traveller(int i, float x, float y, bool away, bool step, float a)
{
    int who = s_who[i];
    u32 W = with_alpha(g_vis_colours['W'], a), K = with_alpha(g_vis_colours['K'], a);
    u32 L = with_alpha(g_vis_colours['L'], a), S = with_alpha(g_visitors[who].scarf, a);
    int x0 = (int)floorf(x) - 2, top = (int)floorf(y) - 5;
    if (s_hat[i])
        gfx_rect(x0 + 1, top, 3, 1, with_alpha(s_hat[i] & 0xFFFFFF, a));
    gfx_rect(x0 + 1, top + 1, 3, 1, W);
    gfx_rect(x0 + 1, top + 2, 3, 1, W);
    if (!away) {
        gfx_rect(x0 + 1, top + 2, 1, 1, K);
        gfx_rect(x0 + 3, top + 2, 1, 1, K);
    }
    gfx_rect(x0 + 1, top + 3, 3, 1, S);
    gfx_rect(x0 + 1, top + 4, 3, 1, W);
    if (step) {
        gfx_rect(x0 + 1, top + 5, 1, 1, L);
        gfx_rect(x0 + 3, top + 5, 1, 1, L);
    } else {
        gfx_rect(x0 + 2, top + 5, 1, 1, L);
    }
}

// Lane l's walk at time t, if any: who (index into s_who), which road, which way, how far.
static bool walk(float t, uint32_t s, int l, int* who, int* road, bool* back, float* d, float* len)
{
    if (l >= s_n_who)
        return false;
    float tt = t + TRAVEL_SLOT * rnd(s, 60, l) + l * TRAVEL_SLOT * 0.5f;
    uint32_t k = (uint32_t)floorf(tt / TRAVEL_SLOT), id = k * TRAVEL_LANES + l;
    if (rnd(s, 61, id) > TRAVEL_CHANCE)
        return false;
    *road = (int)(rnd(s, 62, id) * ROAD_COUNT) % ROAD_COUNT;
    *back = rnd(s, 63, id) < 0.5f;
    // each lane walks its own share of the visitors (every TRAVEL_LANES-th), so nobody is on
    // two roads at once and nobody changes halfway
    int share = (s_n_who - l + TRAVEL_LANES - 1) / TRAVEL_LANES;
    if (share <= 0)
        return false;
    *who = l + TRAVEL_LANES * ((int)(rnd(s, 64, id) * share) % share);
    *len = road_length(&ROADS[*road]);
    float dur = *len / TRAVEL_SPEED, start = rnd(s, 65, id) * (TRAVEL_SLOT - dur);
    float e = tt - k * TRAVEL_SLOT - start;
    if (e < 0 || e > dur)
        return false;
    *d = e * TRAVEL_SPEED;
    return true;
}

static void travellers(float t, uint32_t s)
{
    for (int l = 0; l < TRAVEL_LANES; l++) {
        int who, road;
        bool back;
        float d, len;
        if (!walk(t, s, l, &who, &road, &back, &d, &len))
            continue;
        float x, y, a, dx, dy;
        road_at(&ROADS[road], back ? len - d : d, len, &x, &y, &a, &dx, &dy);
        if (back) {
            dx = -dx;
            dy = -dy;
        }
        if (a <= 0.02f)
            continue;
        bool away = dy < 0 && -dy > fabsf(dx);
        bool step = (int)(t / TRAVEL_STEP + l) & 1;
        traveller(who, x, y, away, step, a);
    }
}

void map_fx_draw(float t, uint32_t seed, float revealed, bool lifting)
{
    if (!lifting && revealed < 1)
        fog(t, seed, 1 - revealed);
    if (revealed > 0)
        battlefield(t, seed, revealed);
    pool(t, seed);
    smoke(t, CHIMNEY_X, CHIMNEY_Y, 5, 4.5f, 18, 2.2f, 0.55f, false);
    stream(t, seed);
    spire(t, seed);
    travellers(t, seed);
    gust(t, seed);
    flock(t, seed);
}
