#include "settings/settings.h"

#include "game/controllers.h"
#include "languages/languages.h"

#include <algorithm>
#include <cstdio>
#include <cwchar>
#include <iterator>
#include <utility>
#include <vector>

namespace
{
	using languages::text;
	using languages::text_id;
	using settings::language;

	const wchar_t *const file_name = L"TruckerToolbox.ini";
	const wchar_t *const section_name = L"Settings";
	// Indexed by hotkey_use.
	const wchar_t *const hotkey_entries[settings::hotkey_count] = {L"Hotkey", L"Hotkey2", L"Hotkey3", L"HotkeyWalking", L"HotkeyStanding",
		L"HotkeyWipersSlower", L"HotkeyWipersFaster"};
	const wchar_t *const wiper_step_entry = L"WiperStep";
	const wchar_t *const language_entry = L"Language";
	const wchar_t *const position_entry = L"Position";
	const wchar_t *const centered_text = L"center";
	const wchar_t *const price_enabled_entry = L"UsePrice";
	const wchar_t *const price_per_liter_entry = L"PricePerLiter";
	const wchar_t *const price_per_kwh_entry = L"PricePerKWh";
	const wchar_t *const time_enabled_entry = L"UseTime";
	const wchar_t *const time_per_liter_entry = L"SecondsPerLiter";
	const wchar_t *const time_per_kwh_entry = L"SecondsPerKWh";
	const wchar_t *const tank_mode_entry = L"TankMode";
	const wchar_t *const time_lapse_entry = L"TimeLapseSpeed";
	const wchar_t *const time_lapse_duration_entry = L"TimeLapseSeconds";
	const wchar_t *const sleep_entry = L"SleepWithTime";
	const wchar_t *const tuning_limits_entry = L"TuningLimits";
	const wchar_t *const trailer_grip_entry = L"TrailerGrip";
	const wchar_t *const trailer_height_entry = L"TrailerHeight";
	const wchar_t *const bus_lowering_entry = L"BusLowering";
	const wchar_t *const tree_distance_entry = L"TreeDistance";
	const wchar_t *const grass_distance_entry = L"GrassDistance";
	const wchar_t *const mirrors_entry = L"MirrorFov";
	const wchar_t *const widget_size_entry = L"MirrorWidgetSize";
	const wchar_t *const widget_position_entry = L"MirrorWidgetPosition";
	const wchar_t *const camera_truck_entry = L"ReversingCameraTruck";
	const wchar_t *const camera_trailer_entry = L"ReversingCameraTrailer";
	const wchar_t *const corners_text = L"corners";
	const wchar_t *const navigation_entry = L"NavigationFov";
	const wchar_t *const zoom_entry = L"NavigationZoom";
	// Indexed by map_element. The colors for the day have no special name.
	const wchar_t *const day_color_entries[settings::map_element_count] = {L"NavigationRoadColor",
		L"NavigationRoadColor2", L"NavigationRouteColor", L"NavigationRouteColor2", L"NavigationArrowColor",
		L"NavigationBackgroundColor", L"NavigationPavedAreaColor", L"NavigationPavedAreaColor2",
		L"NavigationBuildingColor", L"NavigationBuildingColor2",
		L"NavigationGreenAreaColor", L"NavigationGreenAreaColor2"};
	const wchar_t *const night_color_entries[settings::map_element_count] = {L"NavigationNightRoadColor",
		L"NavigationNightRoadColor2", L"NavigationNightRouteColor", L"NavigationNightRouteColor2", L"NavigationNightArrowColor",
		L"NavigationNightBackgroundColor", L"NavigationNightPavedAreaColor", L"NavigationNightPavedAreaColor2",
		L"NavigationNightBuildingColor", L"NavigationNightBuildingColor2",
		L"NavigationNightGreenAreaColor", L"NavigationNightGreenAreaColor2"};
	const wchar_t *const map_preset_entry = L"NavigationColors";
	const wchar_t *const light_range_entry = L"HeadlightRange";
	const wchar_t *const light_brightness_entry = L"HeadlightBrightness";
	const wchar_t *const light_color_entry = L"HeadlightColor";
	const wchar_t *const light_angle_entry = L"HeadlightAngle";
	const wchar_t *const leveling_entry = L"HeadlightLeveling";
	const wchar_t *const daytime_color_entry = L"DaytimeLightColor";
	const wchar_t *const daytime_brightness_entry = L"DaytimeLightBrightness";
	const wchar_t *const ambient_color_entry = L"AmbientLightColor";
	const wchar_t *const ambient_brightness_entry = L"AmbientLightBrightness";
	const wchar_t *const beacon_color_entry = L"BeaconColor";
	const wchar_t *const matrix_entry = L"MatrixHighBeam";
	const wchar_t *const matrix_only_led_entry = L"MatrixHighBeamOnlyLed";
	const wchar_t *const matrix_brightness_entry = L"MatrixHighBeamBrightness";
	const wchar_t *const cornering_entry = L"CorneringLights";
	const wchar_t *const cornering_brightness_entry = L"CorneringLightBrightness";
	const wchar_t *const cornering_width_entry = L"CorneringLightWidth";
	const wchar_t *const cornering_indicators_entry = L"CorneringLightIndicators";
	const wchar_t *const cornering_threshold_entry = L"CorneringLightThreshold";
	const wchar_t *const cornering_reverse_entry = L"CorneringLightReverse";
	const wchar_t *const cornering_always_entry = L"CorneringLightAlwaysOnSpeed";
	const wchar_t *const cornering_speed_entry = L"CorneringLightMaxSpeed";
	const wchar_t *const barriers_entry = L"RoadBarriers";
	const wchar_t *const barrier_color_entry = L"RoadBarrierColor";
	const wchar_t *const map_mode_entry = L"MapMode";
	const wchar_t *const road_blocks_entry = L"RoadBlocks";
	const wchar_t *const toll_gates_entry = L"TollGates";
	// Indexed by reward.
	const wchar_t *const reward_entries[settings::reward_count] = {L"TruckPayout", L"BusPayout", L"TruckXP", L"BusXP"};
	// Indexed by passenger.
	const wchar_t *const passenger_entries[settings::passenger_count] = {L"PassengerGForce", L"PassengerDelay", L"PassengerSpeed",
		L"PassengerOffences", L"PassengerCollisions"};
	const wchar_t *const drunk_passengers_entry = L"DrunkPassengers";
	const wchar_t *const traffic_density_entry = L"TrafficDensity";
	// Indexed by road_event.
	const wchar_t *const event_entries[settings::event_count] = {L"EventAccidents", L"EventRoadworks", L"EventPolice",
		L"EventBarriers", L"EventDebris", L"EventCity", L"EventSky"};

	// All colors of a map based on Google Maps, in the order of map_element. The background for the day is darker than
	// there, because this looks better on the displays in the game. The arrows and the areas that are not
	// discovered do not exist there and have matching colors.
	constexpr settings::map_palette google_day = {{{true, 211, 28, 76}, {true, 209, 14, 84}, {true, 223, 94, 100},
		{true, 223, 70, 100}, {true, 224, 85, 100}, {true, 215, 50, 62}, {true, 213, 38, 70}, {true, 214, 44, 66},
		{true, 216, 52, 48}, {true, 216, 51, 55}, {true, 152, 38, 62}, {true, 165, 36, 58}}};
	constexpr settings::map_palette google_night = {{{true, 215, 46, 48}, {true, 215, 46, 38}, {true, 200, 97, 89},
		{true, 200, 70, 38}, {true, 0, 0, 100}, {true, 215, 56, 25}, {true, 215, 45, 34}, {true, 215, 48, 30},
		{true, 215, 35, 42}, {true, 215, 40, 36}, {true, 191, 93, 35}, {true, 191, 75, 30}}};

