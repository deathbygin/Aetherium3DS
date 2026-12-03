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
#define WS_MIN_Y 0
#define WS_MAX_X (BOTTOM_W - ICON_SIZE)
#define WS_MAX_Y (TRAY_Y - ICON_SIZE - 12)

#define WS_MAX_ITEMS 24

// "Clear" button, top-right of the workspace.
#define CLEAR_X 264
#define CLEAR_Y 4
#define CLEAR_W 52
#define CLEAR_H 18
