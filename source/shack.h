#pragma once
// The Mystic's Shack, opened from the START menu (both screens): the Mystic turns the system's
// Play Coins (playcoin.h) into Aether, PLAYCOIN_AETHER for each coin. The top screen shows her
// and what she says; the bottom screen picks how many coins to give, with a confirm step.
#include <3ds.h>
#include <stdbool.h>

#include "game.h"

void shack_open(GameState* g);  // reads the Play Coins now
bool shack_is_open(void);
// D-Pad left / right: one coin less / more; up / down: ten more / less; Y: all; A: exchange
// (then A again to confirm); B, START or Close leave. True when coins became Aether: save now.
bool shack_input(u32 down, u32 held, u32 up);

void shack_draw_top(void);
void shack_draw_bottom(void);  // the whole bottom screen
