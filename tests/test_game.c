// Host-side unit tests for discovery state (game.c) and the workspace (workspace.c).
#include <stdio.h>
#include <string.h>

#include "battle.h"
#include "game.h"
#include "layout.h"
#include "map_shapes.h"
#include "market.h"
#include "places.h"
#include "playcoin.h"
#include "workspace.h"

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

static void test_new_game(void)
{
    GameState g;
    game_new(&g);
    CHECK(g.count == BASE_ELEMENT_COUNT, "count %d", g.count);
    for (int i = 0; i < g.count; i++)
        CHECK(g_elements[g.order[i]].flags & ELEMENT_BASE, "order[%d] not base", i);
    CHECK(game_has(&g, EL_FIRE) && game_has(&g, EL_WATER) && game_has(&g, EL_EARTH) && game_has(&g, EL_AIR), "bases");
    CHECK(!game_has(&g, EL_STEAM), "steam not yet");
    CHECK(!game_has(&g, ELEMENT_NONE), "NONE never discovered");
    CHECK(!game_complete(&g), "not complete");
}

static void test_combine(void)
{
    GameState g;
    game_new(&g);
    ElementId r;

    CHECK(game_combine(&g, EL_FIRE, EL_FIRE, &r) == COMBINE_NOTHING && r == ELEMENT_NONE, "fire+fire");
    CHECK(g.count == BASE_ELEMENT_COUNT, "nothing added");

    CHECK(game_combine(&g, EL_WATER, EL_FIRE, &r) == COMBINE_NEW && r == EL_STEAM, "water+fire new");
    CHECK(game_has(&g, EL_STEAM), "steam discovered");
    CHECK(g.order[g.count - 1] == EL_STEAM, "steam appended");
    CHECK(game_order_index(&g, EL_STEAM) == BASE_ELEMENT_COUNT, "steam index");

    int before = g.count;
    CHECK(game_combine(&g, EL_FIRE, EL_WATER, &r) == COMBINE_KNOWN && r == EL_STEAM, "fire+water known");
    CHECK(g.count == before, "no duplicate in order");
    CHECK(game_combine(&g, EL_FIRE, EL_WATER, NULL) == COMBINE_KNOWN, "NULL result ok");
    CHECK(game_order_index(&g, EL_LIFE) == -1, "life not in order");
}

static void test_aether(void)
{
    GameState g;
    game_new(&g);
    ElementId r;
    CHECK(g.aether == 0, "new game starts with %d", g.aether);
    game_combine(&g, EL_FIRE, EL_FIRE, &r);
    CHECK(g.aether == 0, "a fizzle with no Aether is free: %d", g.aether);
    game_add_aether(&g, AETHER_FIZZLE + 1);
    game_combine(&g, EL_FIRE, EL_FIRE, &r);
    CHECK(AETHER_FIZZLE == 1 && g.aether == 1, "a fizzle costs %d: %d", AETHER_FIZZLE, g.aether);
    game_combine(&g, EL_FIRE, EL_FIRE, &r);
    CHECK(g.aether == 0, "a fizzle takes the last one: %d", g.aether);
    game_combine(&g, EL_FIRE, EL_FIRE, &r);
    CHECK(g.aether == 0, "and never goes below 0: %d", g.aether);
    game_combine(&g, EL_WATER, EL_FIRE, &r);
    CHECK(g.aether == g_elements[EL_STEAM].payback && g.aether == 4, "a discovery pays its price: %d", g.aether);
    game_combine(&g, EL_FIRE, EL_WATER, &r);
    CHECK(g.aether == 4, "remaking a known element pays nothing: %d", g.aether);
    game_add_aether(&g, -AETHER_WEAVE_COST);
    CHECK(g.aether == 0, "spending stops at 0: %d", g.aether);
    game_add_aether(&g, AETHER_MAX);
    game_add_aether(&g, 5);
    CHECK(g.aether == AETHER_MAX, "capped: %d", g.aether);
    game_clear(&g);
    CHECK(g.aether == 0, "cleared");
}

static void test_costs(void)
{
    GameState g;
    game_new(&g);
    CHECK(game_element_cost(&g, EL_FIRE) == 0 && game_element_cost(&g, EL_AIR) == 0, "base elements are free");
    CHECK(game_element_cost(&g, EL_STEAM) == 4, "steam: 2 base elements, 2 each: %d", game_element_cost(&g, EL_STEAM));
    CHECK(game_element_cost(&g, EL_WOOD) == 16, "wood is set by hand (data/costs.csv)");
    CHECK(g_elements[EL_WOOD].payback > 16, "its discovery pays back its dearer ingredients");
    for (int e = 0; e < ELEMENT_COUNT; e++) {
        const ElementInfo* in = &g_elements[e];
        bool base = in->flags & ELEMENT_BASE;
        CHECK(base ? in->cost == 0 && in->payback == 0 : in->cost > 0 && in->payback >= in->cost,
              "%s: cost %d, payback %d", in->id, in->cost, in->payback);
    }
    CHECK(game_can_afford(&g, EL_FIRE) && game_buy(&g, EL_FIRE) && g.aether == 0, "free with no Aether");
    CHECK(!game_can_afford(&g, EL_STEAM) && !game_buy(&g, EL_STEAM) && g.aether == 0, "can't buy steam with 0");
    game_add_aether(&g, 5);
    CHECK(game_buy(&g, EL_STEAM) && g.aether == 1, "bought steam: %d left", g.aether);
}

