#pragma once
// The Guestbook, opened from the START menu (both screens): every visitor in a grid on the
// bottom screen (a silhouette until their job is discovered), and the chosen one on the top
// screen with how often they were helped and how far their storyline has gone.
#include <3ds.h>
#include <stdbool.h>

#include "game.h"
#include "visit.h"

void guestbook_open(const VisitState* v, const GameState* g);
bool guestbook_is_open(void);
// D-pad / touch choose a visitor; B, START or Close shut the book.
void guestbook_input(u32 down, u32 held, u32 up);

void guestbook_draw_top(void);
void guestbook_draw_bottom(void);  // the whole bottom screen
