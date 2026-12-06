# Aetherium3DS

[![Watch the Aetherium trailer on YouTube (30 s)](media/trailer_thumbnail.jpg)](https://youtu.be/fOAzFL5_pF4)

*[Watch the trailer on YouTube](https://youtu.be/fOAzFL5_pF4) (30 s, recorded in the Azahar emulator).*

A 3DS homebrew game about combining elements to discover new ones. See [PLAN.md](PLAN.md) for the roadmap
and [art/STYLE_GUIDE.md](art/STYLE_GUIDE.md) for the icon style.

## Build

Requires devkitPro with devkitARM, libctru, citro2d/citro3d and tex3ds (`3ds-dev` group).

From an MSYS2 shell in the project folder:

```sh
make          # builds Aetherium3DS.3dsx
make cia      # also builds Aetherium3DS.cia (installable, with HOME menu icon and banner)
make clean
```

Or from PowerShell:

```powershell
C:\msys64\usr\bin\bash.exe -lc "cd /c/Projects/Aetherium3DS && make"
```

Other targets:

```sh
make test         # host unit tests for the element database (MinGW gcc)
make check-data   # validate data/*.csv without generating anything
```

**Audio:** sound effects and the music loop in `romfs/audio/` are made by `python tools/gen_audio.py`
(Windows Python, needs numpy). Any of them can be replaced by your own 16-bit PCM WAV (mono or stereo, any sample rate).
On a real 3DS, sound needs `sdmc:/3ds/dspfirm.cdc` (dumped with DSP1); without it the game runs silently.

## Element data

Game content lives in `data/`:

| File | Columns |
|---|---|
| `categories.csv` | `id,name,color` (`#RRGGBB`, also used for placeholder icons) |
| `traits.csv` | `id,name,missing` (the hidden types visitors ask for; `missing` finishes a near miss: "Close, but it isn't warm.") |
| `elements.csv` | `id,name,category,base,description,traits` (row order = element id = icon index; `traits`: type ids, space-separated) |
| `recipes.csv` | `a,b,result` (unordered pair; `a` may equal `b`) |
| `visitors.csv` | `id,name,job,scarf` (`job` = the element that brings them, empty for the Wanderer; `scarf` = `#RRGGBB`) |
| `requests.csv` | `id,visitor,chain,step,text,answers,best,thanks` (answers: element ids, `@category`, `@woven`, `#type` or `#type+#type` for all of them, space-separated) |

`make` runs `tools/gen_elements.py`, which validates the data and generates `source/elements_ids.h`,
`source/elements_data.c` and `gfx/element_icons.t3s`. The build fails on errors such as unknown ids, a pair defined twice,
a recipe that yields one of its own ingredients, an element with no recipe or one that can't be reached from the base
elements, a name over 14 characters, a description over 64 characters, or a missing icon. Dead-end elements produce a warning.
It also generates `source/visitors_data.c` from the visitor CSVs and checks them: every answer is a real element,
category, type or `@woven`, the best answer is one of the answers (or has their types), storyline steps run 1..n for one visitor, and every
visitor has at least 6 requests of their own outside storylines. `tools/gen_visitor.py` (also run by `make`) writes
the visitors' pixel art, `source/visitor_art.c`: one hooded sprite in 12 poses and a hat per visitor;
`python tools/gen_visitor.py --preview out.png` (Windows Python, Pillow) draws them all for review.

**Icons:** every element has a drawn Style A icon. Most are designed in code in `tools/icon_art*.py` (shapes and
colours, rendered by `tools/icon_lib.py`) and written to `gfx/icons_gen/`. `icon_art.py` holds the palette, the
shared helpers and the first 100; the rest are split by theme: `icon_art_world.py` (land, rocks, water, weather, sky),
`icon_art_life.py` (plants and crops), `icon_art_creatures.py` (animals), `icon_art_people.py` (workers, food),
`icon_art_things.py` (crafts and tools) and `icon_art_places.py` (buildings, transport, machines). A hand-made `gfx/icons/<id>.png` always
wins (Fire, Water, Steam and Life are hand-finished). After adding or changing an element, add its design to
the matching `icon_art*.py`, run `python tools/gen_icons.py` with Windows Python (needs Pillow + numpy), then `make`.
`gen_icons.py` also writes `art/icons_preview.png`, a sheet of every icon at 3× and 1× for review.
There are no letter placeholders: an element without a design or a final icon fails the build.

**Text:** text of size 16 and below is drawn with an original pixel font (7 px capitals, 1:1, no scaling), so it stays
sharp on the 3DS screens; larger text (titles, element names) uses the system font. The glyphs are drawn in
`tools/gen_pixel_font.py`, which writes `gfx/font_px.png`, `source/pxfont_glyphs.h` and `art/font_px_preview.png`.
To add a character, draw it there, add it to `CHARS`, run the script with Windows Python, then `make`.

**Look (the "Alchemist's Workbench" theme):** the top screen is a wooden desk with paper cards, the bottom screen a
felt work mat with a shelf for the toolbar; buttons are leather pills with brass rims, slots are recessed wells.
Every colour, radius and timing is a token in `source/theme.h`, and screens draw only through the components in
`source/ui.c` (cards, ribbons, buttons, wells, fields, sliders, dialogs), so nothing is styled one-off. The wood,
felt and shelf textures are made by `python tools/gen_ui_art.py` (writes `gfx/ui/*.png` and `gfx/ui_art.t3s`).
How the direction was chosen: `art/UI_DIRECTIONS.md`.

**Title logo:** "Aetherium" on the title screen is an original hand-drawn script, not a font: the pen paths are
placed by hand in `tools/gen_logo.py` and drawn with a broad calligraphy nib (cream with an oxblood edge and a
soft drop shadow). The script writes `gfx/logo/logo.png` and `gfx/logo.t3s`; run it with Windows Python, then
`make`. It can also draw three other styles (`art/logo_preview.png`, `art/logo_options.png`); change `CHOSEN` to
switch.

## Run

- **.3dsx:** open it in Azahar (File → Load File), or copy it to `sdmc:/3ds/` and start it from the Homebrew Launcher.
- **.cia:** install it with FBI (or Azahar: File → Install CIA). It then appears on the HOME menu with its own icon
  and banner. Both versions share the same save file.

The game opens on a title screen; tap or press A to continue, START to quit.

## Testing on a real 3DS

[ctr-hwtest](https://codeberg.org/NattensMadrigal/ctr-hwtest) (AGPL) drives a test build on a console over Wi-Fi:
installing, scripted button and touch input, screenshots, status and crash reports. `hwtest.json` describes this
project; its `build` runs `make HWTEST=1 HWLINK=<ctr-hwtest checkout>`, which makes `Aetherium3DS-hwtest.3dsx` in
`build-hwtest/`. A release never contains any of it: `source/hwtest_glue.c` is empty without `HWTEST`, and the
`HWT(...)` hooks in `main.c` are nothing. A test build:

- keeps its save under `sdmc:/3ds/hwtest/aetherium/`, apart from the player's;
- reports `scene`, `discovered`, `aether` and `woven` in its status;
- takes scripted input through wrapped `hidScanInput`, `hidKeys*` and `hidTouchRead` calls.

Test builds embed ctr-hwtest's private `token.local`: never share them.

## Release

1. Bump `APP_VERSION` in the `Makefile` (it is shown on the title screen and stored in the CIA).
2. If the base element icons changed, run `python tools/make_app_art.py` (icon.png, CIA banner and jingle).
   The CIA's HOME Menu banner is static: `make cia` builds it with bannertool from `cia/banner.png` and
   `cia/banner.wav`. (Animated 3D banners froze the HOME Menu on a real 3DS, so there is none.)
3. `make test`, then `make cia`, and ship `Aetherium3DS.3dsx`, `Aetherium3DS.smdh` and `Aetherium3DS.cia`
   with `THIRD_PARTY_NOTICES.txt` (the QR libraries' licences ask for it to go with every copy).

The CIA is built by `makerom` and `bannertool` (both in devkitPro's tools) from `cia/app.rsf`, `cia/banner.png`,
`cia/banner.wav` and `icon.png`. Its unique id (`APP_UNIQUE_ID` in the `Makefile`) must stay the same between
versions so that a new CIA installs over the old one.

## Controls

| Input | Action |
|---|---|
| Touch: drag from a toolbar slot | Pull an element onto the workspace |
| Touch: tap a toolbar slot | Place it on the workspace |
| Touch: drag onto another element | Combine them |
| Touch: drag onto the toolbar or Clear | Remove just that element from the workspace |
| Tap Clear | Remove everything from the workspace |
| R, or tap Palette | Open the Palette page (see below) |
| Y, or tap Hint | Use a hint |
| Touch: drag onto the visitor | Give it to them |
| Touch: tap the visitor | They say their request again |
| Touch: drag the visitor | Pick them up: drop them on Clear to send them away; anywhere else they fall and walk back |
| X, or tap the map (top right) | Open the Map (see below) |
| START | Menu: Resume, Info, Guestbook, Music and Sounds volume (Left/Right or tap either half), Weave prompt, Visitors, Icon outline (Dark or White), Start over, Save & quit |

The top screen shows the last element you touched; a new discovery stays there until you touch a different element.

*Icon outline.* Element icons are outlined in dark ink; START → Icon outline switches them to white (and back).
The game swaps the outline's exact colour in the loaded icon atlas (`gfx_set_icon_outline`), so it costs no
extra textures; woven elements keep the colours their player drew. `tools/icon_lib.py` refuses an icon that uses
either outline colour inside its picture.
The toolbar at the bottom has 5 element slots and the Palette button. New discoveries fill empty slots.
The **Palette page** lists every discovered element:

| Input | Action |
|---|---|
| Tap an element, or D-pad | Select it (its details show on the top screen) |
| Drag an element | The page hides while you drag (it picks up as soon as you move): drop it on the workspace to place or combine it, on a toolbar slot to put it there, or on Clear to discard it. The page comes back when you let go |
| A | Put the selected element on the workspace (the page stays open) |
| Drag the right edge, or the gaps between rows | Scroll the list |
| X, then Left/Right and A | Put the selected element in a toolbar slot (B cancels) |
| Tap Sort, or Y | Sort: found order, A–Z, or category |
| Tap the search box, or SELECT | Search by name (tap × to clear) |
| Tap Close or Palette, or B / R / START | Back to the workspace |

**Aether** (the gem on the header ribbon) is the game's money; [ECONOMY.md](ECONOMY.md) has the full rules.
Every element has a price, shown on a small tag in the toolbar and on the Palette page (Fire, Water, Earth
and Air are free). It is paid when the element lands on the workspace from the toolbar or the page; dropping
it on a slot or on Clear is free. A new discovery pays back its full price, remaking a known element pays
nothing, and a failed combination costs 1. A new game starts with 3 free hints; after that each costs 100.

**The Map.** The map button in the workbench's top-right corner (or X) opens the land around the
Aetherium, your home (the workbench, Palette, Guestbook and Info). Each place is a building on the map:
tap it (or D-pad to it) to read its description, a line of lore and its stats on the top screen; tap it
again (or A) to go there. Leaving a place brings you back to the map. Locked places show padlocked, with
how to open them: the Mystic's Shack at 10 discoveries, the Market at 20, the Scrying Pool with the first woven element or
30 discoveries. A toast and a tutorial tip announce a newly opened place. The map picture is traced from
`art/map_source.jpg` by `tools/make_map_art.py` (320x240, one art pixel per screen pixel); the buildings'
boxes there must match `source/places.c`. The same tool writes `source/map_shapes.h`, each building's
hand-traced outline, which the highlight glow and the locked shading follow.

The map is quietly alive (`map_fx.c`), all of it a pixel or a tiny soft puff to sit in the pixel art:
wisps of pale blue and lilac magic rise off the Scrying Pool and light glints on its water; smoke curls
from the Shack's chimney; glints run down the mountain stream; a twinkle of magic lights the Aetherium's
spire every few seconds. Now and then (about every 20 s) a gust of wind streaks across with a curl and a
leaf or two, and rarely (about once a minute) a flock of three to seven birds crosses the map in a loose
V, three pixels each with a faint shadow far below, flapping and gliding. Over the Battlefield the effects
follow the map's two versions: while it's hidden its fog bank slowly breathes and curls of fog drift off
to the east; once revealed, faint smoke and the odd ember rise from the crater and a crow circles above
it (during the reveal they fade in with the picture). Everything is worked out from the time since the
Map opened and a seed that's new each time it opens, so the gusts and birds come at different moments.

*Travellers.* Once visitors come (15 discoveries), the visitors the player has met (the Wanderer, and each
one whose job element is discovered) walk the roads between the places, except one who's at the workbench
now. Each is a 5x6 version of their workbench sprite (5x5 without a hat): white, two dark eyes (none from
behind, walking away up the map), their scarf, and a brim in their hat's colour, with feet that step. They
walk at 5 px/s, fading in and out at the doors, and vanish under the forest where the Pool road runs
beneath it. The roads are point lists traced from the picture (`ROAD_*` in `map_fx.c`): the tower to the
Shack, to the Pool and to the Market, and the Market up to the Pool road. Up to three walk at once, each
lane with its own share of the visitors so nobody is on two roads at once; usually one or two are out.

**The Battlefield's reveal.** The map's bottom-left corner starts in fog. At 50 discoveries (built-in
elements; woven ones don't count) the ground shakes with a rumble and a dialog says "Something is
happening on the map!". Closing it fades both screens to the Map, still shaking, where the fog thickens,
drifts apart and thins out as the Battlefield fades in under it; then the shaking dies away and the
Battlefield is chosen. It plays once (the save's `places=` line keeps it), and waits for a quiet
workbench: no page, place, dialog or drag. Its picture is `gfx/ui/map_battlefield.png`, a patch traced
by `tools/make_map_art.py` from `art/map_source_battlefield.jpg` (the same map with the fog lifted) in
the map's own palette.

**The Battlefield.** Map → Battlefield (once revealed) pits the player against one creature at a time.
The top screen is its stage: the creature on scorched ground, its name, hit points, and a chip for each
type it's weak to or resists (`?` until a spell finds it); a line of lore shows as it arrives. The bottom
screen is the workbench in spell mode: dropping one element onto another doesn't combine them, it weaves
them into a spell that is cast at once. Both elements are used up, and the spell costs 5 energy. The two
icons rise from the bottom of the top screen, fuse, fly at the creature and burst there, each adding its
category's layer (fire flames, water droplets, earth rocks, air swirls, weather lightning, material
shards, life leaves, sky stars, animal claw slashes, people a ring of sparks; two of one category make a
bigger one). The damage number rises from the creature, with WEAK and/or RESIST beside it.

- *Damage:* each element does its price (at least 4), doubled if it has one of the creature's weak types
  and halved if it has a resisted one (both: as it is). Types are the hidden ones visitors ask for.
- *Creatures:* fourteen, drawn from `art/creatures/*_source.jpg` by `tools/make_creature_art.py` (the
  backdrop keyed out: magenta for the first six, the shade read off each picture's border for the rest;
  scaled to fit 300x126, `gfx/creatures.t3x`). The Lantern Ghoul's flame glow is drawn in `battle_ui.c`,
  since its painted glow went with the backdrop. Hit points are their base × (1 + discoveries/100); never
  the same creature twice in a row.

  | Creature | Base HP | Weak to | Resists |
  |---|---|---|---|
  | Goblin Cutthroat | 50 | sharp, bright | stone |
  | Marsh Serpent | 90 | cold, sharp | wet |
  | Skeleton Knight | 110 | healing, stone | sharp |
  | Magma Boar | 100 | wet, cold | hot |
  | Moss Golem | 150 | metal, tool | stone |
  | Crawling Wraith | 70 | bright, precious | cold |
  | Cave Weaver | 80 | hot, bright | sharp |
  | Hollow Scarecrow | 70 | hot, fuel | sharp |
  | Greedy Mimic | 90 | precious, tool | metal |
  | Bark Brute | 140 | hot, tool | wet |
  | Sporeling Shambler | 100 | bright, fuel | wet |
  | Dune Scorpion | 110 | cold, stone | hot |
  | Lantern Ghoul | 90 | wet, drink | bright |
  | Rat King | 75 | food, sweet | stone |
- *Rewards:* a beaten creature pays its full hit points in Aether and leaves 1–3 discovered elements on
  the workbench for free (lost if it's full). Each has a 4% chance of being an undiscovered element that
  one combination makes: it's discovered as it lands (and sold, if the Market wants it). The next
  creature comes about 3 s later.
- *Energy:* up to 100, +1 for each minute by the 3DS clock (also while the game is off; if the clock goes
  back, it starts again from then). The Mystic trades Play Coins for it.

B, X or the map button goes back to the Map; there are no visitors or hints on the Battlefield. The rules
are plain C in `battle.c` (tested); the save keeps them in its `battle=` line.

*Corvin.* On the first visit the ghost of the player's predecessor, Corvin, fades onto the stage before any
creature comes (`art/creatures/ghost_source.jpg`, traced by `tools/make_creature_art.py` with soft alpha
into `creatures.t3x` after the creatures; his staff's glow and drifting motes are drawn in code). A dialog
on the bottom screen gives his six-page rundown of the Battlefield (`g_ghost_lines` in `battle.c`): A or
Next turns the page, B or START skips. When he fades away the first creature arrives. He comes once:
the save keeps it in bit 14 of the `tutorial=` field (`SCENE_GHOST`), which no tip uses.

**The Market.** Map → Market (it opens at 20 discoveries) shows three elements in demand each day.
Each is one the player hasn't found yet but can make right now (both ingredients of one of its recipes
are discovered). Discovering one, wherever the player is, sells it: it pays 5× its price once, with a
toast, and its stall shows Sold out. Stalls that can't be filled show Out of stock. The demand changes
at midnight by the 3DS clock, and once a day Refresh (100 Aether) replaces every stall that hasn't sold.
On the top screen the shopkeeper explains this in a speech bubble: his portrait is traced from
`art/merchant_source.jpg` by `tools/make_merchant_portrait.py`. The rules are plain C in `market.c`
(tested); the save keeps them in its `market=` line.

**The Mystic's Shack.** Map → Mystic's Shack trades the 3DS's own Play Coins (one for every 100 steps
walked, up to 300) for Aether: 5 Aether per coin. Once the Battlefield is revealed he also trades them for
its energy, 5 per coin: an Aether / Energy choice (or X) sits above the amount, and the most he takes is
enough to fill the energy. Pick how many (D-pad: ±1 left/right, ±10 up/down, Y or
All for every coin), then Exchange and confirm. The coins are taken from the system first, then the Aether
is added and the game saves; coins spent here are gone from every game. The count is read from
`/gamecoin.dat` in the shared extdata archive 0xF000000B. Test builds use a stand-in
`sdmc:/3ds/hwtest/aetherium/gamecoin.dat` (120 coins when first made), so a test never spends real coins.
The Mystic's portrait (`gfx/ui/mystic.png`, 72x75 pixels drawn 2x) is traced from `art/mystic_source.jpg` by
`tools/make_mystic_portrait.py`; his glowing crystal and kindling eyes are drawn over it in `shack.c`.

**Info and the tutorial.** START → Info explains the whole game in seven tabs (Basics, Palette, Aether,
Battle, Hints, Visitors, Weaving) of short topics: L/R or tap a tab, Up/Down or tap a topic. A new game opens with a short
tutorial: tips that introduce each part of the game the first time it shows up (placing and combining,
Aether at the first discovery, a failed combination, the Palette, Clear, the first visitor, the Map when
a second place opens, the Scrying Pool when it opens). Placing and combining are notes you follow; the rest are dialogs closed with Got it
(A). Each tip shows once; the save remembers which (`tutorial=` line, one fixed bit per tip, so removing
a tip never shifts the others).

**Weaving.** When two elements make nothing and you have 100 Aether, the game offers to weave something new
from them (turn this off with START → Weave prompt). Name it and describe it (the 3DS keyboard opens when you
tap a field) and pick a category. Next, choose its types (Hot, Food, Metal... any that fit, or none): visitors
ask by type, and this is the only place the game shows them. Then draw its 32x32 picture:

| Editor control | Action |
|---|---|
| Touch the canvas | Draw with the current tool |
| Pencil, eraser, fill, eyedropper | The four tool buttons |
| Square buttons | Brush size 1, 2 or 3 |
| Colour swatches | Pick a colour (the eyedropper picks one from the drawing) |
| Undo / redo buttons, or L / R | Undo or redo a stroke |
| Back, or B | Back to the types |
| Weave! | Spend the 100 Aether and weave it |

The new element takes the place of the pair on the workspace, fills an empty toolbar slot and joins the
Palette page. That pair makes it from then on, and it can be woven with other elements too. Backing out
before Weave! spends nothing. Woven elements earn no Aether and don't count toward "x / 500". Up to 200.
Each woven element is signed with the console's 3DS username (System Settings → Other Settings → Profile;
in Azahar, the emulator's profile name), shown as "Woven by <name>" on its card. Characters the game's font
doesn't have show as "?": it has plain English letters and the common accented letters (À–ÿ, ß, Æ, Ø, Œ,
¡, ¿). Names, descriptions and creators keep Latin accented letters (U+00A1–U+017F) and drop anything else.

**Visitors.** Once you have made 15 discoveries, small hooded visitors start walking in from the bottom right
of the workspace, one at a time, and stand on the toolbar's edge. Each asks for something in a speech bubble
(tap them to hear it again). Most come because you discovered their job (the Farmer after Farmer, the Sailor
after Sailor; the Wanderer comes from the start). A request has several right answers and one they like best,
and is always one you can answer with something you have or can make next (the Wanderer only asks for something you have already discovered). Every element has hidden types
(hot, food, sharp, shelter and so on, 20 in all), and many requests ask by type: "Something hot to eat" takes
anything both hot and food. The game never shows an element's types; a near miss gets a clue instead ("Close,
but I can't eat it."). Drag an element onto them: a right answer pays twice its cost, their favourite five
times its cost. A wrong one costs nothing; they just shake their head. Some visitors have a storyline, a few requests in a row that tell a small story. Send a visitor away by
dropping them on Clear. The more you play, the sooner the next one comes. START → Guestbook shows everyone you
have met, how often you helped them and how far their story has got. START → Visitors turns them off.

**The Scrying Pool** (Map → Scrying Pool) trades woven elements by QR code. Only elements woven from
two of the game's own elements can be shared, so an imported one never needs other woven elements.

- **Send an element:** pick one of your woven elements and confirm. Its name, description, category, recipe,
  creator and picture become a QR code, shown on the top screen and saved as a card (the picture, the name and
  "Woven by <creator>" above the code) to `sdmc:/3ds/Aetherium3DS/Shared/<name>.png`.
- **Receive an element:** point the outer camera at a friend's code, on paper or another screen. The game
  checks that it is an undamaged Aetherium code, that you don't already have the element, that its two
  ingredients don't already make something, and that its name is free. Then it asks "Add?": the element
  joins your collection at once, with no Aether cost, even if you haven't found its ingredients yet. B or
  Cancel leaves the camera. It keeps its creator's name, even when you pass it on again. Codes from before
  creators were added still work; their elements show as "Woven by a friend".

Progress is saved automatically to `sdmc:/3ds/Aetherium3DS/save.dat` (woven elements' pictures go in
`woven/` beside it). In Azahar, that is
`%APPDATA%\Azahar\sdmc\3ds\Aetherium3DS\save.dat`.

## Source modules

| File | Role |
|---|---|
| `main.c` | Init and main loop |
| `game.c` | Discovery state and combine outcomes (plain C, tested) |
| `workspace.c` | Items on the workspace: add, remove, hit-test, spawn spots (plain C, tested) |
| `elements.c` + generated `elements_*` | Element database and recipe lookup (plain C, tested) |
| `save.c` | Save file format, CRC, atomic writes, corruption recovery (plain C, tested) |
| `hints.c` | Hint bank, targets and levels (plain C, tested) |
| `codex.c` | Palette page ordering and found-recipe queries (plain C, tested) |
| `palette.c` | Toolbar slots and name search (plain C, tested) |
| `wav.c` | WAV parser (plain C, tested) |
| `audio.c` | Sound effects and music through ndsp |
| `settings.h` | Volume, Weave prompt, Visitors and Icon outline settings (saved as `settings=music,sfx,0,weave,visitors,outline`) |
| `sprite.c` | The weaving editor's 32x32 drawing: brush, line, flood fill, undo/redo, swatches (plain C, tested) |
| `weave.c` | Weaving: the prompt, the form, the sprite editor and the weaving animation |
| `share.c` | Share codes: packing a woven element (recipe, text, palette-compressed sprite, CRC) and the import checks (plain C, tested) |
| `share_qr.c` | QR codes (qrcodegen), the exported PNG card, and the camera QR reader (quirc) (plain C, tested) |
| `player.c` | The console owner's 3DS username (cfg service), which signs woven elements |
| `share_ui.c` | The Scrying Pool (sharing): picking, the QR display, the camera and the import dialog |
| `visit.c` + generated `visitors_data.c` | Visitors: who comes and when, which requests are open, answers, storylines (plain C, tested) |
| `visitor_ui.c` + generated `visitor_art.c` | The visitor on the workspace: walking, the speech bubble, picking up, falling, reactions |
| `guestbook.c` | Guestbook: every visitor, how often they were helped, their storyline |
| `map.c` | The Map: the places as buildings on a map, their lore and stats |
| `map_fx.c` | The Map's small signs of life: the Pool's wisps, smoke, glints, gusts, birds, the Battlefield's fog or crater, and visitors walking the roads |
| `market.c`, `market_ui.c` | The Market: what's in demand each day and selling it (plain C, tested), and its screens |
| `places.c` | The places: names, lore, buildings' boxes on the map, when each opens or is revealed (plain C, tested) |
| `reveal.c` | A hidden place's reveal: the shaking, the rumble, the dialog and the fade to the Map |
| `shack.c` | The Mystic's Shack: Play Coins into Aether (or the Battlefield's energy), with the Mystic on the top screen |
| `battle.c` | The Battlefield's rules: energy, the creatures, spell damage, rewards and its save line (plain C, tested) |
| `battle_ui.c`, `spell_fx.c` | The Battlefield's top screen: the creature's stage, hit points and hit text, and the spells' flight and bursts |
| `playcoin.c`, `playcoin_fs.c` | Play Coins: the `gamecoin.dat` layout and exchange limits (plain C, tested), and reading and spending them on the console |
| `info.c`, `info_text.c` | Info page: tabs of topics on how the game works (the text is plain data, tested to fit) |
| `tutorial.c`, `tutorial_ui.c` | First-game tutorial: which tip is due (plain C, tested) and the notes and dialogs |
| `palpage.c` | Palette page: all discovered elements, sort, search, picking an element up to drag on the workspace |
| `title.c` | Title screen: the script logo and the orbiting base elements |
| `menu.c` | START menu with volume, weave prompt and visitors settings |
| `play.c` | Bottom screen: palette toolbar, touch drag & drop, drop resolution |
| `ui_top.c` | Top screen: progress, the card for the last touched element or new discovery, hints, messages |
| `theme.h`, `ui.c` | Design tokens and the shared UI components (press and focus animations) |
| `fx.c` | Particle bursts |
| `gfx.c`, `layout.h` | Drawing helpers (rounded shapes, art sheet), pixel-font text (1x, 2x above size 16, 3x above 28; the system font only if the font sheet fails), layout constants |

## Layout

| Path | Contents |
|---|---|
| `source/` | C source, listed below |
| `source/third_party/` | Vendored QR libraries: [qrcodegen](https://github.com/nayuki/QR-Code-generator) (MIT) and [quirc](https://github.com/dlbeer/quirc) (ISC); see its README for versions and licences |
| `data/` | Element, category, recipe, visitor and request CSVs |
| `romfs/audio/` | Sound effects and music (generated WAVs) |
| `gfx/` | Icons (`icons/` final, `icons_gen/` placeholders) and the generated `element_icons.t3s` |
| `cia/` | CIA spec (`app.rsf`), HOME menu banner and jingle |
| `tests/` | Host unit tests (`make test`) |
| `art/` | Style guide and Phase 0 style samples |
| `media/` | The README's thumbnail for the trailer (on YouTube) |
| `tools/` | Python helpers: `gen_elements.py` (data pipeline), `gen_icons.py` + `icon_lib.py` + `icon_art*.py` (icons), `art_explore.py` (style samples), `gen_pixel_font.py` (small-text font), `make_app_art.py` (48×48 `icon.png`, CIA banner and jingle), `gen_audio.py` (sounds and music), `gen_ui_art.py` (wood, felt and shelf textures), `gen_logo.py` (title logo), `ui_mockups.py` (the UI direction previews), `make_recipe_sheet.py` (`art/element_recipes.png`) |

## Licence

Aetherium is by deathbygin and is released under the [WTFPL](LICENSE), version 2. The vendored QR libraries in
`source/third_party/` keep their own licences, MIT and ISC; their notices are collected in
[THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt).
