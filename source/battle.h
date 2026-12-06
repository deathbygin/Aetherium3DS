#pragma once
// The Battlefield's rules (battle_ui.c draws them): energy, the creatures, spells and rewards.
// Plain C (tested on the host); the save keeps it in its battle= line.
//
// Energy: up to BATTLE_ENERGY_MAX. It refills by one each minute by the 3DS clock (so also
// while the game is off), and the Mystic trades Play Coins for it. Each spell costs
// BATTLE_CAST_ENERGY.
//
// A spell is two elements from the workbench woven together and cast at the creature at once.
// Each element's power is its price (at least BATTLE_MIN_POWER): doubled when it has one of
// the creature's weak types, halved when it has a resisted one (both: as it is). The types
// are the hidden ones visitors ask for (game_element_traits).
//
// A creature's hit points grow with the player's discoveries. Beating it pays its full hit
// points in Aether and gives 1 to 3 elements for the workbench: discovered ones, or, rarely, one
// the player could make with one combination (it's discovered as it arrives).
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "game.h"

#define BATTLE_ENERGY_MAX   100
#define BATTLE_CAST_ENERGY  5
#define BATTLE_MIN_POWER    4
#define BATTLE_REWARDS_MAX  3
#define BATTLE_RARE_PERCENT 4    // each reward element: the chance it's a new one
#define BATTLE_NO_STAMP     (-1LL)

// In the order of their pictures in creatures.t3x (tools/make_creature_art.py)
typedef enum {
    CREATURE_GOBLIN,
    CREATURE_SERPENT,
    CREATURE_SKELETON,
    CREATURE_BOAR,
    CREATURE_GOLEM,
    CREATURE_WRAITH,
    CREATURE_SPIDER,
    CREATURE_SCARECROW,
    CREATURE_MIMIC,
    CREATURE_TREANT,
    CREATURE_SPORELING,
    CREATURE_SCORPION,
    CREATURE_GHOUL,
    CREATURE_RATKING,
    CREATURE_COUNT,
    CREATURE_NONE = -1,
} CreatureId;

typedef struct {
    const char* id;    // kept in the save
    const char* name;
    const char* lore;  // a line on its card
    int base_hp;       // at no discoveries; see battle_max_hp
    uint32_t weak;     // TRAIT_* bits: elements with these do double
    uint32_t resist;   // ... and with these, half
} CreatureInfo;

extern const CreatureInfo g_creatures[CREATURE_COUNT];

typedef struct {
    int energy;
    long long stamp;   // the minute (by the clock) the energy last refilled from; BATTLE_NO_STAMP: not yet
    CreatureId creature;  // facing now; CREATURE_NONE: none yet (battle_next brings one)
    int hp, max_hp;
    uint32_t weak_known, resist_known;  // its types the player has found (by a spell)
    int beaten;        // creatures beaten
    int won;           // Aether they paid
} BattleState;

typedef struct {
    int damage;
    bool weak, resist;  // an element hit a weakness / was resisted
    bool defeated;      // this spell beat it
} SpellResult;

void battle_new(BattleState* b);

// Refills energy for the whole minutes since the stamp (now_min: minutes by the clock). If the
// clock went back, refilling starts again from now. True if the energy changed.
bool battle_tick(BattleState* b, long long now_min);
// Adds energy (the Mystic's trade), up to the most. Returns how much was added.
int battle_add_energy(BattleState* b, int n);

// A creature's hit points for a player with `discoveries` built-in elements.
int battle_max_hp(CreatureId c, int discoveries);
// A new creature (never the one just faced), at full hit points, nothing about it known.
// *rng is a xorshift state (not 0).
void battle_next(BattleState* b, const GameState* g, uint32_t* rng);

// One element's part of a spell against creature c.
int battle_power(const GameState* g, CreatureId c, ElementId e, bool* weak, bool* resist);
// What a spell of a + b would do (nothing changes).
SpellResult battle_preview(const BattleState* b, const GameState* g, ElementId a, ElementId e2);
bool battle_can_cast(const BattleState* b);
// Casts a + b: spends the energy, deals the damage, learns the types it hit. If it beats the
// creature, pays its hit points in Aether (into g) and counts it. Returns what happened
// (damage 0 and nothing else if it couldn't be cast).
SpellResult battle_cast(BattleState* b, GameState* g, ElementId a, ElementId e2);

// The elements a beaten creature leaves (1..BATTLE_REWARDS_MAX of them, into out): discovered
// elements that cost something, each with a BATTLE_RARE_PERCENT chance of being an
// undiscovered one that one combination makes (none twice). Nothing is changed: the caller
// discovers the new ones and puts them on the workbench. Returns how many.
int battle_rewards(const GameState* g, uint32_t* rng, ElementId out[BATTLE_REWARDS_MAX]);

// The save's battle= value: "energy,stamp,creature,hp,max_hp,weak_known,resist_known,beaten,won"
// (creature by id, or -). battle_parse reads it back (false, and b left new, if bad).
void battle_format(const BattleState* b, char* buf, size_t n);
bool battle_parse(BattleState* b, const char* value);

// Corvin, the keeper of the Aetherium before the player, now a ghost: on the first visit he
// floats onto the stage and explains the Battlefield, a page at a time (battle_ui.c), before
// the first creature comes. His picture follows the creatures' in creatures.t3x.
#define GHOST_NAME       "Corvin, your predecessor"
#define GHOST_PAGES      6
#define GHOST_TEXT_SIZE  12
#define GHOST_TEXT_W     256
#define GHOST_TEXT_LINES 5
extern const char* const g_ghost_lines[GHOST_PAGES];

// On the Battlefield's top screen (battle_ui.c; tests/test_text.c checks they fit): the lore shows
// as a creature arrives
#define CREATURE_LORE_SIZE  12
#define CREATURE_LORE_W     340
#define CREATURE_LORE_LINES 2
#define CREATURE_NAME_W     150  // at 16 px, beside the types
