// Host-side unit tests for visitors (visit.c), their data (visitors_data.c) and save lines.
#include <stdio.h>
#include <string.h>

#include "layout.h"
#include "pxfont_glyphs.h"
#include "save.h"
#include "visit.h"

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

static char s_buf[32768];

// --- The speech bubble: the pixel font's widths and gfx.c's greedy word wrap ---------------
static int glyph(const char** s)
{
    return font_px_next(s);
}

static int width_n(const char* s, const char* end)
{
    int total = 0;
    while (s < end && *s)
        total += FONT_PX_W[glyph(&s)] + 1;
    return total > 0 ? total - 1 : 0;
}

static int wrap_lines(const char* p, int width)
{
    int lines = 0;
    while (*p) {
        const char* line = p;
        const char* end = p;
        const char* q = p;
        while (*q) {
            const char* word_end = q;
            while (*word_end && *word_end != ' ')
                word_end++;
            if (end != line && width_n(line, word_end) > width)
                break;
            end = word_end;
            q = word_end;
            while (*q == ' ')
                q++;
        }
        lines++;
        p = end;
        while (*p == ' ')
            p++;
    }
    return lines;
}

static void test_data(void)
{
    for (int v = 0; v < VISITOR_COUNT; v++) {
        int n = 0;
        for (int r = 0; r < REQUEST_COUNT; r++)
            n += g_requests[r].visitor == v && g_requests[r].chain < 0;
        CHECK(n >= 6, "%s has %d requests", g_visitors[v].id, n);
    }
    for (int r = 0; r < REQUEST_COUNT; r++) {
        const RequestInfo* q = &g_requests[r];
        CHECK(wrap_lines(q->text, VISIT_BUBBLE_TEXT_W) <= 2, "%s: \"%s\" needs %d lines", q->id, q->text,
              wrap_lines(q->text, VISIT_BUBBLE_TEXT_W));
        if (q->thanks)
            CHECK(wrap_lines(q->thanks, VISIT_BUBBLE_TEXT_W) <= 2, "%s thanks too long", q->id);
        CHECK(q->count > 0, "%s has answers", q->id);
    }
    VisitState v;
    v.rng = 1;
    visit_new(&v);
    for (int i = 0; i < 200; i++) {  // the general lines too
        CHECK(wrap_lines(visit_thanks_line(&v, -1, VISIT_RIGHT), VISIT_BUBBLE_TEXT_W) <= 2, "thanks");
        CHECK(wrap_lines(visit_thanks_line(&v, -1, VISIT_BEST), VISIT_BUBBLE_TEXT_W) <= 2, "best");
        CHECK(wrap_lines(visit_wrong_line(&v), VISIT_BUBBLE_TEXT_W) <= 2, "wrong");
    }
    for (int c = 0; c < CHAIN_COUNT; c++)
        for (int s = 0; s < g_chains[c].steps; s++) {
            const RequestInfo* q = &g_requests[g_chains[c].first + s];
            CHECK(q->chain == c && q->step == s + 1 && q->visitor == g_chains[c].visitor, "chain %s step %d",
                  g_chains[c].id, s + 1);
        }
}

// --- Helpers ------------------------------------------------------------------------------
// A game with the base elements plus the given ones (and, if needed, filler discoveries up
// to `count`).
static void make_game(GameState* g, const ElementId* extra, int n, int count)
{
    game_new(g);
    for (int i = 0; i < n; i++)
        game_discover(g, extra[i]);
    for (ElementId e = 0; g->count < count && e < ELEMENT_COUNT; e++)
        if (g_elements[e].category == CAT_EARTH)  // filler that answers nothing below
            game_discover(g, e);
}

static int arrive(VisitState* v, const GameState* g)
{
    v->wait = 0;
    return visit_update(v, g, 0.1f, 0) ? v->request : -1;
}

