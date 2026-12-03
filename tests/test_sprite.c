// Host-side unit tests for the weaving editor's drawing operations (sprite.c).
#include <stdio.h>
#include <string.h>

#include "sprite.h"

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

static SpriteCanvas s_c;

static int count(const uint32_t* px, uint32_t color)
{
    int n = 0;
    for (int i = 0; i < SPRITE_PIXELS; i++)
        n += px[i] == color;
    return n;
}

static void test_plot_and_line(void)
{
    const uint32_t red = g_sprite_swatches[9];
    sprite_reset(&s_c);
    CHECK(sprite_blank(s_c.px), "starts blank");
    sprite_plot(s_c.px, 5, 5, 1, red);
    CHECK(count(s_c.px, red) == 1 && sprite_get(s_c.px, 5, 5) == red, "1 px");
    sprite_plot(s_c.px, 10, 10, 2, red);
    CHECK(count(s_c.px, red) == 5 && sprite_get(s_c.px, 11, 11) == red, "2x2 from the top-left");
    sprite_plot(s_c.px, 20, 20, 3, red);
    CHECK(count(s_c.px, red) == 14 && sprite_get(s_c.px, 19, 19) == red && sprite_get(s_c.px, 21, 21) == red,
          "3x3 centred");
    sprite_plot(s_c.px, 0, 0, 3, red);  // clipped at the corner
    CHECK(count(s_c.px, red) == 18, "clipped: %d", count(s_c.px, red));
    sprite_plot(s_c.px, 40, -3, 1, red);
    CHECK(count(s_c.px, red) == 18, "outside ignored");
    CHECK(sprite_get(s_c.px, -1, 0) == 0 && sprite_get(s_c.px, 32, 0) == 0, "get outside");
    CHECK(!sprite_blank(s_c.px), "not blank");

    sprite_reset(&s_c);
    sprite_line(s_c.px, 0, 0, 31, 0, 1, red);
    CHECK(count(s_c.px, red) == 32, "horizontal line");
    sprite_reset(&s_c);
    sprite_line(s_c.px, 3, 3, 10, 10, 1, red);
    CHECK(count(s_c.px, red) == 8 && sprite_get(s_c.px, 7, 7) == red, "diagonal line");
    sprite_reset(&s_c);
    sprite_line(s_c.px, 10, 4, 2, 7, 1, red);  // backwards and shallow: no gaps
    CHECK(count(s_c.px, red) == 9 && sprite_get(s_c.px, 10, 4) == red && sprite_get(s_c.px, 2, 7) == red,
          "shallow line %d", count(s_c.px, red));
}

static void test_fill(void)
{
    const uint32_t blue = g_sprite_swatches[22], ink = g_sprite_swatches[0];
    sprite_reset(&s_c);
    CHECK(sprite_fill(s_c.px, 0, 0, blue), "fill the empty canvas");
    CHECK(count(s_c.px, blue) == SPRITE_PIXELS, "all filled");
    CHECK(!sprite_fill(s_c.px, 4, 4, blue), "same colour: no change");
    CHECK(!sprite_fill(s_c.px, -1, 4, ink), "outside: no change");

    sprite_reset(&s_c);
    for (int i = 0; i < 10; i++) {  // a closed 10x10 box
        sprite_plot(s_c.px, 5 + i, 5, 1, ink);
        sprite_plot(s_c.px, 5 + i, 14, 1, ink);
        sprite_plot(s_c.px, 5, 5 + i, 1, ink);
        sprite_plot(s_c.px, 14, 5 + i, 1, ink);
    }
    sprite_fill(s_c.px, 9, 9, blue);
    CHECK(count(s_c.px, blue) == 64, "inside only: %d", count(s_c.px, blue));
    sprite_fill(s_c.px, 0, 0, blue);
    CHECK(count(s_c.px, blue) == SPRITE_PIXELS - 36, "then the outside");
    sprite_plot(s_c.px, 5, 5, 1, blue);  // a corner gap doesn't leak (4-connected)
    sprite_fill(s_c.px, 9, 9, ink);
    CHECK(count(s_c.px, ink) == 35 + 64, "diagonal gap doesn't leak: %d", count(s_c.px, ink));
}

static void test_history(void)
{
    const uint32_t red = g_sprite_swatches[9], green = g_sprite_swatches[17];
    sprite_reset(&s_c);
    CHECK(!sprite_undo(&s_c) && !sprite_redo(&s_c), "nothing to undo");
    sprite_checkpoint(&s_c);
    sprite_plot(s_c.px, 1, 1, 1, red);
    sprite_checkpoint(&s_c);
    sprite_plot(s_c.px, 2, 2, 1, green);
    CHECK(sprite_undo(&s_c) && sprite_get(s_c.px, 2, 2) == 0 && sprite_get(s_c.px, 1, 1) == red, "undo one");
    CHECK(sprite_undo(&s_c) && sprite_blank(s_c.px), "undo two");
    CHECK(!sprite_undo(&s_c), "no more");
    CHECK(sprite_redo(&s_c) && sprite_get(s_c.px, 1, 1) == red, "redo");
    sprite_checkpoint(&s_c);  // a new change drops the redo steps
    sprite_plot(s_c.px, 3, 3, 1, red);
    CHECK(!sprite_redo(&s_c), "redo cleared");

    sprite_reset(&s_c);
    for (int i = 0; i < SPRITE_HISTORY + 5; i++) {
        sprite_checkpoint(&s_c);
        sprite_plot(s_c.px, i, 0, 1, red);
    }
    int undone = 0;
    while (sprite_undo(&s_c))
        undone++;
    CHECK(undone == SPRITE_HISTORY, "history capped: %d", undone);
    CHECK(count(s_c.px, red) == 5, "oldest steps dropped: %d", count(s_c.px, red));
}

static void test_placeholder(void)
{
    uint32_t px[SPRITE_PIXELS];
    sprite_placeholder(px, 3);
    CHECK(!sprite_blank(px), "placeholder drawn");
    CHECK(sprite_get(px, 0, 0) == 0 && sprite_get(px, 16, 16) != 0, "a centred gem");
    for (int i = 0; i < SPRITE_SWATCHES; i++)
        CHECK((g_sprite_swatches[i] & 0xFF) == 0xFF, "swatch %d opaque", i);
}

int main(void)
{
    test_plot_and_line();
    test_fill();
    test_history();
    test_placeholder();
    printf("%s: %d checks, %d failed (sprite)\n", s_failures ? "FAILED" : "OK", s_checks, s_failures);
    return s_failures ? 1 : 0;
}
