// The Market's rules: see market.h.
#include "market.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void market_new(MarketState* m)
{
    m->day = MARKET_NO_DAY;
    m->refreshed = MARKET_NO_DAY;
    for (int i = 0; i < MARKET_SLOTS; i++) {
        m->want[i] = ELEMENT_NONE;
        m->sold[i] = false;
    }
}

bool market_makeable(const GameState* g, ElementId e)
{
    if (!element_valid(e) || g->discovered[e])
        return false;
    int cursor = 0;
    ElementId a, b;
    while (element_next_recipe_for(e, &cursor, &a, &b))
        if (g->discovered[a] && g->discovered[b])
            return true;
    return false;
}

static bool wanted(const MarketState* m, ElementId e)
{
    for (int i = 0; i < MARKET_SLOTS; i++)
        if (m->want[i] == e)
            return true;
    return false;
}

static uint32_t next_rand(uint32_t* s)
{
    uint32_t x = *s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return *s = x;
}

// Fills each stall marked in `fill` with a makeable element not already in a stall; the rest
// are out of stock. The same day (and salt) always picks the same, so a reload changes nothing.
static void stock(MarketState* m, const GameState* g, const bool fill[MARKET_SLOTS], uint32_t salt)
{
    static ElementId pool[ELEMENT_COUNT];
    int n = 0;
    for (int e = 0; e < ELEMENT_COUNT; e++)
        if (market_makeable(g, (ElementId)e) && !wanted(m, (ElementId)e))
            pool[n++] = (ElementId)e;
    uint32_t seed = (uint32_t)m->day * 2654435761u ^ (salt * 0x9E3779B9u) ^ 0xA5A5F00Du;
    if (seed == 0)
        seed = 1;
    for (int i = 0; i < MARKET_SLOTS; i++) {
        if (!fill[i])
            continue;
        m->sold[i] = false;
        if (n == 0) {
            m->want[i] = ELEMENT_NONE;
            continue;
        }
        int k = (int)(next_rand(&seed) % (uint32_t)n);
        m->want[i] = pool[k];
        pool[k] = pool[--n];
    }
}

bool market_update(MarketState* m, const GameState* g, int day)
{
    bool changed = false;
    if (day != m->day) {
        bool all[MARKET_SLOTS];
        for (int i = 0; i < MARKET_SLOTS; i++) {
            all[i] = true;
            m->want[i] = ELEMENT_NONE;
        }
        m->day = day;
        stock(m, g, all, 0);
        changed = true;
    }
    for (int i = 0; i < MARKET_SLOTS; i++)
        if (m->want[i] != ELEMENT_NONE && !m->sold[i] && (!element_valid(m->want[i]) || g->discovered[m->want[i]])) {
            m->sold[i] = element_valid(m->want[i]);
            if (!m->sold[i])
                m->want[i] = ELEMENT_NONE;
            changed = true;
        }
    return changed;
}

StallState market_stall(const MarketState* m, int i)
{
    if (i < 0 || i >= MARKET_SLOTS || m->want[i] == ELEMENT_NONE)
        return STALL_OUT_OF_STOCK;
    return m->sold[i] ? STALL_SOLD : STALL_IN_DEMAND;
}

int market_left(const MarketState* m)
{
    int n = 0;
    for (int i = 0; i < MARKET_SLOTS; i++)
        n += market_stall(m, i) == STALL_IN_DEMAND;
    return n;
}

int market_payout(ElementId e)
{
    return element_valid(e) ? MARKET_PAYOUT * g_elements[e].cost : 0;
}

int market_sell(MarketState* m, GameState* g, ElementId e)
{
    for (int i = 0; i < MARKET_SLOTS; i++) {
        if (m->want[i] != e || m->sold[i] || e == ELEMENT_NONE)
            continue;
        m->sold[i] = true;
        int pay = market_payout(e);
        game_add_aether(g, pay);
        g->places.sold++;
        g->places.earned += pay;
        return pay;
    }
    return 0;
}

MarketRefresh market_can_refresh(const MarketState* m, const GameState* g, int day)
{
    if (m->refreshed == day)
        return REFRESH_USED;
    bool open = false;
    for (int i = 0; i < MARKET_SLOTS; i++)
        open |= !m->sold[i] || m->want[i] == ELEMENT_NONE;
    bool more = false;
    for (int e = 0; e < ELEMENT_COUNT && !more; e++)
        more = market_makeable(g, (ElementId)e) && !wanted(m, (ElementId)e);
    if (!open || !more)
        return REFRESH_NOTHING;
    if (g->aether < MARKET_REFRESH_COST)
        return REFRESH_NO_AETHER;
    return REFRESH_OK;
}

