#pragma once
// The Market's screens (a place on the Map). Bottom: three stalls showing what's in demand
// today, Sold out or Out of stock, with Refresh and Close. Top: when the demand changes and a
// short "How it works". The rules are in market.c.
#include <3ds.h>

#include "game.h"
#include "market.h"

typedef enum {
    MARKET_UI_NONE,
    MARKET_UI_CLOSED,
    MARKET_UI_REFRESHED,  // a refresh was bought (save)
} MarketUiEvent;

// Today, by the 3DS clock (days since 1900), and milliseconds until tomorrow.
int market_today(void);
long long market_ms_to_tomorrow(void);

void market_ui_open(GameState* g, MarketState* m);
bool market_ui_is_open(void);
MarketUiEvent market_ui_input(u32 down);
void market_ui_draw_top(void);
void market_ui_draw_bottom(void);
