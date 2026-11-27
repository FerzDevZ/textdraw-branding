# Artwork pipeline

The badge is not a bitmap. The client cannot blit a PNG inside a TextDraw, and the
Android client this shipped on does not download custom models — so an
`mdl-<id>:<texture>` font-4 sprite renders nothing there. The mark is therefore
rebuilt from axis-aligned boxes: one global TextDraw sprite per horizontal run of
same-coloured cells.

```
assets/logo_source.png
        │  tools/branding_badge.py   (flood fill, diagonal palette, run merge)
        ▼
textdraw-branding-pixels.inc        BRAND_PIX_* + BrandPixelRun[176][5]
        │  textdraw-branding.inc     (TB_Build: one TB_Cell per run)
        ▼
178 global TextDraws on screen
```

## Generate

```bash
python3 tools/branding_badge.py                        # writes the include + preview
BRAND_TARGET_W=52 BRAND_CELL=1.0 python3 tools/branding_badge.py
```

The script writes two files, both relative to the repository root, so it does not
matter where you run it from:

| Output | Content |
|---|---|
| `textdraw-branding-pixels.inc` | the run table the include compiles |
| `assets/branding_preview.png` | flat reconstruction, for eyeballing before a rebuild |

Requires Pillow (`pip install pillow`).

### Environment knobs

| Variable | Default | Meaning |
|---|---|---|
| `BRAND_TARGET_W` | `46.1` | Artwork width in canvas units — the single "make the logo bigger" dial. |
| `BRAND_CELL` | `0.7` | Starting units per cell. Smaller cells = more detail, more boxes. |
| `BRAND_MAX_BOXES` | `180` | Hard cap on the run table. Past ~195 sprites in one pass some clients start dropping them, so the cap keeps a safety margin. |
| `BRAND_RIM` | `1` | White rim thickness in cells. |
| `BRAND_TONES` | `2` | Interior tones (2 = flat white/red, no dithering). |
| `BRAND_FLAT` | `1` | Drop the mid-maroon class entirely; fewer boxes. |
| `BRAND_SMOOTH` | `1` | Majority filter that straightens stair-steps before merging. |
| `BRAND_BEVEL` | `0` | Dark ring inside the rim; costs roughly 30% more boxes. |
| `BRAND_SHADOW` | `0` | One-cell drop shadow. At badge size it smears — off by default. |
| `BRAND_OPEN` | `0` | Morphological opening; also eats the monogram's one-cell strokes. |
| `BRAND_CENTER` | `320.0` | Horizontal centre of the artwork on the 640x480 canvas. |
| `BRAND_TOP` | `11.0` | Top offset; written into `BRAND_PIX_TOP`. |

`BLEED` inside the script must equal `BRAND_BLEED` in the config (0.80). That value
makes neighbouring cells overlap, which is what removes the seam of background
between them; changing one without the other reintroduces a hairline grid.

### What makes it readable

Three passes, all in `tools/branding_badge.py`:

1. **Rim from the outside only.** A flood fill from the border decides where the
   white outline goes, so the counters inside `A` and `S` stay transparent and the
   letterforms survive at small size.
2. **One diagonal projection for colour.** Bright at the top-left, maroon at the
   bottom-right, never per-pixel tone — neighbouring cells never alternate, which is
   what read as "checkerboard" in earlier attempts.
3. **Run-length merge.** Cells of the same class on the same row become one
   rectangle, which is how 1925 cells collapse to 176 TextDraws.

## Replace the logo with your own

1. Export your mark as a PNG with a transparent background, roughly square, at least
   256 px, high contrast (the pipeline reduces everything to 6 palette classes).
2. Save it as `assets/logo_source.png`.
3. `python3 tools/branding_badge.py`
4. Open `assets/branding_preview.png`. If it looks ragged, raise `BRAND_TARGET_W` or
   lower `BRAND_CELL` (more boxes), or set `BRAND_SMOOTH=1` (already default) —
   and keep an eye on the printed box count against `BRAND_MAX_BOXES`.
5. `./build.sh` and look at the mark in game.

The palette itself is in `textdraw-branding-config.inc`
(`BRAND_PIXEL_COLOURS`), class by class, so a blue brand only needs those six
values changed — no regeneration.

## Score a reconstruction

```bash
python3 tools/branding_score.py
```

Writes `assets/recon_<cell>.png` per candidate cell size and prints a distance
score against the source, so a size can be picked by number and by eye.

## Aspect correction

A TextDraw canvas is 640x480 but the display is not 4:3, so one x unit is wider than
one y unit. Without correction a square cell draws a wide cell and the mark looks
squashed. `BRAND_ASPECT_FIX` stretches the vertical axis by

```
(screen_w / 640) / (screen_h / 480)
```

`1.625` is the calibrated value for 2340x1080 (`3.656 / 2.25`). On a 1920x1080
display the same formula gives `1.5`, so a server that targets both should measure
its main client and accept a small error on the other.

## Budget

| Item | Slots |
|---|---|
| Runs in the shipped artwork | 176 |
| Wordmark | 2 (title + subtitle) |
| Rule | 0 (disabled) / 1 |
| **Total** | **178** |

Scale changes do not add boxes — only geometry changes, so the pool stays flat no
matter how often an admin resizes the block. See
[TEXTDRAW-SCALE.md](TEXTDRAW-SCALE.md) for the measured numbers per scale.
