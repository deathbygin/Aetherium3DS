#include "game.h"

#include <string.h>

void game_clear(GameState* g)
{
    memset(g, 0, sizeof(*g));
}

bool game_discover(GameState* g, ElementId e)
{
    if (!element_valid(e) || g->discovered[e])
        return false;
    g->discovered[e] = true;
    g->order[g->count++] = e;
    return true;
}

void game_ensure_base(GameState* g)
{
    for (ElementId e = 0; e < ELEMENT_COUNT; e++)
        if (g_elements[e].flags & ELEMENT_BASE)
            game_discover(g, e);
}

void game_new(GameState* g)
{
    game_clear(g);
    game_ensure_base(g);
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

bool game_mark_recipe(GameState* g, int index)
{
    if (index < 0 || index >= RECIPE_COUNT || g->recipe_found[index])
        return false;
    g->recipe_found[index] = true;
    g->recipes_found++;
    return true;
}

void game_backfill_recipes(GameState* g)
{
    for (int k = 0; k < g->count; k++) {
        ElementId e = g->order[k];
        if (g_elements[e].flags & ELEMENT_BASE)
            continue;
        int fallback = -1, chosen = -1;
        for (int i = 0; i < RECIPE_COUNT && chosen < 0; i++) {
            if (g_recipes[i].result != e)
                continue;
            if (g->recipe_found[i])
                chosen = -2;  // already has one
            else if (game_has(g, recipe_a(i)) && game_has(g, recipe_b(i)))
                chosen = i;
            else if (fallback < 0)
                fallback = i;
        }
        if (chosen == -2)
            continue;
        game_mark_recipe(g, chosen >= 0 ? chosen : fallback);
    }
}

CombineOutcome game_combine(GameState* g, ElementId a, ElementId b, ElementId* result)
{
    int i = element_recipe_index(a, b);
    ElementId r = i < 0 ? ELEMENT_NONE : g_recipes[i].result;
    if (result)
        *result = r;
    if (r == ELEMENT_NONE)
        return COMBINE_NOTHING;
    game_mark_recipe(g, i);
    bool is_new = game_discover(g, r);
    game_add_aether(g, is_new ? AETHER_NEW : AETHER_KNOWN);
    return is_new ? COMBINE_NEW : COMBINE_KNOWN;
}

void game_add_aether(GameState* g, int amount)
{
    long v = (long)g->aether + amount;
    g->aether = v < 0 ? 0 : v > AETHER_MAX ? AETHER_MAX : (int)v;
}
