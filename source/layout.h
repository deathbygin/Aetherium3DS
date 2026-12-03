#pragma once
// Screen and layout constants shared by the game logic and the UI.
// No 3DS dependencies, so logic modules using it compile in host tests.

#define TOP_W     400
#define BOTTOM_W  320
#define SCREEN_H  240
#define ICON_SIZE 32

// Bottom screen: workspace above, tray below.
#define TRAY_Y        192
#define TRAY_PER_PAGE 6
#define TRAY_X0       30
#define TRAY_STEP     44
#define TRAY_SLOT     38
#define TRAY_SLOT_Y   197

// Where item top-left corners may sit (room is left below for the name label).
#define WS_MIN_X 0
#define WS_MIN_Y 24  // keeps items clear of the button row
#define WS_MAX_X (BOTTOM_W - ICON_SIZE)
#define WS_MAX_Y (TRAY_Y - ICON_SIZE - 12)

#define WS_MAX_ITEMS 24

// Button row along the top of the workspace.
#define BTN_ROW_Y 4
#define BTN_ROW_H 18
#define BOOK_X    4
#define BOOK_W    88
#define HINT_X    96
#define HINT_W    64
#define CLEAR_X   264
#define CLEAR_W   52
