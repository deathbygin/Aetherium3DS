#include "palpage.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "audio.h"
#include "codex.h"
#include "colors.h"
#include "play.h"
#include "title.h"

// Header
#define SEARCH_X  4
#define SEARCH_W  178
#define HEAD_Y    4
#define HEAD_H    20
#define SORT_X    186
#define SORT_W    78
#define CLOSE_X   268
#define CLOSE_W   48
// Grid
#define COLS      7
#define CELL      40
#define GRID_X    16
#define GRID_Y    30
#define GRID_ROWS 4
#define GRID_H    (GRID_ROWS * CELL)  // ends at y 190
#define DRAG_SLOP 6.0f
#define HOLD_TIME 0.35f               // seconds before a press picks the element up
#define MSG_TIME  2.2f

static const GameState* s_game;
static Palette* s_pal;
static bool s_open;
static CodexSort s_sort = SORT_FOUND;
static char s_query[PALETTE_QUERY_MAX + 1];
static ElementId s_list[ELEMENT_COUNT];
static int s_count;
static int s_sel;  // index into s_list
static float s_scroll;
static float s_time;
static ElementId s_added = ELEMENT_NONE;
static float s_added_t;
static char s_msg[64];
static float s_msg_t;

// Touch
static bool s_touching, s_scrolling;
static float s_touch_x0, s_touch_y0, s_scroll0, s_hold_t;
static int s_touch_cell;
static touchPosition s_touch;

// Dragging an element towards the toolbar (touch), or choosing a slot (buttons)
static bool s_dragging;
static ElementId s_drag_el;
static float s_drag_x, s_drag_y;
static int s_slot_pick = -1;  // >= 0 while choosing a slot with the buttons

void palpage_init(const GameState* g, Palette* p)
{
    s_game = g;
    s_pal = p;
}

static int total_rows(void)
{
    return (s_count + COLS - 1) / COLS;
}

static float max_scroll(void)
{
    float m = total_rows() * CELL - GRID_H;
    return m > 0 ? m : 0;
}

static void clamp_scroll(void)
{
    if (s_scroll > max_scroll()) s_scroll = max_scroll();
    if (s_scroll < 0) s_scroll = 0;
}

static void scroll_to_selection(void)
{
    float top = (s_sel / COLS) * CELL;
    if (top < s_scroll)
        s_scroll = top;
    if (top + CELL > s_scroll + GRID_H)
        s_scroll = top + CELL - GRID_H;
    clamp_scroll();
}

static ElementId selected(void)
{
    return s_count > 0 ? s_list[s_sel] : ELEMENT_NONE;
}

static void rebuild(ElementId keep)
{
    ElementId all[ELEMENT_COUNT];
    codex_build(s_game, s_sort, all);
    s_count = palette_filter(all, ELEMENT_COUNT, s_game, s_query, s_list);
    s_sel = 0;
    for (int i = 0; i < s_count; i++)
        if (s_list[i] == keep)
            s_sel = i;
    clamp_scroll();
    scroll_to_selection();
}

void palpage_open(void)
{
    s_open = true;
    s_touching = s_scrolling = s_dragging = false;
    s_slot_pick = -1;
    s_msg_t = 0;
    s_scroll = 0;
    rebuild(ELEMENT_NONE);
    audio_play(SFX_CLICK);
}

bool palpage_is_open(void)
{
    return s_open;
}

void palpage_message(const char* msg)
{
    snprintf(s_msg, sizeof(s_msg), "%s", msg);
    s_msg_t = MSG_TIME;
}

static bool in_rect(float px, float py, float x, float y, float w, float h)
{
    return px >= x && px < x + w && py >= y && py < y + h;
}

static int cell_at(float px, float py)
{
    if (!in_rect(px, py, GRID_X, GRID_Y, COLS * CELL, GRID_H))
        return -1;
    int i = (int)((py - GRID_Y + s_scroll) / CELL) * COLS + (int)((px - GRID_X) / CELL);
    return i < s_count ? i : -1;
}

static PalPageAction close_page(void)
{
    s_open = false;
    audio_play(SFX_CLICK);
    return PALPAGE_CLOSE;
}

static PalPageAction add(int i, ElementId* added)
{
    s_sel = i;
    *added = s_list[i];
    s_added = s_list[i];
    s_added_t = 0.5f;
    char msg[64];
    snprintf(msg, sizeof(msg), "Added %s to the workspace.", g_elements[s_list[i]].name);
    palpage_message(msg);
    return PALPAGE_ADD;  // play.c makes the drop sound
}

