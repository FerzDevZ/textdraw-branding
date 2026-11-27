/**
 * textdraw-branding — a persistent server badge for open.mp / SA-MP.
 *
 * The badge is the AS monogram plus a typographic wordmark pinned to the top
 * centre of every player's screen. It is drawn entirely with GLOBAL TextDraws:
 * one manually-placed sprite per rectangle of artwork, plus the title, the
 * subtitle and an optional hairline rule.
 *
 * Everything the feature needs lives in this package. No gamemode, no command
 * dispatcher, no YSI, no database:
 *
 *   TB_Init()                       once, from OnGameModeInit
 *   TB_OnConnect(playerid)          from OnPlayerConnect
 *   TB_OnSpawn(playerid)            from OnPlayerSpawn
 *   TB_OnDisconnect(playerid)       from OnPlayerDisconnect
 *   TB_OnDialogResponse(...)        from OnDialogResponse
 *   TB_OnPlayerCommandText(...)     from OnPlayerCommandText  (/logo, /textdraws)
 *
 * Optional host hooks (define before the #include):
 *
 *   TB_ADMIN_CHECK(%0)      admin test for /textdraws. Default: allow everyone.
 *   TB_COLOR_INFO           feedback colour.        Default 0x8AB4F8FF
 *   TB_COLOR_ERROR          error colour.           Default 0xE03B3BFF
 *   TB_LOG(%0)              one-line log sink.      Default print()
 *   TB_USE_COMMAND_HOOK     1 = handle /logo and /textdraws from
 *                           TB_OnPlayerCommandText. Default 1.
 *   TB_DIALOG_BASE          first dialog id used.   Default 32000
 *   TB_LEGACY_NAMES         1 = also expose the old Branding_* names.
 *
 * Why global TextDraws and not PlayerTextDraws: the Android client this shipped
 * on force-closes when it receives the per-player TextDraw RPC (bisected live,
 * see the repository README), while global TextDraws only need a Show/Hide per
 * player. Personal state (visible/hidden, dialog choices) is still per player.
 *
 * Why no DFF/TXD artwork path: that same client does not download custom models,
 * so an "mdl-<id>:<texture>" font-4 sprite renders nothing there. The mosaic has
 * no external asset dependency at all.
 *
 * Font 4 takes TextSize as width/height offsets, the only sizing rule that does
 * not depend on alignment -- a UseBox rectangle rendered nothing at all here.
 */

#if defined _textdraw_branding_included
    #endinput
#endif
#define _textdraw_branding_included

// open.mp and SA-MP both provide the TextDraw natives, so only pull the umbrella
// in when the host has not included one of them already.
#if !defined _INC_open_mp && !defined _samp_included
    #include <open.mp>
#endif

// The legacy 0.3.7 stdlib only defines the American spellings. Mapped here so one
// source tree compiles on both targets.
#if !defined TextDrawColour
    #define TextDrawColour          TextDrawColor
#endif
#if !defined TextDrawBackgroundColour
    #define TextDrawBackgroundColour TextDrawBackgroundColor
#endif
#if !defined TextDrawBoxColour
    #define TextDrawBoxColour       TextDrawBoxColor
#endif

#include "textdraw-branding-config.inc"
#include "textdraw-branding-pixels.inc"

// ------------------------------------------------------------- host hooks ---

#if !defined TB_USE_COMMAND_HOOK
    #define TB_USE_COMMAND_HOOK     (1)
#endif

#if !defined TB_ADMIN_CHECK
    // Standalone default: no admin system is assumed, so the settings panel is
    // open to everyone. A gamemode almost always wants to override this, e.g.
    //     #define TB_ADMIN_CHECK(%0) Admin_HasLevel(%0, LEVEL_ADMIN)
    #define TB_ADMIN_CHECK(%0)      (true)
#endif

#if !defined TB_COLOR_INFO
    #define TB_COLOR_INFO           (0x8AB4F8FF)