static void test_schedule(void)
{
    GameState g;
    VisitState v;
    v.rng = 7;
    visit_new(&v);
    make_game(&g, NULL, 0, VISIT_MIN_DISCOVERIES - 1);
    v.wait = 0;
    CHECK(!visit_update(&v, &g, 1, 0), "nobody before %d discoveries", VISIT_MIN_DISCOVERIES);

    make_game(&g, NULL, 0, VISIT_MIN_DISCOVERIES);
    visit_new(&v);
    CHECK(v.wait == VISIT_FIRST_WAIT, "first wait");
    CHECK(!visit_update(&v, &g, VISIT_FIRST_WAIT - 1, 0), "not yet");
    CHECK(visit_update(&v, &g, 1.5f, 0), "arrives after the first wait");
    CHECK(v.request >= 0 && visit_visitor(&v) == 0, "the Wanderer (no jobs yet): %d", visit_visitor(&v));
    CHECK(!visit_update(&v, &g, 1000, 50), "one at a time");

    visit_dismiss(&v);
    CHECK(v.request < 0, "dismissed");
    CHECK(v.wait >= VISIT_WAIT_MIN + VISIT_DISMISS_EXTRA && v.wait <= VISIT_WAIT_MAX + VISIT_DISMISS_EXTRA,
          "dismiss waits longer: %f", v.wait);
    float w = v.wait;
    CHECK(!visit_update(&v, &g, 0, 3), "combinations bring it sooner");
    CHECK(v.wait == w - 3 * VISIT_COMBO_SECONDS, "3 combos: %f", v.wait);
}

static void test_jobs_and_open_requests(void)
{
    GameState g;
    VisitState v;
    v.rng = 99;
    visit_new(&v);
    ElementId jobs[] = { EL_FARMER };
    make_game(&g, jobs, 1, VISIT_MIN_DISCOVERIES);
    int farmer = visit_find_visitor("farmer"), sailor = visit_find_visitor("sailor");
    CHECK(visit_unlocked(&g, farmer) && !visit_unlocked(&g, sailor), "only discovered jobs visit");
    bool saw_farmer = false;
    for (int i = 0; i < 300; i++) {
        int r = arrive(&v, &g);
        if (r < 0)
            continue;
        CHECK(visit_request_open(&v, &g, r), "asked something open: %s", g_requests[r].id);
        CHECK(g_requests[r].visitor == 0 || g_requests[r].visitor == farmer, "only Wanderer or Farmer");
        saw_farmer |= g_requests[r].visitor == farmer;
        visit_dismiss(&v);
    }
    CHECK(saw_farmer, "the Farmer came");

    // Open = owned or one step away: the base elements make rain? (water + air -> ...)
    int dry = visit_find_request("farmer_dry");
    CHECK(visit_request_open(&v, &g, dry), "water answers 'dry fields'");
    int engine = visit_find_request("pilot_engine");
    CHECK(!visit_request_open(&v, &g, engine), "pilot can't come (and no engine)");
}

