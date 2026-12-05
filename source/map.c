// The Map: see map.h.
#include "map.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>

#include "audio.h"
#include "gfx.h"
#include "layout.h"
#include "map_shapes.h"
#include "market_ui.h"
#include "playcoin.h"
#include "theme.h"
#include "ui.h"

#define MP_CLOSE_X ((BOTTOM_W - MP_CLOSE_W) / 2)  // centred at the bottom of the map picture
#define MP_CLOSE_Y 212
#define MP_CLOSE_W 80
#define MP_CLOSE_H 22
#define MP_LABEL_H 13

// The top card
#define MP_TX      (TOP_CARD_X + 18)
#define MP_TR      (MP_TX + PLACE_TEXT_W)  // right edge of the text
#define MP_NAME_Y  (TOP_CARD_Y + 14)
#define MP_QUOTE_Y (TOP_CARD_Y + 38)
#define MP_DESC_Y  (TOP_CARD_Y + 68)
#define MP_STAT_Y  (TOP_CARD_Y + 118)
#define MP_STAT_DY 18
#define MP_STAT_COL (PLACE_TEXT_W / 2)

enum { C_CLOSE };  // ids: UI_ID_MAP0 + control
#define ID(c) (UI_ID_MAP0 + (c))

static bool s_open;
static const GameState* s_game;
static const VisitState* s_visit;
static const MarketState* s_market;
static PlaceId s_sel = PLACE_NONE;
static PlaceId s_target = PLACE_NONE;
static float s_t;
static bool s_coins_known;  // the Play Coins could be read (only when the Shack is open to visit)
static int s_coins;

void map_open(const GameState* g, const VisitState* v, const MarketState* m, PlaceId sel)
{
    s_game = g;
    s_visit = v;
    s_market = m;
    s_open = true;
    s_sel = sel;
    s_target = PLACE_NONE;
    s_t = 0;
    s_coins_known = place_unlocked(g, PLACE_SHACK) && playcoin_read(&s_coins);
}

bool map_is_open(void)
{
    return s_open;
}

PlaceId map_target(void)
{
    return s_target;
}

static MapAction close_map(void)
{
    audio_play(SFX_CLICK);
    s_open = false;
    return MAP_CLOSED;
}

// A tap (or A) on place p: the first highlights it, the second goes there.
static MapAction choose(PlaceId p)
{
    if (p != s_sel) {
        s_sel = p;
        audio_play(SFX_CLICK);
        return MAP_NONE;
    }
    if (!place_unlocked(s_game, p)) {
        audio_play(SFX_FIZZLE);
        return MAP_NONE;
    }
    if (p == PLACE_AETHERIUM)  // already there: back to the workbench
        return close_map();
    audio_play(SFX_CLICK);
    s_open = false;
    s_target = p;
    return MAP_ENTER;
}

static void step(int delta)
{
    s_sel = s_sel == PLACE_NONE ? (delta > 0 ? 0 : PLACE_COUNT - 1)
                                : (PlaceId)((s_sel + PLACE_COUNT + delta) % PLACE_COUNT);
    audio_play(SFX_CLICK);
}

MapAction map_input(u32 down)
{
    if (!s_open)
        return MAP_NONE;
    s_t += 1.0f / 60;
    if (down & (KEY_B | KEY_START | KEY_X)) {
        ui_press(ID(C_CLOSE));
        return close_map();
    }
    if (down & (KEY_DLEFT | KEY_CPAD_LEFT | KEY_DUP | KEY_CPAD_UP))
        step(-1);
    if (down & (KEY_DRIGHT | KEY_CPAD_RIGHT | KEY_DDOWN | KEY_CPAD_DOWN))
        step(+1);
    if ((down & KEY_A) && s_sel != PLACE_NONE)
        return choose(s_sel);
    if (down & KEY_TOUCH) {
        touchPosition t;
        hidTouchRead(&t);
        if (t.px >= MP_CLOSE_X && t.px < MP_CLOSE_X + MP_CLOSE_W && t.py >= MP_CLOSE_Y &&
            t.py < MP_CLOSE_Y + MP_CLOSE_H) {
            ui_press(ID(C_CLOSE));
            return close_map();
        }
        PlaceId p = place_at(t.px, t.py);
        if (p != PLACE_NONE)
            return choose(p);
        s_sel = PLACE_NONE;  // a tap on open land lets go
    }
    return MAP_NONE;
}