	struct widget_entry_names
	{
		const wchar_t *visibility;
		const wchar_t *place;
		const wchar_t *background;
		const wchar_t *brightness;
		const wchar_t *size;
		const wchar_t *style;
		const wchar_t *items;
	};
	const widget_entry_names widget_entries[settings::widget_count] = {
		{L"Widget", L"WidgetPosition", L"WidgetBackground", L"WidgetBrightness", L"WidgetSize", L"WidgetBackgroundStyle",
			L"WidgetItems"},
		{L"Widget2", L"Widget2Position", L"Widget2Background", L"Widget2Brightness", L"Widget2Size", L"Widget2BackgroundStyle",
			L"Widget2Items"},
		{L"Widget3", L"Widget3Position", L"Widget3Background", L"Widget3Brightness", L"Widget3Size", L"Widget3BackgroundStyle",
			L"Widget3Items"},
		{L"Widget4", L"Widget4Position", L"Widget4Background", L"Widget4Brightness", L"Widget4Size", L"Widget4BackgroundStyle",
			L"Widget4Items"},
		{L"Widget5", L"Widget5Position", L"Widget5Background", L"Widget5Brightness", L"Widget5Size", L"Widget5BackgroundStyle",
			L"Widget5Items"},
		{L"Widget6", L"Widget6Position", L"Widget6Background", L"Widget6Brightness", L"Widget6Size", L"Widget6BackgroundStyle",
			L"Widget6Items"}};
	const wchar_t *const navi_visibility_entry = L"NaviWidget";
	const wchar_t *const navi_place_entry = L"NaviWidgetPosition";
	const wchar_t *const navi_view_entry = L"NaviWidgetFov";
	const wchar_t *const navi_format_entry = L"NaviWidgetFormat";
	const wchar_t *const navi_length_entry = L"NaviWidgetLength";
	const wchar_t *const navi_size_entry = L"NaviWidgetSize";
	const wchar_t *const navi_background_entry = L"NaviWidgetBackground";
	// Follows the name of the place.
	const wchar_t *const behind_text = L"_behind";
	// Indexed by widget_visibility.
	const wchar_t *const widget_visibility_names[settings::widget_visibility_count] = {L"off", L"on", L"inside", L"outside"};
	// Indexed by navi_format.
	const wchar_t *const navi_format_names[settings::navi_format_count] = {L"landscape", L"portrait", L"square"};
	// Indexed by navi_length.
	const wchar_t *const navi_length_names[settings::navi_length_count] = {L"short", L"default", L"long"};
	const wchar_t *const continuous_text = L"continuous";
	// Indexed by widget_item.
	const wchar_t *const widget_item_names[settings::widget_item_count] = {L"time", L"real_time", L"rest", L"break", L"speed", L"speed_limit",
		L"engine_speed", L"gear", L"retarder", L"engine_brake", L"cruise_control", L"adaptive_cruise_control", L"lane_assistant",
		L"fuel", L"blinkers", L"lights", L"lamps", L"g_force", L"destination", L"distance", L"driving_time", L"arrival", L"remaining_time",
		L"cargo", L"income", L"satisfaction", L"damage", L"money"};
	// Indexed by widget_place.
	const wchar_t *const widget_place_names[settings::widget_place_count] = {L"top_left", L"top", L"top_right",
		L"bottom_left", L"bottom", L"bottom_right"};
	const wchar_t *const none_text = L"none";
	const wchar_t *const no_damage_entry = L"NoDamage";
	const wchar_t *const no_wear_entry = L"NoWear";
	const wchar_t *const free_text = L"free";
	const wchar_t *const realistic_text = L"realistic";
	const wchar_t *const improved_text = L"improved";
	const wchar_t *const dots_text = L"dots";
	// Until version 1.50.0. The dots are the most similar ones.
	const wchar_t *const removed_markings_text = L"markings";
	const wchar_t *const overlay_text = L"overlay";
	const wchar_t *const open_text = L"open";
	const wchar_t *const default_text = L"default";
	const wchar_t *const fill_text = L"fill";
	const wchar_t *const fill_and_drain_text = L"fill+drain";
	const wchar_t *const on_text = L"on";
	const wchar_t *const off_text = L"off";

	constexpr language all_languages[] = {language::english, language::german, language::french, language::polish,
		language::turkish, language::portuguese, language::spanish, language::italian, language::czech};
	static_assert(ARRAYSIZE(all_languages) == settings::language_count, "a language is missing");
	// Indexed by language, for the settings file.
	constexpr const wchar_t *language_codes[] = {L"en", L"de", L"fr", L"pl", L"tr", L"pt-br", L"es", L"it", L"cs"};
	static_assert(ARRAYSIZE(language_codes) == settings::language_count, "a language is missing");

	struct named_value
	{
		unsigned int value;
		text_id name;
		// In the settings file. It must not change, or saved hotkeys are lost.
		const wchar_t *file_name;
	};

	constexpr named_value modifier_names[] = {
		{settings::modifier_control, text_id::key_ctrl, L"Ctrl"},
		{settings::modifier_shift, text_id::key_shift, L"Shift"},
		{settings::modifier_alt, text_id::key_alt, L"Alt"}};

	constexpr named_value key_names[] = {
		{VK_INSERT, text_id::key_insert, L"Insert"},
		{VK_DELETE, text_id::key_delete, L"Delete"},
		{VK_HOME, text_id::key_home, L"Home"},
		{VK_END, text_id::key_end, L"End"},
		{VK_PRIOR, text_id::key_pageup, L"PageUp"},
		{VK_NEXT, text_id::key_pagedown, L"PageDown"},
		{VK_LEFT, text_id::key_left, L"Left"},
		{VK_RIGHT, text_id::key_right, L"Right"},
		{VK_UP, text_id::key_up, L"Up"},
		{VK_DOWN, text_id::key_down, L"Down"},
		{VK_PAUSE, text_id::key_pause, L"Pause"},
		{VK_SCROLL, text_id::key_scrolllock, L"ScrollLock"},
		{VK_SPACE, text_id::key_space, L"Space"},
		{VK_BACK, text_id::key_backspace, L"Backspace"},
		{VK_ADD, text_id::key_numplus, L"NumPlus"},
		{VK_SUBTRACT, text_id::key_numminus, L"NumMinus"},
		{VK_MULTIPLY, text_id::key_nummultiply, L"NumMultiply"},
		{VK_DIVIDE, text_id::key_numdivide, L"NumDivide"},
		{VK_DECIMAL, text_id::key_numdecimal, L"NumDecimal"}};

	bool is_function_key(const int key)
	{
		return key >= VK_F1 && key <= VK_F24;
	}

	bool is_letter_or_digit(const int key)
	{
		return (key >= L'A' && key <= L'Z') || (key >= L'0' && key <= L'9');
	}

	bool is_numpad_digit(const int key)
	{
		return key >= VK_NUMPAD0 && key <= VK_NUMPAD9;
	}

	// Punctuation and umlauts. Their characters depend on the keyboard layout.
	bool is_layout_key(const int key)
	{
		return (key >= VK_OEM_1 && key <= VK_OEM_3) || (key >= VK_OEM_4 && key <= VK_OEM_8) || key == VK_OEM_102;
	}

	const named_value *find_key_name(const int key)
	{
		for (const named_value &item : key_names)
		{
			if (item.value == static_cast<unsigned int>(key))
			{
				return &item;
			}
		}
		return nullptr;
	}

	const wchar_t *const gamepad_text = L"Gamepad";

	std::wstring key_text(const int key, const language text_language)
	{
		if (const named_value *const item = find_key_name(key))
		{
			return text(item->name, text_language);
		}
		if (is_function_key(key))
		{
			return L"F" + std::to_wstring(key - VK_F1 + 1);
		}
		if (is_numpad_digit(key))
		{
			return text(text_id::key_number_pad, text_language) + std::to_wstring(key - VK_NUMPAD0);
		}
		if (is_letter_or_digit(key))
		{
			return std::wstring(1, static_cast<wchar_t>(key));
		}
		wchar_t code[8]{};
		swprintf_s(code, L"0x%02X", key);
		return code;
	}

	// The name in the settings file.
	std::wstring key_file_text(const int key)
	{
		const named_value *const item = find_key_name(key);
		return item ? item->file_name : is_numpad_digit(key) ? L"Num" + std::to_wstring(key - VK_NUMPAD0)
			: key_text(key, language::english);
	}

	bool is_same_text(const std::wstring &first, const std::wstring &second)
	{
		return CompareStringOrdinal(first.c_str(), -1, second.c_str(), -1, TRUE) == CSTR_EQUAL;
	}

	// The settings file can also contain the names that the menu shows.
	bool is_name(const std::wstring &name, const named_value &item)
	{
		return is_same_text(name, item.file_name)
			|| std::any_of(std::begin(all_languages), std::end(all_languages), [&](const language text_language)
			{
				return is_same_text(name, text(item.name, text_language));
			});
	}

	bool is_key(const std::wstring &name, const int key)
	{
		return is_same_text(name, key_file_text(key))
			|| std::any_of(std::begin(all_languages), std::end(all_languages), [&](const language text_language)
			{
				return is_same_text(name, key_text(key, text_language));
			});
	}

	bool is_supported_key(const int key)
	{
		return is_function_key(key) || is_letter_or_digit(key) || is_numpad_digit(key) || is_layout_key(key)
			|| find_key_name(key);
	}

	std::wstring trim(const std::wstring &text)
	{
		const size_t first = text.find_first_not_of(L" \t");
		if (first == std::wstring::npos)
		{
			return {};
		}
		return text.substr(first, text.find_last_not_of(L" \t") - first + 1);
	}

