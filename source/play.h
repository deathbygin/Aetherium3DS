#pragma once
// Bottom screen: workspace, tray, drag & drop (touch) and cursor (buttons).
#include <3ds.h>

#include "game.h"

void play_init(GameState* g);
void play_input(u32 down, u32 held, u32 up);
void play_update(float dt);
void play_draw(void);
