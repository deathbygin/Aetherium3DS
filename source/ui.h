#pragma once
// UI components in the Workbench theme. Every screen draws its surfaces and controls
// through these, so they share one look and one set of press / focus animations.
//
// Controls that animate take an id (UiId below). A press shows while the stylus is held
// on the control, and ui_press(id) plays the same press for button and keyboard input.
#include <3ds.h>
#include <stdbool.h>

#include "elements.h"
#include "theme.h"

// Order of the images in ui_art.t3x (tools/gen_ui_art.py)
enum { UI_ART_WOOD, UI_ART_FELT, UI_ART_SHELF, UI_ART_MYSTIC, UI_ART_MAP, UI_ART_MERCHANT, UI_ART_MAP_BATTLEFIELD };

typedef enum {
    UI_ID_NONE = -1,
    UI_ID_HINT, UI_ID_CLEAR, UI_ID_MAP,  // the workbench's buttons
    UI_ID_PAL_SEARCH, UI_ID_PAL_SORT, UI_ID_PAL_CLOSE,
    UI_ID_TITLE_GO,
    UI_ID_MENU0,                     // menu rows: UI_ID_MENU0 + row
    UI_ID_SLOT0 = UI_ID_MENU0 + 12,  // toolbar: UI_ID_SLOT0 + slot (the Palette button is slot 5)
    UI_ID_WEAVE0 = UI_ID_SLOT0 + 6,  // weaving screens: UI_ID_WEAVE0 + control
    UI_ID_SHARE0 = UI_ID_WEAVE0 + 48,  // the Scrying Pool: UI_ID_SHARE0 + control
    UI_ID_GUEST0 = UI_ID_SHARE0 + 16,  // Guestbook: UI_ID_GUEST0 + control (Close, then a well per visitor)
    UI_ID_INFO0 = UI_ID_GUEST0 + 24,   // Info page: UI_ID_INFO0 + control (Close, tabs, topics)
    UI_ID_TIP0 = UI_ID_INFO0 + 16,     // tutorial tips: UI_ID_TIP0 + control
    UI_ID_SHACK0 = UI_ID_TIP0 + 4,     // the Mystic's Shack: UI_ID_SHACK0 + control
    UI_ID_MAP0 = UI_ID_SHACK0 + 10,    // the Map: UI_ID_MAP0 + control
    UI_ID_MARKET0 = UI_ID_MAP0 + 4,    // the Market: UI_ID_MARKET0 + control
    UI_ID_REVEAL0 = UI_ID_MARKET0 + 4, // the reveal's dialog
    UI_ID_GHOST = UI_ID_REVEAL0 + 1,   // Corvin's welcome: Next
    UI_ID_COUNT = UI_ID_GHOST + 1,
} UiId;

// Control flags
#define UI_FOCUS    0x01  // selected with the buttons (brass rim, glint)
#define UI_DISABLED 0x02
#define UI_DANGER   0x04  // destructive action
#define UI_ACCENT   0x08  // something waiting (e.g. a hint to use)
#define UI_TARGET   0x10  // a drop target under a dragged element
#define UI_ON_FELT  0x20  // cards: drawn on the felt mat rather than the desk
#define UI_MARKER   0x40  // wells: a small brass dot (element is on the toolbar)
#define UI_ON       0x80  // buttons: a toggle that is on (brass face, dark ink)

void ui_init(void);
// Call every frame, before drawing.
void ui_input(u32 down, u32 held);
void ui_update(float dt);
// 0..1 sine wave at `speed` rad/s.
float ui_pulse(float speed);
// Plays a control's press animation (for button / key input; touch is automatic).
void ui_press(int id);
// Blend of two colours (t = 0 gives a, 1 gives b).
u32 ui_mix(u32 a, u32 b, float t);

