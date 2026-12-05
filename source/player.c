// The console owner's username: see player.h.
#include "player.h"

#include <3ds.h>
#include <string.h>

#include "game.h"

#define CFG_BLK_USERNAME 0x000A0000  // 0x1C bytes: the name in UTF-16, then padding
#define USERNAME_UNITS   (0x1C / 2)

static char s_name[TEXT_BUF(WOVEN_BY_MAX)] = "Unknown";

void player_init(void)
{
    uint16_t raw[USERNAME_UNITS + 1];
    memset(raw, 0, sizeof(raw));
    if (R_SUCCEEDED(cfguInit())) {
        if (R_FAILED(CFGU_GetConfigInfoBlk2(0x1C, CFG_BLK_USERNAME, raw)))
            raw[0] = 0;
        cfguExit();
    }
    game_name_from_utf16(s_name, raw, USERNAME_UNITS);
}

const char* player_name(void)
{
    return s_name;
}
