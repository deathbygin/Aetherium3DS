#pragma once
// Play Coins: the 3DS's own walking currency (one per 100 steps, up to 300), kept by the system in
// /gamecoin.dat in the shared extdata archive 0xF000000B. The Mystic's Shack (shack.c) turns them
// into Aether.
//
// playcoin.c holds the plain parts (the file layout, the exchange maths) so host tests can check
// them; playcoin_fs.c reads and writes the real file on the console. Test builds (HWTEST) use a
// stand-in file beside their save, so a test run never spends the owner's coins.
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PLAYCOIN_FILE_SIZE  0x14
#define PLAYCOIN_OFFSET     0x04   // the count: a little-endian u16
#define PLAYCOIN_MAX        300    // the system never holds more
#define PLAYCOIN_AETHER     5      // Aether for one coin
#define PLAYCOIN_ENERGY     5      // ... or the Battlefield's energy, once it's revealed

// The count in a gamecoin.dat image, 0..PLAYCOIN_MAX, or -1 if the image is too short.
int playcoin_parse(const uint8_t* buf, size_t len);
// Writes count n (clamped to 0..PLAYCOIN_MAX) into the image; leaves every other byte alone.
void playcoin_store(uint8_t* buf, int n);
// The most coins that can be exchanged now: no more than are held, and no more than the Aether
// purse (capped at AETHER_MAX) has room for.
int playcoin_exchangeable(int coins, int aether);
// The most coins that can go to energy now: no more than are held, and no more than fill it to
// `max` (the last one may give less than PLAYCOIN_ENERGY).
int playcoin_for_energy(int coins, int energy, int max);

// --- On the console (playcoin_fs.c) -----------------------------------------------------------
// Reads the coins held. False if the file can't be opened or read.
bool playcoin_read(int* coins);
// Takes n coins from the file (re-reading it first, so the count is current). False, with
// nothing taken, if the file can't be read or written or holds fewer than n. *left gets the
// count after (or the current count on failure, if it could be read; else -1).
bool playcoin_spend(int n, int* left);
