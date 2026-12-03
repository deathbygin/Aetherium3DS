#pragma once
// Title screen: logo and orbiting base elements on top, "tap to begin" below.
#include <3ds.h>
#include <stdbool.h>

#include "game.h"

typedef enum {
    TITLE_NONE,
    TITLE_START,  // A or a tap: go to the game
    TITLE_QUIT,   // START: leave the app
} TitleAction;

void title_init(const GameState* g, bool continuing);
TitleAction title_input(u32 down);
void title_update(float dt);
void title_draw_top(void);
void title_draw_bottom(void);

// Twinkling star field, shared with the game's top screen. alpha scales every star.
void title_draw_stars(float w, float h, float time, float alpha);
