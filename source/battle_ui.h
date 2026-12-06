#pragma once
// The Battlefield's top screen: the creature on its stage, its hit points and what's known of
// it, the spells (spell_fx.c) and what they did. The bottom screen is the workbench in spell
// mode (play.c); main applies the rules (battle.c) and tells this what happened.
#include <stdbool.h>

#include <3ds.h>

#include "battle.h"
#include "game.h"

typedef enum {
    BATTLE_UI_NONE,
    BATTLE_UI_LANDED,  // the spell given to battle_ui_cast hit: main casts it now (battle_cast)
    BATTLE_UI_NEXT,    // the beaten creature's moment is over: main brings the next (battle_next)
} BattleUiEvent;

// Corvin's picture in creatures.t3x, after the creatures
#define GFX_GHOST CREATURE_COUNT

// ghost: Corvin's welcome plays first (the first visit); the creature waits for him to finish.
void battle_ui_open(const GameState* g, const BattleState* b, bool ghost);
void battle_ui_close(void);
bool battle_ui_is_open(void);

// Sends a spell of a and b at the creature. battle_ui_update says when it lands.
void battle_ui_cast(ElementId a, ElementId b);
// The spell that landed, as battle_cast worked it out; if it beat the creature, what it left
// (`aether`, and the n elements in rewards).
void battle_ui_hit(const SpellResult* r, int aether, const ElementId* rewards, int n);
// A new creature has arrived (after BATTLE_UI_NEXT).
void battle_ui_arrive(void);
// A spell is on its way or the creature is beaten: no casting now. *why says why.
bool battle_ui_busy(const char** why);
// The spell's elements while one is on its way.
void battle_ui_spell(ElementId* a, ElementId* b);

BattleUiEvent battle_ui_update(float dt);
void battle_ui_draw_top(void);

// Corvin's welcome is up: input goes to battle_ui_ghost_input, not the workbench.
bool battle_ui_ghost_active(void);
// A or a tap on Next: the next page (after the last, he leaves); B or START: he leaves at once.
// True the moment he's done talking (main marks the scene seen and saves).
bool battle_ui_ghost_input(u32 down);
// Over the workbench: his words, while he's up.
void battle_ui_draw_bottom(void);
