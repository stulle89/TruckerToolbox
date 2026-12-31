// Otherwise Windows.h defines macros named min and max.
#define NOMINMAX
#include "game/controllers.h"

#include <Windows.h>
#include <hidsdi.h>
#include <Xinput.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <thread>
#include <vector>

#pragma comment(lib, "hid.lib")
#pragma comment(lib, "xinput.lib")

namespace
{
	using controllers::button;

	// In milliseconds.
	constexpr ULONGLONG search_interval = 2000;
	constexpr ULONGLONG gamepad_interval = 8;
	// Reports within this time after a device was found contain the buttons that were held before, for example the
	// gear of a shifter.
	constexpr ULONGLONG initial_time = 300;
	// Windows can wait for 64 objects at the same time.
	constexpr size_t max_devices = 32;
	constexpr BYTE trigger_threshold = 100;

	struct direction_pad
	{
		USHORT collection;
		LONG lowest;
		// 4 or 8.
		LONG count;
	};

	struct hid_device
	{
		std::wstring path;
		std::wstring name;
		unsigned int id = 0;
		HANDLE file = INVALID_HANDLE_VALUE;
		HANDLE event = nullptr;
		OVERLAPPED overlapped{};
		PHIDP_PREPARSED_DATA data = nullptr;
		std::vector<char> report;
		std::vector<USAGE> usages;
		std::vector<direction_pad> pads;
		// A device can have several kinds of reports, each one with its own buttons.
		std::map<unsigned char, std::set<int>> down;
		ULONGLONG opened = 0;
		bool reading = false;

		hid_device() = default;
		hid_device(const hid_device &) = delete;
		hid_device &operator=(const hid_device &) = delete;

		~hid_device()
		{
			if (reading)
			{
				DWORD size = 0;
				CancelIoEx(file, &overlapped);
				GetOverlappedResult(file, &overlapped, &size, TRUE);
			}
			if (data)
			{
				HidD_FreePreparsedData(data);
			}
			if (event)
			{
				CloseHandle(event);
			}
			if (file != INVALID_HANDLE_VALUE)
			{
				CloseHandle(file);
			}
		}

		std::set<int> all_down() const
		{
			std::set<int> result;
			for (const auto &item : down)
			{
				result.insert(item.second.begin(), item.second.end());
			}
			return result;
		}
	};

	struct shown_device
	{
		std::wstring name;
		std::set<int> down;
	};

	// Only used by the thread.
	std::vector<std::unique_ptr<hid_device>> devices;
	std::array<bool, XUSER_MAX_COUNT> gamepad_connected{};
	std::array<std::set<int>, XUSER_MAX_COUNT> gamepad_down;

	std::thread reader;
	HANDLE stop_event = nullptr;

	// Protects the values below, which both threads use.
	std::mutex shared;
	std::map<unsigned int, shown_device> shown;
	button first_pressed;
	std::atomic<unsigned int> change_count{0};

	// Publishes the state of all devices with this number. Two of the same kind are treated like one.
	void publish(const unsigned int id, const std::set<int> &before, const std::set<int> &after, const bool initial)
	{
		std::set<int> down;
		std::wstring name;
		bool connected = false;
		if (id == controllers::gamepad)
		{
			for (int index = 0; index < XUSER_MAX_COUNT; ++index)
			{
				connected = connected || gamepad_connected[index];
				down.insert(gamepad_down[index].begin(), gamepad_down[index].end());
			}
			name = L"Xbox / XInput";
		}
		for (const auto &device : devices)
		{
			if (device->id == id)
			{
				connected = true;
				name = device->name;
				const std::set<int> own = device->all_down();
				down.insert(own.begin(), own.end());
			}
		}
		const std::lock_guard<std::mutex> lock(shared);
		if (connected != (shown.count(id) != 0))
		{
			++change_count;
		}
		if (!connected)
		{
			shown.erase(id);
			return;
		}
		shown[id] = {name, down};
		for (const int number : after)
		{
			if (!initial && first_pressed.device == 0 && before.count(number) == 0)
			{
				first_pressed = {id, number};
			}
		}
	}

	// --- Controllers without XInput -----------------------------------------

	void start_reading(hid_device &device)
	{
		ResetEvent(device.event);
		device.overlapped = {};
		device.overlapped.hEvent = device.event;
		device.reading = ReadFile(device.file, device.report.data(), static_cast<DWORD>(device.report.size()), nullptr,
			&device.overlapped) || GetLastError() == ERROR_IO_PENDING;
	}

