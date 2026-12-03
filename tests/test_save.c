// Host-side unit tests for save files (save.c): format, corruption handling, file IO.
#include <stdio.h>
#include <string.h>

#include "save.h"

static int s_failures = 0;
static int s_checks = 0;

#define CHECK(cond, ...)                                              \
    do {                                                              \
        s_checks++;                                                   \
        if (!(cond)) {                                                \
            s_failures++;                                             \
            printf("FAIL %s:%d: %s -- ", __FILE__, __LINE__, #cond);  \
            printf(__VA_ARGS__);                                      \
            printf("\n");                                             \
        }                                                             \
    } while (0)

#define TEST_PATH "build/test_saves/save.dat"

static char s_buf[16384];

// Builds a save from a body ("discovered=...\n..."), adding header and a valid CRC.
static size_t make_save(const char* body, char* out, size_t cap)
{
    int n = snprintf(out, cap, "AETHERIUM %d\n%s", SAVE_VERSION, body);
    uint32_t crc = save_crc32(out, (size_t)n);
    n += snprintf(out + n, cap - (size_t)n, "crc=%08lx\n", (unsigned long)crc);
    return (size_t)n;
}

static void sample(SaveData* d)
{
    game_new(&d->game);
    game_combine(&d->game, EL_WATER, EL_FIRE, NULL);   // steam
    game_combine(&d->game, EL_EARTH, EL_FIRE, NULL);   // lava
    game_combine(&d->game, EL_STEAM, EL_AIR, NULL);    // cloud
    ws_clear(&d->ws);
    ws_add(&d->ws, EL_STEAM, 12, 28);
    ws_add(&d->ws, EL_FIRE, 60, 28);
    ws_add(&d->ws, EL_CLOUD, 200, 140);
    hints_new(&d->hints);
    settings_default(&d->settings);
    palette_default(&d->palette, &d->game);
}

static void test_settings(void)
{
    SaveData a, b;
    sample(&a);
    a.settings.music_vol = 30;
    a.settings.sfx_vol = 100;
    a.settings.reduce_motion = 1;
    size_t n = save_serialize(&a, s_buf, sizeof(s_buf));
    CHECK(strstr(s_buf, "\nsettings=30,100,1\n") != NULL, "settings line:\n%s", s_buf);
    CHECK(save_parse(s_buf, n, &b), "parse");
    CHECK(b.settings.music_vol == 30 && b.settings.sfx_vol == 100, "settings round trip %d %d",
          b.settings.music_vol, b.settings.sfx_vol);
    CHECK(b.settings.reduce_motion == 1, "reduce motion round trip");

    char text[512];
    n = make_save("discovered=fire\n", text, sizeof(text));
    CHECK(save_parse(text, n, &b), "old save without settings");
    CHECK(b.settings.music_vol == MUSIC_VOL_DEFAULT && b.settings.sfx_vol == SFX_VOL_DEFAULT, "defaults");

    n = make_save("settings=50,50\n", text, sizeof(text));
    CHECK(save_parse(text, n, &b) && b.settings.music_vol == 50 && b.settings.reduce_motion == 0,
          "two-value settings line (older saves): motion defaults to off");

    n = make_save("settings=50,50,7\n", text, sizeof(text));
    CHECK(save_parse(text, n, &b) && b.settings.reduce_motion == 1, "any non-zero motion value is on");

    n = make_save("settings=50,50,x\n", text, sizeof(text));
    CHECK(save_parse(text, n, &b) && b.settings.sfx_vol == 50 && b.settings.reduce_motion == 0,
          "bad motion value ignored, volumes kept");

    n = make_save("settings=-40,9999\n", text, sizeof(text));
    CHECK(save_parse(text, n, &b), "out-of-range settings parse");
    CHECK(b.settings.music_vol == 0 && b.settings.sfx_vol == 100, "clamped %d %d", b.settings.music_vol,
          b.settings.sfx_vol);

    n = make_save("settings=43,junk\n", text, sizeof(text));
    CHECK(save_parse(text, n, &b), "bad settings parse");
    CHECK(b.settings.music_vol == MUSIC_VOL_DEFAULT && b.settings.sfx_vol == SFX_VOL_DEFAULT,
          "bad settings ignored");

    n = make_save("settings=44,56\n", text, sizeof(text));
    save_parse(text, n, &b);
    CHECK(b.settings.music_vol == 40 && b.settings.sfx_vol == 60, "rounded to steps %d %d",
          b.settings.music_vol, b.settings.sfx_vol);

    CHECK(settings_clamp_volume(5) == 10 && settings_clamp_volume(4) == 0, "clamp rounding");
    CHECK(settings_clamp_volume(-15) == 0 && settings_clamp_volume(150) == 100, "clamp range");
}

static void test_crc(void)
{
    CHECK(save_crc32("123456789", 9) == 0xCBF43926u, "crc check value");
    CHECK(save_crc32("", 0) == 0, "empty crc");
}

static void test_roundtrip(void)
{
    SaveData a, b;
    sample(&a);
    size_t n = save_serialize(&a, s_buf, sizeof(s_buf));
    CHECK(n > 0, "serialize");
    CHECK(strncmp(s_buf, "AETHERIUM 1\ndiscovered=fire,water,earth,air,steam,lava,cloud\n", 60) == 0,
          "readable text:\n%s", s_buf);
    CHECK(save_parse(s_buf, n, &b), "parse");
    CHECK(b.game.count == a.game.count, "count %d vs %d", b.game.count, a.game.count);
    for (int i = 0; i < a.game.count; i++)
        CHECK(b.game.order[i] == a.game.order[i], "order[%d]", i);
    for (ElementId e = 0; e < ELEMENT_COUNT; e++)
        CHECK(b.game.discovered[e] == a.game.discovered[e], "discovered %s", g_elements[e].id);
    CHECK(b.ws.count == 3, "ws count %d", b.ws.count);
    for (int i = 0; i < a.ws.count && i < b.ws.count; i++)
        CHECK(b.ws.items[i].el == a.ws.items[i].el && b.ws.items[i].x == a.ws.items[i].x &&
              b.ws.items[i].y == a.ws.items[i].y, "ws item %d", i);

    CHECK(save_serialize(&a, s_buf, 20) == 0, "too-small buffer reports 0");
}

static void test_rejects_damage(void)
{
    SaveData a, b;
    sample(&a);
    size_t n = save_serialize(&a, s_buf, sizeof(s_buf));

    s_buf[30] ^= 0x01;  // flip one bit in the discovered list
    CHECK(!save_parse(s_buf, n, &b), "bit flip rejected");
    CHECK(b.game.count == 0, "failed parse leaves an empty state");
    s_buf[30] ^= 0x01;
    CHECK(save_parse(s_buf, n, &b), "restored ok");

    CHECK(!save_parse(s_buf, n / 2, &b), "truncated rejected");
    CHECK(!save_parse(s_buf, 0, &b), "empty rejected");
    CHECK(!save_parse(NULL, 10, &b), "NULL rejected");

    char other[256];
    size_t m = make_save("discovered=fire\n", other, sizeof(other));
    other[0] = 'X';
    CHECK(!save_parse(other, m, &b), "bad magic rejected");

    char future[256];
    int k = snprintf(future, sizeof(future), "AETHERIUM %d\ndiscovered=fire\n", SAVE_VERSION + 1);
    k += snprintf(future + k, sizeof(future) - k, "crc=%08lx\n", (unsigned long)save_crc32(future, (size_t)k));
    CHECK(!save_parse(future, (size_t)k, &b), "newer version rejected");

    char nocrc[] = "AETHERIUM 1\ndiscovered=fire\n";
    CHECK(!save_parse(nocrc, strlen(nocrc), &b), "missing crc rejected");

    char embedded[64];
    size_t e = make_save("discovered=fire\n", embedded, sizeof(embedded));
    embedded[15] = '\0';
    CHECK(!save_parse(embedded, e, &b), "embedded NUL rejected");
}

static void test_lenient_content(void)
{
    SaveData b;
    char txt[1024];
    // unknown ids, duplicates, spaces, missing bases, unknown keys, CRLF line endings
    size_t n = make_save("future_key=whatever\r\n"
                         "discovered= steam , unobtainium,steam,,lava\r\n", txt, sizeof(txt));
    CHECK(save_parse(txt, n, &b), "lenient parse");
    CHECK(b.game.count == 2 + BASE_ELEMENT_COUNT, "count %d", b.game.count);
    CHECK(b.game.order[0] == EL_STEAM && b.game.order[1] == EL_LAVA, "saved order kept first");
    CHECK(game_has(&b.game, EL_FIRE) && game_has(&b.game, EL_AIR), "missing bases re-added");

    // workspace line before discovered; undiscovered and malformed items skipped; clamped
    n = make_save("workspace=fire@10,10;life@20,20;water@-50,999;junk;air@1;earth@5,x\n"
                  "discovered=fire,water,earth,air\n", txt, sizeof(txt));
    CHECK(save_parse(txt, n, &b), "workspace parse");
    CHECK(b.ws.count == 2, "ws count %d", b.ws.count);
    CHECK(b.ws.items[0].el == EL_FIRE, "fire kept");
    CHECK(b.ws.items[1].el == EL_WATER && b.ws.items[1].x == WS_MIN_X && b.ws.items[1].y == WS_MAX_Y,
          "water clamped");

    // more items than fit
    char body[4096] = "discovered=fire\nworkspace=";
    for (int i = 0; i < WS_MAX_ITEMS + 10; i++)
        strcat(body, i ? ";fire@0,0" : "fire@0,0");
    strcat(body, "\n");
    n = make_save(body, txt, sizeof(txt));
    CHECK(n < sizeof(txt) && save_parse(txt, n, &b), "overfull parse");
    CHECK(b.ws.count == WS_MAX_ITEMS, "capped at %d (got %d)", WS_MAX_ITEMS, b.ws.count);
}

static void write_raw(const char* path, const char* data, size_t len)
{
    FILE* f = fopen(path, "wb");
    if (f) {
        fwrite(data, 1, len, f);
        fclose(f);
    }
}

static bool exists(const char* path)
{
    FILE* f = fopen(path, "rb");
    if (f)
        fclose(f);
    return f != NULL;
}

static void clean_files(void)
{
    remove(TEST_PATH);
    remove(TEST_PATH ".tmp");
    remove(TEST_PATH ".bak");
}

static void test_files(void)
{
    SaveData a, b;
    sample(&a);
    clean_files();

    CHECK(save_read_file(TEST_PATH, &b) == SAVE_NONE, "no file yet");
    CHECK(save_write_file(TEST_PATH, &a), "write (creates folder)");
    CHECK(!exists(TEST_PATH ".tmp"), "tmp removed after write");
    CHECK(save_read_file(TEST_PATH, &b) == SAVE_OK && b.game.count == a.game.count, "read back");

    // overwrite an existing save
    game_combine(&a.game, EL_WATER, EL_WATER, NULL);  // sea
    CHECK(save_write_file(TEST_PATH, &a), "overwrite");
    CHECK(save_read_file(TEST_PATH, &b) == SAVE_OK && game_has(&b.game, EL_SEA), "overwrite read back");

    // interrupted write: only the .tmp exists
    rename(TEST_PATH, TEST_PATH ".tmp");
    CHECK(save_read_file(TEST_PATH, &b) == SAVE_OK && game_has(&b.game, EL_SEA), "recovered from .tmp");
    CHECK(exists(TEST_PATH) && !exists(TEST_PATH ".tmp"), ".tmp promoted");

    // corrupt main file with a good .tmp beside it
    save_serialize(&a, s_buf, sizeof(s_buf));
    write_raw(TEST_PATH ".tmp", s_buf, strlen(s_buf));
    write_raw(TEST_PATH, "garbage", 7);
    CHECK(save_read_file(TEST_PATH, &b) == SAVE_OK && game_has(&b.game, EL_SEA), "corrupt main, good tmp");
    CHECK(exists(TEST_PATH ".bak"), "bad main kept as .bak");

    // corrupt file only
    clean_files();
    write_raw(TEST_PATH, "AETHERIUM 1\ndiscovered=fire\ncrc=00000000\n", 41);
    CHECK(save_read_file(TEST_PATH, &b) == SAVE_CORRUPT, "corrupt detected");
    CHECK(!exists(TEST_PATH) && exists(TEST_PATH ".bak"), "corrupt file moved to .bak");
    CHECK(save_read_file(TEST_PATH, &b) == SAVE_NONE, "then no save");

    // empty file
    write_raw(TEST_PATH, "", 0);
    CHECK(save_read_file(TEST_PATH, &b) == SAVE_CORRUPT, "empty file is corrupt");
    clean_files();
}

static void test_aether(void)
{
    SaveData a, b;
    sample(&a);  // three discoveries
    CHECK(a.game.aether == 3 * AETHER_NEW, "sample earned %d", a.game.aether);
    a.game.aether = 1234;
    size_t n = save_serialize(&a, s_buf, sizeof(s_buf));
    CHECK(n > 0 && strstr(s_buf, "\naether=1234\n") != NULL, "aether line:\n%s", s_buf);
    CHECK(save_parse(s_buf, n, &b) && b.game.aether == 1234, "round trip %d", b.game.aether);

    char text[1024];
    n = make_save("discovered=fire,water,earth,air,steam\n", text, sizeof(text));
    CHECK(save_parse(text, n, &b) && b.game.aether == 0, "old save without aether: %d", b.game.aether);
    n = make_save("aether=-5\n", text, sizeof(text));
    CHECK(save_parse(text, n, &b) && b.game.aether == 0, "negative clamps to 0");
    n = make_save("aether=99999999\n", text, sizeof(text));
    CHECK(save_parse(text, n, &b) && b.game.aether == AETHER_MAX, "huge clamps to max");
    n = make_save("aether=12\ndiscovered=fire,water,earth,air,steam,lava\n", text, sizeof(text));
    CHECK(save_parse(text, n, &b) && b.game.aether == 12, "line order does not matter: %d", b.game.aether);
}

int main(void)
{
    test_crc();
    test_roundtrip();
    test_rejects_damage();
    test_lenient_content();
    test_files();
    test_settings();
    test_aether();
    printf("%s: %d checks, %d failed (save)\n", s_failures ? "FAILED" : "OK", s_checks, s_failures);
    return s_failures ? 1 : 0;
}
