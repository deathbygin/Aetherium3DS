#pragma once
// Element ordering for the Palette page, and the recipes the player has found.
// Plain C (host-testable).
#include "game.h"

typedef enum {
    SORT_FOUND,     // discovery order, then undiscovered
    SORT_NAME,      // A-Z, then undiscovered
    SORT_CATEGORY,  // by category; undiscovered shown inside their category
    SORT_COUNT
} CodexSort;

const char* codex_sort_name(CodexSort s);

// Fills out[] with every built-in element and every woven one, in display order.
// Returns how many (ELEMENT_COUNT + woven).
int codex_build(const GameState* g, CodexSort sort, ElementId out[ELEMENT_TOTAL]);

// Found recipes that make `e`: fills up to `max` recipe indices, returns the total found.
int codex_found_recipes_for(const GameState* g, ElementId e, int* out, int max);

// Found recipes that use `e` as an ingredient: fills up to `max`, returns the total found.
int codex_found_uses_of(const GameState* g, ElementId e, int* out, int max);

// Number of recipes (found or not) that make `e`.
int codex_total_recipes_for(ElementId e);
