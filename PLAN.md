# Aetherium3DS: Project Plan

A 3DS homebrew game where the player combines elements to discover new ones.
Start with the 4 classical elements and work outward through the natural world.

## Decisions so far

| Area | Decision |
|---|---|
| Language / toolchain | C, devkitARM + libctru + citro2d/citro3d (already installed at `C:\msys64\opt\devkitpro`) |
| Output | `.3dsx` (Homebrew Launcher) and `.cia` (HOME menu; `make cia`) |
| Testing | Azahar / Citra emulator on PC |
| Content | 500 elements, all hand-made: the natural world, then the things people make from it |
| Base elements | Fire, Water, Earth, Air |
| Controls | Touch drag-and-drop workspace, with buttons as a backup |
| Art | 32×32 pixel-art icons in **Style A "Crisp Outline"** (chosen in Phase 0; see `art/STYLE_GUIDE.md`) |
| Features (v1) | Save/load to SD, Palette page, Hint system, Audio (SFX + music) |
| Not in v1 | Final goal element / completion ending (the completion % counter stays), real-hardware testing |

The genre (combining elements) is common, so the recipe tree, element list, descriptions and art will all
be written from scratch for Aetherium. Nothing will be copied from existing games of this kind.

---

## Phase 0: Art direction (before any app code)

**Status:** style chosen. **Style A "Crisp Outline"**: flat colour with one shadow tone and one light tone, a 1 px outline in `#181222`,
and light from the top-left. The rules are in `art/STYLE_GUIDE.md`, the samples in `art/phase0/`, and `tools/art_explore.py` generates them.
**Icon production:** every element's icon is designed in code (`tools/icon_art*.py`: shapes and colours per element)
and rendered to the Style A rules by `tools/icon_lib.py`. Each icon must show the thing itself: no letters or
abstract badges. A hand-edited PNG in `gfx/icons/` always replaces the drawn one (Fire, Water, Steam, Life).
`art/icons_preview.png` shows the whole set for review.

1. Choose 3–4 candidate styles, for example:
   - Clean outlined pixel art with a limited shared palette (e.g. 16–24 colors)
   - Soft shaded pixel art with gradients and highlights
   - Rune/glyph style: an emblem on a colored badge, with a consistent frame
   - Chunky low-color (8-color) retro style
2. Make 5 sample icons in each style (for example Fire, Water, Steam, Mud, Life) at 32×32 and at 2× preview.
3. Show the samples side by side on mock top and bottom screens (400×240 / 320×240) to judge readability at real size.
4. Pick a style, write a short style guide (palette, outline rules, lighting direction, frame), and decide who makes the
   icons: a script, you, or a mix.

**Gate:** building starts only after this is agreed.

---

## Architecture

```
Aetherium3DS/
├── Makefile                 # devkitPro 3DS template (citro2d, romfs, tex3ds)
├── icon.png                 # 48×48 SMDH icon
├── source/
│   ├── main.c               # init/shutdown, main loop, scene switching
│   ├── elements.c/.h        # element + recipe tables (generated), lookup
│   ├── game.c/.h            # discovery state, combine logic, hints
│   ├── workspace.c/.h       # bottom-screen drag & drop, tray, item placement
│   ├── ui_top.c/.h          # top screen: discovery panel, counter, hints
│   ├── palpage.c/.h         # Palette page: browse/sort/search, pick up to drag, toolbar slots
│   ├── save.c/.h            # SD save/load
│   ├── audio.c/.h           # ndsp: SFX + streamed music
│   ├── theme.h, ui.c/.h     # design tokens + shared UI components (Workbench theme)
│   └── gfx.c/.h             # sprite sheet loading, text (pixel font + system font), common draw helpers
├── gfx/                     # PNG sources → tex3ds sprite sheets (t3s)
├── romfs/                   # compiled sprite sheets, audio, fonts
├── data/
│   ├── elements.csv         # id, name, category, description, icon
│   └── recipes.csv          # a, b, result
└── tools/
    ├── gen_elements.py      # CSV → C tables + icon sheet list; validates the tree (reachability, duplicates, orphans)
    └── gen_icons.py         # Style A placeholder icons for elements without final art
```

