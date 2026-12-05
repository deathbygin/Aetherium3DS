#pragma once
// Element database: generated tables (elements_data.c) + lookup functions.
// Plain C with no 3DS dependencies, so it also compiles for host unit tests.
#include <stdbool.h>
#include <stdint.h>

#include "elements_ids.h"

typedef uint16_t ElementId;
#define ELEMENT_NONE ((ElementId)0xFFFF)

// Woven elements: made by the player (see game.h). Their ids follow the built-in ones,
// ELEMENT_COUNT + 0 .. ELEMENT_COUNT + WOVEN_MAX - 1, in the order they were woven.
#define WOVEN_MAX        200
#define ELEMENT_TOTAL    (ELEMENT_COUNT + WOVEN_MAX)
#define ELEMENT_NAME_MAX 14  // characters, for every element (checked by gen_elements.py)
#define ELEMENT_DESC_MAX 64
#define WOVEN_BY_MAX     10  // a woven element's creator: a 3DS username is at most 10 characters
// Bytes for a text of n characters: UTF-8, where an accented letter takes two (game_clean_text
// keeps nothing longer).
#define TEXT_BUF(n)      ((n) * 2 + 1)

enum {
    ELEMENT_BASE = 1 << 0,      // available from the start
    ELEMENT_TERMINAL = 1 << 1,  // not used as an ingredient in any recipe
};

typedef struct {
    const char* id;    // stable string id, e.g. "steam"
    const char* name;  // display name
    const char* description;
    uint8_t category;  // CAT_*
    uint8_t flags;     // ELEMENT_*
    uint16_t cost;     // Aether to take it from the palette (0: base elements); see ECONOMY.md
    uint16_t payback;  // Aether its discovery pays: its cost, or its cheapest ingredients' if more
    uint32_t traits;   // its hidden types: bit TRAIT_* (data/traits.csv)
} ElementInfo;

// A hidden type (hot, edible, ...). Visitors ask by type; the player never sees an element's
// types, only those they give their own woven elements.
typedef struct {
    const char* id;       // stable string id (saves and share codes use it)
    const char* name;     // "Hot", for the weaving screen's picker
    const char* missing;  // a visitor's near miss: "Close, but <missing>."
} TraitInfo;

typedef struct {
    const char* id;
    const char* name;
    uint32_t color;  // 0xRRGGBB
} CategoryInfo;

typedef struct {
    uint32_t key;  // (min(a,b) << 16) | max(a,b)
    ElementId result;
} RecipeEntry;

typedef struct {
    char name[TEXT_BUF(ELEMENT_NAME_MAX)];
    char desc[TEXT_BUF(ELEMENT_DESC_MAX)];
    uint8_t category;  // CAT_*
    ElementId a, b;    // the pair it is woven from (ELEMENT_NONE if lost from a damaged save)
    int16_t after;     // built-in discoveries made before it (places it in "found" order)
    char by[TEXT_BUF(WOVEN_BY_MAX)];  // who wove it: their 3DS username ("" = not known)
    uint32_t traits;   // the types its weaver chose (bit TRAIT_*)
} WovenDef;

static inline bool element_is_woven(ElementId e) { return e >= ELEMENT_COUNT && e < ELEMENT_TOTAL; }
static inline int woven_index(ElementId e) { return (int)e - ELEMENT_COUNT; }
static inline ElementId woven_id(int i) { return (ElementId)(ELEMENT_COUNT + i); }

extern const ElementInfo g_elements[ELEMENT_COUNT];
extern const CategoryInfo g_categories[CATEGORY_COUNT];
extern const TraitInfo g_traits[TRAIT_COUNT];
#define TRAITS_ALL ((uint32_t)(TRAIT_COUNT >= 32 ? 0xFFFFFFFFu : (1u << TRAIT_COUNT) - 1))

// The type with string id `id`, or -1.
int trait_find(const char* id);
extern const RecipeEntry g_recipes[RECIPE_COUNT];

// True for a built-in element id.
static inline bool element_valid(ElementId e) { return e < ELEMENT_COUNT; }

// The woven elements the UI shows: main binds the live game's table once, and
// element_info() then answers for woven ids too (count is read on every call).
void elements_bind_woven(const WovenDef* defs, const int* count);

// Info for a built-in element or a bound woven one, or NULL.
const ElementInfo* element_info(ElementId e);
// Its name, or "?" for an unknown id.
const char* element_name(ElementId e);

// The string id used in save files: the built-in id, or "~N" for woven element N.
const char* element_key(ElementId e);

// Result of combining a and b (order does not matter), or ELEMENT_NONE.
ElementId element_combine(ElementId a, ElementId b);

// Index into g_recipes of the recipe for a + b (either order), or -1.
int element_recipe_index(ElementId a, ElementId b);

// Ingredients of recipe `i` (recipe_a <= recipe_b).
static inline ElementId recipe_a(int i) { return (ElementId)(g_recipes[i].key >> 16); }
static inline ElementId recipe_b(int i) { return (ElementId)(g_recipes[i].key & 0xFFFF); }

// Finds an element by its string id; ELEMENT_NONE if unknown.
ElementId element_find(const char* id);

// Iterates over every recipe that produces `result`. Pass *cursor = 0 to start;
// returns false when there are no more. Fills *a <= *b.
bool element_next_recipe_for(ElementId result, int* cursor, ElementId* a, ElementId* b);
