#pragma once
// Places on the Map (map.c): the Aetherium (home: the workbench, Palette, Guestbook and Info),
// the Mystic's Shack (shack.c), the Market (market_ui.c), the Scrying Pool (share_ui.c) and the
// Battlefield (not built yet). Their text, where their buildings stand on the map picture, and
// when each opens up.
// The Battlefield starts hidden in fog: no building, name or padlock. At
// PLACE_BATTLEFIELD_DISCOVERIES the reveal (reveal.c) plays, lifts the fog, and from then on it's
// on the map like the rest.
// Plain C (tested on the host).
#include <stdbool.h>

#include "game.h"

typedef enum {
    PLACE_NONE = -1,
    PLACE_AETHERIUM,
    PLACE_SHACK,
    PLACE_MARKET,
    PLACE_POOL,
    PLACE_BATTLEFIELD,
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
#define PLACE_BATTLEFIELD_DISCOVERIES 50  // the fog lifts off the Battlefield at this many

// The Map's top card (map.c draws it; tests/test_text.c checks every text fits)
#define PLACE_TEXT_SIZE  13
#define PLACE_TEXT_W     336
#define PLACE_DESC_LINES 3
#define PLACE_QUOTE_SIZE 12
#define PLACE_QUOTE_LINES 2

// The dialog when the fog starts to lift (reveal.c; tests/test_text.c checks it fits)
#define PLACE_REVEAL_TEXT      "Something is happening on the map!"
#define PLACE_REVEAL_TEXT_SIZE 13
#define PLACE_REVEAL_TEXT_W    240

bool place_unlocked(const GameState* g, PlaceId p);
int places_unlocked(const GameState* g);
// Still in fog: not on the map at all (not drawn, chosen or counted).
bool place_hidden(const GameState* g, PlaceId p);
// The places on the map now (the ones not hidden).
int places_shown(const GameState* g);
// Whether there is anywhere to go there (every place, now the Battlefield has its fights).
bool place_enterable(PlaceId p);
// Towards opening a locked place: *have of *need discoveries.
void place_progress(const GameState* g, PlaceId p, int* have, int* need);
// The place whose building is at (px, py) on the bottom screen, or PLACE_NONE. Hidden places
// aren't there.
PlaceId place_at(const GameState* g, float px, float py);

// A place whose fog should lift now (its reveal is due), or PLACE_NONE. Discoveries are built-in
// elements only, so woven ones don't count.
PlaceId place_reveal_due(const GameState* g);
// The reveal has played: p is on the map from now on (kept in the save).
void place_reveal(GameState* g, PlaceId p);
