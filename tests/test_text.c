// Host tests for the game's longer texts and the tutorial:
//  - every Info topic and tutorial tip fits its box, wrapped exactly as gfx.c wraps the pixel font;
//  - every character in them is in the font;
//  - the tutorial shows its tips in order, each once, as the game reaches them.
#include <stdio.h>
#include <string.h>

#include "info_text.h"
#include "layout.h"
#include "market.h"
#include "places.h"
#include "battle.h"
#include "pxfont_glyphs.h"
#include "tutorial.h"

static int s_checks, s_failures;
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

// --- gfx.c's pixel-font wrap (1x: every size up to 16) -----------------------------------------
static int width_n(const char* s, const char* end)
{
    int total = 0;
    while (s < end && *s)
        total += FONT_PX_W[font_px_next(&s)] + 1;
    return total > 0 ? total - 1 : 0;
}

// Lines px_text_wrap draws for `str` at `width`; *widest gets the widest line.
static int wrap_lines(const char* str, int width, int* widest)
{
    int lines = 0;
    *widest = 0;
    const char* p = str;
    while (*p) {
        const char* line = p;
        const char* end = p;
        const char* q = p;
        while (*q && *q != '\n') {
            const char* word_end = q;
            while (*word_end && *word_end != ' ' && *word_end != '\n')
                word_end++;
            if (end != line && width_n(line, word_end) > width)
                break;
            end = word_end;
            q = word_end;
            while (*q == ' ')
                q++;
        }
        if (end == line)
            end = q;
        int w = width_n(line, end);
        if (w > *widest)
            *widest = w;
        lines++;
        p = end;
        while (*p == ' ')
            p++;
        if (*p == '\n')
            p++;
    }
    return lines;
}

// True if every character of s is in the pixel font (a '?' is only allowed as itself).
static bool all_in_font(const char* s)
{
    while (*s) {
        if (*s == '\n') {  // a line break, not drawn
            s++;
            continue;
        }
        bool question = *s == '?';
        if (font_px_next(&s) == '?' - 32 && !question)
            return false;
    }
    return true;
}

static void test_info_fits(void)
{
    for (int t = 0; t < INFO_TABS; t++) {
        const InfoTab* tab = &g_info_tabs[t];
        CHECK(tab->name && tab->count > 0 && tab->count <= INFO_TOPICS_MAX, "tab %d", t);
        CHECK(all_in_font(tab->name), "tab name %s", tab->name);
        CHECK(width_n(tab->name, tab->name + strlen(tab->name)) <= INFO_TAB_W - 4, "tab name %s too wide",
              tab->name);
        for (int i = 0; i < tab->count; i++) {
            const InfoTopic* tp = &tab->topics[i];
            CHECK(tp->title && tp->text, "%s topic %d", tab->name, i);
            if (!tp->title || !tp->text)
                continue;
            int widest;
            int lines = wrap_lines(tp->text, INFO_TEXT_W, &widest);
            CHECK(lines <= INFO_TEXT_LINES, "%s / %s: %d lines", tab->name, tp->title, lines);
            CHECK(widest <= INFO_TEXT_W, "%s / %s: a word too long", tab->name, tp->title);
            CHECK(all_in_font(tp->title) && all_in_font(tp->text), "%s / %s: character not in the font",
                  tab->name, tp->title);
            CHECK(2 * width_n(tp->title, tp->title + strlen(tp->title)) <= INFO_TITLE_W, "%s: title too long at 2x",
                  tp->title);
        }
        for (int i = tab->count; i < INFO_TOPICS_MAX; i++)
            CHECK(!tab->topics[i].title, "%s: topics past its count", tab->name);
    }
}

static void test_tips_fit(void)
{
    for (int i = 0; i < TIP_COUNT; i++) {
        const TipInfo* tip = &g_tips[i];
        CHECK(tip->title && tip->text, "tip %d has text", i);
        if (!tip->title || !tip->text)
            continue;
        int widest;
        int w = tip->action ? TIP_NOTE_W : TIP_TEXT_W, max = tip->action ? TIP_NOTE_LINES : TIP_TEXT_LINES;
        int lines = wrap_lines(tip->text, w, &widest);
        CHECK(lines <= max, "tip %s: %d lines", tip->title, lines);
        CHECK(all_in_font(tip->title) && all_in_font(tip->text), "tip %s: character not in the font", tip->title);
    }
}

