// Play Coins, the plain parts: see playcoin.h.
#include "playcoin.h"

#include "game.h"

int playcoin_parse(const uint8_t* buf, size_t len)
{
    if (!buf || len < PLAYCOIN_FILE_SIZE)
        return -1;
    int n = buf[PLAYCOIN_OFFSET] | buf[PLAYCOIN_OFFSET + 1] << 8;
    return n > PLAYCOIN_MAX ? PLAYCOIN_MAX : n;
}

void playcoin_store(uint8_t* buf, int n)
{
    n = n < 0 ? 0 : n > PLAYCOIN_MAX ? PLAYCOIN_MAX : n;
    buf[PLAYCOIN_OFFSET] = (uint8_t)(n & 0xFF);
    buf[PLAYCOIN_OFFSET + 1] = (uint8_t)(n >> 8);
}

int playcoin_exchangeable(int coins, int aether)
{
    if (coins <= 0)
        return 0;
    int room = aether >= AETHER_MAX ? 0 : (AETHER_MAX - aether) / PLAYCOIN_AETHER;
    return coins < room ? coins : room;
}

int playcoin_for_energy(int coins, int energy, int max)
{
    if (coins <= 0 || energy >= max)
        return 0;
    int need = (max - (energy < 0 ? 0 : energy) + PLAYCOIN_ENERGY - 1) / PLAYCOIN_ENERGY;
    return coins < need ? coins : need;
}