	// Reads a button such as "Gamepad A" or "046D:C24F Button 5".
	bool parse_button(const std::wstring &text, settings::hotkey &result)
	{
		const size_t space = text.find(L' ');
		if (space == std::wstring::npos)
		{
			return false;
		}
		const std::wstring device_name = text.substr(0, space);
		settings::hotkey parsed;
		if (is_same_text(device_name, gamepad_text))
		{
			parsed.device = controllers::gamepad;
		}
		else
		{
			const std::wstring digits = L"0123456789ABCDEFabcdef";
			if (device_name.size() != 9 || device_name[4] != L':'
				|| device_name.find_first_not_of(digits + L":") != std::wstring::npos
				|| device_name.find(L':', 5) != std::wstring::npos || device_name.find(L':') != 4)
			{
				return false;
			}
			parsed.device = std::wcstoul(device_name.substr(0, 4).c_str(), nullptr, 16) << 16
				| std::wcstoul(device_name.substr(5).c_str(), nullptr, 16);
			if (parsed.device <= controllers::gamepad)
			{
				return false;
			}
		}
		const std::wstring name = trim(text.substr(space));
		const bool gamepad = parsed.device == controllers::gamepad;
		const auto find = [&](const int first, const int count)
		{
			for (int number = first; number < first + count && parsed.key == 0; ++number)
			{
				const settings::hotkey candidate{0, number, parsed.device};
				parsed.key = is_same_text(name, settings::button_text(candidate, language::english)) ? number : 0;
			}
		};
		find(1, gamepad ? controllers::gamepad_buttons : controllers::highest_button);
		find(controllers::first_direction, controllers::direction_count * (gamepad ? 1 : controllers::highest_pad));
		if (parsed.key == 0)
		{
			return false;
		}
		result = parsed;
		return true;
	}

	// Reads a combination such as Ctrl+Shift+F8.
	bool parse_hotkey(const std::wstring &text, settings::hotkey &result)
	{
		if (is_same_text(text, none_text))
		{
			result = settings::hotkey();
			return true;
		}
		if (parse_button(text, result))
		{
			return true;
		}
		settings::hotkey parsed;
		size_t start = 0;
		for (size_t end = text.find(L'+'); end != std::wstring::npos; end = text.find(L'+', start))
		{
			const std::wstring name = trim(text.substr(start, end - start));
			unsigned int modifier = 0;
			for (const named_value &item : modifier_names)
			{
				modifier |= is_name(name, item) ? item.value : 0;
			}
			if (modifier == 0)
			{
				return false;
			}
			parsed.modifiers |= modifier;
			start = end + 1;
		}

		const std::wstring name = trim(text.substr(start));
		for (int key = 1; key < 0xFF && parsed.key == 0; ++key)
		{
			if (is_supported_key(key) && is_key(name, key))
			{
				parsed.key = key;
			}
		}
		if (settings::check_hotkey(parsed) != settings::hotkey_check::valid)
		{
			return false;
		}
		result = parsed;
		return true;
	}

