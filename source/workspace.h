#pragma once
// Elements placed on the bottom-screen workspace. Plain C (host-testable).
// Items are kept in draw order: the last item is on top.
#include <stdbool.h>

#include "elements.h"
#include "layout.h"

typedef struct {
    ElementId el;
    float x, y;   // top-left corner
    float shake;  // seconds of "no reaction" shake left
    float pop;    // 1 -> 0 scale-pop animation after a merge or spawn
} WsItem;

typedef struct {
    WsItem items[WS_MAX_ITEMS];
    int count;
} Workspace;

void ws_clear(Workspace* ws);

// Adds an item on top (position is clamped). Returns its index, or -1 if full.
int ws_add(Workspace* ws, ElementId el, float x, float y);

// Removes an item, keeping the order of the rest.
void ws_remove(Workspace* ws, int index);

// Topmost item whose icon contains the point, or -1.
int ws_item_at(const Workspace* ws, float px, float py);

// Clamps a top-left position into the workspace area.
void ws_clamp(float* x, float* y);

// Finds a spawn spot (top-left) that does not overlap any item. False if none.
bool ws_find_free_spot(const Workspace* ws, float* x, float* y);

// Advances shake/pop animations.
void ws_update(Workspace* ws, float dt);