static PalPageAction assign(int slot, ElementId e)
{
    palette_assign(s_pal, slot, e);
    audio_play(SFX_DROP);
    char msg[64];
    snprintf(msg, sizeof(msg), "%s is in slot %d.", g_elements[e].name, slot + 1);
    palpage_message(msg);
    return PALPAGE_CHANGED;
}

static void cycle_sort(void)
{
    s_sort = (CodexSort)((s_sort + 1) % SORT_COUNT);
    rebuild(selected());
    audio_play(SFX_CLICK);
}

static void open_search(void)
{
    SwkbdState kb;
    char buf[PALETTE_QUERY_MAX + 1];
    swkbdInit(&kb, SWKBD_TYPE_NORMAL, 3, PALETTE_QUERY_MAX);
    swkbdSetHintText(&kb, "Search elements");
    swkbdSetInitialText(&kb, s_query);
    swkbdSetButton(&kb, SWKBD_BUTTON_LEFT, "Cancel", false);
    swkbdSetButton(&kb, SWKBD_BUTTON_MIDDLE, "Clear", true);
    swkbdSetButton(&kb, SWKBD_BUTTON_RIGHT, "Search", true);
    SwkbdButton b = swkbdInputText(&kb, buf, sizeof(buf));
    if (b == SWKBD_BUTTON_RIGHT)
        snprintf(s_query, sizeof(s_query), "%s", buf);
    else if (b == SWKBD_BUTTON_MIDDLE)
        s_query[0] = '\0';
    else
        return;
    s_scroll = 0;
    rebuild(selected());
}

static void move_sel(int delta)
{
    if (s_count == 0)
        return;
    int n = s_sel + delta;
    if (n < 0) n = 0;
    if (n >= s_count) n = s_count - 1;
    if (n != s_sel)
        audio_play(SFX_CLICK);
    s_sel = n;
    scroll_to_selection();
}

// Buttons: choosing a toolbar slot for the selected element.
static PalPageAction slot_pick_input(u32 down)
{
    if (down & (KEY_DLEFT | KEY_CPAD_LEFT) && s_slot_pick > 0) {
        s_slot_pick--;
        audio_play(SFX_CLICK);
    }
    if (down & (KEY_DRIGHT | KEY_CPAD_RIGHT) && s_slot_pick < PALETTE_SLOTS - 1) {
        s_slot_pick++;
        audio_play(SFX_CLICK);
    }
    if (down & KEY_A) {
        int slot = s_slot_pick;
        s_slot_pick = -1;
        return assign(slot, selected());
    }
    if (down & (KEY_B | KEY_X)) {
        s_slot_pick = -1;
        audio_play(SFX_CLICK);
    }
    return PALPAGE_NONE;
}

static PalPageAction touch_input(u32 down, u32 held, u32 up, ElementId* added)
{
    if (down & KEY_TOUCH) {
        hidTouchRead(&s_touch);
        float px = s_touch.px, py = s_touch.py;
        if (py < GRID_Y - 2) {  // header
            if (in_rect(px, py, SEARCH_X + SEARCH_W - 20, HEAD_Y, 20, HEAD_H) && s_query[0]) {
                s_query[0] = '\0';  // the x in the search box
                rebuild(selected());
                audio_play(SFX_CLICK);
            } else if (in_rect(px, py, SEARCH_X, HEAD_Y, SEARCH_W, HEAD_H)) {
                audio_play(SFX_CLICK);
                open_search();
            } else if (in_rect(px, py, SORT_X, HEAD_Y, SORT_W, HEAD_H)) {
                cycle_sort();
            } else if (in_rect(px, py, CLOSE_X, HEAD_Y, CLOSE_W, HEAD_H)) {
                return close_page();
            }
            return PALPAGE_NONE;
        }
        if (py >= TRAY_Y) {  // toolbar: the Palette button closes the page
            if (toolbar_slot_at(px, py) == BAR_PALETTE)
                return close_page();
            return PALPAGE_NONE;
        }
        s_touching = true;
        s_scrolling = false;
        s_hold_t = 0;
        s_touch_x0 = px;
        s_touch_y0 = py;
        s_scroll0 = s_scroll;
        s_touch_cell = cell_at(px, py);
        return PALPAGE_NONE;
    }
    if ((held & KEY_TOUCH) && s_touching) {
        hidTouchRead(&s_touch);
        float dx = s_touch.px - s_touch_x0, dy = s_touch.py - s_touch_y0;
        if (s_dragging) {
            s_drag_x = s_touch.px;
            s_drag_y = s_touch.py;
        } else {
            if (!s_scrolling && fabsf(dy) + fabsf(dx) > DRAG_SLOP)
                s_scrolling = true;
            if (s_scrolling) {
                s_scroll = s_scroll0 - dy;
                clamp_scroll();
            }
        }
        return PALPAGE_NONE;
    }
    if ((up & KEY_TOUCH) && s_touching) {
        s_touching = false;
        if (s_dragging) {  // touch reads 0,0 on release: use the last position
            s_dragging = false;
            int slot = toolbar_slot_at(s_drag_x, s_drag_y);
            if (slot >= 0 && slot < PALETTE_SLOTS)
                return assign(slot, s_drag_el);
            return PALPAGE_NONE;
        }
        if (!s_scrolling && s_touch_cell >= 0)
            return add(s_touch_cell, added);
    }
    return PALPAGE_NONE;
}

