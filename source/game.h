#pragma once
// Discovery state and combining rules. Plain C (host-testable).
#include <stdbool.h>

#include "elements.h"

// Aether: the currency for weaving new elements. Earned only by combining built-in
// elements: a new discovery, or making an element already discovered.
#define AETHER_NEW         10
#define AETHER_KNOWN       1
#define AETHER_WEAVE_COST  25
#define AETHER_MAX         999999

typedef struct {
    bool discovered[ELEMENT_COUNT];
    ElementId order[ELEMENT_COUNT];  // discovery order (the tray shows this)
    int count;
    bool recipe_found[RECIPE_COUNT]; // combinations the player has actually made
    int recipes_found;
    int aether;
} GameState;

typedef enum {
    COMBINE_NOTHING,  // no recipe for this pair
    COMBINE_KNOWN,    // recipe exists, result already discovered
    COMBINE_NEW,      // recipe exists, result newly discovered
} CombineOutcome;

// Fresh game: only the base elements are discovered.
void game_new(GameState* g);

// Empty state with nothing discovered (used when rebuilding from a save).
void game_clear(GameState* g);

// Marks `e` discovered and appends it to the order. False if invalid or already known.
bool game_discover(GameState* g, ElementId e);

// Adds any base elements that are missing (e.g. from an old or edited save).
void game_ensure_base(GameState* g);

// Marks recipe `index` as found. False if invalid or already found.
bool game_mark_recipe(GameState* g, int index);

// For saves made before recipes were tracked: gives every discovered element
// that has no found recipe one recipe whose ingredients are both discovered.
void game_backfill_recipes(GameState* g);

// Adds Aether, capped at AETHER_MAX (negative amounts spend it, down to 0).
void game_add_aether(GameState* g, int amount);

bool game_has(const GameState* g, ElementId e);
bool game_complete(const GameState* g);

// Position of `e` in discovery order, or -1.
int game_order_index(const GameState* g, ElementId e);

// Combines a and b. *result receives the recipe result (or ELEMENT_NONE).
// A new result is marked discovered and appended to the discovery order.
// Earns AETHER_NEW for a new result, AETHER_KNOWN for a known one.
CombineOutcome game_combine(GameState* g, ElementId a, ElementId b, ElementId* result);
