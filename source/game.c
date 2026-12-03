#include "game.h"

#include <string.h>

void game_new(GameState* g)
{
    memset(g, 0, sizeof(*g));
    for (ElementId e = 0; e < ELEMENT_COUNT; e++) {
        if (g_elements[e].flags & ELEMENT_BASE) {
            g->discovered[e] = true;
            g->order[g->count++] = e;
        }
    }
}

bool game_has(const GameState* g, ElementId e)
{
    return element_valid(e) && g->discovered[e];
}

bool game_complete(const GameState* g)
{
    return g->count == ELEMENT_COUNT;
}

int game_order_index(const GameState* g, ElementId e)
{
    for (int i = 0; i < g->count; i++)
        if (g->order[i] == e)
            return i;
    return -1;
}

CombineOutcome game_combine(GameState* g, ElementId a, ElementId b, ElementId* result)
{
    ElementId r = element_combine(a, b);
    if (result)
        *result = r;
    if (r == ELEMENT_NONE)
        return COMBINE_NOTHING;
    if (g->discovered[r])
        return COMBINE_KNOWN;
    g->discovered[r] = true;
    g->order[g->count++] = r;
    return COMBINE_NEW;
}
