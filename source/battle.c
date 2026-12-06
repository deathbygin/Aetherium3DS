// The Battlefield's rules: see battle.h.
#include "battle.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "market.h"

#define T(x) (1u << TRAIT_##x)

const CreatureInfo g_creatures[CREATURE_COUNT] = {
    [CREATURE_GOBLIN] = {
        "goblin", "Goblin Cutthroat",
        "Quick, sly and fond of shiny things. Its knife is sharper than its wits.",
        50, T(SHARP) | T(BRIGHT), T(STONE),
    },
    [CREATURE_SERPENT] = {
        "serpent", "Marsh Serpent",
        "It lies coiled in the reeds and strikes at anything that steps too close.",
        90, T(COLD) | T(SHARP), T(WET),
    },
    [CREATURE_SKELETON] = {
        "skeleton", "Skeleton Knight",
        "Its armour has rusted and its oath is long forgotten, but it still guards the field.",
        110, T(HEALING) | T(STONE), T(SHARP),
    },
    [CREATURE_BOAR] = {
        "boar", "Magma Boar",
        "Its hide is cooling lava, and its temper never cools.",
        100, T(WET) | T(COLD), T(HOT),
    },
    [CREATURE_GOLEM] = {
        "golem", "Moss Golem",
        "Old stones, moss and a forgotten rune, woken by the fighting.",
        150, T(METAL) | T(TOOL), T(STONE),
    },
    [CREATURE_WRAITH] = {
        "wraith", "Crawling Wraith",
        "What's left of a soldier who never went home. It drags itself towards the living.",
        70, T(BRIGHT) | T(PRECIOUS), T(COLD),
    },
    [CREATURE_SPIDER] = {
        "spider", "Cave Weaver",
        "It spins its webs across the old trenches and waits for something to blunder in.",
        80, T(HOT) | T(BRIGHT), T(SHARP),
    },
    [CREATURE_SCARECROW] = {
        "scarecrow", "Hollow Scarecrow",
        "Stuffed with straw and old grudges. The crow on its shoulder does the thinking.",
        70, T(HOT) | T(FUEL), T(SHARP),
    },
    [CREATURE_MIMIC] = {
        "mimic", "Greedy Mimic",
        "It looks like treasure until it bites, and it can't resist anything that glitters.",
        90, T(PRECIOUS) | T(TOOL), T(METAL),
    },
    [CREATURE_TREANT] = {
        "treant", "Bark Brute",
        "An old oak that took the battle personally. Its roots still remember the axes.",
        140, T(HOT) | T(TOOL), T(WET),
    },
    [CREATURE_SPORELING] = {
        "sporeling", "Sporeling Shambler",
        "A walking crop of mushrooms. Every step it takes leaves a cloud of spores behind.",
        100, T(BRIGHT) | T(FUEL), T(WET),
    },
    [CREATURE_SCORPION] = {
        "scorpion", "Dune Scorpion",
        "It crawled in from the desert, drawn by the warmth of the battle's fires.",
        110, T(COLD) | T(STONE), T(HOT),
    },
    [CREATURE_GHOUL] = {
        "ghoul", "Lantern Ghoul",
        "It wanders the field by lantern light, looking for something it lost long ago.",
        90, T(WET) | T(DRINK), T(BRIGHT),
    },
    [CREATURE_RATKING] = {
        "ratking", "Rat King",
        "A dozen rats, hopelessly tangled, and one of them wears a crown. Always hungry.",
        75, T(FOOD) | T(SWEET), T(STONE),
    },
};

const char* const g_ghost_lines[GHOST_PAGES] = {
    "Well, well... a new keeper of the Aetherium! I'm Corvin, your predecessor: I kept the tower "
    "long before you. Don't mind the see-through bits.",
    "My last battle was fought on this field, and the creatures never left. They still come, one "
    "after another.",
    "Fight them with spells. Put two elements on your workbench and drop one onto the other. Here "
    "they don't combine: they fly at the creature.",
    "The pricier the elements, the harder the spell hits. Every creature is weak to some things and "
    "resists others: WEAK hits double, RESIST only half.",
    "Each spell costs 5 energy. It comes back at one a minute, and the Mystic will trade your Play "
    "Coins for more.",
    "Beat one and it pays in Aether, and leaves elements on your workbench. Sometimes one you've "
    "never found! Now... here comes one.",
};

