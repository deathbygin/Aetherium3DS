# Aetherium3DS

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
| `elements.csv` | `id,name,category,base,description` (row order = element id = icon index) |
| `recipes.csv` | `a,b,result` (unordered pair; `a` may equal `b`) |

`make` runs `tools/gen_elements.py`, which validates the data and generates `source/elements_ids.h`,
`source/elements_data.c` and `gfx/element_icons.t3s`. The build fails on errors such as unknown ids, a pair defined twice,
a recipe that yields one of its own ingredients, an element with no recipe or one that can't be reached from the base
elements, a name over 14 characters, a description over 64 characters, or a missing icon. Dead-end elements produce a warning.

**Icons:** every element has a drawn Style A icon. Most are designed in code in `tools/icon_art.py` (shapes and
colours, rendered by `tools/icon_lib.py`) and written to `gfx/icons_gen/`. A hand-made `gfx/icons/<id>.png` always
wins (Fire, Water, Steam and Life are hand-finished). After adding or changing an element, add its design to
`icon_art.py`, run `python tools/gen_icons.py` with Windows Python (needs Pillow + numpy), then `make`.
`gen_icons.py` also writes `art/icons_preview.png`, a sheet of every icon at 3× and 1× for review.
There are no letter placeholders: an element without a design or a final icon fails the build.

## Run

- **.3dsx:** open it in Azahar (File → Load File), or copy it to `sdmc:/3ds/` and start it from the Homebrew Launcher.
- **.cia:** install it with FBI (or Azahar: File → Install CIA). It then appears on the HOME menu with its own icon
  and banner. Both versions share the same save file.

The game opens on a title screen; tap or press A to continue, START to quit.

## Release

1. Bump `APP_VERSION` in the `Makefile` (it is shown on the title screen and stored in the CIA).
2. If the base element icons changed, run `python tools/make_app_art.py` (icon.png, CIA banner and jingle).
3. `make test`, then `make cia`, and ship `Aetherium3DS.3dsx` and `Aetherium3DS.cia`.

The CIA is built by `makerom` and `bannertool` (both in devkitPro's tools) from `cia/app.rsf`, `cia/banner.png`,
`cia/banner.wav` and `icon.png`. Its unique id (`APP_UNIQUE_ID` in the `Makefile`) must stay the same between
versions so that a new CIA installs over the old one.

## Controls

| Input | Action |
|---|---|
| Touch: drag from a toolbar slot | Pull an element onto the workspace |
| Touch: tap a toolbar slot | Place it on the workspace |
| Touch: drag onto another element | Combine them |
| Touch: drag onto the toolbar | Remove it from the workspace |
| Circle Pad / D-pad | Move the cursor |
| A | Grab or drop at the cursor (A twice on a toolbar slot places the element) |
| B | Cancel a cursor grab |
| R, or tap Palette | Open the Palette page (see below) |
| X, or tap Encyclopedia | Open the Encyclopedia (D-pad browse, A place, Y sort, B close) |
| Y, or tap Hint | Use a hint |
| START | Menu: Resume, Music and Sounds volume (Left/Right or tap either half), Start over, Save & quit |

The toolbar at the bottom has 5 element slots and the Palette button. New discoveries fill empty slots.
The **Palette page** lists every discovered element:

| Input | Action |
|---|---|
| Tap an element, or A | Add it to the workspace (the page stays open) |
| Hold an element, then drag | Drop it on a toolbar slot to put it there |
| X, then Left/Right and A | Put the selected element in a toolbar slot (B cancels) |
| Tap Sort, or Y | Sort: found order, A–Z, or category |
| Tap the search box, or SELECT | Search by name (tap × to clear) |
| Tap Close or Palette, or B / R / START | Back to the workspace |

Progress is saved automatically to `sdmc:/3ds/Aetherium3DS/save.dat`. In Azahar, that is
`%APPDATA%\Azahar\sdmc\3ds\Aetherium3DS\save.dat`.

## Source modules

| File | Role |
|---|---|
| `main.c` | Init and main loop |
| `game.c` | Discovery state and combine outcomes (plain C, tested) |
| `workspace.c` | Items on the workspace: add, remove, hit-test, spawn spots (plain C, tested) |
| `elements.c` + generated `elements_*` | Element database and recipe lookup (plain C, tested) |
| `save.c` | Save file format, CRC, atomic writes, corruption recovery (plain C, tested) |
| `hints.c` | Hint earning, targets and levels (plain C, tested) |
| `codex.c` | Encyclopedia ordering and found-recipe queries (plain C, tested) |
| `palette.c` | Toolbar slots and name search (plain C, tested) |
| `wav.c` | WAV parser (plain C, tested) |
| `audio.c` | Sound effects and music through ndsp |
| `settings.h` | Volume settings (saved in the save file) |
| `book.c` | Encyclopedia screen (grid + detail view) |
| `palpage.c` | Palette page: all discovered elements, sort, search, drag to a toolbar slot |
| `title.c` | Title screen and the star field |
| `menu.c` | START menu with volume settings |
| `play.c` | Bottom screen: palette toolbar, drag & drop, cursor, drop resolution |
| `ui_top.c` | Top screen: progress, discovery panel, messages |
| `fx.c` | Particle bursts |
| `gfx.c`, `colors.h`, `layout.h` | Drawing helpers, palette, layout constants |

## Layout

| Path | Contents |
|---|---|
| `source/` | C source, listed below |
| `data/` | Element, category and recipe CSVs |
| `romfs/audio/` | Sound effects and music (generated WAVs) |
| `gfx/` | Icons (`icons/` final, `icons_gen/` placeholders) and the generated `element_icons.t3s` |
| `cia/` | CIA spec (`app.rsf`), HOME menu banner and jingle |
| `tests/` | Host unit tests (`make test`) |
| `art/` | Style guide and Phase 0 style samples |
| `tools/` | Python helpers: `gen_elements.py` (data pipeline), `gen_icons.py` + `icon_lib.py` + `icon_art.py` (icons), `art_explore.py` (style samples), `make_app_art.py` (48×48 `icon.png`, CIA banner), `gen_audio.py` (sounds and music) |
