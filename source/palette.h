#pragma once
// The palette: 5 element slots on the bottom toolbar, chosen by the player, plus the
// search filter used by the Palette page. Plain C, host-tested.
#include <stdbool.h>

#include "game.h"

#define PALETTE_SLOTS     5
#define PALETTE_QUERY_MAX 15  // characters in a search

typedef struct {
    ElementId slot[PALETTE_SLOTS];  // ELEMENT_NONE = empty
} Palette;

// The first discovered elements, in discovery order (a new game: the 4 base elements).
void palette_default(Palette* p, const GameState* g);

// Empties slots that hold unknown or undiscovered elements, or a duplicate.
void palette_validate(Palette* p, const GameState* g);

// Puts e in `slot`. If e was already in another slot, the two slots swap,
// so an element is never in the palette twice.
void palette_assign(Palette* p, int slot, ElementId e);

// A new discovery goes into the first empty slot, if any. True if it was placed.
bool palette_on_discover(Palette* p, ElementId e);

// Slot holding e, or -1.
int palette_slot_of(const Palette* p, ElementId e);

// Case-insensitive substring match; an empty query matches everything.
bool palette_name_matches(const char* name, const char* query);

// Copies the discovered elements of list[0..n) whose names match `query` to out,
// keeping their order. Returns how many.
int palette_filter(const ElementId* list, int n, const GameState* g, const char* query, ElementId* out);