### Element data
- Content is written in CSV files that are easy to edit. At build time a Python script turns them into constant C tables, so the game does no parsing at runtime.
- Recipes are **unordered pairs** (A+B = B+A); self-combinations (Water+Water) are allowed.
- Lookup: a sorted array of packed `(min(a,b) << 8 | max(a,b))` keys with binary search. That is fast and small for about 100 elements.
- The validator fails the build if any element can't be reached from the 4 base elements, if a pair maps to two results,
  if a recipe has no result, or if any ID or icon is missing.
- Optional: "terminal" elements, which can't be combined further, are marked so the UI can grey them out.

### Screens
- **Bottom (320×240, touch):** the workspace. A palette toolbar runs along the bottom: 5 element slots and a Palette
  button that opens the Palette page (every discovered element, with sort and search; picking an element up hides the
  page so it can be dropped on the workspace, a toolbar slot or Clear; the page comes back on release). Drag a slot's
  element onto the canvas, then drop it on another element to combine. Dropping an item on the toolbar or on Clear
  removes just that item, and tapping Clear empties the workspace.
- **Top (400×240):** the last element touched shown large (icon, name, category, a recipe found for it,
  description), discovery counter "37 / 500". A new discovery stays up until a different element is touched.
  When the Palette page is open, the selected element's details appear here.
- **Buttons:** play is by touch only (the button cursor was removed). Buttons are shortcuts: Y uses a hint,
  R opens the Palette page, START opens the menu.

### Combine flow
1. Drop A onto B, then look up the pair.
2. **New result:** both items merge into the result with a burst effect and a sound, the top screen celebrates it, the element is
   put in an empty toolbar slot if there is one, and the game autosaves.
3. **Known result:** the items merge without the celebration.
4. **No recipe:** a short shake and a "fizzle" sound, and the items stay where they are.

### Save system
- File: `sdmc:/3ds/Aetherium3DS/save.dat`
- Format: a short text file (header + version, `key=value` lines, CRC32 line). Elements are stored by **string id**,
  so adding or reordering elements never breaks a save. Unknown keys are ignored, so new fields need no format change.
  Milestone 5 added `recipes=` (found combinations), `hints=` and `hint=`. Older saves get recipes filled in.
  The toolbar is saved as `palette=fire,-,earth,air,steam` (`-` = empty slot); saves without it get the first five elements.
- Writes go to `save.dat.tmp`, which is then renamed. If a write is interrupted, the `.tmp` file is picked up on the next start.
- When it saves: on every new discovery, 20 s after a workspace change, from START → Save & quit, and when the app
  is suspended (HOME), put to sleep or closed.
- A corrupt file starts a new game, and the bad file is kept as `save.dat.bak`. START → Start over (with a confirmation) resets the game.

### Hint system
- Each hint shows one element you can make right now (both ingredients already discovered).
  The first use shows the result's name and one ingredient; a second use on the same hint shows the full recipe.
- Hints are earned: 1 per 5 new discoveries, plus 1 per 5 minutes of play time (capped at 3 banked).
  A new game starts with 1. The numbers can be tuned in `source/hints.h`.
- The hint target is the lowest-id element that can be made right now, so hints follow the content's tier order.
  Once it is discovered the hint clears. A level-2 hint can be viewed again for free.

### Encyclopedia (removed)
The Palette page replaced it: it lists the same elements with sort and search, and picking an element up there drags it
straight onto the workspace.
As first built, it had:
- A grid of discovered elements, with undiscovered ones shown as "?" silhouettes so players see how many are left.
- Sort by discovery order, name, or category.
- The detail view on the top screen shows the icon, name, description, the recipes that make it, and what it is used in
  (only combinations the player has already found, tracked per recipe in the save; it also counts recipes still to find).