static void test_clean_text(void)
{
    char out[ELEMENT_DESC_MAX + 1];
    game_clean_text(out, ELEMENT_NAME_MAX, "  Blue   Fire  ");
    CHECK(strcmp(out, "Blue Fire") == 0, "trim and collapse: '%s'", out);
    game_clean_text(out, ELEMENT_NAME_MAX, "a|b\tc\x01\xc3\xa9");
    CHECK(strcmp(out, "ab c\xc3\xa9") == 0, "drops | and controls, keeps accents: '%s'", out);
    // CrÃ¨me BrÃ»lÃ©e, a CJK character (3 bytes), an emoji (4), a stray continuation byte, a C1 control
    game_clean_text(out, ELEMENT_NAME_MAX, "Cr\xc3\xa8me\xe6\x97\xa5 Br\xc3\xbbl\xc3\xa9" "e\xf0\x9f\x98\x80\x80\xc2\x85!");
    CHECK(strcmp(out, "Cr\xc3\xa8me Br\xc3\xbbl\xc3\xa9" "e!") == 0, "keeps Latin accents only: '%s'", out);
    game_clean_text(out, 5, "\xc3\xa9\xc3\xa9\xc3\xa9\xc3\xa9\xc3\xa9\xc3\xa9\xc3\xa9");
    CHECK(strcmp(out, "\xc3\xa9\xc3\xa9\xc3\xa9\xc3\xa9\xc3\xa9") == 0 && strlen(out) == 10,
          "limit counts characters, not bytes: '%s'", out);
    game_clean_text(out, ELEMENT_NAME_MAX, "\xc5\x93uvre \xc5\xbf\xc6\x80");  // Å“uvre, Å¿ (U+017F), Æ€ (U+0180)
    CHECK(strcmp(out, "\xc5\x93uvre \xc5\xbf") == 0, "U+017F is the last kept: '%s'", out);
    game_clean_text(out, 5, "abcdefgh");
    CHECK(strcmp(out, "abcde") == 0, "length limit: '%s'", out);
    game_clean_text(out, 5, "abcd efgh");
    CHECK(strcmp(out, "abcd") == 0, "no trailing space at the limit: '%s'", out);
    game_clean_text(out, ELEMENT_NAME_MAX, "   ");
    CHECK(out[0] == '\0', "blank");
}

static void test_player_name(void)
{
    char out[TEXT_BUF(WOVEN_BY_MAX)];
    const uint16_t matt[] = { 'M', 'a', 't', 't', 0, 'x' };
    game_name_from_utf16(out, matt, 6);
    CHECK(strcmp(out, "Matt") == 0, "plain: '%s'", out);
    const uint16_t accent[] = { 'Z', 'o', 0x00EB, 0 };  // ZoÃ«
    game_name_from_utf16(out, accent, 4);
    CHECK(strcmp(out, "Zo\xc3\xab") == 0, "accented letter kept: '%s'", out);
    const uint16_t accents[] = { 0x00C9, 0x00E9, 0x00E9, 0x00E9, 0x00E9, 0x00E9, 0x00E9, 0x00E9, 0x00E9, 0x00E9 };
    game_name_from_utf16(out, accents, 10);  // ten accented letters, twenty bytes
    CHECK(strlen(out) == 20 && (unsigned char)out[0] == 0xC3 && (unsigned char)out[1] == 0x89,
          "ten accented letters fit: '%s'", out);
    const uint16_t kana[] = { 0x30DE, 0x30C3, 0x30C8, 0 };
    game_name_from_utf16(out, kana, 4);
    CHECK(strcmp(out, "Unknown") == 0, "nothing usable: '%s'", out);
    const uint16_t pair[] = { 'A', 0xD83D, 0xDE00, 'B', 0 };  // an emoji: one '?'
    game_name_from_utf16(out, pair, 5);
    CHECK(strcmp(out, "A?B") == 0, "surrogate pair: '%s'", out);
    const uint16_t full[] = { 'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J' };  // no terminator
    game_name_from_utf16(out, full, 10);
    CHECK(strcmp(out, "ABCDEFGHIJ") == 0, "ten characters: '%s'", out);
    const uint16_t pipe[] = { ' ', 'a', '|', 'b', ' ', ' ', 'c', 0 };
    game_name_from_utf16(out, pipe, 8);
    CHECK(strcmp(out, "a?b c") == 0, "trimmed and safe for the save: '%s'", out);
    const uint16_t none[] = { 0 };
    game_name_from_utf16(out, none, 1);
    CHECK(strcmp(out, "Unknown") == 0, "empty");

    GameState g;
    game_new(&g);
    game_add_aether(&g, AETHER_WEAVE_COST);
    ElementId w = game_weave(&g, EL_FIRE, EL_FIRE, "Blaze", "Fire, but more.", 1);
    CHECK(w != ELEMENT_NONE && strcmp(game_woven_by(&g, w), "a friend") == 0, "not signed: a friend");
    game_set_woven_by(&g, w, "  Matt the Great ");
    CHECK(strcmp(game_woven_by(&g, w), "Matt the G") == 0, "signed, cut to 10: '%s'", game_woven_by(&g, w));
    CHECK(game_woven_by(&g, EL_FIRE) == NULL && game_woven_by(&g, woven_id(5)) == NULL, "not woven");
    game_set_woven_by(&g, woven_id(5), "x");  // ignored
}

