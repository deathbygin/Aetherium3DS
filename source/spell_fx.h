#pragma once
// A spell on the Battlefield's top screen (battle_ui.c): its two elements rise from the bottom
// edge (the workbench below), fuse into an orb, fly at the creature and burst there. Each
// element adds its category's layer to the burst:
//   fire: flames         water: droplets      earth: rock chunks    air: gust swirls
//   weather: lightning   material: shards     life: leaves          sky: stars
//   animal: claw slashes people: a ring of sparks
// Two elements of one category make a bigger version of its layer.
#include <stdbool.h>

#include "game.h"

#define SPELL_FLY_TIME 0.95f  // from the cast until it lands

void spell_fx_clear(void);
// Starts a spell of a and b at the creature's middle (tx, ty).
void spell_fx_start(const GameState* g, ElementId a, ElementId b, float tx, float ty);
// True once, the frame it lands.
bool spell_fx_update(float dt);
// The spell is still on its way.
bool spell_fx_flying(void);
// Puffs of `rgb24` dust from around (x, y) (a beaten creature fading away).
void spell_fx_dust(float x, float y, float w, float h, unsigned rgb24, int count);
void spell_fx_draw(void);
