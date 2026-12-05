// Host-side unit tests for Share Elements: the element code (share.c), importing, and the
// whole path through a QR code and back (share_qr.c with qrcodegen and quirc).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "share.h"
#include "share_qr.h"
#include "sprite.h"
#include "pxfont_glyphs.h"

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

static GameState s_g, s_h;
static uint8_t s_code[SHARE_MAX_BYTES];
static SharedElement s_se;

// Two built-in elements (not base ones) that make nothing together.
static void free_pair(ElementId* a, ElementId* b, int skip)
{
    for (ElementId i = BASE_ELEMENT_COUNT; i < ELEMENT_COUNT; i++)
        for (ElementId j = i; j < ELEMENT_COUNT; j++)
            if (element_combine(i, j) == ELEMENT_NONE && skip-- == 0) {
                *a = i;
                *b = j;
                return;
            }
}

// A sprite with a few colours, clear corners and some detail.
static void sample_sprite(uint32_t* px)
{
    memset(px, 0, SPRITE_PIXELS * sizeof(uint32_t));
    for (int y = 4; y < 28; y++)
        for (int x = 4; x < 28; x++)
            px[y * SPRITE_SIZE + x] = g_sprite_swatches[(x / 6 + y / 5) % 5];
    px[16 * SPRITE_SIZE + 16] = g_sprite_swatches[20];
}

// A sprite using every swatch plus clear, scattered: the largest code the editor can make.
static void busy_sprite(uint32_t* px)
{
    unsigned seed = 7;
    for (int i = 0; i < SPRITE_PIXELS; i++) {
        seed = seed * 1103515245u + 12345u;
        int k = (int)(seed >> 16) % (SPRITE_SWATCHES + 1);
        px[i] = k == SPRITE_SWATCHES ? 0 : g_sprite_swatches[k];
    }
}

// A game with one woven element made from two built-in elements.
static int weave_one(GameState* g, const char* name, int skip)
{
    ElementId a, b;
    free_pair(&a, &b, skip);
    game_discover(g, a);
    game_discover(g, b);
    game_add_aether(g, AETHER_WEAVE_COST);
    ElementId e = game_weave(g, a, b, name, "Shared between friends.", 2);
    game_set_woven_by(g, e, "Sam");
    game_set_woven_traits(g, e, (1u << TRAIT_HOT) | (1u << TRAIT_WEARABLE));
    return e == ELEMENT_NONE ? -1 : woven_index(e);
}

static void test_round_trip(void)
{
    static uint32_t px[SPRITE_PIXELS];
    game_new(&s_g);
    int i = weave_one(&s_g, "Glimmer", 0);
    CHECK(i == 0, "woven");
    CHECK(share_can_send(&s_g, i), "first generation");
    sample_sprite(px);
    size_t len;
    CHECK(share_pack(&s_g, i, px, s_code, sizeof(s_code), &len) == SHARE_PACK_OK, "packed");
    CHECK(len > 20 && len < 400, "compact: %zu bytes", len);
    CHECK(share_unpack(s_code, len, &s_se) == SHARE_READ_OK, "read back");
    CHECK(s_se.a == s_g.woven[i].a && s_se.b == s_g.woven[i].b, "pair");
    CHECK(s_se.category == 2, "category");
    CHECK(strcmp(s_se.name, "Glimmer") == 0 && strcmp(s_se.desc, "Shared between friends.") == 0, "text");
    CHECK(strcmp(s_se.by, "Sam") == 0, "creator: %s", s_se.by);
    CHECK(s_se.traits == ((1u << TRAIT_HOT) | (1u << TRAIT_WEARABLE)), "types: %lx", (unsigned long)s_se.traits);
    CHECK(memcmp(s_se.px, px, sizeof(px)) == 0, "sprite");
    CHECK(s_code[4] == 3, "version 3");

    // A busy sprite still fits a QR code, bit-packed
    busy_sprite(px);
    CHECK(share_pack(&s_g, i, px, s_code, sizeof(s_code), &len) == SHARE_PACK_OK, "busy packed");
    CHECK(len < 1100, "busy: %zu bytes", len);
    CHECK(share_unpack(s_code, len, &s_se) == SHARE_READ_OK && memcmp(s_se.px, px, sizeof(px)) == 0, "busy back");
    CHECK(share_pack(&s_g, i, px, s_code, 100, &len) == SHARE_PACK_NO_ROOM, "too small a buffer");

    // A blank sprite: one colour, no index bits
    memset(px, 0, sizeof(px));
    CHECK(share_pack(&s_g, i, px, s_code, sizeof(s_code), &len) == SHARE_PACK_OK, "blank packed");
    CHECK(share_unpack(s_code, len, &s_se) == SHARE_READ_OK && s_se.px[500] == 0, "blank back");

    // Too many colours
    for (int k = 0; k < SPRITE_PIXELS; k++)
        px[k] = 0x10000000u | (uint32_t)(k % 100) << 16 | 0xFF;  // 100 different colours
    CHECK(share_pack(&s_g, i, px, s_code, sizeof(s_code), &len) == SHARE_PACK_TOO_MANY_COLORS, "colours");
}

