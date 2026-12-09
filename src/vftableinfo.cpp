#include "vftableinfo.hpp"

#include "config.hpp"
#include "decompiler.hpp"
#include "log.hpp"

#include <regex>
#include <sstream>


VFTableInfo_t::VFTableInfo_t
(
	const char* typeName,
	const char* functionName,
	const unsigned int index,
	const unsigned int subClassIndex,
	const ESLSsteamSetupType setupType
)
	:
	typeName(typeName),
	functionName(functionName),
	index(index),
	subClassIndex(subClassIndex),
	setupType(setupType)
{
	VFTIndexes::functions.emplace_back(this);

	LOG_DEBUG("VFTableInfo_t(%s, %s, %u, %u)\n", typeName, functionName, index, subClassIndex);
}

bool VFTableInfo_t::init()
{
	if (setupType > g_SLSsteamSetupType)
	{
		return true;
	}

	if (!Decompiler::vftables.contains(typeName))
	{
		LOG_ERROR("%s not found in Decompiler::vftables!\n", typeName.c_str());
		return false;
	}

	if (index == NO_INDEX)
	{
		if (!VFTIndexes::tableMap.contains(typeName))
		{
			VFTIndexes::tableMap[typeName] = Decompiler::parseInterfaceMapBase(typeName.c_str());
		}

		const auto& tbl = VFTIndexes::tableMap.at(typeName);
		if (!tbl.contains(functionName))
		{
			LOG_ERROR("%s not found!\n", functionName.c_str());
			return false;
		}

		index = tbl.at(functionName);
	}

	//Create copy
	auto vft = Decompiler::vftables[typeName];
	if (subClassIndex != NO_INDEX)
	{
		if (subClassIndex >= vft.subclasses.size())
		{
			LOG_ERROR("SubClassIndex %u is out of range for %s!\n", subClassIndex, getPrintName().c_str());
			return false;
		}

		vft = vft.subclasses[subClassIndex];
	}

	auto& funcs = vft.functions;

	if (index >= funcs.size())
	{
		LOG_ERROR("%s index bigger than vtable size!\n", getPrintName().c_str());
		return false;
	}

	address = funcs.at(index);
	LOG_DEBUG("%s at index %u, address 0x%lx\n", getPrintName().c_str(), index, address);
	return true;
}

std::string VFTableInfo_t::getPrintName() const
{
	std::ostringstream ss;
	ss << typeName << "::" << functionName;

	return ss.str();
}

namespace VFTIndexes
{
	namespace CCMInterface
	{
		VFTableInfo_t RecvPkt
		{
			"12CCMInterface",
			"RecvPkt",
			3
		};
	};

	namespace CClientUnifiedServiceTransport
	{
		VFTableInfo_t SendAndRecvMsg
		{
			"30CClientUnifiedServiceTransport",
			"SendAndRecv",
			5
		};
	}

	namespace CGameInfoDialog
	{
		VFTableInfo_t ServerResponded
		{
			"15CGameInfoDialog",
			"ServerResponded",
			5,
			VFTableInfo_t::NO_INDEX,
			k_ESLSsteamSetupTypeFull
		};
	}

	namespace CSteamMatchmakingServers
	{
		VFTableInfo_t GetServerDetails
		{
			"24CSteamMatchMakingServers",
			"GetServerDetails",
			7
		};
		VFTableInfo_t RequestInternetServerList
		{
			"24CSteamMatchMakingServers",
			"RequestInternetServerList",
			0
		};
	}

	namespace IClientApps
	{
		VFTableInfo_t GetAppData
		{
			"14IClientAppsMap",
			"GetAppData"
		};
		VFTableInfo_t GetAppDataSection
		{
			"14IClientAppsMap",
			"GetAppDataSection"
		};
		VFTableInfo_t GetAppType
		{
			"14IClientAppsMap",
			"GetAppType"
		};
		VFTableInfo_t GetDLCCount
		{
			"14IClientAppsMap",
			"GetDLCCount"
		};
		VFTableInfo_t GetDLCDataByIndex
		{
			"14IClientAppsMap",
			"BGetDLCDataByIndex"
		};
		VFTableInfo_t RequestAppInfoUpdate
		{
			"14IClientAppsMap",
			"RequestAppInfoUpdate"
		};
	}

	namespace IClientAppManager
	{
		VFTableInfo_t BCanRemotePlayTogether
		{
			"20IClientAppManagerMap",
			"BCanRemotePlayTogether"
		};
		VFTableInfo_t BIsDlcEnabled
		{
			"20IClientAppManagerMap",
			"BIsDlcEnabled"
		};
		VFTableInfo_t GetAppInstallState
		{
			"20IClientAppManagerMap",
			"GetAppInstallState"
		};
		VFTableInfo_t GetAppStateInfo
		{
			"20IClientAppManagerMap",
			"GetAppStateInfo"
		};
		VFTableInfo_t GetLibraryFolderLabel
		{
			"20IClientAppManagerMap",
			"GetLibraryFolderLabel"
		};
		VFTableInfo_t GetLibraryFolderPath
		{
			"20IClientAppManagerMap",
			"GetLibraryFolderPath"
		};
		VFTableInfo_t GetNumLibraryFolders
		{
			"20IClientAppManagerMap",
			"GetNumLibraryFolders"
		};
		VFTableInfo_t GetUpdateInfo
		{
			"20IClientAppManagerMap",
			"GetUpdateInfo"
		};
		VFTableInfo_t InstallApp
		{
			"20IClientAppManagerMap",
			"InstallApp"
		};
		VFTableInfo_t IsAppDlcInstalled
		{
			"20IClientAppManagerMap",
			"IsAppDlcInstalled"
		};
		VFTableInfo_t LaunchApp
		{
			"20IClientAppManagerMap",
			"LaunchApp"
		};
		VFTableInfo_t UninstallApp
		{
			"20IClientAppManagerMap",
			"UninstallApp"
		};
	}

