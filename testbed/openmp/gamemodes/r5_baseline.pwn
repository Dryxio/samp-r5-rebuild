#include <open.mp>

#define COLOR_WHITE 0xFFFFFFFF
#define COLOR_GREEN 0x66FF66FF
#define COLOR_YELLOW 0xFFFF66FF

static const Float:BASELINE_X = 1958.3783;
static const Float:BASELINE_Y = 1343.1572;
static const Float:BASELINE_Z = 15.3746;
static const Float:BASELINE_ANGLE = 270.0;

main()
{
    print("[R5TEST] main");
}

public OnGameModeInit()
{
    SetGameModeText("R5 Baseline");
    SetWeather(10);
    SetWorldTime(12);
    EnableStuntBonusForAll(false);
    DisableInteriorEnterExits();

    AddPlayerClass(
        0,
        BASELINE_X,
        BASELINE_Y,
        BASELINE_Z,
        BASELINE_ANGLE,
        WEAPON_FIST,
        0,
        WEAPON_FIST,
        0,
        WEAPON_FIST,
        0
    );

    print("[R5TEST] gamemode_init weather=10 time=12 class=0");
    return 1;
}

public OnPlayerConnect(playerid)
{
    new name[MAX_PLAYER_NAME + 1];
    GetPlayerName(playerid, name, sizeof(name));
    printf("[R5TEST] connect player=%d name=%s", playerid, name);
    SetPlayerColor(playerid, COLOR_WHITE);
    SendClientMessage(playerid, COLOR_GREEN, "[R5TEST] CONNECT_OK");
    SendClientMessage(playerid, COLOR_YELLOW, "[R5TEST] Select the class and press Spawn.");
    return 1;
}

public OnPlayerRequestClass(playerid, classid)
{
    printf("[R5TEST] request_class player=%d class=%d", playerid, classid);
    SetPlayerPos(playerid, BASELINE_X, BASELINE_Y, BASELINE_Z);
    SetPlayerFacingAngle(playerid, BASELINE_ANGLE);
    SetPlayerCameraPos(playerid, 1964.0, 1343.0, 18.0);
    SetPlayerCameraLookAt(playerid, BASELINE_X, BASELINE_Y, BASELINE_Z);
    return 1;
}

public OnPlayerRequestSpawn(playerid)
{
    printf("[R5TEST] request_spawn player=%d", playerid);
    return 1;
}

public OnPlayerSpawn(playerid)
{
    SetPlayerInterior(playerid, 0);
    SetPlayerVirtualWorld(playerid, 0);
    SetPlayerPos(playerid, BASELINE_X, BASELINE_Y, BASELINE_Z);
    SetPlayerFacingAngle(playerid, BASELINE_ANGLE);
    SetPlayerHealth(playerid, 100.0);
    SetPlayerArmour(playerid, 0.0);
    SetCameraBehindPlayer(playerid);

    printf("[R5TEST] spawn player=%d pos=%.4f,%.4f,%.4f angle=%.1f", playerid, BASELINE_X, BASELINE_Y, BASELINE_Z, BASELINE_ANGLE);
    SendClientMessage(playerid, COLOR_GREEN, "[R5TEST] SPAWN_OK");
    SendClientMessage(playerid, COLOR_YELLOW, "[R5TEST] Type: baseline-chat");
    return 1;
}

public OnPlayerText(playerid, text[])
{
    new message[160];
    format(message, sizeof(message), "[R5TEST] CHAT_ECHO player=%d text=%s", playerid, text);
    printf("%s", message);
    SendClientMessage(playerid, COLOR_GREEN, message);
    return 0;
}

public OnPlayerCommandText(playerid, cmdtext[])
{
    if (!strcmp(cmdtext, "/baseline", true))
    {
        SendClientMessage(playerid, COLOR_GREEN, "[R5TEST] BASELINE_OK connect>class>spawn>chat>disconnect");
        printf("[R5TEST] baseline_command player=%d", playerid);
        return 1;
    }

    return 0;
}

public OnPlayerDisconnect(playerid, reason)
{
    printf("[R5TEST] disconnect player=%d reason=%d", playerid, reason);
    return 1;
}
