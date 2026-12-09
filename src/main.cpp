#include "sdk/sdk.hpp"

#include "api.hpp"
#include "config.hpp"
#include "decompiler.hpp"
#include "filewatcher.hpp"
#include "globals.hpp"
#include "hooks.hpp"
#include "lua.hpp"
#include "log.hpp"
#include "memhlp.hpp"
#include "patterns.hpp"
#include "update.hpp"
#include "utils.hpp"
#include "version.hpp"
#include "vftableinfo.hpp"

#include "libmem/libmem.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <filesystem>
#include <gnu/libc-version.h>
#include <link.h>
#include <memory>
#include <string>
#include <sys/mman.h>
#include <sys/types.h>
#include <unistd.h>


static bool cleanEnvVar(const char* varName, const char* endsWith)
{
	char* var = getenv(varName);
	if (var == NULL)
		return false;

	const auto splits = Utils::strsplit(var, ":");
	auto newEnv = std::string();

	for (unsigned int i = 0; i < splits.size(); i++)
	{
		const auto split = splits.at(i);
		if (split.ends_with(endsWith))
		{
			LOG_DEBUG("Removed %s from $%s\n", endsWith, varName);
			continue;
		}

		if (newEnv.size() > 0)
		{
			newEnv.append(":");
		}
		newEnv.append(split);
	}

	if (newEnv.size())
	{
		setenv(varName, newEnv.c_str(), true);
	}
	else
	{
		unsetenv(varName);
	}
	//LOG_DEBUG("Set %s to %s\n", varName, newEnv.c_str());

	return true;
}

static std::string getReleaseType()
{
	std::ostringstream type;

#ifdef AARCH64
	type << "AArch64";
#else
	type << "X86_64";
#endif

	type << " ";

#ifdef TRACE
#ifdef DEBUG
	type << "trace & DEBUG";
#else
	type << "trace";
#endif
#elif DEBUG
	type << "debug";
#else
	type << "release";
#endif

	type << " built from " << BUILD_BRANCH << " with last commit " << LAST_COMMIT_HASH;

	return type.str();
}

//Looking at /proc/self/maps it seems like this isn't needed for processes that aren't steam
//__attribute__((noreturn))
static void unload()
{
	//Hooks::remove();

	//This is absolutely unnessecary for applications loading SLSsteam where it cancels from setup()
	//Would be nice to run have for failed load() attempts though 
	//lm_module_t mod;
	//if (LM_FindModule("SLSsteam.so", &mod))
	//{
	//	//TODO: Investigate crash ?
	//	//Possibly: Might be because we're unmapping what ever thread we're running in
	//	//munmap(reinterpret_cast<void*>(mod.base), mod.size);
	//}
	//exit(0);
}

//TODO: Remove when unload() works properly since it should not be needed anymore after that
static lm_process_t proc { };

static void setup()
{
	if (!LM_GetProcess(&proc))
	{
		unload();
		return;
	}

	if (strcmp(proc.name, "steamwebhelper") == 0)
	{
		//Clearing the environment is literally useless now
		//steam starts srt-client-container -> srt-bwrap -> pv-adverb -> steam (we inject here)
		//srt-client-container is also responsible for spawning games, so we can't unset it early enough anymore
		//Any release
		cleanEnvVar("LD_AUDIT", "SLSsteam.so");

		//Arch release
		cleanEnvVar("LD_AUDIT", "libSLSsteam.so");
	}

	//Do not do anything in other processes
	if (strcmp(proc.name, "SLSsteamclient") == 0)
	{
		g_SLSsteamSetupType = k_ESLSsteamSetupTypeNoUI;
	}
	else if (strcmp(proc.name, "steam") == 0)
	{
		g_SLSsteamSetupType = k_ESLSsteamSetupTypeFull;
	}
	else
	{
		unload();
		return;
	}

	//Since we can't statically link everything and some distros seem to respect LD_LIBRARY_PATH
	//more or less than mine does we just force append those
	//Hopefully this won't mess anything else up
	//auto ldLibPath = std::string(getenv("LD_LIBRARY_PATH"));
	//ldLibPath.append("/usr/lib:/usr/lib");
	//setenv("LD_LIBRARY_PATH", ldLibPath.c_str(), true);
}

