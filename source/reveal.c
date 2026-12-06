// The reveal: see reveal.h.
#include "reveal.h"

#include <math.h>

#include "audio.h"
#include "gfx.h"
#include "layout.h"
#include "map.h"
#include "theme.h"
#include "ui.h"

#define RV_WAIT      1.0f   // due this long (and quiet) before it starts
#define RV_QUAKE     0.8f   // shaking before the dialog appears
#define RV_FADE      0.6f   // each way, to the Map
#define RV_RUMBLE    2.4f   // the rumble starts again this often while the ground shakes
#define RV_SHAKE_PX  2.6f   // how far the screens shake at most
#define RV_MIN_READ  0.4f   // the dialog stays this long before a press closes it

// The dialog
#define RV_DLG_X  30
#define RV_DLG_W  (BOTTOM_W - 2 * RV_DLG_X)
#define RV_DLG_H  92
#define RV_DLG_Y  ((SCREEN_H - RV_DLG_H) / 2)
#define RV_BTN_W  110
#define RV_BTN_H  24
#define RV_BTN_X  ((BOTTOM_W - RV_BTN_W) / 2)
#define RV_BTN_Y  (RV_DLG_Y + RV_DLG_H - RV_BTN_H - 12)
#define ID_LOOK   UI_ID_REVEAL0

typedef enum {
    RV_IDLE,
    RV_QUAKING,   // the ground shakes
    RV_DIALOG,    // "Something is happening on the map!"
    RV_FADE_OUT,  // to black, still shaking
    RV_FADE_IN,   // the Map, fog lifting
    RV_ON_MAP,    // until the fog has gone
} Phase;

static GameState* s_game;
static const VisitState* s_visit;
static const MarketState* s_market;
static Phase s_phase;
static PlaceId s_place = PLACE_NONE;
static float s_t;       // in this phase
static float s_clock;   // since the reveal started (for the shake)
static float s_rumble;  // until the rumble starts again
static float s_wait;    // how long a reveal has been due

void reveal_init(GameState* g, const VisitState* v, const MarketState* m)
{
    s_game = g;
    s_visit = v;
    s_market = m;
    s_phase = RV_IDLE;
    s_wait = 0;
}

bool reveal_active(void)
{
    return s_phase != RV_IDLE;
}

bool reveal_blocking(void)
{
    return s_phase == RV_QUAKING || s_phase == RV_DIALOG || s_phase == RV_FADE_OUT || s_phase == RV_FADE_IN;
}

int reveal_phase(void)
{
    return (int)s_phase;
}

static void go(Phase p)
{
    s_phase = p;
    s_t = 0;
}

// How hard the ground shakes now, 0..1.
static float strength(void)
{
    switch (s_phase) {
    case RV_QUAKING:  return s_t < 0.3f ? s_t / 0.3f : 1;
    case RV_DIALOG:
    case RV_FADE_OUT:
    case RV_FADE_IN:  return 1;
    case RV_ON_MAP:   return 1 - map_reveal_progress();
    default:          return 0;
    }
}

RevealEvent reveal_update(float dt, bool quiet)
{
    if (!s_game)
        return REVEAL_EV_NONE;
    if (s_phase == RV_IDLE) {
        PlaceId due = place_reveal_due(s_game);
        s_wait = due != PLACE_NONE && quiet ? s_wait + dt : 0;
        if (s_wait < RV_WAIT)
            return REVEAL_EV_NONE;
        s_place = due;
        s_wait = 0;
        s_clock = 0;
        s_rumble = 0;
        go(RV_QUAKING);
    }
    s_t += dt;
    s_clock += dt;
    // the rumble goes on while the ground shakes hard
    s_rumble -= dt;
    if (s_rumble <= 0 && strength() > 0.5f) {
        audio_play(SFX_RUMBLE);
        s_rumble = RV_RUMBLE;
    }

    RevealEvent ev = REVEAL_EV_NONE;
    switch (s_phase) {
    case RV_QUAKING:
        if (s_t >= RV_QUAKE) {
            audio_play(SFX_HINT);
            go(RV_DIALOG);
        }
        break;
    case RV_FADE_OUT:
        if (s_t >= RV_FADE) {  // black: the fog lifts on the Map from here
            place_reveal(s_game, s_place);
            map_open(s_game, s_visit, s_market, PLACE_NONE);
            map_reveal(s_place);
            ev = REVEAL_EV_SAVE;
            go(RV_FADE_IN);
        }
        break;
    case RV_FADE_IN:
        if (s_t >= RV_FADE)
            go(RV_ON_MAP);
        break;
    case RV_ON_MAP:
        if (!map_revealing())
            go(RV_IDLE);
        break;
    default:
        break;
    }
    return ev;
}

void reveal_input(u32 down)
{
    if (s_phase != RV_DIALOG || s_t < RV_MIN_READ)
        return;
    bool close = (down & (KEY_A | KEY_B)) != 0;
    if (down & KEY_TOUCH) {
        touchPosition t;
        hidTouchRead(&t);
        close |= t.px >= RV_BTN_X && t.px < RV_BTN_X + RV_BTN_W && t.py >= RV_BTN_Y && t.py < RV_BTN_Y + RV_BTN_H;
    }
    if (!close)
        return;
    ui_press(ID_LOOK);
    audio_play(SFX_CLICK);
    go(RV_FADE_OUT);
}

void reveal_shake(float* dx, float* dy)
{
    float a = RV_SHAKE_PX * strength(), t = s_clock;
    *dx = roundf(a * (0.6f * sinf(t * 53) + 0.4f * sinf(t * 31 + 1.1f)));
    *dy = roundf(a * (0.6f * sinf(t * 47 + 2.3f) + 0.4f * sinf(t * 29 + 0.4f)));
}

float reveal_veil(void)
{
    switch (s_phase) {
    case RV_FADE_OUT: return s_t < RV_FADE ? s_t / RV_FADE : 1;
    case RV_FADE_IN:  return s_t < RV_FADE ? 1 - s_t / RV_FADE : 0;
    default:          return 0;
    }
}

void reveal_draw_bottom(void)
{
    if (s_phase != RV_DIALOG && s_phase != RV_FADE_OUT)
        return;
    float in = s_phase == RV_DIALOG && s_t < 0.25f ? s_t / 0.25f : 1;
    float y = RV_DLG_Y + (1 - in) * 8;
    ui_scrim(BOTTOM_W, SCREEN_H);
    ui_dialog(RV_DLG_X, y, RV_DLG_W, RV_DLG_H);
    gfx_text(BOTTOM_W / 2, y + 26, PLACE_REVEAL_TEXT_SIZE, T_INK_RED, TEXT_CENTER, "%s", PLACE_REVEAL_TEXT);
    ui_button(ID_LOOK, RV_BTN_X, y + RV_DLG_H - RV_BTN_H - 12, RV_BTN_W, RV_BTN_H, "Go and see", 13, UI_FOCUS);
}
