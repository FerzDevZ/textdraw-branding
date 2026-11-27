# Troubleshooting

Every entry is symptom → cause → fix. Check the server log first: the package logs
its own state, and most of these are answered by one of these lines.

```
[BRAND] badge built: 176/176 boxes (55x35 cells) scale=100%
[BRAND] badge attach player=3 shown=1
[BRAND] settings scale=120% top=6.0 accent=Gold skala diubah
[BRAND] admin FerzDevZ: skala diubah
[BRAND] badge build gagal: tidak ada box valid
```

---

## Render

| Symptom | Cause | Fix |
|---|---|---|
| Nothing appears after connect | `TB_OnConnect` is not called, or your `OnPlayerConnect` returns before reaching it | Forward the hook; then confirm `[BRAND] badge attach player=N shown=1` appears in the log |
| Log shows `badge attach ... shown=0` | The block could not be built: no valid runs, or the global pool is full | Check `BRAND_PIXEL_CLASSES` covers every class in the run table; check free global TextDraw slots |
| Appears, then vanishes after dying | `TB_OnSpawn` not wired; some clients drop TextDraws when the death camera takes over | Call `TB_OnSpawn(playerid)` from `OnPlayerSpawn` |
| Only the two text lines, no mark | `BRAND_HUD_MARK` is `0`, or every run's class is out of range | Set `BRAND_HUD_MARK (1)`, rebuild |
| Mark looks squashed / too wide | `BRAND_ASPECT_FIX` does not match the display | Compute `(screen_w / 640) / (screen_h / 480)` for your main client; `1.625` is 2340x1080 |
| Thin background lines between cells | `BRAND_BLEED` differs from `BLEED` in the generator | Keep both at `0.80` |
| Mark invisible on an Android client, fine on PC | The cells must use the sprite `LD_SPAC:white`. An `mdl-<id>:<texture>` font-4 sprite renders nothing on clients that do not download custom models | Do not edit `TB_Cell` to use a model string |
| Client force-closes when the badge appears | Something switched to PlayerTextDraws; that RPC crashes the client this was built against | Keep the block on global TextDraws; only `Show`/`Hide` per player |
| Block covers the chat box | Scale or offset too large for the resolution | `/textdraws` → `Reset ke default`, or lower `BRAND_SCALE_MAX` / `BRAND_TOP_MAX` |
| Slot count grows over time | `TB_Build()` is being called repeatedly without a destroy | Only change geometry through `TB_Apply` or the setters |

## Commands and panel

| Symptom | Cause | Fix |
|---|---|---|
| `/logo` does nothing | `TB_USE_COMMAND_HOOK` is `0`, or `OnPlayerCommandText` does not forward | Forward `TB_OnPlayerCommandText`, or call `TB_ToggleLogo` yourself |
| `/textdraws` prints "Hanya admin" to a player who *is* admin | `TB_ADMIN_CHECK` still has the default `(true)`… or points at a check that does not resolve that player | Fix the macro; it must return `true` for an admin |
| `/textdraws` opens nothing at all | Hook off, admin check false, or a dialog id collision swallowing the response | Set `TB_USE_COMMAND_HOOK 1`, verify the check, move `TB_DIALOG_BASE` |
| Panel opens, but pressing a row does nothing | `OnDialogResponse` does not forward to `TB_OnDialogResponse`, or another handler returns `1` first | Forward it before your own handlers |
| Choosing a scale closes the panel instead of reopening it | Your handler returns `1` for every dialog id, so the sub-dialog never reopens | Return `1` only when `TB_OnDialogResponse` returns `true` |
| Manual input applies the wrong number | Input is clamped to 50..180 by design, and the message says so | Enter a value inside the range |

## Settings

| Symptom | Cause | Fix |
|---|---|---|
| Scale resets after restart | `scriptfiles/branding.cfg` cannot be written (missing directory, read-only, wrong working directory) | Create `scriptfiles/`, check permissions, confirm the file appears after a change |
| Hand-edited values are ignored | Out-of-range values are dropped on load, and `top` is read as an integer | Keep `scale` 50..180, `top` 0..40, `accent` 0..3 |
| Two servers share settings unexpectedly | Both use the default `BRAND_SCALE_FILE` | Give each its own file name per gamemode |

## Compiler

| Symptom | Cause | Fix |
|---|---|---|
| `warning 200: symbol "…" is truncated to 31 characters` | An include guard longer than 31 characters | Keep guards short — the shipped ones are `_textdraw_branding_included`, `_tdb_config_included`, `_tdb_pixels_included` |
| `warning 213: tag mismatch: expected tag "Text"` on calls into the block | The pawncc 3.10.10 quirk: a file that declares `public` functions next to `Text:` arrays loses the array tags | Keep `public` callbacks in the main `.pwn` and let modules expose `stock` handlers; or declare the arrays untagged and cast explicitly (`TextDrawShowForPlayer(p, Text:arr[i])`) |
| `undefined symbol "TextDrawColour"` on 0.3.7 | `a_samp` was included *after* this package, so the spelling shim never ran | `#include <a_samp>` first |
| `undefined symbol "TextDrawSetProportional"` | Very old include set | Update your server includes |
| Build fails only in CI | CI has a different `-i` path | Pass the package directory with `-i`; the includes resolve the config and pixels files next to themselves |

## Known limits

- Only **open.mp 1.6.7** is gated by `./build.sh`. The legacy 0.3.7 path is expected
  to work (spelling shim included) but is untested here.
- `TB_ADMIN_CHECK` defaults to allowing everyone, because the package cannot know
  your rank system. Change it before going public.
- The badge is one global block: two servers in one process cannot have two
  different badge states.
