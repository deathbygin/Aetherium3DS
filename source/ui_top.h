#pragma once
// Top screen: progress, discovery panel and messages.
#include "game.h"

void ui_top_init(const GameState* g);

// Reports the result of a combination attempt (any outcome).
void ui_top_on_combine(CombineOutcome outcome, ElementId a, ElementId b, ElementId result);

// Shows `e` as the latest discovery (used when a saved game is loaded).
void ui_top_show_latest(ElementId e);

// Shows a short message in the footer for a few seconds.
void ui_top_toast(const char* fmt, ...) __attribute__((format(printf, 1, 2)));

void ui_top_update(float dt);
void ui_top_draw(void);
