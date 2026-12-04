#include "share_qr.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "elements.h"
#include "pxfont_bits.h"
#include "third_party/qrcodegen/qrcodegen.h"
#include "third_party/quirc/quirc.h"

_Static_assert(SHARE_QR_BUF == qrcodegen_BUFFER_LEN_MAX, "ShareQr buffer size");

// --- Making ----------------------------------------------------------------------------------
bool share_qr_make(const uint8_t* data, size_t len, ShareQr* qr)
{
    static uint8_t temp[qrcodegen_BUFFER_LEN_MAX];
    qr->size = 0;
    if (len > qrcodegen_BUFFER_LEN_MAX)
        return false;
    memcpy(temp, data, len);
    if (!qrcodegen_encodeBinary(temp, len, qr->buf, qrcodegen_Ecc_LOW, qrcodegen_VERSION_MIN, qrcodegen_VERSION_MAX,
                                qrcodegen_Mask_AUTO, true))
        return false;
    qr->size = qrcodegen_getSize(qr->buf);
    return true;
}

bool share_qr_dark(const ShareQr* qr, int x, int y)
{
    return qr->size > 0 && qrcodegen_getModule(qr->buf, x, y);
}

// --- PNG ---------------------------------------------------------------------------------------
#define CARD_SCALE   4   // pixels per module, and per sprite pixel
#define CARD_QUIET   4   // modules of white around the code
#define CARD_PAD     16  // around the sprite
#define CARD_TEXT    2   // pixels per font pixel
#define CARD_LINE    ((FONT_PX_BITS_H + 3) * CARD_TEXT)  // a line of text, with room below

// Card text in the game's pixel font (ASCII; anything else is drawn as '?').
static int glyph_of(char c)
{
    unsigned char u = (unsigned char)c;
    return (u >= 32 && u <= 126 ? u : '?') - 32;
}

static int text_width(const char* s)
{
    int w = 0;
    for (; *s; s++)
        w += (FONT_PX_ASCII_W[glyph_of(*s)] + 1) * CARD_TEXT;
    return w > 0 ? w - CARD_TEXT : 0;
}

// True if (x, y), relative to the text's top-left, is on a glyph pixel.
static bool text_pixel(const char* s, int x, int y)
{
    if (x < 0 || y < 0 || y >= FONT_PX_BITS_H * CARD_TEXT)
        return false;
    int gx = x / CARD_TEXT, gy = y / CARD_TEXT;
    for (; *s; s++) {
        int g = glyph_of(*s), w = FONT_PX_ASCII_W[g];
        if (gx < w)
            return (FONT_PX_ASCII_BITS[g][gy] & (0x80 >> gx)) != 0;
        gx -= w + 1;
        if (gx < 0)
            return false;  // the gap between glyphs
    }
    return false;
}

static uint32_t crc_table[256];

static uint32_t crc_update(uint32_t crc, const uint8_t* p, size_t n)
{
    if (!crc_table[1])
        for (uint32_t i = 0; i < 256; i++) {
            uint32_t c = i;
            for (int k = 0; k < 8; k++)
                c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
            crc_table[i] = c;
        }
    for (size_t i = 0; i < n; i++)
        crc = crc_table[(crc ^ p[i]) & 0xFF] ^ (crc >> 8);
    return crc;
}

typedef struct {
    FILE* f;
    uint32_t crc;
    bool ok;
} PngOut;

static void out_bytes(PngOut* o, const void* p, size_t n)
{
    if (o->ok && fwrite(p, 1, n, o->f) != n)
        o->ok = false;
    o->crc = crc_update(o->crc, p, n);
}

static void put_be32(uint8_t* b, uint32_t v)
{
    b[0] = (uint8_t)(v >> 24);
    b[1] = (uint8_t)(v >> 16);
    b[2] = (uint8_t)(v >> 8);
    b[3] = (uint8_t)v;
}

// Starts a chunk: length, then type (the CRC covers the type and data).
static void chunk_begin(PngOut* o, uint32_t len, const char* type)
{
    uint8_t b[4];
    put_be32(b, len);
    if (o->ok && fwrite(b, 1, 4, o->f) != 4)
        o->ok = false;
    o->crc = 0xFFFFFFFFu;
    out_bytes(o, type, 4);
}

