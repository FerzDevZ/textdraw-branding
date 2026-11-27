/**
 * textdraw-branding demo — the smallest host that renders the badge.
 *
 * Build it with the repo gate:
 *
 *     ./build.sh
 *
 * Then drop the resulting .amx into a server's gamemodes/ folder. The only file
 * the badge writes at runtime is scriptfiles/branding.cfg (scale / top / accent).
 */

#include <open.mp>

// Admin gate for /textdraws. A real gamemode should point this at its own rank
// check, e.g.  #define TB_ADMIN_CHECK(%0) Admin_HasLevel(%0, LEVEL_ADMIN)
#define TB_ADMIN_CHECK(%0) (IsPlayerAdmin(%0))

#include <textdraw-branding>

main()
{
    print("textdraw-branding: demo dimuat");
}

public OnGameModeInit()
{
    SetGameModeText("textdraw-branding demo");
    ShowPlayerMarkers(PLAYER_MARKERS_MODE_OFF);
    AddPlayerClass(0, 1958.3783, 1343.1572, 15.3746, 269.1425,
        WEAPON:0, 0, WEAPON:0, 0, WEAPON:0, 0);

    TB_Init();
    return 1;
}

public OnGameModeExit()
{
    TB_Destroy();
    return 1;
}

public OnPlayerConnect(playerid)
{
    TB_OnConnect(playerid);
    return 1;
}

public OnPlayerSpawn(playerid)
{
    TB_OnSpawn(playerid);
    return 1;
}

public OnPlayerDisconnect(playerid, reason)
{
    TB_OnDisconnect(playerid);
    return 1;
}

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
