#pragma once
// The Mystic's Shack, opened from the Map (both screens): the Mystic turns the system's Play Coins
// (playcoin.h) into Aether, PLAYCOIN_AETHER for each coin, or, once the Battlefield is revealed,
// into its energy, PLAYCOIN_ENERGY for each. The top screen shows him and what he says; the bottom
// screen picks what for and how many coins to give, with a confirm step.
#include <3ds.h>
#include <stdbool.h>

#include "battle.h"
#include "game.h"

void shack_open(GameState* g, BattleState* b);  // reads the Play Coins now
bool shack_is_open(void);
// D-Pad left / right: one coin less / more; up / down: ten more / less; Y: all; X: Aether or
// energy; A: exchange (then A again to confirm); B, START or Close leave. True when coins became
// Aether or energy: save now.
bool shack_input(u32 down, u32 held, u32 up);

void shack_draw_top(void);
void shack_draw_bottom(void);  // the whole bottom screen
