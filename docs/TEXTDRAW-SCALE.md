# Design notes — scale, offset and accent settings

Why the badge is one global block with three server-side knobs, and what that
costs in TextDraw slots. Numbers here are measured on the client this shipped on
(SAMP Unity Android, 2340x1080), Pawn 3.10.10 + open.mp 1.6.

## 1. Decisions

| Question | Decision | Why |
|---|---|---|
| Per player or global scale? | **Global** | The block is built from *global* TextDraws (per-player TD RPC force-closes the test client). One scale for everyone. |
| Who may change it? | `TB_ADMIN_CHECK`, host-defined | It moves everyone's HUD, so it is not a personal preference. |
| Where is it stored? | `scriptfiles/branding.cfg`, three keys | Same file-based rule as the rest: no dependency, survives restart. |
| Range | **50% – 180%** | Under 50% the subtitle is unreadable; over 180% the block collides with chat on a 1080p screen. |
| How to change it | `/textdraws` panel, or `TB_SetScale()` from code | Presets for quick work, exact numbers for tuning. |

## 2. Shape of the code

```
textdraw-branding-config.inc
  BRAND_SCALE_DEFAULT 100 · BRAND_SCALE_MIN 50 · BRAND_SCALE_MAX 180 · BRAND_SCALE_FILE "branding.cfg"

textdraw-branding.inc
  TB_Scale                       state, loaded from file at init
  TB_LoadSettings()              read branding.cfg, ignore out-of-range values
  TB_SaveSettings()              write scale / top / accent
  TB_Destroy()                   free every slot (pixels + title + sub + rule)
  TB_Build()                     rebuild; geometry multiplied by TB_Scale/100
  TB_SetScale / TB_SetTop / TB_SetAccent   clamp → apply → persist
  TB_Apply(adminid, why[])       destroy → build → re-show → save → log
  TB_OnDialogResponse()          the five panel dialogs
```

Scale pivots:

- Horizontal: the whole block scales **about x=320**, so it stays centred.
- Vertical: the block is anchored at `BRAND_PIX_TOP`, so growing it never pushes
  the mark off the top edge.
- `BRAND_ASPECT_FIX` (1.625) is applied *after* the user scale: it corrects the
  640x480 canvas against a 19.5:9 display, it is not part of the setting.

## 3. Flow

```
OnGameModeInit → TB_Init → TB_LoadSettings → TB_Build (stored scale)

admin types /textdraws ─────────────→ panel
panel → skala ──────────────────────→ TB_SetScale(value)
                                          ├─ clamp 50..180
                                          ├─ TB_Destroy()      (no pool leak)
                                          ├─ TB_Build()        (geometry × k)
                                          ├─ re-show for every player still visible
                                          ├─ TB_SaveSettings()
                                          └─ log "settings scale=… top=… accent=…"
```

A player who hid the badge with `/logo` is **not** forced back on: `TB_Visible[]`
is respected by `TB_Apply`.

## 4. TextDraw budget

Scale does **not** add boxes — only geometry changes.

| Scale | Boxes | Note |
|---|---|---|
| 50% | 176 | ~80x51 px |
| **100%** | **176** | ~161x102 px (baseline) |
| 130% | 176 | ~209x133 px |
| 180% | 176 | ~290x184 px, already reaching chat on 1080p |

Total drawn sprites = 176 boxes + 2 text lines = **178**, under the ~195-per-pass
limit some clients have, and 179 slots against the 2048 global pool.

## 5. The panel

`/textdraws` opens the main menu straight away — no arguments to remember:

```
TextDraw - pengaturan HUD
  Skala HUD              100%
  Posisi dari atas       11 unit
  Warna aksen            Crimson
  Logo saya              Tampil
  Skala manual (ketik 50-180)
  Reset ke default
  Tutup
```

Sub-menus (each with a `<- kembali` row):

- **Skala HUD**: 60/70/80/90/100/110/120/130/150/180, an `<-- aktif` marker, plus
  `Ketik angka sendiri` → input dialog 50-180 (out-of-range values are clamped and
  the message says so).
- **Posisi dari atas**: 0-40 units, step 2.
- **Warna aksen**: Crimson / Putih / Gold / Cyan (colours the subtitle line).
- **Logo saya**: toggle for the admin's own screen (same as `/logo`).

Every change applies immediately, writes `branding.cfg`, and logs one line.

## 6. Validation

| Test | How | Expected |
|---|---|---|
| Compile | `./build.sh` | 0 errors, 0 warnings |
| Boot default | boot with no `branding.cfg` | log `scale=100%`, `176/176 boxes` |
| Boot persist | write `scale=130`, boot | log `scale=130%` |
| Manual scale | panel → input `85` | 85%, back to the sub-menu |
| Lower clamp | input `10` | applied 50%, message mentions the clamp |
| Upper clamp | input `400` | applied 180% |
| Permission | plain player types `/textdraws` | rejected, nothing changed |
| Hide respected | `/logo` then change scale | badge stays hidden |
| Pool flat | change scale 5x | TextDraw count unchanged |

## 7. Risks

| Risk | Mitigation |
|---|---|
| `TextDrawDestroy` skipped → 176 slots leak per change | `TB_Apply` always destroys before building, and every slot is reset to `INVALID_TEXT_DRAW` |
| Large scale collides with chat on small screens | hard cap at 180%, block ends ~184 px from the top |
| Corrupt value in the file (`"abc"`, `9999`) | `strval` + range check while loading; out-of-range keys ignored |
| Admin mis-click | change is visible instantly and reversible (`Reset ke default`) |

## 8. Rollback

Back to baseline: `/textdraws` → `Reset ke default`, or delete
`scriptfiles/branding.cfg` and restart.
