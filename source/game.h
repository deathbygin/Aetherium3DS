#pragma once
// Discovery state and combining rules. Plain C (host-testable).
#include <stdbool.h>

#include "elements.h"

// Aether: the money of the workbench (see ECONOMY.md). The palette is a catalog: taking an
// element out of it costs its price (the four base elements are free), a discovery pays its
// price back, a combination that makes nothing costs a little, and visitors pay for what
// they're given. It buys weaving and hints too.
#define AETHER_FIZZLE      1     // a combination that makes nothing
#define AETHER_WEAVE_COST  100
#define AETHER_HINT_COST   100
#define AETHER_WOVEN_EXTRA 20    // a woven element costs its two ingredients plus this
#define AETHER_MAX         999999

// What has happened at the Map's places (map.c), for their stats.
typedef struct {
    int shared;  // woven elements sent from the Scrying Pool
    int scryed;  // friends' elements received there
    int coins;   // Play Coins given to the Mystic (for Aether or energy)
    int sold;    // elements sold to the Market (in demand when discovered)
    int earned;  // Aether the Market paid for them
    int revealed;  // places whose fog has lifted (their reveal has played), as bits 1 << PlaceId
    int energy_coins;  // of the coins, those traded for the Battlefield's energy
} PlaceStats;

typedef struct {
    bool discovered[ELEMENT_COUNT];
    ElementId order[ELEMENT_COUNT];  // discovery order (the tray shows this)
    int count;
    bool recipe_found[RECIPE_COUNT]; // combinations the player has actually made
    int recipes_found;
    int aether;
    WovenDef woven[WOVEN_MAX];       // elements the player wove, by woven index
    int woven_count;
    PlaceStats places;
} GameState;

// Why a weave can't be made (game_weave_check).
typedef enum {
    WEAVE_OK,
    WEAVE_BAD_PAIR,     // an ingredient is unknown or undiscovered
    WEAVE_HAS_RESULT,   // the pair already makes something
    WEAVE_FULL,         // WOVEN_MAX reached
    WEAVE_NO_AETHER,    // fewer than AETHER_WEAVE_COST
    WEAVE_NO_NAME,
    WEAVE_NAME_TAKEN,   // matches an element's name (any case)
    WEAVE_NO_DESC,
    WEAVE_BAD_CATEGORY,
} WeaveCheck;

typedef enum {
    COMBINE_NOTHING,  // no recipe for this pair (costs AETHER_FIZZLE, or what's left)
    COMBINE_KNOWN,    // recipe exists, result already discovered
    COMBINE_NEW,      // recipe exists, result newly discovered
    COMBINE_WOVEN,    // the pair makes an element the player wove (earns nothing)
} CombineOutcome;

// Fresh game: only the base elements are discovered.
void game_new(GameState* g);

// Empty state with nothing discovered (used when rebuilding from a save).
void game_clear(GameState* g);

// Marks `e` discovered and appends it to the order. False if invalid or already known.
bool game_discover(GameState* g, ElementId e);

// Adds any base elements that are missing (e.g. from an old or edited save).
void game_ensure_base(GameState* g);

// Marks recipe `index` as found. False if invalid or already found.
bool game_mark_recipe(GameState* g, int index);

// For saves made before recipes were tracked: gives every discovered element
// that has no found recipe one recipe whose ingredients are both discovered.
void game_backfill_recipes(GameState* g);

// Adds Aether, capped at AETHER_MAX (negative amounts spend it, down to 0).
void game_add_aether(GameState* g, int amount);

// What `e` costs to take from the palette: a built-in element's price, or a woven one's two
// ingredients plus AETHER_WOVEN_EXTRA. 0 for the base elements (and unknown ids).
int game_element_cost(const GameState* g, ElementId e);
bool game_can_afford(const GameState* g, ElementId e);
// Pays for `e` if the player has the Aether; false (nothing spent) if not.
bool game_buy(GameState* g, ElementId e);

// True for a discovered built-in element or an existing woven one.
bool game_has(const GameState* g, ElementId e);
bool game_complete(const GameState* g);

// Position of built-in `e` in discovery order, or -1.
int game_order_index(const GameState* g, ElementId e);

// Name and category of a built-in or woven element of this game ("?" / 0 if unknown).
const char* game_element_name(const GameState* g, ElementId e);
int game_element_category(const GameState* g, ElementId e);
// Its hidden types (bit TRAIT_*): a built-in element's from the data, a woven one's as its
// weaver chose; 0 if unknown.
uint32_t game_element_traits(const GameState* g, ElementId e);

// Sort key for "found" order, built-in and woven elements together; -1 if not known.
long game_found_rank(const GameState* g, ElementId e);

// --- Weaving ------------------------------------------------------------------------
// Copies text the player typed: printable ASCII (but no '|') and the accented letters of
// Latin-1 and Latin Extended-A (U+00A1..U+017F: ä, é, ñ, ß, œ ...), spaces collapsed and trimmed,
// at most max_len characters. dst needs TEXT_BUF(max_len) bytes.
void game_clean_text(char* dst, int max_len, const char* src);

// True if a + b could be woven now: both known, the pair makes nothing, there is room,
// and the player has the Aether. (The prompt is only offered then.)
bool game_can_weave(const GameState* g, ElementId a, ElementId b);

// Checks a full weave (the text is checked as game_clean_text would leave it).
WeaveCheck game_weave_check(const GameState* g, ElementId a, ElementId b, const char* name, const char* desc,
                            int category);

// Weaves a new element from a + b: spends AETHER_WEAVE_COST and adds it.
// Returns its id, or ELEMENT_NONE if game_weave_check fails.
ElementId game_weave(GameState* g, ElementId a, ElementId b, const char* name, const char* desc, int category);

// Importing a woven element shared by another player (share.c): like weaving, but a and b
// must be built-in elements (discovered or not) and no Aether is spent. The element joins
// the game straight away. game_import returns its id, or ELEMENT_NONE if the check fails.
WeaveCheck game_import_check(const GameState* g, ElementId a, ElementId b, const char* name, const char* desc,
                             int category);
ElementId game_import(GameState* g, ElementId a, ElementId b, const char* name, const char* desc, int category);

// Sets woven element `e`'s types (bits past TRAIT_COUNT are dropped).
void game_set_woven_traits(GameState* g, ElementId e, uint32_t traits);
// Records who wove woven element `e` (a 3DS username; cleaned like other text, "" = not known).
void game_set_woven_by(GameState* g, ElementId e, const char* by);
// "Woven by ..." for a woven element: its creator, or "a friend" when not known. NULL if `e`
// is not woven.
const char* game_woven_by(const GameState* g, ElementId e);
// A 3DS username (UTF-16, up to n units, stops at 0) as text the game can draw and save (dst:
// TEXT_BUF(WOVEN_BY_MAX) bytes): characters game_clean_text wouldn't keep become '?'. A name
// with no letter or digit left becomes "Unknown".
void game_name_from_utf16(char* dst, const uint16_t* src, int n);

// The woven element that a + b makes, or ELEMENT_NONE.
ElementId game_woven_for(const GameState* g, ElementId a, ElementId b);

// Combines a and b. *result receives the recipe result (or ELEMENT_NONE).
// A new result is marked discovered and appended to the discovery order, and pays its
// discovery price (ElementInfo.payback). Remaking a known element pays nothing; a pair that
// makes nothing costs AETHER_FIZZLE (or whatever is left, down to 0).
CombineOutcome game_combine(GameState* g, ElementId a, ElementId b, ElementId* result);
