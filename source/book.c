#include "book.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "audio.h"
#include "codex.h"
#include "ui.h"

// Grid on the bottom screen
#define COLS      7
#define CELL      40
#define GRID_X    20
#define GRID_Y    28
#define GRID_ROWS 4                       // rows visible
#define GRID_H    (GRID_ROWS * CELL)      // 160 -> ends at y 188
#define BAR_Y     196
#define BAR_H     36
#define SORT_X    6
#define SORT_W    112
#define PLACE_X   124
#define PLACE_W   92
#define CLOSE_X   222
#define CLOSE_W   92
#define DRAG_SLOP 6.0f

static const GameState* s_game;
static const HintState* s_hints;
static bool s_open;
static CodexSort s_sort = SORT_FOUND;
static ElementId s_list[ELEMENT_COUNT];
static int s_sel;
static float s_scroll;  // px scrolled down

// touch state
static bool s_touching, s_scrolling;
static float s_touch_y0, s_scroll0;
static touchPosition s_touch;

void book_init(const GameState* g, const HintState* h)
{
    s_game = g;
    s_hints = h;
}

static int total_rows(void)
{
    return (ELEMENT_COUNT + COLS - 1) / COLS;
}

static float max_scroll(void)
{
    float m = (float)(total_rows() - GRID_ROWS) * CELL;
    return m > 0 ? m : 0;
}

static void clamp_scroll(void)
{
    if (s_scroll < 0) s_scroll = 0;
    if (s_scroll > max_scroll()) s_scroll = max_scroll();
}

static void scroll_to_selection(void)
{
    float top = (float)(s_sel / COLS) * CELL;
    if (top < s_scroll)
        s_scroll = top;
    if (top + CELL > s_scroll + GRID_H)
        s_scroll = top + CELL - GRID_H;
    clamp_scroll();
}

static void rebuild(ElementId keep)
{
    codex_build(s_game, s_sort, s_list);
    s_sel = 0;
    for (int i = 0; i < ELEMENT_COUNT; i++)
        if (s_list[i] == keep)
            s_sel = i;
    scroll_to_selection();
}

void book_open(void)
{
    s_open = true;
    s_touching = s_scrolling = false;
    ElementId keep = s_game->order[s_game->count - 1];  // start on the latest discovery
    rebuild(keep);
    audio_play(SFX_CLICK);
}

bool book_is_open(void)
{
    return s_open;
}

static ElementId selected(void)
{
    return s_list[s_sel];
}

static void move_sel(int delta)
{
    int n = s_sel + delta;
    if (n < 0) n = 0;
    if (n >= ELEMENT_COUNT) n = ELEMENT_COUNT - 1;
    if (n != s_sel)
        audio_play(SFX_CLICK);
    s_sel = n;
    scroll_to_selection();
}

static bool in_rect(float px, float py, float x, float y, float w, float h)
{
    return px >= x && px < x + w && py >= y && py < y + h;
}

static int cell_at(float px, float py)
{
    if (!in_rect(px, py, GRID_X, GRID_Y, COLS * CELL, GRID_H))
        return -1;
    int col = (int)((px - GRID_X) / CELL);
    int row = (int)((py - GRID_Y + s_scroll) / CELL);
    int i = row * COLS + col;
    return i < ELEMENT_COUNT ? i : -1;
}

static BookAction place_selected(ElementId* placed)
{
    ui_press(UI_ID_BOOK_PLACE);
    if (!game_has(s_game, selected())) {
        audio_play(SFX_FIZZLE);  // not discovered yet
        return BOOK_NONE;
    }
    *placed = selected();
    s_open = false;
    return BOOK_PLACE;
}

static void cycle_sort(void)
{
    ui_press(UI_ID_BOOK_SORT);
    s_sort = (CodexSort)((s_sort + 1) % SORT_COUNT);
    audio_play(SFX_CLICK);
    rebuild(selected());
}

