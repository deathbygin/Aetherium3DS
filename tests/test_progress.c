// Host-side unit tests for found-recipe tracking, hints (hints.c), encyclopedia
// ordering (codex.c) and their save-file fields.
#include <stdio.h>
#include <string.h>

#include "codex.h"
#include "hints.h"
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

static size_t make_save(const char* body, char* out, size_t cap)
{
    int n = snprintf(out, cap, "AETHERIUM %d\n%s", SAVE_VERSION, body);
    uint32_t crc = save_crc32(out, (size_t)n);
    n += snprintf(out + n, cap - (size_t)n, "crc=%08lx\n", (unsigned long)crc);
    return (size_t)n;
}

// --- found recipes -------------------------------------------------------------
static void test_recipe_tracking(void)
{
    GameState g;
    game_new(&g);
    CHECK(g.recipes_found == 0, "none found");
    int wf = element_recipe_index(EL_WATER, EL_FIRE);
    CHECK(wf >= 0 && wf == element_recipe_index(EL_FIRE, EL_WATER), "index either order");
    CHECK(element_recipe_index(EL_FIRE, EL_FIRE) == -1, "no recipe index");

    game_combine(&g, EL_WATER, EL_FIRE, NULL);
    CHECK(g.recipe_found[wf] && g.recipes_found == 1, "new combo marks recipe");
    game_combine(&g, EL_FIRE, EL_WATER, NULL);
    CHECK(g.recipes_found == 1, "repeat combo not double counted");
    game_combine(&g, EL_FIRE, EL_FIRE, NULL);
    CHECK(g.recipes_found == 1, "nothing combo marks nothing");

    // Stone two ways: the second recipe is a KNOWN result but still a found recipe.
    game_combine(&g, EL_EARTH, EL_FIRE, NULL);   // lava
    game_combine(&g, EL_LAVA, EL_WATER, NULL);   // stone (new)
    game_combine(&g, EL_AIR, EL_AIR, NULL);      // pressure
    CHECK(game_combine(&g, EL_EARTH, EL_PRESSURE, NULL) == COMBINE_KNOWN, "stone again");
    int recipes[4];
    CHECK(codex_found_recipes_for(&g, EL_STONE, recipes, 4) == 2, "both stone recipes found");
    CHECK(codex_total_recipes_for(EL_STONE) == 2, "stone has 2 recipes");
    int uses[8];
    int n = codex_found_uses_of(&g, EL_WATER, uses, 8);
    CHECK(n == 2, "water used in steam + stone, got %d", n);
    CHECK(codex_found_uses_of(&g, EL_WATER, uses, 1) == 2, "total reported beyond max");
}

static void test_backfill(void)
{
    GameState g;
    game_new(&g);
    game_discover(&g, EL_STEAM);
    game_discover(&g, EL_STONE);
    game_backfill_recipes(&g);
    CHECK(g.recipe_found[element_recipe_index(EL_WATER, EL_FIRE)], "steam backfilled");
    // stone: lava+water needs lava (not discovered), earth+pressure needs pressure: falls back
    CHECK(g.recipes_found == 2, "one per element, got %d", g.recipes_found);
    game_backfill_recipes(&g);
    CHECK(g.recipes_found == 2, "idempotent");
}

// --- hints -----------------------------------------------------------------------
static void test_hint_basics(void)
{
    GameState g;
    HintState h;
    game_new(&g);
    hints_new(&h);
    CHECK(h.banked == HINT_START && h.target == ELEMENT_NONE, "new hints");

    ElementId t = hints_pick_target(&g);
    CHECK(t == EL_STEAM, "first makeable element is steam, got %s", element_valid(t) ? g_elements[t].id : "NONE");

    CHECK(hints_use(&h, &g) == HINT_NEW && h.target == EL_STEAM && h.level == 1, "use -> new");
    CHECK(h.banked == HINT_START - 1, "spent one");
    ElementId a, b;
    CHECK(hints_recipe(&h, &g, &a, &b) && element_combine(a, b) == EL_STEAM, "hint recipe makes target");
    CHECK(game_has(&g, a) && game_has(&g, b), "ingredients known");

    CHECK(hints_use(&h, &g) == HINT_REPEAT && h.level == 1, "no bank: repeat without upgrade");
    h.banked = 1;
    CHECK(hints_use(&h, &g) == HINT_UPGRADED && h.level == 2 && h.banked == 0, "upgrade costs one");
    h.banked = 1;
    CHECK(hints_use(&h, &g) == HINT_REPEAT && h.banked == 1, "level 2 repeat is free");

    game_combine(&g, EL_WATER, EL_FIRE, NULL);
    hints_on_discoveries(&h, &g, 1);
    CHECK(h.target == ELEMENT_NONE, "target cleared once discovered");
    CHECK(hints_use(&h, &g) == HINT_NEW && h.target != EL_STEAM, "next hint picks something else");

    h.banked = 0;
    h.target = ELEMENT_NONE;
    CHECK(hints_use(&h, &g) == HINT_EMPTY, "empty");
}

