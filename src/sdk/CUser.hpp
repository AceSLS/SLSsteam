#pragma once

#include "IClientCompat.hpp"
#include "IClientUserStats.hpp"
#include "types.hpp"

#include <cstdint>


class IClientAppManager;
class IClientApps;
class IClientUser;

enum class ECallbackType : uint32_t
{
	LicensesUpdate_t = 0x7d,
	LegacyCDKeyReceived_t = 0xf906e,
	AppOwnershipTicketReceived_t = 0xf907c,
	AppLicensesChanged_t = 0xf90be
};

SDK_Struct AppOwnershipTicketReceived_t
{
	EResult result;
	AppId_t appId;
};

SDK_Struct AppLicensesChanged_t
{
	static constexpr unsigned int MAX_APPS_PER_CALLBACK = 0x40;

	bool reloadAll;							//0x0
	bool firstLoad;							//0x1
	uint8_t __pad_0x2[0x2];					//0x2
	uint32_t remainingPackets;				//0x4
	uint32_t count;							//0x8
	AppId_t apps[MAX_APPS_PER_CALLBACK];	//0xC
	uint8_t __pad0x10C[0x4];				//0x10C
	uint64_t appsAdded;						//0x110
}; //0x118

SDK_Struct AppOwnershipInfo_t {
    AppId_t subId;
    EAppReleaseState releaseState;
    uint32_t owner;
    AppId_t masterSubscriptionAppId;
    uint32_t trialTime;
    uint32_t numLicenses;
    char region[4]; //Client copies this like a DWORD, so even though CountryCodes are only 2 bytes 4 seems to be correct
    uint32_t purchaseTime;
    uint32_t realOwner;
    bool ownsLicense;
    bool licenseExpired;
    bool field12_0x26;
    bool lowViolence;
    bool freeLicense;
    bool regionRestricted;
    bool fromFreeWeekend;
    bool licenseLocked;
    bool licensePending;
    bool retailLicense;
    bool autoGrant;
    bool licensePermanent;
    bool field21_0x30;
    bool field22_0x31;
    bool siteLicense;
    bool field24_0x33;
    bool field25_0x34;
    bool familyShared;
    bool field27_0x36;
    bool field28_0x37;
}; //0x38

SDK_Struct LegacyCDKeyReqistered_t
{
	EResult result;			//0x0
	AppId_t appId;			//0x4
	char key[0x200];		//0x8
}; //0x208

SDK_Class CUser
{
public:
	IClientAppManager* getAppManager();
	IClientApps* getClientApps();
	IClientCompat* getClientCompat();
	IClientUser* getClientUser();
	IClientUserStats* getClientUserStats();

	bool checkAppOwnership(const AppId_t appId, AppOwnershipInfo_t* pInfo);
	steamsize_t getSubscribedApps(AppId_t* pAppIds, steamsize_t numAppIds);
	bool isSubscribed(const AppId_t appId);
	void postCallback(const ECallbackType type, void* pCallback, const steamsize_t callbackSize);
	void updateAppOwnershipTicket(const AppId_t appId, void* pTicket, const steamsize_t len);
};
