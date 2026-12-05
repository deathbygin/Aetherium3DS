// Host-side unit tests for the palette (palette.c) and its save line (save.c).
#include <stdio.h>
#include <string.h>

#include "codex.h"
#include "palette.h"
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

static char s_buf[16384];

static void test_default_and_discover(void)
{
    GameState g;
    Palette p;
    game_new(&g);
    palette_default(&p, &g);
    CHECK(p.slot[0] == EL_FIRE && p.slot[1] == EL_WATER && p.slot[2] == EL_EARTH && p.slot[3] == EL_AIR,
          "base elements first");
    CHECK(p.slot[4] == ELEMENT_NONE, "fifth slot empty on a new game");

    ElementId r;
    game_combine(&g, EL_WATER, EL_FIRE, &r);
    CHECK(palette_on_discover(&p, r), "steam fills the empty slot");
    CHECK(p.slot[4] == EL_STEAM, "slot 4 = steam");
    game_combine(&g, EL_EARTH, EL_FIRE, &r);
    CHECK(!palette_on_discover(&p, r), "full palette: lava not placed");
    CHECK(palette_slot_of(&p, EL_LAVA) == -1, "lava not in palette");
    CHECK(!palette_on_discover(&p, EL_STEAM), "already there");

    palette_default(&p, &g);  // more than 5 discovered: the first five
    CHECK(p.slot[4] == EL_STEAM, "default takes discovery order");
}

static void test_assign(void)
{
    GameState g;
    Palette p;
    game_new(&g);
    game_combine(&g, EL_WATER, EL_FIRE, NULL);
    game_combine(&g, EL_EARTH, EL_FIRE, NULL);
    palette_default(&p, &g);  // fire water earth air steam

    palette_assign(&p, 1, EL_LAVA);
    CHECK(p.slot[1] == EL_LAVA, "lava into slot 1");
    CHECK(palette_slot_of(&p, EL_WATER) == -1, "water replaced");

    palette_assign(&p, 0, EL_STEAM);  // steam was in slot 4: swap with fire
    CHECK(p.slot[0] == EL_STEAM && p.slot[4] == EL_FIRE, "swap %d %d", p.slot[0], p.slot[4]);

    palette_assign(&p, 2, EL_EARTH);  // same slot: no change
    CHECK(p.slot[2] == EL_EARTH, "same slot");

    palette_assign(&p, 3, ELEMENT_NONE);
    CHECK(p.slot[3] == ELEMENT_NONE, "clear a slot");
    palette_assign(&p, 7, EL_FIRE);
    palette_assign(&p, -1, EL_FIRE);
    CHECK(p.slot[4] == EL_FIRE, "out-of-range slots ignored");

    int seen = 0;
    for (int i = 0; i < PALETTE_SLOTS; i++)
        for (int j = i + 1; j < PALETTE_SLOTS; j++)
            seen += p.slot[i] != ELEMENT_NONE && p.slot[i] == p.slot[j];
    CHECK(seen == 0, "no duplicates");
}

static void test_validate(void)
{
    GameState g;
    Palette p;
    game_new(&g);
    p.slot[0] = EL_FIRE;
    p.slot[1] = EL_STEAM;  // not discovered
    p.slot[2] = EL_FIRE;   // duplicate
    p.slot[3] = 9999;      // invalid
    p.slot[4] = EL_AIR;
    palette_validate(&p, &g);
    CHECK(p.slot[0] == EL_FIRE && p.slot[1] == ELEMENT_NONE && p.slot[2] == ELEMENT_NONE &&
              p.slot[3] == ELEMENT_NONE && p.slot[4] == EL_AIR,
          "validate %d %d %d %d %d", p.slot[0], p.slot[1], p.slot[2], p.slot[3], p.slot[4]);
}

static void test_search(void)
{
    CHECK(palette_name_matches("Steam", ""), "empty query");
    CHECK(palette_name_matches("Steam", NULL), "null query");
    CHECK(palette_name_matches("Steam", "st"), "prefix");
    CHECK(palette_name_matches("Steam", "EAM"), "case-insensitive middle");
    CHECK(palette_name_matches("Hot Spring", "t s"), "with a space");
    CHECK(!palette_name_matches("Steam", "steamy"), "longer than the name");
    CHECK(!palette_name_matches("Fire", "ice"), "no match");

    GameState g;
    game_new(&g);
    game_combine(&g, EL_WATER, EL_FIRE, NULL);  // steam
    ElementId list[ELEMENT_COUNT], out[ELEMENT_COUNT];
    for (int i = 0; i < ELEMENT_COUNT; i++)
        list[i] = (ElementId)(ELEMENT_COUNT - 1 - i);  // reverse order
    int n = palette_filter(list, ELEMENT_COUNT, &g, "", out);
    CHECK(n == 5, "only discovered: %d", n);
    CHECK(out[0] == EL_STEAM && out[n - 1] == EL_FIRE, "order kept");
    n = palette_filter(list, ELEMENT_COUNT, &g, "a", out);  // steam, water, earth, air
    CHECK(n == 4, "contains 'a': %d", n);
    n = palette_filter(list, ELEMENT_COUNT, &g, "lava", out);
    CHECK(n == 0, "undiscovered never shown");
}

