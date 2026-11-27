# Install

## Requirements

| Need | Version | Notes |
|---|---|---|
| open.mp server | 1.6.x | Provides `omp-stdlib` and the TextDraw natives. |
| Pawn compiler | 3.10.10 | Tested. Any 3.10.x should work. |
| Global TextDraw slots | 179 free | 176 artwork cells + title + subtitle (+1 if the rule is enabled), against the 2048 pool. |
| Everything else | none | No YSI, no MySQL, no command dispatcher, no admin system, no include beyond `open.mp`. |

## The three files

```
textdraw-branding.inc            the feature (all functions, dialogs, commands)
textdraw-branding-config.inc     geometry, palette, wordmark, limits
textdraw-branding-pixels.inc     generated run table for the artwork
```

Keep them in the **same directory** — the main include pulls the other two with
quoted `#include`s that resolve next to it.

## Where to put them

| Setup | Action |
|---|---|
| open.mp server | Copy all three into `pawno/include/` (or the folder you pass with `-i`). |
| sampctl project | Copy into `dependencies/` and add that folder with `-i dependencies`. No package manifest is shipped, so `sampctl package install` is not used. |
| Several gamemodes | One shared copy is enough; the include has a guard, so including it twice is a no-op. |

## Wire the callbacks

```pawn
#include <open.mp>

// Who may open /textdraws. Point this at your own rank system.
#define TB_ADMIN_CHECK(%0) (IsPlayerAdmin(%0))

#include <textdraw-branding>

public OnGameModeInit()
{
    TB_Init();                                  // load settings + build the block
    return 1;
}

public OnPlayerConnect(playerid)                { TB_OnConnect(playerid);    return 1; }
public OnPlayerSpawn(playerid)                  { TB_OnSpawn(playerid);      return 1; }
public OnPlayerDisconnect(playerid, reason)     { TB_OnDisconnect(playerid); return 1; }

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

`examples/hud_demo.pwn` in this repository is exactly this file and is the one the
build gate compiles.

## Which callbacks are actually required

| Callback | Needed for | If you skip it |
|---|---|---|
| `TB_Init()` in `OnGameModeInit` | everything | nothing is created; show calls still build lazily on first use, but settings are never loaded. |
| `TB_OnConnect` | the badge appearing after connect | no badge, because the attach timer is armed here. |
| `TB_OnSpawn` | badge surviving death | the block is usually still there, but some clients drop TextDraws on the death camera and it stays gone until reconnect. |
| `TB_OnDisconnect` | correct bookkeeping | harmless: the per-player flag is stale until that slot is reused and `TB_OnConnect` resets it. |
| `TB_OnDialogResponse` | `/textdraws` | the panel opens but nothing you press does anything. |
| `TB_OnPlayerCommandText` | `/logo`, `/textdraws` | no commands at all. Set `TB_USE_COMMAND_HOOK 0` and drive the API yourself if your gamemode has its own parser (see [INTEGRATION.md](INTEGRATION.md)). |

## First run

Boot the server and look for the build line:

```
[BRAND] badge built: 176/176 boxes (55x35 cells) scale=100%
```

Then connect. The badge is armed 900 ms after the connection (a TextDraw sent
during `OnPlayerConnect` is dropped by the client), so it appears just after the
login/spawn moment, not instantly.

`scriptfiles/branding.cfg` does **not** exist on a fresh install — it is written the
first time scale, offset or accent changes. Deleting it returns the block to the
compiled defaults.

## Verify your own install

```bash
./build.sh                # in this repo: 0 errors, 0 warnings
```

| Check | Expected |
|---|---|
| Compile | 0 errors, 0 warnings (this package fails on warnings on purpose) |
| Boot log | `badge built: 176/176 boxes` |
| Connect | block appears at the top centre, above the radar and below the chat box |
| `/logo` | badge hides; `/logo` again shows it |
| `/textdraws` | panel opens **if** `TB_ADMIN_CHECK` passes |
| Change scale | block grows/shrinks around the screen centre, never falls off the top |
| Restart | the last scale/offset/accent is still applied |

## Updating

Replace the three includes and keep your own edits in
`textdraw-branding-config.inc` — that file is yours. If you regenerate the artwork,
`textdraw-branding-pixels.inc` is replaced as well; see [ARTWORK.md](ARTWORK.md).

### Compatibility with the legacy target

The include maps the British spellings (`TextDrawColour`,
`TextDrawBackgroundColour`, `TextDrawBoxColour`) onto the American ones when the
compiler only has the latter, so the same source is expected to build against the
0.3.7 stdlib. **Only open.mp 1.6.7 is gated here** — there is no complete 0.3.7
stdlib on the build machine, so that target is untested. If you build for 0.3.7,
include `<a_samp>` first (the package detects it and does not pull `open.mp`).