// --- tutorial order -----------------------------------------------------------------------------
static TipId next(TutorialState* t, TutorialFacts* f)
{
    return tutorial_next(t, f);
}

// Shows the current tip and dismisses it (as "Got it", or the action being done).
static TipId show_and_close(TutorialState* t, TutorialFacts* f)
{
    TipId tip = next(t, f);
    if (tip != TIP_NONE && !g_tips[tip].action)
        tutorial_mark(t, tip);
    return tip;
}

static void test_tutorial_order(void)
{
    TutorialState t;
    tutorial_new(&t);
    TutorialFacts f = { .discoveries = TUTORIAL_START_COUNT };

    CHECK(next(&t, &f) == TIP_PLACE, "a new game opens on placing");
    f.ws_items = 1;
    CHECK(next(&t, &f) == TIP_COMBINE && tutorial_seen(&t, TIP_PLACE), "placing finishes it; then combine");
    f.fizzles = 1;  // a miss while learning: the fizzle tip waits for the combine step
    CHECK(next(&t, &f) == TIP_COMBINE, "combine still showing");
    f.discoveries++;
    f.ws_items = 1;
    CHECK(show_and_close(&t, &f) == TIP_AETHER && tutorial_seen(&t, TIP_COMBINE), "aether on the first discovery");
    CHECK(show_and_close(&t, &f) == TIP_FIZZLE, "then the fizzle");
    CHECK(next(&t, &f) == TIP_NONE, "quiet for now");

    f.discoveries = TUTORIAL_PALETTE_COUNT;
    CHECK(show_and_close(&t, &f) == TIP_PALETTE, "palette when the toolbar spills");
    f.ws_items = TUTORIAL_CLEAR_ITEMS;
    CHECK(show_and_close(&t, &f) == TIP_CLEAR, "clear when the workspace fills");
    f.discoveries = 9;
    CHECK(next(&t, &f) == TIP_NONE, "nothing more for a while");
    f.places = 2;  // ten discoveries open the Mystic's Shack
    CHECK(show_and_close(&t, &f) == TIP_MAP, "the map tip when a second place opens");
    f.visitor_here = true;
    CHECK(show_and_close(&t, &f) == TIP_VISITOR, "visitor");
    CHECK(next(&t, &f) == TIP_NONE, "quiet until the Pool");
    f.places = 3;
    f.pool_open = true;
    CHECK(show_and_close(&t, &f) == TIP_POOL, "the Pool's own tip");
    CHECK(next(&t, &f) == TIP_NONE, "all done");
    for (int i = 0; i < TIP_COUNT; i++)
        CHECK(tutorial_seen(&t, (TipId)i), "tip %d seen", i);
}

// The Pool opened first (a woven element before ten discoveries): both the map and Pool tips.
static void test_tutorial_pool_first(void)
{
    TutorialState t;
    tutorial_new(&t);
    tutorial_loaded(&t, 8);
    TutorialFacts f = { .discoveries = 8, .places = 2, .pool_open = true };
    tutorial_mark(&t, TIP_AETHER);
    tutorial_mark(&t, TIP_PALETTE);
    CHECK(show_and_close(&t, &f) == TIP_MAP, "the map first");
    CHECK(show_and_close(&t, &f) == TIP_POOL, "then the Pool");
}

