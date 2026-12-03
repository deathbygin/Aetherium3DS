#include "play.h"

#include <math.h>
#include <stdlib.h>

#include "audio.h"
#include "colors.h"
#include "fx.h"
#include "ui_top.h"
#include "workspace.h"

#define TAP_SLOP       5.0f   // pointer movement (px) that still counts as a tap
#define SHAKE_TIME     0.35f
#define NUDGE          38.0f  // px a rejected item bounces away from its target
#define FLASH_TIME     1.6f
#define CURSOR_DPAD    3.0f   // px per frame
#define CURSOR_CPAD    5.0f   // px per frame at full tilt
#define CPAD_DEADZONE  18

typedef struct {
    bool active;
    bool by_cursor;    // started with the A button
    bool from_ws;      // picked up from the workspace (else from the tray)
    bool moved;
    ElementId el;
    float x, y;        // item top-left
    float off_x, off_y;
    float orig_x, orig_y;
    float start_x, start_y;
} Drag;

static GameState* s_game;
static Workspace s_ws;
static Drag s_drag;
static Palette* s_palette;
static ElementId s_flash_el = ELEMENT_NONE;
static float s_flash_t;
static float s_cx = BOTTOM_W / 2, s_cy = 120;  // button cursor
static bool s_cursor_on;
static float s_time;
static touchPosition s_last_touch;

static bool s_dirty;
static const HintState* s_hints;
static PlayAction s_action;

void play_init(GameState* g, const Workspace* ws, const HintState* hints, Palette* palette)
{
    s_game = g;
    s_palette = palette;
    s_hints = hints;
    if (ws)
        s_ws = *ws;
    else
        ws_clear(&s_ws);
    s_drag.active = false;
    s_flash_t = 0;
    s_dirty = false;
    fx_clear();
}

bool play_take_dirty(void)
{
    bool d = s_dirty;
    s_dirty = false;
    return d;
}

void play_snapshot_workspace(Workspace* out)
{
    *out = s_ws;
    if (s_drag.active && s_drag.from_ws)
        ws_add(out, s_drag.el, s_drag.orig_x, s_drag.orig_y);
}

// --- Tray ----------------------------------------------------------------------
static float slot_x(int i)
{
    return BAR_X0 + i * BAR_STEP;
}

int toolbar_slot_at(float px, float py)
{
    if (py < TRAY_Y)
        return -1;
    for (int i = 0; i < BAR_SLOTS; i++)  // generous: the gaps between slots count too
        if (px >= slot_x(i) - (BAR_STEP - BAR_SLOT) / 2 && px < slot_x(i) + BAR_SLOT + (BAR_STEP - BAR_SLOT) / 2)
            return i;
    return -1;
}

// Element in the toolbar slot under (px, py), or ELEMENT_NONE.
static ElementId bar_element_at(float px, float py)
{
    int i = toolbar_slot_at(px, py);
    return i >= 0 && i < PALETTE_SLOTS ? s_palette->slot[i] : ELEMENT_NONE;
}

// --- Pointer (touch or cursor) -------------------------------------------------
static bool in_rect(float px, float py, float x, float y, float w, float h)
{
    return px >= x && px < x + w && py >= y && py < y + h;
}

static void drag_begin(ElementId el, float px, float py, float item_x, float item_y, bool from_ws, bool by_cursor)
{
    s_drag = (Drag){ .active = true, .by_cursor = by_cursor, .from_ws = from_ws, .el = el,
                     .x = item_x, .y = item_y, .off_x = px - item_x, .off_y = py - item_y,
                     .orig_x = item_x, .orig_y = item_y, .start_x = px, .start_y = py };
    audio_play(SFX_PICK);
}

static void pointer_down(float px, float py, bool by_cursor)
{
    if (py >= TRAY_Y) {
        if (toolbar_slot_at(px, py) == BAR_PALETTE) {
            s_action = PLAY_OPEN_PALETTE;
            return;
        }
        ElementId e = bar_element_at(px, py);
        if (e != ELEMENT_NONE)
            drag_begin(e, px, py, px - ICON_SIZE / 2, py - ICON_SIZE / 2, false, by_cursor);
        return;
    }
    if (in_rect(px, py, BOOK_X, BTN_ROW_Y, BOOK_W, BTN_ROW_H)) {
        s_action = PLAY_OPEN_BOOK;
        return;
    }
    if (in_rect(px, py, HINT_X, BTN_ROW_Y, HINT_W, BTN_ROW_H)) {
        s_action = PLAY_USE_HINT;
        return;
    }
    if (s_ws.count > 0 && in_rect(px, py, CLEAR_X, BTN_ROW_Y, CLEAR_W, BTN_ROW_H)) {
        for (int i = 0; i < s_ws.count; i++)
            fx_burst(s_ws.items[i].x + 16, s_ws.items[i].y + 16, 0x8C8CA0, 4, 60);
        ws_clear(&s_ws);
        audio_play(SFX_REMOVE);
        s_dirty = true;
        return;
    }
    int i = ws_item_at(&s_ws, px, py);
    if (i >= 0) {
        WsItem it = s_ws.items[i];
        ws_remove(&s_ws, i);
        drag_begin(it.el, px, py, it.x, it.y, true, by_cursor);
    }
}