	// The position is counted clockwise, starting at the top. Diagonal ones press two directions.
	void add_directions(const LONG position, const LONG count, const int pad, std::set<int> &down)
	{
		if (position < 0 || position >= count)
		{
			return;
		}
		const int eighth = position * 8 / count;
		const int first = controllers::first_direction + pad * controllers::direction_count;
		down.insert(first + eighth / 2);
		if (eighth % 2 != 0)
		{
			down.insert(first + (eighth / 2 + 1) % controllers::direction_count);
		}
	}

	void read_report(hid_device &device)
	{
		char *const report = device.report.data();
		const ULONG size = static_cast<ULONG>(device.report.size());
		std::set<int> now;
		bool known = false;
		ULONG count = static_cast<ULONG>(device.usages.size());
		if (HidP_GetUsages(HidP_Input, HID_USAGE_PAGE_BUTTON, 0, device.usages.data(), &count, device.data, report, size)
			== HIDP_STATUS_SUCCESS)
		{
			known = true;
			for (ULONG index = 0; index < count; ++index)
			{
				if (device.usages[index] >= 1 && device.usages[index] <= controllers::highest_button)
				{
					now.insert(device.usages[index]);
				}
			}
		}
		for (size_t pad = 0; pad < device.pads.size(); ++pad)
		{
			const direction_pad &item = device.pads[pad];
			ULONG value = 0;
			if (HidP_GetUsageValue(HidP_Input, HID_USAGE_PAGE_GENERIC, item.collection, HID_USAGE_GENERIC_HATSWITCH, &value,
				device.data, report, size) == HIDP_STATUS_SUCCESS)
			{
				known = true;
				add_directions(static_cast<LONG>(value) - item.lowest, item.count, static_cast<int>(pad), now);
			}
		}
		if (!known)
		{
			return;
		}
		const unsigned char kind = static_cast<unsigned char>(report[0]);
		const auto previous = device.down.find(kind);
		const bool first = previous == device.down.end();
		if (!first && previous->second == now)
		{
			return;
		}
		// Some devices only send a report after a change, so the first one can already contain a pressed button.
		const bool initial = first && (GetTickCount64() - device.opened < initial_time || now.size() > 1);
		const std::set<int> before = device.all_down();
		device.down[kind] = now;
		publish(device.id, before, device.all_down(), initial);
	}

	bool open_device(hid_device &device)
	{
		device.file = CreateFileW(device.path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
			FILE_FLAG_OVERLAPPED, nullptr);
		device.event = CreateEventW(nullptr, TRUE, FALSE, nullptr);
		HIDP_CAPS caps{};
		if (device.file == INVALID_HANDLE_VALUE || !device.event || !HidD_GetPreparsedData(device.file, &device.data)
			|| HidP_GetCaps(device.data, &caps) != HIDP_STATUS_SUCCESS || caps.InputReportByteLength == 0)
		{
			return false;
		}
		device.report.resize(caps.InputReportByteLength);
		device.usages.resize((std::max)(1UL, HidP_MaxUsageListLength(HidP_Input, HID_USAGE_PAGE_BUTTON, device.data)));
		if (caps.NumberInputValueCaps > 0)
		{
			std::vector<HIDP_VALUE_CAPS> values(caps.NumberInputValueCaps);
			USHORT count = caps.NumberInputValueCaps;
			if (HidP_GetValueCaps(HidP_Input, values.data(), &count, device.data) == HIDP_STATUS_SUCCESS)
			{
				for (USHORT index = 0; index < count; ++index)
				{
					const HIDP_VALUE_CAPS &value = values[index];
					const LONG positions = value.LogicalMax - value.LogicalMin + 1;
					if (!value.IsRange && value.UsagePage == HID_USAGE_PAGE_GENERIC
						&& value.NotRange.Usage == HID_USAGE_GENERIC_HATSWITCH && (positions == 4 || positions == 8)
						&& device.pads.size() < controllers::highest_pad)
					{
						device.pads.push_back({value.LinkCollection, value.LogicalMin, positions});
					}
				}
			}
		}
		wchar_t name[128]{};
		if (HidD_GetProductString(device.file, name, sizeof(name) - sizeof(wchar_t)) && name[0])
		{
			device.name = name;
		}
		else
		{
			swprintf_s(name, L"%04X:%04X", device.id >> 16, device.id & 0xFFFF);
			device.name = name;
		}
		device.opened = GetTickCount64();
		start_reading(device);
		return device.reading;
	}

