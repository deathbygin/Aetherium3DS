// Aetherium3DS - main loop.
// Top screen: progress and discoveries (ui_top.c).
// Bottom screen: workspace + tray with drag & drop and a button cursor (play.c).
// Progress is saved to the SD card (save.c) on every new discovery, every
// WS_SAVE_DELAY seconds after the workspace changes, and when suspended or closed.
#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>

#include "colors.h"
#include "game.h"
#include "gfx.h"
#include "menu.h"
#include "play.h"
#include "save.h"
#include "ui_top.h"

#define FRAME_DT      (1.0f / 60.0f)
#define WS_SAVE_DELAY 20.0f
#define SAVE_PATH     "sdmc:/3ds/Aetherium3DS/save.dat"

static GameState s_game;
static SaveData s_save;        // scratch for loading/saving (too big for the stack)
static int s_saved_count = -1; // discoveries in the last successful save
static bool s_ws_dirty;
static float s_since_save;
static bool s_save_warned;
static aptHookCookie s_apt_hook;

static void save_now(void)
{
    s_save.game = s_game;
    play_snapshot_workspace(&s_save.ws);
    if (save_write_file(SAVE_PATH, &s_save)) {
        s_saved_count = s_game.count;
        s_ws_dirty = false;
        s_save_warned = false;
    } else if (!s_save_warned) {
        ui_top_toast("Could not save to the SD card.");
        s_save_warned = true;
    }
    s_since_save = 0;
}

static void save_if_needed(void)
{
    s_ws_dirty |= play_take_dirty();
    if (s_game.count != s_saved_count || s_ws_dirty)
        save_now();
}

static void on_apt_event(APT_HookType hook, void* param)
{
    (void)param;
    if (hook == APTHOOK_ONSUSPEND || hook == APTHOOK_ONSLEEP || hook == APTHOOK_ONEXIT)
        save_if_needed();
}

static void start_game(void)
{
    SaveStatus status = save_read_file(SAVE_PATH, &s_save);
    if (status == SAVE_OK) {
        s_game = s_save.game;
        play_init(&s_game, &s_save.ws);
        ui_top_init(&s_game);
        ui_top_show_latest(s_game.order[s_game.count - 1]);
        ui_top_toast("Welcome back! %d of %d elements discovered.", s_game.count, ELEMENT_COUNT);
        s_saved_count = s_game.count;
        return;
    }
    game_new(&s_game);
    play_init(&s_game, NULL);
    ui_top_init(&s_game);
    s_saved_count = -1;  // write the first save straight away
    if (status == SAVE_CORRUPT)
        ui_top_toast("Save damaged: new game started (old file kept as .bak).");
}

static void new_game(void)
{
    game_new(&s_game);
    play_init(&s_game, NULL);
    ui_top_init(&s_game);
    save_now();
    ui_top_toast("A fresh start. Good luck!");
}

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
        start_game();
        aptHook(&s_apt_hook, on_apt_event, NULL);

        bool quit = false;
        while (!quit && aptMainLoop()) {
            hidScanInput();
            u32 down = hidKeysDown(), held = hidKeysHeld(), up = hidKeysUp();

            if (menu_is_open()) {
                switch (menu_input(down)) {
                case MENU_NEW_GAME: new_game(); break;
                case MENU_QUIT:     quit = true; break;
                default:            break;
                }
            } else if (down & KEY_START) {
                play_cancel();
                menu_open();
            } else {
                play_input(down, held, up);
            }
            play_update(FRAME_DT);
            ui_top_update(FRAME_DT);

            // Autosave
            s_since_save += FRAME_DT;
            s_ws_dirty |= play_take_dirty();
            if (s_game.count != s_saved_count || (s_ws_dirty && s_since_save >= WS_SAVE_DELAY))
                save_now();

            C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
            gfx_begin_frame();

            C2D_TargetClear(top, C_TOP_B);
            C2D_SceneBegin(top);
            ui_top_draw();

            C2D_TargetClear(bottom, C_WORK);
            C2D_SceneBegin(bottom);
            play_draw();
            menu_draw();

            C3D_FrameEnd(0);
        }

        save_if_needed();
        aptUnhook(&s_apt_hook);
    }

    gfx_exit();
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    romfsExit();
    return rc;
}