static void test_weave(void)
{
    GameState g;
    game_new(&g);
    ElementId r;
    CHECK(element_combine(EL_FIRE, EL_FIRE) == ELEMENT_NONE, "fire+fire has no recipe");
    CHECK(!game_can_weave(&g, EL_FIRE, EL_FIRE), "no Aether yet");
    CHECK(game_weave_check(&g, EL_FIRE, EL_FIRE, "Blaze", "Hotter.", 0) == WEAVE_NO_AETHER, "check: aether");
    game_add_aether(&g, 2 * AETHER_WEAVE_COST);
    CHECK(game_can_weave(&g, EL_FIRE, EL_FIRE), "can weave fire+fire");
    CHECK(!game_can_weave(&g, EL_FIRE, EL_WATER), "fire+water makes steam");
    CHECK(!game_can_weave(&g, EL_FIRE, EL_STEAM), "steam not discovered");
    CHECK(game_weave_check(&g, EL_FIRE, EL_WATER, "Blaze", "x", 0) == WEAVE_HAS_RESULT, "check: has result");
    CHECK(game_weave_check(&g, EL_FIRE, EL_LAVA, "Blaze", "x", 0) == WEAVE_BAD_PAIR, "check: bad pair");
    CHECK(game_weave_check(&g, EL_FIRE, EL_FIRE, "  ", "x", 0) == WEAVE_NO_NAME, "check: no name");
    CHECK(game_weave_check(&g, EL_FIRE, EL_FIRE, "sTeAm", "x", 0) == WEAVE_NAME_TAKEN, "check: built-in name");
    CHECK(game_weave_check(&g, EL_FIRE, EL_FIRE, "Blaze", " ", 0) == WEAVE_NO_DESC, "check: no description");
    CHECK(game_weave_check(&g, EL_FIRE, EL_FIRE, "Blaze", "x", CATEGORY_COUNT) == WEAVE_BAD_CATEGORY, "check: cat");
    CHECK(game_weave(&g, EL_FIRE, EL_FIRE, "", "x", 0) == ELEMENT_NONE && g.woven_count == 0, "failed weave");
    CHECK(g.aether == 2 * AETHER_WEAVE_COST, "failed weave spends nothing");

    int discovered = g.count;
    ElementId w = game_weave(&g, EL_FIRE, EL_FIRE, "  Blaze ", "Fire, but more.", 1);
    CHECK(w == woven_id(0) && g.woven_count == 1, "woven id %d", w);
    CHECK(g.aether == AETHER_WEAVE_COST, "spent %d", g.aether);
    CHECK(strcmp(g.woven[0].name, "Blaze") == 0 && g.woven[0].category == 1, "stored '%s'", g.woven[0].name);
    CHECK(g.woven[0].after == discovered && g.count == discovered, "built-in count unchanged");
    CHECK(game_has(&g, w) && !game_has(&g, woven_id(1)), "has woven");
    CHECK(strcmp(game_element_name(&g, w), "Blaze") == 0 && game_element_category(&g, w) == 1, "name/category");
    CHECK(!game_can_weave(&g, EL_FIRE, EL_FIRE), "pair now makes Blaze");
    CHECK(game_weave_check(&g, EL_WATER, EL_WATER, "blaze", "x", 0) != WEAVE_NAME_TAKEN ||
              element_combine(EL_WATER, EL_WATER) != ELEMENT_NONE,
          "woven names are taken too");

    int aether = g.aether;
    CHECK(game_combine(&g, EL_FIRE, EL_FIRE, &r) == COMBINE_WOVEN && r == w, "combine makes the woven element");
    CHECK(g.aether == aether, "no Aether for woven results");
    CHECK(game_element_cost(&g, w) == AETHER_WOVEN_EXTRA, "woven from two free elements: %d",
          game_element_cost(&g, w));
    CHECK(game_woven_for(&g, EL_FIRE, EL_FIRE) == w, "lookup");

    // a woven element is an ingredient like any other
    CHECK(game_can_weave(&g, w, EL_WATER), "can weave from a woven element");
    ElementId w2 = game_weave(&g, EL_WATER, w, "Blaze Brook", "Bubbles.", 2);
    CHECK(w2 == woven_id(1) && game_combine(&g, w, EL_WATER, &r) == COMBINE_WOVEN && r == w2, "second weave");
    CHECK(game_element_cost(&g, w2) == 2 * AETHER_WOVEN_EXTRA, "woven from a woven one: %d",
          game_element_cost(&g, w2));
    CHECK(g.aether == 0 && !game_can_weave(&g, EL_EARTH, EL_EARTH), "out of Aether");

    // found order: woven elements sit where they were made
    game_combine(&g, EL_WATER, EL_FIRE, NULL);  // steam, discovered after both weaves
    CHECK(game_found_rank(&g, w) < game_found_rank(&g, w2), "woven in weave order");
    CHECK(game_found_rank(&g, g.order[discovered - 1]) < game_found_rank(&g, w), "after earlier discoveries");
    CHECK(game_found_rank(&g, w2) < game_found_rank(&g, EL_STEAM), "before later discoveries");
    CHECK(game_found_rank(&g, woven_id(5)) == -1 && game_found_rank(&g, EL_LAVA) == -1, "unknown ranks");

    g.woven_count = WOVEN_MAX;
    game_add_aether(&g, AETHER_WEAVE_COST);
    CHECK(game_weave_check(&g, EL_EARTH, EL_EARTH, "Zz", "x", 0) == WEAVE_FULL ||
              element_combine(EL_EARTH, EL_EARTH) != ELEMENT_NONE,
          "full");
}

static void test_complete_by_brute_force(void)
{
    // Keep combining every known pair until nothing new appears: must reach everything.
    GameState g;
    game_new(&g);
    bool grew = true;
    while (grew) {
        grew = false;
        for (int i = 0; i < g.count; i++)
            for (int j = i; j < g.count; j++)
                if (game_combine(&g, g.order[i], g.order[j], NULL) == COMBINE_NEW)
                    grew = true;
    }
    CHECK(game_complete(&g), "reached %d of %d", g.count, ELEMENT_COUNT);
    for (ElementId e = 0; e < ELEMENT_COUNT; e++)
        CHECK(game_order_index(&g, e) >= 0, "%s missing from order", g_elements[e].id);
}

