#pragma once
// Minimal RIFF/WAVE parser (plain C, host-tested). Supports 16-bit PCM, mono or stereo.
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    int channels;        // 1 or 2
    uint32_t rate;       // samples per second
    int bits;            // always 16
    size_t data_offset;  // byte offset of the first sample
    size_t data_len;     // bytes of sample data (whole frames only)
    uint32_t frames;     // data_len / (channels * 2)
} WavInfo;

// False for anything other than a well-formed PCM16 mono/stereo WAV with sample data.
bool wav_parse(const uint8_t* data, size_t len, WavInfo* out);