static void test_first_generation(void)
{
    static uint32_t px[SPRITE_PIXELS];
    game_new(&s_g);
    int i = weave_one(&s_g, "Seedling", 1);
    // woven from a woven element: not shareable
    game_add_aether(&s_g, AETHER_WEAVE_COST);
    ElementId w = game_weave(&s_g, woven_id(i), EL_FIRE, "Second", "Made from a woven one.", 0);
    CHECK(w != ELEMENT_NONE, "second generation woven");
    CHECK(!share_can_send(&s_g, woven_index(w)), "second generation not shareable");
    size_t len;
    sample_sprite(px);
    CHECK(share_pack(&s_g, woven_index(w), px, s_code, sizeof(s_code), &len) == SHARE_PACK_NOT_FIRST_GEN, "refused");
    CHECK(!share_can_send(&s_g, 5) && !share_can_send(&s_g, -1), "out of range");
}

static void test_bad_codes(void)
{
    static uint32_t px[SPRITE_PIXELS];
    game_new(&s_g);
    int i = weave_one(&s_g, "Glimmer", 0);
    sample_sprite(px);
    size_t len;
    share_pack(&s_g, i, px, s_code, sizeof(s_code), &len);
    CHECK(share_unpack((const uint8_t*)"http://example.com", 18, &s_se) == SHARE_READ_NOT_OURS, "a web link");
    CHECK(share_unpack(s_code, 3, &s_se) == SHARE_READ_NOT_OURS, "too short");
    s_code[12] ^= 0x40;
    CHECK(share_unpack(s_code, len, &s_se) == SHARE_READ_DAMAGED, "damaged");
    s_code[12] ^= 0x40;
    CHECK(share_unpack(s_code, len - 1, &s_se) == SHARE_READ_DAMAGED, "truncated");
    // a newer version (with a correct checksum)
    s_code[4] = 4;
    uint32_t crc = save_crc32(s_code, len - 4);
    for (int k = 0; k < 4; k++)
        s_code[len - 4 + k] = (uint8_t)(crc >> (8 * k));
    CHECK(share_unpack(s_code, len, &s_se) == SHARE_READ_NEWER, "newer");
}

