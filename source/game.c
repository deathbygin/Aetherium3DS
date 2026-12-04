#include "game.h"

#include <ctype.h>
#include <stdio.h>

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
    if (element_is_woven(e))
        return woven_index(e) < g->woven_count;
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

const char* game_element_name(const GameState* g, ElementId e)
{
    if (element_valid(e))
        return g_elements[e].name;
    return game_has(g, e) ? g->woven[woven_index(e)].name : "?";
}

int game_element_category(const GameState* g, ElementId e)
{
    if (element_valid(e))
        return g_elements[e].category;
    return game_has(g, e) ? g->woven[woven_index(e)].category : 0;
}

long game_found_rank(const GameState* g, ElementId e)
{
    // Built-in k: (2k+1)W. Woven i, made after n built-in discoveries: 2nW + i,
    // which falls between built-in n-1 and built-in n.
    if (element_is_woven(e)) {
        int i = woven_index(e);
        return i < g->woven_count ? 2L * g->woven[i].after * WOVEN_MAX + i : -1;
    }
    int k = game_order_index(g, e);
    return k < 0 ? -1 : (2L * k + 1) * WOVEN_MAX;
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
    if (r == ELEMENT_NONE) {
        r = game_woven_for(g, a, b);
        if (result)
            *result = r;
        return r == ELEMENT_NONE ? COMBINE_NOTHING : COMBINE_WOVEN;
    }
    if (result)
        *result = r;
    game_mark_recipe(g, i);
    bool is_new = game_discover(g, r);
    game_add_aether(g, is_new ? AETHER_NEW : AETHER_KNOWN);
    return is_new ? COMBINE_NEW : COMBINE_KNOWN;
}

ElementId game_woven_for(const GameState* g, ElementId a, ElementId b)
{
    for (int i = 0; i < g->woven_count; i++) {
        const WovenDef* d = &g->woven[i];
        if ((d->a == a && d->b == b) || (d->a == b && d->b == a))
            return woven_id(i);
    }
    return ELEMENT_NONE;
}

void game_clean_text(char* dst, int max_len, const char* src)
{
    int n = 0;
    bool space = false;
    for (; src && *src && n < max_len; src++) {
        unsigned char c = (unsigned char)*src;
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            space = n > 0;
            continue;
        }
        if (c < 32 || c > 126 || c == '|')
            continue;
        if (space) {
            if (n >= max_len - 1)
                break;  // no room for the space and another character
            dst[n++] = ' ';
        }
        space = false;
        dst[n++] = (char)c;
    }
    dst[n] = '\0';
}

static bool same_name(const char* x, const char* y)
{
    for (; *x && *y; x++, y++)
        if (tolower((unsigned char)*x) != tolower((unsigned char)*y))
            return false;
    return *x == *y;
}

bool game_can_weave(const GameState* g, ElementId a, ElementId b)
{
    return game_has(g, a) && game_has(g, b) && element_combine(a, b) == ELEMENT_NONE &&
           game_woven_for(g, a, b) == ELEMENT_NONE && g->woven_count < WOVEN_MAX && g->aether >= AETHER_WEAVE_COST;
}

