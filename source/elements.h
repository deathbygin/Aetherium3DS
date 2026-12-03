#pragma once
// Element database: generated tables (elements_data.c) + lookup functions.
// Plain C with no 3DS dependencies, so it also compiles for host unit tests.
#include <stdbool.h>
#include <stdint.h>

#include "elements_ids.h"

typedef uint16_t ElementId;
#define ELEMENT_NONE ((ElementId)0xFFFF)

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
} ElementInfo;

typedef struct {
    const char* id;
    const char* name;
    uint32_t color;  // 0xRRGGBB
} CategoryInfo;

typedef struct {
    uint32_t key;  // (min(a,b) << 16) | max(a,b)
    ElementId result;
} RecipeEntry;

extern const ElementInfo g_elements[ELEMENT_COUNT];
extern const CategoryInfo g_categories[CATEGORY_COUNT];
extern const RecipeEntry g_recipes[RECIPE_COUNT];

static inline bool element_valid(ElementId e) { return e < ELEMENT_COUNT; }

// Info for an element, or NULL if the id is out of range.
const ElementInfo* element_info(ElementId e);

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
