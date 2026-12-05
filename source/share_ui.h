#pragma once
// The Scrying Pool, where woven elements are shared, opened from the START menu (both screens):
//   home      Send or Receive
//   send      pick one of the player's first-generation woven elements, confirm; its QR
//             code is saved as a PNG in <save folder>/Shared/ and shown on the top screen,
//             where another 3DS can scan it
//   receive   the outer camera looks for an element's QR code (quirc, on a worker thread);
//             a valid one whose pair makes nothing yet is previewed, then added
// The element code itself is share.c; QR codes and the PNG are share_qr.c.
#include <3ds.h>

#include "game.h"

typedef enum {
    SHARE_NONE,
    SHARE_CLOSED,    // back to the game
    SHARE_IMPORTED,  // an element was added (share_imported): save its sprite and the game
    SHARE_SENT,      // an element's QR code was made (counted in places.shared): save
} ShareEvent;

// save_path: the save file; QR codes go in a Shared folder beside it.
void share_open(GameState* g, const char* save_path);
bool share_is_open(void);
ShareEvent share_input(u32 down, u32 held, u32 up);
ShareEvent share_update(float dt);
// Stops the camera if it is running (also call before the app exits).
void share_close(void);

// The element just added (after SHARE_IMPORTED) and its sprite.
ElementId share_imported(void);
const uint32_t* share_imported_pixels(void);

void share_draw_top(void);
void share_draw_bottom(void);  // the whole bottom screen
