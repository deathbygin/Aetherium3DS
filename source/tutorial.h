#pragma once
// The first-game tutorial: short tips that introduce each part of the game the first time it
// shows up. Two kinds:
//  - action tips (place an element, combine two) sit in a small note on the workspace while the
//    player does what they say, and close by themselves once it's done;
//  - the others open a dialog that pauses the game until "Got it".
// Plain C (tested on the host): this decides what to show; tutorial_ui.c shows it.
#include <stdbool.h>
#include <stdint.h>

// In the order they come up (when two are due at once, the earlier one shows first).
typedef enum {
    TIP_NONE = -1,
    TIP_PLACE,      // action: put an element on the workspace (a new game)
    TIP_COMBINE,    // action: drop one element onto another
    TIP_AETHER,     // the first discovery: prices and payback
    TIP_FIZZLE,     // the first failed combination
    TIP_PALETTE,    // the toolbar is full
    TIP_CLEAR,      // the workspace is filling up
    TIP_VISITOR,    // the first visitor
    TIP_MAP,        // a second place has opened on the Map
    TIP_POOL,       // the Scrying Pool has opened
    TIP_COUNT
} TipId;

#define TUTORIAL_START_COUNT  4   // discoveries in a new game (the base elements)
#define TUTORIAL_PALETTE_COUNT 6  // discoveries that fill the toolbar's 5 slots and spill over
#define TUTORIAL_CLEAR_ITEMS  8   // items on the workspace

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
    uint8_t bit;  // its bit in TutorialState.seen (and the save): fixed, so old saves stay right
} TipInfo;

extern const TipInfo g_tips[TIP_COUNT];

typedef struct {
    uint32_t seen;  // bit g_tips[i].bit: tip i was shown (or skipped). Bits of tips since
                    // removed (0 welcome, 3 discovery, 6 hint, 9 menu, 11 weave) are left alone.
} TutorialState;

// What the game looks like right now.
typedef struct {
    int discoveries;    // GameState.count
    int ws_items;       // items on the workspace
    int fizzles;        // failed combinations since the game was started or loaded
    bool visitor_here;  // a visitor is on the workspace
    int places;         // places open on the Map (places_unlocked)
    bool pool_open;     // the Scrying Pool is open on the Map
} TutorialFacts;

// One-off scenes shown elsewhere, kept in the same field (bits no tip uses).
#define SCENE_GHOST 14  // Corvin's welcome on the first visit to the Battlefield (battle_ui.c)

void tutorial_new(TutorialState* t);
// After loading a save: a game already under way skips the opening steps.
void tutorial_loaded(TutorialState* t, int discoveries);

bool tutorial_seen(const TutorialState* t, TipId tip);
void tutorial_mark(TutorialState* t, TipId tip);
// A scene (SCENE_*) has played.
bool tutorial_scene_seen(const TutorialState* t, int scene);
void tutorial_scene_mark(TutorialState* t, int scene);

// The tip that should be showing now, or TIP_NONE. Action tips whose action is already done are
// marked seen on the way (so it returns the next one).
TipId tutorial_next(TutorialState* t, const TutorialFacts* f);
// True once an action tip's action has been done.
bool tutorial_action_done(TipId tip, const TutorialFacts* f);
