# textdraw-branding

A persistent server badge for **open.mp / SA-MP**, drawn entirely with TextDraws.

The AS monogram is rasterised into axis-aligned boxes at build time and rendered
as a set of global TextDraw sprites, with a typographic wordmark under it. No DFF,
no TXD, no custom model download, no PlayerTextDraw RPC. Players get the block on
connect and after every respawn, `/logo` hides it for one player, and `/textdraws`
opens an admin panel for scale, vertical offset and accent colour.

![preview](assets/branding_preview.png)

## What you get

- **~179 global TextDraw slots**, flat: 176 artwork cells + title + subtitle (+ an
  optional hairline rule). Settings changes destroy-and-rebuild, so the pool never
  grows no matter how often an admin tweaks it.
- **Nothing to install** beyond the include itself: no command dispatcher, no YSI,
  no database, no admin system. Three optional macros wire it to whatever you have.
- **Aspect correction** for wide displays: one x unit is wider than one y unit on a
  16:9 canvas, so the vertical axis is scaled by a measured ratio (`BRAND_ASPECT_FIX`)
  or the mark comes out stretched.
- **Persisted settings** in `scriptfiles/branding.cfg` (`scale`, `top`, `accent`).
- **Artwork regeneration** from a PNG: `tools/branding_badge.py` emits the run table
  that the include renders, so the badge is data, not hand-placed coordinates.

## Install

Copy the three includes into a directory already on your include path
(`pawno/include`, `dependencies/`, or anything passed with `-i`):

```
textdraw-branding.inc
textdraw-branding-config.inc
textdraw-branding-pixels.inc
```

Then, in your gamemode:

```pawn
#include <textdraw-branding>

public OnGameModeInit()
{
    TB_Init();                     // builds the block
    return 1;
}

public OnPlayerConnect(playerid)  { TB_OnConnect(playerid);  return 1; }
public OnPlayerSpawn(playerid)    { TB_OnSpawn(playerid);    return 1; }
public OnPlayerDisconnect(playerid, reason) { TB_OnDisconnect(playerid); return 1; }

public OnDialogResponse(playerid, dialogid, response, listitem, inputtext[])
{
    if (TB_OnDialogResponse(playerid, dialogid, response, listitem, inputtext)) return 1;
    return 0;
}

public OnPlayerCommandText(playerid, cmdtext[])
{
    if (TB_OnPlayerCommandText(playerid, cmdtext)) return 1;
    return 0;
}
```

Host hooks, all optional, all defined **before** the `#include`:

| Hook | Default | Meaning |
|---|---|---|
| `TB_ADMIN_CHECK(%0)` | `(true)` | Who may open `/textdraws`. Point it at your rank system. |
| `TB_COLOR_INFO` | `0x8AB4F8FF` | Feedback colour. |
| `TB_COLOR_ERROR` | `0xE03B3BFF` | Error colour. |
| `TB_LOG(%0)` | `print(%0)` | One-line log sink (receives a `char[]`). |
| `TB_USE_COMMAND_HOOK` | `1` | `0` = do not parse `/logo` / `/textdraws`; call the API yourself. |
| `TB_DIALOG_BASE` | `32000` | First dialog id; the panel uses five consecutive ids. |
| `TB_LEGACY_NAMES` | off | `1` = also expose the old `Branding_*` names. |

## API

Lifecycle and rendering:

| Function | Notes |
|---|---|
| `TB_Init()` | Load settings, build the block. Call once from `OnGameModeInit`. |
| `TB_Destroy()` | Frees every slot. Safe to call twice. |
| `TB_OnConnect(playerid)` | Arms the badge on a timer (a TextDraw sent during `OnPlayerConnect` is dropped by the client). |
| `TB_OnSpawn(playerid)` | Re-shows the block; some clients drop it on the death camera. |
| `TB_OnDisconnect(playerid)` | Clears the per-player flag. |
| `TB_ShowForPlayer(playerid)` / `TB_HideForPlayer(playerid)` | Per-player visibility. |
| `TB_Toggle(playerid)` | Flip visibility, returns the new state. |
| `TB_IsVisible(playerid)` | Current state. |

