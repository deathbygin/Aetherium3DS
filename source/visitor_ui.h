#pragma once
// The visitor on the bottom screen: walks in from the right along the toolbar's top edge
// (their floor), asks in a speech bubble, can be picked up (dropped on Clear, they leave;
// anywhere else, they fall to the floor and walk home), and reacts to what they are given.
// The rules (who, when, what counts) are in visit.c.
#include <stdbool.h>

#include "game.h"
#include "visit.h"

typedef enum {
    VISITOR_EV_NONE,
    VISITOR_EV_ARRIVED,    // someone came (the visit state changed: save it)
    VISITOR_EV_HELPED,     // a right answer: Aether earned (visitor_ui_last_aether)
    VISITOR_EV_HELPED_BEST,  // their favourite: twice the Aether (visitor_ui_last_aether)
    VISITOR_EV_DISMISSED,  // sent away
} VisitorEvent;

// Binds the live state. If a visitor is waiting (a loaded game), they walk in again.
void visitor_ui_init(VisitState* v, GameState* g);

// Advances the clock (when `play` is true: the player is on the workspace) and the
// animation. `combos` = combinations made since the last call. `enabled` = the setting:
// turning it off sends a visitor away.
void visitor_ui_update(float dt, bool play, int combos, bool enabled);
VisitorEvent visitor_ui_take_event(void);
int visitor_ui_last_aether(void);

// Touch: true if (px, py) is on the visitor (they can be picked up).
bool visitor_ui_hit(float px, float py);
void visitor_ui_grab(float px, float py);
void visitor_ui_move(float px, float py);
// Released: a tap makes them say their request again; on Clear they leave; elsewhere they fall.
void visitor_ui_release(bool on_clear);
bool visitor_ui_held(void);
// The name of the visitor on screen ("Farmer"), or "visitor".
const char* visitor_ui_name(void);

// An element dragged over (px, py): would they take it?
bool visitor_ui_takes(float px, float py);
// True if they'd accept `e` (a right answer).
bool visitor_ui_would_take(ElementId e);
// Gives them `e`. VISIT_WRONG: they shake their head and it goes back.
VisitAnswer visitor_ui_give(ElementId e);

// The visitor (behind a dragged element) and their speech bubble. `target`: an element is
// being dragged over them.
void visitor_ui_draw(bool target);
// A visitor's sprite, standing, with its feet at (x .. x + VISITOR_W, floor) and `scale`
// (2 = the workspace size). For the Guestbook.
void visitor_ui_draw_figure(int visitor, float x, float floor, float scale, bool silhouette);