// Each tip keeps its bit in the save, so saves from before tips were removed still read right.
static void test_tutorial_save_bits(void)
{
    for (int i = 0; i < TIP_COUNT; i++) {
        CHECK(g_tips[i].bit < 32 && g_tips[i].bit != SCENE_GHOST, "tip %d: bit %d", i, g_tips[i].bit);
        for (int j = i + 1; j < TIP_COUNT; j++)
            CHECK(g_tips[i].bit != g_tips[j].bit, "tips %d and %d share bit %d", i, j, g_tips[i].bit);
    }
    TutorialState t = { .seen = 0x1000 };  // an older save: only the map tip seen
    CHECK(tutorial_seen(&t, TIP_MAP), "the map tip");
    for (int i = 0; i < TIP_COUNT; i++)
        CHECK(i == TIP_MAP || !tutorial_seen(&t, (TipId)i), "tip %d not seen", i);
    t.seen = 0xfff;  // everything up to the map tip, in the old numbering
    CHECK(tutorial_seen(&t, TIP_VISITOR) && tutorial_seen(&t, TIP_CLEAR) && !tutorial_seen(&t, TIP_MAP) &&
              !tutorial_seen(&t, TIP_POOL), "old bits keep their tips");
    t.seen = 0;
    CHECK(!tutorial_scene_seen(&t, SCENE_GHOST), "Corvin not met");
    tutorial_scene_mark(&t, SCENE_GHOST);
    CHECK(tutorial_scene_seen(&t, SCENE_GHOST) && t.seen == 1u << SCENE_GHOST, "met: its own bit");
    for (int i = 0; i < TIP_COUNT; i++)
        CHECK(!tutorial_seen(&t, (TipId)i), "tip %d untouched", i);
}

// Corvin's welcome on the Battlefield: each page fits the dialog, and he says who he is.
static void test_ghost_fits(void)
{
    int widest;
    CHECK(all_in_font(GHOST_NAME) && width_n(GHOST_NAME, GHOST_NAME + strlen(GHOST_NAME)) <= GHOST_TEXT_W,
          "the ghost's name");
    for (int i = 0; i < GHOST_PAGES; i++) {
        const char* s = g_ghost_lines[i];
        CHECK(s && all_in_font(s), "page %d: character not in the font", i);
        CHECK(wrap_lines(s, GHOST_TEXT_W, &widest) <= GHOST_TEXT_LINES, "page %d: %d lines", i,
              wrap_lines(s, GHOST_TEXT_W, &widest));
    }
    CHECK(strstr(g_ghost_lines[0], "predecessor"), "he introduces himself");
}

static void test_tutorial_new_game_quick_player(void)
{
    // Someone who places and combines before reading on: the action tips close themselves.
    TutorialState t;
    tutorial_new(&t);
    TutorialFacts f = { .discoveries = TUTORIAL_START_COUNT };
    CHECK(next(&t, &f) == TIP_PLACE, "place");
    f.discoveries++;
    f.ws_items = 2;
    CHECK(next(&t, &f) == TIP_AETHER, "skips straight to the discovery's tip");
    CHECK(tutorial_seen(&t, TIP_PLACE) && tutorial_seen(&t, TIP_COMBINE), "both steps count as done");
    tutorial_loaded(&t, TUTORIAL_START_COUNT);  // a fresh save stays as it was
    CHECK(!tutorial_seen(&t, TIP_AETHER), "nothing else marked");
}

static void test_tutorial_loaded_mid_game(void)
{
    TutorialState t;
    tutorial_new(&t);
    tutorial_loaded(&t, TUTORIAL_START_COUNT + 1);
    CHECK(tutorial_seen(&t, TIP_PLACE) && tutorial_seen(&t, TIP_COMBINE) && !tutorial_seen(&t, TIP_AETHER),
          "loaded mid-game skips the opening");
    TutorialFacts f = { .discoveries = TUTORIAL_START_COUNT + 1, .fizzles = 1 };
    CHECK(show_and_close(&t, &f) == TIP_AETHER, "aether");
    CHECK(show_and_close(&t, &f) == TIP_FIZZLE, "first miss");
}

static void test_keeper_fits(void)
{
    for (int i = 0; i < KEEPER_COUNT; i++) {
        const char* s = g_keeper_lines[i];
        int widest;
        CHECK(s && all_in_font(s), "keeper line %d", i);
        if (!s)
            continue;
        CHECK(wrap_lines(s, KEEPER_TEXT_W, &widest) <= KEEPER_TEXT_LINES, "keeper line %d: %d lines", i,
              wrap_lines(s, KEEPER_TEXT_W, &widest));
    }
    // his words name the payout and the refresh's price
    CHECK(MARKET_PAYOUT == 5 && strstr(g_keeper_lines[KEEPER_RULES], "5x"), "payout in his words");
    CHECK(MARKET_REFRESH_COST == 100 && strstr(g_keeper_lines[KEEPER_RULES], "100 Aether") &&
              strstr(g_keeper_lines[KEEPER_ASK], "100 Aether"), "refresh price in his words");
}

