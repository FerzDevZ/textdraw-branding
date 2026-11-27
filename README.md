# textdraw-branding

A persistent server badge for **open.mp / SA-MP**, drawn entirely with TextDraws.

The AS monogram is rasterised into axis-aligned boxes at compile time and rendered as
global TextDraw sprites, with a typographic wordmark under it. No DFF, no TXD, no
custom model download, no PlayerTextDraw RPC. Players get the block on connect and
after every respawn, `/logo` hides it for one player, and `/textdraws` opens a panel
for scale, vertical offset and accent colour.

![preview](assets/branding_preview.png)

## Features

- **178 global TextDraw slots, flat.** 176 artwork cells + title + subtitle (+1 if
  the hairline rule is enabled). Changing settings destroys and rebuilds, so the pool
  never drifts no matter how often an admin resizes the block.
- **No dependencies.** No gamemode, no command dispatcher, no YSI, no database, no
  admin system. Three macros wire it to whatever you already have.
- **Host-controlled.** Admin check, log sink, feedback colours, dialog id base and
  command handling are defined by you, before the include.
- **Aspect correction** for wide displays, measured rather than guessed:
  `BRAND_ASPECT_FIX` fixes the 640x480 canvas against a 16:9+ screen.
- **Settings persist** in `scriptfiles/branding.cfg` (`scale`, `top`, `accent`).
- **Artwork is data.** `tools/branding_badge.py` turns a PNG into the run table the
  include renders, so the badge is regenerated, never hand-placed.

## 60-second install

1. Copy the three includes into a folder on your include path:

```
textdraw-branding.inc
textdraw-branding-config.inc
textdraw-branding-pixels.inc
```

2. Wire six calls:

```pawn
#include <open.mp>

#define TB_ADMIN_CHECK(%0) (IsPlayerAdmin(%0))   // your own rank check
#include <textdraw-branding>

public OnGameModeInit()                     { TB_Init();                  return 1; }
public OnPlayerConnect(playerid)            { TB_OnConnect(playerid);     return 1; }
public OnPlayerSpawn(playerid)              { TB_OnSpawn(playerid);       return 1; }
public OnPlayerDisconnect(playerid, reason) { TB_OnDisconnect(playerid);  return 1; }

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

3. Boot. The log should say:

```
[BRAND] badge built: 176/176 boxes (55x35 cells) scale=100%
```

In game: `/logo` toggles your own badge, `/textdraws` opens the panel (permission
checked by `TB_ADMIN_CHECK`).

## Documentation

| Document | What it covers |
|---|---|
| [docs/INSTALL.md](docs/INSTALL.md) | requirements, where the files go, which callbacks are actually required, first-run expectations, verify checklist, 0.3.7 note |
| [docs/API.md](docs/API.md) | every public function: parameters, returns, side effects, call order, slot cost |
| [docs/CONFIGURATION.md](docs/CONFIGURATION.md) | every `BRAND_*` macro and every `TB_*` hook, the `branding.cfg` format, and recipes (new name, text-only HUD, taller mark, per-server settings) |
| [docs/COMMANDS.md](docs/COMMANDS.md) | `/logo` and `/textdraws` semantics, the whole panel tree, dialog ids, how to disable the hook |
| [docs/ARTWORK.md](docs/ARTWORK.md) | the PNG → boxes pipeline, generator knobs, replacing the logo, scoring, aspect math, budget |
| [docs/INTEGRATION.md](docs/INTEGRATION.md) | wiring into a `COMMAND:` dispatcher or YSI `y_commands`, admin ranks, logging, dialog namespaces, calling the API from other modules, migrating from `Branding_*` |
| [docs/TROUBLESHOOTING.md](docs/TROUBLESHOOTING.md) | symptom → cause → fix for render, panel, settings and compiler problems |
| [docs/TEXTDRAW-SCALE.md](docs/TEXTDRAW-SCALE.md) | design notes for the scale/offset/accent settings: measured numbers per scale, validation matrix, risks |
| [CHANGELOG.md](CHANGELOG.md) | what changed in each release |

## Host hooks

All optional, all defined **before** the `#include`:

