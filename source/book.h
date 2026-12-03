#pragma once
// Encyclopedia screen: element grid on the bottom screen, details on the top.
#include <3ds.h>

#include "game.h"
#include "hints.h"

typedef enum {
    BOOK_NONE,   // still open
    BOOK_CLOSE,
    BOOK_PLACE,  // close and put the selected element on the workspace
} BookAction;

void book_init(const GameState* g, const HintState* h);
void book_open(void);
bool book_is_open(void);

// Returns an action; for BOOK_PLACE, *placed receives the element.
BookAction book_input(u32 down, u32 held, u32 up, ElementId* placed);
void book_update(float dt);
void book_draw_top(void);
void book_draw_bottom(void);
