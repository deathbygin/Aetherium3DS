#include "share.h"

#include <string.h>

#define SHARE_VERSION 3  // 2 added the creator, 3 the types; older codes are still read
#define MODE_PACKED   0
#define MODE_RUNS     1

static const uint8_t MAGIC[4] = { 'A', 'E', 'T', 'H' };

// --- Bits, MSB first -----------------------------------------------------------------------
typedef struct {
    uint8_t* buf;
    size_t cap, pos;  // pos in bits
    bool full;
} BitWriter;

static void put_bits(BitWriter* w, uint32_t v, int n)
{
    for (int i = n - 1; i >= 0; i--) {
        size_t byte = w->pos >> 3;
        if (byte >= w->cap) {
            w->full = true;
            return;
        }
        if ((w->pos & 7) == 0)
            w->buf[byte] = 0;
        if (v >> i & 1)
            w->buf[byte] |= (uint8_t)(0x80 >> (w->pos & 7));
        w->pos++;
    }
}

typedef struct {
    const uint8_t* buf;
    size_t len, pos;  // pos in bits
    bool over;
} BitReader;

static uint32_t get_bits(BitReader* r, int n)
{
    uint32_t v = 0;
    for (int i = 0; i < n; i++) {
        size_t byte = r->pos >> 3;
        if (byte >= r->len) {
            r->over = true;
            return 0;
        }
        v = v << 1 | (uint32_t)(r->buf[byte] >> (7 - (r->pos & 7)) & 1);
        r->pos++;
    }
    return v;
}

static int index_bits(int n)
{
    int bits = 0;
    while ((1 << bits) < n)
        bits++;
    return bits;
}

// --- Packing -------------------------------------------------------------------------------
bool share_can_send(const GameState* g, int index)
{
    if (index < 0 || index >= g->woven_count)
        return false;
    const WovenDef* d = &g->woven[index];
    return element_valid(d->a) && element_valid(d->b);
}

static uint32_t normal_px(uint32_t p)
{
    return (p & 0xFF) ? p : 0;  // every fully clear pixel is the same colour
}

static void put_str(BitWriter* w, const char* s)
{
    size_t n = strlen(s);
    put_bits(w, (uint32_t)n, 8);
    for (size_t i = 0; i < n; i++)
        put_bits(w, (uint8_t)s[i], 8);
}

// The pixels as runs or bit-packed, whichever is shorter.
static void put_pixels(BitWriter* w, const uint8_t* idx, int bits)
{
    size_t runs_bits = 0;
    for (int i = 0; i < SPRITE_PIXELS;) {
        int n = 1;
        while (i + n < SPRITE_PIXELS && n < 256 && idx[i + n] == idx[i])
            n++;
        runs_bits += (size_t)bits + 8;
        i += n;
    }
    if (runs_bits < (size_t)SPRITE_PIXELS * bits) {
        put_bits(w, MODE_RUNS, 8);
        for (int i = 0; i < SPRITE_PIXELS;) {
            int n = 1;
            while (i + n < SPRITE_PIXELS && n < 256 && idx[i + n] == idx[i])
                n++;
            put_bits(w, idx[i], bits);
            put_bits(w, (uint32_t)(n - 1), 8);
            i += n;
        }
    } else {
        put_bits(w, MODE_PACKED, 8);
        for (int i = 0; i < SPRITE_PIXELS; i++)
            put_bits(w, idx[i], bits);
    }
    while (w->pos & 7)
        put_bits(w, 0, 1);
}

SharePack share_pack(const GameState* g, int index, const uint32_t* px, uint8_t* out, size_t cap, size_t* len)
{
    *len = 0;
    if (!share_can_send(g, index))
        return SHARE_PACK_NOT_FIRST_GEN;
    const WovenDef* d = &g->woven[index];

    uint32_t pal[SHARE_MAX_COLORS];
    int n = 0;
    uint8_t idx[SPRITE_PIXELS];
    for (int i = 0; i < SPRITE_PIXELS; i++) {
        uint32_t p = normal_px(px[i]);
        int k = 0;
        while (k < n && pal[k] != p)
            k++;
        if (k == n) {
            if (n == SHARE_MAX_COLORS)
                return SHARE_PACK_TOO_MANY_COLORS;
            pal[n++] = p;
        }
        idx[i] = (uint8_t)k;
    }

    BitWriter w = { out, cap, 0, false };
    for (int i = 0; i < 4; i++)
        put_bits(&w, MAGIC[i], 8);
    put_bits(&w, SHARE_VERSION, 8);
    put_str(&w, element_key(d->a));
    put_str(&w, element_key(d->b));
    put_str(&w, g_categories[d->category].id);
    put_str(&w, d->name);
    put_str(&w, d->desc);
    put_str(&w, d->by);
    int types = 0;
    for (int t = 0; t < TRAIT_COUNT; t++)
        types += (d->traits >> t) & 1;
    put_bits(&w, (uint32_t)types, 8);
    for (int t = 0; t < TRAIT_COUNT; t++)
        if ((d->traits >> t) & 1)
            put_str(&w, g_traits[t].id);
    put_bits(&w, (uint32_t)n, 8);
    for (int k = 0; k < n; k++)
        put_bits(&w, pal[k], 32);
    put_pixels(&w, idx, index_bits(n));
    size_t body = w.pos >> 3;
    uint32_t crc = save_crc32(out, w.full ? 0 : body);
    for (int i = 0; i < 4; i++)
        put_bits(&w, crc >> (8 * i) & 0xFF, 8);
    if (w.full)
        return SHARE_PACK_NO_ROOM;
    *len = w.pos >> 3;
    return SHARE_PACK_OK;
}

