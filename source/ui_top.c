#include "ui_top.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>

#include "colors.h"
#include "title.h"

#define TOAST_TIME 2.8f
#define POP_TIME   0.4f

typedef enum { TOP_WELCOME, TOP_NEW, TOP_KNOWN, TOP_LATEST, TOP_HINT } TopMode;

static const GameState* s_game;
static const HintState* s_hints;
static TopMode s_mode = TOP_WELCOME;
static ElementId s_result, s_a, s_b;
static float s_anim;  // seconds since the panel changed
static char s_toast[96];
static float s_toast_t;
static float s_time;  // for the background stars

void ui_top_init(const GameState* g, const HintState* h)
{
    s_game = g;
    s_hints = h;
    s_mode = TOP_WELCOME;
    s_anim = 0;
    s_toast_t = 0;
}

void ui_top_toast(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(s_toast, sizeof(s_toast), fmt, args);
    va_end(args);
    s_toast_t = TOAST_TIME;
}

void ui_top_on_combine(CombineOutcome outcome, ElementId a, ElementId b, ElementId result)
{
    if (outcome == COMBINE_NOTHING) {
        ui_top_toast("%s + %s: nothing happens.", g_elements[a].name, g_elements[b].name);
        return;
    }
    s_mode = outcome == COMBINE_NEW ? TOP_NEW : TOP_KNOWN;
    s_result = result;
    s_a = a;
    s_b = b;
    s_anim = 0;
    if (outcome == COMBINE_NEW && game_complete(s_game))
        ui_top_toast("Every element discovered - for now!");
}

void ui_top_show_latest(ElementId e)
{
    int cursor = 0;
    ElementId a, b;
    if (!element_valid(e) || !element_next_recipe_for(e, &cursor, &a, &b))
        return;  // base elements have no recipe: keep the welcome panel
    s_mode = TOP_LATEST;
    s_result = e;
    s_a = a;
    s_b = b;
    s_anim = 0;
}

void ui_top_show_hint(ElementId target, ElementId a, ElementId b)
{
    s_mode = TOP_HINT;
    s_result = target;
    s_a = a;
    s_b = b;
    s_anim = 0;
}

static void draw_hint(void)
{
    const ElementInfo* e = &g_elements[s_result];
    float icx = 72, icy = 122;
    gfx_text(200, 46, 13, C_GOLD, TEXT_CENTER, "HINT");
    float pulse = 0.5f + 0.5f * sinf(s_anim * 3.0f);
    gfx_icon_silhouette(s_result, icx, icy, 2.0f,
                        RGB((u8)(62 + 30 * pulse), (u8)(56 + 26 * pulse), (u8)(110 + 40 * pulse)));
    gfx_text(icx, icy - 12, 22, C_GOLD, TEXT_CENTER, "?");

    float x = 124;
    gfx_text(x, 64, 13, C_TEXT_DIM, TEXT_LEFT, "You can make");
    gfx_text(x, 80, 24, C_TEXT, TEXT_LEFT, "%s", e->name);
    gfx_text(x, 116, 13, C_TEXT_DIM, TEXT_LEFT, "Try combining:");
    if (s_b != ELEMENT_NONE)
        gfx_text(x, 134, 16, C_RECIPE, TEXT_LEFT, "%s + %s", g_elements[s_a].name, g_elements[s_b].name);
    else
        gfx_text(x, 134, 16, C_RECIPE, TEXT_LEFT, "%s + ?", g_elements[s_a].name);
    if (s_b == ELEMENT_NONE)
        gfx_text(x, 166, 11, C_TEXT_HINT, TEXT_LEFT, "Use another hint to see the whole recipe.");
}

void ui_top_update(float dt)
{
    s_anim += dt;
    s_time += dt;
    if (s_toast_t > 0)
        s_toast_t -= dt;
}

static float ease_out_back(float x)
{
    const float c1 = 1.70158f, c3 = c1 + 1;
    float t = x - 1;
    return 1 + c3 * t * t * t + c1 * t * t;
}

static void draw_rays(float cx, float cy, float r, float angle, u32 inner, u32 outer)
{
    const int n = 12;
    for (int i = 0; i < n; i++) {
        float a0 = angle + i * 6.2831853f / n;
        float a1 = a0 + 0.22f;
        C2D_DrawTriangle(cx, cy, inner,
                         cx + cosf(a0) * r, cy + sinf(a0) * r, outer,
                         cx + cosf(a1) * r, cy + sinf(a1) * r, outer, 0.5f);
    }
}

