#pragma once
// Share Elements: a woven element packed into a short binary code (for a QR code), read
// back, and checked before it joins another player's game. Plain C (no 3DS code), so it
// is unit-tested on the host (tests/test_share.c).
//
// Only first-generation woven elements can be shared: both ingredients built-in.
//
// The code (version 3), every number unsigned, bytes in order:
//   "AETH" 3                      magic and version
//   a, b, category                string ids, each a length byte then the characters
//   name, description, creator    likewise (the creator's 3DS username, "" if not known;
//                                 version 1 codes have no creator and are still read)
//   n, n types                    its types' string ids, each as above (version 3; older
//                                 codes have none)
//   n, n colours                  the sprite's palette, 0xRRGGBBAA as 4 bytes each
//   mode, pixels                  0: indices bit-packed; 1: runs of (index, length - 1 as
//                                 8 bits); index width ceil(log2 n) bits, MSB first,
//                                 padded to a byte
//   crc32                         of everything before it, little-endian
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "game.h"
#include "save.h"  // SPRITE_PIXELS

#define SHARE_MAX_COLORS 64    // the editor uses at most 33 (swatches + clear)
#define SHARE_MAX_BYTES  1400  // larger than any code share_pack makes

typedef struct {
    ElementId a, b;  // built-in ingredients
    int category;    // CAT_*
    uint32_t traits; // its types (bit TRAIT_*); unknown ones are dropped
    char name[TEXT_BUF(ELEMENT_NAME_MAX)];
    char desc[TEXT_BUF(ELEMENT_DESC_MAX)];
    char by[TEXT_BUF(WOVEN_BY_MAX)];   // who wove it ("" = not known)
    uint32_t px[SPRITE_PIXELS];  // 0xRRGGBBAA, 0 = clear
} SharedElement;

typedef enum {
    SHARE_PACK_OK,
    SHARE_PACK_NOT_FIRST_GEN,  // an ingredient is itself woven (or lost)
    SHARE_PACK_TOO_MANY_COLORS,
    SHARE_PACK_NO_ROOM,        // cap too small
} SharePack;

typedef enum {
    SHARE_READ_OK,
    SHARE_READ_NOT_OURS,  // not an Aetherium element code
    SHARE_READ_DAMAGED,   // wrong checksum or malformed
    SHARE_READ_NEWER,     // made by a newer version of the game
    SHARE_READ_UNKNOWN,   // names an element or category this version doesn't have
} ShareRead;

// True if woven element `index` of the game can be shared.
bool share_can_send(const GameState* g, int index);

// Packs woven element `index` with its sprite. *len receives the code's length.
SharePack share_pack(const GameState* g, int index, const uint32_t* px, uint8_t* out, size_t cap, size_t* len);

// Reads a code made by share_pack.
ShareRead share_unpack(const uint8_t* data, size_t len, SharedElement* out);

// Whether it can join the game: WEAVE_OK, WEAVE_HAS_RESULT (the pair already makes
// something), WEAVE_NAME_TAKEN, WEAVE_FULL, or another WeaveCheck for bad data.
WeaveCheck share_import_check(const GameState* g, const SharedElement* s);
// Adds it as a woven element (no Aether spent). Its id, or ELEMENT_NONE.
ElementId share_import(GameState* g, const SharedElement* s);
