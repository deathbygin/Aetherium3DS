#pragma once
// Save files. Plain C + stdio, so it works on the 3DS (sdmc:/) and in host tests.
//
// Format: UTF-8 text, so it stays valid when elements are added or reordered:
//   AETHERIUM 1
//   discovered=fire,water,earth,air,steam
//   recipes=water+fire
//   workspace=steam@12,28;fire@60,28
//   hints=1            (hints banked)
//   hint=lava,1        (active hint target and level; omitted when none)
//   tutorial=1f        (the tutorial tips already shown, as bits in hex)
//   aether=35          (the weaving currency)
//   places=2,1,40,3,450,16,10 (elements shared and scryed at the Scrying Pool, Play Coins given to
//                       the Mystic, elements sold to the Market and the Aether it paid, places
//                       revealed (bits), and of the coins those traded for energy; omitted when
//                       all 0. Older saves have fewer: the rest read as 0)
//   market=20427,-1,glass,!brick,- (the Market: the day its demand is for, the day a refresh was
//                       last bought, then each stall: an element in demand, !element once sold,
//                       or - out of stock; omitted before the Market has opened)
//   battle=85,29440120,golem,120,180,1000,4000,3,450 (the Battlefield: energy, the minute it last
//                       refilled from, the creature faced (or -), its hit points and most, the
//                       types of it found (hex bits), creatures beaten and the Aether they paid;
//                       see battle_format. Omitted before the Battlefield is first entered)
//   woven=fire,water,fire,6|Ember|A spark that never goes out.|Matt
//                      (a woven element: its pair, category, built-in discoveries before it,
//                       name, description and creator (empty: not known); the Nth line is
//                       element "~N-1". Lines from before creators were saved have no creator
//                       field: those elements were woven on this console, see save_set_owner)
//   visit=95,farmer_dry (seconds until the next visitor; the current visitor's request, or -)
//   helped=farmer:3,sailor:1 (times each visitor was helped; omitted when none)
//   chains=voyage:2    (storyline steps finished; omitted when none)
//   settings=60,80,0,1,1,0 (music and sound volume 0-100, unused (always 0), weave prompt, visitors,
//                        white icon outlines)
//   palette=fire,water,-,air,steam  (toolbar slots; - = empty)
//   crc=1a2b3c4d
// Elements are stored by string id. The CRC32 covers every byte before the crc line.
// Unknown keys and unknown element ids are ignored; missing base elements are re-added.
// Saves without a recipes line (milestone 4) get recipes back-filled; saves without
// a hints line start with the new-game hint state, without settings the defaults, and
// without a palette line the first five discoveries, and without an aether line 0.
// Without visit lines, visitors start as in a new game.
#include <stddef.h>
#include <stdint.h>

#include "battle.h"
#include "game.h"
#include "hints.h"
#include "market.h"
#include "palette.h"
#include "settings.h"
#include "tutorial.h"
#include "visit.h"
#include "workspace.h"

#define SAVE_VERSION  1
#define SAVE_MAX_FILE (128 * 1024)

// Sprites of woven elements: 32x32, one file each next to the save (woven/<i>.spr).
// Pixels are 0xRRGGBBAA, row by row from the top left.
#define SPRITE_SIZE   32
#define SPRITE_PIXELS (SPRITE_SIZE * SPRITE_SIZE)

typedef struct {
    GameState game;
    Workspace ws;
    HintState hints;
    Settings settings;
    Palette palette;
    VisitState visit;
    TutorialState tutorial;
    MarketState market;
    BattleState battle;
} SaveData;

typedef enum {
    SAVE_OK,       // loaded
    SAVE_NONE,     // no save file yet
    SAVE_CORRUPT,  // unreadable; the file was moved to <path>.bak
} SaveStatus;

uint32_t save_crc32(const void* data, size_t len);

// Writes the save text into buf. Returns its length, or 0 if cap is too small.
size_t save_serialize(const SaveData* d, char* buf, size_t cap);

// The console owner's name: given to woven elements in saves from before creators were
// saved (they were woven on this console). Default "".
void save_set_owner(const char* name);

// Parses save text. False if the header, version or CRC is wrong.
bool save_parse(const char* text, size_t len, SaveData* out);

// Writes atomically: <path>.tmp first, then renamed over <path>. Creates folders.
bool save_write_file(const char* path, const SaveData* d);

// Reads <path> (or <path>.tmp if an earlier write was interrupted).
SaveStatus save_read_file(const char* path, SaveData* out);

// Path of woven element `index`'s sprite for the save at save_path. False if too long.
bool save_sprite_path(char* out, size_t cap, const char* save_path, int index);
// Writes a sprite (atomically, creating folders) / reads one; false if missing or damaged.
bool save_write_sprite(const char* path, const uint32_t px[SPRITE_PIXELS]);
bool save_read_sprite(const char* path, uint32_t px[SPRITE_PIXELS]);
