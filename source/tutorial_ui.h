#pragma once
// Shows the tutorial's tips (tutorial.c decides which) on the bottom screen: a note above the
// toolbar for action tips, a dialog with "Got it" for the others, and a pulsing ring around
// whatever the tip is about.
#include <3ds.h>
#include <stdbool.h>

#include "tutorial.h"

// Binds the state (main saves it). Hides any tip on screen.
void tutorial_ui_init(TutorialState* t);

// Once per frame. `covered`: something is over the workspace (a menu, a page, a dialog);
// `busy`: the player is dragging. Dialogs open only when neither. Returns true if the state
// changed (save it).
bool tutorial_ui_update(float dt, const TutorialFacts* f, bool covered, bool busy);

// True while a dialog is open: it takes all input (tutorial_ui_input).
bool tutorial_ui_blocking(void);
// A or B, or a tap on "Got it", closes the dialog. Returns true if the state changed.
bool tutorial_ui_input(u32 down);

// The tip on screen, or TIP_NONE.
TipId tutorial_ui_showing(void);

void tutorial_ui_draw(void);