#endif

#if !defined TB_COLOR_ERROR
    #define TB_COLOR_ERROR          (0xE03B3BFF)
#endif

#if !defined TB_LOG
    #define TB_LOG(%0)              print(%0)
#endif

#if !defined TB_DIALOG_BASE
    #define TB_DIALOG_BASE          (32000)
#endif

#define TB_DIALOG_MENU              (TB_DIALOG_BASE + 0)
#define TB_DIALOG_SCALE             (TB_DIALOG_BASE + 1)
#define TB_DIALOG_SCALE_INPUT       (TB_DIALOG_BASE + 2)
#define TB_DIALOG_TOP               (TB_DIALOG_BASE + 3)
#define TB_DIALOG_ACCENT            (TB_DIALOG_BASE + 4)

// ------------------------------------------------------------------ state ---

new Text:TB_Pixel[BRAND_PIX_RUNS];
new Text:TB_Title = Text:INVALID_TEXT_DRAW;
new Text:TB_Sub   = Text:INVALID_TEXT_DRAW;
new Text:TB_Rule  = Text:INVALID_TEXT_DRAW;

new const TB_PixelColour[BRAND_PIXEL_CLASSES] = BRAND_PIXEL_COLOURS;
new const TB_AccentColour[BRAND_ACCENT_COUNT] = BRAND_ACCENT_COLOURS;
new const TB_AccentName[BRAND_ACCENT_COUNT][12] = BRAND_ACCENT_NAMES;

new TB_Built;
new TB_Scale   = BRAND_SCALE_DEFAULT;
new Float:TB_Top = BRAND_PIX_TOP;
new TB_Accent  = 0;
new bool:TB_Visible[MAX_PLAYERS];

static const TB_ScalePresets[] = {60, 70, 80, 90, 100, 110, 120, 130, 150, 180};

// Everything in the block scales about the top edge and the screen centre, so a
// percentage change never walks the mark off the top of the screen.
stock Float:TB_SY(Float:base)
{
    return TB_Top + (base - TB_Top) * (float(TB_Scale) / 100.0);
}

stock Float:TB_SKY(Float:base)
{
    return base * (float(TB_Scale) / 100.0);
}

// --------------------------------------------------------------- builders ---

/** One cell = one tinted sprite. */
stock Text:TB_Cell(Float:x, Float:y, Float:w, Float:h, colour)
{
    new Text:td = TextDrawCreate(x, y, "LD_SPAC:white");
    TextDrawFont(td, TEXT_DRAW_FONT_SPRITE_DRAW);
    TextDrawColour(td, colour);
    TextDrawBackgroundColour(td, 0x00000000);
    TextDrawBoxColour(td, 0x00000000);
    TextDrawUseBox(td, false);
    TextDrawSetOutline(td, 0);
    TextDrawSetShadow(td, 0);
    TextDrawSetProportional(td, false);
    TextDrawTextSize(td, (w < 1.0) ? 1.0 : w, (h < 1.0) ? 1.0 : h);
    return td;
}

