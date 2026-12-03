#include "hints.h"

void hints_new(HintState* h)
{
    h->banked = HINT_START;
    h->disc_progress = 0;
    h->time_progress = 0;
    h->target = ELEMENT_NONE;
    h->level = 0;
}

static int recipe_ready_for(const GameState* g, ElementId e)
{
    for (int i = 0; i < RECIPE_COUNT; i++)
        if (g_recipes[i].result == e && game_has(g, recipe_a(i)) && game_has(g, recipe_b(i)))
            return i;
    return -1;
}

ElementId hints_pick_target(const GameState* g)
{
    for (ElementId e = 0; e < ELEMENT_COUNT; e++)
        if (!game_has(g, e) && recipe_ready_for(g, e) >= 0)
            return e;
    return ELEMENT_NONE;
}

bool hints_recipe(const HintState* h, const GameState* g, ElementId* a, ElementId* b)
{
    if (h->target == ELEMENT_NONE)
        return false;
    int i = recipe_ready_for(g, h->target);
    if (i < 0)
        return false;
    *a = recipe_a(i);
    *b = recipe_b(i);
    return true;
}

void hints_validate(HintState* h, const GameState* g)
{
    if (h->banked < 0) h->banked = 0;
    if (h->banked > HINT_MAX_BANK) h->banked = HINT_MAX_BANK;
    if (h->disc_progress < 0 || h->disc_progress >= HINT_PER_DISCOVERIES) h->disc_progress = 0;
    if (!(h->time_progress >= 0 && h->time_progress < HINT_PLAY_SECONDS)) h->time_progress = 0;
    if (h->target != ELEMENT_NONE &&
        (!element_valid(h->target) || game_has(g, h->target) || recipe_ready_for(g, h->target) < 0)) {
        h->target = ELEMENT_NONE;
    }
    if (h->target == ELEMENT_NONE)
        h->level = 0;
    else if (h->level < 1 || h->level > 2)
        h->level = 1;
}

static int earn(HintState* h, int n)
{
    int before = h->banked;
    h->banked += n;
    if (h->banked > HINT_MAX_BANK)
        h->banked = HINT_MAX_BANK;
    return h->banked - before;
}

int hints_on_discoveries(HintState* h, const GameState* g, int n)
{
    int earned = 0;
    for (int i = 0; i < n; i++) {
        if (++h->disc_progress >= HINT_PER_DISCOVERIES) {
            h->disc_progress = 0;
            earned += earn(h, 1);
        }
    }
    hints_validate(h, g);
    return earned;
}

int hints_update(HintState* h, float dt)
{
    if (h->banked >= HINT_MAX_BANK) {  // full: time does not count towards more
        h->time_progress = 0;
        return 0;
    }
    h->time_progress += dt;
    if (h->time_progress < HINT_PLAY_SECONDS)
        return 0;
    h->time_progress -= HINT_PLAY_SECONDS;
    return earn(h, 1);
}

HintResult hints_use(HintState* h, const GameState* g)
{
    hints_validate(h, g);
    if (h->target != ELEMENT_NONE) {
        if (h->level == 1 && h->banked > 0) {
            h->banked--;
            h->level = 2;
            return HINT_UPGRADED;
        }
        return HINT_REPEAT;
    }
    ElementId t = hints_pick_target(g);
    if (t == ELEMENT_NONE)
        return HINT_ALL_FOUND;
    if (h->banked == 0)
        return HINT_EMPTY;
    h->banked--;
    h->target = t;
    h->level = 1;
    return HINT_NEW;
}