static void draw_welcome(void)
{
    gfx_text(200, 56, 13, C_GOLD, TEXT_CENTER, "COMBINE THE ELEMENTS");
    static const ElementId base[] = { EL_FIRE, EL_WATER, EL_EARTH, EL_AIR };
    for (int i = 0; i < 4; i++) {
        float x = 200 - 2 * 56 + i * 56 + 28;
        gfx_icon_centered(base[i], x, 104, 1.0f);
        gfx_text(x, 124, 11, C_TEXT_DIM, TEXT_CENTER, "%s", g_elements[base[i]].name);
    }
    gfx_text(200, 150, 13, C_TEXT_BODY, TEXT_CENTER, "Drag an element from the tray onto another");
    gfx_text(200, 167, 13, C_TEXT_BODY, TEXT_CENTER, "one on the workspace to see what they make.");
}

static void draw_result(void)
{
    const ElementInfo* e = &g_elements[s_result];
    const CategoryInfo* cat = &g_categories[e->category];
    bool is_new = s_mode == TOP_NEW;
    float icx = 72, icy = 122;

    if (is_new) {
        gfx_text(200, 46, 13, C_GOLD, TEXT_CENTER, "NEW DISCOVERY!");
        float glow = s_anim < 1.0f ? 1.0f : 0.6f;
        draw_rays(icx, icy, 50, s_anim * 0.6f, RGBA(238, 214, 150, (u8)(150 * glow)), RGBA(238, 214, 150, 0));
    } else {
        gfx_text(200, 46, 12, C_TEXT_DIM, TEXT_CENTER,
                 s_mode == TOP_LATEST ? "LATEST DISCOVERY" : "ALREADY DISCOVERED");
    }

    float scale = 2.0f;
    if (is_new && s_anim < POP_TIME)
        scale = 2.0f * ease_out_back(s_anim / POP_TIME);
    if (scale > 0.05f)
        gfx_icon_centered(s_result, icx, icy, scale);

    float x = 124;
    gfx_text(x, 64, 24, C_TEXT, TEXT_LEFT, "%s", e->name);
    gfx_rect(x, 96, 10, 10, gfx_rgb24(cat->color));
    gfx_text(x + 15, 94, 12, C_TEXT_DIM, TEXT_LEFT, "%s", cat->name);
    gfx_text(x, 114, 13, C_RECIPE, TEXT_LEFT, "%s + %s", g_elements[s_a].name, g_elements[s_b].name);
    gfx_text_wrap(x, 138, 13, C_TEXT_BODY, 236, e->description);
}

void ui_top_draw(void)
{
    gfx_vgradient(0, 0, TOP_W, SCREEN_H, C_TOP_A, C_TOP_B);
    title_draw_stars(TOP_W, SCREEN_H, s_time, 0.45f);
    gfx_text(10, 5, 16, C_GOLD, TEXT_LEFT, "AETHERIUM");
    gfx_text(390, 6, 13, C_TEXT_DIM, TEXT_RIGHT, "%d / %d discovered", s_game->count, ELEMENT_COUNT);

    // Progress bar
    gfx_rect(10, 27, 380, 3, C_RULE);
    gfx_rect(10, 27, 380.0f * s_game->count / ELEMENT_COUNT, 3, C_GOLD);

    gfx_panel(20, 38, 360, 170, C_PANEL, C_PANEL_LN);
    if (s_mode == TOP_WELCOME)
        draw_welcome();
    else if (s_mode == TOP_HINT)
        draw_hint();
    else
        draw_result();

    if (s_toast_t > 0) {
        u8 a = s_toast_t < 0.4f ? (u8)(255 * s_toast_t / 0.4f) : 255;
        gfx_text(200, 218, 13, RGBA(238, 214, 150, a), TEXT_CENTER, "%s", s_toast);
    } else {
        gfx_text(200, 220, 11, C_TEXT_HINT, TEXT_CENTER,
                 "A: grab/drop   X: encyclopedia   Y: hint (%d)   R: palette   START: menu",
                 s_hints ? s_hints->banked : 0);
    }
}