PalPageAction palpage_input(u32 down, u32 held, u32 up, ElementId* added)
{
    if (!s_open)
        return PALPAGE_NONE;
    if (s_slot_pick >= 0)
        return slot_pick_input(down);
    if (!s_touching) {
        if (down & (KEY_B | KEY_R | KEY_START))
            return close_page();
        if (down & (KEY_DRIGHT | KEY_CPAD_RIGHT)) move_sel(+1);
        if (down & (KEY_DLEFT | KEY_CPAD_LEFT))   move_sel(-1);
        if (down & (KEY_DDOWN | KEY_CPAD_DOWN))   move_sel(+COLS);
        if (down & (KEY_DUP | KEY_CPAD_UP))       move_sel(-COLS);
        if (down & KEY_Y)
            cycle_sort();
        if (down & KEY_SELECT)
            open_search();
        if ((down & KEY_A) && s_count > 0)
            return add(s_sel, added);
        if ((down & KEY_X) && s_count > 0) {
            int cur = palette_slot_of(s_pal, selected());
            s_slot_pick = cur >= 0 ? cur : 0;
            audio_play(SFX_PICK);
            return PALPAGE_NONE;
        }
    }
    return touch_input(down, held, up, added);
}

void palpage_update(float dt)
{
    s_time += dt;
    if (s_added_t > 0)
        s_added_t -= dt;
    if (s_msg_t > 0)
        s_msg_t -= dt;
    // A press that stays still long enough picks the element up.
    if (s_touching && !s_scrolling && !s_dragging && s_touch_cell >= 0) {
        s_hold_t += dt;
        if (s_hold_t >= HOLD_TIME) {
            s_dragging = true;
            s_drag_el = s_list[s_touch_cell];
            s_sel = s_touch_cell;
            s_drag_x = s_touch.px;
            s_drag_y = s_touch.py;
            audio_play(SFX_PICK);
        }
    }
}

// --- Top screen --------------------------------------------------------------------
void palpage_draw_top(void)
{
    gfx_vgradient(0, 0, TOP_W, SCREEN_H, C_TOP_A, C_TOP_B);
    title_draw_stars(TOP_W, SCREEN_H, s_time, 0.45f);
    gfx_text(10, 5, 16, C_GOLD, TEXT_LEFT, "PALETTE");
    gfx_text(390, 6, 13, C_TEXT_DIM, TEXT_RIGHT, "%d / %d discovered", s_game->count, ELEMENT_COUNT);
    gfx_rect(10, 27, 380, 3, C_RULE);
    gfx_rect(10, 27, 380.0f * s_game->count / ELEMENT_COUNT, 3, C_GOLD);

    gfx_panel(20, 38, 360, 118, C_PANEL, C_PANEL_LN);
    ElementId e = s_dragging ? s_drag_el : selected();
    if (e != ELEMENT_NONE) {
        const ElementInfo* info = &g_elements[e];
        const CategoryInfo* cat = &g_categories[info->category];
        gfx_icon_centered(e, 72, 97, 2.0f);
        gfx_text(124, 48, 24, C_TEXT, TEXT_LEFT, "%s", info->name);
        gfx_rect(124, 80, 10, 10, gfx_rgb24(cat->color));
        gfx_text(139, 78, 12, C_TEXT_DIM, TEXT_LEFT, "%s", cat->name);
        int slot = palette_slot_of(s_pal, e);
        if (slot >= 0)
            gfx_text(370, 78, 12, C_GOLD, TEXT_RIGHT, "In toolbar slot %d", slot + 1);
        gfx_text_wrap(124, 100, 13, C_TEXT_BODY, 240, info->description);
    } else {
        gfx_text(200, 88, 14, C_TEXT_DIM, TEXT_CENTER, "No elements match \"%s\".", s_query);
    }

    if (s_slot_pick >= 0)
        gfx_text(200, 166, 14, C_GOLD, TEXT_CENTER, "Choose a toolbar slot: Left / Right, then A");
    else if (s_dragging)
        gfx_text(200, 166, 14, C_GOLD, TEXT_CENTER, "Drop it on a toolbar slot");
    else if (s_msg_t > 0)
        gfx_text(200, 166, 14, RGBA(238, 214, 150, (u8)(s_msg_t < 0.4f ? 255 * s_msg_t / 0.4f : 255)), TEXT_CENTER,
                 "%s", s_msg);
    else
        gfx_text(200, 166, 13, C_TEXT_BODY, TEXT_CENTER, "Tap to add to the workspace. Hold and drag to the toolbar.");

    gfx_text(200, 205, 11, C_TEXT_HINT, TEXT_CENTER, "D-pad: browse   A: add   X: put in toolbar   Y: sort");
    gfx_text(200, 220, 11, C_TEXT_HINT, TEXT_CENTER, "SELECT: search   B: close");
}

