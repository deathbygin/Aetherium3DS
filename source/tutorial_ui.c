// Tutorial tips on the bottom screen: see tutorial_ui.h.
#include "tutorial_ui.h"

#include "audio.h"
#include "gfx.h"
#include "layout.h"
#include "theme.h"
#include "ui.h"

#define TIP_DELAY 0.6f  // a dialog waits this long once it's due (lets a discovery land first)

// The dialog
#define DLG_X     30
#define DLG_W     (BOTTOM_W - 2 * DLG_X)
#define DLG_H     140
#define DLG_TEXT_X (DLG_X + (DLG_W - TIP_TEXT_W) / 2)
#define DLG_TEXT_Y 34
#define BTN_W     100
#define BTN_H     24
#define BTN_X     ((BOTTOM_W - BTN_W) / 2)

// The note for action tips: just above the toolbar
#define NOTE_W    (TIP_NOTE_W + 12)
#define NOTE_X    ((BOTTOM_W - NOTE_W) / 2)
#define NOTE_H    44
#define NOTE_Y    (TRAY_Y - NOTE_H - 6)

#define ID_GOT_IT UI_ID_TIP0

static TutorialState* s_state;
static TipId s_tip = TIP_NONE;
static float s_wait;     // how long the next dialog has been due
static float s_anim;     // since the tip appeared (fade in)
static bool s_covered;

void tutorial_ui_init(TutorialState* t)
{
    s_state = t;
    s_tip = TIP_NONE;
    s_wait = 0;
}

static void close_tip(void)
{
    tutorial_mark(s_state, s_tip);
    s_tip = TIP_NONE;
    s_wait = 0;
}

bool tutorial_ui_update(float dt, const TutorialFacts* f, bool covered, bool busy)
{
    if (!s_state)
        return false;
    s_covered = covered;
    s_anim += dt;
    uint32_t before = s_state->seen;

    if (s_tip != TIP_NONE && g_tips[s_tip].action && tutorial_action_done(s_tip, f))
        close_tip();
    if (s_tip == TIP_NONE) {
        TipId next = tutorial_next(s_state, f);
        if (next != TIP_NONE && g_tips[next].action) {
            s_tip = next;  // a note: up straight away, even under a drag
            s_anim = 0;
        } else if (next != TIP_NONE && !covered && !busy) {
            s_wait += dt;
            if (s_wait >= TIP_DELAY) {
                s_tip = next;
                s_anim = 0;
                audio_play(SFX_HINT);
            }
        } else {
            s_wait = 0;
        }
    }
    return s_state->seen != before;
}

bool tutorial_ui_blocking(void)
{
    return s_tip != TIP_NONE && !g_tips[s_tip].action;
}

TipId tutorial_ui_showing(void)
{
    return s_tip;
}

static float dlg_y(void);

bool tutorial_ui_input(u32 down)
{
    if (!tutorial_ui_blocking())
        return false;
    bool close = (down & (KEY_A | KEY_B)) != 0;
    if (down & KEY_TOUCH) {
        touchPosition t;
        hidTouchRead(&t);
        float by = dlg_y() + DLG_H - BTN_H - 12;
        close |= t.px >= BTN_X && t.px < BTN_X + BTN_W && t.py >= by && t.py < by + BTN_H;
    }
    if (!close || s_anim < 0.3f)  // a moment to see it before a stray press closes it
        return false;
    ui_press(ID_GOT_IT);
    audio_play(SFX_CLICK);
    close_tip();
    return true;
}

// What the tip is about, as a rectangle on the bottom screen (false: nothing to point at).
static bool target_of(TipId tip, float* x, float* y, float* w, float* h)
{
    int slot = -1;
    switch (tip) {
    case TIP_PLACE:   slot = 0; break;            // Fire
    case TIP_COMBINE: slot = 1; break;            // Water
    case TIP_PALETTE: slot = BAR_PALETTE; break;
    case TIP_HINT:
        *x = HINT_X, *y = BTN_ROW_Y, *w = HINT_W, *h = BTN_ROW_H;
        return true;
    case TIP_CLEAR:
        *x = CLEAR_X, *y = BTN_ROW_Y, *w = CLEAR_W, *h = BTN_ROW_H;
        return true;
    case TIP_MAP:
        *x = MAP_BTN_X, *y = BTN_ROW_Y, *w = MAP_BTN_W, *h = BTN_ROW_H;
        return true;
    default:
        return false;
    }
    *x = BAR_X0 + slot * BAR_STEP, *y = BAR_SLOT_Y, *w = BAR_SLOT, *h = BAR_SLOT;
    return true;
}

// The dialog keeps clear of what it points at.
static float dlg_y(void)
{
    float x, y, w, h;
    if (!target_of(s_tip, &x, &y, &w, &h))
        return (SCREEN_H - DLG_H) / 2;
    return y > SCREEN_H / 2 ? 26 : 62;
}

static void draw_ring(TipId tip)
{
    float x, y, w, h;
    if (target_of(tip, &x, &y, &w, &h))
        ui_target_ring(x - 3, y - 3, w + 6, h + 6, true);
}

static void draw_note(void)
{
    const TipInfo* tip = &g_tips[s_tip];
    float a = s_anim < 0.25f ? s_anim / 0.25f : 1;
    float y = NOTE_Y + (1 - a) * 6;
    ui_card(NOTE_X, y, NOTE_W, NOTE_H, UI_ON_FELT);
    gfx_text(NOTE_X + 6, y + 4, 12, T_INK_RED, TEXT_LEFT, "%s", tip->title);
    gfx_text_wrap(NOTE_X + 6, y + 18, TIP_TEXT_SIZE, T_INK, TIP_NOTE_W, tip->text);
    draw_ring(s_tip);
}

static void draw_dialog(void)
{
    const TipInfo* tip = &g_tips[s_tip];
    float y = dlg_y();
    ui_scrim(BOTTOM_W, SCREEN_H);
    draw_ring(s_tip);
    ui_dialog(DLG_X, y, DLG_W, DLG_H);
    gfx_text(BOTTOM_W / 2, y + 16, 13, T_INK_RED, TEXT_CENTER, "%s", tip->title);
    gfx_text_wrap(DLG_TEXT_X, y + DLG_TEXT_Y, TIP_TEXT_SIZE, T_INK, TIP_TEXT_W, tip->text);
    ui_button(ID_GOT_IT, BTN_X, y + DLG_H - BTN_H - 12, BTN_W, BTN_H, "Got it", 13, UI_FOCUS);
}

void tutorial_ui_draw(void)
{
    if (s_tip == TIP_NONE || s_covered)
        return;
    if (g_tips[s_tip].action)
        draw_note();
    else
        draw_dialog();
}