// --- Top screen ---------------------------------------------------------------------------------
static void stat(int i, const char* label, const char* fmt, ...) __attribute__((format(printf, 3, 4)));
static void stat(int i, const char* label, const char* fmt, ...)
{
    char value[32];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(value, sizeof(value), fmt, ap);
    va_end(ap);
    float x = MP_TX + (i % 2) * (MP_STAT_COL + 8), y = MP_STAT_Y + (i / 2) * MP_STAT_DY;
    float r = x + MP_STAT_COL - 8;
    gfx_text(x, y, 12, T_INK_DIM, TEXT_LEFT, "%s", label);
    gfx_text(r, y, 13, T_INK, TEXT_RIGHT, "%s", value);
    gfx_rect(x, y + 15, r - x, 1, T_PARCH_EDGE);
}

static int helped_total(void)
{
    int n = 0;
    for (int i = 0; i < VISITOR_COUNT; i++)
        n += s_visit->helped[i];
    return n;
}

static void place_stats(PlaceId p)
{
    const PlaceStats* ps = &s_game->places;
    switch (p) {
    case PLACE_AETHERIUM:
        stat(0, "Discoveries", "%d / %d", s_game->count, ELEMENT_COUNT);
        stat(1, "Recipes found", "%d / %d", s_game->recipes_found, RECIPE_COUNT);
        stat(2, "Elements woven", "%d", s_game->woven_count);
        stat(3, "Visitors helped", "%d", helped_total());
        break;
    case PLACE_SHACK:
        if (s_coins_known)
            stat(0, "Play Coins", "%d / %d", s_coins, PLAYCOIN_MAX);
        else
            stat(0, "Play Coins", "unknown");
        stat(1, "Coins given", "%d", ps->coins);
        stat(2, "Aether gained", "%d", ps->coins * PLAYCOIN_AETHER);
        break;
    case PLACE_MARKET: {
        long long min = (market_ms_to_tomorrow() + 59999) / 60000;
        stat(0, "In demand today", "%d / %d", market_left(s_market), MARKET_SLOTS);
        stat(1, "New demand in", "%dh %dm", (int)(min / 60), (int)(min % 60));
        stat(2, "Elements sold", "%d", ps->sold);
        stat(3, "Aether earned", "%d", ps->earned);
        break;
    }
    case PLACE_POOL:
        stat(0, "Elements shared", "%d", ps->shared);
        stat(1, "Elements scryed", "%d", ps->scryed);
        stat(2, "Woven elements", "%d", s_game->woven_count);
        break;
    default:
        break;
    }
}

