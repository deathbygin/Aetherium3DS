#pragma once
// Test builds only (make HWTEST=1, through ctr-hwtest): the link that lets the PC drive and
// watch the game on a real console. In a release, HWT(...) is nothing and none of it is built.
//
// Test builds keep their save under sdmc:/3ds/hwtest/aetherium/, apart from the player's.

#ifdef HWTEST
#include "hwtarget.h"

#define HWT(x) x
#define HWT_SAVE_DIR "sdmc:/3ds/hwtest/aetherium"

// hwtInit with the game's settings; `fields` adds lines to the PC's status.
void hwtest_init(void (*fields)(char* out, size_t n));
#else
#define HWT(x)
#endif