	// Returns an empty path if the folder of the DLL cannot be determined.
	std::wstring file_path()
	{
		HMODULE module = nullptr;
		if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
				reinterpret_cast<const wchar_t *>(&file_path), &module))
		{
			return {};
		}
		std::wstring path(32768, L'\0');
		const DWORD length = GetModuleFileNameW(module, &path[0], static_cast<DWORD>(path.size()));
		if (length == 0 || length >= path.size())
		{
			return {};
		}
		path.resize(length);
		return path.substr(0, path.find_last_of(L"\\/") + 1) + file_name;
	}

	bool write_file(const std::wstring &path, const std::string &content)
	{
		const HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL,
			nullptr);
		if (file == INVALID_HANDLE_VALUE)
		{
			return false;
		}
		DWORD written = 0;
		const bool success = WriteFile(file, content.data(), static_cast<DWORD>(content.size()), &written, nullptr)
			&& written == content.size();
		CloseHandle(file);
		return success;
	}

	std::wstring read_entry(const std::wstring &path, const wchar_t *const entry)
	{
		// The list of the widget is the longest value.
		wchar_t text[512]{};
		GetPrivateProfileStringW(section_name, entry, L"", text, ARRAYSIZE(text), path.c_str());
		return trim(text);
	}

	// The names of all entries in the file.
	std::vector<std::wstring> entry_names(const std::wstring &path)
	{
		std::vector<wchar_t> text(8192);
		DWORD length = 0;
		// The names are cut off if the buffer is too small, which is reported as its size minus two.
		while ((length = GetPrivateProfileStringW(section_name, nullptr, L"", text.data(),
			static_cast<DWORD>(text.size()), path.c_str())) >= text.size() - 2)
		{
			text.resize(text.size() * 2);
		}
		// Each name ends with a null character.
		std::vector<std::wstring> result;
		for (size_t start = 0; start < length; start += result.back().size() + 1)
		{
			result.emplace_back(text.data() + start);
		}
		return result;
	}

	const wchar_t *language_code(const language value)
	{
		return language_codes[static_cast<int>(value)];
	}

	bool parse_language(const std::wstring &text, language &result)
	{
		for (const language value : all_languages)
		{
			if (is_same_text(text, language_code(value)))
			{
				result = value;
				return true;
			}
		}
		return false;
	}

	std::wstring position_text(const settings::position &value)
	{
		return value.centered ? centered_text : std::to_wstring(value.left) + L"," + std::to_wstring(value.top);
	}

	bool parse_position(const std::wstring &text, settings::position &result)
	{
		if (is_same_text(text, centered_text))
		{
			result = settings::position();
			return true;
		}
		// Five digits are enough for all monitors.
		settings::position parsed;
		parsed.centered = false;
		int length = 0;
		if (swscanf_s(text.c_str(), L"%5d ,%5d%n", &parsed.left, &parsed.top, &length) != 2
			|| static_cast<size_t>(length) != text.size() || parsed.left < 0 || parsed.top < 0)
		{
			return false;
		}
		result = parsed;
		return true;
	}

	const wchar_t *switch_text(const bool value)
	{
		return value ? on_text : off_text;
	}

	const wchar_t *tank_mode_text(const bool drain_enabled)
	{
		return drain_enabled ? fill_and_drain_text : fill_text;
	}

	bool parse_choice(const std::wstring &text, const wchar_t *const false_text, const wchar_t *const true_text,
		bool &result)
	{
		if (!is_same_text(text, true_text) && !is_same_text(text, false_text))
		{
			return false;
		}
		result = is_same_text(text, true_text);
		return true;
	}

	bool parse_switch(const std::wstring &text, bool &result)
	{
		return parse_choice(text, off_text, on_text, result);
	}

	bool parse_tank_mode(const std::wstring &text, bool &result)
	{
		return parse_choice(text, fill_text, fill_and_drain_text, result);
	}

	bool parse_tuning_limits(const std::wstring &text, bool &result)
	{
		return parse_choice(text, free_text, realistic_text, result);
	}

	const wchar_t *speed_text(const settings::time_lapse_speed speed)
	{
		return speed == settings::time_lapse_speed::off ? off_text
			: speed == settings::time_lapse_speed::slow ? L"slow"
			: speed == settings::time_lapse_speed::medium ? L"medium" : L"fast";
	}

	bool parse_speed(const std::wstring &text, settings::time_lapse_speed &result)
	{
		using settings::time_lapse_speed;
		for (const time_lapse_speed speed :
			{time_lapse_speed::off, time_lapse_speed::slow, time_lapse_speed::medium, time_lapse_speed::fast})
		{
			if (is_same_text(text, speed_text(speed)))
			{
				result = speed;
				return true;
			}
		}
		return false;
	}

	bool parse_mirrors(const std::wstring &text, bool &result)
	{
		return parse_choice(text, default_text, realistic_text, result);
	}

	std::wstring widget_size_text(const int size)
	{
		return size == settings::standard_widget_size ? default_text : std::to_wstring(size) + L"%";
	}

	bool parse_widget_size(const std::wstring &text, int &result)
	{
		for (int size = settings::lowest_widget_size; size <= settings::highest_widget_size; size += settings::widget_size_step)
		{
			if (is_same_text(text, widget_size_text(size)))
			{
				result = size;
				return true;
			}
		}
		return false;
	}

	bool parse_widget_position(const std::wstring &text, bool &result)
	{
		return parse_choice(text, default_text, corners_text, result);
	}

	bool parse_navigation(const std::wstring &text, bool &result)
	{
		return parse_choice(text, default_text, improved_text, result);
	}

	bool parse_barriers(const std::wstring &text, bool &result)
	{
		return parse_choice(text, default_text, dots_text, result);
	}

	bool parse_map_mode(const std::wstring &text, bool &result)
	{
		return parse_choice(text, default_text, overlay_text, result);
	}

	// For everything that blocks the way of the vehicle.
	bool parse_barrier(const std::wstring &text, bool &result)
	{
		return parse_choice(text, default_text, open_text, result);
	}

	std::wstring distance_text(const int factor)
	{
		return factor == 1 ? default_text : std::to_wstring(factor) + L"x";
	}

	bool parse_distance(const std::wstring &text, int &result)
	{
		for (const int factor : settings::distance_factors)
		{
			if (is_same_text(text, distance_text(factor)))
			{
				result = factor;
				return true;
			}
		}
		return false;
	}

	std::wstring light_factor_text(const int factor)
	{
		return factor == 10 ? default_text
			: std::to_wstring(factor / 10) + (factor % 10 == 0 ? L"" : L"." + std::to_wstring(factor % 10)) + L"x";
	}

	// The factors are tenths.
	bool parse_factor(const std::wstring &text, const int lowest, const int highest, const int step, int &result)
	{
		for (int factor = lowest; factor <= highest; factor += step)
		{
			if (is_same_text(text, light_factor_text(factor)))
			{
				result = factor;
				return true;
			}
		}
		return false;
	}

	bool parse_reward(const std::wstring &text, int &result)
	{
		return parse_factor(text, settings::lowest_reward, settings::highest_reward, 1, result);
	}

	bool parse_traffic(const std::wstring &text, int &result)
	{
		return parse_factor(text, 0, settings::highest_traffic, 1, result);
	}

	bool parse_event(const std::wstring &text, int &result)
	{
		return parse_factor(text, 0, settings::highest_event, 1, result);
	}

	// In hundredths, without zeros at the end.
	std::wstring passenger_text(const int factor)
	{
		if (factor == settings::standard_passenger)
		{
			return default_text;
		}
		std::wstring text = std::to_wstring(factor / 100);
		if (factor % 100 != 0)
		{
			text += L"." + std::to_wstring(factor / 10 % 10) + (factor % 10 != 0 ? std::to_wstring(factor % 10) : L"");
		}
		return text + L"x";
	}

	bool parse_passenger(const std::wstring &text, int &result)
	{
		for (int factor = 0; factor <= settings::highest_passenger; factor += settings::passenger_step)
		{
			if (is_same_text(text, passenger_text(factor)))
			{
				result = factor;
				return true;
			}
		}
		return false;
	}

	bool parse_light_factor(const std::wstring &text, int &result)
	{
		for (const int factor : settings::light_factors)
		{
			if (is_same_text(text, light_factor_text(factor)))
			{
				result = factor;
				return true;
			}
		}
		return false;
	}

	const wchar_t *light_color_text(const settings::light_color color)
	{
		return color == settings::light_color::standard ? default_text
			: color == settings::light_color::halogen ? L"halogen"
			: color == settings::light_color::xenon ? L"xenon" : L"led";
	}

	bool parse_light_color(const std::wstring &text, settings::light_color &result)
	{
		for (int index = 0; index < settings::light_color_count; ++index)
		{
			const auto color = static_cast<settings::light_color>(index);
			if (is_same_text(text, light_color_text(color)))
			{
				result = color;
				return true;
			}
		}
		return false;
	}

	const wchar_t *light_angle_text(const settings::light_angle angle)
	{
		return angle == settings::light_angle::standard ? default_text
			: angle == settings::light_angle::wide ? L"wide" : L"extra-wide";
	}

	bool parse_light_angle(const std::wstring &text, settings::light_angle &result)
	{
		for (int index = 0; index < settings::light_angle_count; ++index)
		{
			const auto angle = static_cast<settings::light_angle>(index);
			if (is_same_text(text, light_angle_text(angle)))
			{
				result = angle;
				return true;
			}
		}
		return false;
	}

	std::wstring tint_text(const settings::light_tint &tint)
	{
		return tint.custom ? std::to_wstring(tint.hue) + L"," + std::to_wstring(tint.saturation) : default_text;
	}

	bool parse_tint(const std::wstring &text, settings::light_tint &result)
	{
		if (is_same_text(text, default_text))
		{
			result = settings::light_tint();
			return true;
		}
		settings::light_tint parsed;
		parsed.custom = true;
		int length = 0;
		if (swscanf_s(text.c_str(), L"%3d ,%3d%n", &parsed.hue, &parsed.saturation, &length) != 2
			|| static_cast<size_t>(length) != text.size() || parsed.hue < 0 || parsed.hue > settings::highest_hue
			|| parsed.saturation < 0 || parsed.saturation > settings::highest_saturation)
		{
			return false;
		}
		result = parsed;
		return true;
	}

	std::wstring map_color_text(const settings::map_color &color)
	{
		return color.custom ? std::to_wstring(color.hue) + L"," + std::to_wstring(color.saturation) + L","
			+ std::to_wstring(color.brightness) : default_text;
	}

	bool parse_map_color(const std::wstring &text, settings::map_color &result)
	{
		if (is_same_text(text, default_text))
		{
			result = settings::map_color();
			return true;
		}
		settings::map_color parsed;
		parsed.custom = true;
		int length = 0;
		if (swscanf_s(text.c_str(), L"%3d ,%3d ,%3d%n", &parsed.hue, &parsed.saturation, &parsed.brightness, &length) != 3
			|| static_cast<size_t>(length) != text.size() || parsed.hue < 0 || parsed.hue > settings::highest_hue
			|| parsed.saturation < 0 || parsed.saturation > settings::highest_saturation
			|| parsed.brightness < 0 || parsed.brightness > settings::highest_map_brightness)
		{
			return false;
		}
		result = parsed;
		return true;
	}

	const wchar_t *map_preset_text(const settings::map_preset preset)
	{
		return preset == settings::map_preset::game ? default_text
			: preset == settings::map_preset::maps ? L"maps" : L"custom";
	}

	bool parse_map_preset(const std::wstring &text, settings::map_preset &result)
	{
		for (int index = 0; index < settings::map_preset_count; ++index)
		{
			const auto preset = static_cast<settings::map_preset>(index);
			if (is_same_text(text, map_preset_text(preset)))
			{
				result = preset;
				return true;
			}
		}
		return false;
	}

	// Up to version 1.61.0 the file only contained the used colors, also the ones of a preset.
	void find_map_preset(settings::values &result)
	{
		const settings::map_palette game;
		if (result.day_map_colors == google_day && result.night_map_colors == google_night)
		{
			result.map_colors_preset = settings::map_preset::maps;
			result.day_map_colors = result.night_map_colors = game;
		}
		else
		{
			result.map_colors_preset = result.day_map_colors == game && result.night_map_colors == game
				? settings::map_preset::game : settings::map_preset::custom;
		}
	}

	// Up to version 1.30.0 the file only contained the hue of the arrows on the route, which had the
	// saturation and the brightness of the route.
	bool parse_arrow_hue(const std::wstring &text, const settings::map_color &route, settings::map_color &result)
	{
		if (text.empty() || text.size() > 3 || !std::all_of(text.begin(), text.end(), [](const wchar_t character)
			{
				return character >= L'0' && character <= L'9';
			}))
		{
			return false;
		}
		settings::map_color parsed;
		parsed.custom = true;
		parsed.hue = std::stoi(text);
		// The values of the route in the game.
		parsed.saturation = !route.custom ? 95 : route.saturation > 0 ? route.saturation : settings::highest_saturation;
		parsed.brightness = !route.custom ? 87 : route.brightness;
		if (parsed.hue > settings::highest_hue)
		{
			return false;
		}
		result = parsed;
		return true;
	}

	const wchar_t *drunk_level_text(const settings::drunk_level level)
	{
		return level == settings::drunk_level::off ? off_text
			: level == settings::drunk_level::medium ? L"medium" : L"strong";
	}

	bool parse_drunk_level(const std::wstring &text, settings::drunk_level &result)
	{
		for (int index = 0; index < settings::drunk_level_count; ++index)
		{
			const auto level = static_cast<settings::drunk_level>(index);
			if (is_same_text(text, drunk_level_text(level)))
			{
				result = level;
				return true;
			}
		}
		return false;
	}

	bool parse_widget_visibility(const std::wstring &text, settings::widget_visibility &result)
	{
		for (int index = 0; index < settings::widget_visibility_count; ++index)
		{
			if (is_same_text(text, widget_visibility_names[index]))
			{
				result = static_cast<settings::widget_visibility>(index);
				return true;
			}
		}
		return false;
	}

	const wchar_t *daytime_brightness_text(const settings::daytime_brightness brightness)
	{
		return brightness == settings::daytime_brightness::standard ? default_text
			: brightness == settings::daytime_brightness::off ? off_text
			: brightness == settings::daytime_brightness::dimmed ? L"dimmed" : L"full";
	}

	bool parse_daytime_brightness(const std::wstring &text, settings::daytime_brightness &result)
	{
		for (int index = 0; index < settings::daytime_brightness_count; ++index)
		{
			const auto brightness = static_cast<settings::daytime_brightness>(index);
			if (is_same_text(text, daytime_brightness_text(brightness)))
			{
				result = brightness;
				return true;
			}
		}
		return false;
	}

	const wchar_t *ambient_brightness_text(const settings::ambient_brightness brightness)
	{
		return brightness == settings::ambient_brightness::standard ? default_text
			: brightness == settings::ambient_brightness::off ? off_text
			: brightness == settings::ambient_brightness::dimmed ? L"dimmed" : L"bright";
	}

	bool parse_ambient_brightness(const std::wstring &text, settings::ambient_brightness &result)
	{
		for (int index = 0; index < settings::ambient_brightness_count; ++index)
		{
			const auto brightness = static_cast<settings::ambient_brightness>(index);
			if (is_same_text(text, ambient_brightness_text(brightness)))
			{
				result = brightness;
				return true;
			}
		}
		return false;
	}

	std::wstring widget_position_text(const settings::widget_position &position)
	{
		return position.place != settings::widget_place::free ? widget_place_names[static_cast<int>(position.place)]
			: std::to_wstring(position.x) + L"," + std::to_wstring(position.y);
	}

	bool parse_widget_place(const std::wstring &text, settings::widget_position &result)
	{
		settings::widget_position parsed;
		for (int place = 0; place < settings::widget_place_count; ++place)
		{
			if (is_same_text(text, widget_place_names[place]))
			{
				parsed.place = static_cast<settings::widget_place>(place);
				result = parsed;
				return true;
			}
		}
		parsed.place = settings::widget_place::free;
		int length = 0;
		if (swscanf_s(text.c_str(), L"%5d ,%5d%n", &parsed.x, &parsed.y, &length) != 2
			|| static_cast<size_t>(length) != text.size() || parsed.x < 0 || parsed.x > settings::highest_widget_position
			|| parsed.y < 0 || parsed.y > settings::highest_widget_position)
		{
			return false;
		}
		result = parsed;
		return true;
	}

	std::wstring percent_text(const int percent)
	{
		return std::to_wstring(percent) + L"%";
	}

	bool parse_percent(const std::wstring &text, const int lowest, const int highest, const int step, int &result)
	{
		for (int percent = lowest; percent <= highest; percent += step)
		{
			if (is_same_text(text, percent_text(percent)))
			{
				result = percent;
				return true;
			}
		}
		return false;
	}

	bool parse_cornering_brightness(const std::wstring &text, int &result)
	{
		return parse_percent(text, settings::lowest_cornering_brightness, settings::highest_cornering_brightness,
			settings::cornering_brightness_step, result);
	}

	bool parse_steering_threshold(const std::wstring &text, int &result)
	{
		return parse_percent(text, settings::lowest_steering_threshold, settings::highest_steering_threshold,
			settings::steering_threshold_step, result);
	}

	bool parse_step(const std::wstring &text, const int lowest, const int highest, const int step, int &result)
	{
		for (int value = lowest; value <= highest; value += step)
		{
			if (is_same_text(text, std::to_wstring(value)))
			{
				result = value;
				return true;
			}
		}
		return false;
	}

	bool parse_cornering_width(const std::wstring &text, int &result)
	{
		return parse_step(text, settings::lowest_cornering_width, settings::highest_cornering_width,
			settings::cornering_width_step, result);
	}

	bool parse_always_speed(const std::wstring &text, int &result)
	{
		return parse_step(text, settings::lowest_always_speed, settings::highest_always_speed, settings::always_speed_step, result);
	}

	bool parse_cornering_speed(const std::wstring &text, int &result)
	{
		return parse_step(text, settings::lowest_cornering_speed, settings::highest_cornering_speed,
			settings::cornering_speed_step, result);
	}

	bool parse_widget_background(const std::wstring &text, int &result)
	{
		return parse_percent(text, 0, settings::highest_widget_background, settings::widget_background_step, result);
	}

	bool parse_widget_brightness(const std::wstring &text, int &result)
	{
		return parse_percent(text, settings::lowest_widget_brightness, settings::highest_widget_brightness,
			settings::widget_brightness_step, result);
	}

	std::wstring navi_position_text(const settings::widget_position &position)
	{
		return widget_position_text(position) + (position.place != settings::widget_place::free && position.behind ? behind_text : L"");
	}

	bool parse_navi_place(const std::wstring &text, settings::widget_position &result)
	{
		for (int place = 0; place < settings::widget_place_count; ++place)
		{
			if (is_same_text(text, std::wstring(widget_place_names[place]) + behind_text))
			{
				result = settings::widget_position();
				result.place = static_cast<settings::widget_place>(place);
				result.behind = true;
				return true;
			}
		}
		return parse_widget_place(text, result);
	}

	bool parse_navi_format(const std::wstring &text, settings::navi_format &result)
	{
		for (int format = 0; format < settings::navi_format_count; ++format)
		{
			if (is_same_text(text, navi_format_names[format]))
			{
				result = static_cast<settings::navi_format>(format);
				return true;
			}
		}
		return false;
	}

	bool parse_navi_length(const std::wstring &text, settings::navi_length &result)
	{
		for (int length = 0; length < settings::navi_length_count; ++length)
		{
			if (is_same_text(text, navi_length_names[length]))
			{
				result = static_cast<settings::navi_length>(length);
				return true;
			}
		}
		return false;
	}

	bool parse_hud_size(const std::wstring &text, int &result)
	{
		return parse_percent(text, settings::lowest_hud_size, settings::highest_hud_size, settings::hud_size_step, result);
	}

	bool parse_widget_style(const std::wstring &text, bool &result)
	{
		return parse_choice(text, default_text, continuous_text, result);
	}

	std::wstring widget_items_text(const settings::widget_items &items)
	{
		std::wstring text;
		for (int index = 0; index < items.count; ++index)
		{
			text += (index > 0 ? L"," : L"") + std::wstring(widget_item_names[static_cast<int>(items.items[index])]);
		}
		return items.count > 0 ? text : none_text;
	}

	bool parse_widget_items(const std::wstring &text, settings::widget_items &result)
	{
		settings::widget_items parsed;
		if (!is_same_text(text, none_text))
		{
			for (size_t start = 0; start <= text.size();)
			{
				const size_t end = (std::min)(text.find(L',', start), text.size());
				const std::wstring name = trim(text.substr(start, end - start));
				const auto found = std::find_if(std::begin(widget_item_names), std::end(widget_item_names),
					[&name](const wchar_t *const item) { return is_same_text(name, item); });
				const auto item = static_cast<settings::widget_item>(found - std::begin(widget_item_names));
				if (found == std::end(widget_item_names) || parsed.contains(item))
				{
					return false;
				}
				parsed.place(item, parsed.count);
				start = end + 1;
			}
		}
		result = parsed;
		return true;
	}

	// The value is stored without its decimal point, for example 180 for 1.80.
	std::wstring decimal_text(const int value, const int decimals)
	{
		std::wstring text = std::to_wstring(value);
		const size_t length = static_cast<size_t>(decimals) + 1;
		if (text.size() < length)
		{
			text.insert(0, length - text.size(), L'0');
		}
		return text.insert(text.size() - decimals, 1, L'.');
	}

	// Accepts a point or a comma, and fewer decimals than expected.
	bool parse_decimal(const std::wstring &text, const int decimals, int &result)
	{
		int value = 0;
		int digits = 0;
		// Number of digits after the point, or -1 before it.
		int fraction = -1;
		for (const wchar_t character : text)
		{
			if ((character == L'.' || character == L',') && fraction < 0 && digits > 0)
			{
				fraction = 0;
				continue;
			}
			if (character < L'0' || character > L'9' || ++digits > 6 || (fraction >= 0 && ++fraction > decimals))
			{
				return false;
			}
			value = value * 10 + (character - L'0');
		}
		for (int index = fraction < 0 ? 0 : fraction; index < decimals; ++index)
		{
			value *= 10;
		}
		if (digits == 0)
		{
			return false;
		}
		result = value;
		return true;
	}

	bool parse_wiper_step(const std::wstring &text, int &result)
	{
		int step = 0;
		if (!parse_decimal(text, 1, step) || step < settings::lowest_wiper_step || step > settings::highest_wiper_step)
		{
			return false;
		}
		result = step;
		return true;
	}

	bool parse_price(const std::wstring &text, int &result)
	{
		int price = 0;
		if (!parse_decimal(text, 2, price) || !settings::is_valid_price(price))
		{
			return false;
		}
		result = price;
		return true;
	}

	bool parse_time(const std::wstring &text, int &result)
	{
		int time = 0;
		if (!parse_decimal(text, 1, time) || !settings::is_valid_time(time))
		{
			return false;
		}
		result = time;
		return true;
	}

	std::wstring zoom_text(const int distance)
	{
		return distance == 0 ? default_text : std::to_wstring(distance);
	}

	bool parse_zoom(const std::wstring &text, int &result)
	{
		int distance = 0;
		if (!is_same_text(text, default_text) && (!parse_decimal(text, 0, distance)
				|| distance < settings::lowest_zoom || distance > settings::highest_zoom))
		{
			return false;
		}
		result = distance;
		return true;
	}

	bool parse_lapse_duration(const std::wstring &text, int &result)
	{
		int duration = 0;
		if (!parse_decimal(text, 0, duration) || !settings::is_valid_lapse_duration(duration))
		{
			return false;
		}
		result = duration;
		return true;
	}

	std::wstring hotkey_entry_text(const settings::hotkey &combination)
	{
		if (!combination.is_assigned())
		{
			return none_text;
		}
		if (combination.device != 0)
		{
			return settings::hotkey_text(combination, language::english);
		}
		std::wstring result;
		for (const named_value &item : modifier_names)
		{
			if (combination.modifiers & item.value)
			{
				result += item.file_name;
				result += L'+';
			}
		}
		return result + key_file_text(combination.key);
	}

	// All entries of the file in their order.
	std::vector<std::pair<const wchar_t *, std::wstring>> file_entries(const settings::values &values)
	{
		const settings::refuel_options &refuel = values.refuel;
		std::vector<std::pair<const wchar_t *, std::wstring>> result = {
			{hotkey_entries[0], hotkey_entry_text(values.hotkeys.items[0])},
			{language_entry, language_code(values.menu_language)},
			{position_entry, position_text(values.menu_position)},
			{price_enabled_entry, switch_text(refuel.price_enabled)},
			{price_per_liter_entry, decimal_text(refuel.price_per_liter, 2)},
			{price_per_kwh_entry, decimal_text(refuel.price_per_kwh, 2)},
			{time_enabled_entry, switch_text(refuel.time_enabled)},
			{time_per_liter_entry, decimal_text(refuel.time_per_liter, 1)},
			{time_per_kwh_entry, decimal_text(refuel.time_per_kwh, 1)},
			{tank_mode_entry, tank_mode_text(refuel.drain_enabled)},
			{time_lapse_entry, speed_text(values.time_lapse)},
			{time_lapse_duration_entry, std::to_wstring(values.time_lapse_duration)},
			{sleep_entry, switch_text(values.sleep)},
			{tuning_limits_entry, values.realistic_tuning ? realistic_text : free_text},
			{trailer_grip_entry, switch_text(values.trailer_grip)},
			{trailer_height_entry, switch_text(values.trailer_height)},
			{bus_lowering_entry, switch_text(values.bus_lowering)},
			{tree_distance_entry, distance_text(values.tree_distance)},
			{grass_distance_entry, distance_text(values.grass_distance)},
			{mirrors_entry, values.realistic_mirrors ? realistic_text : default_text},
			{widget_size_entry, widget_size_text(values.mirror_widget_size)},
			{widget_position_entry, values.mirror_widgets_in_corners ? corners_text : default_text},
			{camera_truck_entry, switch_text(values.reversing_camera_truck)},
			{camera_trailer_entry, switch_text(values.reversing_camera_trailer)},
			{navigation_entry, values.improved_navigation ? improved_text : default_text},
			{zoom_entry, zoom_text(values.navigation_zoom)}};
		for (int index = 1; index < settings::hotkey_count; ++index)
		{
			result.emplace_back(hotkey_entries[index], hotkey_entry_text(values.hotkeys.items[index]));
		}
		result.emplace_back(wiper_step_entry, decimal_text(values.wiper_step, 1));
		result.emplace_back(map_preset_entry, map_preset_text(values.map_colors_preset));
		for (const bool night : {false, true})
		{
			for (int index = 0; index < settings::map_element_count; ++index)
			{
				result.emplace_back((night ? night_color_entries : day_color_entries)[index],
					map_color_text((night ? values.night_map_colors : values.day_map_colors).colors[index]));
			}
		}
		result.insert(result.end(), {
			{light_range_entry, light_factor_text(values.light_range)},
			{light_brightness_entry, light_factor_text(values.light_brightness)},
			{light_color_entry, light_color_text(values.headlight_color)},
			{light_angle_entry, light_angle_text(values.headlight_angle)},
			{leveling_entry, switch_text(values.headlight_leveling)},
			{daytime_color_entry, tint_text(values.daytime_color)},
			{daytime_brightness_entry, daytime_brightness_text(values.daytime_light_brightness)},
			{ambient_color_entry, tint_text(values.ambient_color)},
			{ambient_brightness_entry, ambient_brightness_text(values.ambient_light_brightness)},
			{beacon_color_entry, tint_text(values.beacon_color)},
			{matrix_entry, switch_text(values.matrix_high_beam.enabled)},
			{matrix_only_led_entry, switch_text(values.matrix_high_beam.only_led)},
			{matrix_brightness_entry, light_factor_text(values.matrix_high_beam.brightness)},
			{cornering_entry, switch_text(values.cornering_lights.enabled)},
			{cornering_brightness_entry, percent_text(values.cornering_lights.brightness)},
			{cornering_width_entry, std::to_wstring(values.cornering_lights.width)},
			{cornering_indicators_entry, switch_text(values.cornering_lights.indicators)},
			{cornering_threshold_entry, percent_text(values.cornering_lights.steering_threshold)},
			{cornering_reverse_entry, switch_text(values.cornering_lights.reverse)},
			{cornering_always_entry, std::to_wstring(values.cornering_lights.always_speed)},
			{cornering_speed_entry, std::to_wstring(values.cornering_lights.speed_limit)},
			{barriers_entry, values.barrier_dots ? dots_text : default_text},
			{barrier_color_entry, map_color_text(values.barrier_color)},
			{map_mode_entry, values.map_overlay ? overlay_text : default_text},
			{road_blocks_entry, values.open_road_blocks ? open_text : default_text},
			{toll_gates_entry, values.open_toll_gates ? open_text : default_text},
			{reward_entries[0], light_factor_text(values.rewards[0])},
			{reward_entries[1], light_factor_text(values.rewards[1])},
			{reward_entries[2], light_factor_text(values.rewards[2])},
			{reward_entries[3], light_factor_text(values.rewards[3])},
			{passenger_entries[0], passenger_text(values.passengers[0])},
			{passenger_entries[1], passenger_text(values.passengers[1])},
			{passenger_entries[2], passenger_text(values.passengers[2])},
			{passenger_entries[3], passenger_text(values.passengers[3])},
			{passenger_entries[4], passenger_text(values.passengers[4])},
			{drunk_passengers_entry, drunk_level_text(values.drunk_passengers)},
			{traffic_density_entry, light_factor_text(values.traffic_density)}});
		for (int index = 0; index < settings::event_count; ++index)
		{
			result.emplace_back(event_entries[index], light_factor_text(values.events[index]));
		}
		for (int index = 0; index < settings::widget_count; ++index)
		{
			const widget_entry_names &names = widget_entries[index];
			const settings::widget_options &widget = values.widgets[index];
			result.insert(result.end(), {
				{names.visibility, widget_visibility_names[static_cast<int>(widget.visibility)]},
				{names.place, widget_position_text(widget.position)},
				{names.background, percent_text(widget.background)},
				{names.brightness, percent_text(widget.brightness)},
				{names.size, percent_text(widget.size)},
				{names.style, widget.continuous ? continuous_text : default_text},
				{names.items, widget_items_text(widget.items)}});
		}
		result.insert(result.end(), {
			{navi_visibility_entry, widget_visibility_names[static_cast<int>(values.navi.visibility)]},
			{navi_place_entry, navi_position_text(values.navi.position)},
			{navi_view_entry, values.navi.improved ? improved_text : default_text},
			{navi_format_entry, navi_format_names[static_cast<int>(values.navi.format)]},
			{navi_length_entry, navi_length_names[static_cast<int>(values.navi.length)]},
			{navi_size_entry, percent_text(values.navi.size)},
			{navi_background_entry, percent_text(values.navi.background)},
			{no_damage_entry, switch_text(values.no_damage)},
			{no_wear_entry, switch_text(values.no_wear)}});
		return result;
	}
}

