# Changelog

## 1.0.0 — 2026-11-27

First standalone release. The badge previously lived inside one gamemode as a
module called `Branding_*`, wired to that gamemode's command dispatcher, admin
levels and logger.

### Added

- `textdraw-branding.inc` — the whole feature as a dependency-free package:
  build / destroy, per-player show / hide / toggle / query, connect-attach timer,
  respawn re-show, settings load and save, `TB_Apply`, scale/offset/accent setters
  and getters, the five-dialog `/textdraws` panel, and a `/logo` + `/textdraws`
  parser that needs nothing but `OnPlayerCommandText`.
- Host hooks so the host stays in control: `TB_ADMIN_CHECK`, `TB_COLOR_INFO`,
  `TB_COLOR_ERROR`, `TB_LOG`, `TB_USE_COMMAND_HOOK`, `TB_DIALOG_BASE`,
  `TB_LEGACY_NAMES`. None of them require a gamemode, and all are defined before
  the include so a package update never overwrites them.
- `TB_LEGACY_NAMES` maps the old `Branding_*` call sites onto the new API, so the
  gamemode it came from can adopt the package without touching every line.
- `TB_SetTop()` / `TB_GetTop()` — vertical offset was previously only reachable
  through the dialog.
- `examples/hud_demo.pwn` plus `build.sh`, which fails on **any** compiler warning.
- British/American TextDraw spelling shim, so a legacy 0.3.7 include set also
  resolves `TextDrawColour`, `TextDrawBackgroundColour` and `TextDrawBoxColour`.
- Documentation: install, API, configuration, commands, artwork pipeline,
  integration and troubleshooting.

### Fixed

- `BRAND_HUD_MARK 0` (wordmark only, no mosaic) made `TB_Build()` report failure,
  so the badge never appeared. "Built" is now judged on anything that actually
  exists, not on the box count.
- `BRAND_SUB_COLOUR` removed: the subtitle colour has always been
  `BRAND_ACCENT_COLOURS[accent]`, so the macro was dead configuration.
- Include guards shortened to fit the compiler's 31-character symbol limit, which
  was otherwise a `warning 200` on every build.

### Verified

- `./build.sh` → `hud_demo.amx`, 0 errors, 0 warnings (Pawn 3.10.10 + open.mp
  stdlib).
- Boot on a real open.mp server: `[BRAND] badge built: 176/176 boxes (55x35 cells)
  scale=100%`.
- `BRAND_HUD_MARK 0` boots with `0/176 boxes` and the block still shows.
- A second host configuration (`TB_USE_COMMAND_HOOK 0`, `TB_LEGACY_NAMES`, custom
  `TB_DIALOG_BASE`, custom admin check and log sink) compiles with 0 warnings.