/** Create (or re-create) every TextDraw of the block at the current settings. */
stock TB_Build()
{
    if (TB_Built) return 1;

    new valid;
    for (new i = 0; BRAND_HUD_MARK && i < BRAND_PIX_RUNS; i++)
    {
        new cls = BrandPixelRun[i][4];
        if (cls <= 0 || cls >= BRAND_PIXEL_CLASSES)
        {
            TB_Pixel[i] = Text:INVALID_TEXT_DRAW;
            continue;
        }

        // The engine maps the 640x480 canvas onto the whole screen, so one x unit
        // is wider than one y unit on any 16:9+ display (here 2340x1080 => 1.625x).
        // Drawing a square cell in canvas units therefore renders a horizontally
        // stretched mark. Stretch the vertical axis by the measured ratio to get
        // the artwork's aspect back.
        new Float:k  = float(TB_Scale) / 100.0;
        new Float:x  = BRAND_CENTER_X + (BRAND_PIX_LEFT - BRAND_CENTER_X + float(BrandPixelRun[i][0]) * BRAND_PIX_CELL) * k;
        new Float:y  = TB_Top + float(BrandPixelRun[i][1]) * BRAND_PIX_CELL * BRAND_ASPECT_FIX * k;
        new Float:w  = float(BrandPixelRun[i][2]) * BRAND_PIX_CELL * k + BRAND_BLEED;
        new Float:h  = float(BrandPixelRun[i][3]) * BRAND_PIX_CELL * BRAND_ASPECT_FIX * k + BRAND_BLEED;

        TB_Pixel[i] = TB_Cell(x, y, w, h, TB_PixelColour[cls]);
        if (_:TB_Pixel[i] != _:INVALID_TEXT_DRAW) valid++;
    }

    // Wordmark: centred inside the banner width so it can never wrap.
    TB_Title = TextDrawCreate(BRAND_CENTER_X, TB_SY(BRAND_TITLE_Y), BRAND_TITLE_TEXT);
    TextDrawFont(TB_Title, TEXT_DRAW_FONT_1);
    TextDrawAlignment(TB_Title, TEXT_DRAW_ALIGN_CENTER);
    TextDrawLetterSize(TB_Title, TB_SKY(BRAND_TITLE_LETTER_X), TB_SKY(BRAND_TITLE_LETTER_Y));
    TextDrawColour(TB_Title, BRAND_TITLE_COLOUR);
    TextDrawBackgroundColour(TB_Title, 0x00000000);
    TextDrawUseBox(TB_Title, false);
    TextDrawSetOutline(TB_Title, 1);
    TextDrawSetShadow(TB_Title, 0);
    TextDrawSetProportional(TB_Title, true);
    TextDrawTextSize(TB_Title, BRAND_TEXT_WRAP_W, BRAND_TEXT_WRAP_W);

    TB_Sub = TextDrawCreate(BRAND_CENTER_X, TB_SY(BRAND_SUB_Y), BRAND_SUB_TEXT);
    TextDrawFont(TB_Sub, TEXT_DRAW_FONT_2);
    TextDrawAlignment(TB_Sub, TEXT_DRAW_ALIGN_CENTER);
    TextDrawLetterSize(TB_Sub, TB_SKY(BRAND_SUB_LETTER_X), TB_SKY(BRAND_SUB_LETTER_Y));
    TextDrawColour(TB_Sub, TB_AccentColour[TB_Accent]);
    TextDrawBackgroundColour(TB_Sub, 0x00000000);
    TextDrawUseBox(TB_Sub, false);
    TextDrawSetOutline(TB_Sub, 1);
    TextDrawSetShadow(TB_Sub, 0);
    TextDrawSetProportional(TB_Sub, true);
    TextDrawTextSize(TB_Sub, BRAND_TEXT_WRAP_W, BRAND_TEXT_WRAP_W);

    if (BRAND_RULE_W > 0.0)
    {
        TB_Rule = TB_Cell(
            BRAND_CENTER_X - BRAND_RULE_W / 2.0,
            BRAND_RULE_Y,
            BRAND_RULE_W,
            BRAND_RULE_H,
            BRAND_RULE_COLOUR);
    }

    TB_Built = 1;

    new line[112];
    format(line, sizeof line, "[BRAND] badge built: %d/%d boxes (%dx%d cells) scale=%d%%",
        valid, BRAND_PIX_RUNS, BRAND_PIX_COLS, BRAND_PIX_ROWS, TB_Scale);
    TB_LOG(line);

    // BRAND_HUD_MARK 0 is a supported configuration: wordmark only, no mosaic.
    // Judge "built" on anything that actually exists, not on boxes alone.
    return (valid > 0 || _:TB_Title != _:INVALID_TEXT_DRAW);
}