static void chunk_end(PngOut* o)
{
    uint8_t b[4];
    put_be32(b, ~o->crc);
    if (o->ok && fwrite(b, 1, 4, o->f) != 4)
        o->ok = false;
}

bool share_png_write(const char* path, const ShareQr* qr, const uint32_t* sprite, const char* name,
                     const char* by)
{
    if (qr->size <= 0)
        return false;
    char line2[WOVEN_BY_MAX + 16];
    snprintf(line2, sizeof(line2), "Woven by %s", by && by[0] ? by : "a friend");
    const char* lines[2] = { name ? name : "", line2 };
    int qr_px = (qr->size + 2 * CARD_QUIET) * CARD_SCALE;
    int spr_px = SPRITE_SIZE * CARD_SCALE;
    int w = qr_px > spr_px + 2 * CARD_PAD ? qr_px : spr_px + 2 * CARD_PAD;
    for (int i = 0; i < 2; i++)
        if (text_width(lines[i]) + 2 * CARD_PAD > w)
            w = text_width(lines[i]) + 2 * CARD_PAD;
    // The sprite with padding above, the two lines under it, then the code (its quiet zone
    // is the padding below the text)
    int text_y = CARD_PAD + spr_px + CARD_PAD / 2;
    int band = text_y + 2 * CARD_LINE;
    int h = band + qr_px;

    // Palette: white, black, then the sprite's colours.
    uint32_t pal[2 + SPRITE_PIXELS];
    int n = 2;
    pal[0] = 0xFFFFFFFFu;
    pal[1] = 0x000000FFu;
    static uint8_t spr_idx[SPRITE_PIXELS];
    for (int i = 0; i < SPRITE_PIXELS; i++) {
        uint32_t p = (sprite[i] & 0xFF) ? (sprite[i] | 0xFF) : 0xFFFFFFFFu;  // clear shows the white card
        int k = 0;
        while (k < n && pal[k] != p)
            k++;
        if (k == n) {
            if (n == 256)
                k = 0;
            else
                pal[n++] = p;
        }
        spr_idx[i] = (uint8_t)k;
    }

    FILE* f = fopen(path, "wb");
    if (!f)
        return false;
    PngOut o = { f, 0, true };
    static const uint8_t sig[8] = { 0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n' };
    if (fwrite(sig, 1, 8, f) != 8)
        o.ok = false;

    uint8_t ihdr[13];
    put_be32(ihdr, (uint32_t)w);
    put_be32(ihdr + 4, (uint32_t)h);
    ihdr[8] = 8;   // bit depth
    ihdr[9] = 3;   // indexed colour
    ihdr[10] = ihdr[11] = ihdr[12] = 0;
    chunk_begin(&o, 13, "IHDR");
    out_bytes(&o, ihdr, 13);
    chunk_end(&o);

    chunk_begin(&o, (uint32_t)n * 3, "PLTE");
    for (int k = 0; k < n; k++) {
        uint8_t rgb[3] = { (uint8_t)(pal[k] >> 24), (uint8_t)(pal[k] >> 16), (uint8_t)(pal[k] >> 8) };
        out_bytes(&o, rgb, 3);
    }
    chunk_end(&o);

    // IDAT: a zlib stream of stored (uncompressed) blocks, one per row.
    size_t row = (size_t)w + 1;  // filter byte + pixels
    uint32_t idat_len = (uint32_t)(2 + (size_t)h * (5 + row) + 4);
    chunk_begin(&o, idat_len, "IDAT");
    static const uint8_t zhead[2] = { 0x78, 0x01 };
    out_bytes(&o, zhead, 2);
    uint32_t s1 = 1, s2 = 0;  // Adler-32
    uint8_t* line = malloc(row);
    if (!line) {
        fclose(f);
        return false;
    }
    int sx0 = (w - spr_px) / 2, qx0 = (w - qr_px) / 2;
    for (int y = 0; y < h; y++) {
        line[0] = 0;  // no filter
        for (int x = 0; x < w; x++) {
            uint8_t c = 0;
            if (y < text_y) {
                int sy = y - CARD_PAD, sx = x - sx0;
                if (sy >= 0 && sy < spr_px && sx >= 0 && sx < spr_px)
                    c = spr_idx[(sy / CARD_SCALE) * SPRITE_SIZE + sx / CARD_SCALE];
            } else if (y < band) {
                int i = (y - text_y) / CARD_LINE;
                int tx = x - (w - text_width(lines[i])) / 2, ty = (y - text_y) % CARD_LINE;
                if (text_pixel(lines[i], tx, ty))
                    c = 1;
            } else {
                int mx = (x - qx0) / CARD_SCALE - CARD_QUIET, my = (y - band) / CARD_SCALE - CARD_QUIET;
                if (x >= qx0 && share_qr_dark(qr, mx, my))
                    c = 1;
            }
            line[1 + x] = c;
        }
        uint8_t hdr[5] = { (uint8_t)(y == h - 1), (uint8_t)row, (uint8_t)(row >> 8), (uint8_t)~row,
                           (uint8_t)(~row >> 8) };
        out_bytes(&o, hdr, 5);
        out_bytes(&o, line, row);
        for (size_t i = 0; i < row; i++) {
            s1 = (s1 + line[i]) % 65521;
            s2 = (s2 + s1) % 65521;
        }
    }
    free(line);
    uint8_t adler[4];
    put_be32(adler, s2 << 16 | s1);
    out_bytes(&o, adler, 4);
    chunk_end(&o);

    chunk_begin(&o, 0, "IEND");
    chunk_end(&o);
    if (fclose(f) != 0)
        o.ok = false;
    return o.ok;
}

// --- Reading -------------------------------------------------------------------------------------
// Two readers: the image as given, and a half-size copy. quirc misses some codes at
// particular sizes; the copy is a second chance at another size.
struct ShareReader {
    struct quirc* q;
    struct quirc* half;
    int w, h;
};

ShareReader* share_reader_new(int w, int h)
{
    ShareReader* r = calloc(1, sizeof(*r));
    if (!r)
        return NULL;
    r->q = quirc_new();
    r->half = quirc_new();
    if (!r->q || !r->half || quirc_resize(r->q, w, h) < 0 || quirc_resize(r->half, w / 2, h / 2) < 0) {
        share_reader_free(r);
        return NULL;
    }
    r->w = w;
    r->h = h;
    return r;
}

void share_reader_free(ShareReader* r)
{
    if (!r)
        return;
    if (r->q)
        quirc_destroy(r->q);
    if (r->half)
        quirc_destroy(r->half);
    free(r);
}

uint8_t* share_reader_image(ShareReader* r)
{
    return quirc_begin(r->q, NULL, NULL);
}

// Decodes the first readable code quirc found in q's image.
static bool decode_one(struct quirc* q, uint8_t* out, size_t cap, size_t* len)
{
    static struct quirc_code code;  // large: keep them off the stack
    static struct quirc_data data;
    quirc_end(q);
    int count = quirc_count(q);
    for (int i = 0; i < count; i++) {
        quirc_extract(q, i, &code);
        quirc_decode_error_t err = quirc_decode(&code, &data);
        if (err == QUIRC_ERROR_DATA_ECC) {  // maybe seen in a mirror
            quirc_flip(&code);
            err = quirc_decode(&code, &data);
        }
        if (err != QUIRC_SUCCESS || data.payload_len < 0 || (size_t)data.payload_len > cap)
            continue;
        memcpy(out, data.payload, (size_t)data.payload_len);
        *len = (size_t)data.payload_len;
        return true;
    }
    return false;
}

bool share_reader_decode(ShareReader* r, uint8_t* out, size_t cap, size_t* len)
{
    // The half-size copy first: decoding overwrites the image.
    const uint8_t* src = quirc_begin(r->q, NULL, NULL);
    uint8_t* dst = quirc_begin(r->half, NULL, NULL);
    int hw = r->w / 2, hh = r->h / 2;
    for (int y = 0; y < hh; y++)
        for (int x = 0; x < hw; x++) {
            const uint8_t* p = src + (2 * y) * r->w + 2 * x;
            dst[y * hw + x] = (uint8_t)((p[0] + p[1] + p[r->w] + p[r->w + 1] + 2) / 4);
        }
    return decode_one(r->q, out, cap, len) || decode_one(r->half, out, cap, len);
}