static void test_answers(void)
{
    GameState g;
    VisitState v;
    v.rng = 3;
    visit_new(&v);
    ElementId extra[] = { EL_FARMER, EL_RAIN, EL_STONE };
    make_game(&g, extra, 3, VISIT_MIN_DISCOVERIES);
    int farmer = visit_find_visitor("farmer");
    v.request = visit_find_request("farmer_dry");
    int aether = -1, before = g.aether;
    CHECK(visit_answer(&v, &g, EL_STONE, &aether) == VISIT_WRONG && aether == 0, "stone is wrong");
    CHECK(v.request >= 0, "still waiting after a wrong answer");
    CHECK(visit_payment(&v, &g, EL_WATER) == VISIT_PAY_MIN, "free water pays the minimum");
    CHECK(visit_payment(&v, &g, EL_STONE) == 0, "a wrong answer pays nothing");
    CHECK(visit_answer(&v, &g, EL_WATER, &aether) == VISIT_RIGHT && aether == VISIT_PAY_MIN, "water is right");
    CHECK(g.aether == before + VISIT_PAY_MIN && v.helped[farmer] == 1 && v.request < 0, "rewarded, helped, gone");
    CHECK(v.wait >= VISIT_WAIT_MIN && v.wait <= VISIT_WAIT_MAX, "clock restarted: %f", v.wait);

    v.request = visit_find_request("farmer_dry");
    int rain = game_element_cost(&g, EL_RAIN);  // 8: pays twice that
    CHECK(visit_answer(&v, &g, EL_RAIN, &aether) == VISIT_BEST && aether == rain * 2 && aether >= VISIT_PAY_BEST_MIN,
          "rain is best: %d", aether);
    CHECK(v.helped[farmer] == 2, "helped twice");

    v.request = visit_find_request("farmer_dry");
    CHECK(visit_answer(&v, &g, EL_CLOUD, &aether) == VISIT_WRONG, "an undiscovered answer can't be given");

    // A category request: anything alive, woven ones included
    v.request = visit_find_request("farmer_grow");
    CHECK(visit_answer(&v, &g, EL_FIRE, &aether) == VISIT_WRONG, "fire doesn't grow");
    ElementId pa = EL_FIRE, pb = ELEMENT_NONE;  // a pair that makes nothing
    for (ElementId e = 0; e < ELEMENT_COUNT && pb == ELEMENT_NONE; e++)
        if (element_combine(pa, e) == ELEMENT_NONE)
            pb = e;
    ElementId w = game_import(&g, pa, pb, "Glowmoss", "A moss that glows.", CAT_LIFE);
    CHECK(w != ELEMENT_NONE, "woven element");
    CHECK(visit_answer(&v, &g, w, &aether) == VISIT_RIGHT, "a woven Life element answers 'grows'");

    v.request = visit_find_request("wanderer_made");
    CHECK(visit_request_open(&v, &g, v.request), "'invented anything?' is open with a woven element");
    CHECK(visit_answer(&v, &g, EL_WATER, &aether) == VISIT_WRONG, "water isn't invented");
    CHECK(visit_answer(&v, &g, w, &aether) == VISIT_RIGHT, "the woven one is");
}

static void test_chains(void)
{
    GameState g;
    VisitState v;
    v.rng = 5;
    visit_new(&v);
    ElementId extra[] = { EL_SAILOR, EL_BOAT, EL_COMPASS, EL_LIGHTHOUSE };
    make_game(&g, extra, 4, VISIT_MIN_DISCOVERIES);
    int c = visit_find_chain("voyage");
    int s1 = g_chains[c].first, s2 = s1 + 1, s3 = s1 + 2;
    CHECK(visit_request_open(&v, &g, s1) && !visit_request_open(&v, &g, s2), "step 1 first");
    int aether;
    v.request = s1;
    CHECK(visit_answer(&v, &g, EL_BOAT, &aether) == VISIT_RIGHT && v.chain_done[c] == 1, "step 1 done");
    CHECK(!visit_request_open(&v, &g, s1) && visit_request_open(&v, &g, s2), "then step 2");
    v.request = s2;
    visit_answer(&v, &g, EL_COMPASS, &aether);
    v.request = s3;
    CHECK(visit_answer(&v, &g, EL_LIGHTHOUSE, &aether) == VISIT_BEST && visit_chain_done(&v, c), "voyage done");
    CHECK(strcmp(visit_thanks_line(&v, s3, VISIT_BEST), g_requests[s3].thanks) == 0, "its own thank-you");
    CHECK(!visit_request_open(&v, &g, s3), "a finished chain asks nothing more");

    // The sailor's storyline comes up, and never out of order
    visit_new(&v);
    int seen = 0;
    for (int i = 0; i < 400 && !visit_chain_done(&v, c); i++) {
        int r = arrive(&v, &g);
        if (r < 0)
            continue;
        if (g_requests[r].chain == c) {
            CHECK(g_requests[r].step == v.chain_done[c] + 1, "in order");
            ElementId give[] = { EL_BOAT, EL_COMPASS, EL_LIGHTHOUSE };
            visit_answer(&v, &g, give[g_requests[r].step - 1], &aether);
            seen++;
        } else {
            visit_dismiss(&v);
        }
    }
    CHECK(seen == 3 && visit_chain_done(&v, c), "storyline played out through visits (%d)", seen);
}

