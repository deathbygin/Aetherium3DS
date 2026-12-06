# Aetherium Icon Style Guide: Style A "Crisp Outline"

Chosen in Phase 0. The reference icons are in `art/phase0/style_A_crisp_outline/`
(fire, water, steam, mud, life), and `tools/art_explore.py` (`style_crisp`) generates them.

## Canvas
- **32×32 px**, transparent background (PNG, RGBA, no partial alpha: each pixel is fully opaque or fully clear).
- Keep **at least 1 px clear on every side** for the outline. Most of the drawing sits inside x 2–29 and y 2–29.
- Centre the shape visually, not just inside its bounding box. Shapes that rest on the ground, such as Mud or Life, sit low.
- The game shows icons at 1× in the workspace and tray, and at 2× (nearest neighbour) on the top screen,
  so every icon must still read at 1×.

## Shapes
- Use simple, bold silhouettes that can be recognised from their outline alone.
- Make each icon from as few parts as it needs (usually 1–3, at most about 5 for scenes like Village), for example
  a flame with an inner flame and a core, or a sprout with soil.
- **Show the thing itself.** No letters, numbers or abstract badges: Earth is a chunk of dirt, Cold is a
  thermometer, Pressure is a gauge. If the thing is abstract, pick an object that everyone links to it.
- Lines are at least 2 px thick. A 1 px detail is allowed only inside a shape, never as a separate line.
- There are no outlines between internal parts: colour and value separate them.

## Colour
- Each part has **one base colour** and two tones derived from it, which gives three tones per part:
  | Tone | Derivation (HSV) |
  |---|---|
  | Shadow | hue shifted up to 11° toward blue, saturation +0.06, value ×0.80 |
  | Base | the part's base colour |
  | Light | hue shifted up to 11° toward yellow, saturation −0.12, value ×1.12 + 0.05 |
- Shadows lean cool and lights lean warm. Never darken by mixing in black.
- Small highlight accents (the water shine, the leaf vein) are made as their own part with a pale base colour.
- Keep base colours fairly saturated and of medium value, so they read on the dark workspace (`#1C1A2E`)
  and on light panels.

## Lighting
- The light comes **from the top-left**, the same for every icon.
- The light tone goes on surfaces facing the top-left, the shadow tone on surfaces facing the bottom-right, and the base colour fills the rest.
- Bigger rounded parts (80 px or more, not flat panels) are shaded as forms: the lit side and the shadow side
  each cover a broad area of the shape, not just its edges. They also get two extra tones:
  - a **rim**: the silhouette's bottom-right edge, a step darker than the shadow (60% of the way to tone −2);
  - a **highlight spot**: 2–8 px where the light hits hardest, halfway between the light tone and near-white.
  Flat panels (a part that fills 86% or more of its bounding box: walls, pages, frames) keep edge shading and
  the rim, but get no broad shading and no highlight.
- Every solid part casts a 1 px contact shadow down-right onto the bigger parts beneath it; a part can ask
  for one onto anything (`cast=True`). Small parts such as faces don't receive unasked-for shadows.
- Avoid single stray pixels: each pixel should share its tone with at least one neighbour.
- No dithering and no gradients.

## Outline
- **1 px, 4-connected (no diagonal outline pixels), colour `#181222`**, around the outer silhouette only.
- The outline is the same colour on every icon. This is what makes the set look consistent.

## Categories and base colours (starting points)
| Category | Base colour examples |
|---|---|
| Fire / heat | `#E2452B` red, `#F6A524` orange, `#FFE680` core |
| Water / ice | `#2F7FE0` blue, `#BFE6FF` shine |
| Air / weather | `#9FB3C8` grey-blue, `#D7E4F0` pale |
| Earth / mineral | `#6E4A2B` brown, `#94653D`, `#B98D62` |
| Life / plants | `#3F9A3A` green, `#8FD16A` light green, `#7B4A2A` soil |

Add a category's colours here before using them in an icon.

## Materials
Anything made of wood, metal or building stone uses the shared colours in `tools/icon_art.py`, so a chair,
a cart and a ladder are the same wood:
| Material | Constants (base colours) |
|---|---|
| Wood | `WOOD_DEEP` `#5A3A1A` grain and rims · `WOOD_DARK` `#8A5A2E` frames and dark planks · `WOOD` `#A0703A` logs and handles · `WOOD_LIGHT` `#C8944A` cut planks |
| Metal | `IRON` `#6E7686` dark metal · `STEEL` `#8C96A8` · `STEEL_HI` `#D0D8E4` its shine |
| Stone | `STONE_W` `#B8B4C4` dressed building stone |

## Files
- Icons are designed in code in `tools/icon_art.py` and rendered by `tools/icon_lib.py` (`python tools/gen_icons.py`);
  `art/icons_preview.png` shows the whole set.
- Name each icon after its element ID, in lowercase snake_case: `gfx/icons/<element_id>.png`, for example `hot_spring.png`.
- At build time, tex3ds packs the icons into sprite sheets.

## Checklist for each new icon
- [ ] Can you tell what it is from the silhouette alone, at 1×?
- [ ] At most three parts, each with three tones (plus the rim and highlight the renderer adds to big parts)
- [ ] Light from the top-left; no stray single pixels
- [ ] 1 px outline in `#181222`, 4-connected, outer edge only
- [ ] Readable on both the dark workspace and a light panel
