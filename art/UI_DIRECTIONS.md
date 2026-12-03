# UI restyle: audit and three directions

**Chosen: Direction 1, Workbench.** It is built in `source/theme.h` (tokens) and `source/ui.c` (components), with
textures from `tools/gen_ui_art.py`. Reduce motion is a START-menu setting, since the 3DS has no system preference.

Previews: `art/ui_directions/` (made by `tools/ui_mockups.py`). Every screen is at the 3DS's native size
(1 image pixel = 1 screen pixel), with the game's real icons and pixel font. They are mock-ups, not emulator
captures: building three full themes in C before one is chosen would be the blind rewrite we want to avoid.
Large text uses Segoe UI in place of the 3DS system font, so big titles are close but not exact.

## 1. Audit: what feels generic or disjointed now

- **One box for everything.** Every container is `gfx_panel`: a square rectangle with a 1 px border (19 calls in
  7 files). Cards, buttons, slots, fields and the pause menu all look the same, with no depth or shadow.
- **No button component.** Each screen builds its buttons by hand from a panel plus text, with different heights
  (18, 20, `BAR_H - 4`) and borders (`play.c`, `palpage.c`, `book.c`, `menu.c`).
- **No tactile states.** Nothing reacts when pressed. Selection is only a border colour change. Hover exists only
  for the cursor over the toolbar.
- **Scattered colours.** `colors.h` has 18 tokens, but screens also hardcode about 17 colours. The gold
  `RGBA(238, 214, 150, a)` is written out 6 times, `title.c` alone has 7 literals, and the Palette button carries its
  own colour list.
- **Copy-pasted layout.** The header (title, counter, progress bar) is drawn the same way in `ui_top.c`,
  `palpage.c` and `book.c` (twice). The top card `20, 38, 360, 170` is repeated with magic numbers.
- **Generic palette.** A navy-to-purple gradient with a gold accent: the default look the brief warns about.
- **Pieces don't connect.** The header, card, message line and controls footer each float on their own. The toolbar
  is a flat strip and the button row is three loose boxes.
- **Motion is ad hoc.** Each file has its own `sinf` pulses and timers. There is no way to turn motion down.
- **Small targets.** The workspace button row is 18 px tall.
- **Stale text.** The welcome panel still says "Drag an element from the **tray**".

## 2. Proposed theme and component architecture (same for every direction)

- **`source/theme.h`** has one `Theme` struct of tokens, and screens read only from it:
  - surfaces: `bg_top_a/b`, `bg_bottom`, `surface`, `surface_raised`, `surface_sunken`, `scrim`
  - edges: `rim`, `rim_light`, `rim_shadow`, `outline`
  - ink: `ink`, `ink_dim`, `ink_faint`, `ink_on_surface`, `ink_on_surface_dim`
  - signals: `accent`, `accent_soft`, `focus`, `danger`, `success`
  - shape: `radius_panel`, `radius_control`, `radius_slot`, `chamfer`, `rim_w`, `shadow_dx/dy`, `shadow_a`,
    `press_depth`, `control_h` (22 px minimum on the touch screen)
  - motion: `press_time`, `hover_time`, `panel_slide`, `ambient_density`

  Category colours stay in the data files.
- **`source/ui.c/.h`** has the components: `ui_header`, `ui_panel(kind)`, `ui_button(id, …)`, `ui_slot`,
  `ui_chip`, `ui_field`, `ui_slider`, `ui_toast`, `ui_modal`, `ui_scrim`, `ui_toolbar`.
  - Each control keeps a small animation state per id (hover, press, focus), eased in `ui_update(dt)`, so every
    screen gets the same press-down, release and focus behaviour.
  - A press plays the existing click sound.
- **`gfx.c`** gets new primitives: pixel-exact rounded rectangles (stacked rects with a corner table, so corners stay
  crisp), chamfers, pills, rings and arcs, all with alpha.
- **Layout tokens** in `layout.h`: the shared top-card rect, header metrics and control heights, so layouts stop
  repeating magic numbers.
- **Reduced motion.** The 3DS has no system `prefers-reduced-motion`, so the pause menu gets a
  **Reduce motion: On/Off** option, saved in the `settings=` line. When it's on:
  - ambient particles and shimmer stop, and pulses hold still
  - slides become short fades
  - the discovery burst gets smaller

  Text contrast is checked for each theme (body text at least 4.5:1).