// --- Surfaces ----------------------------------------------------------------------------
void ui_desk(void);                         // top screen: wood + drifting dust
void ui_mat(void);                          // bottom screen: felt
void ui_mat_part(float x, float y, float w, float h);  // redraws part of the felt
void ui_shelf(void);                        // the toolbar ledge, from TRAY_Y down
// Ribbon banner with a title on the left and a note on the right.
void ui_ribbon(float x, float y, float w, float h, const char* title, const char* note);
// Top-screen header: the ribbon plus a brass progress tube (0..1).
void ui_header(const char* title, const char* note, float progress);
// The Aether counter (gem + amount) centred on x, text top at y. flash 0..1 lights the gem.
// gain shows beside it ("+gain", or "-spent" in red for gain < 0), rising and fading as fade
// goes from 1 to 0.
void ui_aether(float x, float y, int amount, float flash, int gain, float fade);
void ui_progress(float x, float y, float w, float t);
// A price: a small tag with an Aether gem and the amount, its right edge at x and top at y.
// Red when the player can't pay it. Returns its width.
float ui_price(float x, float y, int cost, bool afford);
// The ring round the chosen button of a choice (drawn after the button, w x h its size).
void ui_chosen(float x, float y, float w, float h);
// A lightning bolt (energy), about 8 x 13 px at scale 1, centred on (cx, cy).
void ui_bolt(float cx, float cy, float scale);
// The Battlefield's energy in a well: the bolt, the amount and a bar (red when below a spell).
void ui_energy(float x, float y, float w, float h, int energy, int max);
// Parchment card (shadow, ruled frame, brass pins, folded corner).
void ui_card(float x, float y, float w, float h, int flags);
// Parchment disc behind a 2x icon on a card.
void ui_icon_disc(float cx, float cy);
// Category tag; returns its width.
float ui_chip(float x, float y, int category);
// Text with a soft shadow, for lines drawn straight on the wood or felt.
void ui_text_shadow(float x, float y, float size, u32 color, int align, const char* fmt, ...)
    __attribute__((format(printf, 6, 7)));

// --- Controls ----------------------------------------------------------------------------
// Leather-and-brass pill button. text_size as for gfx_text.
void ui_button(int id, float x, float y, float w, float h, const char* label, float text_size, int flags);
// Recessed well for an element (toolbar slots, grids). Draw the icon on top afterwards;
// ui_well_offset() says how far a pressed well pushes its contents down.
void ui_well(int id, float x, float y, float w, float h, int flags);
float ui_well_offset(int id);
// Brass plate for the toolbar's Palette button.
void ui_palette_plate(int id, float x, float y, float w, float h, bool open, int flags);
// Parchment text field (pill) with a placeholder.
void ui_field(int id, float x, float y, float w, float h, const char* text, bool placeholder);
// Brass slider rail with a knob at t (0..1).
void ui_slider(float x, float y, float w, float t, bool focus);
// Brass scroll bar: the knob is `frac` of the track, at position t (0..1).
void ui_scrollbar(float x, float y, float h, float t, float frac);
// Pulsing brass ring around a workspace item that a drop would combine with.
void ui_target_ring(float x, float y, float w, float h, bool strong);
// Dims the screen behind a dialog.
void ui_scrim(float w, float h);
// Parchment dialog with a wax seal at the top.
void ui_dialog(float x, float y, float w, float h);

// --- Weaving -------------------------------------------------------------------------------
// Parchment box with wrapped text (multi-line fields).
void ui_textbox(int id, float x, float y, float w, float h, const char* text, bool placeholder);
// Tool pictures for the sprite editor, 20 x 20 with the top-left at (x, y).
enum { UI_GLYPH_PENCIL, UI_GLYPH_ERASER, UI_GLYPH_FILL, UI_GLYPH_PICKER, UI_GLYPH_UNDO, UI_GLYPH_REDO,
       UI_GLYPH_COUNT };
void ui_glyph(int glyph, float x, float y, bool dim);
// A colour swatch; the selected one has a brass ring.
void ui_swatch(int id, float x, float y, float size, u32 color, bool selected);
// Checkerboard showing transparency.
void ui_checker(float x, float y, float w, float h, float cell);
// A small brass padlock (a locked place on the Map) centred on (cx, cy): 10 x 13.
void ui_padlock(float cx, float cy);
// A folded map (the workbench's Map button), 16 x 12, top left at (x, y).
void ui_map_picture(float x, float y);
