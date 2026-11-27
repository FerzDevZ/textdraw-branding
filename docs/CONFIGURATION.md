# Configuration

Two layers:

1. **Compile-time** — every `BRAND_*` macro lives in `textdraw-branding-config.inc`.
   Edit that file (it is yours) and rebuild.
2. **Runtime** — scale, vertical offset and accent colour, changed by `/textdraws`
   or by the setters, persisted in `scriptfiles/branding.cfg`.

The host hooks (`TB_*`) are different again: they are defined **before**
`#include <textdraw-branding>` in your gamemode, so a package update never
overwrites them.

---

## Host hooks (define before the include)

| Macro | Default | Meaning |
|---|---|---|
| `TB_ADMIN_CHECK(%0)` | `(true)` | Permission test for `/textdraws`. The default lets **everyone** open the settings panel — almost every server wants to override it. |
| `TB_COLOR_INFO` | `0x8AB4F8FF` | Colour of the confirmation messages. |
| `TB_COLOR_ERROR` | `0xE03B3BFF` | Colour of the refusal message. |
| `TB_LOG(%0)` | `print(%0)` | One-line log sink, receives a `char[]`. |
| `TB_USE_COMMAND_HOOK` | `1` | `0` disables parsing of `/logo` and `/textdraws`. |
| `TB_DIALOG_BASE` | `32000` | First dialog id. The panel occupies `BASE+0` .. `BASE+4`. |
| `TB_LEGACY_NAMES` | off | `1` maps the old `Branding_*` names onto `TB_*`. |

```pawn
#define TB_ADMIN_CHECK(%0)  Admin_HasLevel(%0, LEVEL_ADMIN)
#define TB_LOG(%0)          Log_Write("brand", %0)
#define TB_COLOR_INFO       0x7CD992FF
#define TB_DIALOG_BASE      27000
#include <textdraw-branding>
```

---

## Geometry — `textdraw-branding-config.inc`

### Artwork palette

| Macro | Default | Meaning |
|---|---|---|
| `BRAND_PIXEL_COLOURS` | `{ 0x00000000, 0x281515CC, 0xFEFDFDFF, 0xD41113FF, 0xA21517FF, 0x772D2FFF }` | One colour per pixel class. Index 0 is transparent/background and is skipped; 1 shadow, 2 white rim, 3 bright crimson, 4 mid crimson, 5 dark maroon. |
| `BRAND_PIXEL_CLASSES` | `6` | Number of entries above. The run table stores class indexes, so this must stay in sync with the generator. |
| `BRAND_BLEED` | `0.80` | Each cell is drawn this much wider/taller than its slot so neighbours overlap instead of leaving a seam. **Must match `BLEED` in `tools/branding_badge.py`.** |
| `BRAND_HUD_MARK` | `1` | `1` draws the box mosaic, `0` draws the wordmark only (a text-only HUD, 2 slots instead of 178). |

### Wordmark

| Macro | Default | Meaning |
|---|---|---|
| `BRAND_TITLE_TEXT` | `"ALTERSIFE"` | Main line. Your server name goes here. |
| `BRAND_TITLE_Y` | `58.6` | Baseline y on the 640x480 canvas. |
| `BRAND_TITLE_COLOUR` | `0xFFFFFFFF` | Main line colour. |
| `BRAND_TITLE_LETTER_X` | `0.32` | Letter width. |
| `BRAND_TITLE_LETTER_Y` | `1.70` | Letter height — the number that changes how tall the word looks. |
| `BRAND_SUB_TEXT` | `"UNIVERSE"` | Second line. |
| `BRAND_SUB_Y` | `73.6` | Second line y. |
| `BRAND_SUB_LETTER_X` / `_Y` | `0.24` / `1.20` | Second line letter size. |
| `BRAND_TEXT_WRAP_W` | `640.0` | Wrap width. Full screen width, so a long name never wraps onto a second line. |
| `BRAND_CENTER_X` | `320.0` | Horizontal pivot. The block scales around this, so it stays centred. |

### Hairline rule

| Macro | Default | Meaning |
|---|---|---|
| `BRAND_RULE_Y` | `28.5` | y of the rule. |
| `BRAND_RULE_W` | `0.0` | Width. **`0` disables the rule** and its slot is not created. |
| `BRAND_RULE_H` | `0.7` | Thickness. |
| `BRAND_RULE_COLOUR` | `0xD41113B4` | Alpha crimson. |