- Undiscovered elements show their category, and the current hint target is highlighted.
- Tapping the selected cell again, A, or the Place button puts the element on the workspace.

### Weaving (custom elements, on the `experimental` branch)
The main hook: when two elements make nothing, the player can weave a new element for that pair.
- **Aether** is the currency. Combining two elements that make something earns 10 Aether for a new
  discovery and 1 for an element already discovered. Nothing about weaving or woven elements earns any.
  It shows on the header ribbon (gem + amount; "+N" beside it when earned) and is saved as `aether=`.
  Older saves start at 0. Repeating a known combination is allowed to earn Aether (no cap for now).
- **Prompt:** a combination with no result offers to weave, for 100 Aether, only if the player has 100.
  A menu setting turns the prompt off. Backing out at any step spends nothing.
- **Form:** name and description (3DS keyboard; the built-in limits of 14 and 64 characters), and a
  category from the existing list. The recipe is the pair. Names may not match any existing element.
- **Sprite editor:** 32x32, with pencil, eraser, brush size, fill, undo/redo, colour swatches and an
  eyedropper.
- **Result:** a weaving animation, then the new element replaces the two inputs where they met, joins
  the Palette page, and works like any element (it can be woven with others too).
- **Engine:** woven elements get ids from 500 up, their recipes live in the save, and each sprite is a
  small file in `sdmc:/3ds/Aetherium3DS/woven/`. Up to 200. They do not count toward "x / 500" and hints
  ignore them. Not in this version: editing or deleting a woven element.
- **Save:** each woven element is a `woven=a,b,category,after|name|description` line (a and b are element
  ids, or `~N` for woven element N; `after` = discoveries made before it, for the Found sort). Workspace and
  toolbar entries use `~N` too. Pictures: `woven/N.spr` ("AWSP", version, 32x32 RGBA, CRC32), written
  atomically; a missing or damaged one shows a stand-in gem. On screen they share one 512x512 texture.
- **Animation:** the pair spirals together inside a turning circle of runes, a flash, then the element
  pops in on the workspace and the top screen shows "NEWLY WOVEN!". A tap or A skips.
- **Chunks:** 1 Aether ✅ · 2 woven elements in the engine ✅ · 3 prompt, setting and form ✅ ·
  4 sprite editor ✅ · 5 weaving animation ✅

### Share elements (on the `experimental` branch)
Trading woven elements by QR code, from START → Share elements.
- **First generation only:** an element can be shared only if both its ingredients are game elements, so
  an import never depends on other woven elements.
- **Code format (v2):** "AETH", version 2, then the a and b element ids, the category id, the name, the
  description and the creator as length-prefixed strings (version 1 had no creator; those codes are still
  read), a palette (up to 64 RGBA colours; clear pixels count as one), and
  the 32x32 picture as palette indexes, either bit-packed or as runs, whichever is shorter, then a CRC32. A
  typical element is under 200 bytes; the worst case stays under 1100. Ids are the game's stable ids, so
  codes still work after new elements are added; a code from a newer version is refused with a message.
- **QR:** byte mode, low error correction (raised when it costs nothing), the smallest version that fits,
  made with qrcodegen. Send shows it on the top screen and writes `Shared/<name>.png` beside the save: the
  picture at 4x above the code at 4 px per module with a 4-module quiet zone (an indexed PNG written by the
  game itself, stored deflate).
- **Camera:** the outer camera at 640x480, previewed on the top screen. Frames go as greyscale to quirc on a
  worker thread; each is also tried at half size, since quirc misses some codes at some sizes.
