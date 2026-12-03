#pragma once
// START menu, drawn over the bottom screen.
#include <3ds.h>
#include <stdbool.h>

typedef enum {
    MENU_NONE,      // still open, nothing chosen
    MENU_RESUME,
    MENU_NEW_GAME,  // confirmed
    MENU_QUIT,
} MenuAction;

void menu_open(void);
bool menu_is_open(void);
MenuAction menu_input(u32 down);
void menu_draw(void);
