#pragma once
// Theme tokens: the "Alchemist's Workbench" look (see art/UI_DIRECTIONS.md).
// Screens never use raw colours or shape numbers: they take them from here, or draw
// through the components in ui.h, which take them from here.
#include "gfx.h"

// --- Surfaces ---------------------------------------------------------------------------
#define T_WOOD          RGB(58, 36, 23)     // the desk (top screen; also wood.png)
#define T_WOOD_DARK     RGB(35, 21, 9)
#define T_FELT          RGB(34, 54, 45)     // the work mat (bottom screen; also felt.png)
#define T_PARCH         RGB(232, 214, 174)  // paper cards
#define T_PARCH_EDGE    RGB(205, 179, 134)  // ruled inner frame, folded corner
#define T_PARCH_RIM     RGB(140, 106, 62)   // card outline
#define T_BRASS         RGB(212, 165, 69)
#define T_BRASS_LIGHT   RGB(243, 215, 136)
#define T_BRASS_DARK    RGB(138, 100, 36)
#define T_LEATHER       RGB(90, 58, 36)     // buttons
#define T_LEATHER_DARK  RGB(68, 42, 25)     // pressed buttons
#define T_TOGGLE_ON     RGB(212, 165, 69)   // a toggle button that is on (brass)
#define T_TOGGLE_ON_DN  RGB(184, 138, 52)   // ... pressed
#define T_TOGGLE_ON_INK RGB(58, 42, 28)     // its label (ink)
#define T_LEATHER_DIM   RGB(62, 44, 32)     // disabled buttons
#define T_WELL          RGB(30, 20, 13)     // recessed slots
#define T_WELL_DEEP     RGB(18, 11, 6)
#define T_WELL_LIP      RGB(107, 74, 46)
#define T_SEAL          RGB(168, 50, 42)    // wax seal on dialogs
#define T_SEAL_DARK     RGB(110, 29, 23)
#define T_SEAL_LIGHT    RGB(201, 85, 75)

// --- Ink ----------------------------------------------------------------------------------
// On paper:
#define T_INK           RGB(58, 42, 28)
#define T_INK_DIM       RGB(122, 99, 74)
#define T_INK_RED       RGB(142, 47, 34)    // headings, recipes, emphasis
#define T_INK_FAINT     RGB(156, 134, 106)  // lore quotes: faded ink
// On wood, felt and leather:
#define T_CREAM         RGB(246, 231, 198)
#define T_CREAM_DIM     RGB(205, 187, 152)
#define T_CREAM_FAINT   RGB(160, 140, 110)
#define T_GLOW          RGB(243, 215, 136)  // messages and highlights (brass light)
#define T_DANGER        RGB(194, 71, 58)    // rim of destructive buttons
#define T_DANGER_INK    RGB(244, 201, 180)

// --- Effects ------------------------------------------------------------------------------
#define T_SHADOW        RGBA(0, 0, 0, 100)  // drop shadows under cards and buttons
#define T_SHADOW_SOFT   RGBA(0, 0, 0, 60)
#define T_SCRIM         RGBA(24, 12, 4, 165)  // behind dialogs
#define T_FADE(a)       RGBA(14, 8, 3, (a))   // scene fades
#define T_OUTLINE       RGB(24, 18, 34)     // matches the icon outline (cursor)
#define T_TEXT_SHADOW   RGBA(0, 0, 0, 170)
#define T_GLOW_A(a)     RGBA(243, 215, 136, (a))  // fading messages
#define T_RAYS_A(a)     RGBA(212, 165, 69, (a))   // discovery rays
#define T_CANDLE_A(a)   RGBA(255, 196, 110, (a))  // the title orb's glow
#define T_CANDLE_CORE   RGBA(255, 241, 200, 235)
#define T_MOTE_A(a)     RGBA(255, 228, 170, (a))  // dust motes over the desk
#define T_SHEEN_A(a)    RGBA(255, 250, 220, (a))  // glints and knob highlights on brass
#define T_INSET         RGBA(0, 0, 0, 90)         // inner shadow of a pressed button
#define T_CHIP_INK      RGB(255, 244, 222)        // text on category chips
// 0xRRGGBB values for fx_burst
#define T_RGB_DUST      0xB89A72  // removed items puff into wood dust
#define T_RGB_SPARK     0xFFF1C8  // pale sparks in every burst
#define T_RGB_CHIP_EDGE 0x000000  // category chips: rim darkened towards this
#define T_RGB_CHIP_FILL 0x281408  // and the fill, slightly