- **Creators:** a woven element is signed with the 3DS username of the console it was woven on (cfg block
  0x000A0000, UTF-16; characters outside the pixel font's ASCII become "?", and a name with no letter or digit
  left becomes "Unknown"). It travels in the code and the save (`woven=...|name|desc|creator`), so an element
  passed on keeps its original creator. Woven lines in saves from before this have no creator field and are
  given the console owner's name; elements from version 1 codes show "Woven by a friend". The card, the
  Palette page, the Send and "Add?" cards, the QR screen and the PNG card show it.
- **Import checks:** valid code, not already owned (same name and recipe), the pair doesn't already make
  something, the name is free, room left (200). Then "Add?", and it is added straight away: no Aether,
  and the ingredients need not be discovered (they show as "?" until they are).

### Visitors (on the `experimental` branch)
Small hooded figures who walk onto the workspace and ask for things, so discoveries are used, not just collected.
- **Who:** 19 visitors (`data/visitors.csv`). The Wanderer comes from the start; each other visitor comes once
  their job element is discovered (Farmer, Sailor, Astronaut...). One sprite, white with pale blue shading, drawn
  at 2x; each visitor has their own scarf colour and a hat centred on the hood (`tools/gen_visitor.py`).
- **When:** after 15 discoveries; one at a time; the first after 40 s on the workspace, then every 150–240 s,
  12 s sooner for each combination made, 60 s later after being sent away. The clock stops on other screens.
  A visitor is never the same as the last one, and requests are not repeated within the last 6.
- **Requests** (`data/requests.csv`): a need with several answers (elements, a whole category, or any woven
  element) and a best answer. Every visitor has **at least 6 requests of their own** outside storylines
  (checked by the generator), so no one repeats too often; the one asked is picked at random. A request is only
  asked if the player owns an answer or can make one in a single step. Half the time a visitor with an
  unfinished storyline asks its next step instead (6 storylines of 3 steps).
- **Answers:** right: +10 Aether; best: +20 Aether and a hint (if there is room). Wrong answers and sending a
  visitor away cost nothing. A right answer is kept; a wrong one goes back where it came from.
- **On screen:** they walk in from the bottom right and stand on the toolbar's top edge (their floor) in the
  corner. The request shows in a speech bubble along the bottom of the workspace, beside them, no taller than
  they are; it fades after 4 s, and tapping them shows it again. They can be picked up: dropped on Clear they
  shrug and leave; anywhere else they fall to the floor and walk back. Idle: a slight bob, a head turn, a blink.
- **Guestbook** (START menu): every visitor in a grid (silhouettes until met), times helped, storyline progress.
- **Saved** as `visit=<wait>,<request>`, `helped=<visitor>:<n>,...`, `chains=<chain>:<steps>,...`; the Visitors
  setting is the fifth value of `settings=`.

### Audio
- `ndsp` (`source/audio.c`) with 16-bit PCM WAVs in `romfs/audio/`: pick, drop, click, combine, discover, fizzle,
  remove, hint, earn. Channel 0 plays the music loop; channels 1–7 take sound effects round-robin.
- Music: one looping ambient track (72 BPM, Am–F–C–G, about 53 s), uncompressed 22 kHz mono (2.3 MB), loaded
  into memory at start. Streaming/OGG can come later if more tracks are added.
- All sounds and the music are synthesised by `tools/gen_audio.py`, so they are original. Any file can be
  replaced with another PCM16 WAV (mono or stereo, any rate).
- Music and Sounds volumes (0–100 %, steps of 10) are set in the START menu and saved as `settings=music,sfx,0,weave`
  (the third value is unused: it was Reduce motion, since removed; older two-value lines still load).
- If the DSP can't start, the game runs silently.
- Azahar emulates the DSP, so audio can be tested there without anything extra. (On real hardware, `ndsp` needs a dumped `dspfirm.cdc`; this matters only if we test on a 3DS later.)

---

## Milestones

