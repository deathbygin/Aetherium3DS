#pragma once
// The Info page, opened from the START menu (both screens): how the game works, in tabs of
// short topics (the text is in info_text.c). The bottom screen has the tabs along the top and
// the chosen tab's topics; the top screen shows the chosen topic.
#include <3ds.h>
#include <stdbool.h>

void info_open(void);
bool info_is_open(void);
// L/R or Left/Right: tab. Up/Down: topic. Touch: either. B, START or Close: shut the page.
void info_input(u32 down);

void info_draw_top(void);
void info_draw_bottom(void);  // the whole bottom screen
