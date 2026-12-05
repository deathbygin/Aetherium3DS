// Play Coins on the console: see playcoin.h.
#include <3ds.h>
#include <stdio.h>
#include <string.h>

#include "hwtest_glue.h"
#include "playcoin.h"

#ifdef HWTEST
// Test builds: a stand-in file beside the test save, made with some coins on first use.
#define FAKE_PATH  HWT_SAVE_DIR "/gamecoin.dat"
#define FAKE_COINS 120

static bool load(uint8_t* buf)
{
    FILE* f = fopen(FAKE_PATH, "rb");
    if (!f) {
        memset(buf, 0, PLAYCOIN_FILE_SIZE);
        buf[0] = 0x4F;  // the real file's first byte; nothing reads it
        playcoin_store(buf, FAKE_COINS);
        f = fopen(FAKE_PATH, "wb");
        if (!f)
            return false;
        bool ok = fwrite(buf, 1, PLAYCOIN_FILE_SIZE, f) == PLAYCOIN_FILE_SIZE;
        return fclose(f) == 0 && ok;
    }
    bool ok = fread(buf, 1, PLAYCOIN_FILE_SIZE, f) == PLAYCOIN_FILE_SIZE;
    fclose(f);
    return ok;
}

static bool store(const uint8_t* buf)
{
    FILE* f = fopen(FAKE_PATH, "wb");
    if (!f)
        return false;
    bool ok = fwrite(buf, 1, PLAYCOIN_FILE_SIZE, f) == PLAYCOIN_FILE_SIZE;
    return fclose(f) == 0 && ok;
}
#else
// The real file: /gamecoin.dat in shared extdata 0xF000000B on the NAND.
static bool open_file(FS_Archive* arch, Handle* file, u32 flags)
{
    static const u32 id[3] = { MEDIATYPE_NAND, 0xF000000B, 0 };
    FS_Path apath = { PATH_BINARY, sizeof(id), id };
    if (R_FAILED(FSUSER_OpenArchive(arch, ARCHIVE_SHARED_EXTDATA, apath)))
        return false;
    if (R_FAILED(FSUSER_OpenFile(file, *arch, fsMakePath(PATH_ASCII, "/gamecoin.dat"), flags, 0))) {
        FSUSER_CloseArchive(*arch);
        return false;
    }
    return true;
}

static bool load(uint8_t* buf)
{
    FS_Archive arch;
    Handle file;
    if (!open_file(&arch, &file, FS_OPEN_READ))
        return false;
    u32 got = 0;
    bool ok = R_SUCCEEDED(FSFILE_Read(file, &got, 0, buf, PLAYCOIN_FILE_SIZE)) && got == PLAYCOIN_FILE_SIZE;
    FSFILE_Close(file);
    FSUSER_CloseArchive(arch);
    return ok;
}

static bool store(const uint8_t* buf)
{
    FS_Archive arch;
    Handle file;
    if (!open_file(&arch, &file, FS_OPEN_READ | FS_OPEN_WRITE))
        return false;
    u32 put = 0;
    bool ok = R_SUCCEEDED(FSFILE_Write(file, &put, 0, buf, PLAYCOIN_FILE_SIZE, FS_WRITE_FLUSH)) &&
              put == PLAYCOIN_FILE_SIZE;
    FSFILE_Close(file);
    FSUSER_CloseArchive(arch);
    return ok;
}
#endif

bool playcoin_read(int* coins)
{
    uint8_t buf[PLAYCOIN_FILE_SIZE];
    if (!load(buf))
        return false;
    *coins = playcoin_parse(buf, sizeof(buf));
    return *coins >= 0;
}

bool playcoin_spend(int n, int* left)
{
    uint8_t buf[PLAYCOIN_FILE_SIZE];
    *left = -1;
    if (!load(buf))
        return false;
    int have = playcoin_parse(buf, sizeof(buf));
    *left = have;
    if (n <= 0 || have < n)
        return false;
    playcoin_store(buf, have - n);
    if (!store(buf))
        return false;
    *left = have - n;
    return true;
}