static void test_workspace_add_remove(void)
{
    Workspace ws;
    ws_clear(&ws);
    CHECK(ws_add(&ws, EL_FIRE, 10, 10) == 0, "first index");
    CHECK(ws_add(&ws, EL_WATER, 50, 10) == 1, "second index");
    CHECK(ws_add(&ws, EL_EARTH, 90, 10) == 2, "third index");
    ws_remove(&ws, 1);
    CHECK(ws.count == 2 && ws.items[0].el == EL_FIRE && ws.items[1].el == EL_EARTH, "order kept");
    ws_remove(&ws, 5);
    ws_remove(&ws, -1);
    CHECK(ws.count == 2, "bad index ignored");
    CHECK(ws_add(&ws, ELEMENT_NONE, 0, 0) == -1, "invalid element rejected");

    ws_clear(&ws);
    for (int i = 0; i < WS_MAX_ITEMS; i++)
        CHECK(ws_add(&ws, EL_FIRE, 0, 0) == i, "fill %d", i);
    CHECK(ws_add(&ws, EL_FIRE, 0, 0) == -1, "full");
}

static void test_workspace_clamp_and_hit(void)
{
    Workspace ws;
    ws_clear(&ws);
    int i = ws_add(&ws, EL_FIRE, -50, 999);
    CHECK(ws.items[i].x == WS_MIN_X && ws.items[i].y == WS_MAX_Y, "clamped to %.0f,%.0f", ws.items[i].x, ws.items[i].y);

    ws_clear(&ws);
    ws_add(&ws, EL_FIRE, 100, 100);
    ws_add(&ws, EL_WATER, 110, 100);  // overlaps, on top
    CHECK(ws_item_at(&ws, 115, 110) == 1, "topmost wins");
    CHECK(ws_item_at(&ws, 101, 110) == 0, "only bottom item here");
    CHECK(ws_item_at(&ws, 160, 110) == -1, "miss to the right");
    CHECK(ws_item_at(&ws, 99, 99) == 0, "hit margin");
}

static void test_workspace_spawn(void)
{
    Workspace ws;
    ws_clear(&ws);
    float x, y;
    int placed = 0;
    while (ws_find_free_spot(&ws, &x, &y)) {
        CHECK(x >= WS_MIN_X && x <= WS_MAX_X && y >= WS_MIN_Y && y <= WS_MAX_Y, "spot in bounds");
        CHECK(ws_item_at(&ws, x + 16, y + 16) == -1, "spot is free");
        if (ws_add(&ws, EL_FIRE, x, y) < 0)
            break;
        placed++;
    }
    CHECK(placed >= 12, "only %d spawn spots", placed);
}

static void test_workspace_anim(void)
{
    Workspace ws;
    ws_clear(&ws);
    int i = ws_add(&ws, EL_FIRE, 0, 0);
    ws.items[i].shake = 0.3f;
    ws.items[i].pop = 1.0f;
    for (int f = 0; f < 60; f++)
        ws_update(&ws, 1.0f / 60);
    CHECK(ws.items[i].shake == 0 && ws.items[i].pop == 0, "animations finish");
}

// Play Coins: the gamecoin.dat layout and how many can be exchanged.
static void test_playcoins(void)
{
    uint8_t buf[PLAYCOIN_FILE_SIZE];
    for (int i = 0; i < PLAYCOIN_FILE_SIZE; i++)
        buf[i] = (uint8_t)(0xA0 + i);
    buf[4] = 0x2C;  // 300
    buf[5] = 0x01;
    CHECK(playcoin_parse(buf, sizeof(buf)) == 300, "300 coins");
    CHECK(playcoin_parse(buf, PLAYCOIN_FILE_SIZE - 1) == -1, "short file");
    CHECK(playcoin_parse(NULL, 0) == -1, "no file");
    playcoin_store(buf, 37);
    CHECK(playcoin_parse(buf, sizeof(buf)) == 37, "stored 37");
    CHECK(buf[4] == 37 && buf[5] == 0, "little-endian");
    bool others = true;
    for (int i = 0; i < PLAYCOIN_FILE_SIZE; i++)
        if (i != 4 && i != 5 && buf[i] != (uint8_t)(0xA0 + i))
            others = false;
    CHECK(others, "other bytes untouched");
    playcoin_store(buf, 999);
    CHECK(playcoin_parse(buf, sizeof(buf)) == PLAYCOIN_MAX, "store caps at 300");
    playcoin_store(buf, -4);
    CHECK(playcoin_parse(buf, sizeof(buf)) == 0, "store floors at 0");
    buf[4] = 0xFF;
    buf[5] = 0xFF;
    CHECK(playcoin_parse(buf, sizeof(buf)) == PLAYCOIN_MAX, "an odd count reads as 300");

    CHECK(playcoin_exchangeable(10, 0) == 10, "all coins");
    CHECK(playcoin_exchangeable(0, 0) == 0 && playcoin_exchangeable(-3, 0) == 0, "no coins");
    CHECK(playcoin_exchangeable(300, AETHER_MAX) == 0, "purse full");
    CHECK(playcoin_exchangeable(300, AETHER_MAX - 12) == 2, "room for 2 (12 / 5)");
    CHECK(playcoin_exchangeable(300, AETHER_MAX - 1500) == 300, "room for all");
    CHECK(playcoin_for_energy(300, 0, 100) == 20, "empty: 20 coins fill it");
    CHECK(playcoin_for_energy(300, 97, 100) == 1, "3 short: one coin (it gives 3)");
    CHECK(playcoin_for_energy(300, 92, 100) == 2, "8 short: two");
    CHECK(playcoin_for_energy(300, 100, 100) == 0 && playcoin_for_energy(300, 120, 100) == 0, "full: none");
    CHECK(playcoin_for_energy(7, 0, 100) == 7 && playcoin_for_energy(0, 0, 100) == 0, "only the coins held");

    GameState g;
    game_new(&g);
    g.aether = 40;
    int n = playcoin_exchangeable(7, g.aether);
    game_add_aether(&g, n * PLAYCOIN_AETHER);
    CHECK(g.aether == 75, "7 coins make 35 Aether (got %d)", g.aether);
}

