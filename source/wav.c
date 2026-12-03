#include "wav.h"

#include <string.h>

static uint32_t rd32(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }
static uint16_t rd16(const uint8_t* p) { return (uint16_t)(p[0] | (p[1] << 8)); }

bool wav_parse(const uint8_t* data, size_t len, WavInfo* out)
{
    memset(out, 0, sizeof(*out));
    if (!data || len < 12 || memcmp(data, "RIFF", 4) != 0 || memcmp(data + 8, "WAVE", 4) != 0)
        return false;

    bool have_fmt = false, have_data = false;
    size_t pos = 12;
    while (pos + 8 <= len) {
        const uint8_t* ck = data + pos;
        uint32_t size = rd32(ck + 4);
        size_t body = pos + 8;
        size_t avail = len - body;
        if (memcmp(ck, "fmt ", 4) == 0) {
            if (size < 16 || size > avail)
                return false;
            uint16_t format = rd16(data + body);
            out->channels = rd16(data + body + 2);
            out->rate = rd32(data + body + 4);
            out->bits = rd16(data + body + 14);
            // 1 = PCM; 0xFFFE = WAVE_FORMAT_EXTENSIBLE (accepted when the rest matches PCM16)
            if ((format != 1 && format != 0xFFFE) || out->bits != 16 || out->channels < 1 ||
                out->channels > 2 || out->rate < 1000 || out->rate > 96000)
                return false;
            have_fmt = true;
        } else if (memcmp(ck, "data", 4) == 0) {
            out->data_offset = body;
            out->data_len = size > avail ? avail : size;  // tolerate a truncated last chunk
            have_data = true;
            break;
        }
        if (size > avail)
            return false;
        pos = body + size + (size & 1);  // chunks are word-aligned
    }
    if (!have_fmt || !have_data)
        return false;
    size_t frame = (size_t)out->channels * 2;
    out->data_len -= out->data_len % frame;
    out->frames = (uint32_t)(out->data_len / frame);
    return out->frames > 0;
}