/** Free every slot the block holds. Safe to call twice. */
stock TB_Destroy()
{
    for (new i = 0; i < BRAND_PIX_RUNS; i++)
    {
        if (_:TB_Pixel[i] != _:INVALID_TEXT_DRAW)
        {
            TextDrawDestroy(TB_Pixel[i]);
            TB_Pixel[i] = Text:INVALID_TEXT_DRAW;
        }
    }
    if (_:TB_Title != _:INVALID_TEXT_DRAW) { TextDrawDestroy(TB_Title); TB_Title = Text:INVALID_TEXT_DRAW; }
    if (_:TB_Sub   != _:INVALID_TEXT_DRAW) { TextDrawDestroy(TB_Sub);   TB_Sub   = Text:INVALID_TEXT_DRAW; }
    if (_:TB_Rule  != _:INVALID_TEXT_DRAW) { TextDrawDestroy(TB_Rule);  TB_Rule  = Text:INVALID_TEXT_DRAW; }

    TB_Built = 0;
    return 1;
}

// ---------------------------------------------------------------- runtime ---

stock TB_HideAll(playerid)
{
    for (new i = 0; i < BRAND_PIX_RUNS; i++)
    {
        if (_:TB_Pixel[i] != _:INVALID_TEXT_DRAW) TextDrawHideForPlayer(playerid, TB_Pixel[i]);
    }
    if (_:TB_Title != _:INVALID_TEXT_DRAW) TextDrawHideForPlayer(playerid, TB_Title);
    if (_:TB_Sub   != _:INVALID_TEXT_DRAW) TextDrawHideForPlayer(playerid, TB_Sub);
    if (_:TB_Rule  != _:INVALID_TEXT_DRAW) TextDrawHideForPlayer(playerid, TB_Rule);
    return 1;
}

stock TB_ShowForPlayer(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    if (!IsPlayerConnected(playerid)) return 0;
    if (!TB_Build()) return 0;

    if (_:TB_Title != _:INVALID_TEXT_DRAW) TextDrawShowForPlayer(playerid, TB_Title);
    if (_:TB_Sub   != _:INVALID_TEXT_DRAW) TextDrawShowForPlayer(playerid, TB_Sub);
    if (_:TB_Rule  != _:INVALID_TEXT_DRAW) TextDrawShowForPlayer(playerid, TB_Rule);

    for (new i = 0; BRAND_HUD_MARK && i < BRAND_PIX_RUNS; i++)
    {
        if (_:TB_Pixel[i] == _:INVALID_TEXT_DRAW) continue;
        TextDrawShowForPlayer(playerid, TB_Pixel[i]);
    }
    TB_Visible[playerid] = true;
    return 1;
}

stock TB_HideForPlayer(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    TB_Visible[playerid] = false;
    if (!IsPlayerConnected(playerid)) return 0;
    return TB_HideAll(playerid);
}

/** Toggle the badge for one player; returns the new visibility. */
stock bool:TB_Toggle(playerid)
{
    if (TB_Visible[playerid]) TB_HideForPlayer(playerid);
    else TB_ShowForPlayer(playerid);
    return TB_Visible[playerid];
}

stock bool:TB_IsVisible(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return false;
    return TB_Visible[playerid];
}

// A TextDraw pushed in the same callback as the connect is dropped by the client
// because the connection is not streaming yet, so the badge is armed on a timer.
forward TB_OnAttach(playerid);
public TB_OnAttach(playerid)
{
    if (!IsPlayerConnected(playerid)) return 0;

    new ok = TB_ShowForPlayer(playerid);
    new line[64];
    format(line, sizeof line, "[BRAND] badge attach player=%d shown=%d", playerid, ok);
    TB_LOG(line);
    return ok;
}

stock TB_OnConnect(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    TB_Visible[playerid] = false;
    SetTimerEx("TB_OnAttach", BRAND_CONNECT_DELAY, false, "i", playerid);
    return 1;
}