	// The path of a controller and its number, or 0 if the device is something else or uses XInput.
	unsigned int read_identity(const HANDLE handle, std::wstring &path)
	{
		RID_DEVICE_INFO info{};
		info.cbSize = sizeof(info);
		UINT size = sizeof(info);
		if (GetRawInputDeviceInfoW(handle, RIDI_DEVICEINFO, &info, &size) == static_cast<UINT>(-1) || info.dwType != RIM_TYPEHID
			|| info.hid.usUsagePage != HID_USAGE_PAGE_GENERIC || (info.hid.usUsage != HID_USAGE_GENERIC_JOYSTICK
				&& info.hid.usUsage != HID_USAGE_GENERIC_GAMEPAD && info.hid.usUsage != HID_USAGE_GENERIC_MULTI_AXIS_CONTROLLER))
		{
			return 0;
		}
		UINT length = 0;
		GetRawInputDeviceInfoW(handle, RIDI_DEVICENAME, nullptr, &length);
		std::wstring text(static_cast<size_t>(length) + 1, L'\0');
		length = static_cast<UINT>(text.size());
		if (GetRawInputDeviceInfoW(handle, RIDI_DEVICENAME, &text[0], &length) == static_cast<UINT>(-1))
		{
			return 0;
		}
		path = text.c_str();
		if (path.find(L"IG_") != std::wstring::npos || path.find(L"ig_") != std::wstring::npos)
		{
			return 0;
		}
		const unsigned int id = (info.hid.dwVendorId & 0xFFFF) << 16 | (info.hid.dwProductId & 0xFFFF);
		return id > controllers::gamepad ? id : 0;
	}

	void search_devices()
	{
		UINT count = 0;
		if (GetRawInputDeviceList(nullptr, &count, sizeof(RAWINPUTDEVICELIST)) != 0)
		{
			return;
		}
		// Another device may be connected in the meantime.
		count += 8;
		std::vector<RAWINPUTDEVICELIST> list(count);
		const UINT found = GetRawInputDeviceList(list.data(), &count, sizeof(RAWINPUTDEVICELIST));
		if (found == static_cast<UINT>(-1))
		{
			return;
		}
		for (UINT index = 0; index < found && devices.size() < max_devices; ++index)
		{
			if (list[index].dwType != RIM_TYPEHID)
			{
				continue;
			}
			auto device = std::make_unique<hid_device>();
			device->id = read_identity(list[index].hDevice, device->path);
			const bool known = std::any_of(devices.begin(), devices.end(),
				[&device](const auto &other) { return other->path == device->path; });
			if (device->id == 0 || known || !open_device(*device))
			{
				continue;
			}
			const unsigned int id = device->id;
			devices.push_back(std::move(device));
			publish(id, {}, {}, true);
		}
	}

	// Removed devices end their last request with an error.
	void read_devices()
	{
		for (size_t index = 0; index < devices.size();)
		{
			hid_device &device = *devices[index];
			if (WaitForSingleObject(device.event, 0) != WAIT_OBJECT_0)
			{
				++index;
				continue;
			}
			DWORD size = 0;
			device.reading = false;
			if (GetOverlappedResult(device.file, &device.overlapped, &size, FALSE))
			{
				if (size > 0)
				{
					read_report(device);
				}
				start_reading(device);
			}
			if (device.reading)
			{
				++index;
				continue;
			}
			const unsigned int id = device.id;
			devices.erase(devices.begin() + index);
			publish(id, {}, {}, true);
		}
	}

	// --- Controllers with XInput --------------------------------------------