void map_draw_top(void)
{
    ui_desk();
    char note[32];
    int found = places_unlocked(s_game);
    snprintf(note, sizeof(note), "%d of %d places found", found, PLACE_COUNT);
    ui_header("MAP", note, (float)found / PLACE_COUNT);
    ui_aether(LAYOUT_AETHER_X, LAYOUT_RIBBON_Y + 2, s_game->aether, 0, 0, 0);
    ui_card(TOP_CARD_X, TOP_CARD_Y, TOP_CARD_W, TOP_CARD_H, 0);

    const char* help;
    if (s_sel == PLACE_NONE) {
        gfx_text(MP_TX, MP_NAME_Y, 16, T_INK_RED, TEXT_LEFT, "The Map");
        gfx_text_wrap(MP_TX, MP_DESC_Y - 20, PLACE_TEXT_SIZE, T_INK, PLACE_TEXT_W,
                      "Tap a place to read about it, then tap it again to go there. More places "
                      "open up as you play.");
        help = "D-Pad: choose   B: close";
    } else {
        const PlaceInfo* pi = &g_places[s_sel];
        bool open = place_unlocked(s_game, s_sel);
        gfx_text(MP_TX, MP_NAME_Y, 16, T_INK_RED, TEXT_LEFT, "%s", pi->name);
        if (s_sel == PLACE_AETHERIUM)
            gfx_text(MP_TR, MP_NAME_Y + 3, 12, T_INK_DIM, TEXT_RIGHT, "You are here");
        else if (!open) {
            ui_padlock(MP_TR - 44, MP_NAME_Y + 9);
            gfx_text(MP_TR, MP_NAME_Y + 3, 12, T_INK_DIM, TEXT_RIGHT, "Locked");
        }
        gfx_text_wrap(MP_TX, MP_QUOTE_Y, PLACE_QUOTE_SIZE, T_INK_FAINT, PLACE_TEXT_W, pi->quote);
        if (open) {
            gfx_text_wrap(MP_TX, MP_DESC_Y, PLACE_TEXT_SIZE, T_INK, PLACE_TEXT_W, pi->desc);
            place_stats(s_sel);
            help = s_sel == PLACE_AETHERIUM ? "Tap again or A: back to the workbench   B: close"
                                            : "Tap again or A: go there   B: close";
        } else {
            gfx_text_wrap(MP_TX, MP_DESC_Y, PLACE_TEXT_SIZE, T_INK, PLACE_TEXT_W, pi->unlock);
            int have, need;
            place_progress(s_game, s_sel, &have, &need);
            gfx_text(MP_TX, MP_STAT_Y, 12, T_INK_DIM, TEXT_LEFT, "Discoveries: %d / %d", have, need);
            ui_progress(MP_TX, MP_STAT_Y + 18, PLACE_TEXT_W, (float)have / need);
            help = "D-Pad: choose   B: close";
        }
    }
    ui_text_shadow(200, TOP_FOOTER_Y + 1, 11, T_CREAM_DIM, TEXT_CENTER, "%s", help);
}

// --- Bottom screen ------------------------------------------------------------------------------
static void label(const PlaceInfo* pi, bool sel, bool open)
{
    float tw = gfx_text_width(11, pi->name), w = tw + 10;
    float x = (int)(pi->name_x - w / 2), y = pi->name_y - MP_LABEL_H / 2;
    gfx_rrect(x, y + 1, w, MP_LABEL_H, 3, T_SHADOW);
    gfx_rrect(x, y, w, MP_LABEL_H, 3, sel ? T_BRASS_DARK : T_PARCH_RIM);
    gfx_rrect(x + 1, y + 1, w - 2, MP_LABEL_H - 2, 2, sel ? T_BRASS_LIGHT : T_PARCH);
    gfx_text(x + 5, y + 1, 11, sel ? T_INK_RED : open ? T_INK : T_INK_DIM, TEXT_LEFT, "%s", pi->name);
}

static void fill_runs(const MapRun* r, int n, u32 color)
{
    for (int i = 0; i < n; i++)
        gfx_rect(r[i].x, r[i].y, r[i].w, 1, color);
}

void map_draw_bottom(void)
{
    gfx_art(UI_ART_MAP, 0, 0);
    for (int p = 0; p < PLACE_COUNT; p++) {
        const PlaceInfo* pi = &g_places[p];
        const MapShape* sh = &MAP_SHAPES[p];
        bool open = place_unlocked(s_game, (PlaceId)p), sel = p == s_sel;
        if (!open) {  // shown, but in shadow and padlocked
            fill_runs(sh->body, sh->n_body, T_MAP_VEIL);
            ui_padlock(pi->x + pi->w / 2.0f, pi->y + pi->h / 2.0f + 3);
        }
        if (sel) {  // a glow traced round the building's own edges
            float a = 0.8f + 0.2f * sinf(s_t * 5);
            fill_runs(sh->rim1, sh->n_rim1, T_MAP_GLOW_A((u8)(255 * a)));
            fill_runs(sh->rim2, sh->n_rim2, T_MAP_HALO_A((u8)(200 * a)));
        }
        label(pi, sel, open);
    }
    ui_button(ID(C_CLOSE), MP_CLOSE_X, MP_CLOSE_Y, MP_CLOSE_W, MP_CLOSE_H, "Close", 13, 0);
}
