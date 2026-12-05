#pragma once
// Screen and layout constants shared by the game logic and the UI.
// No 3DS dependencies, so logic modules using it compile in host tests.

#define TOP_W     400
#define BOTTOM_W  320
#define SCREEN_H  240
#define ICON_SIZE 32

// Bottom screen: workspace above, the palette toolbar below
// (5 element slots, then the Palette button in the 6th slot).
#define TRAY_Y        192
#define BAR_SLOTS     6
#define BAR_X0        15
#define BAR_STEP      50
#define BAR_SLOT      40
#define BAR_SLOT_Y    196
#define BAR_PALETTE   5   // index of the Palette button

// Where item top-left corners may sit (room is left below for the name label).
#define WS_MIN_X 0
#define WS_MIN_Y 24  // keeps items clear of the button row
#define WS_MAX_X (BOTTOM_W - ICON_SIZE)
#define WS_MAX_Y (TRAY_Y - ICON_SIZE - 12)

#define WS_MAX_ITEMS 24

// Top screen: ribbon header, progress tube, the paper card and the line below it.
#define LAYOUT_RIBBON_X    8
#define LAYOUT_RIBBON_Y    4
#define LAYOUT_RIBBON_W    384
#define LAYOUT_RIBBON_H    18
#define LAYOUT_PROGRESS_X  24
#define LAYOUT_PROGRESS_Y  25
#define LAYOUT_PROGRESS_W  352
#define LAYOUT_AETHER_X    200  // the Aether counter: centred on the header ribbon
#define TOP_CARD_X         14
#define TOP_CARD_Y         36
#define TOP_CARD_W         372
#define TOP_CARD_H         170
#define TOP_FOOTER_Y       216  // message / controls line on the wood

// Visitors stand on the toolbar's top edge (TRAY_Y), home in the bottom-right corner.
// Their speech bubble runs along the bottom of the workspace to their left, no taller
// than they are: two lines of the pixel font.
#define VISITOR_W          20   // the sprite at 2x
#define VISITOR_HOME_X     (BOTTOM_W - 8 - VISITOR_W)  // left edge when home
#define VISIT_BUBBLE_X     4
#define VISIT_BUBBLE_W     (VISITOR_HOME_X - 6 - VISIT_BUBBLE_X)
#define VISIT_BUBBLE_H     26
#define VISIT_BUBBLE_PAD   8
#define VISIT_BUBBLE_TEXT_W (VISIT_BUBBLE_W - 2 * VISIT_BUBBLE_PAD)
#define VISIT_TEXT_SIZE    11   // pixel font: 11 px per line

// Button row along the top of the workspace.
#define BTN_ROW_Y 4
#define BTN_ROW_H 20
#define HINT_X    4
#define HINT_W    64
#define CLEAR_X   238
#define CLEAR_W   52
#define MAP_BTN_X 294   // the Map button, in the top-right corner
#define MAP_BTN_W 22