// --- Bottom screen -----------------------------------------------------------------
void palpage_draw_bottom(void)
{
    gfx_rect(0, 0, BOTTOM_W, SCREEN_H, C_WORK);

    for (int i = 0; i < s_count; i++) {
        float x = GRID_X + (i % COLS) * CELL;
        float y = GRID_Y + (i / COLS) * CELL - s_scroll;
        if (y + CELL <= GRID_Y || y >= GRID_Y + GRID_H)
            continue;
        ElementId e = s_list[i];
        bool sel = i == s_sel;
        bool flash = e == s_added && s_added_t > 0;
        bool held = s_dragging && e == s_drag_el;
        u32 border = flash ? C_GOLD : sel ? C_GOLD_DIM : C_PANEL_LN;
        gfx_panel(x + 2, y + 2, CELL - 4, CELL - 4, held ? C_TRAY : C_SLOT, border);
        if (!held)
            gfx_icon(e, x + 4, y + 4, 1.0f);
        if (palette_slot_of(s_pal, e) >= 0)
            gfx_rect(x + CELL - 9, y + 5, 4, 4, C_GOLD);  // marks elements on the toolbar
    }
    if (s_count == 0)
        gfx_text(160, 100, 13, C_TEXT_HINT, TEXT_CENTER, "No elements match \"%s\".", s_query);

    // Cover the rows scrolled past the edges, then the chrome
    gfx_rect(0, 0, BOTTOM_W, GRID_Y, C_WORK);
    gfx_rect(0, GRID_Y + GRID_H, BOTTOM_W, TRAY_Y - GRID_Y - GRID_H, C_WORK);

    gfx_panel(SEARCH_X, HEAD_Y, SEARCH_W, HEAD_H, C_TRAY, s_query[0] ? C_GOLD_DIM : C_PANEL_LN);
    if (s_query[0]) {
        gfx_text(SEARCH_X + 6, HEAD_Y + 3, 12, C_TEXT, TEXT_LEFT, "%s", s_query);
        gfx_text(SEARCH_X + SEARCH_W - 10, HEAD_Y + 2, 13, C_TEXT_DIM, TEXT_CENTER, "x");
    } else {
        gfx_text(SEARCH_X + 6, HEAD_Y + 3, 12, C_TEXT_HINT, TEXT_LEFT, "Search...");
    }
    gfx_panel(SORT_X, HEAD_Y, SORT_W, HEAD_H, C_TRAY, C_PANEL_LN);
    gfx_text(SORT_X + SORT_W / 2, HEAD_Y + 3, 12, C_TEXT_DIM, TEXT_CENTER, "Sort: %s", codex_sort_name(s_sort));
    gfx_panel(CLOSE_X, HEAD_Y, CLOSE_W, HEAD_H, C_TRAY, C_PANEL_LN);
    gfx_text(CLOSE_X + CLOSE_W / 2, HEAD_Y + 3, 12, C_TEXT_DIM, TEXT_CENTER, "Close");

    if (max_scroll() > 0) {
        float knob = GRID_H * GRID_ROWS / (float)total_rows();
        float ky = GRID_Y + (GRID_H - knob) * (s_scroll / max_scroll());
        gfx_rect(BOTTOM_W - 14, GRID_Y, 3, GRID_H, C_TRAY);
        gfx_rect(BOTTOM_W - 14, ky, 3, knob, C_TEXT_HINT);
    }

    int hover = s_slot_pick;
    if (s_dragging)
        hover = toolbar_slot_at(s_drag_x, s_drag_y);
    if (hover >= PALETTE_SLOTS)
        hover = -1;
    toolbar_draw(s_pal, hover, true);

    if (s_dragging) {
        float x = (int)s_drag_x - ICON_SIZE / 2, y = (int)s_drag_y - ICON_SIZE / 2 - 6;
        C2D_DrawEllipseSolid(x + 4, y + ICON_SIZE + 4, 0.5f, ICON_SIZE - 8, 6, C_SHADOW);
        gfx_icon(s_drag_el, x, y, 1.0f);
    }
}