namespace settings
{
	bool operator==(const position &first, const position &second)
	{
		return first.centered == second.centered
			&& (first.centered || (first.left == second.left && first.top == second.top));
	}

	bool operator!=(const position &first, const position &second)
	{
		return !(first == second);
	}

	bool operator==(const refuel_options &first, const refuel_options &second)
	{
		return first.price_enabled == second.price_enabled && first.time_enabled == second.time_enabled
			&& first.price_per_liter == second.price_per_liter && first.price_per_kwh == second.price_per_kwh
			&& first.time_per_liter == second.time_per_liter && first.time_per_kwh == second.time_per_kwh
			&& first.drain_enabled == second.drain_enabled;
	}

	bool operator!=(const refuel_options &first, const refuel_options &second)
	{
		return !(first == second);
	}

	bool operator==(const reward_factors &first, const reward_factors &second)
	{
		return std::equal(first.values, first.values + reward_count, second.values);
	}

	bool operator!=(const reward_factors &first, const reward_factors &second)
	{
		return !(first == second);
	}

	bool operator==(const passenger_factors &first, const passenger_factors &second)
	{
		return std::equal(first.values, first.values + passenger_count, second.values);
	}

	bool operator!=(const passenger_factors &first, const passenger_factors &second)
	{
		return !(first == second);
	}