static void test_hint_earning(void)
{
    GameState g;
    HintState h;
    game_new(&g);
    hints_new(&h);
    h.banked = 0;
    CHECK(hints_on_discoveries(&h, &g, HINT_PER_DISCOVERIES - 1) == 0, "not yet");
    CHECK(hints_on_discoveries(&h, &g, 1) == 1 && h.banked == 1, "earned by discoveries");
    CHECK(hints_on_discoveries(&h, &g, HINT_PER_DISCOVERIES * 5) == HINT_MAX_BANK - 1, "capped");
    CHECK(h.banked == HINT_MAX_BANK, "bank full");

    h.banked = 0;
    int earned = 0;
    for (int f = 0; f < (int)(HINT_PLAY_SECONDS * 60) + 2; f++)
        earned += hints_update(&h, 1.0f / 60);
    CHECK(earned == 1 && h.banked == 1, "earned by time (%d)", earned);
    h.banked = HINT_MAX_BANK;
    h.time_progress = 100;
    CHECK(hints_update(&h, 1000) == 0 && h.time_progress == 0, "no time progress when full");
}

static void test_hint_all_found(void)
{
    GameState g;
    HintState h;
    game_new(&g);
    for (ElementId e = 0; e < ELEMENT_COUNT; e++)
        game_discover(&g, e);
    hints_new(&h);
    CHECK(hints_pick_target(&g) == ELEMENT_NONE, "nothing left");
    CHECK(hints_use(&h, &g) == HINT_ALL_FOUND && h.banked == HINT_START, "all found costs nothing");
}

static void test_hint_validate(void)
{
    GameState g;
    HintState h;
    game_new(&g);
    h = (HintState){ .banked = 99, .disc_progress = -4, .time_progress = 1e9f, .target = EL_LIFE, .level = 7 };
    hints_validate(&h, &g);
    CHECK(h.banked == HINT_MAX_BANK && h.disc_progress == 0 && h.time_progress == 0, "clamped");
    CHECK(h.target == ELEMENT_NONE && h.level == 0, "unmakeable target dropped");
    h.target = EL_LAVA;
    h.level = 9;
    hints_validate(&h, &g);
    CHECK(h.target == EL_LAVA && h.level == 1, "makeable target kept, level fixed");
}

// --- encyclopedia ordering --------------------------------------------------------
static void test_codex_sort(void)
{
    GameState g;
    game_new(&g);
    game_combine(&g, EL_WATER, EL_FIRE, NULL);  // steam
    game_combine(&g, EL_EARTH, EL_FIRE, NULL);  // lava
    ElementId list[ELEMENT_TOTAL];

    codex_build(&g, SORT_FOUND, list);
    for (int i = 0; i < g.count; i++)
        CHECK(list[i] == g.order[i], "found order %d", i);
    for (int i = g.count; i < ELEMENT_COUNT; i++)
        CHECK(!game_has(&g, list[i]), "undiscovered after discovered (%d)", i);

    codex_build(&g, SORT_NAME, list);
    static const ElementId az[] = { EL_AIR, EL_EARTH, EL_FIRE, EL_LAVA, EL_STEAM, EL_WATER };
    for (int i = 0; i < 6; i++)
        CHECK(list[i] == az[i], "A-Z %d: %s", i, g_elements[list[i]].name);

    codex_build(&g, SORT_CATEGORY, list);
    for (int i = 1; i < ELEMENT_COUNT; i++) {
        int ca = g_elements[list[i - 1]].category, cb = g_elements[list[i]].category;
        CHECK(ca <= cb, "categories ascending at %d", i);
        if (ca == cb && !game_has(&g, list[i - 1]))
            CHECK(!game_has(&g, list[i]), "discovered before undiscovered within a category (%d)", i);
    }

    for (int s = 0; s < SORT_COUNT; s++) {  // every sort is a permutation
        bool seen[ELEMENT_COUNT] = { 0 };
        codex_build(&g, (CodexSort)s, list);
        for (int i = 0; i < ELEMENT_COUNT; i++)
            seen[list[i]] = true;
        for (int i = 0; i < ELEMENT_COUNT; i++)
            CHECK(seen[i], "sort %d misses %s", s, g_elements[i].id);
        CHECK(strcmp(codex_sort_name((CodexSort)s), "?") != 0, "sort name");
    }
}