	//namespace IClientEngine
	//{
	//	VFTableInfo_t GetClientUser
	//	{
	//		//"13IClientEngine",
	//		"12CSteamClient",
	//		"GetClientUser",
	//		7
	//	};
	//}

	namespace IClientCompat
	{
		VFTableInfo_t BIsCompatLayerEnabled
		{
			"16IClientCompatMap",
			"BIsCompatLayerEnabled"
		};
		VFTableInfo_t BIsCompatibilityToolEnabled
		{
			"16IClientCompatMap",
			"BIsCompatibilityToolEnabled"
		};
		VFTableInfo_t GetCompatToolDisplayName
		{
			"16IClientCompatMap",
			"GetCompatToolDisplayName"
		};
		VFTableInfo_t GetCompatToolName
		{
			"16IClientCompatMap",
			"GetCompatToolName"
		};
		VFTableInfo_t SpecifyCompatTool
		{
			"16IClientCompatMap",
			"SpecifyCompatTool"
		};
	}

	namespace IClientConfigStore
	{
		VFTableInfo_t SetString
		{
			"21IClientConfigStoreMap",
			"SetString"
		};
	}

	namespace IClientFriends
	{
		VFTableInfo_t GetFriendGamePlayed
		{
			"17IClientFriendsMap",
			"GetFriendGamePlayed"
		};
	}

	namespace IClientRemoteStorage
	{
		VFTableInfo_t IsCloudEnabledForApp
		{
			"23IClientRemoteStorageMap",
			"IsCloudEnabledForApp"
		};
	}

	namespace IClientUtils
	{
		VFTableInfo_t GetAppId
		{
			"15IClientUtilsMap",
			"GetAppID"
		};
		VFTableInfo_t GetOfflineMode
		{
			"15IClientUtilsMap",
			"GetOfflineMode"
		};
	}

	namespace IClientUser
	{
		VFTableInfo_t BLoggedOn
		{
			"14IClientUserMap",
			"BLoggedOn"
		};
		VFTableInfo_t BUpdateAppOwnershipTicket
		{
			"14IClientUserMap",
			"BUpdateAppOwnershipTicket"
		};
		VFTableInfo_t GetAppOwnershipTicketExtendedData
		{
			"14IClientUserMap",
			"GetAppOwnershipTicketExtendedData"
		};
		VFTableInfo_t GetEncryptedAppTicket
		{
			"14IClientUserMap",
			"GetEncryptedAppTicket"
		};
		VFTableInfo_t GetLegacyCDKey
		{
			"14IClientUserMap",
			"GetLegacyCDKey"
		};
		VFTableInfo_t GetSteamID
		{
			"14IClientUserMap",
			"GetSteamID"
		};
		VFTableInfo_t IsUserSubscribedAppInTicket
		{
			"14IClientUserMap",
			"IsUserSubscribedAppInTicket"
		};
		VFTableInfo_t RequestLegacyCDKey
		{
			"14IClientUserMap",
			"RequestLegacyCDKey"
		};
		VFTableInfo_t SetLegacyCDKey
		{
			"14IClientUserMap",
			"SetLegacyCDKey"
		};
	}

	namespace IClientUserStats
	{
		VFTableInfo_t GetAchievement
		{
			"19IClientUserStatsMap",
			"GetAchievement"
		};
		VFTableInfo_t GetAchievementDisplayAttribute
		{
			"19IClientUserStatsMap",
			"GetAchievementDisplayAttribute"
		};
		VFTableInfo_t GetAchievementProgress
		{
			"19IClientUserStatsMap",
			"GetAchievementProgress"
		};
		VFTableInfo_t GetNumAchievements
		{
			"19IClientUserStatsMap",
			"GetNumAchievements"
		};
		VFTableInfo_t GetNumStats
		{
			"19IClientUserStatsMap",
			"GetNumStats"
		};
		VFTableInfo_t GetAchievementName
		{
			"19IClientUserStatsMap",
			"GetAchievementName"
		};
		VFTableInfo_t GetStatName
		{
			"19IClientUserStatsMap",
			"GetStatName"
		};
	}

	std::vector<VFTableInfo_t*> functions;
	std::unordered_map<std::string, std::map<std::string, unsigned int>> tableMap;
}

void VFTIndexes::dump(const std::string& name, const std::map<std::string, unsigned int>& functionMap)
{
	std::ostringstream ss;

	ss << "\n" << name << "\n{";

	for (const auto& kv : functionMap)
	{
		ss << "\n\t" << kv.first << " = " << kv.second;
	}

	ss << "\n};";

	LOG_INFO("Dump %s\n", ss.str().c_str());
}

bool VFTIndexes::init()
{
	LOG_DEBUG("VFTIndexes::init()\n");

	bool success = true;

	for (const auto& fn : functions)
	{
		if (!fn->init())
		{
			success = false;
		}
	}

	if (g_config.dumpInterfaceMaps.copy())
	{
		const auto re = std::regex("^[0-9]+IClient.*Map$");

		for (const auto& vft : Decompiler::vftables)
		{
			const auto& name = vft.first;

			if (!std::regex_match(name, re))
			{
				continue;
			}

			const auto tbl = Decompiler::parseInterfaceMapBase(name.c_str());
			dump(name.c_str(), tbl);
		}
	}

	return success;
}