| Hook | Default | Meaning |
|---|---|---|
| `TB_ADMIN_CHECK(%0)` | `(true)` | Who may open `/textdraws`. Point it at your rank system. |
| `TB_COLOR_INFO` | `0x8AB4F8FF` | Feedback colour. |
| `TB_COLOR_ERROR` | `0xE03B3BFF` | Error colour. |
| `TB_LOG(%0)` | `print(%0)` | One-line log sink (receives a `char[]`). |
| `TB_USE_COMMAND_HOOK` | `1` | `0` = do not parse `/logo` / `/textdraws`; call the API yourself. |
| `TB_DIALOG_BASE` | `32000` | First dialog id; the panel uses five consecutive ids. |
| `TB_LEGACY_NAMES` | off | `1` = also expose the old `Branding_*` names. |

## API at a glance

Full signatures, returns and side effects: [docs/API.md](docs/API.md).

| Function | Purpose |
|---|---|
| `TB_Init()` | load settings, build the block (once, from `OnGameModeInit`) |
| `TB_Destroy()` | free every slot, safe twice |
| `TB_OnConnect` / `TB_OnSpawn` / `TB_OnDisconnect` | player lifecycle hooks |
| `TB_ShowForPlayer` / `TB_HideForPlayer` / `TB_Toggle` / `TB_IsVisible` | per-player visibility |
| `TB_SetScale` / `TB_SetTop` / `TB_SetAccent` | change + rebuild + persist |
| `TB_GetScale` / `TB_GetTop` / `TB_GetAccent` | read current settings |
| `TB_Apply(adminid, why[])` | one rebuild for several changes, with an audit line |
| `TB_ShowMenu` / `TB_ShowScaleMenu` / `TB_ShowTopMenu` / `TB_ShowAccentMenu` | open a panel directly |
| `TB_OnDialogResponse` / `TB_OnPlayerCommandText` | forward these two callbacks |
| `TB_ToggleLogo` | the `/logo` body, for your own command layer |

## Build gate

```bash
./build.sh        # examples/hud_demo.pwn -> build/hud_demo.amx
```

The gate fails on **any** warning — open.mp promotes several legacy natives to
warnings, so "compiles with warnings" is not green here.

Verified on Pawn compiler 3.10.10 + open.mp stdlib:

| Check | Result |
|---|---|
| `./build.sh` | 0 errors, 0 warnings, 22 410-byte AMX |
| Boot on a real server | `badge built: 176/176 boxes (55x35 cells) scale=100%` |
| `BRAND_HUD_MARK 0` variant | builds, boots with `0/176 boxes`, wordmark still shows |
| Alternate host config (`TB_USE_COMMAND_HOOK 0`, `TB_LEGACY_NAMES`, custom dialog base, admin check, log sink) | 0 warnings |

## Why global TextDraws

The Android client this shipped on force-closes when it receives the per-player
TextDraw RPC — bisected live — while global TextDraws only need `Show`/`Hide` per
player. Personal state stays per player; only the drawing surface is shared.

That client also does not download custom models, so an `mdl-<id>:<texture>` font-4
sprite renders nothing there. A box mosaic depends on no asset at all.

## Compatibility

| Target | Status |
|---|---|
| open.mp 1.6.x | Built, booted and gated |
| SA-MP 0.3.7-R2 | Spelling shim included (`TextDrawColour` → `TextDrawColor`), expected to build; **not gated here** (no complete 0.3.7 stdlib on the build machine) |
| Slot cost | 178 of the 2048 global pool |

## Pemasangan cepat (ID)

1. Salin `textdraw-branding.inc`, `textdraw-branding-config.inc` dan
   `textdraw-branding-pixels.inc` ke folder include kamu.
2. `#include <textdraw-branding>`, lalu panggil `TB_Init()` di `OnGameModeInit` dan
   lima hook lain (lihat contoh di atas).
3. Ganti `TB_ADMIN_CHECK` ke cek admin gamemode kamu — kalau dibiarkan, `/textdraws`
   terbuka untuk semua pemain.
4. Nama server diubah di `textdraw-branding-config.inc`
   (`BRAND_TITLE_TEXT`, `BRAND_SUB_TEXT`). Skala, jarak dari atas dan warna aksen
   diatur lewat `/textdraws`, tersimpan di `scriptfiles/branding.cfg`.
5. Tampilan gepeng di HP? Hitung ulang `BRAND_ASPECT_FIX` =
   `(lebar_layar/640) / (tinggi_layar/480)` lalu rebuild.
6. Logo baru: ganti `assets/logo_source.png` → `python3 tools/branding_badge.py` →
   `./build.sh`. Jangan edit `textdraw-branding-pixels.inc` dengan tangan.

## License

MIT — see [LICENSE](LICENSE).
