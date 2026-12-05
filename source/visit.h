#pragma once
// Visitors: who comes, when, what they ask for, and what a right answer earns.
// Plain C (host-testable); play.c shows them and main.c rewards them.
//
// Visitors start once the player has VISIT_MIN_DISCOVERIES discoveries. One comes at a
// time: after VISIT_WAIT_MIN..MAX seconds of play, sooner the more the player combines.
// Each job element the player discovers brings that visitor (the Wanderer comes from the
// start). A visitor asks for something the player has, or could make next; storylines
// (chains) are asked for one step per visit, in order.
#include <stdbool.h>
#include <stdint.h>

#include "game.h"
#include "visitors.h"

#define VISIT_MIN_DISCOVERIES 15
#define VISIT_FIRST_WAIT      40.0f   // seconds before the very first visitor
#define VISIT_WAIT_MIN        150.0f  // seconds between visitors (random in this range)
#define VISIT_WAIT_MAX        240.0f
#define VISIT_COMBO_SECONDS   12.0f   // each combination brings the next one this much sooner
#define VISIT_DISMISS_EXTRA   60.0f   // sending one away makes the next take longer
#define VISIT_RETRY           30.0f   // nobody has anything to ask yet: look again after this
// What they pay, from what the element costs (see ECONOMY.md): a right answer pays twice its
// cost, their favourite five times; never less than the minimum.
#define VISIT_PAY_TENTHS      20
#define VISIT_PAY_BEST_TENTHS 50
#define VISIT_PAY_MIN         5
#define VISIT_PAY_BEST_MIN    10
#define VISIT_CHAIN_PERCENT   50      // chance a visitor with a storyline asks its next step
#define VISIT_RECENT          6       // requests remembered, so they don't repeat soon

typedef struct {
    float wait;                        // seconds of play until the next visitor
    int request;                       // what the current visitor asks (g_requests), or -1
    int last_visitor;                  // who came last (not saved), or -1
    uint8_t chain_done[CHAIN_COUNT];   // steps finished in each storyline
    uint16_t helped[VISITOR_COUNT];    // times each visitor was helped
    int16_t recent[VISIT_RECENT];      // recent requests (newest first), -1 = none
    uint32_t rng;
} VisitState;

typedef enum {
    VISIT_WRONG,  // not what they asked for
    VISIT_RIGHT,
    VISIT_BEST,   // their favourite answer
} VisitAnswer;

void visit_new(VisitState* v);
// After loading: clamps values and drops a request that is no longer valid.
void visit_validate(VisitState* v, const GameState* g);

// True if `visitor` can come: their job element is discovered (the Wanderer always can).
bool visit_unlocked(const GameState* g, int visitor);
// True if request `r` could be asked now: an answer is owned or can be made next (the
// Wanderer's: owned), and for a storyline step, the steps before it are done.
bool visit_request_open(const VisitState* v, const GameState* g, int r);

// Advances the clock by `dt` seconds of play and `combos` combinations. True when a
// visitor arrives (v->request is then set).
bool visit_update(VisitState* v, const GameState* g, float dt, int combos);
// Picks who comes and what they ask: a request index, or -1 if nobody can ask anything.
int visit_choose(VisitState* v, const GameState* g);

// True if `e` answers request `r`.
bool visit_accepts(const GameState* g, int r, ElementId e);
// What the current visitor would pay for `e`: 0 if it's not an answer.
int visit_payment(const VisitState* v, const GameState* g, ElementId e);
// Gives `e` to the current visitor. A right answer earns Aether (into *aether), counts as
// help, moves their storyline on and sends them away (the clock restarts).
VisitAnswer visit_answer(VisitState* v, GameState* g, ElementId e, int* aether);
// Sends the current visitor away unhelped.
void visit_dismiss(VisitState* v);

// The current visitor (g_visitors index), or -1.
static inline int visit_visitor(const VisitState* v)
{
    return v->request >= 0 ? g_requests[v->request].visitor : -1;
}

// What they say when given the right / their favourite / a wrong answer.
const char* visit_thanks_line(VisitState* v, int r, VisitAnswer a);
// What they say to a wrong answer `e`: "Close, but ..." for a near miss (visit_near_miss),
// else a general line.
#define VISIT_LINE_MAX 64
const char* visit_wrong_line(VisitState* v, const GameState* g, ElementId e);
// For a request that wants several types together ("#a+#b"): one it wants that `e` lacks,
// when `e` has some of them; else -1.
int visit_near_miss(const GameState* g, int r, ElementId e);

// Storyline progress: true once every step of chain `c` is done.
static inline bool visit_chain_done(const VisitState* v, int c)
{
    return v->chain_done[c] >= g_chains[c].steps;
}

// Lookups by string id (for saves): index, or -1.
int visit_find_visitor(const char* id);
int visit_find_request(const char* id);
int visit_find_chain(const char* id);
