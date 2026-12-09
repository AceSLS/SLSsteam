#pragma once

#include "sdk/sdk.hpp"

#include "libmem/libmem.h"


enum ESLSsteamSetupType
{
	k_ESLSsteamSetupTypeNone,
	k_ESLSsteamSetupTypeNoUI,
	k_ESLSsteamSetupTypeFull
};

extern ESLSsteamSetupType g_SLSsteamSetupType;

extern lm_module_t* g_modSteamClient;
extern lm_module_t* g_modSteamUI;
extern lm_module_t* g_modTier0;

extern CSteamId g_currentSteamId;