// --- Aether (the weaving currency) ---------------------------------------------------------
#define T_AETHER        RGB(118, 84, 196)     // the gem
#define T_AETHER_LIGHT  RGB(196, 176, 255)    // its lit facet
#define T_AETHER_DARK   RGB(54, 32, 108)      // its outline and shaded facet
#define T_AETHER_INK    RGB(86, 54, 152)      // the amount, on paper
#define T_AETHER_GLOW_A(a) RGBA(196, 176, 255, (a))  // the gem's flash when Aether is earned
#define T_PRICE_BG      RGBA(18, 11, 6, 220)  // the tag behind an element's price on the palette
#define T_PRICE_INK     RGB(246, 231, 198)    // the price
#define T_PRICE_SHORT   RGB(240, 118, 96)     // a price the player can't pay yet

// Weaving
#define T_WEAVE_THREAD_A(a) RGBA(170, 130, 255, (a))  // threads and the rune circle
#define T_WEAVE_FLASH_A(a)  RGBA(244, 238, 255, (a))  // the flash as the element forms
#define T_QR_PAPER      RGB(255, 255, 255)    // QR codes scan best as plain black on white
#define T_CAMERA_BG     RGB(12, 8, 4)         // around the camera picture

// --- Visitors ---------------------------------------------------------------------------
// (Their own pixel colours are in tools/gen_visitor.py; the scarf comes from data/visitors.csv.)
#define T_BUBBLE_SHADOW RGB(18, 30, 24)       // under the speech bubble, on the felt
#define T_SILHOUETTE    RGB(36, 54, 46)       // a visitor not met yet (Guestbook, on the felt)

// --- The Mystic's Shack (shack.c) -----------------------------------------------------------
#define T_RGB_COIN_BURST   0xF2C94C   // the coins' sparks as they turn to Aether
#define T_RGB_CRYSTAL      0x78C8FF   // and the staff crystal's
#define T_CRYSTAL_GLOW_A(a) RGBA(120, 200, 255, (a))  // the crystal on the Mystic's staff
#define T_CRYSTAL_CORE_A(a) RGBA(226, 246, 255, (a))
#define T_MYSTIC_EYES_A(a)  RGBA(255, 224, 122, (a))  // his eyes, kindling in the hood

// --- The Map (map.c) ------------------------------------------------------------------------
#define T_MAP_VEIL      RGBA(22, 14, 8, 140)      // over a locked place's building
#define T_MAP_GLOW_A(a) RGBA(255, 246, 200, (a))  // the highlighted place: the line hugging its edges
#define T_MAP_HALO_A(a) RGBA(255, 196, 70, (a))   // ... and the warm halo just outside it
#define T_FOG_A(a)      RGBA(206, 222, 218, (a))  // the fog drifting off a revealed place
// The Map's small signs of life (map_fx.c)
#define T_MAP_WISP_A(a)  RGBA(190, 236, 255, (a))  // wisps of magic off the Scrying Pool: pale blue
#define T_MAP_WISP2_A(a) RGBA(214, 196, 255, (a))  // ... and lilac
#define T_MAP_GLINT_A(a) RGBA(250, 254, 255, (a))  // light catching the water
#define T_MAP_SPARK_A(a) RGBA(236, 214, 255, (a))  // the twinkle on the Aetherium's spire
#define T_MAP_SMOKE_A(a) RGBA(200, 200, 196, (a))  // the Shack's chimney smoke
#define T_MAP_ASH_A(a)   RGBA(178, 172, 164, (a))  // smoke off the Battlefield's crater
#define T_MAP_EMBER_A(a) RGBA(255, 150, 60, (a))   // ... and its embers
#define T_MAP_GUST_A(a)  RGBA(255, 255, 255, (a))  // a gust of wind
#define T_MAP_LEAF_A(a)  RGBA(150, 190, 70, (a))   // leaves it carries
#define T_MAP_LEAF2_A(a) RGBA(216, 150, 60, (a))
#define T_MAP_BIRD_A(a)  RGBA(34, 30, 34, (a))     // birds (and the Battlefield's crow)