static uint32_t next_rand(uint32_t* s)
{
    uint32_t x = *s ? *s : 0x9E3779B9u;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    return *s = x;
}

void battle_new(BattleState* b)
{
    memset(b, 0, sizeof(*b));
    b->energy = BATTLE_ENERGY_MAX;
    b->stamp = BATTLE_NO_STAMP;
    b->creature = CREATURE_NONE;
}

bool battle_tick(BattleState* b, long long now_min)
{
    if (b->stamp == BATTLE_NO_STAMP || now_min < b->stamp) {  // first time, or the clock went back
        b->stamp = now_min;
        return false;
    }
    if (b->energy >= BATTLE_ENERGY_MAX) {  // full: no banking time for later
        b->stamp = now_min;
        return false;
    }
    long long gain = now_min - b->stamp;
    if (gain <= 0)
        return false;
    int room = BATTLE_ENERGY_MAX - b->energy;
    if (gain >= room) {
        b->energy = BATTLE_ENERGY_MAX;
        b->stamp = now_min;
    } else {
        b->energy += (int)gain;
        b->stamp += gain;
    }
    return true;
}

int battle_add_energy(BattleState* b, int n)
{
    if (n <= 0)
        return 0;
    int room = BATTLE_ENERGY_MAX - b->energy;
    if (n > room)
        n = room < 0 ? 0 : room;
    b->energy += n;
    return n;
}

int battle_max_hp(CreatureId c, int discoveries)
{
    if (c < 0 || c >= CREATURE_COUNT)
        return 0;
    if (discoveries < 0)
        discoveries = 0;
    return g_creatures[c].base_hp * (100 + discoveries) / 100;
}

void battle_next(BattleState* b, const GameState* g, uint32_t* rng)
{
    CreatureId c;
    do
        c = (CreatureId)(next_rand(rng) % CREATURE_COUNT);
    while (CREATURE_COUNT > 1 && c == b->creature);
    b->creature = c;
    b->max_hp = b->hp = battle_max_hp(c, g->count);
    b->weak_known = b->resist_known = 0;
}

int battle_power(const GameState* g, CreatureId c, ElementId e, bool* weak, bool* resist)
{
    int p = game_element_cost(g, e);
    if (p < BATTLE_MIN_POWER)
        p = BATTLE_MIN_POWER;
    uint32_t t = game_element_traits(g, e);
    bool w = c >= 0 && c < CREATURE_COUNT && (t & g_creatures[c].weak);
    bool r = c >= 0 && c < CREATURE_COUNT && (t & g_creatures[c].resist);
    if (weak)
        *weak = w;
    if (resist)
        *resist = r;
    if (w && !r)
        return p * 2;
    if (r && !w)
        return (p + 1) / 2;
    return p;
}

SpellResult battle_preview(const BattleState* b, const GameState* g, ElementId a, ElementId e2)
{
    SpellResult r = { 0 };
    bool w1, r1, w2, r2;
    r.damage = battle_power(g, b->creature, a, &w1, &r1) + battle_power(g, b->creature, e2, &w2, &r2);
    r.weak = w1 || w2;
    r.resist = r1 || r2;
    r.defeated = b->creature != CREATURE_NONE && r.damage >= b->hp;
    return r;
}

bool battle_can_cast(const BattleState* b)
{
    return b->creature != CREATURE_NONE && b->hp > 0 && b->energy >= BATTLE_CAST_ENERGY;
}

SpellResult battle_cast(BattleState* b, GameState* g, ElementId a, ElementId e2)
{
    SpellResult r = { 0 };
    if (!battle_can_cast(b))
        return r;
    r = battle_preview(b, g, a, e2);
    b->energy -= BATTLE_CAST_ENERGY;
    const CreatureInfo* c = &g_creatures[b->creature];
    uint32_t t = game_element_traits(g, a) | game_element_traits(g, e2);
    b->weak_known |= t & c->weak;
    b->resist_known |= t & c->resist;
    b->hp -= r.damage;
    if (b->hp <= 0) {
        b->hp = 0;
        r.defeated = true;
        game_add_aether(g, b->max_hp);
        b->beaten++;
        b->won += b->max_hp;
    }
    return r;
}

