// Aetherium3DS - main loop.
// Top screen: progress and discoveries (ui_top.c).
// Bottom screen: workspace + tray with drag & drop and a button cursor (play.c).
#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>

#include "colors.h"
#include "game.h"
#include "gfx.h"
#include "play.h"
#include "ui_top.h"

#define FRAME_DT (1.0f / 60.0f)

static GameState s_game;

static int fatal(const char* msg)
{
    consoleInit(GFX_TOP, NULL);
    printf("Aetherium: %s\nPress START to quit.\n", msg);
    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START)
            break;
        gspWaitForVBlank();
    }
    return 1;
}

int main(void)
{
    romfsInit();
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    C3D_RenderTarget* top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget* bottom = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);

    int rc = 0;
    if (!gfx_init() || gfx_icon_count() != ELEMENT_COUNT) {
        rc = fatal("icon sheet missing or out of date.");
    } else {
        game_new(&s_game);
        ui_top_init(&s_game);
        play_init(&s_game);

        while (aptMainLoop()) {
            hidScanInput();
            u32 down = hidKeysDown(), held = hidKeysHeld(), up = hidKeysUp();
            if (down & KEY_START)
                break;
            play_input(down, held, up);
            play_update(FRAME_DT);
            ui_top_update(FRAME_DT);

            C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
            gfx_begin_frame();

            C2D_TargetClear(top, C_TOP_B);
            C2D_SceneBegin(top);
            ui_top_draw();

            C2D_TargetClear(bottom, C_WORK);
            C2D_SceneBegin(bottom);
            play_draw();

            C3D_FrameEnd(0);
        }
    }

    gfx_exit();
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    romfsExit();
    return rc;
}
