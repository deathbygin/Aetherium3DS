// Test builds only: see hwtest_glue.h. An empty file in a release.
#ifdef HWTEST
#include "hwtest_glue.h"

#include "audio.h"

// ctr-hwtest's console side, built into this object (it includes hwlink.c)
#include "hwtarget.c"

void hwtest_init(void (*fields)(char* out, size_t n))
{
    static HwtConfig config;
    config.project = "aetherium";
    config.fields = fields;
    config.beforeExit = audio_exit;
    hwtInit(&config);
}

// Scripted input from the PC reaches every hidKeys* and hidTouchRead call in the game: the
// test build links with --wrap for these (see the Makefile), so they read what hidScanInput
// worked out here, the console's own input plus the script's.
void __real_hidScanInput(void);
u32 __real_hidKeysHeld(void);
void __real_hidTouchRead(touchPosition* pos);

static u32 s_held, s_prev, s_down, s_up;
static touchPosition s_touch;

void __wrap_hidScanInput(void)
{
    __real_hidScanInput();
    u32 held = __real_hidKeysHeld();
    touchPosition t;
    __real_hidTouchRead(&t);
    hwtInput(&held, NULL, NULL, &t);
    s_down = held & ~s_prev;
    s_up = s_prev & ~held;
    s_prev = s_held = held;
    s_touch = t;
}

u32 __wrap_hidKeysHeld(void)
{
    return s_held;
}

u32 __wrap_hidKeysDown(void)
{
    return s_down;
}

u32 __wrap_hidKeysUp(void)
{
    return s_up;
}

void __wrap_hidTouchRead(touchPosition* pos)
{
    *pos = s_touch;
}
#endif