	bool operator==(const event_factors &first, const event_factors &second)
	{
		return std::equal(first.values, first.values + event_count, second.values);
	}

	bool operator!=(const event_factors &first, const event_factors &second)
	{
		return !(first == second);
	}

	bool operator==(const light_tint &first, const light_tint &second)
	{
		return first.custom == second.custom
			&& (!first.custom || (first.hue == second.hue && first.saturation == second.saturation));
	}

	bool operator!=(const light_tint &first, const light_tint &second)
	{
		return !(first == second);
	}

	bool operator==(const map_color &first, const map_color &second)
	{
		return first.custom == second.custom && (!first.custom || (first.hue == second.hue
			&& first.saturation == second.saturation && first.brightness == second.brightness));
	}

	bool operator!=(const map_color &first, const map_color &second)
	{
		return !(first == second);
	}

	bool operator==(const map_palette &first, const map_palette &second)
	{
		return std::equal(first.colors, first.colors + map_element_count, second.colors);
	}

	bool operator!=(const map_palette &first, const map_palette &second)
	{
		return !(first == second);
	}

	bool widget_items::contains(const widget_item item) const
	{
		return std::find(items, items + count, item) != items + count;
	}

	void widget_items::place(const widget_item item, const int index)
	{
		remove(item);
		const int position = index < 0 ? 0 : index > count ? count : index;
		std::copy_backward(items + position, items + count, items + count + 1);
		items[position] = item;
		++count;
	}