static void pointer_move(float px, float py)
{
    if (!s_drag.active)
        return;
    s_drag.x = px - s_drag.off_x;
    s_drag.y = py - s_drag.off_y;
    float dx = px - s_drag.start_x, dy = py - s_drag.start_y;
    if (dx * dx + dy * dy > TAP_SLOP * TAP_SLOP)
        s_drag.moved = true;
}

static void drag_cancel(void)
{
    if (s_drag.active && s_drag.from_ws)
        ws_add(&s_ws, s_drag.el, s_drag.orig_x, s_drag.orig_y);
    s_drag.active = false;
}

void play_cancel(void)
{
    drag_cancel();
}

static bool place_new(ElementId el, float x, float y)
{
    int i = ws_add(&s_ws, el, x, y);
    if (i < 0) {
        ui_top_toast("The workspace is full. Drop something on the palette to remove it.");
        audio_play(SFX_FIZZLE);
        return false;
    }
    s_ws.items[i].pop = 1.0f;
    audio_play(SFX_DROP);
    return true;
}

bool play_place_element(ElementId e)
{
    float x, y;
    if (!ws_find_free_spot(&s_ws, &x, &y)) {
        x = WS_MAX_X / 2;
        y = WS_MAX_Y / 2;
    }
    s_dirty = true;
    return place_new(e, x, y);
}

static void resolve_drop(void)
{
    Drag d = s_drag;
    s_drag.active = false;
    s_dirty = true;
    float cx = d.x + ICON_SIZE / 2, cy = d.y + ICON_SIZE / 2;

    if (!d.moved) {
        if (d.from_ws) {  // a tap on an item: put it back (on top)
            ws_add(&s_ws, d.el, d.orig_x, d.orig_y);
            audio_play(SFX_DROP);
            return;
        }
        play_place_element(d.el);  // a tap on the tray: spawn the element on the workspace
        return;
    }

    if (cy >= TRAY_Y) {  // dropped on the toolbar: remove it
        if (d.from_ws) {
            fx_burst(cx, TRAY_Y - 4, 0x8C8CA0, 6, 70);
            audio_play(SFX_REMOVE);
        }
        return;
    }

    int t = ws_item_at(&s_ws, cx, cy);
    if (t < 0) {
        place_new(d.el, d.x, d.y);
        return;
    }

    WsItem target = s_ws.items[t];
    ElementId result;
    CombineOutcome outcome = game_combine(s_game, d.el, target.el, &result);
    ui_top_on_combine(outcome, d.el, target.el, result);

    if (outcome == COMBINE_NOTHING) {
        audio_play(SFX_FIZZLE);
        // Bounce the dropped item off to the side of the target so both stay visible.
        float nx = d.x >= target.x ? target.x + NUDGE : target.x - NUDGE;
        if (nx > WS_MAX_X)
            nx = target.x - NUDGE;
        if (nx < WS_MIN_X)
            nx = target.x + NUDGE;
        s_ws.items[t].shake = SHAKE_TIME;
        int i = ws_add(&s_ws, d.el, nx, d.y);
        if (i >= 0)
            s_ws.items[i].shake = SHAKE_TIME;
        else
            ui_top_toast("The workspace is full. Drop something on the palette to remove it.");
        return;
    }

    ws_remove(&s_ws, t);
    int i = ws_add(&s_ws, result, target.x, target.y);
    if (i >= 0)
        s_ws.items[i].pop = 1.0f;
    u32 color = g_categories[g_elements[result].category].color;
    float bx = target.x + ICON_SIZE / 2, by = target.y + ICON_SIZE / 2;
    if (outcome == COMBINE_NEW) {
        fx_burst(bx, by, color, 28, 150);
        audio_play(SFX_DISCOVER);
        palette_on_discover(s_palette, result);
        s_flash_el = result;
        s_flash_t = FLASH_TIME;
    } else {
        fx_burst(bx, by, color, 10, 90);
        audio_play(SFX_COMBINE);
    }
}

