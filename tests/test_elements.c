// Host-side unit tests for the element database and recipe lookup.
// Run with: make test   (builds with the host compiler, not devkitARM)
#include <stdio.h>
#include <string.h>

#include "elements.h"

static int s_failures = 0;
static int s_checks = 0;

#define CHECK(cond, ...)                                              \
    do {                                                              \
        s_checks++;                                                   \
        if (!(cond)) {                                                \
            s_failures++;                                             \
            printf("FAIL %s:%d: %s -- ", __FILE__, __LINE__, #cond);  \
            printf(__VA_ARGS__);                                      \
            printf("\n");                                             \
        }                                                             \
    } while (0)

static const char* name_of(ElementId e)
{
    return element_valid(e) ? g_elements[e].id : "NONE";
}

static void test_table_sorted(void)
{
    for (int i = 1; i < RECIPE_COUNT; i++)
        CHECK(g_recipes[i - 1].key < g_recipes[i].key, "recipe %d not strictly after %d", i, i - 1);
    for (int i = 0; i < RECIPE_COUNT; i++) {
        ElementId a = g_recipes[i].key >> 16, b = g_recipes[i].key & 0xFFFF;
        CHECK(a <= b, "recipe %d key not normalised", i);
        CHECK(element_valid(a) && element_valid(b) && element_valid(g_recipes[i].result),
              "recipe %d references an invalid element", i);
    }
}

static void test_every_recipe_both_orders(void)
{
    for (int i = 0; i < RECIPE_COUNT; i++) {
        ElementId a = g_recipes[i].key >> 16, b = g_recipes[i].key & 0xFFFF;
        ElementId want = g_recipes[i].result;
        CHECK(element_combine(a, b) == want, "%s + %s", name_of(a), name_of(b));
        CHECK(element_combine(b, a) == want, "%s + %s (swapped)", name_of(b), name_of(a));
    }
}

static void test_exhaustive_pairs(void)
{
    int found = 0;
    for (ElementId a = 0; a < ELEMENT_COUNT; a++)
        for (ElementId b = a; b < ELEMENT_COUNT; b++)
            if (element_combine(a, b) != ELEMENT_NONE)
                found++;
    CHECK(found == RECIPE_COUNT, "found %d combinable pairs, expected %d", found, RECIPE_COUNT);
}

static void test_known_recipes(void)
{
    CHECK(element_combine(EL_WATER, EL_FIRE) == EL_STEAM, "water + fire");
    CHECK(element_combine(EL_FIRE, EL_WATER) == EL_STEAM, "fire + water");
    CHECK(element_combine(EL_WATER, EL_WATER) == EL_SEA, "water + water (self)");
    CHECK(element_combine(EL_SWAMP, EL_LIGHTNING) == EL_LIFE, "swamp + lightning");
    CHECK(element_combine(EL_FIRE, EL_FIRE) == ELEMENT_NONE, "fire + fire has no recipe");
    CHECK(element_combine(EL_GLASS, EL_ASH) == ELEMENT_NONE, "glass + ash has no recipe");
}

static void test_invalid_ids(void)
{
    CHECK(element_combine(ELEMENT_NONE, EL_FIRE) == ELEMENT_NONE, "NONE + fire");
    CHECK(element_combine(EL_FIRE, ELEMENT_COUNT) == ELEMENT_NONE, "fire + out of range");
    CHECK(element_info(ELEMENT_COUNT) == NULL, "info out of range");
    CHECK(element_info(EL_FIRE) != NULL, "info fire");
}

static void test_find(void)
{
    for (ElementId e = 0; e < ELEMENT_COUNT; e++)
        CHECK(element_find(g_elements[e].id) == e, "find '%s'", g_elements[e].id);
    CHECK(element_find("unobtainium") == ELEMENT_NONE, "unknown id");
    CHECK(element_find(NULL) == ELEMENT_NONE, "NULL id");
}

static void test_recipes_for(void)
{
    int cursor = 0, n = 0;
    ElementId a, b;
    while (element_next_recipe_for(EL_STONE, &cursor, &a, &b)) {
        CHECK(element_combine(a, b) == EL_STONE, "recipe for stone: %s + %s", name_of(a), name_of(b));
        n++;
    }
    CHECK(n == 2, "stone has %d recipes, expected 2", n);

    for (ElementId e = 0; e < ELEMENT_COUNT; e++) {
        cursor = 0;
        bool has = element_next_recipe_for(e, &cursor, &a, &b);
        bool base = g_elements[e].flags & ELEMENT_BASE;
        CHECK(has != base, "%s: base=%d but has recipe=%d", g_elements[e].id, base, has);
    }
}

static void test_flags(void)
{
    int base = 0;
    for (ElementId e = 0; e < ELEMENT_COUNT; e++) {
        if (g_elements[e].flags & ELEMENT_BASE)
            base++;
        bool used = false;
        for (int i = 0; i < RECIPE_COUNT; i++) {
            ElementId a = g_recipes[i].key >> 16, b = g_recipes[i].key & 0xFFFF;
            if (a == e || b == e)
                used = true;
        }
        bool terminal = g_elements[e].flags & ELEMENT_TERMINAL;
        CHECK(terminal == !used, "%s: terminal flag %d but used=%d", g_elements[e].id, terminal, used);
        CHECK(g_elements[e].category < CATEGORY_COUNT, "%s: bad category", g_elements[e].id);
    }
    CHECK(base == BASE_ELEMENT_COUNT, "base count %d vs %d", base, BASE_ELEMENT_COUNT);
}

static void test_reachability(void)
{
    bool known[ELEMENT_COUNT] = { 0 };
    for (ElementId e = 0; e < ELEMENT_COUNT; e++)
        known[e] = g_elements[e].flags & ELEMENT_BASE;
    bool grew = true;
    while (grew) {
        grew = false;
        for (ElementId a = 0; a < ELEMENT_COUNT; a++)
            for (ElementId b = a; b < ELEMENT_COUNT; b++) {
                if (!known[a] || !known[b])
                    continue;
                ElementId r = element_combine(a, b);
                if (r != ELEMENT_NONE && !known[r])
                    known[r] = grew = true;
            }
    }
    for (ElementId e = 0; e < ELEMENT_COUNT; e++)
        CHECK(known[e], "%s is unreachable", g_elements[e].id);
}

int main(void)
{
    test_table_sorted();
    test_every_recipe_both_orders();
    test_exhaustive_pairs();
    test_known_recipes();
    test_invalid_ids();
    test_find();
    test_recipes_for();
    test_flags();
    test_reachability();
    printf("%s: %d checks, %d failed (%d elements, %d recipes)\n",
           s_failures ? "FAILED" : "OK", s_checks, s_failures, ELEMENT_COUNT, RECIPE_COUNT);
    return s_failures ? 1 : 0;
}
