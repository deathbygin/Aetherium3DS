#pragma once
// QR codes for Share Elements: qrcodegen makes them, quirc reads them from a greyscale
// image (the camera), and the exported card is written as a PNG. Plain C (host-testable).
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "save.h"  // SPRITE_PIXELS

#define SHARE_QR_BUF 3918  // qrcodegen_BUFFER_LEN_MAX (version 40)

typedef struct {
    int size;  // modules per side (0 if none)
    uint8_t buf[SHARE_QR_BUF];
} ShareQr;

// Encodes bytes as a QR code (byte mode, low error correction raised when it costs
// nothing, the smallest version that fits). False if they don't fit.
bool share_qr_make(const uint8_t* data, size_t len, ShareQr* qr);
// True for a dark module; false outside the code.
bool share_qr_dark(const ShareQr* qr, int x, int y);

// The exported card: the sprite (4x, clear pixels white), its name and "Woven by <by>" (the
// game's pixel font at 2x; by "" = "a friend"), then the QR code (4 px per module, 4-module
// quiet zone), black on white. Written as an 8-bit indexed PNG.
bool share_png_write(const char* path, const ShareQr* qr, const uint32_t* sprite, const char* name,
                     const char* by);

// A QR reader for w x h greyscale images.
typedef struct ShareReader ShareReader;
ShareReader* share_reader_new(int w, int h);
void share_reader_free(ShareReader* r);
// The image to fill (w * h bytes, 0 = black, row by row), then share_reader_decode.
uint8_t* share_reader_image(ShareReader* r);
// Looks for a QR code in the image (and in a half-size copy of it). True with its bytes
// (at most cap) if one decodes. The image is used up: fill it again before the next call.
bool share_reader_decode(ShareReader* r, uint8_t* out, size_t cap, size_t* len);