/** Persistent badge: a respawn re-shows the block in case the death camera
 *  dropped the TextDraws, which some clients do. */
stock TB_OnSpawn(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    if (!IsPlayerConnected(playerid)) return 0;
    return TB_ShowForPlayer(playerid);
}

stock TB_OnDisconnect(playerid)
{
    if (playerid < 0 || playerid >= MAX_PLAYERS) return 0;
    TB_Visible[playerid] = false;
    return 1;
}

stock TB_Init()
{
    TB_LoadSettings();

    if (!TB_Build())
    {
        TB_LOG("[BRAND] badge build gagal: tidak ada box valid");
    }

    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        TB_Visible[p] = false;
    }
    return 1;
}

// --------------------------------------------------------------- settings ---

stock TB_SaveSettings()
{
    new File:handle = fopen(BRAND_SCALE_FILE, io_write);
    if (!handle) return 0;

    new buffer[64];
    format(buffer, sizeof buffer, "scale=%d\r\ntop=%d\r\naccent=%d\r\n",
        TB_Scale, floatround(TB_Top), TB_Accent);
    fwrite(handle, buffer);
    fclose(handle);
    return 1;
}

stock TB_LoadSettings()
{
    new File:handle = fopen(BRAND_SCALE_FILE, io_read);
    if (!handle) return 0;

    new buffer[96];
    while (fread(handle, buffer))
    {
        for (new i = 0; buffer[i] != EOS; i++)
        {
            if (buffer[i] == '\r' || buffer[i] == '\n') { buffer[i] = EOS; break; }
        }
        if (buffer[0] == EOS) continue;

        new split = -1;
        for (new i = 0; buffer[i] != EOS; i++)
        {
            if (buffer[i] == '=') { split = i; break; }
        }
        if (split < 0) continue;
        buffer[split] = EOS;

        new value = strval(buffer[split + 1]);
        if (!strcmp(buffer, "scale", true))
        {
            if (value >= BRAND_SCALE_MIN && value <= BRAND_SCALE_MAX) TB_Scale = value;
        }
        else if (!strcmp(buffer, "top", true))
        {
            if (float(value) >= BRAND_TOP_MIN && float(value) <= BRAND_TOP_MAX) TB_Top = float(value);
        }
        else if (!strcmp(buffer, "accent", true))
        {
            if (value >= 0 && value < BRAND_ACCENT_COUNT) TB_Accent = value;
        }
    }
    fclose(handle);
    return 1;
}

/** Rebuild the block at the current settings and hand it back to everyone who
 *  had it visible. Destroy-then-build keeps the pool flat: the block costs the
 *  same slot count no matter how many times the settings change. */
stock TB_Apply(adminid = INVALID_PLAYER_ID, const why[] = "")
{
    TB_Destroy();
    TB_Build();

    for (new p = 0; p < MAX_PLAYERS; p++)
    {
        if (!IsPlayerConnected(p)) continue;
        if (!TB_Visible[p]) continue;
        TB_ShowForPlayer(p);
    }

    TB_SaveSettings();

    new line[128];
    format(line, sizeof line, "[BRAND] settings scale=%d%% top=%.1f accent=%s %s",
        TB_Scale, TB_Top, TB_AccentName[TB_Accent], why);
    TB_LOG(line);

    if (adminid != INVALID_PLAYER_ID && adminid >= 0 && adminid < MAX_PLAYERS)
    {
        new adminName[MAX_PLAYER_NAME + 1];
        GetPlayerName(adminid, adminName, sizeof adminName);
        format(line, sizeof line, "[BRAND] admin %s: %s", adminName, why);
        TB_LOG(line);
    }
    return 1;
}

// Public setters: clamp, rebuild, persist. Return true when the value changed.

stock bool:TB_SetScale(value)
{
    if (value < BRAND_SCALE_MIN) value = BRAND_SCALE_MIN;
    if (value > BRAND_SCALE_MAX) value = BRAND_SCALE_MAX;
    if (value == TB_Scale) return false;

    TB_Scale = value;
    TB_Apply(INVALID_PLAYER_ID, "scale diubah via API");
    return true;
}

