#pragma once
// The first-game tutorial: short tips that introduce each part of the game the first time it
// shows up. Two kinds:
//  - action tips (place an element, combine two) sit in a small note on the workspace while the
//    player does what they say, and close by themselves once it's done;
//  - the others open a dialog that pauses the game until "Got it".
// Plain C (tested on the host): this decides what to show; tutorial_ui.c shows it.
#include <stdbool.h>
#include <stdint.h>

typedef enum {
    TIP_NONE = -1,
    TIP_WELCOME,    // a new game
    TIP_PLACE,      // action: put an element on the workspace
    TIP_COMBINE,    // action: drop one element onto another
    TIP_DISCOVERY,  // the first discovery
    TIP_AETHER,     // right after it: prices and payback
    TIP_FIZZLE,     // the first failed combination
    TIP_HINT,       // a few discoveries in, or a few failures
    TIP_PALETTE,    // the toolbar is full
    TIP_CLEAR,      // the workspace is filling up
    TIP_MENU,       // ten discoveries
    TIP_VISITOR,    // the first visitor
    TIP_WEAVE,      // the first weave prompt (shown before it)
    TIP_MAP,        // a second place has opened on the Map
    TIP_COUNT
} TipId;

#define TUTORIAL_START_COUNT  4   // discoveries in a new game (the base elements)
#define TUTORIAL_HINT_COUNT   7   // discoveries before the hint tip...
#define TUTORIAL_HINT_FIZZLES 3   // ...or failed combinations in a row of play
#define TUTORIAL_PALETTE_COUNT 6  // discoveries that fill the toolbar's 5 slots and spill over
#define TUTORIAL_CLEAR_ITEMS  8   // items on the workspace
#define TUTORIAL_MENU_COUNT   10  // discoveries

// Text boxes (tutorial_ui.c draws them; tests/test_text.c checks every tip fits).
#define TIP_TEXT_SIZE  12   // pixel font, 12 px per line
#define TIP_TEXT_W     236  // the dialog
#define TIP_TEXT_LINES 5
#define TIP_NOTE_W     284  // the note for action tips
#define TIP_NOTE_LINES 2

typedef struct {
    const char* title;
    const char* text;
    bool action;  // a note while the player does it (else a dialog)
} TipInfo;

extern const TipInfo g_tips[TIP_COUNT];

typedef struct {
    uint32_t seen;  // bit i: tip i was shown (or skipped)
} TutorialState;

// What the game looks like right now.
typedef struct {
    int discoveries;    // GameState.count
    int ws_items;       // items on the workspace
    int fizzles;        // failed combinations since the game was started or loaded
    bool visitor_here;  // a visitor is on the workspace
    bool weave_offer;   // a weave prompt is waiting to open
    int places;         // places open on the Map (places_unlocked)
} TutorialFacts;

void tutorial_new(TutorialState* t);
// After loading a save: a game already under way skips the opening steps.
void tutorial_loaded(TutorialState* t, int discoveries);

bool tutorial_seen(const TutorialState* t, TipId tip);
void tutorial_mark(TutorialState* t, TipId tip);

// The tip that should be showing now, or TIP_NONE. Action tips whose action is already done are
// marked seen on the way (so it returns the next one).
TipId tutorial_next(TutorialState* t, const TutorialFacts* f);
// True once an action tip's action has been done.
bool tutorial_action_done(TipId tip, const TutorialFacts* f);
