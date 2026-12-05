#pragma once
// START menu, drawn over the bottom screen: resume, Info, the Guestbook, Share Elements, volume
// and other settings, start over, save & quit.
#include <3ds.h>
#include <stdbool.h>

#include "settings.h"

typedef enum {
    MENU_NONE,      // still open, nothing chosen
    MENU_RESUME,
    MENU_NEW_GAME,  // confirmed
    MENU_QUIT,
    MENU_SETTINGS,  // a setting changed (the menu stays open); apply and save the settings
    MENU_SHARE,     // open Share Elements (share_ui.c)
    MENU_GUESTBOOK, // open the Guestbook (guestbook.c)
    MENU_INFO,      // open the Info page (info.c)
} MenuAction;

void menu_open(Settings* settings);  // the menu edits *settings in place
bool menu_is_open(void);
MenuAction menu_input(u32 down);
void menu_draw(void);