stock bool:TB_SetTop(Float:value)
{
    if (value < BRAND_TOP_MIN) value = BRAND_TOP_MIN;
    if (value > BRAND_TOP_MAX) value = BRAND_TOP_MAX;
    if (value == TB_Top) return false;

    TB_Top = value;
    TB_Apply(INVALID_PLAYER_ID, "posisi diubah via API");
    return true;
}

stock bool:TB_SetAccent(value)
{
    if (value < 0) value = 0;
    if (value >= BRAND_ACCENT_COUNT) value = BRAND_ACCENT_COUNT - 1;
    if (value == TB_Accent) return false;

    TB_Accent = value;
    TB_Apply(INVALID_PLAYER_ID, "warna aksen diubah via API");
    return true;
}

stock TB_GetScale()  return TB_Scale;
stock Float:TB_GetTop()  return TB_Top;
stock TB_GetAccent() return TB_Accent;

// -------------------------------------------------------------- dialogues ---

stock TB_ShowMenu(playerid)
{
    new body[640];
    new line[128];

    format(line, sizeof line, "Skala HUD\t%d%%\n", TB_Scale);                       strcat(body, line, sizeof body);
    format(line, sizeof line, "Posisi dari atas\t%d unit\n", floatround(TB_Top));     strcat(body, line, sizeof body);
    format(line, sizeof line, "Warna aksen\t%s\n", TB_AccentName[TB_Accent]);        strcat(body, line, sizeof body);
    format(line, sizeof line, "Logo saya\t%s\n", TB_Visible[playerid] ? ("Tampil") : ("Sembunyi")); strcat(body, line, sizeof body);
    format(line, sizeof line, "\nSkala manual (ketik %d-%d)\n", BRAND_SCALE_MIN, BRAND_SCALE_MAX); strcat(body, line, sizeof body);
    strcat(body, "Reset ke default\n", sizeof body);
    strcat(body, "Tutup", sizeof body);

    ShowPlayerDialog(playerid, TB_DIALOG_MENU, DIALOG_STYLE_TABLIST,
        "TextDraw - pengaturan HUD", body, "Pilih", "Tutup");
    return 1;
}

stock TB_ShowScaleMenu(playerid)
{
    new body[512];
    new line[64];

    for (new i = 0; i < sizeof TB_ScalePresets; i++)
    {
        format(line, sizeof line, "%d%%%s\n", TB_ScalePresets[i],
            (TB_ScalePresets[i] == TB_Scale) ? ("\t<-- aktif") : (""));
        strcat(body, line, sizeof body);
    }
    strcat(body, "Ketik angka sendiri\n", sizeof body);
    strcat(body, "<- kembali", sizeof body);

    ShowPlayerDialog(playerid, TB_DIALOG_SCALE, DIALOG_STYLE_TABLIST,
        "TextDraw - skala HUD", body, "Terapkan", "Batal");
    return 1;
}

stock TB_ShowTopMenu(playerid)
{
    new body[384];
    new line[64];

    for (new Float:y = BRAND_TOP_MIN; y <= BRAND_TOP_MAX; y += BRAND_TOP_STEP)
    {
        format(line, sizeof line, "%d unit%s\n", floatround(y),
            (floatround(y) == floatround(TB_Top)) ? ("\t<-- aktif") : (""));
        strcat(body, line, sizeof body);
    }
    strcat(body, "<- kembali", sizeof body);

    ShowPlayerDialog(playerid, TB_DIALOG_TOP, DIALOG_STYLE_TABLIST,
        "TextDraw - jarak dari atas", body, "Terapkan", "Batal");
    return 1;
}

