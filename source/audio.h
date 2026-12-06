#pragma once
// Sound effects and music through ndsp. Sounds are 16-bit PCM WAVs in romfs:/audio,
// loaded into linear memory at start. If the DSP can't start (no dspfirm.cdc on a
// real console) or a file is missing, the game runs silently (or without that sound).
#include <stdbool.h>

typedef enum {
    SFX_PICK,      // picked up an element
    SFX_DROP,      // placed an element on the workspace
    SFX_CLICK,     // button, page turn, menu move
    SFX_COMBINE,   // made a known element
    SFX_DISCOVER,  // made a new element
    SFX_FIZZLE,    // no reaction
    SFX_REMOVE,    // removed from the workspace / cleared
    SFX_HINT,      // used a hint
    SFX_EARN,      // a reward chime (an element received by Share)
    SFX_RUMBLE,    // the ground shaking (a place's fog lifting)
    SFX_SPELL,     // a spell flying at a creature
    SFX_HIT,       // ... and hitting it
    SFX_COUNT
} Sfx;

bool audio_init(void);  // false if there is no sound at all (the game still runs)
void audio_exit(void);
void audio_play(Sfx s);
void audio_music_start(void);
void audio_set_volumes(int music_pct, int sfx_pct);  // 0..100
