# API reference

Every public symbol, what it does, what it returns, and what it touches. All
functions are `stock`, so a host that does not call them costs nothing.

Conventions:

- Call `TB_Init()` once from `OnGameModeInit` before anything else.
- Player arguments are validated (`0..MAX_PLAYERS-1` and connected where relevant);
  an invalid id returns `0`/`false` instead of touching state.
- Settings functions already persist. You do not need to call `TB_SaveSettings()`
  yourself.
- The block is global: one build is shared by every player, so scale/offset/accent
  are server settings, not player preferences. Visibility is per player.

---

## Lifecycle

### `stock TB_Init()`
Loads `scriptfiles/branding.cfg`, builds the block, clears every per-player
visibility flag.

Returns `1`.

```pawn
public OnGameModeInit()
{
    TB_Init();
    return 1;
}
```

Called twice it is harmless: `TB_Build()` returns early when the block already
exists, and the visibility flags are simply cleared again.

### `stock TB_Build()`
Creates every TextDraw of the block at the current settings. Called implicitly by
`TB_Init` and by `TB_ShowForPlayer`.

Returns `1` when something was created (`1` if the block was already built;
`1` if only the wordmark exists, e.g. with `BRAND_HUD_MARK 0`; `0` if nothing at all
could be created). You normally never call it directly — use `TB_Apply`.

### `stock TB_Destroy()`
Destroys every slot of the block and resets the handles to `INVALID_TEXT_DRAW`.
Safe to call twice.

Returns `1`.

### `stock TB_Apply(adminid = INVALID_PLAYER_ID, const why[] = "")`
Destroy → build → re-show for every player who still had the badge → save settings
→ log one line. This is the single path that changes global geometry.

| Parameter | Meaning |
|---|---|
| `adminid` | Optional. When it is a valid player id, a second log line names them. Pass `INVALID_PLAYER_ID` for changes made by code. |
| `why[]` | Short reason, written to the log verbatim. |

Returns `1`.

```pawn
TB_SetScale(130);                                   // setter already applies + saves
TB_Apply(INVALID_PLAYER_ID, "event mode: big badge"); // or apply manually after
```

Players who hid the badge with `/logo` are **not** forced back on: `TB_Visible[]` is
respected.

---

## Rendering

### `stock TB_ShowForPlayer(playerid)`
Builds the block if needed and shows every element to that player.

Returns `1` on success, `0` if the id is out of range, the player is not connected,
or the block cannot be built.

### `stock TB_HideForPlayer(playerid)`
Clears the player's visibility flag and hides every element.

Returns `1` when something was hidden, `0` for an invalid id (the flag is cleared
either way).

### `stock bool:TB_Toggle(playerid)`
Hides when shown, shows when hidden.

Returns the **new** visibility state.

### `stock bool:TB_IsVisible(playerid)`
Current per-player state. Returns `false` for an invalid id.

### `stock TB_HideAll(playerid)`
Hides the elements **without** touching the visibility flag. Internal helper used by
`TB_HideForPlayer`; prefers `TB_HideForPlayer` unless you are re-showing right after.

---

## Player hooks

### `stock TB_OnConnect(playerid)`
Clears the visibility flag and arms `TB_OnAttach` after `BRAND_CONNECT_DELAY` ms
(900 by default). The delay exists because a TextDraw sent inside `OnPlayerConnect`
is dropped by the client before the connection is streaming.

Returns `1`, or `0` for an invalid id.

### `public TB_OnAttach(playerid)`
Timer target. Shows the badge and logs `[BRAND] badge attach player=N shown=1|0`.
Do not call it directly; it is a callback registered with `SetTimerEx`.

### `stock TB_OnSpawn(playerid)`
Re-shows the block. Some clients drop TextDraws when the death camera takes over,
so a respawn is the reliable moment to put it back.

Returns `1`/`0` like `TB_ShowForPlayer`.

### `stock TB_OnDisconnect(playerid)`
Clears the visibility flag. Returns `1`, `0` for an invalid id.

---

## Settings

All setters clamp into range, rebuild and persist; each returns `true` only when the
value actually changed (so calling one with the current value is a no-op, and
clamping onto an already-equal value also returns `false`).

| Function | Range | Unit |
|---|---|---|
| `stock bool:TB_SetScale(value)` | `BRAND_SCALE_MIN`..`BRAND_SCALE_MAX` (50..180) | percent, 100 = calibrated baseline |
| `stock bool:TB_SetTop(Float:value)` | `BRAND_TOP_MIN`..`BRAND_TOP_MAX` (0.0..40.0) | canvas units from the top edge |
| `stock bool:TB_SetAccent(value)` | `0`..`BRAND_ACCENT_COUNT-1` (0..3) | index into `BRAND_ACCENT_COLOURS` |

