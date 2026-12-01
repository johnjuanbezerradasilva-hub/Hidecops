#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>
#include <isautils.h>          // Use this instead of sautils.h

MYMODCFG(net.rusjj.hidefromcops, HideFromCops, 1.0, RusJJ)

BEGIN_DEPLIST()
    ADD_DEPENDENCY_VER(net.rusjj.gtasa.utils, 1.4)
END_DEPLIST()

// === This is the important part ===
ISAUtils* sautils = nullptr;
// ==================================

// Config
ConfigEntry* cfgEnabled;
ConfigEntry* cfgHideTime;
ConfigEntry* cfgCheckInterval;

bool g_bEnabled = true;
int  g_nHideTime = 25000;      // milliseconds
int  g_nCheckInterval = 500;

int  g_nLastWanted = 0;
unsigned int g_nHideStartTime = 0;
bool g_bIsHiding = false;

// Opcodes
DEFOPCODE(01C0, STORE_WANTED_LEVEL, iv);
DEFOPCODE(0110, CLEAR_WANTED_LEVEL, i);
DEFOPCODE(01BD, GET_GAME_TIMER, v);

int GetWantedLevel()
{
    if (!sautils) return 0;
    int level = 0;
    CALLSCM(STORE_WANTED_LEVEL, 0, &level);
    return level;
}

void ClearWantedLevel()
{
    if (!sautils) return;
    CALLSCM(CLEAR_WANTED_LEVEL, 0);
    logger->Info("Wanted level cleared by HideFromCops");
}

void ProcessHideLogic()
{
    if (!g_bEnabled || !sautils) return;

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

    // Get SAUtils interface
    sautils = (ISAUtils*)GetInterface("SAUtils");
    if (!sautils)
    {
        logger->Error("SAUtils not found! Make sure SAUtils is installed.");
        return;
    }

    logger->Info("HideFromCops loaded successfully");

    cfgEnabled       = cfg->Bind("Enabled", true, "Settings");
    cfgHideTime      = cfg->Bind("HideTime", 25000, "Settings");
    cfgCheckInterval = cfg->Bind("CheckInterval", 500, "Settings");

    g_bEnabled       = cfgEnabled->GetBool();
    g_nHideTime      = cfgHideTime->GetInt();
    g_nCheckInterval = cfgCheckInterval->GetInt();

    logger->Info("Config: Enabled=%d | HideTime=%dms", g_bEnabled, g_nHideTime);
}

extern "C" void OnGameUpdate()
{
    if (!sautils) return;

    static unsigned int lastUpdate = 0;
    unsigned int now = 0;

    CALLSCM(GET_GAME_TIMER, &now);

    if (now - lastUpdate < (unsigned int)g_nCheckInterval)
        return;

    lastUpdate = now;
    ProcessHideLogic();
}
