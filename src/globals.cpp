#include "globals.hpp"


ESLSsteamSetupType g_SLSsteamSetupType = k_ESLSsteamSetupTypeNone;

lm_module_t* g_modSteamClient { };
lm_module_t* g_modSteamUI { };
lm_module_t* g_modTier0 { };

CSteamId g_currentSteamId;
