#include "menu.h"

#include "audio.h"
#include "colors.h"

#define PANEL_X 50
#define PANEL_Y 24
#define PANEL_W 220
#define PANEL_H 196
#define BTN_X   70
#define BTN_W   180
#define BTN_H   26
#define BTN_Y0  54
#define BTN_DY  32

typedef enum { ITEM_ACTION, ITEM_MUSIC, ITEM_SOUNDS } ItemKind;

typedef struct {
    const char* label;
    ItemKind kind;
    MenuAction action;
} MenuItem;

static const MenuItem MAIN_ITEMS[] = {
    { "Resume", ITEM_ACTION, MENU_RESUME },
    { "Music", ITEM_MUSIC, MENU_NONE },
    { "Sounds", ITEM_SOUNDS, MENU_NONE },
    { "Start over", ITEM_ACTION, MENU_NEW_GAME },
    { "Save & quit", ITEM_ACTION, MENU_QUIT },
};
static const MenuItem CONFIRM_ITEMS[] = {
    { "Cancel", ITEM_ACTION, MENU_RESUME },
    { "Erase and start over", ITEM_ACTION, MENU_NEW_GAME },
};
#define MAIN_COUNT    ((int)(sizeof(MAIN_ITEMS) / sizeof(MAIN_ITEMS[0])))
#define CONFIRM_COUNT ((int)(sizeof(CONFIRM_ITEMS) / sizeof(CONFIRM_ITEMS[0])))
#define START_OVER    3  // index of "Start over" in MAIN_ITEMS

static bool s_open;
static bool s_confirm;
static int s_sel;
static Settings* s_settings;

void menu_open(Settings* settings)
{
    s_open = true;
    s_confirm = false;
    s_sel = 0;
    s_settings = settings;
    audio_play(SFX_CLICK);
}

bool menu_is_open(void)
{
    return s_open;
}

static int item_count(void)
{
    return s_confirm ? CONFIRM_COUNT : MAIN_COUNT;
}

static const MenuItem* items(void)
{
    return s_confirm ? CONFIRM_ITEMS : MAIN_ITEMS;
}

static float btn_y(int i)
{
    return BTN_Y0 + (s_confirm ? 40 : 0) + i * BTN_DY;
}

static int* volume_of(const MenuItem* it)
{
    if (it->kind == ITEM_MUSIC)
        return &s_settings->music_vol;
    if (it->kind == ITEM_SOUNDS)
        return &s_settings->sfx_vol;
    return NULL;
}

// Steps a volume row by delta (in VOLUME_STEP units); wrap lets A cycle 100 -> 0.
static MenuAction adjust(int i, int delta, bool wrap)
{
    int* v = volume_of(&items()[i]);
    if (!v)
        return MENU_NONE;
    int n = *v + delta * VOLUME_STEP;
    if (wrap && n > VOLUME_MAX)
        n = 0;
    n = settings_clamp_volume(n < 0 ? 0 : n);
    if (n == *v)
        return MENU_NONE;
    *v = n;
    return MENU_SETTINGS;  // main applies the volume, then the click below is heard at the new level
}

static MenuAction choose(int i)
{
    const MenuItem* it = &items()[i];
    if (it->kind != ITEM_ACTION)
        return adjust(i, +1, true);
    audio_play(SFX_CLICK);
    MenuAction a = it->action;
    if (a == MENU_NEW_GAME && !s_confirm) {
        s_confirm = true;
        s_sel = 0;  // default to the safe choice
        return MENU_NONE;
    }
    if (a == MENU_RESUME && s_confirm) {
        s_confirm = false;
        s_sel = START_OVER;
        return MENU_NONE;
    }
    s_open = false;
    return a;
}

static void move(int delta)
{
    int n = item_count();
    s_sel = (s_sel + n + delta) % n;
    audio_play(SFX_CLICK);
}

MenuAction menu_input(u32 down)
{
    if (!s_open)
        return MENU_NONE;
    if (down & (KEY_DUP | KEY_CPAD_UP))
        move(-1);
    if (down & (KEY_DDOWN | KEY_CPAD_DOWN))
        move(+1);
    if (down & (KEY_DLEFT | KEY_CPAD_LEFT))
        return adjust(s_sel, -1, false);
    if (down & (KEY_DRIGHT | KEY_CPAD_RIGHT))
        return adjust(s_sel, +1, false);
    if (down & KEY_A)
        return choose(s_sel);
    if (down & (KEY_B | KEY_START)) {
        audio_play(SFX_CLICK);
        if (s_confirm) {
            s_confirm = false;
            s_sel = START_OVER;
            return MENU_NONE;
        }
        s_open = false;
        return MENU_RESUME;
    }
    if (down & KEY_TOUCH) {
        touchPosition t;
        hidTouchRead(&t);
        for (int i = 0; i < item_count(); i++) {
            if (t.px < BTN_X || t.px >= BTN_X + BTN_W || t.py < btn_y(i) || t.py >= btn_y(i) + BTN_H)
                continue;
            s_sel = i;
            if (items()[i].kind != ITEM_ACTION)  // left half quieter, right half louder
                return adjust(i, t.px < BTN_X + BTN_W / 2 ? -1 : +1, false);
            return choose(i);
        }
    }
    return MENU_NONE;
}

static void draw_volume(float y, bool sel, const char* label, int vol)
{
    u32 tc = sel ? C_TEXT : C_TEXT_DIM;
    gfx_text(BTN_X + 10, y + 6, 13, tc, TEXT_LEFT, "%s", label);
    gfx_text(BTN_X + 64, y + 6, 13, sel ? C_GOLD : C_TEXT_DIM, TEXT_LEFT, "‹");
    gfx_text(BTN_X + BTN_W - 10, y + 6, 13, sel ? C_GOLD : C_TEXT_DIM, TEXT_RIGHT, "›");
    // 10-segment bar between the arrows
    float x0 = BTN_X + 76, seg = 8.4f;
    for (int i = 0; i < VOLUME_MAX / VOLUME_STEP; i++) {
        bool on = i < vol / VOLUME_STEP;
        gfx_rect(x0 + i * seg, y + 8, seg - 2, 10, on ? (sel ? C_GOLD : C_GOLD_DIM) : C_SHADOW);
    }
}

void menu_draw(void)
{
    if (!s_open)
        return;
    gfx_rect(0, 0, BOTTOM_W, SCREEN_H, RGBA(8, 6, 16, 170));
    gfx_panel(PANEL_X, PANEL_Y, PANEL_W, PANEL_H, C_PANEL, C_PANEL_LN);
    if (s_confirm) {
        gfx_text(160, PANEL_Y + 30, 13, C_GOLD, TEXT_CENTER, "Start over?");
        gfx_text(160, PANEL_Y + 52, 12, C_TEXT_BODY, TEXT_CENTER, "All your discoveries will be lost.");
    } else {
        gfx_text(160, PANEL_Y + 9, 13, C_GOLD, TEXT_CENTER, "PAUSED");
    }
    for (int i = 0; i < item_count(); i++) {
        const MenuItem* it = &items()[i];
        bool sel = i == s_sel;
        float y = btn_y(i);
        gfx_panel(BTN_X, y, BTN_W, BTN_H, sel ? C_SLOT : C_TRAY, sel ? C_GOLD : C_PANEL_LN);
        int* v = volume_of(it);
        if (v)
            draw_volume(y, sel, it->label, *v);
        else
            gfx_text(160, y + 5, 14, sel ? C_TEXT : C_TEXT_DIM, TEXT_CENTER, "%s", it->label);
    }
}
