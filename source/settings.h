#pragma once
// Player settings stored in the save file (settings=music,sfx,reduce_motion,weave_prompt).
// Older saves have fewer values; reduce_motion then defaults to off, weave_prompt to on.
#define VOLUME_STEP        10
#define VOLUME_MAX         100
#define MUSIC_VOL_DEFAULT  60
#define SFX_VOL_DEFAULT    80

typedef struct {
    int music_vol;  // 0..100, in steps of VOLUME_STEP
    int sfx_vol;
    int reduce_motion;  // 0 or 1: no drifting dust, glints or pulsing; smaller effects
    int weave_prompt;   // 0 or 1: offer to weave when two elements make nothing
} Settings;

static inline int settings_clamp_volume(int v)
{
    v = (v + VOLUME_STEP / 2) / VOLUME_STEP * VOLUME_STEP;  // nearest step (v >= 0)
    return v < 0 ? 0 : v > VOLUME_MAX ? VOLUME_MAX : v;
}

static inline void settings_default(Settings* s)
{
    s->music_vol = MUSIC_VOL_DEFAULT;
    s->sfx_vol = SFX_VOL_DEFAULT;
    s->reduce_motion = 0;
    s->weave_prompt = 1;
}
