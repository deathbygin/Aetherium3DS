// Host-side unit tests for save files (save.c): format, corruption handling, file IO.
#include <stdio.h>
#include <string.h>

#include "places.h"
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
    visit_new(&d->visit);
    market_new(&d->market);
    battle_new(&d->battle);
}

static void test_settings(void)
{
    SaveData a, b;
    sample(&a);
    a.settings.music_vol = 30;
    a.settings.sfx_vol = 100;
    a.settings.weave_prompt = 0;
    size_t n = save_serialize(&a, s_buf, sizeof(s_buf));
    CHECK(strstr(s_buf, "\nsettings=30,100,0,0,1,0\n") != NULL, "settings line:\n%s", s_buf);
    CHECK(save_parse(s_buf, n, &b), "parse");
    CHECK(b.settings.music_vol == 30 && b.settings.sfx_vol == 100, "settings round trip %d %d",
          b.settings.music_vol, b.settings.sfx_vol);
    CHECK(b.settings.weave_prompt == 0, "weave prompt round trip");
    CHECK(b.settings.white_outline == 0, "dark outline by default");

    a.settings.white_outline = 1;
    n = save_serialize(&a, s_buf, sizeof(s_buf));
    CHECK(strstr(s_buf, "\nsettings=30,100,0,0,1,1\n") != NULL, "white outline written:\n%s", s_buf);
    CHECK(save_parse(s_buf, n, &b) && b.settings.white_outline == 1, "white outline round trip");
    char old5[512];
    n = make_save("settings=50,50,0,1,1\n", old5, sizeof(old5));
    CHECK(save_parse(old5, n, &b) && b.settings.white_outline == 0 && b.settings.visitors == 1,
          "five-value settings line (older saves): dark outline");

    char text[512];
    n = make_save("discovered=fire\n", text, sizeof(text));
    CHECK(save_parse(text, n, &b), "old save without settings");
    CHECK(b.settings.music_vol == MUSIC_VOL_DEFAULT && b.settings.sfx_vol == SFX_VOL_DEFAULT, "defaults");

    n = make_save("settings=50,50\n", text, sizeof(text));
    CHECK(save_parse(text, n, &b) && b.settings.music_vol == 50 && b.settings.weave_prompt == 1,
          "two-value settings line (older saves): weave prompt defaults to on");

    n = make_save("settings=50,50,1,0\n", text, sizeof(text));
    CHECK(save_parse(text, n, &b) && b.settings.weave_prompt == 0, "old motion value skipped, weave prompt read");

    n = make_save("settings=50,50,x\n", text, sizeof(text));
    CHECK(save_parse(text, n, &b) && b.settings.sfx_vol == 50 && b.settings.weave_prompt == 1,
          "bad third value ignored, volumes kept");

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

// places=shared,scryed,coins,sold,earned,revealed,energy_coins: written only when something happened, read
// back, bad values as 0.
static void test_places(void)
{
    SaveData a, b;
    sample(&a);
    size_t n = save_serialize(&a, s_buf, sizeof(s_buf));
    CHECK(!strstr(s_buf, "places="), "no places line while all 0");
    CHECK(save_parse(s_buf, n, &b) && b.game.places.shared == 0 && b.game.places.coins == 0, "all 0");

    a.game.places = (PlaceStats){ 3, 2, 140, 4, 900, 0, 30 };
    n = save_serialize(&a, s_buf, sizeof(s_buf));
    CHECK(strstr(s_buf, "places=3,2,140,4,900,0,30\n"), "places line:\n%s", s_buf);
    CHECK(save_parse(s_buf, n, &b) && b.game.places.shared == 3 && b.game.places.scryed == 2 &&
              b.game.places.coins == 140 && b.game.places.sold == 4 && b.game.places.earned == 900 &&
              b.game.places.revealed == 0 && b.game.places.energy_coins == 30,
          "read back");
    a.game.places = (PlaceStats){ 0, 0, 5, 0, 0, 0, 9 };
    n = save_serialize(&a, s_buf, sizeof(s_buf));
    CHECK(save_parse(s_buf, n, &b) && b.game.places.energy_coins == 5, "energy coins: no more than all coins");
    a.game.places = (PlaceStats){ 3, 2, 140, 4, 900, 0, 0 };

    // the fog lifted off the Battlefield: that alone writes the line, and it's kept
    SaveData c;
    sample(&c);
    place_reveal(&c.game, PLACE_BATTLEFIELD);
    size_t cn = save_serialize(&c, s_buf, sizeof(s_buf));
    CHECK(strstr(s_buf, "places=0,0,0,0,0,16,0\n"), "revealed places line:\n%s", s_buf);
    CHECK(save_parse(s_buf, cn, &b) && !place_hidden(&b.game, PLACE_BATTLEFIELD), "the Battlefield stays revealed");
    n = save_serialize(&a, s_buf, sizeof(s_buf));

    // the Market: no line until it has stock, then read back
    CHECK(!strstr(s_buf, "market="), "no market line yet");
    market_update(&a.market, &a.game, 20500);
    a.market.sold[0] = true;
    n = save_serialize(&a, s_buf, sizeof(s_buf));
    CHECK(strstr(s_buf, "\nmarket=20500,-1,!"), "market line:\n%s", s_buf);
    CHECK(save_parse(s_buf, n, &b) && b.market.day == 20500 && b.market.sold[0] &&
              memcmp(b.market.want, a.market.want, sizeof(a.market.want)) == 0, "market read back");

    // the Battlefield: no line until it's entered, then read back
    CHECK(!strstr(s_buf, "battle="), "no battle line yet");
    a.battle.energy = 85;
    a.battle.stamp = 29440120;
    a.battle.creature = CREATURE_GOLEM;
    a.battle.hp = 120;
    a.battle.max_hp = 180;
    a.battle.weak_known = 1u << TRAIT_METAL;
    a.battle.beaten = 3;
    a.battle.won = 450;
    n = save_serialize(&a, s_buf, sizeof(s_buf));
    CHECK(strstr(s_buf, "\nbattle=85,29440120,golem,120,180,1000,0,3,450\n"), "battle line:\n%s", s_buf);
    CHECK(save_parse(s_buf, n, &b) && memcmp(&b.battle, &a.battle, sizeof(a.battle)) == 0, "battle read back");

    const char* bodies[] = { "places=x,-4,7\n", "places=5\n", "places=\n", "places=1,2,3,4,5\n" };  // older saves: fewer fields
    const int want[][3] = { { 0, 0, 7 }, { 5, 0, 0 }, { 0, 0, 0 }, { 1, 2, 3 } };
    for (int i = 0; i < 4; i++) {
        char txt[512];
        int len = snprintf(txt, sizeof(txt), "AETHERIUM 1\ndiscovered=fire,water,earth,air\n%s", bodies[i]);
        len += snprintf(txt + len, sizeof(txt) - len, "crc=%08lx\n", (unsigned long)save_crc32(txt, (size_t)len));
        CHECK(save_parse(txt, (size_t)len, &b) && b.game.places.shared == want[i][0] &&
                  b.game.places.scryed == want[i][1] && b.game.places.coins == want[i][2] &&
                  b.game.places.revealed == 0,
              "lenient places %d", i);
    }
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
    int paid = g_elements[EL_STEAM].payback + g_elements[EL_LAVA].payback + g_elements[EL_CLOUD].payback;
    CHECK(a.game.aether == paid, "sample earned %d", a.game.aether);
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

static void test_woven(void)
{
    SaveData a, b;
    sample(&a);
    game_add_aether(&a.game, 3 * AETHER_WEAVE_COST);
    ElementId w0 = game_weave(&a.game, EL_FIRE, EL_FIRE, "Blaze", "Fire, but more.", 1);
    ElementId w1 = game_weave(&a.game, w0, EL_WATER, "Blaze Brook", "Bubbles, warmly.", 2);
    CHECK(w0 != ELEMENT_NONE && w1 != ELEMENT_NONE, "woven two");
    game_set_woven_by(&a.game, w0, "Matt");  // w1: creator not known
    game_set_woven_traits(&a.game, w0, (1u << TRAIT_HOT) | (1u << TRAIT_BRIGHT));  // w1: no types
    ws_add(&a.ws, w1, 100, 60);
    palette_assign(&a.palette, 4, w0);
    a.settings.weave_prompt = 0;

    size_t n = save_serialize(&a, s_buf, sizeof(s_buf));
    CHECK(n > 0 && strstr(s_buf, "\nwoven=fire,fire,") != NULL, "woven line:\n%s", s_buf);
    CHECK(strstr(s_buf, "|Blaze|Fire, but more.|Matt|hot bright\n") != NULL, "name, description, creator, types");
    CHECK(strstr(s_buf, "|Blaze Brook|Bubbles, warmly.||\n") != NULL, "creator not known, no types: empty");
    CHECK(strstr(s_buf, "\nwoven=~0,water,") != NULL || strstr(s_buf, "\nwoven=water,~0,") != NULL,
          "woven ingredient by ~id:\n%s", s_buf);
    CHECK(strstr(s_buf, "~1@100,60") != NULL, "workspace keeps woven items:\n%s", s_buf);
    CHECK(strstr(s_buf, ",0,1,0\npalette=") != NULL, "weave prompt setting off (then visitors on, dark outline)");

    CHECK(save_parse(s_buf, n, &b), "parse");
    CHECK(b.game.woven_count == 2, "count %d", b.game.woven_count);
    CHECK(strcmp(b.game.woven[1].name, "Blaze Brook") == 0 && strcmp(b.game.woven[1].desc, "Bubbles, warmly.") == 0,
          "text '%s'", b.game.woven[1].name);
    CHECK(b.game.woven[0].category == 1 && b.game.woven[1].category == 2, "categories");
    CHECK(b.game.woven[0].after == a.game.woven[0].after, "after");
    CHECK(strcmp(b.game.woven[0].by, "Matt") == 0 && b.game.woven[1].by[0] == '\0', "creators");
    CHECK(b.game.woven[0].traits == ((1u << TRAIT_HOT) | (1u << TRAIT_BRIGHT)) && b.game.woven[1].traits == 0,
          "types round trip");
    ElementId r;
    CHECK(game_combine(&b.game, EL_WATER, w0, &r) == COMBINE_WOVEN && r == w1, "recipe survives");
    bool on_ws = false;
    for (int i = 0; i < b.ws.count; i++)
        on_ws |= b.ws.items[i].el == w1;
    CHECK(on_ws, "workspace item");
    CHECK(b.palette.slot[4] == w0, "palette slot");
    CHECK(b.settings.weave_prompt == 0, "setting round trip");
    CHECK(b.game.aether == a.game.aether, "aether");

    // Lines from before creators were saved: woven on this console, by its owner. An empty
    // field stays "not known".
    char text[2048];
    save_set_owner("Owner");
    n = make_save("discovered=fire,water,earth,air\n"
                  "woven=fire,fire,weather,2|Gust|Wind.\n"
                  "woven=water,water,water,2|Pool|Still water.|\n"
                  "woven=air,air,weather,2|Puff|A little wind.|Sam|cold nope  wet|extra\n",
                  text, sizeof(text));
    CHECK(save_parse(text, n, &b) && b.game.woven_count == 3, "creator lines parse");
    CHECK(strcmp(b.game.woven[0].by, "Owner") == 0, "older line: the owner's ('%s')", b.game.woven[0].by);
    CHECK(b.game.woven[1].by[0] == '\0', "empty: not known");
    CHECK(strcmp(b.game.woven[2].by, "Sam") == 0, "creator ('%s')", b.game.woven[2].by);
    CHECK(b.game.woven[2].traits == ((1u << TRAIT_COLD) | (1u << TRAIT_WET)) && b.game.woven[0].traits == 0,
          "types: unknown ones, extra spaces and a stray | are dropped (%lx)", (unsigned long)b.game.woven[2].traits);
    CHECK(strcmp(b.game.woven[0].desc, "Wind.") == 0 && strcmp(b.game.woven[1].desc, "Still water.") == 0,
          "descriptions intact");
    save_set_owner("");

    // damaged lines keep their place, so later ~ids still match
    n = make_save("discovered=fire,water,earth,air\n"
                  "woven=nope,fire,zzz,9999||\n"
                  "woven=fire,fire,weather,2|Gust|Wind.\n"
                  "woven=~5,fire,weather,0|Late|Refers ahead.\n"
                  "workspace=~1@10,10;~3@20,20\n",
                  text, sizeof(text));
    CHECK(save_parse(text, n, &b), "damaged woven parse");
    CHECK(b.game.woven_count == 3, "kept all three: %d", b.game.woven_count);
    CHECK(b.game.woven[0].a == ELEMENT_NONE && strcmp(b.game.woven[0].name, "Woven 1") == 0, "bad pair, no name");
    CHECK(b.game.woven[0].after <= b.game.count, "after clamped");
    CHECK(b.game.woven[1].a == EL_FIRE && strcmp(b.game.woven[1].name, "Gust") == 0, "good line");
    CHECK(b.game.woven[2].a == ELEMENT_NONE, "forward reference is not allowed");
    CHECK(b.ws.count == 1 && b.ws.items[0].el == woven_id(1), "unknown ~id dropped from the workspace");

    n = make_save("settings=50,50,1\n", text, sizeof(text));
    CHECK(save_parse(text, n, &b) && b.settings.weave_prompt == 1, "older settings: prompt on");
}

static void test_sprites(void)
{
    char path[256];
    CHECK(save_sprite_path(path, sizeof(path), "sdmc:/3ds/Aetherium3DS/save.dat", 7) &&
              strcmp(path, "sdmc:/3ds/Aetherium3DS/woven/7.spr") == 0,
          "path '%s'", path);
    CHECK(save_sprite_path(path, sizeof(path), TEST_PATH, 3), "test path");
    CHECK(!save_sprite_path(path, 10, TEST_PATH, 3), "too long");

    static uint32_t px[SPRITE_PIXELS], back[SPRITE_PIXELS];
    for (int i = 0; i < SPRITE_PIXELS; i++)
        px[i] = 0x01020300u * (uint32_t)i + (i % 3 ? 0xFF : 0);
    remove(path);
    CHECK(!save_read_sprite(path, back), "missing file");
    CHECK(save_write_sprite(path, px), "write");
    CHECK(save_read_sprite(path, back) && memcmp(px, back, sizeof(px)) == 0, "round trip");

    FILE* f = fopen(path, "r+b");  // flip one pixel byte: the CRC catches it
    if (f) {
        fseek(f, 100, SEEK_SET);
        fputc(0x5A, f);
        fclose(f);
    }
    CHECK(!save_read_sprite(path, back), "damaged file");
    write_raw(path, "AWSP", 4);
    CHECK(!save_read_sprite(path, back), "short file");
    remove(path);
}

int main(void)
{
    test_crc();
    test_roundtrip();
    test_places();
    test_rejects_damage();
    test_lenient_content();
    test_files();
    test_settings();
    test_aether();
    test_woven();
    test_sprites();
    printf("%s: %d checks, %d failed (save)\n", s_failures ? "FAILED" : "OK", s_checks, s_failures);
    return s_failures ? 1 : 0;
}
