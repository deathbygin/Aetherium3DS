#pragma once
// Save files. Plain C + stdio, so it works on the 3DS (sdmc:/) and in host tests.
//
// Format: UTF-8 text, so it stays valid when elements are added or reordered:
//   AETHERIUM 1
//   discovered=fire,water,earth,air,steam
//   recipes=water+fire
//   workspace=steam@12,28;fire@60,28
//   hints=1,3,120      (banked, discoveries towards next, seconds towards next)
//   hint=lava,1        (active hint target and level; omitted when none)
//   aether=35          (the weaving currency)
//   settings=60,80     (music and sound volume, 0-100)
//   palette=fire,water,-,air,steam  (toolbar slots; - = empty)
//   crc=1a2b3c4d
// Elements are stored by string id. The CRC32 covers every byte before the crc line.
// Unknown keys and unknown element ids are ignored; missing base elements are re-added.
// Saves without a recipes line (milestone 4) get recipes back-filled; saves without
// a hints line start with the new-game hint state, without settings the defaults, and
// without a palette line the first five discoveries, and without an aether line 0.
#include <stddef.h>
#include <stdint.h>

#include "game.h"
#include "hints.h"
#include "palette.h"
#include "settings.h"
#include "workspace.h"

#define SAVE_VERSION  1
#define SAVE_MAX_FILE (64 * 1024)

typedef struct {
    GameState game;
    Workspace ws;
    HintState hints;
    Settings settings;
    Palette palette;
} SaveData;

typedef enum {
    SAVE_OK,       // loaded
    SAVE_NONE,     // no save file yet
    SAVE_CORRUPT,  // unreadable; the file was moved to <path>.bak
} SaveStatus;

uint32_t save_crc32(const void* data, size_t len);

// Writes the save text into buf. Returns its length, or 0 if cap is too small.
size_t save_serialize(const SaveData* d, char* buf, size_t cap);

// Parses save text. False if the header, version or CRC is wrong.
bool save_parse(const char* text, size_t len, SaveData* out);

// Writes atomically: <path>.tmp first, then renamed over <path>. Creates folders.
bool save_write_file(const char* path, const SaveData* d);

// Reads <path> (or <path>.tmp if an earlier write was interrupted).
SaveStatus save_read_file(const char* path, SaveData* out);
