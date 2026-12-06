#pragma once
// The Map's small signs of life, drawn over its picture (map.c): wisps of magic rising off the
// Scrying Pool and glints on its water, smoke from the Shack's chimney, light running down the
// mountain stream, a twinkle on the Aetherium's spire, an uncommon gust of wind (with a leaf or
// two), a rare flock of birds, tiny to show the scale. Over the Battlefield: its fog bank slowly
// stirring while it's hidden, and once it's revealed, smoke and embers off the crater with a crow
// circling above. And visitors the player has met walk the roads between the places: tiny
// (5x6) versions of their workbench selves, white with dark eyes, their scarf and their hat's
// colour, vanishing under the forest where the road runs beneath it.
//
// All of it is worked out from the time since the Map opened and a seed (new each time it opens,
// so the gusts and birds come at different moments), so there's nothing to update or reset.
#include <stdbool.h>
#include <stdint.h>

// t: seconds since the Map opened. revealed: how much of the Battlefield's picture shows (0 in
// its fog, 1 revealed). lifting: its fog is being lifted now (map.c draws that fog itself).
void map_fx_draw(float t, uint32_t seed, float revealed, bool lifting);

// Who may walk the roads (indexes into g_visitors): set when the Map opens. n = 0: nobody.
void map_fx_set_travellers(const uint8_t* who, int n);