// Places on the Map: when each opens, and which building a tap lands on.
static void test_places(void)
{
    GameState g;
    game_new(&g);
    CHECK(place_unlocked(&g, PLACE_AETHERIUM), "home is always open");
    CHECK(!place_unlocked(&g, PLACE_SHACK) && !place_unlocked(&g, PLACE_POOL), "a new game: only home");
    CHECK(places_unlocked(&g) == 1, "1 place");
    int have, need;
    place_progress(&g, PLACE_SHACK, &have, &need);
    CHECK(have == g.count && need == PLACE_SHACK_DISCOVERIES, "progress %d / %d", have, need);

    g.count = PLACE_SHACK_DISCOVERIES - 1;
    CHECK(!place_unlocked(&g, PLACE_SHACK), "one short");
    g.count = PLACE_SHACK_DISCOVERIES;
    CHECK(place_unlocked(&g, PLACE_SHACK) && !place_unlocked(&g, PLACE_POOL), "the Shack opens first");
    g.woven_count = 1;
    CHECK(place_unlocked(&g, PLACE_POOL), "a woven element opens the Pool");
    g.woven_count = 0;
    g.count = PLACE_POOL_DISCOVERIES;
    CHECK(place_unlocked(&g, PLACE_POOL), "so do enough discoveries");
    CHECK(places_unlocked(&g) == PLACE_COUNT - 1 && places_shown(&g) == PLACE_COUNT - 1,
          "all open but the Battlefield, still hidden");
    place_progress(&g, PLACE_POOL, &have, &need);
    CHECK(have == need, "progress caps at the goal");
    CHECK(!place_unlocked(&g, PLACE_NONE) && !place_unlocked(&g, PLACE_COUNT), "no such place");

    // The Battlefield: hidden in fog until its reveal, which is due at 50 discoveries (built-in
    // elements: woven ones don't count) and plays once
    const PlaceInfo* bf = &g_places[PLACE_BATTLEFIELD];
    CHECK(place_hidden(&g, PLACE_BATTLEFIELD) && !place_unlocked(&g, PLACE_BATTLEFIELD), "the Battlefield starts hidden");
    CHECK(place_at(&g, bf->x + bf->w / 2, bf->y + bf->h / 2) == PLACE_NONE, "a hidden place can't be tapped");
    g.count = PLACE_BATTLEFIELD_DISCOVERIES - 1;
    g.woven_count = 5;
    CHECK(place_reveal_due(&g) == PLACE_NONE, "49 discoveries (and woven elements): not yet");
    g.count = PLACE_BATTLEFIELD_DISCOVERIES;
    CHECK(place_reveal_due(&g) == PLACE_BATTLEFIELD, "50: the fog lifts");
    CHECK(place_hidden(&g, PLACE_BATTLEFIELD), "... only once its reveal has played");
    place_reveal(&g, PLACE_BATTLEFIELD);
    CHECK(place_reveal_due(&g) == PLACE_NONE, "it plays once");
    CHECK(!place_hidden(&g, PLACE_BATTLEFIELD) && place_unlocked(&g, PLACE_BATTLEFIELD), "then it's on the map");
    CHECK(places_unlocked(&g) == PLACE_COUNT && places_shown(&g) == PLACE_COUNT, "all places found");
    CHECK(place_enterable(PLACE_BATTLEFIELD) && place_enterable(PLACE_MARKET), "both can be entered");
    g.count = 12;  // fewer later (a test save): it stays
    CHECK(!place_hidden(&g, PLACE_BATTLEFIELD), "once revealed, always there");
    place_reveal(&g, PLACE_NONE);
    place_reveal(&g, PLACE_COUNT);
    CHECK(g.places.revealed == 1 << PLACE_BATTLEFIELD, "no such place to reveal");
    for (int p = 0; p < PLACE_COUNT; p++)
        CHECK(place_hidden(&g, (PlaceId)p) == false, "%s: shown", g_places[p].name);

    for (int p = 0; p < PLACE_COUNT; p++) {
        const PlaceInfo* pi = &g_places[p];
        CHECK(pi->name && pi->desc && pi->quote && pi->unlock, "place %d has its text", p);
        CHECK(place_at(&g, pi->x + pi->w / 2, pi->y + pi->h / 2) == p, "%s: its building", pi->name);
        CHECK(place_at(&g, pi->name_x, pi->name_y) == p, "%s: its name", pi->name);
        CHECK(pi->x >= 0 && pi->y >= 0 && pi->x + pi->w <= BOTTOM_W && pi->name_y + 7 <= SCREEN_H,
              "%s: on screen", pi->name);
        // its traced silhouette (map_shapes.h) lies inside its tap box
        const MapShape* sh = &MAP_SHAPES[p];
        CHECK(sh->n_body > 0 && sh->n_rim1 > 0 && sh->n_rim2 > 0, "%s: has a shape", pi->name);
        for (int i = 0; i < sh->n_body; i++) {
            const MapRun* r = &sh->body[i];
            CHECK(r->x >= pi->x && r->x + r->w <= pi->x + pi->w && r->y >= pi->y && r->y < pi->y + pi->h,
                  "%s: shape row %d (%d..%d) outside its box", pi->name, r->y, r->x, r->x + r->w);
        }
        for (int q = p + 1; q < PLACE_COUNT; q++) {
            const PlaceInfo* o = &g_places[q];
            CHECK(pi->x + pi->w <= o->x || o->x + o->w <= pi->x || pi->y + pi->h <= o->y || o->y + o->h <= pi->y,
                  "%s and %s overlap", pi->name, o->name);
        }
    }
    CHECK(place_at(&g, 5, 5) == PLACE_NONE && place_at(&g, BOTTOM_W / 2, 222) == PLACE_NONE,
          "open land and Close: no place");
    // the Battlefield's patch fits on the map, over its building
    CHECK(MAP_PATCH_X >= 0 && MAP_PATCH_Y >= 0 && MAP_PATCH_X <= bf->x && MAP_PATCH_Y <= bf->y, "the patch covers the Battlefield");
}

