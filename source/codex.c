#include "codex.h"

#include <ctype.h>

const char* codex_sort_name(CodexSort s)
{
    switch (s) {
    case SORT_FOUND:    return "Found";
    case SORT_NAME:     return "A-Z";
    case SORT_CATEGORY: return "Type";
    default:            return "?";
    }
}

static int name_cmp(ElementId a, ElementId b)
{
    const char* x = g_elements[a].name;
    const char* y = g_elements[b].name;
    for (; *x && *y; x++, y++) {
        int d = tolower((unsigned char)*x) - tolower((unsigned char)*y);
        if (d)
            return d;
    }
    if (*x || *y)
        return *x ? 1 : -1;
    return (int)a - (int)b;
}

// Negative if a sorts before b.
static int compare(const GameState* g, CodexSort sort, ElementId a, ElementId b)
{
    bool da = game_has(g, a), db = game_has(g, b);
    if (sort == SORT_CATEGORY && g_elements[a].category != g_elements[b].category)
        return (int)g_elements[a].category - (int)g_elements[b].category;
    if (da != db)
        return da ? -1 : 1;  // discovered first
    if (!da)
        return (int)a - (int)b;  // undiscovered: stable by id
    if (sort == SORT_FOUND)
        return game_order_index(g, a) - game_order_index(g, b);
    return name_cmp(a, b);
}

void codex_build(const GameState* g, CodexSort sort, ElementId out[ELEMENT_COUNT])
{
    for (int i = 0; i < ELEMENT_COUNT; i++)
        out[i] = (ElementId)i;
    // Insertion sort: small n, and the order is rebuilt only on open / sort change.
    for (int i = 1; i < ELEMENT_COUNT; i++) {
        ElementId v = out[i];
        int j = i - 1;
        while (j >= 0 && compare(g, sort, out[j], v) > 0) {
            out[j + 1] = out[j];
            j--;
        }
        out[j + 1] = v;
    }
}

int codex_found_recipes_for(const GameState* g, ElementId e, int* out, int max)
{
    int n = 0;
    for (int i = 0; i < RECIPE_COUNT; i++)
        if (g->recipe_found[i] && g_recipes[i].result == e) {
            if (n < max)
                out[n] = i;
            n++;
        }
    return n;
}

int codex_found_uses_of(const GameState* g, ElementId e, int* out, int max)
{
    int n = 0;
    for (int i = 0; i < RECIPE_COUNT; i++)
        if (g->recipe_found[i] && (recipe_a(i) == e || recipe_b(i) == e)) {
            if (n < max)
                out[n] = i;
            n++;
        }
    return n;
}

int codex_total_recipes_for(ElementId e)
{
    int n = 0;
    for (int i = 0; i < RECIPE_COUNT; i++)
        if (g_recipes[i].result == e)
            n++;
    return n;
}