// --- Input -----------------------------------------------------------------------
static void cursor_input(u32 down, u32 held)
{
    float dx = 0, dy = 0;
    if (held & KEY_DLEFT)  dx -= CURSOR_DPAD;
    if (held & KEY_DRIGHT) dx += CURSOR_DPAD;
    if (held & KEY_DUP)    dy -= CURSOR_DPAD;
    if (held & KEY_DDOWN)  dy += CURSOR_DPAD;
    circlePosition cp;
    hidCircleRead(&cp);
    if (abs(cp.dx) > CPAD_DEADZONE)
        dx += CURSOR_CPAD * cp.dx / 156.0f;
    if (abs(cp.dy) > CPAD_DEADZONE)
        dy -= CURSOR_CPAD * cp.dy / 156.0f;

    if (dx != 0 || dy != 0) {
        s_cursor_on = true;
        s_cx = fminf(fmaxf(s_cx + dx, 0), BOTTOM_W - 1);
        s_cy = fminf(fmaxf(s_cy + dy, 0), SCREEN_H - 1);
        if (s_drag.active && s_drag.by_cursor)
            pointer_move(s_cx, s_cy);
    }

    if (down & KEY_A) {
        s_cursor_on = true;
        if (s_drag.active && s_drag.by_cursor)
            resolve_drop();
        else if (!s_drag.active)
            pointer_down(s_cx, s_cy, true);
    }
    if ((down & KEY_B) && s_drag.active && s_drag.by_cursor)
        drag_cancel();
}

PlayAction play_input(u32 down, u32 held, u32 up)
{
    s_action = PLAY_NONE;
    if (down & KEY_R) {
        s_action = PLAY_OPEN_PALETTE;
        return s_action;
    }

    if (down & KEY_TOUCH) {
        if (s_drag.active)  // touch takes over from a cursor drag
            drag_cancel();
        s_cursor_on = false;
        hidTouchRead(&s_last_touch);
        pointer_down(s_last_touch.px, s_last_touch.py, false);
    } else if (held & KEY_TOUCH) {
        hidTouchRead(&s_last_touch);
        if (s_drag.active && !s_drag.by_cursor)
            pointer_move(s_last_touch.px, s_last_touch.py);
    }
    if ((up & KEY_TOUCH) && s_drag.active && !s_drag.by_cursor)
        resolve_drop();  // touch reads 0,0 on release: the drag keeps the last position

    cursor_input(down, held);
    return s_action;
}

void play_update(float dt)
{
    s_time += dt;
    ws_update(&s_ws, dt);
    fx_update(dt);
    if (s_flash_t > 0)
        s_flash_t -= dt;
}

// --- Drawing ---------------------------------------------------------------------
static void draw_item(ElementId el, float x, float y, float shake, float pop, bool label)
{
    if (shake > 0)
        x += sinf(shake * 60.0f) * 3.0f * (shake / SHAKE_TIME);
    float scale = 1.0f + 0.35f * pop;
    gfx_icon_centered(el, (int)x + ICON_SIZE / 2, (int)y + ICON_SIZE / 2, scale);
    if (label)
        gfx_text(x + ICON_SIZE / 2, y + ICON_SIZE + 1, 10, C_TEXT_BODY, TEXT_CENTER, "%s", g_elements[el].name);
}

static void outline_rect(float x, float y, float w, float h, u32 c)
{
    gfx_rect(x, y, w, 1, c);
    gfx_rect(x, y + h - 1, w, 1, c);
    gfx_rect(x, y, 1, h, c);
    gfx_rect(x + w - 1, y, 1, h, c);
}

static void draw_cursor(void)
{
    float x = (int)s_cx, y = (int)s_cy;
    C2D_DrawTriangle(x - 1, y - 2, C_OUTLINE, x - 1, y + 16, C_OUTLINE, x + 12, y + 11, C_OUTLINE, 0.5f);
    C2D_DrawTriangle(x, y, C_GOLD, x, y + 13, C_GOLD, x + 9, y + 10, C_GOLD, 0.5f);
}

static void draw_palette_button(float x, float y, bool active, bool hover)
{
    gfx_panel(x, y, BAR_SLOT, BAR_SLOT, active ? C_PANEL : C_SLOT, active ? C_GOLD : hover ? C_TEXT_DIM : C_GOLD_DIM);
    // A small 3x3 grid of element colours
    static const u32 dots[9] = { 0xE2452B, 0x2F7FE0, 0x8A5A32, 0x9FB3C8, 0x3F9A3A, 0xE8B830, 0xD9863A, 0xB07ACF, 0x8C8C9C };
    for (int i = 0; i < 9; i++)
        gfx_rect(x + 10 + (i % 3) * 7, y + 5 + (i / 3) * 7, 5, 5, gfx_rgb24(dots[i]));
    gfx_text(x + BAR_SLOT / 2, y + 26, 9, active ? C_GOLD : C_TEXT_DIM, TEXT_CENTER, "Palette");
}

