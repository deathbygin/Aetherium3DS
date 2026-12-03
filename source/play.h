#pragma once
// Bottom screen: workspace, tray, drag & drop (touch) and cursor (buttons).
#include <3ds.h>

#include "game.h"
#include "workspace.h"

// Starts play on `g` with an empty workspace (or a copy of `ws` if not NULL).
void play_init(GameState* g, const Workspace* ws);

// Drops any element being dragged (it goes back where it came from).
void play_cancel(void);

// The workspace as it should be saved: an element mid-drag from the
// workspace is included at its original position.
void play_snapshot_workspace(Workspace* out);

// True if the workspace changed since the last call.
bool play_take_dirty(void);

void play_input(u32 down, u32 held, u32 up);
void play_update(float dt);
void play_draw(void);
