# Integrating with an existing gamemode

The package assumes nothing. This page covers the four things a real gamemode
usually already has and how to wire the badge into each: a command dispatcher, an
admin rank check, a logger, and a dialog id namespace.

---

## 1. Command dispatcher

### `COMMAND:` macro on top of a `stock`-based dispatcher

```pawn
#define TB_USE_COMMAND_HOOK (0)          // we route commands ourselves
#include <textdraw-branding>

COMMAND:logo(playerid, params[])
{
    #pragma unused params
    return TB_ToggleLogo(playerid);
}

COMMAND:hud(playerid, params[])
{
    #pragma unused params

    if (!Admin_HasLevel(playerid, LEVEL_ADMIN))
    {
        SendClientMessage(playerid, COLOR_RED, "[HUD] Hanya admin.");
        return 1;
    }
    return TB_ShowMenu(playerid);
}
```

### YSI `y_commands`

```pawn
#include <YSI_Coding\y_commands>

YCMD:logo(playerid, params[], help)
{
    if (help)
    {
        SendClientMessage(playerid, -1, "Tampilkan/sembunyikan badge server.");
        return 1;
    }
    return TB_ToggleLogo(playerid);
}

YCMD:textdraws(playerid, params[], help)
{
    if (help)
    {
        SendClientMessage(playerid, -1, "Panel pengaturan HUD.");
        return 1;
    }
    if (!Admin_HasLevel(playerid, LEVEL_ADMIN)) return 1;
    return TB_ShowMenu(playerid);
}
```

With YSI the hook must stay **off** (`TB_USE_COMMAND_HOOK 0`), otherwise both your
dispatcher and `TB_OnPlayerCommandText` answer the same text.

### Keeping the built-in parser

If your gamemode has no dispatcher, leave the hook on and forward the callback:

```pawn
public OnPlayerCommandText(playerid, cmdtext[])
{
    if (TB_OnPlayerCommandText(playerid, cmdtext)) return 1;
    return 0;
}
```

---

## 2. Admin check

```pawn
#define TB_ADMIN_CHECK(%0) Admin_HasLevel(%0, LEVEL_ADMIN)
```

`%0` is the player id. The macro is used in `TB_OnPlayerCommandText` (before the
panel opens) and at the top of **every** dialog branch, so a player cannot reopen a
sub-dialog by replaying a response after losing rank.

A rank check that touches the database is fine here: it runs once per command or
dialog response, never per tick.

---

## 3. Logging

```pawn
#define TB_LOG(%0) Log_Write("brand", %0)
```

The sink receives a `char[]` holding one already-formatted line (`[BRAND] settings
scale=120% top=6.0 accent=Gold skala diubah`). Anything that accepts a string works:
`print`, a file writer, a Discord bridge. Do not pass a format string with arguments
— the arguments are already applied.

---

## 4. Dialog ids

`TB_DIALOG_BASE` defaults to `32000`, which is above the id range most gamemodes
hand out (`0..99` from an enum). Two rules:

- If your gamemode has dialogs above 32000, move the base:
  `#define TB_DIALOG_BASE 41000`.
- Never let two features share an id. `TB_OnDialogResponse` returns `true` for its
  five ids and your own handler must stop there, so a collision means whichever
  handler runs first eats the response.

```pawn
public OnDialogResponse(playerid, dialogid, response, listitem, inputtext[])
{
    if (TB_OnDialogResponse(playerid, dialogid, response, listitem, inputtext)) return 1;
    if (Billiard_OnDialogResponse(playerid, dialogid, response, listitem, inputtext)) return 1;
    return Player_OnDialogResponse(playerid, dialogid, response, listitem, inputtext);
}
```

---

## 5. Using the API from other modules

The badge is global, so settings changes affect everyone — treat them like a server
setting, not a player preference.

```pawn
// event start: bigger, gold, lower
TB_SetAccent(2);
TB_SetTop(18.0);
TB_SetScale(130);

// back to normal afterwards
TB_SetAccent(0);
TB_SetTop(11.0);
TB_SetScale(100);
```

Each setter applies and saves, so three calls do three rebuilds. To do it in one
pass, assign the state and call `TB_Apply` once:

```pawn
// only if you deliberately want one rebuild — these are the module globals
TB_Accent = 2;
TB_Top    = 18.0;
TB_Scale  = 130;
TB_Apply(INVALID_PLAYER_ID, "event mode");
```

Per-player control (a lobby-only watermark, hiding it during a cutscene):

```pawn
TB_HideForPlayer(playerid);        // hide, keep the flag off
TB_ShowForPlayer(playerid);        // show again
if (TB_IsVisible(playerid)) { /* ... */ }
```

Remember `TB_OnSpawn` re-shows the badge for players whose flag is still on; if you
want it hidden while racing, either call `TB_HideForPlayer` after spawn or guard
your own spawn code.

---

## 6. Migrating from the original in-gamemode module

The feature used to live inside one gamemode as `Branding_*`. Two options:

**Keep the old call sites** — define `TB_LEGACY_NAMES` before the include:

| Old | New |
|---|---|
| `Branding_Init()` | `TB_Init()` |
| `Branding_OnConnect(p)` | `TB_OnConnect(p)` |
| `Branding_OnSpawn(p)` | `TB_OnSpawn(p)` |
| `Branding_OnDisconnect(p)` | `TB_OnDisconnect(p)` |
| `Branding_OnDialogResponse(...)` | `TB_OnDialogResponse(...)` |
| `Branding_ShowForPlayer(p)` / `Branding_HideForPlayer(p)` | `TB_ShowForPlayer` / `TB_HideForPlayer` |
| `Branding_Apply(id, why)` | `TB_Apply(id, why)` |

**Rename call sites** — the cleaner option; the mapping above is the whole diff.

Three differences that need attention either way:

1. **No `CMD_Register`.** The old module registered `/logo` and `/textdraws` with the
   gamemode's dispatcher. This package has its own parser or none — pick one
   (section 1). Registering the same command twice means it fires twice.
2. **Dialog ids moved** from the gamemode enum (`DIALOG_BRAND_*`, undefined values) to
   `TB_DIALOG_BASE+0..4` (32000..32004). Remove the old enum entries so the range
   cannot collide, and let `TB_OnDialogResponse` handle them.
3. **Settings file name is unchanged** (`scriptfiles/branding.cfg`, same three keys),
   so an existing install keeps its saved scale and accent.

The old module's config file also carried `BRAND_SUB_COLOUR`; the colour now comes
from `BRAND_ACCENT_COLOURS[accent]`. Delete the macro — leaving it defined does
nothing.

---

## 7. Pool budget alongside other TextDraw UIs

| Owner | Slots |
|---|---|
| This badge (default config) | 178 |
| Rule enabled | +1 |
| `BRAND_HUD_MARK 0` (text only) | 2 |

Against the 2048 global pool that leaves plenty for other interfaces, and the count
does not drift when an admin changes scale, because `TB_Apply` destroys before it
builds. If you run several TextDraw interfaces, keep the per-player interfaces under
200 live slots — the global pool and the per-player pool are separate.
