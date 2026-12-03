#include "title.h"

#include <math.h>

#include "audio.h"
#include "colors.h"

#ifndef APP_VERSION
#define APP_VERSION "dev"
#endif

#define TAU 6.2831853f
#define STAR_COUNT 48

static const GameState* s_game;
static bool s_continuing;
static float s_t;

void title_init(const GameState* g, bool continuing)
{
    s_game = g;
    s_continuing = continuing;
    s_t = 0;
}

TitleAction title_input(u32 down)
{
    if (s_t < 0.4f)  // ignore presses left over from the Homebrew Launcher
        return TITLE_NONE;
    if (down & KEY_START)
        return TITLE_QUIT;
    if (down & (KEY_A | KEY_TOUCH)) {
        audio_play(SFX_DISCOVER);
        return TITLE_START;
    }
    return TITLE_NONE;
}

void title_update(float dt)
{
    s_t += dt;
}

// Cheap deterministic hash -> 0..1
static float hash01(u32 n)
{
    n = (n << 13) ^ n;
    n = n * (n * n * 15731u + 789221u) + 1376312589u;
    return (n & 0x7FFFFFFF) / 2147483648.0f;
}

void title_draw_stars(float w, float h, float time, float alpha)
{
    for (int i = 0; i < STAR_COUNT; i++) {
        float x = hash01(i * 3 + 1) * w;
        float y = hash01(i * 3 + 2) * h;
        float phase = hash01(i * 3 + 3) * TAU;
        float speed = 0.6f + hash01(i * 7 + 5) * 1.4f;
        float tw = 0.5f + 0.5f * sinf(time * speed + phase);
        u8 a = (u8)(alpha * (40 + 150 * tw * tw));
        float size = hash01(i * 11 + 9) < 0.2f ? 2 : 1;
        gfx_rect(floorf(x), floorf(y), size, size, RGBA(238, 230, 200, a));
    }
}

static float ease_out_cubic(float x)
{
    if (x >= 1)
        return 1;
    float t = 1 - x;
    return 1 - t * t * t;
}

static void draw_orb(float cx, float cy, float pulse)
{
    // Soft glow: translucent discs, largest first.
    for (int i = 5; i >= 1; i--) {
        float r = (10 + i * 7) * (1 + 0.04f * pulse);
        u8 a = (u8)(14 + (6 - i) * 9);
        C2D_DrawCircleSolid(cx, cy, 0.5f, r, RGBA(238, 214, 150, a));
    }
    C2D_DrawCircleSolid(cx, cy, 0.5f, 9 + pulse, RGBA(255, 244, 214, 230));
}

void title_draw_top(void)
{
    gfx_vgradient(0, 0, TOP_W, SCREEN_H, C_TOP_A, C_TOP_B);
    float intro = ease_out_cubic(s_t / 1.2f);
    title_draw_stars(TOP_W, SCREEN_H, s_t, intro);

    float cx = 200, cy = 132;
    float pulse = sinf(s_t * 2.2f);

    // The four base elements orbit the glowing orb on a tilted ring. Their size follows
    // their depth smoothly (1x at the back, 2x at the front), and they are drawn back to
    // front with the orb in between.
    static const ElementId base[] = { EL_FIRE, EL_WATER, EL_EARTH, EL_AIR };
    float px[4], py[4], depth[4];
    int order[4];
    for (int i = 0; i < 4; i++) {
        float ang = s_t * 0.45f + i * TAU / 4;
        float r = 120 * intro;
        px[i] = cx + cosf(ang) * r;
        py[i] = cy + sinf(ang) * r * 0.32f;
        depth[i] = sinf(ang);  // -1 back .. 1 front
        order[i] = i;
    }
    for (int i = 1; i < 4; i++)  // insertion sort, back to front
        for (int j = i; j > 0 && depth[order[j]] < depth[order[j - 1]]; j--) {
            int t = order[j];
            order[j] = order[j - 1];
            order[j - 1] = t;
        }
    bool orb_drawn = false;
    for (int k = 0; k < 4; k++) {
        int i = order[k];
        if (!orb_drawn && depth[i] >= 0) {
            draw_orb(cx, cy, pulse);
            orb_drawn = true;
        }
        float f = (depth[i] + 1) * 0.5f;     // 0 back .. 1 front
        float scale = 1.0f + f * f * (3 - 2 * f);  // smoothstep 1..2
        gfx_icon_centered(base[i], floorf(px[i]), floorf(py[i]), scale);
    }
    if (!orb_drawn)
        draw_orb(cx, cy, pulse);

    // Logo
    float logo_y = 26 - 14 * (1 - intro);
    u8 la = (u8)(255 * intro);
    gfx_text(202, logo_y + 2, 40, RGBA(8, 6, 16, la / 2), TEXT_CENTER, "AETHERIUM");
    gfx_text(200, logo_y, 40, RGBA(238, 214, 150, la), TEXT_CENTER, "AETHERIUM");
    gfx_text(200, logo_y + 48, 13, RGBA(200, 200, 220, la), TEXT_CENTER, "Combine the elements. Discover the world.");
}

void title_draw_bottom(void)
{
    gfx_vgradient(0, 0, BOTTOM_W, SCREEN_H, C_WORK, C_TOP_B);
    title_draw_stars(BOTTOM_W, SCREEN_H, s_t + 40, 0.6f);

    float glow = 0.5f + 0.5f * sinf(s_t * 3.0f);
    u32 border = RGBA(238, 214, 150, (u8)(120 + 135 * glow));
    gfx_panel(60, 82, 200, 54, C_PANEL, border);
    gfx_text(160, 92, 20, C_GOLD, TEXT_CENTER, s_continuing ? "Continue" : "Begin");
    gfx_text(160, 116, 12, C_TEXT_DIM, TEXT_CENTER, "Tap or press A");

    if (s_continuing) {
        gfx_text(160, 150, 13, C_TEXT_BODY, TEXT_CENTER, "%d of %d elements discovered", s_game->count,
                 ELEMENT_COUNT);
        gfx_rect(70, 170, 180, 3, C_RULE);
        gfx_rect(70, 170, 180.0f * s_game->count / ELEMENT_COUNT, 3, C_GOLD);
    } else {
        gfx_text(160, 150, 13, C_TEXT_BODY, TEXT_CENTER, "Start with Fire, Water, Earth and Air.");
    }

    gfx_text(8, 222, 11, C_TEXT_HINT, TEXT_LEFT, "v" APP_VERSION);
    gfx_text(312, 222, 11, C_TEXT_HINT, TEXT_RIGHT, "START: quit");
}
