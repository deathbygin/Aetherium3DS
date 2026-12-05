#pragma once
// The Market's rules: what is in demand today, and paying out when it's discovered.
// Each day three elements are in demand. Each is one the player hasn't discovered yet but can
// make right now (both ingredients of one of its recipes are discovered). Discovering one sells
// it: it pays MARKET_PAYOUT times its price, once, and its stall shows Sold out. When fewer
// elements can be made than there are stalls, the rest are Out of stock. The demand changes
// each day (by the 3DS clock), and once a day the player can buy a refresh, which replaces
// every stall that hasn't sold.
// Plain C (tested on the host). market_ui.c draws it; the save keeps it (market= line).
#include <stdbool.h>
#include <stddef.h>

#include "game.h"

#define MARKET_SLOTS        3
#define MARKET_PAYOUT       5    // an element in demand pays this many times its price
#define MARKET_REFRESH_COST 100  // Aether, once a day
#define MARKET_NO_DAY       (-1)
#define MARKET_DAY_MS       86400000LL

typedef struct {
    int day;        // the day this demand is for (days by the 3DS clock); MARKET_NO_DAY: none yet
    int refreshed;  // the day a refresh was last bought; MARKET_NO_DAY: never
    ElementId want[MARKET_SLOTS];  // ELEMENT_NONE: out of stock
    bool sold[MARKET_SLOTS];
} MarketState;

typedef enum {
    STALL_OUT_OF_STOCK,
    STALL_IN_DEMAND,
    STALL_SOLD,
} StallState;

typedef enum {
    REFRESH_OK,
    REFRESH_USED,       // already bought today
    REFRESH_NO_AETHER,  // fewer than MARKET_REFRESH_COST
    REFRESH_NOTHING,    // nothing would change: every stall has sold, or nothing else can be made
} MarketRefresh;

void market_new(MarketState* m);

// True if `e` is a built-in element the player hasn't discovered but can make now.
bool market_makeable(const GameState* g, ElementId e);

// Keeps the Market up to date: on a new day (or the first), new demand in every stall. Also
// marks sold, without paying, anything in demand that is already discovered (an edited save).
// True if anything changed.
bool market_update(MarketState* m, const GameState* g, int day);

StallState market_stall(const MarketState* m, int i);
// Stalls still in demand (not sold, not out of stock).
int market_left(const MarketState* m);

// What `e` pays when it's in demand: MARKET_PAYOUT times its price.
int market_payout(ElementId e);

// A discovery: if `e` is in demand, sells it (pays its payout into g, counts it in g->places)
// and returns the Aether paid; else 0.
int market_sell(MarketState* m, GameState* g, ElementId e);

MarketRefresh market_can_refresh(const MarketState* m, const GameState* g, int day);
// Buys the day's refresh: new demand in every stall that hasn't sold, for MARKET_REFRESH_COST.
MarketRefresh market_refresh(MarketState* m, GameState* g, int day);

// What the shopkeeper says on the Market's top screen, in a speech bubble (market_ui.c draws
// it; tests/test_text.c checks each line fits). The rules are told in his words, so they name
// MARKET_PAYOUT and MARKET_REFRESH_COST as numbers: a test keeps them in step.
typedef enum {
    KEEPER_RULES,      // how the Market works
    KEEPER_ASK,        // the refresh is being confirmed
    KEEPER_REFRESHED,  // a refresh was just bought
    KEEPER_SOLD_OUT,   // everything in demand today has sold
    KEEPER_EMPTY,      // nothing at all in stock: nothing new can be made
    KEEPER_COUNT
} KeeperSay;

#define KEEPER_TEXT_SIZE  12
#define KEEPER_TEXT_W     168  // inside the bubble
#define KEEPER_TEXT_LINES 8

extern const char* const g_keeper_lines[KEEPER_COUNT];
// What he says now (KEEPER_ASK and KEEPER_REFRESHED are the screen's to choose).
KeeperSay market_keeper_say(const MarketState* m);

// The save's market= value: "day,refreshed,a,b,c" with each stall an element id, "!id" if
// sold, or "-" when out of stock. market_parse reads it back (false, and m left new, if bad).
void market_format(const MarketState* m, char* buf, size_t n);
bool market_parse(MarketState* m, const char* value);