// --- save fields -------------------------------------------------------------------
static void test_save_fields(void)
{
    SaveData a, b;
    game_new(&a.game);
    game_combine(&a.game, EL_WATER, EL_FIRE, NULL);
    game_combine(&a.game, EL_FIRE, EL_WATER, NULL);
    game_combine(&a.game, EL_EARTH, EL_FIRE, NULL);
    ws_clear(&a.ws);
    hints_new(&a.hints);
    a.hints.banked = 2;
    a.hints.disc_progress = 3;
    a.hints.time_progress = 125.7f;
    a.hints.target = EL_STONE;  // lava + water: makeable
    a.hints.level = 2;
    visit_new(&a.visit);

    size_t n = save_serialize(&a, s_buf, sizeof(s_buf));
    CHECK(strstr(s_buf, "\nrecipes=") && strstr(s_buf, "\nhints=2,3,125\n") && strstr(s_buf, "\nhint=stone,2\n"),
          "fields written:\n%s", s_buf);
    CHECK(save_parse(s_buf, n, &b), "parse");
    CHECK(b.game.recipes_found == 2, "recipes %d", b.game.recipes_found);
    for (int i = 0; i < RECIPE_COUNT; i++)
        CHECK(b.game.recipe_found[i] == a.game.recipe_found[i], "recipe %d", i);
    CHECK(b.hints.banked == 2 && b.hints.disc_progress == 3 && (int)b.hints.time_progress == 125, "hint counters");
    CHECK(b.hints.target == EL_STONE && b.hints.level == 2, "hint target");

    // milestone-4 save: no recipes or hints lines
    char txt[512];
    n = make_save("discovered=fire,water,earth,air,steam\nworkspace=\n", txt, sizeof(txt));
    CHECK(save_parse(txt, n, &b), "old save parses");
    CHECK(b.game.recipe_found[element_recipe_index(EL_WATER, EL_FIRE)] && b.game.recipes_found == 1, "backfilled");
    CHECK(b.hints.banked == HINT_START && b.hints.target == ELEMENT_NONE, "default hints");

    // recipes for undiscovered results and junk are ignored; empty list means none found
    n = make_save("discovered=fire,water,earth,air\nrecipes=water+fire,fire+fire,junk,earth\n", txt, sizeof(txt));
    CHECK(save_parse(txt, n, &b) && b.game.recipes_found == 0, "bad recipes ignored (%d)", b.game.recipes_found);

    // bad hint values are clamped / dropped
    n = make_save("discovered=fire,water,earth,air\nhints=50,-1,99999\nhint=life,1\n", txt, sizeof(txt));
    CHECK(save_parse(txt, n, &b), "parse hints");
    CHECK(b.hints.banked == HINT_MAX_BANK && b.hints.disc_progress == 0 && b.hints.time_progress == 0, "clamped");
    CHECK(b.hints.target == ELEMENT_NONE, "unmakeable hint dropped");
}

int main(void)
{
    test_recipe_tracking();
    test_backfill();
    test_hint_basics();
    test_hint_earning();
    test_hint_all_found();
    test_hint_validate();
    test_codex_sort();
    test_save_fields();
    printf("%s: %d checks, %d failed (recipes + hints + codex)\n", s_failures ? "FAILED" : "OK", s_checks, s_failures);
    return s_failures ? 1 : 0;
}
