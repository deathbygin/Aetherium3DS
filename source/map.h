#pragma once
// The Map, opened from the workbench's map button (top right) or X: the land around the
// Aetherium on the bottom screen, with a building for each place (places.h). Tapping a building
// highlights it and shows the place on the top screen; tapping it again goes there. Locked
// places are shown, padlocked, with how to open them.
#include <3ds.h>
#include <stdbool.h>

#include "battle.h"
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
// The Battlefield's state, for its stats (set once; main keeps it).
void map_set_battle(const BattleState* b);
bool map_is_open(void);
MapAction map_input(u32 down);
PlaceId map_target(void);

// Plays place p's reveal on the open Map: its picture fades in as the fog drifts off, then it's
// chosen. Input waits until it's done.
void map_reveal(PlaceId p);
bool map_revealing(void);
// 0..1 through the reveal (1 when there's none).
float map_reveal_progress(void);

void map_draw_top(void);
void map_draw_bottom(void);  // the whole bottom screen