stock TB_ShowAccentMenu(playerid)
{
    new body[256];
    new line[64];

    for (new i = 0; i < BRAND_ACCENT_COUNT; i++)
    {
        format(line, sizeof line, "%s%s\n", TB_AccentName[i],
            (i == TB_Accent) ? ("\t<-- aktif") : (""));
        strcat(body, line, sizeof body);
    }
    strcat(body, "<- kembali", sizeof body);

    ShowPlayerDialog(playerid, TB_DIALOG_ACCENT, DIALOG_STYLE_TABLIST,
        "TextDraw - warna aksen (UNIVERSE)", body, "Terapkan", "Batal");
    return 1;
}

stock bool:TB_OnDialogResponse(playerid, dialogid, response, listitem, const inputtext[])
{
    switch (dialogid)
    {
        case TB_DIALOG_MENU:
        {
            if (!response) return true;
            if (!TB_ADMIN_CHECK(playerid)) return true;

            switch (listitem)
            {
                case 0: TB_ShowScaleMenu(playerid);
                case 1: TB_ShowTopMenu(playerid);
                case 2: TB_ShowAccentMenu(playerid);
                case 3:
                {
                    TB_Toggle(playerid);
                    TB_ShowMenu(playerid);
                }
                case 4:
                {
                    new caption[96];
                    format(caption, sizeof caption, "Skala HUD %d-%d%% (sekarang %d%%)",
                        BRAND_SCALE_MIN, BRAND_SCALE_MAX, TB_Scale);
                    ShowPlayerDialog(playerid, TB_DIALOG_SCALE_INPUT, DIALOG_STYLE_INPUT,
                        caption, "Masukkan angka persen:", "Terapkan", "Batal");
                }
                case 5:
                {
                    TB_Scale  = BRAND_SCALE_DEFAULT;
                    TB_Top    = BRAND_PIX_TOP;
                    TB_Accent = 0;
                    TB_Apply(playerid, "reset ke default");
                    SendClientMessage(playerid, TB_COLOR_INFO, "[BRAND] Pengaturan HUD dikembalikan ke default.");
                    TB_ShowMenu(playerid);
                }
                default: return true;
            }
            return true;
        }
        case TB_DIALOG_SCALE:
        {
            if (!response) return true;
            if (!TB_ADMIN_CHECK(playerid)) return true;

            new presetCount = sizeof TB_ScalePresets;
            if (listitem < presetCount)
            {
                TB_Scale = TB_ScalePresets[listitem];
                TB_Apply(playerid, "skala diubah");
                TB_ShowScaleMenu(playerid);
            }
            else if (listitem == presetCount)
            {
                new caption[96];
                format(caption, sizeof caption, "Skala HUD %d-%d%% (sekarang %d%%)",
                    BRAND_SCALE_MIN, BRAND_SCALE_MAX, TB_Scale);
                ShowPlayerDialog(playerid, TB_DIALOG_SCALE_INPUT, DIALOG_STYLE_INPUT,
                    caption, "Masukkan angka persen:", "Terapkan", "Batal");
            }
            else
            {
                TB_ShowMenu(playerid);
            }
            return true;
        }
        case TB_DIALOG_SCALE_INPUT:
        {
            if (!response) return true;
            if (!TB_ADMIN_CHECK(playerid)) return true;

            new value = strval(inputtext);
            new applied = value;
            if (applied < BRAND_SCALE_MIN) applied = BRAND_SCALE_MIN;
            if (applied > BRAND_SCALE_MAX) applied = BRAND_SCALE_MAX;

            TB_Scale = applied;
            TB_Apply(playerid, "skala diubah manual");

            new msg[96];
            format(msg, sizeof msg, "[BRAND] Skala HUD = %d%%%s.", applied,
                (applied != value) ? (" (disesuaikan ke batas)") : (""));
            SendClientMessage(playerid, TB_COLOR_INFO, msg);
            TB_ShowScaleMenu(playerid);
            return true;
        }
        case TB_DIALOG_TOP:
        {
            if (!response) return true;
            if (!TB_ADMIN_CHECK(playerid)) return true;

            new steps = floatround((BRAND_TOP_MAX - BRAND_TOP_MIN) / BRAND_TOP_STEP) + 1;
            if (listitem < steps)
            {
                TB_Top = BRAND_TOP_MIN + float(listitem) * BRAND_TOP_STEP;
                TB_Apply(playerid, "posisi diubah");
                TB_ShowTopMenu(playerid);
            }
            else
            {
                TB_ShowMenu(playerid);
            }
            return true;
        }
        case TB_DIALOG_ACCENT:
        {
            if (!response) return true;
            if (!TB_ADMIN_CHECK(playerid)) return true;

            if (listitem < BRAND_ACCENT_COUNT)
            {
                TB_Accent = listitem;
                TB_Apply(playerid, "warna aksen diubah");
                TB_ShowAccentMenu(playerid);
            }
            else
            {
                TB_ShowMenu(playerid);
            }
            return true;
        }
    }
    return false;
}