## 3. The three directions

### 1. Alchemist's Workbench (warm, illustrated)
A walnut desk at night: parchment notes pinned with brass, leather-and-brass controls, a green felt work mat.
- **Colours:**
  - wood `#3A2417` / `#40291A`
  - felt `#22362D`
  - parchment `#E8D6AE` (edge `#CDB386`, rim `#8C6A3E`)
  - brass `#D4A545` (light `#F3D788`, dark `#8A6424`)
  - leather `#5A3A24`
  - ink on parchment `#3A2A1C` / `#7A634A`
  - red ink `#8E2F22`
  - danger `#B4493A`
- **Surfaces:**
  - Cards are parchment with a ruled inner frame, a folded corner, brass pins and a soft drop shadow.
  - Headers are ribbon banners with notched ends.
  - The toolbar is a wooden shelf with recessed wells.
- **Shape:**
  - pills for buttons (radius = half the height)
  - 5 px radius for cards, 8 px for slots
  - a wax seal on modals
- **Type:** pixel font for all small text, red ink for section titles, system font for names.
- **Motion and flair:**
  - dust motes drift up through the candle-light vignette
  - a brass glint sweeps the focused control
  - presses sink 1 px and lose their highlight
  - drawers slide in like paper with a slight settle
  - discovery stamps a wax seal
- **Cohesion:** everything sits on the same desk. Paper is for reading, brass and leather are for touching.

### 2. Celestial Orrery (spatial glass HUD)
An orrery in a teal night sky: frosted glass lenses joined by orbit rails, starlight gold for focus.
- **Colours:**
  - sky `#061218` → `#0D2730`
  - glass fill `rgba(120,210,205,0.09–0.16)`
  - rim `#6FCBC4` (light `#C8F5EE`)
  - starlight gold `#F4CF6A`
  - aurora mint `#7BE0B8`
  - ember danger `#F07A5A`
  - ink `#E6F4F1` / `#8FB3B0`
- **Surfaces:**
  - Glass panels have a highlight on the top edge, a soft inner shadow and a faint outer halo.
  - The progress bar *is* the card's top rim, so the header flows into the card.
  - Modals are frosted and nearly opaque.
- **Shape:**
  - capsule buttons
  - 10 px radius for cards
  - circular lens slots on a curved orbit-arc toolbar
  - the Palette lens is gold
- **Type:** wide-tracked gold titles in the system font, pixel font for body text.
- **Motion and flair:**
  - stars twinkle
  - a shimmer travels round the focused rim
  - a press squeezes the lens and sends a mint ripple ring outward
  - a dashed orbit ring spins on drop targets
  - a constellation line links the two combined items before they merge
- **Cohesion:** rails and orbits connect every piece. Nothing sits in a hard rectangle.

### 3. Elemental Arcade (high-contrast retro)
Chunky plates outlined like the icons themselves (same dark outline), with the four element colours as signals.
- **Colours:**
  - charcoal `#141317` with diagonal stripes `#1A191E`
  - plate `#26252D` (light `#3A3944`)
  - outline `#050507`
  - cream ink `#FFF1D0` / `#B9B2A3`
  - gold focus `#FFC94A`
  - signals: fire `#E2452B`, water `#2F7FE0`, earth `#B07A45`, air `#9FB3C8`
- **Surfaces:**
  - Chamfered plates have a 1 px outline, a bevel and a hard 2–3 px drop shadow.
  - Section labels are tabs that stick out of the card, coloured by the element's category.
- **Shape:**
  - 45° chamfers (3–6 px) instead of rounding
  - buttons are arcade keys with 2 px of travel
  - the focus cursor is a set of corner brackets
- **Type:** pixel font everywhere, at 2× for names and 4× for the logo.
- **Motion and flair:**
  - keys drop 2 px when pressed and pop back up
  - the bracket cursor slides between targets
  - the segmented progress bar fills block by block
  - pixel confetti for discoveries
  - the element stripe gently scrolls along the header and toolbar
- **Cohesion:** one hard-edged language matching the icon art. Colour coding (Encyclopedia = water,
  Hint = gold, Clear = fire) makes controls readable at a glance.

## 4. Mixing

The parts are separable. For example, you could use the Orrery's orbit toolbar with Workbench surfaces, or the
Arcade's bracket cursor in any direction.