	std::set<int> gamepad_state(const XINPUT_GAMEPAD &state)
	{
		// In the order of their numbers. The triggers are not part of the buttons.
		static constexpr WORD masks[controllers::gamepad_buttons] = {XINPUT_GAMEPAD_A, XINPUT_GAMEPAD_B, XINPUT_GAMEPAD_X,
			XINPUT_GAMEPAD_Y, XINPUT_GAMEPAD_LEFT_SHOULDER, XINPUT_GAMEPAD_RIGHT_SHOULDER, 0, 0, XINPUT_GAMEPAD_BACK,
			XINPUT_GAMEPAD_START, XINPUT_GAMEPAD_LEFT_THUMB, XINPUT_GAMEPAD_RIGHT_THUMB};
		static constexpr WORD directions[controllers::direction_count] = {XINPUT_GAMEPAD_DPAD_UP, XINPUT_GAMEPAD_DPAD_RIGHT,
			XINPUT_GAMEPAD_DPAD_DOWN, XINPUT_GAMEPAD_DPAD_LEFT};
		std::set<int> down;
		for (int index = 0; index < controllers::gamepad_buttons; ++index)
		{
			if ((state.wButtons & masks[index]) != 0)
			{
				down.insert(index + 1);
			}
		}
		if (state.bLeftTrigger >= trigger_threshold)
		{
			down.insert(7);
		}
		if (state.bRightTrigger >= trigger_threshold)
		{
			down.insert(8);
		}
		for (int index = 0; index < controllers::direction_count; ++index)
		{
			if ((state.wButtons & directions[index]) != 0)
			{
				down.insert(controllers::first_direction + index);
			}
		}
		return down;
	}

	// Asking for a gamepad that is not connected takes long, so this is only done during a search.
	void read_gamepads(const bool search)
	{
		for (DWORD index = 0; index < XUSER_MAX_COUNT; ++index)
		{
			if (!gamepad_connected[index] && !search)
			{
				continue;
			}
			XINPUT_STATE state{};
			const bool connected = XInputGetState(index, &state) == ERROR_SUCCESS;
			const std::set<int> now = connected ? gamepad_state(state.Gamepad) : std::set<int>();
			if (connected == gamepad_connected[index] && now == gamepad_down[index])
			{
				continue;
			}
			const bool initial = !gamepad_connected[index];
			const std::set<int> before = gamepad_down[index];
			gamepad_connected[index] = connected;
			gamepad_down[index] = now;
			publish(controllers::gamepad, before, now, initial);
		}
	}

	void read_all()
	{
		ULONGLONG searched = 0;
		ULONGLONG gamepads_read = 0;
		for (;;)
		{
			const ULONGLONG now = GetTickCount64();
			const bool search = searched == 0 || now - searched >= search_interval;
			if (search)
			{
				search_devices();
				searched = GetTickCount64();
			}
			const bool any_gamepad = std::find(gamepad_connected.begin(), gamepad_connected.end(), true) != gamepad_connected.end();
			if (search || (any_gamepad && now - gamepads_read >= gamepad_interval))
			{
				read_gamepads(search);
				gamepads_read = now;
			}
			std::vector<HANDLE> events = {stop_event};
			for (const auto &device : devices)
			{
				events.push_back(device->event);
			}
			const DWORD result = WaitForMultipleObjects(static_cast<DWORD>(events.size()), events.data(), FALSE,
				static_cast<DWORD>(any_gamepad ? gamepad_interval : search_interval));
			if (result == WAIT_OBJECT_0 || result == WAIT_FAILED)
			{
				break;
			}
			read_devices();
		}
		devices.clear();
	}
}

namespace controllers
{
	void start()
	{
		if (reader.joinable())
		{
			return;
		}
		stop_event = CreateEventW(nullptr, TRUE, FALSE, nullptr);
		if (stop_event)
		{
			reader = std::thread(read_all);
		}
	}

	void stop()
	{
		if (reader.joinable())
		{
			SetEvent(stop_event);
			reader.join();
		}
		if (stop_event)
		{
			CloseHandle(stop_event);
			stop_event = nullptr;
		}
		gamepad_connected.fill(false);
		gamepad_down.fill({});
		shown.clear();
		first_pressed = button();
	}

	bool is_down(const button &wanted)
	{
		const std::lock_guard<std::mutex> lock(shared);
		const auto device = shown.find(wanted.device);
		return device != shown.end() && device->second.down.count(wanted.number) != 0;
	}

	bool is_connected(const unsigned int device)
	{
		const std::lock_guard<std::mutex> lock(shared);
		return shown.count(device) != 0;
	}

	std::wstring name(const unsigned int device)
	{
		const std::lock_guard<std::mutex> lock(shared);
		const auto found = shown.find(device);
		return found == shown.end() ? std::wstring() : found->second.name;
	}

	unsigned int changes()
	{
		return change_count;
	}

	button take_pressed()
	{
		const std::lock_guard<std::mutex> lock(shared);
		const button result = first_pressed;
		first_pressed = button();
		return result;
	}

	void discard_pressed()
	{
		take_pressed();
	}
}