// Older codes are still read: version 2 has no types, version 1 no creator either.
static void test_version1(void)
{
    static uint32_t px[SPRITE_PIXELS];
    for (int version = 2; version >= 1; version--) {
        game_new(&s_g);
        int i = weave_one(&s_g, "Glimmer", 0);
        sample_sprite(px);
        size_t len;
        CHECK(share_pack(&s_g, i, px, s_code, sizeof(s_code), &len) == SHARE_PACK_OK, "packed");
        // The creator string comes after the five other strings, then the types
        size_t at = 5;
        for (int k = 0; k < 5; k++)
            at += 1 + s_code[at];
        CHECK(s_code[at] == 3 && memcmp(s_code + at + 1, "Sam", 3) == 0, "creator in the code");
        size_t types = at + 1 + s_code[at], end = types + 1;
        CHECK(s_code[types] == 2, "two types in the code");
        for (int k = 0; k < s_code[types]; k++)
            end += 1 + s_code[end];
        size_t from = version == 2 ? types : at;  // cut out the types, and for version 1 the creator
        memmove(s_code + from, s_code + end, len - end);
        len -= end - from;
        s_code[4] = (uint8_t)version;
        uint32_t crc = save_crc32(s_code, len - 4);
        for (int k = 0; k < 4; k++)
            s_code[len - 4 + k] = (uint8_t)(crc >> (8 * k));
        CHECK(share_unpack(s_code, len, &s_se) == SHARE_READ_OK, "version %d read", version);
        CHECK(strcmp(s_se.name, "Glimmer") == 0 && s_se.traits == 0, "no types");
        CHECK(memcmp(s_se.px, px, sizeof(px)) == 0, "sprite");
        game_new(&s_h);
        ElementId e = share_import(&s_h, &s_se);
        CHECK(e != ELEMENT_NONE && game_element_traits(&s_h, e) == 0, "imported, no types");
        if (version == 2)
            CHECK(strcmp(game_woven_by(&s_h, e), "Sam") == 0, "version 2 keeps the creator");
        else
            CHECK(strcmp(game_woven_by(&s_h, e), "a friend") == 0, "version 1: shown as a friend's");
    }
}

static void test_import(void)
{
    static uint32_t px[SPRITE_PIXELS];
    game_new(&s_g);
    int i = weave_one(&s_g, "Glimmer", 0);
    sample_sprite(px);
    size_t len;
    share_pack(&s_g, i, px, s_code, sizeof(s_code), &len);
    CHECK(share_unpack(s_code, len, &s_se) == SHARE_READ_OK, "read");

    // A friend's new game: the ingredients aren't discovered, which is fine
    game_new(&s_h);
    int aether = s_h.aether;
    CHECK(!game_has(&s_h, s_se.a), "ingredient undiscovered");
    CHECK(share_import_check(&s_h, &s_se) == WEAVE_OK, "can import");
    ElementId e = share_import(&s_h, &s_se);
    CHECK(e != ELEMENT_NONE && game_has(&s_h, e), "imported and known straight away");
    CHECK(s_h.aether == aether, "free");
    CHECK(game_woven_for(&s_h, s_se.a, s_se.b) == e, "the pair makes it");
    CHECK(strcmp(game_element_name(&s_h, e), "Glimmer") == 0, "name");
    CHECK(strcmp(game_woven_by(&s_h, e), "Sam") == 0, "keeps its creator");
    CHECK(game_element_traits(&s_h, e) == ((1u << TRAIT_HOT) | (1u << TRAIT_WEARABLE)), "and its types");
    // passed on again: still Sam's
    static uint32_t px2[SPRITE_PIXELS];
    sample_sprite(px2);
    size_t len2;
    SharedElement again;
    CHECK(share_pack(&s_h, woven_index(e), px2, s_code, sizeof(s_code), &len2) == SHARE_PACK_OK &&
              share_unpack(s_code, len2, &again) == SHARE_READ_OK && strcmp(again.by, "Sam") == 0,
          "passed on, still Sam's");
    CHECK(share_import_check(&s_h, &s_se) == WEAVE_HAS_RESULT, "twice: the pair is taken");

    // The same name on a different pair
    SharedElement other = s_se;
    free_pair(&other.a, &other.b, 3);
    CHECK(share_import_check(&s_h, &other) == WEAVE_NAME_TAKEN, "name taken");
    snprintf(other.name, sizeof(other.name), "Steam");
    CHECK(share_import_check(&s_h, &other) == WEAVE_NAME_TAKEN, "built-in name taken (any case)");

    // A pair with a built-in recipe
    other = s_se;
    snprintf(other.name, sizeof(other.name), "Fizz");
    other.a = EL_FIRE;
    other.b = EL_WATER;
    CHECK(share_import_check(&s_h, &other) == WEAVE_HAS_RESULT, "fire + water makes steam");

    // Full
    s_h.woven_count = WOVEN_MAX;
    other = s_se;
    snprintf(other.name, sizeof(other.name), "Late");
    free_pair(&other.a, &other.b, 4);
    CHECK(share_import_check(&s_h, &other) == WEAVE_FULL, "full");
}

