# Commands and panels

Two commands, both handled by `TB_OnPlayerCommandText()` when
`TB_USE_COMMAND_HOOK` is `1` (the default).

Parsing rules:

- The text must start with `/`; without it the function returns `false` at once.
- Only the **first token** matters (up to 15 characters). Arguments are ignored:
  `/logo 1` toggles exactly like `/logo`.
- Matching is case-insensitive, so `/LOGO` and `/TextDraws` work.
- Unknown commands return `false`, so your own command stack still sees them.
- Nothing is registered with `OnPlayerCommandText` beyond this check — there is no
  command table, no cooldown and no per-command state.

---

## `/logo`

Toggles the badge for the calling player only, and answers with one of:

```
[BRAND] Logo server: tampil. /logo untuk sembunyikan.
[BRAND] Logo server: disembunyikan. /logo untuk tampilkan.
[BRAND] Logo gagal ditampilkan.
```

The third message means the block could not be built (see
[TROUBLESHOOTING.md](TROUBLESHOOTING.md)).

Visibility is per player and survives respawn because `TB_OnSpawn` re-shows only if
the flag is still on. A global settings change (`/textdraws`) does not force a
hidden badge back on.

## `/textdraws`

Opens the settings panel. Permission is checked with `TB_ADMIN_CHECK`:

```pawn
#define TB_ADMIN_CHECK(%0) (IsPlayerAdmin(%0))
```

Default is `(true)` — everyone — which is fine for a test server and wrong for a
public one. When it fails the player sees:

```
[BRAND] Hanya admin yang bisa mengatur HUD.
```

### Panel tree

Main menu (`TB_DIALOG_MENU`):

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

| Row | Effect |
|---|---|
| Skala HUD | opens the preset list (`TB_DIALOG_SCALE`) |
| Posisi dari atas | opens the offset list (`TB_DIALOG_TOP`) |
| Warna aksen | opens the accent list (`TB_DIALOG_ACCENT`) |
| Logo saya | toggles this admin's own badge, then reopens the menu |
| Skala manual | opens an input dialog (`TB_DIALOG_SCALE_INPUT`) |
| Reset ke default | restores `BRAND_SCALE_DEFAULT`, `BRAND_PIX_TOP`, accent 0 |
| Tutup | closes |

Scale presets (`TB_DIALOG_SCALE`): 60, 70, 80, 90, 100, 110, 120, 130, 150, 180,
each with `<-- aktif` on the current one, then `Ketik angka sendiri` and `<- kembali`.

Offset presets (`TB_DIALOG_TOP`): 0..40 units in steps of `BRAND_TOP_STEP` (2), then
`<- kembali`.

Accent list (`TB_DIALOG_ACCENT`): the names from `BRAND_ACCENT_NAMES`, `<-- aktif`
marker, then `<- kembali`.

Manual input (`TB_DIALOG_SCALE_INPUT`): accepts any integer and clamps to
`BRAND_SCALE_MIN`..`BRAND_SCALE_MAX`. Out-of-range input is applied at the boundary
and the message says so:

```
[BRAND] Skala HUD = 180% (disesuaikan ke batas).
```

### Dialog ids

| Constant | Default id | Dialog |
|---|---|---|
| `TB_DIALOG_MENU` | 32000 | main menu |
| `TB_DIALOG_SCALE` | 32001 | scale presets |
| `TB_DIALOG_SCALE_INPUT` | 32002 | manual scale input |
| `TB_DIALOG_TOP` | 32003 | vertical offset |
| `TB_DIALOG_ACCENT` | 32004 | accent colours |

If your gamemode already uses ids in that range, define `TB_DIALOG_BASE` before the
include. **Never** pick an id range your login/other dialogs already own — a
collision means two handlers answer the same response.

### What a change does

Every applied change runs the same path: clamp → destroy the old block → rebuild at
the new geometry → re-show for everyone who still had it → write
`scriptfiles/branding.cfg` → one log line:

```
[BRAND] settings scale=120% top=6.0 accent=Gold skala diubah
[BRAND] admin FerzDevZ: skala diubah
```

---

## Turning the hook off

```pawn
#define TB_USE_COMMAND_HOOK (0)
#include <textdraw-branding>
```

Now nothing is parsed and you drive the feature yourself:

```pawn
public OnPlayerCommandText(playerid, cmdtext[])
{
    if (!strcmp(cmdtext, "/logo", true))
    {
        TB_ToggleLogo(playerid);
        return 1;
    }

    if (!strcmp(cmdtext, "/hud", true))
    {
        if (!IsPlayerAdmin(playerid))
        {
            SendClientMessage(playerid, 0xE03B3BFF, "Admin only.");
            return 1;
        }
        TB_ShowMenu(playerid);
        return 1;
    }
    return 0;
}
```

See [INTEGRATION.md](INTEGRATION.md) for a dispatcher-based version (`samp_cmd`,
YSI `y_commands`, or any `COMMAND:` macro).
