#pragma once
// The Map, opened from the workbench's map button (top right) or X: the land around the
// Aetherium on the bottom screen, with a building for each place (places.h). Tapping a building
// highlights it and shows the place on the top screen; tapping it again goes there. Locked
// places are shown, padlocked, with how to open them.
#include <3ds.h>
#include <stdbool.h>

#include "game.h"
#include "market.h"
#include "places.h"
#include "visit.h"

typedef enum {
    MAP_NONE,    // still open
    MAP_CLOSED,  // back to the workbench (Close, B, or going to the Aetherium)
    MAP_ENTER,   // go to map_target() (the map has closed)
} MapAction;

// sel: the place to highlight (the one just left), or PLACE_NONE.
void map_open(const GameState* g, const VisitState* v, const MarketState* m, PlaceId sel);
bool map_is_open(void);
MapAction map_input(u32 down);
PlaceId map_target(void);

void map_draw_top(void);
void map_draw_bottom(void);  // the whole bottom screen