static void test_woven(void)
{
    static GameState g;
    Palette p;
    game_new(&g);
    palette_default(&p, &g);
    game_combine(&g, EL_WATER, EL_FIRE, NULL);  // steam, found 5th
    g.aether = 100;
    ElementId w = game_weave(&g, EL_FIRE, EL_STEAM, "Zephyrite", "A woven gem.", 0);
    game_combine(&g, EL_EARTH, EL_FIRE, NULL);  // lava, found after the weave
    CHECK(w == woven_id(0), "woven %d", w);
    CHECK(palette_on_discover(&p, w), "woven element fills the empty slot");
    CHECK(p.slot[4] == w, "slot 4 = woven");
    palette_validate(&p, &g);
    CHECK(p.slot[4] == w, "validate keeps a woven element");
    g.woven_count = 0;  // gone (e.g. a new game)
    palette_validate(&p, &g);
    CHECK(p.slot[4] == ELEMENT_NONE, "validate drops a missing woven element");
    g.woven_count = 1;

    ElementId list[ELEMENT_TOTAL], out[ELEMENT_TOTAL];
    int n = codex_build(&g, SORT_FOUND, list);
    CHECK(n == ELEMENT_COUNT + 1, "codex includes woven: %d", n);
    CHECK(list[4] == EL_STEAM && list[5] == w && list[6] == EL_LAVA, "found order: %d %d %d", list[4], list[5],
          list[6]);
    n = codex_build(&g, SORT_NAME, list);
    CHECK(list[6] == w, "A-Z: Zephyrite last of the 7 found (%d)", list[6]);
    n = palette_filter(list, n, &g, "zeph", out);
    CHECK(n == 1 && out[0] == w, "search finds woven");
}

static void test_save_line(void)
{
    SaveData a, b;
    game_new(&a.game);
    game_combine(&a.game, EL_WATER, EL_FIRE, NULL);
    ws_clear(&a.ws);
    hints_new(&a.hints);
    settings_default(&a.settings);
    palette_default(&a.palette, &a.game);
    visit_new(&a.visit);
    market_new(&a.market);
    palette_assign(&a.palette, 1, ELEMENT_NONE);
    size_t n = save_serialize(&a, s_buf, sizeof(s_buf));
    CHECK(strstr(s_buf, "\npalette=fire,-,earth,air,steam\n") != NULL, "palette line:\n%s", s_buf);
    CHECK(save_parse(s_buf, n, &b), "parse");
    CHECK(memcmp(&a.palette, &b.palette, sizeof(Palette)) == 0, "round trip");

    // old save without a palette line: first five discoveries
    char text[512];
    int len = snprintf(text, sizeof(text), "AETHERIUM %d\ndiscovered=fire,water,earth,air,steam,lava\n", SAVE_VERSION);
    len += snprintf(text + len, sizeof(text) - len, "crc=%08lx\n", (unsigned long)save_crc32(text, (size_t)len));
    CHECK(save_parse(text, (size_t)len, &b), "old save parses");
    CHECK(b.palette.slot[0] == EL_FIRE && b.palette.slot[4] == EL_STEAM, "default palette for old saves");

    // bad entries are dropped, short lists padded
    len = snprintf(text, sizeof(text), "AETHERIUM %d\ndiscovered=fire\npalette=lava,fire,fire\n", SAVE_VERSION);
    len += snprintf(text + len, sizeof(text) - len, "crc=%08lx\n", (unsigned long)save_crc32(text, (size_t)len));
    CHECK(save_parse(text, (size_t)len, &b), "messy palette parses");
    CHECK(b.palette.slot[0] == ELEMENT_NONE && b.palette.slot[1] == EL_FIRE && b.palette.slot[2] == ELEMENT_NONE &&
              b.palette.slot[4] == ELEMENT_NONE,
          "cleaned %d %d %d", b.palette.slot[0], b.palette.slot[1], b.palette.slot[2]);
}

int main(void)
{
    test_default_and_discover();
    test_assign();
    test_validate();
    test_search();
    test_woven();
    test_save_line();
    printf("%s: %d checks, %d failed (palette)\n", s_failures ? "FAILED" : "OK", s_checks, s_failures);
    return s_failures ? 1 : 0;
}