// Renders a QR code as a greyscale camera-like image: scale px per module, a quiet zone,
// offset, and a mid-grey background with a little noise.
static void render(const ShareQr* qr, uint8_t* img, int w, int h, int scale, int ox, int oy)
{
    unsigned seed = 3;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            seed = seed * 1103515245u + 12345u;
            int noise = (int)(seed >> 16) % 24;
            int mx = (x - ox) / scale - 4, my = (y - oy) / scale - 4;
            bool inside = x >= ox && y >= oy && mx < qr->size + 4 && my < qr->size + 4;
            int v = !inside ? 120 : share_qr_dark(qr, mx, my) ? 30 : 220;
            img[y * w + x] = (uint8_t)(v + noise);
        }
}

static void test_qr(void)
{
    static uint32_t px[SPRITE_PIXELS];
    static ShareQr qr;
    static uint8_t back[SHARE_MAX_BYTES];
    game_new(&s_g);
    int i = weave_one(&s_g, "Glimmer", 0);
    int w = 640, h = 480;
    ShareReader* r = share_reader_new(w, h);
    CHECK(r != NULL, "reader");
    if (!r)
        return;
    for (int pass = 0; pass < 2; pass++) {
        if (pass == 0)
            sample_sprite(px);
        else
            busy_sprite(px);
        size_t len, got = 0;
        share_pack(&s_g, i, px, s_code, sizeof(s_code), &len);
        CHECK(share_qr_make(s_code, len, &qr), "QR made (%zu bytes)", len);
        CHECK(qr.size >= 21 && qr.size <= 117, "size %d", qr.size);
        int scale = (h - 20) / (qr.size + 8);
        render(&qr, share_reader_image(r), w, h, scale, 37, 9);
        CHECK(share_reader_decode(r, back, sizeof(back), &got), "decoded (pass %d, %d modules at %d px)", pass,
              qr.size, scale);
        CHECK(got == len && memcmp(back, s_code, len) == 0, "same bytes");
        CHECK(share_unpack(back, got, &s_se) == SHARE_READ_OK && memcmp(s_se.px, px, sizeof(px)) == 0, "same element");
        if (pass == 0) {
            const char* path = "build/test_share.png";
            CHECK(share_png_write(path, &qr, px, "Glimmer", "Sam"), "PNG written");
            FILE* f = fopen(path, "rb");
            unsigned char sig[8] = { 0 };
            CHECK(f && fread(sig, 1, 8, f) == 8 && memcmp(sig, "\x89PNG\r\n\x1a\n", 8) == 0, "PNG signature");
            if (f)
                fclose(f);
        }
    }
    // Nothing to find in plain noise
    render(&qr, share_reader_image(r), w, h, 1, w, h);
    size_t got;
    CHECK(!share_reader_decode(r, back, sizeof(back), &got), "no code in noise");
    share_reader_free(r);
}