MarketRefresh market_refresh(MarketState* m, GameState* g, int day)
{
    MarketRefresh r = market_can_refresh(m, g, day);
    if (r != REFRESH_OK)
        return r;
    game_add_aether(g, -MARKET_REFRESH_COST);
    m->refreshed = day;
    bool fill[MARKET_SLOTS];
    ElementId old[MARKET_SLOTS];
    for (int i = 0; i < MARKET_SLOTS; i++) {
        fill[i] = !m->sold[i] || m->want[i] == ELEMENT_NONE;
        old[i] = m->want[i];
    }
    // the old demand stays out of the draw (stock() skips what's in a stall), so it changes
    stock(m, g, fill, 1);
    // a stall the draw couldn't fill keeps what it had
    for (int i = 0; i < MARKET_SLOTS; i++)
        if (fill[i] && m->want[i] == ELEMENT_NONE && old[i] != ELEMENT_NONE && !wanted(m, old[i]))
            m->want[i] = old[i];
    return REFRESH_OK;
}

const char* const g_keeper_lines[KEEPER_COUNT] = {
    [KEEPER_RULES] = "Three wares are wanted today: things you haven't made yet, but could with just one "
                     "combination. Make one and I'll pay 5x its price, once! New wants come at "
                     "midnight, or 100 Aether buys a fresh list now.",
    [KEEPER_ASK] = "For 100 Aether I'll find new wants for every stall that hasn't sold. Only once a "
                   "day, mind. Shall I?",
    [KEEPER_REFRESHED] = "A fresh list, as promised! Same deal as ever: make one and I'll pay 5x its "
                         "price.",
    [KEEPER_SOLD_OUT] = "You've sold me everything I wanted today! Come back after midnight and "
                        "I'll have new wants.",
    [KEEPER_EMPTY] = "I've nothing to ask for: there's nothing new you can make from what you've "
                     "found. Come back when you've found more.",
};

KeeperSay market_keeper_say(const MarketState* m)
{
    if (market_left(m) > 0)
        return KEEPER_RULES;
    for (int i = 0; i < MARKET_SLOTS; i++)
        if (market_stall(m, i) == STALL_SOLD)
            return KEEPER_SOLD_OUT;
    return KEEPER_EMPTY;
}

void market_format(const MarketState* m, char* buf, size_t n)
{
    int len = snprintf(buf, n, "%d,%d", m->day, m->refreshed);
    for (int i = 0; i < MARKET_SLOTS && len > 0 && (size_t)len < n; i++) {
        if (m->want[i] == ELEMENT_NONE)
            len += snprintf(buf + len, n - len, ",-");
        else
            len += snprintf(buf + len, n - len, ",%s%s", m->sold[i] ? "!" : "", element_key(m->want[i]));
    }
}

bool market_parse(MarketState* m, const char* value)
{
    MarketState t;
    market_new(&t);
    char copy[256];
    snprintf(copy, sizeof(copy), "%s", value);
    char* field[2 + MARKET_SLOTS];
    int n = 0;
    for (char* f = copy; f; n++) {
        if (n == 2 + MARKET_SLOTS) {  // too many fields
            n = -1;
            break;
        }
        field[n] = f;
        char* comma = strchr(f, ',');
        if (comma)
            *comma++ = 0;
        if (!*f) {  // an empty field
            n = -1;
            break;
        }
        f = comma;
    }
    if (n != 2 + MARKET_SLOTS) {
        market_new(m);
        return false;
    }
    char* end;
    t.day = (int)strtol(field[0], &end, 10);
    if (*end || t.day < MARKET_NO_DAY) {
        market_new(m);
        return false;
    }
    t.refreshed = (int)strtol(field[1], &end, 10);
    if (*end || t.refreshed < MARKET_NO_DAY)
        t.refreshed = MARKET_NO_DAY;
    for (int i = 0; i < MARKET_SLOTS; i++) {
        const char* f = field[2 + i];
        t.sold[i] = f[0] == '!';
        ElementId e = strcmp(f, "-") == 0 ? ELEMENT_NONE : element_find(f + t.sold[i]);
        if (e != ELEMENT_NONE && (!element_valid(e) || wanted(&t, e)))
            e = ELEMENT_NONE;  // only built-in elements, each in one stall
        t.want[i] = e;
        if (e == ELEMENT_NONE)
            t.sold[i] = false;
    }
    *m = t;
    return true;
}