void toolbar_draw(const Palette* p, int highlight, bool open)
{
    gfx_rect(0, TRAY_Y, BOTTOM_W, SCREEN_H - TRAY_Y, C_TRAY);
    gfx_rect(0, TRAY_Y, BOTTOM_W, 1, C_PANEL_LN);
    for (int i = 0; i < PALETTE_SLOTS; i++) {
        float x = slot_x(i);
        ElementId e = p->slot[i];
        u32 border = C_SLOT;
        if (i == highlight)
            border = C_GOLD;
        else if (e != ELEMENT_NONE && e == s_flash_el && s_flash_t > 0 && fmodf(s_flash_t, 0.4f) > 0.2f)
            border = C_GOLD;
        if (e == ELEMENT_NONE) {
            gfx_panel(x, BAR_SLOT_Y, BAR_SLOT, BAR_SLOT, C_TRAY, i == highlight ? C_GOLD : C_SLOT);
            gfx_text(x + BAR_SLOT / 2, BAR_SLOT_Y + 9, 18, C_SLOT, TEXT_CENTER, "+");
        } else {
            gfx_panel(x, BAR_SLOT_Y, BAR_SLOT, BAR_SLOT, C_SLOT, border);
            gfx_icon(e, x + 4, BAR_SLOT_Y + 4, 1.0f);
        }
    }
    draw_palette_button(slot_x(BAR_PALETTE), BAR_SLOT_Y, open, highlight == BAR_PALETTE);
}

void play_draw(void)
{
    gfx_rect(0, 0, BOTTOM_W, SCREEN_H, C_WORK);
    for (int y = 8; y < TRAY_Y; y += 12)
        for (int x = 8; x < BOTTOM_W; x += 12)
            gfx_rect(x, y, 1, 1, C_WORK_DOT);

    if (s_ws.count == 0 && !s_drag.active) {
        gfx_text(160, 80, 13, C_TEXT_HINT, TEXT_CENTER, "Drag elements up from the palette,");
        gfx_text(160, 97, 13, C_TEXT_HINT, TEXT_CENTER, "or tap one to place it here.");
    }
    gfx_panel(BOOK_X, BTN_ROW_Y, BOOK_W, BTN_ROW_H, C_TRAY, C_PANEL_LN);
    gfx_text(BOOK_X + BOOK_W / 2, BTN_ROW_Y + 2, 12, C_TEXT_DIM, TEXT_CENTER, "Encyclopedia");
    int hints = s_hints ? s_hints->banked : 0;
    gfx_panel(HINT_X, BTN_ROW_Y, HINT_W, BTN_ROW_H, C_TRAY, hints > 0 ? C_GOLD_DIM : C_PANEL_LN);
    gfx_text(HINT_X + HINT_W / 2, BTN_ROW_Y + 2, 12, hints > 0 ? C_GOLD : C_TEXT_HINT, TEXT_CENTER, "Hint: %d", hints);
    if (s_ws.count > 0) {
        gfx_panel(CLEAR_X, BTN_ROW_Y, CLEAR_W, BTN_ROW_H, C_TRAY, C_PANEL_LN);
        gfx_text(CLEAR_X + CLEAR_W / 2, BTN_ROW_Y + 2, 12, C_TEXT_DIM, TEXT_CENTER, "Clear");
    }

    // Drop target highlight
    int target = -1;
    if (s_drag.active && s_drag.moved)
        target = ws_item_at(&s_ws, s_drag.x + ICON_SIZE / 2, s_drag.y + ICON_SIZE / 2);
    else if (s_cursor_on && !s_drag.active)
        target = ws_item_at(&s_ws, s_cx, s_cy);

    for (int i = 0; i < s_ws.count; i++) {
        const WsItem* it = &s_ws.items[i];
        if (i == target) {
            float pulse = 0.5f + 0.5f * sinf(s_time * 10);
            u32 c = s_drag.active ? RGBA(238, 214, 150, (u8)(140 + 115 * pulse)) : C_TEXT_DIM;
            outline_rect((int)it->x - 3, (int)it->y - 3, ICON_SIZE + 6, ICON_SIZE + 6, c);
        }
        draw_item(it->el, it->x, it->y, it->shake, it->pop, true);
    }

    int hover = -1;
    if (s_cursor_on && !s_drag.active)
        hover = toolbar_slot_at(s_cx, s_cy);
    toolbar_draw(s_palette, hover, false);
    fx_draw();

    if (s_drag.active) {
        float x = (int)s_drag.x, y = (int)s_drag.y;
        if (s_drag.moved && y + ICON_SIZE / 2 >= TRAY_Y && s_drag.from_ws)
            gfx_text(160, TRAY_Y - 18, 11, C_GOLD, TEXT_CENTER, "Release to remove");
        C2D_DrawEllipseSolid(x + 4, y + ICON_SIZE + 1, 0.5f, ICON_SIZE - 8, 6, C_SHADOW);
        gfx_icon(s_drag.el, x, y - 3, 1.0f);
    }
    if (s_cursor_on)
        draw_cursor();
}