// --- The Battlefield ----------------------------------------------------------------------
#define T_CHOSEN        RGB(142, 47, 34)      // the ring round the chosen one of a pair of buttons
#define T_ENERGY        RGB(255, 206, 72)     // the bolt and the energy bar
#define T_ENERGY_LIGHT  RGB(255, 243, 186)
#define T_ENERGY_DARK   RGB(132, 78, 18)
#define T_ENERGY_LOW    RGB(240, 118, 96)     // not enough for a spell
#define T_HP            RGB(196, 56, 44)      // a creature's hit points
#define T_HP_LIGHT      RGB(242, 122, 100)
#define T_HP_LOST       RGB(255, 226, 170)    // the part just lost, before it drains away
#define T_HP_BACK       RGB(44, 20, 14)
#define T_STAGE_SKY     RGB(44, 36, 60)       // the backdrop behind the creature: dusk
#define T_STAGE_HAZE    RGB(112, 74, 62)
#define T_STAGE_GROUND  RGB(70, 50, 36)
#define T_STAGE_SOIL    RGB(46, 32, 24)
#define T_HIT_INK       RGB(255, 246, 228)    // the damage number
#define T_HIT_WEAK      RGB(255, 204, 60)     // WEAK
#define T_HIT_RESIST    RGB(176, 184, 196)    // RESIST
#define T_HIT_EDGE      RGB(34, 16, 10)       // their outline
#define T_CREATURE_FLASH RGB(255, 255, 255)   // a creature hit
#define T_LANTERN_GLOW_A(a) RGBA(255, 176, 72, (a))  // the Lantern Ghoul's lantern
#define T_LANTERN_CORE_A(a) RGBA(255, 232, 150, (a))
#define T_RGB_GHOST_MOTE 0xBFEAF2             // motes drifting off Corvin's ghost
#define T_WEAK_CHIP     RGB(214, 150, 30)     // a found weakness on its card
#define T_RESIST_CHIP   RGB(110, 118, 132)

// The Market
#define T_AWNING_RED    RGB(168, 62, 48)   // stall awnings (the map's market: red, blue and cream)
#define T_AWNING_BLUE   RGB(74, 112, 146)
#define T_AWNING_CREAM  RGB(238, 228, 202)
#define T_SOLD_VEIL     RGBA(232, 214, 174, 150)  // a sold stall, faded under its stamp
#define T_BUBBLE        RGB(252, 247, 233)  // the shopkeeper's speech bubble
#define T_BUBBLE_RIM    RGB(150, 118, 84)
#define T_LOCK          RGB(196, 154, 64)         // a padlock (brass)
#define T_LOCK_DARK     RGB(92, 62, 24)
#define T_LOCK_LIGHT    RGB(240, 210, 130)
#define T_COIN          RGB(232, 186, 64)     // a Play Coin
#define T_COIN_LIGHT    RGB(255, 228, 140)
#define T_COIN_DARK     RGB(150, 104, 28)
#define T_CHECK_LIGHT   RGB(226, 216, 196)    // sprite editor: transparent pixels
#define T_CHECK_DARK    RGB(204, 192, 170)
#define T_TOOL_YELLOW   RGB(248, 176, 48)     // tool pictures
#define T_TOOL_PINK     RGB(240, 154, 184)
#define T_TOOL_BLUE     RGB(90, 140, 230)
#define T_TOOL_GRAPHITE RGB(74, 68, 88)

// --- Shape --------------------------------------------------------------------------------
#define T_R_CARD        5   // corner radius of paper cards
#define T_R_SLOT        8   // slots and wells
#define T_R_PANEL       8   // the Palette button and other brass plates
#define T_SHADOW_Y      3   // card shadow offset
#define T_BTN_SHADOW_Y  2   // button shadow offset
#define T_PRESS_DEPTH   1   // how far a pressed button sinks
#define T_DOG_EAR       10  // folded corner on cards
#define T_PIN_R         3   // brass pins on cards

// --- Motion -------------------------------------------------------------------------------
#define T_PRESS_IN      0.04f  // s to press down
#define T_PRESS_OUT     0.12f  // s to spring back
#define T_FOCUS_TIME    0.15f  // s for focus glow to fade in or out
#define T_GLINT_PERIOD  2.6f   // s between brass glints on the focused control
#define T_MOTES         18     // dust motes drifting over the desk
