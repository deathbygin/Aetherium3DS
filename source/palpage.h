#pragma once
// The Palette page (both screens): every discovered element, with sort and search.
//   Tap an element         -> add it to the workspace (the page stays open)
//   Hold it, then drag     -> drop it on one of the 5 toolbar slots
// Buttons: D-pad select, A add, X put in a slot (then Left/Right, A), Y sort,
//          SELECT search, B / R / START close.
#include <3ds.h>
#include <stdbool.h>

#include "game.h"
#include "palette.h"

typedef enum {
    PALPAGE_NONE,
    PALPAGE_CLOSE,
    PALPAGE_ADD,      // *added: put it on the workspace
    PALPAGE_CHANGED,  // the toolbar slots changed (save them)
} PalPageAction;

void palpage_init(const GameState* g, Palette* p);
void palpage_open(void);
bool palpage_is_open(void);
PalPageAction palpage_input(u32 down, u32 held, u32 up, ElementId* added);
// A line of feedback on the top screen (e.g. "Added Fire", "The workspace is full").
void palpage_message(const char* msg);
void palpage_update(float dt);
void palpage_draw_top(void);
void palpage_draw_bottom(void);
