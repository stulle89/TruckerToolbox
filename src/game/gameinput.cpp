#include "game/gameinput.h"

#include "game/gamememory.h"

#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

#include <algorithm>
#include <array>
#include <vector>

namespace
{
	const std::uint8_t *subsystems = nullptr;

	unsigned int focus_reasons = 0;
	// The game window that was told to have the focus, or null.
	HWND notified_window = nullptr;

	// The devices that are currently read in the background.
	std::vector<game_memory::input_device> background_devices;
	// Devices that could not be changed are not tried again until the next start.
	std::vector<const std::uint8_t *> rejected_devices;

	IDirectInputDevice8W *to_interface(const game_memory::input_device &device)
	{
		return static_cast<IDirectInputDevice8W *>(device.direct_input);
	}

	// The game needs exclusive access for the force feedback of steering wheels.
	DWORD cooperative_level(const bool background)
	{
		return DISCL_EXCLUSIVE | (background ? DISCL_BACKGROUND : DISCL_FOREGROUND);
	}

	// The game acquires the device again by itself. Releasing it also discards the
	// events that have not been read yet.
	bool set_background(const game_memory::input_device &device, const HWND game_window, const bool background)
	{
		__try
		{
			IDirectInputDevice8W *const direct_input = to_interface(device);
			direct_input->Unacquire();
			if (SUCCEEDED(direct_input->SetCooperativeLevel(game_window, cooperative_level(background))))
			{
				return true;
			}
			if (background)
			{
				direct_input->SetCooperativeLevel(game_window, cooperative_level(false));
			}
			return false;
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			return false;
		}
	}

	bool contains(const std::vector<game_memory::input_device> &devices, const game_memory::input_device &device)
	{
		return std::any_of(devices.begin(), devices.end(), [&device](const game_memory::input_device &other)
			{ return other.object == device.object && other.direct_input == device.direct_input; });
	}

	std::vector<game_memory::input_device> read_controllers()
	{
		game_memory::input_device devices[game_memory::max_input_devices];
		const std::size_t count = game_memory::read_controllers(subsystems, devices);
		return {devices, devices + count};
	}

	// The game reads the modifier keys again by itself. The others belong to Windows and
	// the menu.
	bool is_reported_key(const int key)
	{
		return key >= VK_BACK && key != VK_TAB && key != VK_ESCAPE && (key < VK_SHIFT || key > VK_MENU)
			&& (key < VK_LSHIFT || key > VK_RMENU) && key != VK_LWIN && key != VK_RWIN;
	}

	HWND driving_window = nullptr;
	// The keys that the game considers held down since driving was started.
	std::array<bool, 256> known_keys{};
}

namespace game_input
{
	bool initialize(const HMODULE game)
	{
		subsystems = game_memory::find_input_subsystems(game);
		return subsystems != nullptr;
	}

	void shutdown()
	{
		stop_driving();
		subsystems = nullptr;
	}

	void hold_focus(const reason held_reason, const HWND game_window)
	{
		focus_reasons |= held_reason;
		if (!notified_window && game_window && IsWindow(game_window) && GetForegroundWindow() != game_window)
		{
			// If the window really got the focus, the game would move the mouse cursor.
			notified_window = game_window;
			SendMessageW(game_window, WM_SETFOCUS, 0, 0);
		}
	}

	void release_focus(const reason released_reason)
	{
		focus_reasons &= ~static_cast<unsigned int>(released_reason);
		if (focus_reasons != 0)
		{
			return;
		}
		if (notified_window && IsWindow(notified_window) && GetForegroundWindow() != notified_window)
		{
			SendMessageW(notified_window, WM_KILLFOCUS, 0, 0);
		}
		notified_window = nullptr;
	}

	void start_driving(const HWND game_window)
	{
		if (!game_window)
		{
			return;
		}
		driving_window = game_window;
		// Controllers may be connected at any time.
		for (const game_memory::input_device &device : read_controllers())
		{
			if (contains(background_devices, device)
				|| std::find(rejected_devices.begin(), rejected_devices.end(), device.object) != rejected_devices.end())
			{
				continue;
			}
			if (!set_background(device, game_window, true))
			{
				rejected_devices.push_back(device.object);
				continue;
			}
			background_devices.push_back(device);
		}
		hold_focus(reason_driving, game_window);
	}

	bool is_driving()
	{
		return driving_window != nullptr;
	}

	void forward_key(const UINT message, const WPARAM key, const LPARAM flags)
	{
		if (driving_window && IsWindow(driving_window))
		{
			// The game ignores repeated messages.
			const bool is_down = message == WM_KEYDOWN || message == WM_SYSKEYDOWN;
			const bool repeated = is_down && (flags & (1 << 30)) != 0;
			if (key < known_keys.size() && !repeated)
			{
				known_keys[key] = is_down;
			}
			SendMessageW(driving_window, message, key, flags);
		}
	}

	void press_held_keys(const HWND game_window, const int ignored_key)
	{
		for (int key = 0; key < 255; ++key)
		{
			if (!is_reported_key(key) || key == ignored_key || known_keys[key] || (GetAsyncKeyState(key) & 0x8000) == 0)
			{
				continue;
			}
			// The game identifies the keys by their scan codes.
			const UINT scan_code = MapVirtualKeyW(static_cast<UINT>(key), MAPVK_VK_TO_VSC_EX);
			if ((scan_code & 0xFF) != 0)
			{
				// Without the menu, the game receives the messages for them by itself.
				known_keys[key] = driving_window != nullptr;
				// Windows returns the keys of the numeric keypad for the arrow keys and the
				// keys above them.
				const bool navigation_key = (key >= VK_PRIOR && key <= VK_DOWN) || key == VK_INSERT || key == VK_DELETE;
				const LPARAM extended = navigation_key || (scan_code & 0xFF00) != 0 ? KF_EXTENDED : 0;
				SendMessageW(game_window, WM_KEYDOWN, static_cast<WPARAM>(key),
					((extended | static_cast<LPARAM>(scan_code & 0xFF)) << 16) | 1);
			}
		}
	}

	void stop_driving()
	{
		if (!driving_window)
		{
			return;
		}
		release_focus(reason_driving);
		// The game may have removed devices in the meantime.
		const std::vector<game_memory::input_device> devices = read_controllers();
		for (const game_memory::input_device &device : background_devices)
		{
			if (contains(devices, device))
			{
				set_background(device, driving_window, false);
			}
		}
		background_devices.clear();
		rejected_devices.clear();
		known_keys.fill(false);
		driving_window = nullptr;
	}
}