	void widget_items::remove(const widget_item item)
	{
		count = static_cast<int>(std::remove(items, items + count, item) - items);
	}

	bool operator==(const widget_items &first, const widget_items &second)
	{
		return first.count == second.count && std::equal(first.items, first.items + first.count, second.items);
	}

	bool operator!=(const widget_items &first, const widget_items &second)
	{
		return !(first == second);
	}

	bool operator==(const widget_position &first, const widget_position &second)
	{
		return first.place == second.place
			&& (first.place != widget_place::free ? first.behind == second.behind
				: first.x == second.x && first.y == second.y);
	}

	bool operator!=(const widget_position &first, const widget_position &second)
	{
		return !(first == second);
	}

	bool operator==(const widget_options &first, const widget_options &second)
	{
		return first.visibility == second.visibility && first.position == second.position
			&& first.background == second.background && first.brightness == second.brightness
			&& first.size == second.size && first.continuous == second.continuous && first.items == second.items;
	}

	bool operator!=(const widget_options &first, const widget_options &second)
	{
		return !(first == second);
	}

	bool operator==(const navi_options &first, const navi_options &second)
	{
		return first.visibility == second.visibility && first.position == second.position
			&& first.improved == second.improved && first.format == second.format && first.length == second.length && first.size == second.size && first.background == second.background;
	}

	bool operator!=(const navi_options &first, const navi_options &second)
	{
		return !(first == second);
	}

	bool operator==(const matrix_options &first, const matrix_options &second)
	{
		return first.enabled == second.enabled && first.brightness == second.brightness && first.only_led == second.only_led;
	}

	bool operator==(const cornering_options &first, const cornering_options &second)
	{
		return first.enabled == second.enabled && first.brightness == second.brightness
			&& first.width == second.width && first.indicators == second.indicators
			&& first.steering_threshold == second.steering_threshold
			&& first.reverse == second.reverse && first.always_speed == second.always_speed
			&& first.speed_limit == second.speed_limit;
	}

	std::array<widget_options, widget_count> default_widgets()
	{
		// The first widget has the place from defaults.txt, the other ones have the remaining places.
		static constexpr widget_place places[] = {widget_place::top, widget_place::bottom, widget_place::top_left,
			widget_place::top_right, widget_place::bottom_left, widget_place::bottom_right};
		std::array<widget_options, widget_count> result;
		int number = 1;
		for (const widget_place place : places)
		{
			if (place != result[0].position.place && number < widget_count)
			{
				result[number++].position.place = place;
			}
		}
		return result;
	}

	bool operator==(const values &first, const values &second)
	{
		return std::equal(first.hotkeys.items, first.hotkeys.items + hotkey_count, second.hotkeys.items)
			&& first.wiper_step == second.wiper_step
			&& first.menu_language == second.menu_language && first.menu_position == second.menu_position
			&& first.refuel == second.refuel && first.time_lapse == second.time_lapse
			&& first.time_lapse_duration == second.time_lapse_duration && first.sleep == second.sleep
			&& first.realistic_tuning == second.realistic_tuning && first.trailer_grip == second.trailer_grip
			&& first.trailer_height == second.trailer_height
			&& first.bus_lowering == second.bus_lowering
			&& first.tree_distance == second.tree_distance
			&& first.grass_distance == second.grass_distance
			&& first.realistic_mirrors == second.realistic_mirrors
			&& first.mirror_widget_size == second.mirror_widget_size
			&& first.mirror_widgets_in_corners == second.mirror_widgets_in_corners
			&& first.reversing_camera_truck == second.reversing_camera_truck
			&& first.reversing_camera_trailer == second.reversing_camera_trailer
			&& first.improved_navigation == second.improved_navigation
			&& first.navigation_zoom == second.navigation_zoom
			&& first.night_map_mode == second.night_map_mode && first.map_colors_preset == second.map_colors_preset
			&& first.day_map_colors == second.day_map_colors
			&& first.night_map_colors == second.night_map_colors
			&& first.light_range == second.light_range
			&& first.light_brightness == second.light_brightness && first.headlight_color == second.headlight_color
			&& first.headlight_angle == second.headlight_angle && first.headlight_leveling == second.headlight_leveling
			&& first.daytime_color == second.daytime_color
			&& first.daytime_light_brightness == second.daytime_light_brightness
			&& first.ambient_color == second.ambient_color
			&& first.ambient_light_brightness == second.ambient_light_brightness
			&& first.beacon_color == second.beacon_color && first.cornering_lights == second.cornering_lights
			&& first.matrix_high_beam == second.matrix_high_beam
			&& first.barrier_dots == second.barrier_dots && first.barrier_color == second.barrier_color
			&& first.map_overlay == second.map_overlay && first.open_road_blocks == second.open_road_blocks
			&& first.open_toll_gates == second.open_toll_gates && first.rewards == second.rewards
			&& first.passengers == second.passengers && first.drunk_passengers == second.drunk_passengers
			&& first.traffic_density == second.traffic_density && first.events == second.events
			&& first.widgets == second.widgets && first.navi == second.navi
			&& first.no_damage == second.no_damage && first.no_wear == second.no_wear;
	}

	bool operator!=(const values &first, const values &second)
	{
		return !(first == second);
	}

	bool operator==(const hotkey &first, const hotkey &second)
	{
		return first.modifiers == second.modifiers && first.key == second.key && first.device == second.device;
	}

	bool operator!=(const hotkey &first, const hotkey &second)
	{
		return !(first == second);
	}

	const map_palette &values::map_colors_for(const bool night) const
	{
		static const map_palette game;
		return map_colors_preset == map_preset::game ? game
			: map_colors_preset == map_preset::maps ? (night ? google_night : google_day)
			: night ? night_map_colors : day_map_colors;
	}

	map_palette &values::change_map_colors()
	{
		if (map_colors_preset != map_preset::custom)
		{
			const map_palette day = map_colors_for(false);
			const map_palette night = map_colors_for(true);
			day_map_colors = day;
			night_map_colors = night;
			map_colors_preset = map_preset::custom;
		}
		return night_map_mode ? night_map_colors : day_map_colors;
	}

	bool hotkey_list::opens_menu() const
	{
		return std::any_of(items, items + menu_hotkey_count, [](const hotkey &item) { return item.is_assigned(); });
	}

	hotkey_check check_hotkey(const hotkey &combination)
	{
		if (combination.device != 0)
		{
			return hotkey_check::valid;
		}
		const int key = combination.key;
		const bool closes_window = key == VK_F4 && (combination.modifiers & modifier_alt) != 0;
		if (!is_supported_key(key) || closes_window)
		{
			return hotkey_check::not_supported;
		}
		const bool typing_key = is_letter_or_digit(key) || is_layout_key(key) || is_numpad_digit(key)
			|| key == VK_SPACE || key == VK_BACK || (key >= VK_MULTIPLY && key <= VK_DIVIDE);
		return typing_key && (combination.modifiers & (modifier_control | modifier_alt)) == 0
			? hotkey_check::modifier_required : hotkey_check::valid;
	}

	std::wstring button_text(const hotkey &combination, const language text_language)
	{
		static constexpr const wchar_t *gamepad_names[controllers::gamepad_buttons] = {L"A", L"B", L"X", L"Y", L"LB", L"RB", L"LT",
			L"RT", L"View", L"Menu", L"LS", L"RS"};
		static constexpr text_id directions[controllers::direction_count] = {text_id::key_direction_up, text_id::key_direction_right,
			text_id::key_direction_down, text_id::key_direction_left};
		const int number = combination.key;
		if (number >= controllers::first_direction)
		{
			const int pad = (number - controllers::first_direction) / controllers::direction_count;
			const int direction = (number - controllers::first_direction) % controllers::direction_count;
			return std::wstring(text(text_id::key_directional_pad, text_language)) + (pad > 0 ? std::to_wstring(pad + 1) + L" " : L"")
				+ text(directions[direction], text_language);
		}
		return combination.device == controllers::gamepad && number >= 1 && number <= controllers::gamepad_buttons
			? gamepad_names[number - 1] : text(text_id::key_button, text_language) + std::to_wstring(number);
	}

	std::wstring hotkey_text(const hotkey &combination, const language text_language)
	{
		if (combination.device != 0)
		{
			wchar_t device[16]{};
			swprintf_s(device, L"%04X:%04X", combination.device >> 16, combination.device & 0xFFFF);
			return std::wstring(combination.device == controllers::gamepad ? gamepad_text : device) + L" "
				+ button_text(combination, text_language);
		}
		std::wstring result;
		for (const named_value &item : modifier_names)
		{
			if (combination.modifiers & item.value)
			{
				result += text(item.name, text_language);
				result += L'+';
			}
		}
		return result + key_text(combination.key, text_language);
	}