// The checks for weaving (woven = true: the player's own weave, which needs both
// ingredients discovered and the Aether) and for importing a shared element (built-in
// ingredients, discovered or not; free).
static WeaveCheck check_new_woven(const GameState* g, ElementId a, ElementId b, const char* name, const char* desc,
                                  int category, bool woven)
{
    if (woven ? !game_has(g, a) || !game_has(g, b) : !element_valid(a) || !element_valid(b))
        return WEAVE_BAD_PAIR;
    if (element_combine(a, b) != ELEMENT_NONE || game_woven_for(g, a, b) != ELEMENT_NONE)
        return WEAVE_HAS_RESULT;
    if (g->woven_count >= WOVEN_MAX)
        return WEAVE_FULL;
    if (woven && g->aether < AETHER_WEAVE_COST)
        return WEAVE_NO_AETHER;
    char clean[ELEMENT_DESC_MAX + 1];
    game_clean_text(clean, ELEMENT_NAME_MAX, name);
    if (!clean[0])
        return WEAVE_NO_NAME;
    for (int i = 0; i < ELEMENT_COUNT; i++)
        if (same_name(clean, g_elements[i].name))
            return WEAVE_NAME_TAKEN;
    for (int i = 0; i < g->woven_count; i++)
        if (same_name(clean, g->woven[i].name))
            return WEAVE_NAME_TAKEN;
    game_clean_text(clean, ELEMENT_DESC_MAX, desc);
    if (!clean[0])
        return WEAVE_NO_DESC;
    if (category < 0 || category >= CATEGORY_COUNT)
        return WEAVE_BAD_CATEGORY;
    return WEAVE_OK;
}

WeaveCheck game_weave_check(const GameState* g, ElementId a, ElementId b, const char* name, const char* desc,
                            int category)
{
    return check_new_woven(g, a, b, name, desc, category, true);
}

WeaveCheck game_import_check(const GameState* g, ElementId a, ElementId b, const char* name, const char* desc,
                             int category)
{
    return check_new_woven(g, a, b, name, desc, category, false);
}

static ElementId add_woven(GameState* g, ElementId a, ElementId b, const char* name, const char* desc, int category)
{
    WovenDef* d = &g->woven[g->woven_count];
    game_clean_text(d->name, ELEMENT_NAME_MAX, name);
    game_clean_text(d->desc, ELEMENT_DESC_MAX, desc);
    d->category = (uint8_t)category;
    d->a = a;
    d->b = b;
    d->after = (int16_t)g->count;
    return woven_id(g->woven_count++);
}

ElementId game_weave(GameState* g, ElementId a, ElementId b, const char* name, const char* desc, int category)
{
    if (game_weave_check(g, a, b, name, desc, category) != WEAVE_OK)
        return ELEMENT_NONE;
    game_add_aether(g, -AETHER_WEAVE_COST);
    return add_woven(g, a, b, name, desc, category);
}

ElementId game_import(GameState* g, ElementId a, ElementId b, const char* name, const char* desc, int category)
{
    if (game_import_check(g, a, b, name, desc, category) != WEAVE_OK)
        return ELEMENT_NONE;
    return add_woven(g, a, b, name, desc, category);
}

void game_set_woven_by(GameState* g, ElementId e, const char* by)
{
    if (!element_is_woven(e) || woven_index(e) >= g->woven_count)
        return;
    game_clean_text(g->woven[woven_index(e)].by, WOVEN_BY_MAX, by);
}

const char* game_woven_by(const GameState* g, ElementId e)
{
    if (!element_is_woven(e) || woven_index(e) >= g->woven_count)
        return NULL;
    const char* by = g->woven[woven_index(e)].by;
    return by[0] ? by : "a friend";
}

void game_name_from_utf16(char* dst, const uint16_t* src, int n)
{
    char raw[WOVEN_BY_MAX + 1];
    int k = 0;
    bool usable = false;
    for (int i = 0; i < n && src[i] && k < WOVEN_BY_MAX; i++) {
        uint16_t c = src[i];
        if (c >= 0xDC00 && c <= 0xDFFF)
            continue;  // the second half of a pair: its first half already became '?'
        bool ok = c >= 0x20 && c <= 0x7E && c != '|';
        raw[k++] = ok ? (char)c : '?';
        usable |= ok && ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'));
    }
    raw[k] = '\0';
    game_clean_text(dst, WOVEN_BY_MAX, raw);
    if (!usable || !dst[0])
        snprintf(dst, WOVEN_BY_MAX + 1, "Unknown");
}

void game_add_aether(GameState* g, int amount)
{
    long v = (long)g->aether + amount;
    g->aether = v < 0 ? 0 : v > AETHER_MAX ? AETHER_MAX : (int)v;
}