| Getter | Returns |
|---|---|
| `stock TB_GetScale()` | current percent |
| `stock Float:TB_GetTop()` | current offset |
| `stock TB_GetAccent()` | current accent index |

```pawn
if (TB_GetScale() < 120) TB_SetScale(120);
TB_SetTop(6.0);
TB_SetAccent(2);        // Gold
```

### `stock TB_SaveSettings()` / `stock TB_LoadSettings()`
Write / read `scriptfiles/branding.cfg`. Both return `1` on success and `0` when the
file cannot be opened. `TB_LoadSettings` ignores unknown keys and out-of-range
values, and clamps nothing else, so a hand-edited file cannot put the block in an
invalid state.

---

## Dialogs and commands

### `stock bool:TB_OnDialogResponse(playerid, dialogid, response, listitem, const inputtext[])`
Handles the five panel dialogs. Returns `true` when the dialog id belonged to this
package — return `1` from your own callback in that case, so the response does not
also reach your login/other dialog handlers.

### `stock bool:TB_OnPlayerCommandText(playerid, const cmdtext[])`
Parses `/logo` and `/textdraws` (case-insensitive, first token only, extra arguments
ignored). Returns `true` when the text was one of ours.

Returns `false` immediately when `TB_USE_COMMAND_HOOK` is `0`.

### `stock TB_ToggleLogo(playerid)`
The `/logo` body: toggles and sends the feedback message. Use it if your own command
layer already routes the command.

### Panel openers

| Function | Opens |
|---|---|
| `stock TB_ShowMenu(playerid)` | main settings menu (`TB_DIALOG_MENU`) |
| `stock TB_ShowScaleMenu(playerid)` | scale presets (`TB_DIALOG_SCALE`) |
| `stock TB_ShowTopMenu(playerid)` | vertical offset presets (`TB_DIALOG_TOP`) |
| `stock TB_ShowAccentMenu(playerid)` | accent colours (`TB_DIALOG_ACCENT`) |

They do not check permissions themselves — `TB_OnPlayerCommandText` checks
`TB_ADMIN_CHECK` before calling `TB_ShowMenu`. If you open a menu yourself, check
permission first.

---

## Data and internal helpers

Read-only state you may inspect:

| Symbol | Meaning |
|---|---|
| `TB_Visible[playerid]` | `bool` per-player visibility |
| `TB_Scale`, `TB_Top`, `TB_Accent` | current global settings |
| `TB_Pixel[BRAND_PIX_RUNS]` | `Text:` handles of the artwork cells |
| `TB_Title`, `TB_Sub`, `TB_Rule` | `Text:` handles of the wordmark elements |
| `TB_PixelColour[BRAND_PIXEL_CLASSES]` | resolved palette |
| `TB_AccentColour[BRAND_ACCENT_COUNT]`, `TB_AccentName[BRAND_ACCENT_COUNT][12]` | resolved accent palette and labels |

Internal, do not call from a gamemode: `TB_SY()`, `TB_SKY()` (scaling math) and
`TB_Cell()` (creates one sprite). `TB_Build()`, `TB_Destroy()`,
`TB_SaveSettings()` and `TB_LoadSettings()` are safe to call but are normally
driven by `TB_Init` / `TB_Apply`.

---

## Call order

```
OnGameModeInit   →  TB_Init()
OnPlayerConnect  →  TB_OnConnect()   ──(900 ms)──▶  TB_OnAttach()  →  ShowForPlayer
OnPlayerSpawn    →  TB_OnSpawn()     →  ShowForPlayer
OnDialogResponse →  TB_OnDialogResponse()  →  setter  →  TB_Apply  →  rebuild + save
OnPlayerCommandText → TB_OnPlayerCommandText() → TB_ToggleLogo() / TB_ShowMenu()
OnPlayerDisconnect → TB_OnDisconnect()
OnGameModeExit   →  TB_Destroy()      (optional, the server frees the pool anyway)
```

## Cost

| Item | Slots |
|---|---|
| Artwork cells | 176 (`BRAND_PIX_RUNS`) |
| Title + subtitle | 2 |
| Hairline rule | 1 when `BRAND_RULE_W > 0`, otherwise not created |
| **Total, default config** | **178** (179 with the rule enabled) |

Changing settings destroys and rebuilds, so the count never drifts.