// --- Reading -------------------------------------------------------------------------------
// A length-prefixed string of printable characters, at most max long.
static bool get_str(BitReader* r, char* dst, size_t max)
{
    size_t n = get_bits(r, 8);
    if (n > max)
        return false;
    for (size_t i = 0; i < n; i++) {
        int c = (int)get_bits(r, 8);
        if (c < 0x20 || c > 0x7E)
            return false;
        dst[i] = (char)c;
    }
    dst[n] = '\0';
    return !r->over;
}

// A length-prefixed text (a name, description or creator) of at most max characters, exactly as
// game_clean_text leaves it (so accented letters, and nothing it would drop).
static bool get_text(BitReader* r, char* dst, int max)
{
    size_t n = get_bits(r, 8);
    if (n > (size_t)TEXT_BUF(max) - 1)
        return false;
    for (size_t i = 0; i < n; i++)
        dst[i] = (char)get_bits(r, 8);
    dst[n] = '\0';
    if (r->over || strlen(dst) != n)
        return false;
    char clean[TEXT_BUF(ELEMENT_DESC_MAX)];
    game_clean_text(clean, max, dst);
    return strcmp(clean, dst) == 0;
}

static int find_category(const char* id)
{
    for (int i = 0; i < CATEGORY_COUNT; i++)
        if (strcmp(g_categories[i].id, id) == 0)
            return i;
    return -1;
}

ShareRead share_unpack(const uint8_t* data, size_t len, SharedElement* out)
{
    memset(out, 0, sizeof(*out));
    if (len < 5 || memcmp(data, MAGIC, 4) != 0)
        return SHARE_READ_NOT_OURS;
    if (len < 9)
        return SHARE_READ_DAMAGED;
    uint32_t crc = (uint32_t)data[len - 4] | (uint32_t)data[len - 3] << 8 | (uint32_t)data[len - 2] << 16 |
                   (uint32_t)data[len - 1] << 24;
    if (save_crc32(data, len - 4) != crc)
        return SHARE_READ_DAMAGED;
    if (data[4] > SHARE_VERSION)
        return SHARE_READ_NEWER;
    int version = data[4];
    if (version < 1)
        return SHARE_READ_DAMAGED;

    BitReader r = { data, len - 4, 5 * 8, false };
    char a[64], b[64], cat[64];
    if (!get_str(&r, a, sizeof(a) - 1) || !get_str(&r, b, sizeof(b) - 1) || !get_str(&r, cat, sizeof(cat) - 1) ||
        !get_text(&r, out->name, ELEMENT_NAME_MAX) || !get_text(&r, out->desc, ELEMENT_DESC_MAX) ||
        (version >= 2 && !get_text(&r, out->by, WOVEN_BY_MAX)))
        return SHARE_READ_DAMAGED;
    if (version >= 3) {
        int types = (int)get_bits(&r, 8);
        for (int i = 0; i < types; i++) {
            char t[64];
            if (!get_str(&r, t, sizeof(t) - 1))
                return SHARE_READ_DAMAGED;
            int k = trait_find(t);
            if (k >= 0)
                out->traits |= 1u << k;  // a type this game doesn't know is dropped
        }
    }

    int n = (int)get_bits(&r, 8);
    if (n < 1 || n > SHARE_MAX_COLORS)
        return SHARE_READ_DAMAGED;
    uint32_t pal[SHARE_MAX_COLORS];
    for (int k = 0; k < n; k++)
        pal[k] = normal_px(get_bits(&r, 32));
    int mode = (int)get_bits(&r, 8);
    int bits = index_bits(n);
    if (mode == MODE_PACKED) {
        for (int i = 0; i < SPRITE_PIXELS; i++) {
            uint32_t k = get_bits(&r, bits);
            if ((int)k >= n)
                return SHARE_READ_DAMAGED;
            out->px[i] = pal[k];
        }
    } else if (mode == MODE_RUNS) {
        for (int i = 0; i < SPRITE_PIXELS;) {
            uint32_t k = get_bits(&r, bits);
            int run = (int)get_bits(&r, 8) + 1;
            if (r.over || (int)k >= n || i + run > SPRITE_PIXELS)
                return SHARE_READ_DAMAGED;
            for (int j = 0; j < run; j++)
                out->px[i++] = pal[k];
        }
    } else {
        return SHARE_READ_DAMAGED;
    }
    if (r.over || (r.pos + 7) / 8 != len - 4)
        return SHARE_READ_DAMAGED;

    out->a = element_find(a);
    out->b = element_find(b);
    out->category = find_category(cat);
    if (!element_valid(out->a) || !element_valid(out->b) || out->category < 0)
        return SHARE_READ_UNKNOWN;
    return SHARE_READ_OK;
}

// --- Importing -----------------------------------------------------------------------------
WeaveCheck share_import_check(const GameState* g, const SharedElement* s)
{
    return game_import_check(g, s->a, s->b, s->name, s->desc, s->category);
}

ElementId share_import(GameState* g, const SharedElement* s)
{
    ElementId e = game_import(g, s->a, s->b, s->name, s->desc, s->category);
    game_set_woven_by(g, e, s->by);  // it keeps its creator, whoever passes it on
    game_set_woven_traits(g, e, s->traits);
    return e;
}