static void load()
{
	if (g_SLSsteamSetupType == k_ESLSsteamSetupTypeNone)
	{
		return;
	}

	if (!g_modSteamClient || !g_modTier0)
	{
		return;
	}

	if (g_SLSsteamSetupType == k_ESLSsteamSetupTypeFull && !g_modSteamUI)
	{
		return;
	}

	g_pLog = std::unique_ptr<CLog>(CLog::createDefaultLog());
	//Won't happen, log throws a runtime exception when creation fails.
	//But just in case I decide to refactor one day
	if (!g_pLog)
	{
		unload();
		return;
	}

	LOG_INFO
	(
		"SLSsteam %s loading in %s (%u), setting up %s\n",
		getReleaseType().c_str(),
		proc.name,
		proc.pid,
		g_SLSsteamSetupType == k_ESLSsteamSetupTypeFull ? "full" : "no ui"
	);

	CFileWatcher::installSigHandler();

	//Necessary for dbus notifications
	setenv("DBUS_SESSION_BUS_ADDRESS", "unix:path=/run/user/1000/bus", 1);

	if (!g_config.init())
	{
		unload();
		return;
	}

	Updater::init();

	const auto path = std::filesystem::path(g_modSteamClient->path);
	const auto dir = path.parent_path();

	LOG_INFO
	(
		"steamclient.so loaded from %s/%s at 0x%lx to 0x%lx\n",
		dir.filename().c_str(),
		path.filename().c_str(),
		g_modSteamClient->base,
		g_modSteamClient->end
	);

	if (g_modSteamUI)
	{
		LOG_INFO
		(
			"steamui.so loaded at 0x%lx to 0x%lx\n",
			g_modSteamUI->base,
			g_modSteamUI->end
		);
	}

	if (!Updater::verifySafeModeHash())
	{
		if (g_config.safeMode.copy())
		{
			LOG_NOTIFYERROR("Unknown steamclient.so hash! Aborting...");
			unload();
			return;
		}
		else if (g_config.warnHashMissmatch.copy())
		{
			LOG_NOTIFYWARN("steamclient.so hash missmatch! Please update :)");
		}
	}

	if (!Steam::init())
	{
		LOG_NOTIFYERROR("Failed to find steam exports!\n");
		return;
	}

	if (!VFTIndexes::init())
	{
		LOG_NOTIFYERROR("Failed to parse VFTables! Aborting...");
		return;
	}

	if (!Patterns::init())
	{
		LOG_NOTIFYERROR("Failed to find all patterns! Aborting...");
		return;
	}

	if (!Hooks::init())
	{
		LOG_NOTIFYERROR("Failed to setup & place hooks! Aborting...");
		return;
	}

	Lua::init(true);
	SLSAPI::init();
	//Disabled, since the Lua API can use it to find VFTables
	//Decompiler::cleanUp();

	if (g_config.notifyInit.copy())
	{
		const auto now = std::chrono::time_point { std::chrono::system_clock::now() };
		const auto ymd = std::chrono::year_month_day { std::chrono::floor<std::chrono::days>(now) };

		//Funsy easter egg :)
		if (static_cast<unsigned int>(ymd.month()) == 2 && static_cast<unsigned int>(ymd.day()) == 22)
		{
			LOG_NOTIFYLONG("Happy birthday SLSsteam!");
		}
		else
		{
			LOG_NOTIFY("Loaded successfully");
		}
	}

	int major, minor;
	if (Utils::isGLIBCBugged(&major, &minor))
	{
		LOG_NOTIFYERROR("Bugged glibc version detected (%i.%i)!\nIf possible update to glibc 2.43+, otherwise expect crashes in \"random\" places", major, minor);
	}
}

typedef void*(*CreateInterface_t)(const char*, int*);
CreateInterface_t CreateInterfaceFn = nullptr;

void* hkCreateInterface(const char* name, int* result)
{
	void* res = CreateInterfaceFn(name, result);

	//Do not load() from inside la_* because some libraries do not interact nicely with it
	static bool loaded = false;
	if (!loaded && strstr(name, "CLIENTENGINE_INTERFACE_VERSION"))
	{
		load();
		loaded = true;
	}

	LOG_DEBUG("CreateInterface(%s) -> %p (%i)\n", name, res, (result ? *result : -1));

	return res;
}

uintptr_t la_symbind64
(
	Elf64_Sym *sym,
	__attribute__((unused)) unsigned int ndx,
	__attribute__((unused)) uintptr_t *refcook,
	__attribute__((unused)) uintptr_t *defcook,
	__attribute__((unused)) unsigned int *flags,
	const char *symname
)
{
	LOG_DEBUG("la_symbind(%s) -> 0x%lx\n", symname, sym->st_value);

	if (strcmp(symname, "CreateInterface") == 0)
	{
		CreateInterfaceFn = reinterpret_cast<CreateInterface_t>(sym->st_value);
		return reinterpret_cast<uintptr_t>(hkCreateInterface);
	}

	return sym->st_value;
}

unsigned int la_objopen(struct link_map *map, __attribute__((unused)) Lmid_t lmid, __attribute__((unused)) uintptr_t *cookie)
{
	if (g_SLSsteamSetupType == k_ESLSsteamSetupTypeNone)
	{
		return 0;
	}

	const std::string name = map->l_name;

	if (name.ends_with("/steamclient.so"))
	{
		//Analyse modules before any relocations get applied
		g_modSteamClient = MemHlp::getModule("steamclient.so");
		Decompiler::parseModule(*g_modSteamClient);
		//This is wasteful, but we have to analyse right away otherwise the offset get turned into
		//addresses messing up the analysis.
		//We could workaround it by only loading after a late module has been loaded
		for (auto& vft : Decompiler::vftables)
		{
			vft.second.analyze();
		}

		return LA_FLG_BINDTO;
	}
	else if (name.ends_with("/steamui.so"))
	{
		//Analyse modules before any relocations get applied
		g_modSteamUI = MemHlp::getModule("steamui.so");
		Decompiler::parseModule(*g_modSteamUI);
		//This is wasteful, but we have to analyse right away otherwise the offset get turned into
		//addresses messing up the analysis.
		//We could workaround it by only loading after a late module has been loaded
		for (auto& vft : Decompiler::vftables)
		{
			vft.second.analyze();
		}
	}
	else if (name.ends_with("/libtier0_s.so"))
	{
		g_modTier0 = MemHlp::getModule("libtier0_s.so");
	}

	return 0;
}

char* la_objsearch(const char* name, __attribute__((unused)) uintptr_t* cookie, __attribute__((unused)) unsigned int flag)
{
	if (g_SLSsteamSetupType == k_ESLSsteamSetupTypeNone)
	{
		return const_cast<char*>(name);
	}

	const auto nameStr = std::string(name);
	if (nameStr.ends_with("/crashhandler.so"))
	{
		LOG_ONCE("Prevented crashhandler from loading\n");
		return nullptr;
	}

	return const_cast<char*>(name);
}

void la_preinit(__attribute__((unused)) uintptr_t *cookie)
{
	setup();
}

unsigned int la_version(unsigned int)
{
	return LAV_CURRENT;
}