| # | Milestone | Done when |
|---|---|---|
| 0 | **Art direction** ✅ | Style chosen, style guide written, sample icons approved |
| 1 | **Skeleton** ✅ | Makefile, citro2d init, both screens render, `.3dsx` boots in Azahar, sprite sheet + text drawing work |
| 2 | **Data pipeline** ✅ | CSV → C generator + validator; first ~30 elements and recipes; recipe lookup has unit checks |
| 3 | **Core loop** ✅ | Tray, drag & drop, combining, discovery feedback on the top screen, button controls |
| 4 | **Persistence** ✅ | SD save/load, autosave, corruption handling, new game / reset in the menu |
| 5 | **Encyclopedia + hints** ✅ | Grid, sort, detail view, hint earning and display |
| 6 | **Audio** ✅ | SFX for every interaction, music loop, volume settings |
| 7 | **Content complete** ✅ | All ~100 elements, recipes, descriptions and icons; tree validated and play-tested for pacing |
| 8 | **Polish & release** ✅ | Title screen, particles and animations, SMDH icon/banner, README, optional `.cia` build |

## Content (500 elements, 837 recipes)

The first 100 elements and 130 recipes were built in Milestone 7 (the natural world, up to villages and cities).
The expansion to 500 adds 400 elements built on them, kept to things people would agree are "made of" their
ingredients: landforms, rocks, metals and gems; water, weather and space; plants, crops and fruit; about 75 animals
and what they give us (milk, wool, honey…); food and drink; crafts and materials; tools and everyday objects;
buildings and places; transport; electricity and machines; and the people who do the work (farmer, miner, pilot…).
A later pass added 137 common-sense recipes for pairs a player would expect to work but that made nothing
(Dough + Fire = Bread, Sheep + Scissors = Wool, Wheat + Windmill = Flour, Human + Pickaxe = Miner…). They only
use existing elements, so they are extra routes, not new content. A second pass gave 93 elements a second
sensible recipe (Mud + Water = Swamp, River + Cliff = Waterfall, Shell + Pressure = Limestone…); elements with
no second recipe that would make sense (most crafted objects, gems, many animals) keep one.
Tier sizes for all 500 (shortest recipe depth): 4, 9, 17, 26, 56, 74, 79, 77, 79, 57, 22.
The always-make-the-lowest-id player is never stuck (at least one new combination at every step, about 130 on
average). 212 elements are dead ends, mostly finished things (Pizza, Robot, Palace). Elements 100-499 are listed
by theme rather than tier, so hints there follow theme order.

The first 100, as built in Milestone 7: Categories: Fire, Water, Earth, Air, Weather, Material, Life, Sky, Animal, People.
Tier sizes (shortest recipe depth from the base elements): 4, 8, 9, 15, 20, 22, 12, 6, 4.
A simulated player who always made the lowest-id new element has at least one new combination available at
every step (about 15 on average), so nobody gets stuck. 30 elements are dead ends (finished things like City,
Bread or Diamond). Hints follow element id order, so new elements are listed roughly by tier.

### Original plan

The tree is built in tiers so discoveries keep coming at a steady pace:
- **Tier 0 (4):** Fire, Water, Earth, Air
- **Tier 1 (~12):** first reactions: steam, mud, lava, dust, energy, rain, pressure…
- **Tier 2 (~25):** landscape and weather: stone, sand, sea, cloud, storm, volcano, swamp…
- **Tier 3 (~30):** life and the seasons: plant, seed, tree, algae, ice, snow, insect, fish, bird…
- **Tier 4 (~30):** the living world and early people: forest, animal, human, tools, farming, village…

Pacing aims: each tier unlocks the next before the player runs out of combinations to try; every element has at least one
recipe; most elements are used in at least one later recipe; and about 2–3 elements are newly reachable at any time.

## Still to decide
- Music: the generated ambient loop is a placeholder; replace it with a composed or CC0 track before release?
- Whether to add a final goal or ending element after v1
- Language support (English only for v1?)