// --------------------------------------------------------------- commands ---

/** One word, no arguments: show/hide. Kept byte-identical to the historical
 *  /logo behaviour so existing player habits keep working. */
stock TB_ToggleLogo(playerid)
{
    if (TB_Visible[playerid])
    {
        TB_HideForPlayer(playerid);
        SendClientMessage(playerid, TB_COLOR_INFO, "[BRAND] Logo server: disembunyikan. /logo untuk tampilkan.");
        return 1;
    }

    if (!TB_ShowForPlayer(playerid))
    {
        SendClientMessage(playerid, TB_COLOR_ERROR, "[BRAND] Logo gagal ditampilkan.");
        return 1;
    }
    SendClientMessage(playerid, TB_COLOR_INFO, "[BRAND] Logo server: tampil. /logo untuk sembunyikan.");
    return 1;
}

/** Minimal command parser: /logo and /textdraws, nothing else. Returns true when
 *  the text was one of ours, so the host callback can stop there. */
stock bool:TB_OnPlayerCommandText(playerid, const cmdtext[])
{
#if TB_USE_COMMAND_HOOK
    if (cmdtext[0] != '/') return false;

    new token[16];
    new i = 1;
    new j = 0;
    while (cmdtext[i] != EOS && cmdtext[i] != ' ' && cmdtext[i] != '\t' && j < (sizeof token - 1))
    {
        token[j++] = cmdtext[i++];
    }
    token[j] = EOS;
    if (token[0] == EOS) return false;

    if (!strcmp(token, "logo", true))
    {
        TB_ToggleLogo(playerid);
        return true;
    }

    if (!strcmp(token, "textdraws", true))
    {
        if (!TB_ADMIN_CHECK(playerid))
        {
            SendClientMessage(playerid, TB_COLOR_ERROR, "[BRAND] Hanya admin yang bisa mengatur HUD.");
            return true;
        }
        TB_ShowMenu(playerid);
        return true;
    }

    return false;
#else
    #pragma unused playerid, cmdtext
    return false;
#endif
}

// -------------------------------------------------------- legacy name shim ---
// The module started life inside one gamemode as Branding_*. Map the old names
// so a host that already calls them keeps compiling.
#if defined TB_LEGACY_NAMES
    #define Branding_Init()               TB_Init()
    #define Branding_OnConnect(%0)        TB_OnConnect(%0)
    #define Branding_OnSpawn(%0)          TB_OnSpawn(%0)
    #define Branding_OnDisconnect(%0)     TB_OnDisconnect(%0)
    #define Branding_OnDialogResponse(%0,%1,%2,%3,%4)  TB_OnDialogResponse(%0,%1,%2,%3,%4)
    #define Branding_ShowForPlayer(%0)    TB_ShowForPlayer(%0)
    #define Branding_HideForPlayer(%0)    TB_HideForPlayer(%0)
    #define Branding_Apply(%0,%1)         TB_Apply(%0,%1)
#endif