// Accented text survives a share, and the longest possible text with the busiest sprite still
// makes a QR code.
static void test_accented_share(void)
{
    static uint32_t px[SPRITE_PIXELS];
    static ShareQr qr;
    game_new(&s_g);
    int i = weave_one(&s_g, "Cr\xc3\xa8me Br\xc3\xbbl\xc3\xa9" "e", 0);
    CHECK(i == 0, "woven with an accented name");
    if (i != 0)
        return;
    game_set_woven_by(&s_g, woven_id(i), "Zo\xc3\xab");
    sample_sprite(px);
    size_t len;
    CHECK(share_pack(&s_g, i, px, s_code, sizeof(s_code), &len) == SHARE_PACK_OK, "packed");
    CHECK(share_unpack(s_code, len, &s_se) == SHARE_READ_OK, "read back");
    CHECK(strcmp(s_se.name, "Cr\xc3\xa8me Br\xc3\xbbl\xc3\xa9" "e") == 0 && strcmp(s_se.by, "Zo\xc3\xab") == 0,
          "accents kept: %s by %s", s_se.name, s_se.by);

    // Every character two bytes: a 14-letter name, a 64-letter description, a 10-letter creator
    char name[TEXT_BUF(ELEMENT_NAME_MAX)] = "", desc[TEXT_BUF(ELEMENT_DESC_MAX)] = "", by[TEXT_BUF(WOVEN_BY_MAX)] = "";
    for (int k = 0; k < ELEMENT_NAME_MAX; k++)
        strcat(name, k == 0 ? "\xc3\x89" : "\xc3\xa9");
    for (int k = 0; k < ELEMENT_DESC_MAX; k++)
        strcat(desc, "\xc3\xbc");
    for (int k = 0; k < WOVEN_BY_MAX; k++)
        strcat(by, "\xc3\xb1");
    WovenDef* d = &s_g.woven[i];
    strcpy(d->name, name);
    strcpy(d->desc, desc);
    strcpy(d->by, by);
    d->traits = TRAITS_ALL;  // every type too
    busy_sprite(px);
    CHECK(share_pack(&s_g, i, px, s_code, sizeof(s_code), &len) == SHARE_PACK_OK, "longest packed");
    CHECK(share_qr_make(s_code, len, &qr), "longest still makes a QR code (%zu bytes)", len);
    CHECK(share_unpack(s_code, len, &s_se) == SHARE_READ_OK && strcmp(s_se.desc, desc) == 0 &&
              s_se.traits == TRAITS_ALL,
          "longest back");

    // A code whose text has something game_clean_text would drop is refused
    strcpy(d->name, "Bad\x01Name");
    sample_sprite(px);
    CHECK(share_pack(&s_g, i, px, s_code, sizeof(s_code), &len) == SHARE_PACK_OK, "packed a bad name");
    CHECK(share_unpack(s_code, len, &s_se) != SHARE_READ_OK, "bad text refused");
}

// The pixel font decodes UTF-8: accented letters have glyphs; anything else is '?'.
static void test_font_accents(void)
{
    const char* names[] = { "é", "Ñ", "ü", "ß", "Æ", "¿", "Å", "ç" };
    for (int i = 0; i < (int)(sizeof(names) / sizeof(names[0])); i++) {
        const char* s = names[i];
        int g = font_px_next(&s);
        CHECK(g >= 95 && *s == 0 && FONT_PX_W[g] > 0, "%s has a glyph (%d)", names[i], g);
    }
    const char* s = "a日b\xF0\x9F\x98\x80" "c";  // a CJK character, then an emoji (4 bytes)
    int a = font_px_next(&s), cjk = font_px_next(&s), b = font_px_next(&s), emoji = font_px_next(&s);
    int c = font_px_next(&s);
    CHECK(a == 'a' - 32 && b == 'b' - 32 && c == 'c' - 32 && *s == 0, "steps over multi-byte characters");
    CHECK(cjk == '?' - 32 && emoji == '?' - 32, "missing characters become ?");
}

int main(void)
{
    test_font_accents();
    test_accented_share();
    test_round_trip();
    test_first_generation();
    test_bad_codes();
    test_version1();
    test_import();
    test_qr();
    printf("%s: %d checks, %d failed (share)\n", s_failures ? "FAILED" : "OK", s_checks, s_failures);
    return s_failures ? 1 : 0;
}