BookAction book_input(u32 down, u32 held, u32 up, ElementId* placed)
{
    if (!s_open)
        return BOOK_NONE;
    if (down & (KEY_B | KEY_X | KEY_START)) {
        ui_press(UI_ID_BOOK_CLOSE);
        s_open = false;
        audio_play(SFX_CLICK);
        return BOOK_CLOSE;
    }
    if (down & (KEY_DRIGHT | KEY_CPAD_RIGHT)) move_sel(+1);
    if (down & (KEY_DLEFT | KEY_CPAD_LEFT))   move_sel(-1);
    if (down & (KEY_DDOWN | KEY_CPAD_DOWN))   move_sel(+COLS);
    if (down & (KEY_DUP | KEY_CPAD_UP))       move_sel(-COLS);
    if (down & KEY_R) move_sel(+COLS * GRID_ROWS);
    if (down & KEY_L) move_sel(-COLS * GRID_ROWS);
    if (down & KEY_Y)
        cycle_sort();
    if (down & KEY_A)
        return place_selected(placed);

    if (down & KEY_TOUCH) {
        hidTouchRead(&s_touch);
        float px = s_touch.px, py = s_touch.py;
        if (py >= BAR_Y) {
            if (in_rect(px, py, SORT_X, BAR_Y, SORT_W, BAR_H))
                cycle_sort();
            else if (in_rect(px, py, PLACE_X, BAR_Y, PLACE_W, BAR_H))
                return place_selected(placed);
            else if (in_rect(px, py, CLOSE_X, BAR_Y, CLOSE_W, BAR_H)) {
                s_open = false;
                audio_play(SFX_CLICK);
                return BOOK_CLOSE;
            }
        } else {
            s_touching = true;
            s_scrolling = false;
            s_touch_y0 = py;
            s_scroll0 = s_scroll;
        }
    } else if ((held & KEY_TOUCH) && s_touching) {
        hidTouchRead(&s_touch);
        float dy = s_touch.py - s_touch_y0;
        if (fabsf(dy) > DRAG_SLOP)
            s_scrolling = true;
        if (s_scrolling) {
            s_scroll = s_scroll0 - dy;
            clamp_scroll();
        }
    }
    if ((up & KEY_TOUCH) && s_touching) {
        s_touching = false;
        if (!s_scrolling) {  // a tap: select (tap the selected one again to place it)
            int i = cell_at(s_touch.px, s_touch.py);
            if (i >= 0) {
                if (i == s_sel)
                    return place_selected(placed);
                s_sel = i;
                audio_play(SFX_CLICK);
            }
        }
    }
    return BOOK_NONE;
}

void book_update(float dt)
{
    (void)dt;
}

// --- Bottom screen -----------------------------------------------------------------
void book_draw_bottom(void)
{
    ui_mat();

    ElementId hint = s_hints ? s_hints->target : ELEMENT_NONE;
    for (int i = 0; i < ELEMENT_COUNT; i++) {
        int row = i / COLS, col = i % COLS;
        float x = GRID_X + col * CELL;
        float y = GRID_Y + row * CELL - s_scroll;
        if (y + CELL <= GRID_Y || y >= GRID_Y + GRID_H)
            continue;  // off the visible grid
        ElementId e = s_list[i];
        bool known = game_has(s_game, e);
        int flags = (i == s_sel ? UI_FOCUS : 0) | (e == hint ? UI_TARGET : 0);
        ui_well(UI_ID_NONE, x + 2, y + 2, CELL - 4, CELL - 4, flags);
        if (known)
            gfx_icon(e, x + 4, y + 4, 1.0f);
        else
            gfx_text(x + CELL / 2, y + 10, 16, e == hint ? T_BRASS_LIGHT : T_WELL_LIP, TEXT_CENTER, "?");
    }
    // Cover rows that scroll past the grid edges with the mat again, then the controls.
    ui_mat_part(0, 0, BOTTOM_W, GRID_Y);
    ui_mat_part(0, GRID_Y + GRID_H, BOTTOM_W, BAR_Y - GRID_Y - GRID_H);
    char note[16];
    snprintf(note, sizeof(note), "%d / %d", s_game->count, ELEMENT_COUNT);
    ui_ribbon(6, 4, BOTTOM_W - 12, 18, "ENCYCLOPEDIA", note);

    if (max_scroll() > 0)
        ui_scrollbar(BOTTOM_W - 13, GRID_Y, GRID_H, s_scroll / max_scroll(), GRID_ROWS / (float)total_rows());

    // Bottom bar on the shelf
    ui_shelf();
    char sort_label[24];
    snprintf(sort_label, sizeof(sort_label), "Sort: %s", codex_sort_name(s_sort));
    ui_button(UI_ID_BOOK_SORT, SORT_X, BAR_Y + 2, SORT_W, BAR_H - 8, sort_label, 13, 0);
    ui_button(UI_ID_BOOK_PLACE, PLACE_X, BAR_Y + 2, PLACE_W, BAR_H - 8, "Place", 13,
              game_has(s_game, selected()) ? UI_ACCENT : UI_DISABLED);
    ui_button(UI_ID_BOOK_CLOSE, CLOSE_X, BAR_Y + 2, CLOSE_W, BAR_H - 8, "Close", 13, 0);
}