// The Market: what's in demand, selling it once, the daily and bought refreshes, out of stock.
static void test_market(void)
{
    GameState g;
    game_new(&g);
    MarketState m, m2;
    market_new(&m);
    CHECK(m.day == MARKET_NO_DAY && market_left(&m) == 0, "a new Market has nothing yet");
    CHECK(market_update(&m, &g, 100) && m.day == 100, "the first day stocks it");
    CHECK(market_left(&m) == MARKET_SLOTS, "three in demand");
    for (int i = 0; i < MARKET_SLOTS; i++) {
        CHECK(market_makeable(&g, m.want[i]), "stall %d: one combination away", i);
        for (int j = i + 1; j < MARKET_SLOTS; j++)
            CHECK(m.want[i] != m.want[j], "stalls %d and %d differ", i, j);
    }
    CHECK(!market_update(&m, &g, 100), "the same day: no change");
    market_new(&m2);
    market_update(&m2, &g, 100);
    CHECK(memcmp(m.want, m2.want, sizeof(m.want)) == 0, "the same day always picks the same");
    CHECK(!market_makeable(&g, EL_FIRE), "discovered: not makeable");

    // selling
    ElementId e = m.want[1];
    int before = g.aether;
    CHECK(market_sell(&m, &g, EL_FIRE) == 0, "not in demand: nothing");
    game_discover(&g, e);
    int pay = market_sell(&m, &g, e);
    CHECK(pay == MARKET_PAYOUT * g_elements[e].cost && pay > 0, "pays 5x its price (%d)", pay);
    CHECK(g.aether == before + pay, "into the purse");
    CHECK(market_stall(&m, 1) == STALL_SOLD && market_left(&m) == 2, "sold out");
    CHECK(g.places.sold == 1 && g.places.earned == pay, "counted");
    CHECK(market_sell(&m, &g, e) == 0, "only once");

    // the bought refresh: once a day, replaces what hasn't sold
    g.aether = MARKET_REFRESH_COST - 1;
    CHECK(market_can_refresh(&m, &g, 100) == REFRESH_NO_AETHER, "needs the Aether");
    g.aether = 500;
    ElementId old0 = m.want[0], old2 = m.want[2];
    CHECK(market_refresh(&m, &g, 100) == REFRESH_OK && g.aether == 500 - MARKET_REFRESH_COST, "refreshed");
    CHECK(m.want[1] == e && market_stall(&m, 1) == STALL_SOLD, "the sold stall stays");
    CHECK(m.want[0] != old0 && m.want[2] != old2 && m.want[0] != old2 && m.want[2] != old0, "new demand");
    CHECK(market_makeable(&g, m.want[0]) && market_makeable(&g, m.want[2]), "still one combination away");
    CHECK(market_refresh(&m, &g, 100) == REFRESH_USED && g.aether == 400, "once a day");
    CHECK(market_update(&m, &g, 101) && market_left(&m) == MARKET_SLOTS, "a new day: three again");
    CHECK(market_can_refresh(&m, &g, 101) == REFRESH_OK, "and a refresh to buy");

    // discovered some other way while in demand (an edited save): sold, not paid
    before = g.aether;
    game_discover(&g, m.want[0]);
    CHECK(market_update(&m, &g, 101) && market_stall(&m, 0) == STALL_SOLD && g.aether == before, "marked sold");

    // out of stock: only one element left to make
    GameState full;
    game_new(&full);
    for (int x = 0; x < ELEMENT_COUNT; x++)
        game_discover(&full, (ElementId)x);
    ElementId last = g_recipes[0].result;
    full.discovered[last] = false;
    CHECK(market_makeable(&full, last), "the one left");
    market_new(&m);
    market_update(&m, &full, 5);
    CHECK(market_left(&m) == 1, "one in demand");
    int out = 0;
    for (int i = 0; i < MARKET_SLOTS; i++)
        out += market_stall(&m, i) == STALL_OUT_OF_STOCK;
    CHECK(out == MARKET_SLOTS - 1, "the rest out of stock");
    full.aether = 1000;
    CHECK(market_can_refresh(&m, &full, 5) == REFRESH_NOTHING, "nothing else to stock");
    full.discovered[last] = true;
    market_new(&m);
    market_update(&m, &full, 6);
    CHECK(market_left(&m) == 0 && market_stall(&m, 0) == STALL_OUT_OF_STOCK, "everything found: all out of stock");

    // the save's text
    char buf[160];
    market_new(&m);
    market_update(&m, &g, 200);
    m.sold[2] = true;
    m.want[1] = ELEMENT_NONE;
    m.refreshed = 199;
    market_format(&m, buf, sizeof(buf));
    CHECK(market_parse(&m2, buf) && m2.day == 200 && m2.refreshed == 199, "read back: %s", buf);
    CHECK(memcmp(m.want, m2.want, sizeof(m.want)) == 0 && m2.sold[2] && !m2.sold[0] && !m2.sold[1], "stalls: %s", buf);
    const char* bad[] = { "", "1,2,3", "x,1,fire,water,-", "1,1,fire,water,-,-", "1,,fire,water,-" };
    for (int i = 0; i < 5; i++)
        CHECK(!market_parse(&m2, bad[i]) && m2.day == MARKET_NO_DAY, "bad: '%s'", bad[i]);
    CHECK(market_parse(&m2, "7,x,nosuch,steam,steam") && m2.refreshed == MARKET_NO_DAY &&
              m2.want[0] == ELEMENT_NONE && m2.want[1] == EL_STEAM && m2.want[2] == ELEMENT_NONE,
          "lenient: unknown and repeated stalls are out of stock");
}

