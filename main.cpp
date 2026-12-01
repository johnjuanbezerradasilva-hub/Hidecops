#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>
#include <sautils.h>

MYMODCFG(net.rusjj.hidefromcops, HideFromCops, 1.0, RusJJ)

BEGIN_DEPLIST()
    ADD_DEPENDENCY_VER(net.rusjj.gtasa.utils, 1.4)
END_DEPLIST()

// Config
ConfigEntry* cfgEnabled;
ConfigEntry* cfgHideTime;
ConfigEntry* cfgCheckInterval;

bool g_bEnabled = true;
int  g_nHideTime = 25000;      // milliseconds
int  g_nCheckInterval = 500;

int  g_nWantedLevel = 0;
int  g_nLastWanted = 0;
unsigned int g_nHideStartTime = 0;
bool g_bIsHiding = false;

// Opcodes
DEFOPCODE(01C0, STORE_WANTED_LEVEL, iv);
DEFOPCODE(0110, CLEAR_WANTED_LEVEL, i);
DEFOPCODE(01F5, GET_PLAYER_CHAR, iv);
DEFOPCODE(010F, IS_WANTED_LEVEL_GREATER, ii);
DEFOPCODE(01BD, GET_GAME_TIMER, v);

int GetWantedLevel()
{
    int level = 0;
    CALLSCM(STORE_WANTED_LEVEL, 0, &level);
    return level;
}

void ClearWantedLevel()
{
    CALLSCM(CLEAR_WANTED_LEVEL, 0);
    logger->Info("Wanted level cleared by HideFromCops");
}

void ProcessHideLogic()
{
    if (!g_bEnabled) return;

    int currentWanted = GetWantedLevel();

    if (currentWanted <= 0)
    {
        g_bIsHiding = false;
        g_nHideStartTime = 0;
        g_nLastWanted = 0;
        return;
    }

    // Wanted level increased = police saw the player
    if (currentWanted > g_nLastWanted)
    {
        g_bIsHiding = false;
        g_nHideStartTime = 0;
        g_nLastWanted = currentWanted;
        return;
    }

    g_nLastWanted = currentWanted;

    unsigned int now = 0;
    CALLSCM(GET_GAME_TIMER, &now);

    if (!g_bIsHiding)
    {
        g_bIsHiding = true;
        g_nHideStartTime = now;
    }

    if (now - g_nHideStartTime >= (unsigned int)g_nHideTime)
    {
        ClearWantedLevel();
        g_bIsHiding = false;
        g_nHideStartTime = 0;
        g_nLastWanted = 0;
    }
}

extern "C" void OnModLoad()
{
    logger->SetTag("HideFromCops");
    logger->Info("HideFromCops loaded");

    cfgEnabled       = cfg->Bind("Enabled", true, "Settings");
    cfgHideTime      = cfg->Bind("HideTime", 25000, "Settings");
    cfgCheckInterval = cfg->Bind("CheckInterval", 500, "Settings");

    g_bEnabled       = cfgEnabled->GetBool();
    g_nHideTime      = cfgHideTime->GetInt();
    g_nCheckInterval = cfgCheckInterval->GetInt();

    logger->Info("Config loaded: Enabled=%d | HideTime=%dms", g_bEnabled, g_nHideTime);
}

extern "C" void OnGameUpdate()
{
    static unsigned int lastUpdate = 0;
    unsigned int now = 0;

    CALLSCM(GET_GAME_TIMER, &now);

    if (now - lastUpdate < (unsigned int)g_nCheckInterval)
        return;

    lastUpdate = now;
    ProcessHideLogic();
}
