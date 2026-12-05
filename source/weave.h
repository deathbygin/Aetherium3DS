#pragma once
// Weaving: making a new element from a pair that combines into nothing.
// A short flow over both screens, opened by main when play reports such a pair:
//   prompt  "Weave them into something new?" (costs AETHER_WEAVE_COST Aether)
//   form    name, description and category (the recipe is the pair)
//   types   which hidden types it has (visitors ask by type); none is fine
//   editor  a 32x32 sprite (sprite.c), previewed on the top screen
//   weaving the animation where the pair met; the element then joins the game
// Backing out before the last step spends nothing.
#include <3ds.h>

#include "game.h"
#include "play.h"

typedef enum {
    WEAVE_NONE,
    WEAVE_CLOSED,    // backed out: nothing changed
    WEAVE_CREATED,   // the element exists (game_weave done): save it, put it on the workspace
    WEAVE_REVEALED,  // the animation reached its reveal: show it
} WeaveEvent;

void weave_open(GameState* g, const WeaveRequest* r);
bool weave_is_open(void);
WeaveEvent weave_input(u32 down, u32 held, u32 up);
WeaveEvent weave_update(float dt);

// The new element and its picture (valid after WEAVE_CREATED), and the pair it came from.
ElementId weave_result(void);
const uint32_t* weave_pixels(void);
const WeaveRequest* weave_request(void);

// True when the weave screens replace the whole bottom screen (else draw the workspace
// first, then weave_draw_bottom over it) / own the top screen.
bool weave_full_bottom(void);
bool weave_owns_top(void);
void weave_draw_top(void);
void weave_draw_bottom(void);
