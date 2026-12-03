#include "elements.h"

#include <string.h>

static uint32_t pair_key(ElementId a, ElementId b)
{
    return a <= b ? ((uint32_t)a << 16) | b : ((uint32_t)b << 16) | a;
}

const ElementInfo* element_info(ElementId e)
{
    return element_valid(e) ? &g_elements[e] : NULL;
}

int element_recipe_index(ElementId a, ElementId b)
{
    if (!element_valid(a) || !element_valid(b))
        return -1;
    uint32_t key = pair_key(a, b);
    int lo = 0, hi = RECIPE_COUNT - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        uint32_t k = g_recipes[mid].key;
        if (k == key)
            return mid;
        if (k < key)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return -1;
}

ElementId element_combine(ElementId a, ElementId b)
{
    int i = element_recipe_index(a, b);
    return i < 0 ? ELEMENT_NONE : g_recipes[i].result;
}

ElementId element_find(const char* id)
{
    if (!id)
        return ELEMENT_NONE;
    for (ElementId i = 0; i < ELEMENT_COUNT; i++)
        if (strcmp(g_elements[i].id, id) == 0)
            return i;
    return ELEMENT_NONE;
}

bool element_next_recipe_for(ElementId result, int* cursor, ElementId* a, ElementId* b)
{
    for (int i = *cursor; i < RECIPE_COUNT; i++) {
        if (g_recipes[i].result == result) {
            *a = (ElementId)(g_recipes[i].key >> 16);
            *b = (ElementId)(g_recipes[i].key & 0xFFFF);
            *cursor = i + 1;
            return true;
        }
    }
    *cursor = RECIPE_COUNT;
    return false;
}
