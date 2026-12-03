#pragma once
// The Palette page (both screens): every discovered element, with sort and search.
//   Tap an element         -> select it (details on the top screen)
//   Drag an element        -> the page hides and the element is dragged on the workspace:
//                             drop it there, on a toolbar slot, or on Clear (no hold needed);
//                             the page comes back when it is released
//   Drag the right edge, or the gaps between rows, to scroll.
// Buttons: D-pad select, A add to the workspace, X put in a slot (then Left/Right, A), Y sort,
//          SELECT search, B / R / START close.
#include <3ds.h>
#include <stdbool.h>

#include "game.h"
#include "palette.h"

typedef enum {
    PALPAGE_NONE,
    PALPAGE_CLOSE,
    PALPAGE_ADD,      // *added: put it on the workspace (the page stays open)
    PALPAGE_PICKUP,   // *added was picked up: the page is hidden; drag it with play_begin_drag
    PALPAGE_CHANGED,  // the toolbar slots changed (save them)
} PalPageAction;

void palpage_init(const GameState* g, Palette* p);
void palpage_open(void);
bool palpage_is_open(void);
void palpage_close(void);
// After PALPAGE_PICKUP: true until palpage_resume() is called once the drag ends.
bool palpage_wants_resume(void);
void palpage_resume(void);
PalPageAction palpage_input(u32 down, u32 held, u32 up, ElementId* added);
// A line of feedback on the top screen (e.g. "Added Fire", "The workspace is full").
void palpage_message(const char* msg);
void palpage_update(float dt);
void palpage_draw_top(void);
void palpage_draw_bottom(void);
