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
    v.request = -1;
    GameState g0;
    game_new(&g0);
    for (int t = 0; t < TRAIT_COUNT; t++) {  // every near-miss line fits too
        char line[VISIT_LINE_MAX];
        int n = snprintf(line, sizeof(line), "Close, but %s.", g_traits[t].missing);
        CHECK(n < (int)sizeof(line) && wrap_lines(line, VISIT_BUBBLE_TEXT_W) <= 2, "near miss for %s",
              g_traits[t].id);
    }
    for (int i = 0; i < 200; i++) {  // the general lines too
        CHECK(wrap_lines(visit_thanks_line(&v, -1, VISIT_RIGHT), VISIT_BUBBLE_TEXT_W) <= 2, "thanks");
        CHECK(wrap_lines(visit_thanks_line(&v, -1, VISIT_BEST), VISIT_BUBBLE_TEXT_W) <= 2, "best");
        CHECK(wrap_lines(visit_wrong_line(&v, &g0, EL_FIRE), VISIT_BUBBLE_TEXT_W) <= 2, "wrong");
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
    int rain = game_element_cost(&g, EL_RAIN);  // 8: pays five times that
    CHECK(visit_answer(&v, &g, EL_RAIN, &aether) == VISIT_BEST && aether == rain * 5 && aether >= VISIT_PAY_BEST_MIN,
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

// Hidden types: the data, answers by type, near misses, and woven elements' chosen types.
static void test_traits(void)
{
    for (int t = 0; t < TRAIT_COUNT; t++) {
        int n = 0;
        for (ElementId e = 0; e < ELEMENT_COUNT; e++)
            n += (g_elements[e].traits >> t) & 1;
        CHECK(n >= 5, "type %s has only %d elements", g_traits[t].id, n);
        CHECK(trait_find(g_traits[t].id) == t, "trait_find %s", g_traits[t].id);
    }
    CHECK(trait_find("nope") == -1, "unknown type");
    CHECK(g_elements[EL_STEW].traits & (1u << TRAIT_FOOD), "stew is food");
    for (int r = 0; r < REQUEST_COUNT; r++) {  // every type answer has a built-in element, and the best is right
        const RequestInfo* q = &g_requests[r];
        for (int i = 0; i < q->count; i++) {
            uint16_t a = g_request_answers[q->first + i];
            if (a == VISITOR_ANSWER_WOVEN || (a & VISITOR_ANSWER_CAT) || !(a & VISITOR_ANSWER_TRAITS))
                continue;
            uint32_t m = g_request_traits[a & 0x3FFF];
            int n = 0;
            for (ElementId e = 0; e < ELEMENT_COUNT; e++)
                n += (g_elements[e].traits & m) == m;
            CHECK(m && n > 0, "%s: no element has all its types", q->id);
        }
        if (q->best != ELEMENT_NONE) {
            GameState gb;
            game_new(&gb);
            game_discover(&gb, q->best);
            CHECK(visit_accepts(&gb, r, q->best), "%s: its best answer is accepted", q->id);
        }
    }

    GameState g;
    VisitState v;
    v.rng = 5;
    visit_new(&v);
    ElementId extra[] = { EL_BREAD, EL_APPLE, EL_STEW, EL_STONE, EL_CAMPFIRE };
    make_game(&g, extra, 5, VISIT_MIN_DISCOVERIES);
    int aether;
    v.request = visit_find_request("wanderer_hungry");  // #food
    CHECK(visit_request_open(&v, &g, v.request), "open: bread is food");
    CHECK(visit_payment(&v, &g, EL_BREAD) == game_element_cost(&g, EL_BREAD) * 2, "a right answer pays twice its price");
    CHECK(visit_answer(&v, &g, EL_STONE, &aether) == VISIT_WRONG, "stone isn't food");
    CHECK(visit_near_miss(&g, v.request, EL_STONE) == -1, "and no near miss on a one-type request");
    CHECK(visit_answer(&v, &g, EL_BREAD, &aether) == VISIT_RIGHT, "bread is food");

    v.request = visit_find_request("wanderer_warm_meal");  // #hot+#food, best stew
    CHECK(v.request >= 0 && visit_request_open(&v, &g, v.request), "warm meal open");
    CHECK(visit_near_miss(&g, v.request, EL_CAMPFIRE) == TRAIT_FOOD, "campfire: hot, but not food");
    CHECK(visit_near_miss(&g, v.request, EL_APPLE) == TRAIT_HOT, "apple: food, but not hot");
    CHECK(visit_near_miss(&g, v.request, EL_STONE) == -1, "stone: neither");
    CHECK(strcmp(visit_wrong_line(&v, &g, EL_CAMPFIRE), "Close, but I can't eat it.") == 0, "the near-miss line");
    CHECK(visit_answer(&v, &g, EL_APPLE, &aether) == VISIT_WRONG, "apple is wrong");
    int stew = game_element_cost(&g, EL_STEW);
    CHECK(visit_answer(&v, &g, EL_STEW, &aether) == VISIT_BEST && aether == stew * 5, "stew is best: %d", aether);

    // A woven element answers by the types its weaver chose
    ElementId pa = EL_FIRE, pb = ELEMENT_NONE;
    for (ElementId e = 0; e < ELEMENT_COUNT && pb == ELEMENT_NONE; e++)
        if (element_combine(pa, e) == ELEMENT_NONE)
            pb = e;
    ElementId w = game_import(&g, pa, pb, "Ember Pie", "Still glowing.", CAT_PEOPLE);
    CHECK(game_element_traits(&g, w) == 0, "a new woven element has no types");
    v.request = visit_find_request("wanderer_warm_meal");
    CHECK(visit_answer(&v, &g, w, &aether) == VISIT_WRONG, "until it is given some");
    game_set_woven_traits(&g, w, (1u << TRAIT_HOT) | (1u << TRAIT_FOOD) | 0x80000000u);
    CHECK(game_element_traits(&g, w) == ((1u << TRAIT_HOT) | (1u << TRAIT_FOOD)), "types set (unknown bits dropped)");
    CHECK(visit_answer(&v, &g, w, &aether) == VISIT_RIGHT, "a hot, edible woven element is a warm meal");

    GameState g2;  // only a woven element can answer: still open
    make_game(&g2, NULL, 0, VISIT_MIN_DISCOVERIES);
    ElementId w2 = game_import(&g2, pa, pb, "Ember Pie", "Still glowing.", CAT_PEOPLE);
    int warm = visit_find_request("wanderer_warm_meal");
    CHECK(!visit_request_open(&v, &g2, warm), "no warm meal in sight");
    game_set_woven_traits(&g2, w2, (1u << TRAIT_HOT) | (1u << TRAIT_FOOD));
    CHECK(visit_request_open(&v, &g2, warm), "a woven element's types open requests");
}

// Does the player own something that answers request r?
static bool owns_answer(const GameState* g, int r)
{
    for (ElementId e = 0; e < ELEMENT_COUNT; e++)
        if (game_has(g, e) && visit_accepts(g, r, e))
            return true;
    for (int i = 0; i < g->woven_count; i++)
        if (visit_accepts(g, r, woven_id(i)))
            return true;
    return false;
}

// The Wanderer only asks for something the player has already discovered, at every stage of
// a game (grown by combining what's known, as a player would); others may ask one step ahead.
static void test_wanderer_owned(void)
{
    int wanderer = visit_find_visitor("wanderer");
    CHECK(wanderer >= 0 && g_visitors[wanderer].job == ELEMENT_NONE, "the Wanderer has no job");
    for (int seed = 1; seed <= 12; seed++) {
        GameState g;
        game_new(&g);
        VisitState v;
        v.rng = (uint32_t)seed * 2654435761u;
        visit_new(&v);
        uint32_t rng = (uint32_t)seed;
        int asked = 0;
        for (int step = 0; step < 4000 && g.count < ELEMENT_COUNT; step++) {
            rng = rng * 1103515245u + 12345u;  // combine two known elements
            ElementId a = g.order[(rng >> 8) % g.count];
            rng = rng * 1103515245u + 12345u;
            ElementId b = g.order[(rng >> 8) % g.count];
            ElementId out;
            game_combine(&g, a, b, &out);
            if (g.count < VISIT_MIN_DISCOVERIES || step % 25)
                continue;
            for (int r = 0; r < REQUEST_COUNT; r++) {  // every request the Wanderer could ask now
                if (g_requests[r].visitor != wanderer || !visit_request_open(&v, &g, r))
                    continue;
                asked++;
                CHECK(owns_answer(&g, r), "seed %d, %d found: the Wanderer asks %s with no answer owned", seed,
                      g.count, g_requests[r].id);
            }
            v.request = -1;
            v.wait = 0;
            if (visit_update(&v, &g, 0.1f, 0) && g_requests[v.request].visitor == wanderer)
                CHECK(owns_answer(&g, v.request), "chosen: %s", g_requests[v.request].id);
        }
        CHECK(asked > 0, "seed %d: the Wanderer had something to ask", seed);
    }

    // At the very start (the base four and earth filler) they still have something to ask
    GameState g;
    make_game(&g, NULL, 0, VISIT_MIN_DISCOVERIES);
    VisitState v;
    v.rng = 4;
    visit_new(&v);
    int n = 0;
    for (int r = 0; r < REQUEST_COUNT; r++)
        if (g_requests[r].visitor == wanderer && visit_request_open(&v, &g, r)) {
            n++;
            CHECK(owns_answer(&g, r), "start: %s", g_requests[r].id);
        }
    CHECK(n >= 2, "the Wanderer has %d requests open at the start", n);

    // One step away is not enough for the Wanderer, but is for others
    game_new(&g);
    int thirst = visit_find_request("wanderer_thirst");  // #drink: Water is one
    CHECK(visit_request_open(&v, &g, thirst), "water is owned from the start");
    int hungry = visit_find_request("wanderer_hungry");  // #food: nothing at the start
    CHECK(!visit_request_open(&v, &g, hungry), "no food yet");
    ElementId food = ELEMENT_NONE;  // a food made straight from what's owned
    for (ElementId e = 0; e < ELEMENT_COUNT && food == ELEMENT_NONE; e++) {
        int cursor = 0;
        ElementId x, y;
        if (g_elements[e].traits & (1u << TRAIT_FOOD))
            while (element_next_recipe_for(e, &cursor, &x, &y))
                if (game_has(&g, x) && game_has(&g, y) && !game_has(&g, e))
                    food = e;
    }
    if (food == ELEMENT_NONE) {  // none one step from the base four: discover an ingredient pair
        for (ElementId e = 0; e < ELEMENT_COUNT && food == ELEMENT_NONE; e++) {
            int cursor = 0;
            ElementId x, y;
            if ((g_elements[e].traits & (1u << TRAIT_FOOD)) && element_next_recipe_for(e, &cursor, &x, &y)) {
                game_discover(&g, x);
                game_discover(&g, y);
                food = e;
            }
        }
    }
    CHECK(food != ELEMENT_NONE && !game_has(&g, food), "a food one step away");
    CHECK(!visit_request_open(&v, &g, hungry), "one step away doesn't count for the Wanderer");
    game_discover(&g, food);
    CHECK(visit_request_open(&v, &g, hungry), "discovered: now they ask");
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
    market_new(&a.market);
    a.visit.wait = 123;
    a.visit.request = visit_find_request("farmer_dry");
    a.visit.helped[visit_find_visitor("farmer")] = 4;
    a.visit.chain_done[visit_find_chain("voyage")] = 2;
    size_t n = save_serialize(&a, s_buf, sizeof(s_buf));
    CHECK(n > 0, "serialized");
    CHECK(strstr(s_buf, "visit=123,farmer_dry\n") != NULL, "visit line");
    CHECK(strstr(s_buf, "helped=farmer:4\n") != NULL, "helped line");
    CHECK(strstr(s_buf, "chains=voyage:2\n") != NULL, "chains line");
    CHECK(strstr(s_buf, "settings=60,80,0,1,0,0\n") != NULL, "settings with visitors off");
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
    test_traits();
    test_wanderer_owned();
    test_chains();
    test_variety();
    test_save();
    printf("%s: %d checks, %d failed (visitors)\n", s_failures ? "FAILED" : "OK", s_checks, s_failures);
    return s_failures ? 1 : 0;
}
