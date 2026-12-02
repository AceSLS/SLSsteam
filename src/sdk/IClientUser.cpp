#include "IClientUser.hpp"

#include "../hooks.hpp"
#include "../memhlp.hpp"
#include "../vftableinfo.hpp"


bool IClientUser::loggedOn()
{
	return Hooks::IClientUser_BLoggedOn->originalFn.fn(this);
}

uint32_t IClientUser::getAppOwnershipTicketExtendeData
(
	const AppId_t appId,
	void* pTicket,
	const uint32_t ticketSize,
	uint32_t* pOffAppId,
	uint32_t* pOffSteamId,
	uint32_t* pOffSig,
	uint32_t* pSigSize
)
{
	return Hooks::IClientUser_GetAppOwnershipTicketExtendedData->originalFn.fn(this, appId, pTicket, ticketSize, pOffAppId, pOffSteamId, pOffSig, pSigSize);
}

CSteamId IClientUser::getSteamId()
{
	return Hooks::IClientUser_GetSteamId->originalFn.fn(this);
}

bool IClientUser::setLegacyCDKey(const AppId_t appId, const char* key)
{
	const bool success = MemHlp::callVFunc<bool(*)(void*, AppId_t, const char*)>(VFTIndexes::IClientUser::SetLegacyCDKey.index, this, appId, key);

	if (!success)
	{
		return false;
	}

	LegacyCDKeyReqistered_t cb { };
	cb.result = k_EResultOK;
	cb.appId = appId;

	const size_t size = strlen(key);
	const size_t maxSize = sizeof(cb.key);

	if (size <= maxSize)
	{
		strncpy(cb.key, key, maxSize);
	}
	else
	{
		LOG_ERROR("CDKey for %u to big to post callback! Skipping...\n", appId);
	}

	g_pSteamEngine->getUser()->postCallback(ECallbackType::LegacyCDKeyReceived_t, &cb, sizeof(cb));

	return true;
}

bool IClientUser::updateAppOwnershipTicket(const AppId_t appId, const bool staleOnly)
{
	return Hooks::IClientUser_BUpdateAppOwnershipTicket->originalFn.fn(this, appId, staleOnly);
}
