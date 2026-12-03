#pragma once
// Discovery state and combining rules. Plain C (host-testable).
#include <stdbool.h>

#include "elements.h"

typedef struct {
    bool discovered[ELEMENT_COUNT];
    ElementId order[ELEMENT_COUNT];  // discovery order (the tray shows this)
    int count;
} GameState;

typedef enum {
    COMBINE_NOTHING,  // no recipe for this pair
    COMBINE_KNOWN,    // recipe exists, result already discovered
    COMBINE_NEW,      // recipe exists, result newly discovered
} CombineOutcome;

// Fresh game: only the base elements are discovered.
void game_new(GameState* g);

bool game_has(const GameState* g, ElementId e);
bool game_complete(const GameState* g);

// Position of `e` in discovery order, or -1.
int game_order_index(const GameState* g, ElementId e);

// Combines a and b. *result receives the recipe result (or ELEMENT_NONE).
// A new result is marked discovered and appended to the discovery order.
CombineOutcome game_combine(GameState* g, ElementId a, ElementId b, ElementId* result);