static void test_variety(void)
{
    GameState g;
    VisitState v;
    v.rng = 11;
    visit_new(&v);
    game_new(&g);  // everything discovered: every visitor can come
    for (ElementId e = 0; e < ELEMENT_COUNT; e++)
        game_discover(&g, e);
    int last = -1, repeats = 0, same_visitor = 0, prev_visitor = -1;
    for (int i = 0; i < 500; i++) {
        int r = arrive(&v, &g);
        if (r < 0)
            continue;
        repeats += r == last;
        same_visitor += g_requests[r].visitor == prev_visitor;
        last = r;
        prev_visitor = g_requests[r].visitor;
        visit_dismiss(&v);
    }
    CHECK(repeats == 0, "the same request twice in a row: %d", repeats);
    CHECK(same_visitor == 0, "the same visitor twice in a row: %d", same_visitor);
}

static void test_save(void)
{
    static SaveData a, b;
    memset(&a, 0, sizeof(a));
    ElementId extra[] = { EL_SAILOR, EL_FARMER };
    make_game(&a.game, extra, 2, VISIT_MIN_DISCOVERIES);
    ws_clear(&a.ws);
    hints_new(&a.hints);
    settings_default(&a.settings);
    a.settings.visitors = 0;
    palette_default(&a.palette, &a.game);
    a.visit.rng = 1;
    visit_new(&a.visit);
    a.visit.wait = 123;
    a.visit.request = visit_find_request("farmer_dry");
    a.visit.helped[visit_find_visitor("farmer")] = 4;
    a.visit.chain_done[visit_find_chain("voyage")] = 2;
    size_t n = save_serialize(&a, s_buf, sizeof(s_buf));
    CHECK(n > 0, "serialized");
    CHECK(strstr(s_buf, "visit=123,farmer_dry\n") != NULL, "visit line");
    CHECK(strstr(s_buf, "helped=farmer:4\n") != NULL, "helped line");
    CHECK(strstr(s_buf, "chains=voyage:2\n") != NULL, "chains line");
    CHECK(strstr(s_buf, "settings=60,80,0,1,0\n") != NULL, "settings with visitors off");
    CHECK(save_parse(s_buf, n, &b), "parsed");
    CHECK(b.visit.wait == 123 && b.visit.request == a.visit.request, "wait and request back");
    CHECK(b.visit.helped[visit_find_visitor("farmer")] == 4, "helped back");
    CHECK(b.visit.chain_done[visit_find_chain("voyage")] == 2, "chain back");
    CHECK(b.settings.visitors == 0, "setting back");

    // A request whose visitor can't come any more (an edited save) is dropped
    a.visit.request = visit_find_request("pilot_engine");
    n = save_serialize(&a, s_buf, sizeof(s_buf));
    CHECK(save_parse(s_buf, n, &b) && b.visit.request == -1, "pilot without a pilot: dropped");

    // An older save: no visit lines, four settings values
    const char* old_body = "AETHERIUM 1\ndiscovered=fire,water,earth,air\nsettings=60,80,0,1\n";
    char old[256];
    snprintf(old, sizeof(old), "%scrc=%08lx\n", old_body, (unsigned long)save_crc32(old_body, strlen(old_body)));
    CHECK(save_parse(old, strlen(old), &b), "old save parses");
    CHECK(b.settings.visitors == 1 && b.visit.request == -1 && b.visit.wait == VISIT_FIRST_WAIT,
          "visitors default on, as a new game");
}

int main(void)
{
    test_data();
    test_schedule();
    test_jobs_and_open_requests();
    test_answers();
    test_chains();
    test_variety();
    test_save();
    printf("%s: %d checks, %d failed (visitors)\n", s_failures ? "FAILED" : "OK", s_checks, s_failures);
    return s_failures ? 1 : 0;
}
