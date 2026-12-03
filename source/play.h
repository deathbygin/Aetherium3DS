#pragma once
// Bottom screen: workspace, tray, drag & drop (touch) and cursor (buttons).
#include <3ds.h>

#include "game.h"
#include "hints.h"
#include "workspace.h"

typedef enum {
    PLAY_NONE,
    PLAY_OPEN_BOOK,  // Encyclopedia button
    PLAY_USE_HINT,   // Hint button
} PlayAction;

// Starts play on `g` with an empty workspace (or a copy of `ws` if not NULL).
// `hints` is only read, for the Hint button's counter.
void play_init(GameState* g, const Workspace* ws, const HintState* hints);

// Puts an element on the workspace at a free spot (from the encyclopedia).
void play_place_element(ElementId e);

// Drops any element being dragged (it goes back where it came from).
void play_cancel(void);

// The workspace as it should be saved: an element mid-drag from the
// workspace is included at its original position.
void play_snapshot_workspace(Workspace* out);

// True if the workspace changed since the last call.
bool play_take_dirty(void);

PlayAction play_input(u32 down, u32 held, u32 up);
void play_update(float dt);
void play_draw(void);
