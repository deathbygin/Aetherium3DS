#pragma once
// Hint system. Plain C (host-testable).
//
// A hint points at an undiscovered element the player can make right now
// (both ingredients of one of its recipes are discovered). Using a hint shows
// the element and one ingredient; using another on the same target shows the
// full recipe. Hints are earned by discovering and by playing.
#include <stdbool.h>

#include "game.h"

#define HINT_START            1      // hints banked in a new game
#define HINT_MAX_BANK         3
#define HINT_PER_DISCOVERIES  5
#define HINT_PLAY_SECONDS     300.0f

typedef struct {
    int banked;
    int disc_progress;     // discoveries towards the next hint
    float time_progress;   // seconds played towards the next hint
    ElementId target;      // active hint, or ELEMENT_NONE
    int level;             // 1 = one ingredient shown, 2 = full recipe
} HintState;

typedef enum {
    HINT_EMPTY,      // no hint banked and none active
    HINT_ALL_FOUND,  // nothing can be made right now (nothing spent)
    HINT_NEW,        // a new target was revealed (1 hint spent)
    HINT_UPGRADED,   // the active target's full recipe was revealed (1 hint spent)
    HINT_REPEAT,     // the active hint is shown again (nothing spent)
} HintResult;

void hints_new(HintState* h);

// Call after loading or after discoveries: clamps values and drops a target
// that is already discovered or cannot be made yet.
void hints_validate(HintState* h, const GameState* g);

// Records `n` new discoveries. Returns the number of hints earned.
int hints_on_discoveries(HintState* h, const GameState* g, int n);

// Advances play time. Returns the number of hints earned.
int hints_update(HintState* h, float dt);

HintResult hints_use(HintState* h, const GameState* g);

// Undiscovered element that can be made now (lowest element id), or ELEMENT_NONE.
ElementId hints_pick_target(const GameState* g);

// A recipe for the active target whose ingredients are both discovered.
bool hints_recipe(const HintState* h, const GameState* g, ElementId* a, ElementId* b);