// An element (discovered in g, priced) with trait bits `has` and none of `not`, or ELEMENT_NONE.
static ElementId find_traits(GameState* g, uint32_t has, uint32_t not)
{
    for (int e = 0; e < ELEMENT_COUNT; e++) {
        uint32_t t = game_element_traits(g, (ElementId)e);
        if ((t & has) == has && !(t & not) && game_element_cost(g, (ElementId)e) > 0) {
            game_discover(g, (ElementId)e);
            return (ElementId)e;
        }
    }
    return ELEMENT_NONE;
}

static void test_battle(void)
{
    BattleState b, b2;
    battle_new(&b);
    CHECK(b.energy == BATTLE_ENERGY_MAX && b.creature == CREATURE_NONE, "a full start, no creature");

    // energy: by the minute, capped, no banking while full, a clock that goes back
    CHECK(!battle_tick(&b, 1000) && b.stamp == 1000, "the first tick only stamps");
    b.energy = 50;
    CHECK(!battle_tick(&b, 1000) && b.energy == 50, "the same minute: nothing");
    CHECK(battle_tick(&b, 1007) && b.energy == 57 && b.stamp == 1007, "7 minutes: +7");
    CHECK(battle_tick(&b, 2000) && b.energy == BATTLE_ENERGY_MAX, "capped");
    battle_tick(&b, 3000);
    b.energy = 99;
    CHECK(!battle_tick(&b, 3000) && battle_tick(&b, 3001) && b.energy == 100, "full time isn't banked");
    b.energy = 10;
    CHECK(!battle_tick(&b, 500) && b.energy == 10 && b.stamp == 500, "clock went back: restarts, nothing lost");
    CHECK(battle_add_energy(&b, 30) == 30 && b.energy == 40, "the Mystic adds");
    CHECK(battle_add_energy(&b, 500) == 60 && b.energy == 100, "up to the most");
    CHECK(battle_add_energy(&b, 5) == 0 && battle_add_energy(&b, -5) == 0, "nothing past full");

    // creatures
    for (int c = 0; c < CREATURE_COUNT; c++) {
        const CreatureInfo* ci = &g_creatures[c];
        CHECK(ci->weak && !(ci->weak & ci->resist), "%s: weak to something, not what it resists", ci->name);
        CHECK(battle_max_hp((CreatureId)c, 0) == ci->base_hp, "%s: base hp", ci->name);
        CHECK(battle_max_hp((CreatureId)c, 100) == 2 * ci->base_hp, "%s: doubled at 100", ci->name);
        for (int d = 0; d < c; d++)
            CHECK(strcmp(ci->id, g_creatures[d].id) != 0, "ids differ");
    }
    GameState g;
    game_new(&g);
    uint32_t rng = 12345;
    battle_new(&b);
    CreatureId last = CREATURE_NONE;
    bool seen[CREATURE_COUNT] = { 0 };
    for (int i = 0; i < 200; i++) {
        battle_next(&b, &g, &rng);
        CHECK(b.creature != last && b.creature >= 0 && b.creature < CREATURE_COUNT, "never twice in a row");
        CHECK(b.hp == b.max_hp && b.max_hp == battle_max_hp(b.creature, g.count), "full hp");
        seen[b.creature] = true;
        last = b.creature;
    }
    for (int c = 0; c < CREATURE_COUNT; c++)
        CHECK(seen[c], "%s turns up", g_creatures[c].name);

    // damage: price (at least the minimum), x2 weak, /2 resisted, both as it is
    b.creature = CREATURE_BOAR;  // weak to wet and cold, resists hot
    b.max_hp = b.hp = 10000;
    b.weak_known = b.resist_known = 0;
    uint32_t W = 1u << TRAIT_WET, C = 1u << TRAIT_COLD, H = 1u << TRAIT_HOT;
    ElementId wet = find_traits(&g, W, C | H), hot = find_traits(&g, H, W | C), plain = find_traits(&g, 0, W | C | H);
    ElementId both = find_traits(&g, W | H, 0);
    CHECK(wet != ELEMENT_NONE && hot != ELEMENT_NONE && plain != ELEMENT_NONE, "test elements exist");
    int pw = game_element_cost(&g, wet), ph = game_element_cost(&g, hot), pp = game_element_cost(&g, plain);
    if (pw < BATTLE_MIN_POWER) pw = BATTLE_MIN_POWER;
    if (ph < BATTLE_MIN_POWER) ph = BATTLE_MIN_POWER;
    if (pp < BATTLE_MIN_POWER) pp = BATTLE_MIN_POWER;
    bool w, r;
    CHECK(battle_power(&g, b.creature, wet, &w, &r) == pw * 2 && w && !r, "weak: double");
    CHECK(battle_power(&g, b.creature, hot, &w, &r) == (ph + 1) / 2 && !w && r, "resisted: half");
    CHECK(battle_power(&g, b.creature, plain, &w, &r) == pp && !w && !r, "neutral: its price");
    CHECK(battle_power(&g, b.creature, EL_FIRE, NULL, NULL) >= BATTLE_MIN_POWER / 2, "a base element still does a little");
    if (both != ELEMENT_NONE) {
        int pb = game_element_cost(&g, both);
        if (pb < BATTLE_MIN_POWER) pb = BATTLE_MIN_POWER;
        CHECK(battle_power(&g, b.creature, both, &w, &r) == pb && w && r, "weak and resisted: as it is");
    }
    SpellResult pre = battle_preview(&b, &g, wet, hot);
    CHECK(pre.damage == pw * 2 + (ph + 1) / 2 && pre.weak && pre.resist && !pre.defeated, "a spell adds both");

    b.energy = 7;
    int aether = g.aether;
    SpellResult res = battle_cast(&b, &g, wet, hot);
    CHECK(res.damage == pre.damage && b.hp == 10000 - pre.damage && b.energy == 2, "cast: damage and 5 energy");
    CHECK((b.weak_known & W) && (b.resist_known & H) && !(b.weak_known & C), "learns the types it hit");
    CHECK(!battle_can_cast(&b) && battle_cast(&b, &g, wet, hot).damage == 0 && b.energy == 2, "no energy: no cast");
    CHECK(g.aether == aether, "no reward yet");

    // the beating spell: its hit points in Aether, counted
    b.energy = 50;
    b.hp = 3;
    res = battle_cast(&b, &g, plain, plain);
    CHECK(res.defeated && b.hp == 0 && g.aether == aether + 10000, "beaten: pays its hit points");
    CHECK(b.beaten == 1 && b.won == 10000, "counted");
    CHECK(!battle_can_cast(&b), "nothing to cast at");

    // rewards: 1..3 discovered priced elements, none twice; rarely a one-step new one
    GameState rich;
    game_new(&rich);
    for (int e = 0; e < 120 && e < ELEMENT_COUNT; e++)
        game_discover(&rich, (ElementId)e);
    rng = 99;
    int counts[BATTLE_REWARDS_MAX + 1] = { 0 }, rare = 0, total = 0;
    for (int i = 0; i < 3000; i++) {
        ElementId out[BATTLE_REWARDS_MAX];
        int n = battle_rewards(&rich, &rng, out);
        CHECK(n >= 1 && n <= BATTLE_REWARDS_MAX, "1 to 3");
        if (n < 1 || n > BATTLE_REWARDS_MAX)
            break;
        counts[n]++;
        for (int k = 0; k < n; k++) {
            total++;
            if (!rich.discovered[out[k]]) {
                rare++;
                CHECK(market_makeable(&rich, out[k]), "a new one is one combination away");
            } else {
                CHECK(game_element_cost(&rich, out[k]) > 0, "never a free one");
            }
            for (int j = 0; j < k; j++)
                CHECK(out[j] != out[k], "none twice");
        }
    }
    CHECK(counts[1] && counts[2] && counts[3], "every count happens");
    CHECK(rare > 0 && rare * 100 < total * (BATTLE_RARE_PERCENT * 2), "rare is rare (%d of %d)", rare, total);
    GameState fresh;
    game_new(&fresh);
    ElementId out[BATTLE_REWARDS_MAX];
    int n = battle_rewards(&fresh, &rng, out);
    for (int k = 0; k < n; k++)
        CHECK(!fresh.discovered[out[k]] && market_makeable(&fresh, out[k]), "only base elements: only rare ones");

    // the save's text
    char buf[160];
    battle_new(&b);
    b.energy = 42;
    b.stamp = 29000000;
    b.creature = CREATURE_GOLEM;
    b.hp = 80;
    b.max_hp = 200;
    b.weak_known = 1u << TRAIT_METAL;
    b.resist_known = 1u << TRAIT_STONE;
    b.beaten = 3;
    b.won = 450;
    battle_format(&b, buf, sizeof(buf));
    CHECK(battle_parse(&b2, buf) && memcmp(&b, &b2, sizeof(b)) == 0, "read back: %s", buf);
    battle_new(&b);
    battle_format(&b, buf, sizeof(buf));
    CHECK(battle_parse(&b2, buf) && memcmp(&b, &b2, sizeof(b)) == 0, "a new one read back: %s", buf);
    const char* bad[] = { "", "1,2,3", "x,1,golem,1,2,0,0,0,0", "1,1,golem,1,2,0,0,0,0,9" };
    for (int i = 0; i < 4; i++)
        CHECK(!battle_parse(&b2, bad[i]) && b2.energy == BATTLE_ENERGY_MAX && b2.creature == CREATURE_NONE, "bad: '%s'", bad[i]);
    CHECK(battle_parse(&b2, "500,7,nosuch,5,9,ff,ff,2,30") && b2.energy == BATTLE_ENERGY_MAX && b2.creature == CREATURE_NONE &&
              b2.beaten == 2 && b2.won == 30, "lenient: capped energy, unknown creature dropped");
    CHECK(battle_parse(&b2, "5,7,goblin,60,50,0,0,0,0") && b2.creature == CREATURE_NONE, "hp over max: a fresh one");
    CHECK(battle_parse(&b2, "5,7,goblin,10,50,ffffffff,ffffffff,0,0") && b2.weak_known == g_creatures[CREATURE_GOBLIN].weak &&
              b2.resist_known == g_creatures[CREATURE_GOBLIN].resist, "only its own types are kept");
}

int main(void)
{
    test_new_game();
    test_combine();
    test_aether();
    test_costs();
    test_clean_text();
    test_weave();
    test_player_name();
    test_complete_by_brute_force();
    test_workspace_add_remove();
    test_workspace_clamp_and_hit();
    test_workspace_spawn();
    test_workspace_anim();
    test_playcoins();
    test_places();
    test_market();
    test_battle();
    printf("%s: %d checks, %d failed (game + workspace)\n", s_failures ? "FAILED" : "OK", s_checks, s_failures);
    return s_failures ? 1 : 0;
}
