// Host-side unit tests for the WAV parser (wav.c), including the game's own audio files.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "wav.h"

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

static void put32(uint8_t* p, uint32_t v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }
static void put16(uint8_t* p, uint16_t v) { p[0] = v; p[1] = v >> 8; }

// Builds a WAV in buf: optional extra chunk before fmt, then fmt and data.
static size_t build(uint8_t* buf, int format, int channels, uint32_t rate, int bits, uint32_t data_bytes,
                    bool extra_chunk)
{
    size_t n = 12;
    memcpy(buf, "RIFF", 4);
    memcpy(buf + 8, "WAVE", 4);
    if (extra_chunk) {  // odd-sized LIST chunk -> needs a pad byte
        memcpy(buf + n, "LIST", 4);
        put32(buf + n + 4, 3);
        memcpy(buf + n + 8, "abc", 3);
        buf[n + 11] = 0;
        n += 12;
    }
    memcpy(buf + n, "fmt ", 4);
    put32(buf + n + 4, 16);
    put16(buf + n + 8, (uint16_t)format);
    put16(buf + n + 10, (uint16_t)channels);
    put32(buf + n + 12, rate);
    put32(buf + n + 16, rate * channels * bits / 8);
    put16(buf + n + 20, (uint16_t)(channels * bits / 8));
    put16(buf + n + 22, (uint16_t)bits);
    n += 24;
    memcpy(buf + n, "data", 4);
    put32(buf + n + 4, data_bytes);
    n += 8;
    for (uint32_t i = 0; i < data_bytes; i++)
        buf[n + i] = (uint8_t)i;
    n += data_bytes;
    put32(buf + 4, (uint32_t)(n - 8));
    return n;
}

static void test_synthetic(void)
{
    static uint8_t buf[4096];
    WavInfo w;

    size_t n = build(buf, 1, 1, 22050, 16, 200, false);
    CHECK(wav_parse(buf, n, &w), "mono");
    CHECK(w.channels == 1 && w.rate == 22050 && w.bits == 16, "fmt %d %u %d", w.channels, (unsigned)w.rate, w.bits);
    CHECK(w.data_offset == 44 && w.data_len == 200 && w.frames == 100, "data %u %u %u", (unsigned)w.data_offset,
          (unsigned)w.data_len, (unsigned)w.frames);

    n = build(buf, 1, 2, 44100, 16, 202, true);
    CHECK(wav_parse(buf, n, &w), "stereo with extra chunk");
    CHECK(w.channels == 2 && w.rate == 44100, "stereo fmt");
    CHECK(w.data_offset == 56 && w.data_len == 200 && w.frames == 50, "partial frame trimmed %u %u",
          (unsigned)w.data_offset, (unsigned)w.data_len);

    n = build(buf, 0xFFFE, 1, 32000, 16, 64, false);
    CHECK(wav_parse(buf, n, &w), "extensible format");

    n = build(buf, 1, 1, 22050, 16, 200, false);
    CHECK(wav_parse(buf, n - 100, &w) && w.data_len == 100, "truncated data is clipped");

    n = build(buf, 1, 1, 22050, 8, 200, false);
    CHECK(!wav_parse(buf, n, &w), "8-bit rejected");
    n = build(buf, 3, 1, 22050, 16, 200, false);
    CHECK(!wav_parse(buf, n, &w), "float rejected");
    n = build(buf, 1, 6, 22050, 16, 240, false);
    CHECK(!wav_parse(buf, n, &w), "5.1 rejected");
    n = build(buf, 1, 1, 22050, 16, 0, false);
    CHECK(!wav_parse(buf, n, &w), "no samples rejected");
    n = build(buf, 1, 1, 22050, 16, 200, false);
    buf[0] = 'X';
    CHECK(!wav_parse(buf, n, &w), "bad magic rejected");
    CHECK(!wav_parse(buf, 8, &w), "too short rejected");
    CHECK(!wav_parse(NULL, 0, &w), "null rejected");

    // data chunk before fmt -> no fmt seen -> rejected
    n = build(buf, 1, 1, 22050, 16, 200, false);
    uint8_t swapped[4096];
    memcpy(swapped, buf, 12);
    memcpy(swapped + 12, buf + 36, n - 36);
    memcpy(swapped + 12 + (n - 36), buf + 12, 24);
    CHECK(!wav_parse(swapped, n, &w), "data before fmt rejected");

    // chunk size pointing past the end
    n = build(buf, 1, 1, 22050, 16, 200, true);
    put32(buf + 16, 100000);
    CHECK(!wav_parse(buf, n, &w), "oversized chunk rejected");
}

static void test_game_files(void)
{
    static const char* names[] = {"pick", "drop", "click", "combine", "discover",
                                  "fizzle", "remove", "hint", "earn", "music"};
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        char path[128];
        snprintf(path, sizeof(path), "romfs/audio/%s.wav", names[i]);
        FILE* f = fopen(path, "rb");
        CHECK(f != NULL, "%s exists", path);
        if (!f)
            continue;
        fseek(f, 0, SEEK_END);
        long len = ftell(f);
        fseek(f, 0, SEEK_SET);
        uint8_t* data = malloc((size_t)len);
        size_t got = fread(data, 1, (size_t)len, f);
        fclose(f);
        WavInfo w;
        CHECK(got == (size_t)len && wav_parse(data, got, &w), "%s parses", path);
        CHECK(w.channels == 1 && w.rate == 22050, "%s is 22050 Hz mono", path);
        free(data);
    }
}

int main(void)
{
    test_synthetic();
    test_game_files();
    printf("%s: %d checks, %d failed (wav)\n", s_failures ? "FAILED" : "OK", s_checks, s_failures);
    return s_failures ? 1 : 0;
}
