#pragma once
// Small particle effects drawn on the bottom screen.
#include <3ds.h>

// Burst of `count` particles from (x, y) in colour `rgb24` (0xRRGGBB).
void fx_burst(float x, float y, u32 rgb24, int count, float speed);
void fx_update(float dt);
void fx_draw(void);
void fx_clear(void);