// The reveal's dialog: its one line fits across it
static void test_reveal_fits(void)
{
    int widest;
    CHECK(all_in_font(PLACE_REVEAL_TEXT), "reveal text: character not in the font");
    CHECK(wrap_lines(PLACE_REVEAL_TEXT, PLACE_REVEAL_TEXT_W, &widest) == 1, "reveal text: more than one line (%d px)",
          widest);
}

static void test_places_fit(void)
{
    for (int p = 0; p < PLACE_COUNT; p++) {
        const PlaceInfo* pi = &g_places[p];
        int widest;
        CHECK(all_in_font(pi->name) && all_in_font(pi->desc) && all_in_font(pi->quote) && all_in_font(pi->unlock),
              "%s: character not in the font", pi->name);
        CHECK(wrap_lines(pi->desc, PLACE_TEXT_W, &widest) <= PLACE_DESC_LINES, "%s: description too long", pi->name);
        CHECK(wrap_lines(pi->unlock, PLACE_TEXT_W, &widest) <= PLACE_DESC_LINES, "%s: unlock text too long", pi->name);
        CHECK(wrap_lines(pi->quote, PLACE_TEXT_W, &widest) <= PLACE_QUOTE_LINES, "%s: quote too long", pi->name);
        // the name at 16 px (1x) beside "You are here" / the padlock; on the map, its label (the
        // name plus 5 px each side, centred on name_x) stays on the screen
        int w = width_n(pi->name, pi->name + strlen(pi->name));
        CHECK(w <= PLACE_TEXT_W - 100, "%s: name too wide", pi->name);
        CHECK(pi->name_x - (w + 10) / 2 >= 2 && pi->name_x + (w + 10) / 2 <= BOTTOM_W - 2,
              "%s: map label (%d px) off the screen", pi->name, w + 10);
    }
}

// The Battlefield's creatures: the name beside the hit points, the lore as one arrives, and the
// "Weak to" / "Resists" rows (every type found: label and chips, 10 px padding and 3 px gaps)
// staying clear of the hit point numbers on the left.
static void test_creatures_fit(void)
{
    for (int c = 0; c < CREATURE_COUNT; c++) {
        const CreatureInfo* ci = &g_creatures[c];
        int widest;
        CHECK(all_in_font(ci->name) && all_in_font(ci->lore), "%s: character not in the font", ci->name);
        CHECK(width_n(ci->name, ci->name + strlen(ci->name)) <= CREATURE_NAME_W, "%s: name too wide", ci->name);
        CHECK(wrap_lines(ci->lore, CREATURE_LORE_W, &widest) <= CREATURE_LORE_LINES, "%s: lore too long", ci->name);
        uint32_t rows[2] = { ci->weak, ci->resist };
        const char* labels[2] = { "Weak to", "Resists" };
        for (int r = 0; r < 2; r++) {
            int w = width_n(labels[r], labels[r] + strlen(labels[r])) + 2;
            for (int t = 0; t < TRAIT_COUNT; t++)
                if (rows[r] & (1u << t))
                    w += width_n(g_traits[t].name, g_traits[t].name + strlen(g_traits[t].name)) + 10 + 3;
            CHECK(w <= 150, "%s: %s row %d px", ci->name, labels[r], w);
        }
    }
}

int main(void)
{
    test_info_fits();
    test_tips_fit();
    test_places_fit();
    test_reveal_fits();
    test_creatures_fit();
    test_ghost_fits();
    test_keeper_fits();
    test_tutorial_order();
    test_tutorial_pool_first();
    test_tutorial_save_bits();
    test_tutorial_new_game_quick_player();
    test_tutorial_loaded_mid_game();
    printf("%s: %d checks, %d failed (text + tutorial)\n", s_failures ? "FAILED" : "OK", s_checks, s_failures);
    return s_failures ? 1 : 0;
}
