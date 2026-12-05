#pragma once
// Places on the Map (map.c): the Aetherium (home: the workbench, Palette, Guestbook and Info),
// the Mystic's Shack (shack.c), the Market (market_ui.c) and the Scrying Pool (share_ui.c). Their text, where their
// buildings stand on the map picture, and when each opens up.
// Plain C (tested on the host).
#include <stdbool.h>

#include "game.h"

typedef enum {
    PLACE_NONE = -1,
    PLACE_AETHERIUM,
    PLACE_SHACK,
    PLACE_MARKET,
    PLACE_POOL,
    PLACE_COUNT
} PlaceId;

typedef struct {
    const char* name;
    const char* desc;
    const char* quote;   // a line of lore, shown faded
    const char* unlock;  // how to open it (when locked)
    // The building on the map picture (gfx/ui/map.png, tools/make_map_art.py), in bottom-screen
    // pixels: its box is the button. The name sits centred at (name_x, name_y).
    short x, y, w, h;
    short name_x, name_y;
} PlaceInfo;

extern const PlaceInfo g_places[PLACE_COUNT];

#define PLACE_SHACK_DISCOVERIES 10  // the Shack opens at this many discoveries
#define PLACE_MARKET_DISCOVERIES 20 // the Market at this many
#define PLACE_POOL_DISCOVERIES  30  // the Pool at this many, or with the first woven element

// The Map's top card (map.c draws it; tests/test_text.c checks every text fits)
#define PLACE_TEXT_SIZE  13
#define PLACE_TEXT_W     336
#define PLACE_DESC_LINES 3
#define PLACE_QUOTE_SIZE 12
#define PLACE_QUOTE_LINES 2

bool place_unlocked(const GameState* g, PlaceId p);
int places_unlocked(const GameState* g);
// Towards opening a locked place: *have of *need discoveries.
void place_progress(const GameState* g, PlaceId p, int* have, int* need);
// The place whose building is at (px, py) on the bottom screen, or PLACE_NONE.
PlaceId place_at(float px, float py);
