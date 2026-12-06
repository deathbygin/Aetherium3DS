#include "audio.h"

#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "wav.h"

#define MUSIC_CH     0
#define SFX_CH_FIRST 1
#define SFX_CH_COUNT 7
#define MAX_WAV_SIZE (8 * 1024 * 1024)

typedef struct {
    s16* samples;  // linear memory
    u32 frames;
    u32 rate;
    int channels;
} Sound;

static const char* const k_sfx_files[SFX_COUNT] = {
    "pick", "drop", "click", "combine", "discover", "fizzle", "remove", "hint", "earn", "rumble", "spell", "hit",
};

// Per-sound loudness trim so effects sit well together (1.0 = as authored).
static const float k_sfx_gain[SFX_COUNT] = {
    0.7f, 0.8f, 0.6f, 0.9f, 1.0f, 0.8f, 0.7f, 0.9f, 0.9f, 1.0f, 0.7f, 0.9f,
};

static bool s_ok;
static Sound s_sfx[SFX_COUNT];
static Sound s_music;
static ndspWaveBuf s_sfx_buf[SFX_CH_COUNT];
static ndspWaveBuf s_music_buf;
static int s_next_ch;
static float s_music_vol = 0.6f;
static float s_sfx_vol = 0.8f;

static bool load_wav(const char* name, Sound* out)
{
    memset(out, 0, sizeof(*out));
    char path[64];
    snprintf(path, sizeof(path), "romfs:/audio/%s.wav", name);
    FILE* f = fopen(path, "rb");
    if (!f)
        return false;
    bool ok = false;
    u8* file = NULL;
    long len = -1;
    if (fseek(f, 0, SEEK_END) == 0)
        len = ftell(f);
    if (len > 0 && len <= MAX_WAV_SIZE && fseek(f, 0, SEEK_SET) == 0) {
        file = malloc((size_t)len);
        if (file && fread(file, 1, (size_t)len, f) == (size_t)len) {
            WavInfo w;
            if (wav_parse(file, (size_t)len, &w)) {
                out->samples = linearAlloc(w.data_len);
                if (out->samples) {
                    memcpy(out->samples, file + w.data_offset, w.data_len);
                    DSP_FlushDataCache(out->samples, w.data_len);
                    out->frames = w.frames;
                    out->rate = w.rate;
                    out->channels = w.channels;
                    ok = true;
                }
            }
        }
    }
    free(file);
    fclose(f);
    return ok;
}

static void free_sound(Sound* s)
{
    if (s->samples)
        linearFree(s->samples);
    memset(s, 0, sizeof(*s));
}

// Perceived loudness is roughly logarithmic; squaring the slider feels more even.
static float curve(int pct)
{
    float v = (pct < 0 ? 0 : pct > 100 ? 100 : pct) / 100.0f;
    return v * v;
}

static void set_channel(int ch, const Sound* s, float vol)
{
    float mix[12] = {0};
    mix[0] = mix[1] = vol;  // front left / right
    ndspChnReset(ch);
    ndspChnSetInterp(ch, NDSP_INTERP_LINEAR);
    ndspChnSetRate(ch, (float)s->rate);
    ndspChnSetFormat(ch, s->channels == 2 ? NDSP_FORMAT_STEREO_PCM16 : NDSP_FORMAT_MONO_PCM16);
    ndspChnSetMix(ch, mix);
}

bool audio_init(void)
{
    if (R_FAILED(ndspInit()))
        return false;
    s_ok = true;
    ndspSetOutputMode(NDSP_OUTPUT_STEREO);
    bool any = false;
    for (int i = 0; i < SFX_COUNT; i++)
        any |= load_wav(k_sfx_files[i], &s_sfx[i]);
    any |= load_wav("music", &s_music);
    return any;
}

void audio_exit(void)
{
    if (!s_ok)
        return;
    for (int ch = 0; ch < SFX_CH_FIRST + SFX_CH_COUNT; ch++)
        ndspChnWaveBufClear(ch);
    for (int i = 0; i < SFX_COUNT; i++)
        free_sound(&s_sfx[i]);
    free_sound(&s_music);
    ndspExit();
    s_ok = false;
}

void audio_play(Sfx id)
{
    if (!s_ok || (unsigned)id >= SFX_COUNT || !s_sfx[id].samples || s_sfx_vol <= 0)
        return;
    // Prefer an idle channel; otherwise take the oldest one round-robin.
    int slot = -1;
    for (int i = 0; i < SFX_CH_COUNT; i++) {
        int c = (s_next_ch + i) % SFX_CH_COUNT;
        if (!ndspChnIsPlaying(SFX_CH_FIRST + c)) {
            slot = c;
            break;
        }
    }
    if (slot < 0)
        slot = s_next_ch;
    s_next_ch = (slot + 1) % SFX_CH_COUNT;

    int ch = SFX_CH_FIRST + slot;
    const Sound* s = &s_sfx[id];
    ndspChnWaveBufClear(ch);
    set_channel(ch, s, s_sfx_vol * k_sfx_gain[id]);
    ndspWaveBuf* wb = &s_sfx_buf[slot];
    memset(wb, 0, sizeof(*wb));
    wb->data_pcm16 = s->samples;
    wb->nsamples = s->frames;
    ndspChnWaveBufAdd(ch, wb);
}

void audio_music_start(void)
{
    if (!s_ok || !s_music.samples || ndspChnIsPlaying(MUSIC_CH))
        return;
    set_channel(MUSIC_CH, &s_music, s_music_vol);
    memset(&s_music_buf, 0, sizeof(s_music_buf));
    s_music_buf.data_pcm16 = s_music.samples;
    s_music_buf.nsamples = s_music.frames;
    s_music_buf.looping = true;
    ndspChnWaveBufAdd(MUSIC_CH, &s_music_buf);
}

void audio_set_volumes(int music_pct, int sfx_pct)
{
    s_music_vol = curve(music_pct);
    s_sfx_vol = curve(sfx_pct);
    if (!s_ok)
        return;
    float mix[12] = {0};
    mix[0] = mix[1] = s_music_vol;
    ndspChnSetMix(MUSIC_CH, mix);  // takes effect on the running loop
}
