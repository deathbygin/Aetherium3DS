#pragma once
// The reveal: a hidden place's fog lifts (places.h: the Battlefield, at
// PLACE_BATTLEFIELD_DISCOVERIES). The ground shakes with a rumble and a dialog over the workbench
// says something is happening on the map. When it's closed, both screens fade to the Map, still
// shaking, where the place slowly fades in as the fog drifts off (map.c draws that) and the
// shaking dies away. Then the Map is the player's again, with the new place chosen.
#include <3ds.h>
#include <stdbool.h>

#include "game.h"
#include "market.h"
#include "places.h"
#include "visit.h"

typedef enum {
    REVEAL_EV_NONE,
    REVEAL_EV_SAVE,  // the fog has lifted (the game state changed): save
} RevealEvent;

// Binds the state the Map is opened with. Stops any reveal.
void reveal_init(GameState* g, const VisitState* v, const MarketState* m);

// Every frame in the game. `quiet`: nothing is over the workbench and the player isn't dragging;
// a due reveal starts only then (after a moment, so a discovery lands first).
RevealEvent reveal_update(float dt, bool quiet);

// From the first shake until the fog has gone.
bool reveal_active(void);
// The dialog and the fade to the Map: they take all input (reveal_input).
bool reveal_blocking(void);
void reveal_input(u32 down);

// How far to shift both screens this frame (whole pixels).
void reveal_shake(float* dx, float* dy);
// 0..1: black over both screens (the fade to the Map).
float reveal_veil(void);
// The dialog, over the workbench (bottom screen).
void reveal_draw_bottom(void);
// For the test build's status: 0 idle, then the phase number.
int reveal_phase(void);
