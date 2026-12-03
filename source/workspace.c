#include "workspace.h"

#include <string.h>

#define HIT_MARGIN 2.0f
#define SPAWN_X0   12
#define SPAWN_Y0   28  // below the Clear button
#define SPAWN_DX   48
#define SPAWN_DY   46
#define SPAWN_GAP  36  // min distance between spawned item corners

void ws_clear(Workspace* ws)
{
    ws->count = 0;
}

void ws_clamp(float* x, float* y)
{
    if (*x < WS_MIN_X) *x = WS_MIN_X;
    if (*x > WS_MAX_X) *x = WS_MAX_X;
    if (*y < WS_MIN_Y) *y = WS_MIN_Y;
    if (*y > WS_MAX_Y) *y = WS_MAX_Y;
}

int ws_add(Workspace* ws, ElementId el, float x, float y)
{
    if (ws->count >= WS_MAX_ITEMS || (!element_valid(el) && !element_is_woven(el)))
        return -1;
    ws_clamp(&x, &y);
    WsItem* it = &ws->items[ws->count];
    it->el = el;
    it->x = x;
    it->y = y;
    it->shake = 0;
    it->pop = 0;
    return ws->count++;
}

void ws_remove(Workspace* ws, int index)
{
    if (index < 0 || index >= ws->count)
        return;
    memmove(&ws->items[index], &ws->items[index + 1], (size_t)(ws->count - index - 1) * sizeof(WsItem));
    ws->count--;
}

int ws_item_at(const Workspace* ws, float px, float py)
{
    for (int i = ws->count - 1; i >= 0; i--) {
        const WsItem* it = &ws->items[i];
        if (px >= it->x - HIT_MARGIN && px < it->x + ICON_SIZE + HIT_MARGIN &&
            py >= it->y - HIT_MARGIN && py < it->y + ICON_SIZE + HIT_MARGIN)
            return i;
    }
    return -1;
}

static bool spot_taken(const Workspace* ws, float x, float y)
{
    for (int i = 0; i < ws->count; i++) {
        float dx = ws->items[i].x - x, dy = ws->items[i].y - y;
        if (dx < SPAWN_GAP && dx > -SPAWN_GAP && dy < SPAWN_GAP && dy > -SPAWN_GAP)
            return true;
    }
    return false;
}

bool ws_find_free_spot(const Workspace* ws, float* x, float* y)
{
    for (int sy = SPAWN_Y0; sy <= WS_MAX_Y; sy += SPAWN_DY)
        for (int sx = SPAWN_X0; sx <= WS_MAX_X; sx += SPAWN_DX)
            if (!spot_taken(ws, sx, sy)) {
                *x = sx;
                *y = sy;
                return true;
            }
    return false;
}

void ws_update(Workspace* ws, float dt)
{
    for (int i = 0; i < ws->count; i++) {
        WsItem* it = &ws->items[i];
        it->shake = it->shake > dt ? it->shake - dt : 0;
        it->pop = it->pop > dt * 5 ? it->pop - dt * 5 : 0;
    }
}