static bool in(const ElementId* out, int n, ElementId e)
{
    for (int i = 0; i < n; i++)
        if (out[i] == e)
            return true;
    return false;
}

// A random element (undiscovered: one combination makes it; else discovered and priced) not in out[0..n) yet, or ELEMENT_NONE.
static ElementId random_from(const GameState* g, uint32_t* rng, const ElementId* out, int n, bool undiscovered)
{
    static ElementId pool[ELEMENT_COUNT];
    int k = 0;
    for (int e = 0; e < ELEMENT_COUNT; e++) {
        ElementId id = (ElementId)e;
        bool ok = undiscovered ? market_makeable(g, id) : g->discovered[e] && game_element_cost(g, id) > 0;
        if (ok && !in(out, n, id))
            pool[k++] = id;
    }
    return k ? pool[next_rand(rng) % (uint32_t)k] : ELEMENT_NONE;
}

int battle_rewards(const GameState* g, uint32_t* rng, ElementId out[BATTLE_REWARDS_MAX])
{
    int want = 1 + (int)(next_rand(rng) % BATTLE_REWARDS_MAX), n = 0;
    for (int i = 0; i < want; i++) {
        ElementId e = ELEMENT_NONE;
        if (next_rand(rng) % 100 < BATTLE_RARE_PERCENT)
            e = random_from(g, rng, out, n, true);
        if (e == ELEMENT_NONE)
            e = random_from(g, rng, out, n, false);
        if (e == ELEMENT_NONE)
            break;
        out[n++] = e;
    }
    return n;
}

void battle_format(const BattleState* b, char* buf, size_t n)
{
    snprintf(buf, n, "%d,%lld,%s,%d,%d,%lx,%lx,%d,%d", b->energy, b->stamp,
             b->creature == CREATURE_NONE ? "-" : g_creatures[b->creature].id, b->hp, b->max_hp,
             (unsigned long)b->weak_known, (unsigned long)b->resist_known, b->beaten, b->won);
}

bool battle_parse(BattleState* b, const char* value)
{
    BattleState t;
    battle_new(&t);
    char copy[160];
    snprintf(copy, sizeof(copy), "%s", value);
    char* f[10];
    int n = 0;
    for (char* p = copy; p && n < 10; n++) {
        f[n] = p;
        p = strchr(p, ',');
        if (p)
            *p++ = 0;
    }
    if (n != 9) {  // too few, or too many
        battle_new(b);
        return false;
    }
    char* end;
    long v = strtol(f[0], &end, 10);
    if (*end || v < 0) {
        battle_new(b);
        return false;
    }
    t.energy = v > BATTLE_ENERGY_MAX ? BATTLE_ENERGY_MAX : (int)v;
    long long st = strtoll(f[1], &end, 10);
    t.stamp = *end || st < BATTLE_NO_STAMP ? BATTLE_NO_STAMP : st;
    t.creature = CREATURE_NONE;
    for (int c = 0; c < CREATURE_COUNT; c++)
        if (strcmp(f[2], g_creatures[c].id) == 0)
            t.creature = (CreatureId)c;
    long hp = strtol(f[3], NULL, 10), max = strtol(f[4], NULL, 10);
    if (t.creature != CREATURE_NONE && max > 0 && hp > 0 && hp <= max && max < 1000000) {
        t.hp = (int)hp;
        t.max_hp = (int)max;
        t.weak_known = (uint32_t)strtoul(f[5], NULL, 16) & g_creatures[t.creature].weak;
        t.resist_known = (uint32_t)strtoul(f[6], NULL, 16) & g_creatures[t.creature].resist;
    } else {
        t.creature = CREATURE_NONE;  // battle_next brings a fresh one
    }
    long beaten = strtol(f[7], NULL, 10), won = strtol(f[8], NULL, 10);
    t.beaten = beaten > 0 && beaten < 1000000000L ? (int)beaten : 0;
    t.won = won > 0 && won < 1000000000L ? (int)won : 0;
    *b = t;
    return true;
}