Settings, applying immediately and persisting:

| Function | Range |
|---|---|
| `TB_SetScale(value)` | `BRAND_SCALE_MIN`..`BRAND_SCALE_MAX` (50..180), 100 = baseline |
| `TB_SetTop(Float:value)` | `BRAND_TOP_MIN`..`BRAND_TOP_MAX` (0..40 units from the top) |
| `TB_SetAccent(value)` | `0`..`BRAND_ACCENT_COUNT-1` |
| `TB_GetScale()` / `TB_GetTop()` / `TB_GetAccent()` | Read back |
| `TB_Apply(adminid, why[])` | Rebuild + re-show + save; logs who changed what |

Commands (when `TB_USE_COMMAND_HOOK` is on): `/logo` toggles the badge for the
calling player, `/textdraws` opens the settings panel for `TB_ADMIN_CHECK`.

## Knobs

Everything visual lives in `textdraw-branding-config.inc`: palette per pixel class,
`BRAND_BLEED` (cell overlap), `BRAND_HUD_MARK` (draw the mosaic at all),
`BRAND_ASPECT_FIX`, the wordmark strings and their letter sizes, the rule, the
scale/offset limits and the settings file name.

## Regenerating the artwork

The run table in `textdraw-branding-pixels.inc` is generated, never hand-edited:

```bash
python3 tools/branding_badge.py                     # writes the include + preview
BRAND_TARGET_W=52 BRAND_CELL=1.0 python3 tools/branding_badge.py
```

The generator flood-fills from the border so counters inside `A` and `S` stay
transparent, takes colour from one diagonal projection so neighbouring cells never
alternate, and merges horizontal runs into rectangles. Past ~195 boxes in one pass
the client starts dropping sprites, so `BRAND_MAX_BOXES` caps the table.

`tools/branding_score.py` scores a reconstruction against the source PNG for
several cell sizes and writes `assets/recon_*.png` for eyeballing.

## Build gate

```bash
./build.sh        # examples/hud_demo.pwn -> build/hud_demo.amx
```

The gate fails on **any** warning: open.mp promotes several legacy natives to
warnings, so "compiles with warnings" is not green here. Verified on
Pawn compiler 3.10.10 + open.mp stdlib (0 errors, 0 warnings), and the AMX boots
with `[BRAND] badge built: 176/176 boxes (55x35 cells) scale=100%`.

## Why global TextDraws (and not PlayerTextDraws)

The Android client this shipped on force-closes when it receives the per-player
TextDraw RPC — bisected live — while global TextDraws only need `Show`/`Hide` per
player. Personal state is still per player; only the drawing surface is shared.

That client also does not download custom models, so an `mdl-<id>:<texture>`
font-4 sprite renders nothing there. A box mosaic depends on no asset at all.

## Compatibility

- open.mp 1.6.x (built and boot-tested), SA-MP 0.3.7-R2 should work as-is since the
  includes use only native TextDraw functions, but only open.mp is gated here.
- Slot cost: 179 global TextDraws against the 2048 global pool.

## Pemasangan cepat (ID)

1. Salin `textdraw-branding.inc`, `textdraw-branding-config.inc`,
   `textdraw-branding-pixels.inc` ke folder include kamu.
2. `#include <textdraw-branding>` lalu panggil `TB_Init()` di `OnGameModeInit` dan
   enam hook di tabel di atas.
3. Ganti `TB_ADMIN_CHECK` ke cek admin gamemode kamu, kalau tidak `/textdraws`
   terbuka untuk semua pemain.
4. Ubah teks logo di `textdraw-branding-config.inc`
   (`BRAND_TITLE_TEXT`, `BRAND_SUB_TEXT`), lalu `/textdraws` untuk mengatur skala,
   jarak dari atas dan warna aksen tanpa recompile.

## License

MIT — see [LICENSE](LICENSE).
