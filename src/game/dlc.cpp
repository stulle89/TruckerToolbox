#include "game/dlc.h"

#include <windows.h>

#include <cstdint>

namespace
{
	// steam_app_id in dlc_bus.manifest.sii of dlc_bus.scs.
	constexpr std::uint32_t coaches_id = 3809270;

	bool coaches_missing = false;
}

namespace dlc
{
	void initialize(const game_kind game)
	{
		coaches_missing = false;
		if (game != game_kind::ets2)
		{
			return;
		}
		// The game has loaded the library and connected it to Steam.
		const HMODULE steam = GetModuleHandleW(L"steam_api64.dll");
		if (!steam)
		{
			return;
		}
		const auto find_apps = reinterpret_cast<void *(__cdecl *)()>(GetProcAddress(steam, "SteamAPI_SteamApps_v008"));
		const auto is_installed = reinterpret_cast<bool(__cdecl *)(void *, std::uint32_t)>(
			GetProcAddress(steam, "SteamAPI_ISteamApps_BIsDlcInstalled"));
		void *const apps = find_apps && is_installed ? find_apps() : nullptr;
		coaches_missing = apps && !is_installed(apps, coaches_id);
	}

	bool is_coaches_missing()
	{
		return coaches_missing;
	}
}