### Aspect

| Macro | Default | Meaning |
|---|---|---|
| `BRAND_ASPECT_FIX` | `1.625` | Vertical stretch applied to the artwork. One x unit on a 640x480 canvas is wider than one y unit on a 16:9+ display, so cells must be corrected or the mark looks squashed. Measure your own target: `(screen_w / 640) / (screen_h / 480)`. |

### Scale and offset limits

| Macro | Default | Meaning |
|---|---|---|
| `BRAND_SCALE_DEFAULT` | `100` | Baseline percent; also what "Reset ke default" restores. |
| `BRAND_SCALE_MIN` | `50` | Lower clamp. Below this the subtitle stops being readable. |
| `BRAND_SCALE_MAX` | `180` | Upper clamp. Above this the block collides with chat on a 1080p screen. |
| `BRAND_TOP_MIN` / `_MAX` / `_STEP` | `0.0` / `40.0` / `2.0` | The `/textdraws` "Posisi dari atas" list is generated from these. |
| `BRAND_ACCENT_COUNT` | `4` | Number of accent colours. |
| `BRAND_ACCENT_COLOURS` | `{ crimson, white, gold, cyan }` | Palette for the subtitle. |
| `BRAND_ACCENT_NAMES` | `{ "Crimson", "Putih", "Gold", "Cyan" }` | Labels shown in the panel (max 11 characters each). |
| `BRAND_SCALE_FILE` | `"branding.cfg"` | Settings file, relative to `scriptfiles/`. |
| `BRAND_CONNECT_DELAY` | `900` | Milliseconds between connect and the badge being shown. |

### Generated numbers — `textdraw-branding-pixels.inc`

Do not edit by hand; `tools/branding_badge.py` writes this file.

| Macro | Value in the shipped artwork | Meaning |
|---|---|---|
| `BRAND_PIX_COLS` / `_ROWS` | `55` / `35` | Artwork grid in cells. |
| `BRAND_PIX_CELL` | `0.80` | Canvas units per cell. |
| `BRAND_PIX_RUNS` | `176` | Number of rectangles (and therefore TextDraw slots). |
| `BRAND_PIX_LEFT` | `298.00` | Left edge of the artwork on the canvas. |
| `BRAND_PIX_TOP` | `11.00` | Default top offset (also the value `/textdraws` → reset restores). |
| `BrandPixelRun[176][5]` | — | `{ x, y, w, h, class }`, merged horizontal runs. |

---

## Runtime file — `scriptfiles/branding.cfg`

Written by `TB_SaveSettings()` after any change:

```
scale=120
top=6
accent=2
```

| Key | Range | Meaning |
|---|---|---|
| `scale` | `BRAND_SCALE_MIN`..`BRAND_SCALE_MAX` | percent |
| `top` | `BRAND_TOP_MIN`..`BRAND_TOP_MAX` | canvas units from the top (written as an integer) |
| `accent` | `0`..`BRAND_ACCENT_COUNT-1` | index into `BRAND_ACCENT_COLOURS` |

Loading ignores unknown keys and out-of-range values, so a hand-edited or truncated
file cannot break the block. Delete the file to return to the compiled defaults.

---

## Recipes

**Different server name**

```pawn
#define BRAND_TITLE_TEXT   "MY SERVER"
#define BRAND_SUB_TEXT     "ROLEPLAY"
```

Rebuild. Keep the title under ~12 characters at the default letter sizes; longer
names stay on one line (wrap width is the full canvas) but grow past the artwork.

**Text only, no mosaic** — 2 slots instead of 178:

```pawn
#define BRAND_HUD_MARK  (0)
```

**Hide it from the default HUD and show it only where you want it**

```pawn
#define BRAND_RULE_W  (0.0)     // drop the rule
// then call TB_ShowForPlayer() yourself in the lobby, and TB_HideForPlayer() on spawn
```

**A taller mark** — increase the vertical stretch, then re-check the badge edges:

```pawn
#define BRAND_ASPECT_FIX  (1.75)
```

**Serve multiple servers from one include** — copy the config file per gamemode and
change `BRAND_SCALE_FILE`, so each server keeps its own settings:

```pawn
#define BRAND_SCALE_FILE  "branding-roleplay.cfg"
```