	load_result load(values &result)
	{
		result = values();
		const std::wstring path = file_path();
		if (path.empty() || GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES)
		{
			return load_result::incomplete;
		}

		bool valid = true;
		bool complete = true;
		const auto read = [&](const wchar_t *const entry, const auto parse, auto &value)
		{
			const std::wstring text = read_entry(path, entry);
			if (text.empty())
			{
				complete = false;
			}
			else if (!parse(text, value))
			{
				valid = false;
			}
		};
		for (int index = 0; index < hotkey_count; ++index)
		{
			read(hotkey_entries[index], parse_hotkey, result.hotkeys.items[index]);
		}
		if (!result.hotkeys.opens_menu())
		{
			// Otherwise the menu could not be opened anymore.
			result.hotkeys.items[0] = values().hotkeys.items[0];
			complete = false;
		}
		read(wiper_step_entry, parse_wiper_step, result.wiper_step);
		read(language_entry, parse_language, result.menu_language);
		read(position_entry, parse_position, result.menu_position);
		read(price_enabled_entry, parse_switch, result.refuel.price_enabled);
		read(price_per_liter_entry, parse_price, result.refuel.price_per_liter);
		read(price_per_kwh_entry, parse_price, result.refuel.price_per_kwh);
		read(time_enabled_entry, parse_switch, result.refuel.time_enabled);
		read(time_per_liter_entry, parse_time, result.refuel.time_per_liter);
		read(time_per_kwh_entry, parse_time, result.refuel.time_per_kwh);
		read(tank_mode_entry, parse_tank_mode, result.refuel.drain_enabled);
		read(time_lapse_entry, parse_speed, result.time_lapse);
		read(time_lapse_duration_entry, parse_lapse_duration, result.time_lapse_duration);
		read(sleep_entry, parse_switch, result.sleep);
		read(tuning_limits_entry, parse_tuning_limits, result.realistic_tuning);
		read(trailer_grip_entry, parse_switch, result.trailer_grip);
		read(trailer_height_entry, parse_switch, result.trailer_height);
		read(bus_lowering_entry, parse_switch, result.bus_lowering);
		read(tree_distance_entry, parse_distance, result.tree_distance);
		read(grass_distance_entry, parse_distance, result.grass_distance);
		read(mirrors_entry, parse_mirrors, result.realistic_mirrors);
		read(widget_size_entry, parse_widget_size, result.mirror_widget_size);
		read(widget_position_entry, parse_widget_position, result.mirror_widgets_in_corners);
		read(camera_truck_entry, parse_switch, result.reversing_camera_truck);
		read(camera_trailer_entry, parse_switch, result.reversing_camera_trailer);
		read(navigation_entry, parse_navigation, result.improved_navigation);
		read(zoom_entry, parse_zoom, result.navigation_zoom);
		// The color of the route is read before the one of its arrows.
		const map_color &route = result.day_map_colors[map_element::route];
		const auto parse_arrows = [&route](const std::wstring &text, map_color &color)
		{
			return parse_arrow_hue(text, route, color) || parse_map_color(text, color);
		};
		for (int index = 0; index < map_element_count; ++index)
		{
			map_color &color = result.day_map_colors.colors[index];
			if (index == static_cast<int>(map_element::route_arrows))
			{
				read(day_color_entries[index], parse_arrows, color);
			}
			else
			{
				read(day_color_entries[index], parse_map_color, color);
			}
			read(night_color_entries[index], parse_map_color, result.night_map_colors.colors[index]);
		}
		if (read_entry(path, map_preset_entry).empty())
		{
			find_map_preset(result);
			// The file is then saved with the new entry.
			complete = false;
		}
		else
		{
			read(map_preset_entry, parse_map_preset, result.map_colors_preset);
		}
		read(light_range_entry, parse_light_factor, result.light_range);
		read(light_brightness_entry, parse_light_factor, result.light_brightness);
		read(light_color_entry, parse_light_color, result.headlight_color);
		read(light_angle_entry, parse_light_angle, result.headlight_angle);
		read(leveling_entry, parse_switch, result.headlight_leveling);
		read(daytime_color_entry, parse_tint, result.daytime_color);
		read(daytime_brightness_entry, parse_daytime_brightness, result.daytime_light_brightness);
		read(ambient_color_entry, parse_tint, result.ambient_color);
		read(ambient_brightness_entry, parse_ambient_brightness, result.ambient_light_brightness);
		read(beacon_color_entry, parse_tint, result.beacon_color);
		read(matrix_entry, parse_switch, result.matrix_high_beam.enabled);
		read(matrix_only_led_entry, parse_switch, result.matrix_high_beam.only_led);
		read(matrix_brightness_entry, parse_light_factor, result.matrix_high_beam.brightness);
		read(cornering_entry, parse_switch, result.cornering_lights.enabled);
		read(cornering_brightness_entry, parse_cornering_brightness, result.cornering_lights.brightness);
		read(cornering_width_entry, parse_cornering_width, result.cornering_lights.width);
		read(cornering_indicators_entry, parse_switch, result.cornering_lights.indicators);
		read(cornering_threshold_entry, parse_steering_threshold, result.cornering_lights.steering_threshold);
		read(cornering_reverse_entry, parse_switch, result.cornering_lights.reverse);
		read(cornering_always_entry, parse_always_speed, result.cornering_lights.always_speed);
		read(cornering_speed_entry, parse_cornering_speed, result.cornering_lights.speed_limit);
		if (is_same_text(read_entry(path, barriers_entry), removed_markings_text))
		{
			result.barrier_dots = true;
			// The file is then saved with the new value.
			complete = false;
		}
		else
		{
			read(barriers_entry, parse_barriers, result.barrier_dots);
		}
		read(barrier_color_entry, parse_map_color, result.barrier_color);
		read(map_mode_entry, parse_map_mode, result.map_overlay);
		read(road_blocks_entry, parse_barrier, result.open_road_blocks);
		read(toll_gates_entry, parse_barrier, result.open_toll_gates);
		for (int index = 0; index < reward_count; ++index)
		{
			read(reward_entries[index], parse_reward, result.rewards[index]);
		}
		for (int index = 0; index < passenger_count; ++index)
		{
			read(passenger_entries[index], parse_passenger, result.passengers[index]);
		}
		read(drunk_passengers_entry, parse_drunk_level, result.drunk_passengers);
		read(traffic_density_entry, parse_traffic, result.traffic_density);
		for (int index = 0; index < event_count; ++index)
		{
			read(event_entries[index], parse_event, result.events[index]);
		}
		for (int index = 0; index < widget_count; ++index)
		{
			const widget_entry_names &names = widget_entries[index];
			widget_options &widget = result.widgets[index];
			read(names.visibility, parse_widget_visibility, widget.visibility);
			read(names.place, parse_widget_place, widget.position);
			read(names.style, parse_widget_style, widget.continuous);
			read(names.background, parse_widget_background, widget.background);
			read(names.brightness, parse_widget_brightness, widget.brightness);
			read(names.size, parse_hud_size, widget.size);
			read(names.items, parse_widget_items, widget.items);
		}
		read(navi_visibility_entry, parse_widget_visibility, result.navi.visibility);
		read(navi_place_entry, parse_navi_place, result.navi.position);
		read(navi_view_entry, parse_navigation, result.navi.improved);
		read(navi_format_entry, parse_navi_format, result.navi.format);
		read(navi_length_entry, parse_navi_length, result.navi.length);
		read(navi_size_entry, parse_hud_size, result.navi.size);
		read(navi_background_entry, parse_widget_background, result.navi.background);
		read(no_damage_entry, parse_switch, result.no_damage);
		read(no_wear_entry, parse_switch, result.no_wear);
		return !valid ? load_result::invalid_value : complete ? load_result::loaded : load_result::incomplete;
	}

	bool save(const values &new_values)
	{
		const std::wstring path = file_path();
		if (path.empty())
		{
			return false;
		}
		for (const auto &entry : file_entries(new_values))
		{
			// Unchanged entries are not written again.
			if (read_entry(path, entry.first) != entry.second
				&& !WritePrivateProfileStringW(section_name, entry.first, entry.second.c_str(), path.c_str()))
			{
				return false;
			}
		}
		return true;
	}

	bool remove_unknown_entries()
	{
		const std::wstring path = file_path();
		if (path.empty())
		{
			return false;
		}
		const auto known_entries = file_entries(values());
		for (const std::wstring &name : entry_names(path))
		{
			const bool known = std::any_of(known_entries.begin(), known_entries.end(),
				[&](const auto &entry) { return is_same_text(name, entry.first); });
			if (!known && !name.empty()
				&& !WritePrivateProfileStringW(section_name, name.c_str(), nullptr, path.c_str()))
			{
				return false;
			}
		}
		return true;
	}

	bool rebuild(const values &new_values)
	{
		const std::wstring path = file_path();
		if (path.empty())
		{
			return false;
		}
		std::wstring text = std::wstring(L"[") + section_name + L"]\r\n";
		for (const auto &entry : file_entries(new_values))
		{
			text += std::wstring(entry.first) + L"=" + entry.second + L"\r\n";
		}
		// All names and values are plain ASCII.
		std::string content;
		for (const wchar_t character : text)
		{
			content += static_cast<char>(character);
		}
		return write_file(path, content);
	}
}
