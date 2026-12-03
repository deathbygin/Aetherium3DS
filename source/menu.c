#include "menu.h"

#include "colors.h"

#define PANEL_X 50
#define PANEL_Y 34
#define PANEL_W 220
#define PANEL_H 166
#define BTN_X   70
#define BTN_W   180
#define BTN_H   30
#define BTN_Y0  70
#define BTN_DY  40

typedef struct {
    const char* label;
    MenuAction action;
} MenuItem;

static const MenuItem MAIN_ITEMS[] = {
    { "Resume", MENU_RESUME },
    { "Start over", MENU_NEW_GAME },
    { "Save & quit", MENU_QUIT },
};
static const MenuItem CONFIRM_ITEMS[] = {
    { "Cancel", MENU_RESUME },
    { "Erase and start over", MENU_NEW_GAME },
};

static bool s_open;
static bool s_confirm;
static int s_sel;

void menu_open(void)
{
    s_open = true;
    s_confirm = false;
    s_sel = 0;
}

bool menu_is_open(void)
{
    return s_open;
}

static int item_count(void)
{
    return s_confirm ? 2 : 3;
}

static const MenuItem* items(void)
{
    return s_confirm ? CONFIRM_ITEMS : MAIN_ITEMS;
}

static float btn_y(int i)
{
    return BTN_Y0 + (s_confirm ? 30 : 0) + i * BTN_DY;
}

static MenuAction choose(int i)
{
    MenuAction a = items()[i].action;
    if (a == MENU_NEW_GAME && !s_confirm) {
        s_confirm = true;
        s_sel = 0;  // default to the safe choice
        return MENU_NONE;
    }
    if (a == MENU_RESUME && s_confirm) {
        s_confirm = false;
        s_sel = 1;
        return MENU_NONE;
    }
    s_open = false;
    return a;
}

MenuAction menu_input(u32 down)
{
    if (!s_open)
        return MENU_NONE;
    int n = item_count();
    if (down & (KEY_DUP | KEY_CPAD_UP))
        s_sel = (s_sel + n - 1) % n;
    if (down & (KEY_DDOWN | KEY_CPAD_DOWN))
        s_sel = (s_sel + 1) % n;
    if (down & KEY_A)
        return choose(s_sel);
    if (down & (KEY_B | KEY_START)) {
        if (s_confirm) {
            s_confirm = false;
            s_sel = 1;
            return MENU_NONE;
        }
        s_open = false;
        return MENU_RESUME;
    }
    if (down & KEY_TOUCH) {
        touchPosition t;
        hidTouchRead(&t);
        for (int i = 0; i < n; i++)
            if (t.px >= BTN_X && t.px < BTN_X + BTN_W && t.py >= btn_y(i) && t.py < btn_y(i) + BTN_H)
                return choose(i);
    }
    return MENU_NONE;
}

void menu_draw(void)
{
    if (!s_open)
        return;
    gfx_rect(0, 0, BOTTOM_W, SCREEN_H, RGBA(8, 6, 16, 170));
    gfx_panel(PANEL_X, PANEL_Y, PANEL_W, PANEL_H, C_PANEL, C_PANEL_LN);
    if (s_confirm) {
        gfx_text(160, PANEL_Y + 10, 13, C_GOLD, TEXT_CENTER, "Start over?");
        gfx_text(160, PANEL_Y + 32, 12, C_TEXT_BODY, TEXT_CENTER, "All your discoveries will be lost.");
    } else {
        gfx_text(160, PANEL_Y + 10, 13, C_GOLD, TEXT_CENTER, "PAUSED");
    }
    for (int i = 0; i < item_count(); i++) {
        bool sel = i == s_sel;
        float y = btn_y(i);
        gfx_panel(BTN_X, y, BTN_W, BTN_H, sel ? C_SLOT : C_TRAY, sel ? C_GOLD : C_PANEL_LN);
        gfx_text(160, y + 7, 14, sel ? C_TEXT : C_TEXT_DIM, TEXT_CENTER, "%s", items()[i].label);
    }
}
