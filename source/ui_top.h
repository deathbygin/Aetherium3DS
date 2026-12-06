#pragma once
// Top screen: progress, discovery panel and messages.
#include "game.h"
#include "hints.h"

void ui_top_init(const GameState* g, const HintState* h);

// Shows the active hint: target as a silhouette, ingredient a, and b (or ELEMENT_NONE to hide it).
void ui_top_show_hint(ElementId target, ElementId a, ElementId b);

// Reports the result of a combination attempt (any outcome).
void ui_top_on_combine(CombineOutcome outcome, ElementId a, ElementId b, ElementId result);

// Shows `e`, the element the player last touched (picked up, or tapped on the Palette page),
// with a recipe they found for it. A new discovery stays up until a different element is touched.
void ui_top_on_touch(ElementId e);

// A visitor was helped: shows the Aether earned beside the counter.

// Celebrates `e`, an element the player has just woven from a and b.
void ui_top_on_woven(ElementId e, ElementId a, ElementId b);

// Shows `e` as the latest discovery (used when a saved game is loaded).
void ui_top_show_latest(ElementId e);

// Shows a short message in the footer for a few seconds.
void ui_top_toast(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

void ui_top_update(float dt);
void ui_top_draw(void);
// Just the desk, header and Aether counter (for screens that draw their own card).
void ui_top_draw_header(void);
// The same with another title, note and bar (the Battlefield: its energy).
void ui_top_draw_header_as(const char* title, const char* note, float progress);
// The toast in the footer, if one is up (true); screens that draw their own footer call it first.
bool ui_top_draw_toast(void);
