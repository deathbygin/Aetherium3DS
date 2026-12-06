#pragma once
// Player settings stored in the save file (settings=music,sfx,0,weave_prompt,visitors,white_outline).
// The third value is unused (it was Reduce motion, since removed) and is always written as 0.
// Older saves have fewer values; weave_prompt and visitors then default to on, white_outline to off.
#define VOLUME_STEP        10
#define VOLUME_MAX         100
#define MUSIC_VOL_DEFAULT  60
#define SFX_VOL_DEFAULT    80

typedef struct {
    int music_vol;  // 0..100, in steps of VOLUME_STEP
    int sfx_vol;
    int weave_prompt;   // 0 or 1: offer to weave when two elements make nothing
    int visitors;       // 0 or 1: visitors come by with requests
    int white_outline;  // 0 or 1: element icons outlined in white instead of the usual dark ink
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
    s->weave_prompt = 1;
    s->visitors = 1;
    s->white_outline = 0;
}
