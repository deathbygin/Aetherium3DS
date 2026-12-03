#pragma once
// A 32x32 sprite being drawn in the weaving editor: drawing operations and undo/redo.
// Plain C (no 3DS code), so it is unit-tested on the host (tests/test_sprite.c).
// Pixels are 0xRRGGBBAA, row by row; 0 is transparent.
#include <stdbool.h>
#include <stdint.h>

#include "save.h"  // SPRITE_SIZE, SPRITE_PIXELS

#define SPRITE_HISTORY  24  // undo steps kept
#define SPRITE_SWATCHES 32
#define SPRITE_CLEAR    0u

typedef struct {
    uint32_t px[SPRITE_PIXELS];
    uint32_t undo[SPRITE_HISTORY][SPRITE_PIXELS];
    uint32_t redo[SPRITE_HISTORY][SPRITE_PIXELS];
    int n_undo, n_redo;
} SpriteCanvas;

// The editor's colours (0xRRGGBBAA, all opaque).
extern const uint32_t g_sprite_swatches[SPRITE_SWATCHES];

// Empty canvas with no history.
void sprite_reset(SpriteCanvas* c);
// Remembers the picture before a change (call once at the start of each stroke or fill);
// clears the redo steps.
void sprite_checkpoint(SpriteCanvas* c);
bool sprite_undo(SpriteCanvas* c);
bool sprite_redo(SpriteCanvas* c);

uint32_t sprite_get(const uint32_t* px, int x, int y);  // 0 outside the canvas
// A size x size square brush (size 1..3) at (x, y); for size 2 (x, y) is its top-left.
void sprite_plot(uint32_t* px, int x, int y, int size, uint32_t color);
// A line of brush stamps from (x0, y0) to (x1, y1), both ends included.
void sprite_line(uint32_t* px, int x0, int y0, int x1, int y1, int size, uint32_t color);
// Flood fills the 4-connected area of the colour at (x, y). False if nothing changed.
bool sprite_fill(uint32_t* px, int x, int y, uint32_t color);
// True if every pixel is transparent.
bool sprite_blank(const uint32_t* px);
// A simple stand-in picture (a glowing gem), tinted by `seed`, for a woven element
// whose sprite file is missing.
void sprite_placeholder(uint32_t* px, int seed);
