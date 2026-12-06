#pragma once
// Bottom screen: workspace, palette toolbar, drag & drop (touch) and cursor (buttons).
#include <3ds.h>

#include "game.h"
#include "hints.h"
#include "palette.h"
#include "workspace.h"

typedef enum {
    PLAY_NONE,
    PLAY_USE_HINT,   // Hint button
    PLAY_OPEN_PALETTE,  // Palette button (6th toolbar slot)
    PLAY_OPEN_MAP,   // the Map button (top right)
} PlayAction;

// A pair dropped together that made nothing: dropped element a (now at ax, ay)
// onto b (at bx, by). Main may offer to weave something new from it.
typedef struct {
    ElementId a, b;
    float ax, ay, bx, by;
} WeaveRequest;

// True once after a pair made nothing; fills *out.
bool play_take_weave_request(WeaveRequest* out);
// Replaces the pair's two items with `result` at b's place, hidden until play_reveal_weave
// (the weaving animation shows it meanwhile).
void play_apply_weave(const WeaveRequest* r, ElementId result);
// Shows the woven element with a pop and a burst, and puts it in an empty toolbar slot.
void play_reveal_weave(void);

// --- The Battlefield's spell mode ---------------------------------------------------
// Dropping one element on another weaves them into a spell instead of combining: both leave
// the workspace and main gets a SpellRequest. Visitors stay away and the Hint button shows the
// energy instead.
typedef struct {
    ElementId a, b;  // dropped, and the one it was dropped on
    float x, y;      // where (the centre of b)
} SpellRequest;

void play_set_spell_mode(bool on);
bool play_spell_mode(void);
// Set each frame by main: the energy shown, and whether a spell can be cast now (if not, `why`
// is said and the pair bounces apart like a failed combination).
void play_spell_status(int energy, bool can_cast, const char* why);
// True once after a spell was woven; fills *out.
bool play_take_spell(SpellRequest* out);
// Puts `e` on the workspace for free (a creature's reward), with a pop. False if it's full.
bool play_gift_element(ElementId e);

// Starts play on `g` with an empty workspace (or a copy of `ws` if not NULL).
// `hints` is only read, for the Hint button's counter. New discoveries fill empty
// slots of `palette`, which is otherwise changed only on the Palette page.
void play_init(GameState* g, const Workspace* ws, const HintState* hints, Palette* palette);

// Puts an element on the workspace at a free spot (from the Palette page).
// False if the workspace is full.
bool play_place_element(ElementId e);
// An element's price tag (none for the free base elements), right edge at `right`, top at y.
void play_draw_price(ElementId e, float right, float y);

// Continues a touch drag of `e` picked up on the Palette page at (px, py). It can be
// dropped on the workspace, on a toolbar slot (it goes there) or on Clear (discarded).
void play_begin_drag(ElementId e, float px, float py);
// True while that drag lasts.
bool play_page_drag_active(void);
// True if the toolbar slots changed since the last call (a drop from the Palette page).
bool play_take_palette_dirty(void);

// Drops any element being dragged (it goes back where it came from).
void play_cancel(void);

// The workspace as it should be saved: an element mid-drag from the
// workspace is included at its original position.
void play_snapshot_workspace(Workspace* out);

// True if the workspace changed since the last call.
bool play_take_dirty(void);
// Combinations made since the last call (visitors come sooner the more the player plays).
int play_take_combos(void);
// Failed combinations since the last call.
int play_take_fizzles(void);
// True while an element or the visitor is being dragged.
bool play_busy(void);
// Items on the workspace.
int play_ws_count(void);

PlayAction play_input(u32 down, u32 held, u32 up);
void play_update(float dt);
void play_draw(void);

// The toolbar, shared with the Palette page. Slot under (px, py): 0..4 elements,
// BAR_PALETTE for the Palette button, or -1.
int toolbar_slot_at(float px, float py);
// highlight: slot to outline (or -1); open: draw the Palette button as active.
void toolbar_draw(const Palette* p, int highlight, bool open);