// --- Top screen -------------------------------------------------------------------
// Joins recipe descriptions into one line that fits, e.g. "Fire + Water,  Lava + Water".
static void join_recipes(char* out, size_t cap, const int* idx, int shown, int total,
                         ElementId self, bool uses)
{
    size_t n = 0;
    out[0] = '\0';
    int drawn = 0;
    for (int k = 0; k < shown; k++) {
        int i = idx[k];
        char part[64];
        if (uses) {
            ElementId other = recipe_a(i) == self ? recipe_b(i) : recipe_a(i);
            snprintf(part, sizeof(part), "%s+ %s = %s", drawn ? ",  " : "",
                     other == self ? g_elements[self].name : g_elements[other].name,
                     g_elements[g_recipes[i].result].name);
        } else {
            snprintf(part, sizeof(part), "%s%s + %s", drawn ? ",  " : "",
                     g_elements[recipe_a(i)].name, g_elements[recipe_b(i)].name);
        }
        if (n + strlen(part) > 46)
            break;
        n += (size_t)snprintf(out + n, cap - n, "%s", part);
        drawn++;
    }
    if (total > drawn)
        snprintf(out + n, cap - n, "%s+%d more", drawn ? ",  " : "", total - drawn);
}

void book_draw_top(void)
{
    ui_desk();
    char note[32];
    snprintf(note, sizeof(note), "%d / %d discovered", s_game->count, ELEMENT_COUNT);
    ui_header("ENCYCLOPEDIA", note, (float)s_game->count / ELEMENT_COUNT);
    ui_card(TOP_CARD_X, TOP_CARD_Y, TOP_CARD_W, TOP_CARD_H, 0);

    ElementId e = selected();
    const ElementInfo* info = &g_elements[e];
    float icx = 72, icy = 92, x = 124;
    ui_icon_disc(icx, icy);

    if (!game_has(s_game, e)) {
        gfx_icon_silhouette(e, icx, icy, 2.0f, T_PARCH_RIM);
        gfx_text(icx, icy - 12, 22, T_PARCH, TEXT_CENTER, "?");
        gfx_text(x, 50, 24, T_INK_DIM, TEXT_LEFT, "???");
        ui_chip(x, 82, info->category);
        gfx_text(x, 104, 13, T_INK, TEXT_LEFT, "Not discovered yet.");
        if (s_hints && s_hints->target == e)
            gfx_text(x, 124, 13, T_INK_RED, TEXT_LEFT, "Your current hint points here!");
    } else {
        gfx_icon_centered(e, icx, icy, 2.0f);
        gfx_text(x, 50, 24, T_INK, TEXT_LEFT, "%s", info->name);
        ui_chip(x, 82, info->category);
        gfx_text_wrap(x, 100, 13, T_INK, 244, info->description);

        char line[160];
        int idx[8];
        gfx_rect(36, 134, 328, 1, T_PARCH_EDGE);
        gfx_text(36, 140, 11, T_INK_RED, TEXT_LEFT, "MADE FROM");
        if (info->flags & ELEMENT_BASE) {
            gfx_text(110, 139, 13, T_INK, TEXT_LEFT, "Base element");
        } else {
            int found = codex_found_recipes_for(s_game, e, idx, 8);
            int total = codex_total_recipes_for(e);
            join_recipes(line, sizeof(line), idx, found < 8 ? found : 8, found, e, false);
            gfx_text(110, 139, 13, T_INK, TEXT_LEFT, "%s", line);
            if (total > found)
                gfx_text(110, 155, 11, T_INK_DIM, TEXT_LEFT, "%d more recipe%s to find",
                         total - found, total - found == 1 ? "" : "s");
        }
        gfx_text(36, 174, 11, T_INK_RED, TEXT_LEFT, "USED IN");
        int uses = codex_found_uses_of(s_game, e, idx, 8);
        if (uses == 0) {
            gfx_text(110, 173, 13, T_INK_DIM, TEXT_LEFT,
                     (info->flags & ELEMENT_TERMINAL) ? "Nothing (for now)" : "Nothing found yet");
        } else {
            join_recipes(line, sizeof(line), idx, uses < 8 ? uses : 8, uses, e, true);
            gfx_text(110, 173, 13, T_INK, TEXT_LEFT, "%s", line);
        }
    }

    ui_text_shadow(200, TOP_FOOTER_Y + 1, 11, T_CREAM_DIM, TEXT_CENTER,
                   "D-pad: browse   A: place   Y: sort   B: close   (tap twice to place)");
}
