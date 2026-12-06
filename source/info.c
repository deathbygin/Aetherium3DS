// Info page: see info.h.
#include "info.h"

#include "audio.h"
#include "gfx.h"
#include "info_text.h"
#include "layout.h"
#include "theme.h"
#include "ui.h"

// Bottom screen: a row of tabs, the tab's topics as buttons, Close at the foot.
#define TAB_Y     6
#define TAB_H     22
#define TAB_W     INFO_TAB_W
#define TAB_GAP   2
#define TAB_X0    ((BOTTOM_W - INFO_TABS * TAB_W - (INFO_TABS - 1) * TAB_GAP) / 2)
#define TOPIC_X   40
#define TOPIC_W   (BOTTOM_W - 2 * TOPIC_X)
#define TOPIC_Y0  42
#define TOPIC_H   22
#define TOPIC_DY  26
#define CLOSE_W   120
#define CLOSE_H   24
#define CLOSE_X   ((BOTTOM_W - CLOSE_W) / 2)
#define CLOSE_Y   (SCREEN_H - CLOSE_H - 12)

// Top screen: the topic on the paper card.
#define TEXT_X    (TOP_CARD_X + 18)
#define TITLE_Y   (TOP_CARD_Y + 12)
#define BODY_Y    (TOP_CARD_Y + 44)

enum { C_CLOSE, C_TAB0, C_TOPIC0 = C_TAB0 + INFO_TABS };  // ids: UI_ID_INFO0 + control
#define ID(c) (UI_ID_INFO0 + (c))

static bool s_open;
static int s_tab;
static int s_topic[INFO_TABS];  // the topic chosen in each tab

void info_open(void)
{
    s_open = true;
    audio_play(SFX_CLICK);
}

bool info_is_open(void)
{
    return s_open;
}

static float tab_x(int i)
{
    return TAB_X0 + i * (TAB_W + TAB_GAP);
}

static float topic_y(int i)
{
    return TOPIC_Y0 + i * TOPIC_DY;
}

static bool inside(const touchPosition* t, float x, float y, float w, float h)
{
    return t->px >= x && t->px < x + w && t->py >= y && t->py < y + h;
}

static void choose_tab(int i)
{
    i = (i + INFO_TABS) % INFO_TABS;
    if (i == s_tab)
        return;
    s_tab = i;
    ui_press(ID(C_TAB0 + i));
    audio_play(SFX_CLICK);
}

static void choose_topic(int i)
{
    int n = g_info_tabs[s_tab].count;
    i = (i + n) % n;
    if (i == s_topic[s_tab])
        return;
    s_topic[s_tab] = i;
    audio_play(SFX_CLICK);
}

void info_input(u32 down)
{
    if (!s_open)
        return;
    if (down & (KEY_B | KEY_START)) {
        ui_press(ID(C_CLOSE));
        audio_play(SFX_CLICK);
        s_open = false;
        return;
    }
    if (down & (KEY_L | KEY_DLEFT | KEY_CPAD_LEFT))
        choose_tab(s_tab - 1);
    if (down & (KEY_R | KEY_DRIGHT | KEY_CPAD_RIGHT))
        choose_tab(s_tab + 1);
    if (down & (KEY_DUP | KEY_CPAD_UP))
        choose_topic(s_topic[s_tab] - 1);
    if (down & (KEY_DDOWN | KEY_CPAD_DOWN))
        choose_topic(s_topic[s_tab] + 1);
    if (down & KEY_TOUCH) {
        touchPosition t;
        hidTouchRead(&t);
        if (inside(&t, CLOSE_X, CLOSE_Y, CLOSE_W, CLOSE_H)) {
            audio_play(SFX_CLICK);
            s_open = false;
            return;
        }
        for (int i = 0; i < INFO_TABS; i++)
            if (inside(&t, tab_x(i), TAB_Y, TAB_W, TAB_H))
                choose_tab(i);
        for (int i = 0; i < g_info_tabs[s_tab].count; i++)
            if (inside(&t, TOPIC_X, topic_y(i), TOPIC_W, TOPIC_H))
                choose_topic(i);
    }
}

void info_draw_top(void)
{
    const InfoTab* tab = &g_info_tabs[s_tab];
    const InfoTopic* tp = &tab->topics[s_topic[s_tab]];
    ui_desk();
    ui_header("INFO", tab->name, (float)(s_tab + 1) / INFO_TABS);
    ui_card(TOP_CARD_X, TOP_CARD_Y, TOP_CARD_W, TOP_CARD_H, 0);
    gfx_text(TEXT_X, TITLE_Y, INFO_TITLE_SIZE, T_INK_RED, TEXT_LEFT, "%s", tp->title);
    gfx_text(TOP_CARD_X + TOP_CARD_W - 18, TITLE_Y + 6, 11, T_INK_DIM, TEXT_RIGHT, "%d of %d",
             s_topic[s_tab] + 1, tab->count);
    gfx_text_wrap(TEXT_X, BODY_Y, INFO_TEXT_SIZE, T_INK, INFO_TEXT_W, tp->text);
    ui_text_shadow(200, TOP_FOOTER_Y + 1, 11, T_CREAM_DIM, TEXT_CENTER, "%s",
                   "L/R: tab   Up/Down: topic   B: close");
}

void info_draw_bottom(void)
{
    ui_mat();
    for (int i = 0; i < INFO_TABS; i++)
        ui_button(ID(C_TAB0 + i), tab_x(i), TAB_Y, TAB_W, TAB_H, g_info_tabs[i].name, 12,
                  i == s_tab ? UI_ACCENT : 0);
    const InfoTab* tab = &g_info_tabs[s_tab];
    for (int i = 0; i < tab->count; i++)
        ui_button(ID(C_TOPIC0 + i), TOPIC_X, topic_y(i), TOPIC_W, TOPIC_H, tab->topics[i].title, 13,
                  i == s_topic[s_tab] ? UI_FOCUS : 0);
    ui_button(ID(C_CLOSE), CLOSE_X, CLOSE_Y, CLOSE_W, CLOSE_H, "Close", 13, 0);
}
