#include "truckertoolbox.h"
#include "game/controllers.h"
#include "game/gameinput.h"
#include "game/gamememory.h"
#include "game/dlc.h"
#include "gameplay/drunk.h"
#include "gameplay/jobs.h"
#include "gameplay/mapmode.h"
#include "gameplay/mapselection.h"
#include "gameplay/passengers.h"
#include "gameplay/rewards.h"
#include "gameplay/roadblocks.h"
#include "gameplay/roadevents.h"
#include "gameplay/tollgates.h"
#include "gameplay/traffic.h"
#include "gameplay/interior.h"
#include "gameplay/walking.h"
#include "graphics/ambientlights.h"
#include "graphics/beacons.h"
#include "graphics/barriers.h"
#include "graphics/corneringlights.h"
#include "graphics/daytimelights.h"
#include "graphics/headlights.h"
#include "graphics/leveling.h"
#include "graphics/mapcolors.h"
#include "graphics/mapzoom.h"
#include "graphics/matrixlights.h"
#include "graphics/mirrors.h"
#include "graphics/mirrorwidgets.h"
#include "graphics/reversingcamera.h"
#include "graphics/sight.h"
#include "graphics/navigation.h"
#include "graphics/vegetation.h"
#include "languages/languages.h"
#include "menu/menu.h"
#include "settings/settings.h"
#include "vehicle/gearbox.h"
#include "vehicle/grip.h"
#include "vehicle/protection.h"
#include "vehicle/refueling.h"
#include "vehicle/shifting.h"
#include "vehicle/response.h"
#include "vehicle/suspension.h"
#include "vehicle/tuning.h"
#include "vehicle/vehicle.h"
#include "vehicle/wipers.h"
#include "weather/gameclock.h"
#include "weather/snow.h"
#include "widget/navi.h"
#include "widget/telemetry.h"
#include "widget/widget.h"
#include "amtrucks/scssdk_ats.h"
#include "common/scssdk_telemetry_common_channels.h"
#include "common/scssdk_telemetry_common_configs.h"
#include "common/scssdk_telemetry_job_common_channels.h"
#include "common/scssdk_telemetry_trailer_common_channels.h"
#include "common/scssdk_telemetry_truck_common_channels.h"

#include <Windows.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <string>
#include <utility>

namespace
{
	scs_log_t game_log = nullptr;
	settings::values current_settings;
	bool settings_saved = true;
	// Settings can change several times per second while a button of the menu is held.
	// They are written to the file as soon as they stay the same for a moment.
	constexpr ULONGLONG save_delay = 500;
	bool save_pending = false;
	ULONGLONG save_time = 0;
	// The state in the previous frame, indexed by settings::hotkey_use. The last one is the default hotkey of the menu.
	std::array<bool, settings::hotkey_count + 1> hotkeys_down{};
	// The key of the keyboard that was used last as a hotkey, or 0.
	int used_hotkey = 0;
	game_memory::addresses memory_addresses;
	bool memory_addresses_found = false;
	game_memory::widget_variables widget_variables;
	bool view_supported = false;
	bool active_lane_assistant_supported = false;
	bool low_beam_supported = false;
	bool engine_brake_supported = false;
	bool passenger_force_supported = false;
	bool bus_schedule_supported = false;
	bool time_lapse_supported = false;
	bool sleep_supported = false;
	bool fuel_address_found = false;
	bool money_supported = false;
	bool repair_addresses_found = false;
	bool workshop_supported = false;
	bool auxiliary_lights_supported = false;
	bool bus_lowering_supported = false;
	bool tuning_supported = false;
	bool gearbox_supported = false;
	// The ratio of the highest gear and the radius of the driven wheels in meters, or 0.
	float highest_gear_ratio = 0;
	int forward_gears = 0;
	float wheel_radius = 0;
	bool game_time_available = false;
	scs_u32_t game_time_minutes = 0;

	int cargo_damage = 0;
	game_kind game = game_kind::ets2;
	bool car_rewards_supported = false;
	bool cargo_loaded = false;
	std::wstring cargo_name;

	bool truck_configured = false;
	bool truck_axle_liftable = false;
	std::array<bool, SCS_TELEMETRY_trailers_count> trailer_axles_liftable{};
	bool trailer_connected = false;
	bool truck_axle_lifted = false;
	bool trailer_axle_lifted = false;
	bool differential_locked = false;
	// Only the position of the switch. The low beam is not lit without the electricity, and the game can also switch it on by itself.
	bool low_beam_selected = false;
	bool electricity = false;
	bool engine_running = false;
	bool low_beam_lit = false;
	// The indicators are on as long as they are selected, also between the flashes.
	bool left_indicator = false;
	bool right_indicator = false;
	bool reverse_light = false;
	// From -1 for right to 1 for left.
	float steering = menu::unknown;
	// The low beam for which the colors of the map were selected.
	bool map_mode_selected = false;
	bool map_mode_low_beam = false;
	// The low beam goes out while the engine is being started. The colors of the map do not change during this time, in
	// milliseconds.
	constexpr ULONGLONG engine_start_time = 5000;
	ULONGLONG low_beam_lit_time = 0;
	ULONGLONG headlight_tilt_time = 0;
	menu::vehicle_data vehicle_data;
	// In m/s, negative when driving backwards.
	float vehicle_speed = menu::unknown;
	// Only the place of the driver. The position of the vehicle is added when it is needed.
	walking::vehicle_place vehicle_place;
	cab_wall::place fifth_wheel;
	// The player stands up as soon as the room inside the vehicle is measured.
	bool standing_requested = false;
	// Set while the player is not driving, for example in the menus of the game.
	bool game_paused = false;
	// The game was controlled through the open menu in the last frame.
	bool driving_with_menu = false;
	// Whether the keyboard is also used for driving, and not for typing into the menu.
	bool keyboard_with_menu = false;
	// The user has opened a menu of the game since the last frame.
	bool game_menu_opened = false;

	SCSAPI_VOID telemetry_game_time(const scs_string_t, const scs_u32_t, const scs_value_t *const value, const scs_context_t)
	{
		game_time_available = value && value->type == SCS_VALUE_TYPE_u32;
		if (game_time_available)
		{
			game_time_minutes = value->value_u32.value;
		}
	}

	int to_tenths_of_percent(const float part)
	{
		return part >= 1 ? 1000 : part > 0 ? static_cast<int>(part * 1000 + 0.5f) : 0;
	}

	SCSAPI_VOID telemetry_cargo_damage(const scs_string_t, const scs_u32_t, const scs_value_t *const value, const scs_context_t)
	{
		cargo_damage = value && value->type == SCS_VALUE_TYPE_float ? to_tenths_of_percent(value->value_float.value) : 0;
	}

	// The context points to the variable that receives the value.
	SCSAPI_VOID telemetry_flag(const scs_string_t, const scs_u32_t, const scs_value_t *const value, const scs_context_t context)
	{
		*static_cast<bool *>(context) =
			value && value->type == SCS_VALUE_TYPE_bool && value->value_bool.value != 0;
	}

	// The context points to the variable that receives the value.
	SCSAPI_VOID telemetry_number(const scs_string_t, const scs_u32_t, const scs_value_t *const value, const scs_context_t context)
	{
		*static_cast<float *>(context) =
			value && value->type == SCS_VALUE_TYPE_float ? value->value_float.value : menu::unknown;
	}

	std::wstring to_wide(const char *const text)
	{
		const int size = MultiByteToWideChar(CP_UTF8, 0, text, -1, nullptr, 0);
		if (size <= 1)
		{
			return {};
		}
		std::wstring result(static_cast<size_t>(size), L'\0');
		MultiByteToWideChar(CP_UTF8, 0, text, -1, &result[0], size);
		result.pop_back();
		return result;
	}

	bool has_liftable_axle(const scs_telemetry_configuration_t &configuration)
	{
		for (const scs_named_value_t *attribute = configuration.attributes; attribute->name; ++attribute)
		{
			if (strcmp(attribute->name, SCS_TELEMETRY_CONFIG_ATTRIBUTE_wheel_liftable) == 0
				&& attribute->value.type == SCS_VALUE_TYPE_bool && attribute->value.value_bool.value != 0)
			{
				return true;
			}
		}
		return false;
	}

	// The game stores the layout of license plates as tags within their text.
	std::wstring without_tags(const std::wstring &text)
	{
		std::wstring result;
		bool in_tag = false;
		for (const wchar_t character : text)
		{
			if (character == L'<' || character == L'>')
			{
				in_tag = character == L'<';
			}
			else if (!in_tag)
			{
				result += character;
			}
		}
		return result;
	}

	// The head is described within the cabin.
	void read_driver(const scs_telemetry_configuration_t &configuration)
	{
		vehicle_place.driver_x = 0;
		vehicle_place.driver_y = 0;
		vehicle_place.driver_z = 0;
		for (const scs_named_value_t *attribute = configuration.attributes; attribute->name; ++attribute)
		{
			if (attribute->value.type == SCS_VALUE_TYPE_fvector
				&& (strcmp(attribute->name, SCS_TELEMETRY_CONFIG_ATTRIBUTE_cabin_position) == 0
					|| strcmp(attribute->name, SCS_TELEMETRY_CONFIG_ATTRIBUTE_head_position) == 0))
			{
				vehicle_place.driver_x += attribute->value.value_fvector.x;
				vehicle_place.driver_y += attribute->value.value_fvector.y;
				vehicle_place.driver_z += attribute->value.value_fvector.z;
			}
		}
	}

	void read_fifth_wheel(const scs_telemetry_configuration_t &configuration)
	{
		fifth_wheel = {};
		for (const scs_named_value_t *attribute = configuration.attributes; attribute->name; ++attribute)
		{
			if (attribute->value.type == SCS_VALUE_TYPE_fvector
				&& strcmp(attribute->name, SCS_TELEMETRY_CONFIG_ATTRIBUTE_hook_position) == 0)
			{
				fifth_wheel.height = attribute->value.value_fvector.y;
				fifth_wheel.back = attribute->value.value_fvector.z;
			}
		}
	}

	// The configurations have no attributes while there is no job, truck or trailer.
	void read_truck(const scs_telemetry_configuration_t &configuration)
	{
		const std::pair<const char *, std::wstring &> texts[] = {
			{SCS_TELEMETRY_CONFIG_ATTRIBUTE_brand, vehicle_data.brand},
			{SCS_TELEMETRY_CONFIG_ATTRIBUTE_name, vehicle_data.model},
			{SCS_TELEMETRY_CONFIG_ATTRIBUTE_license_plate, vehicle_data.license_plate}};
		const std::pair<const char *, float &> numbers[] = {
			{SCS_TELEMETRY_CONFIG_ATTRIBUTE_fuel_capacity, vehicle_data.fuel_capacity},
			{SCS_TELEMETRY_CONFIG_ATTRIBUTE_adblue_capacity, vehicle_data.adblue_capacity}};
		for (const auto &text : texts)
		{
			text.second.clear();
		}
		for (const auto &number : numbers)
		{
			number.second = menu::unknown;
		}
		for (const scs_named_value_t *attribute = configuration.attributes; attribute->name; ++attribute)
		{
			for (const auto &text : texts)
			{
				if (strcmp(attribute->name, text.first) == 0 && attribute->value.type == SCS_VALUE_TYPE_string)
				{
					text.second = without_tags(to_wide(attribute->value.value_string.value));
				}
			}
			for (const auto &number : numbers)
			{
				if (strcmp(attribute->name, number.first) == 0 && attribute->value.type == SCS_VALUE_TYPE_float)
				{
					number.second = attribute->value.value_float.value;
				}
			}
		}
	}

	// Every wheel and every gear has its own attribute.
	void read_gears(const scs_telemetry_configuration_t &configuration)
	{
		highest_gear_ratio = 0;
		forward_gears = 0;
		wheel_radius = 0;
		std::array<bool, 32> powered{};
		for (const scs_named_value_t *attribute = configuration.attributes; attribute->name; ++attribute)
		{
			if (strcmp(attribute->name, SCS_TELEMETRY_CONFIG_ATTRIBUTE_wheel_powered) == 0
				&& attribute->value.type == SCS_VALUE_TYPE_bool && attribute->index < powered.size())
			{
				powered[attribute->index] = attribute->value.value_bool.value != 0;
			}
			else if (strcmp(attribute->name, SCS_TELEMETRY_CONFIG_ATTRIBUTE_forward_ratio) == 0
				&& attribute->value.type == SCS_VALUE_TYPE_float && attribute->value.value_float.value > 0)
			{
				const float ratio = attribute->value.value_float.value;
				highest_gear_ratio = highest_gear_ratio > 0 ? (std::min)(highest_gear_ratio, ratio) : ratio;
				++forward_gears;
			}
		}
		for (const scs_named_value_t *attribute = configuration.attributes; attribute->name; ++attribute)
		{
			if (strcmp(attribute->name, SCS_TELEMETRY_CONFIG_ATTRIBUTE_wheel_radius) == 0
				&& attribute->value.type == SCS_VALUE_TYPE_float && attribute->index < powered.size()
				&& powered[attribute->index])
			{
				wheel_radius = attribute->value.value_float.value;
			}
		}
	}

	// The turns of the engine in the highest gear with an axle ratio of 1, or 0 if they
	// are not known.
	float turns_per_meter()
	{
		constexpr float pi = 3.14159265f;
		return wheel_radius > 0 ? highest_gear_ratio / (2 * pi * wheel_radius) : 0;
	}

	void read_job(const scs_telemetry_configuration_t &configuration)
	{
		cargo_loaded = false;
		cargo_name.clear();
		for (const scs_named_value_t *attribute = configuration.attributes; attribute->name; ++attribute)
		{
			if (strcmp(attribute->name, SCS_TELEMETRY_CONFIG_ATTRIBUTE_is_cargo_loaded) == 0
				&& attribute->value.type == SCS_VALUE_TYPE_bool)
			{
				cargo_loaded = attribute->value.value_bool.value != 0;
			}
			else if (strcmp(attribute->name, SCS_TELEMETRY_CONFIG_ATTRIBUTE_cargo) == 0
				&& attribute->value.type == SCS_VALUE_TYPE_string)
			{
				cargo_name = to_wide(attribute->value.value_string.value);
			}
		}
	}

	SCSAPI_VOID telemetry_configuration(const scs_event_t, const void *const event_info, const scs_context_t)
	{
		const auto &configuration = *static_cast<const scs_telemetry_configuration_t *>(event_info);
		widget::read_configuration(configuration);
		// The trailers are called trailer.0, trailer.1 and so on.
		static constexpr char trailer_prefix[] = SCS_TELEMETRY_CONFIG_trailer ".";
		constexpr size_t prefix_length = sizeof(trailer_prefix) - 1;
		if (strcmp(configuration.id, SCS_TELEMETRY_CONFIG_job) == 0)
		{
			read_job(configuration);
		}
		else if (strcmp(configuration.id, SCS_TELEMETRY_CONFIG_truck) == 0)
		{
			truck_configured = configuration.attributes->name != nullptr;
			truck_axle_liftable = has_liftable_axle(configuration);
			read_truck(configuration);
			read_driver(configuration);
			read_fifth_wheel(configuration);
			read_gears(configuration);
		}
		else if (strncmp(configuration.id, trailer_prefix, prefix_length) == 0)
		{
			const unsigned long index = strtoul(configuration.id + prefix_length, nullptr, 10);
			if (index < trailer_axles_liftable.size())
			{
				trailer_axles_liftable[index] = has_liftable_axle(configuration);
			}
		}
	}

	void register_value(const scs_telemetry_init_params_v100_t &params, const char *const channel,
		const scs_value_type_t type, const scs_telemetry_channel_callback_t callback, void *const target)
	{
		if (params.register_for_channel(channel, SCS_U32_NIL, type, SCS_TELEMETRY_CHANNEL_FLAG_no_value, callback,
				target) != SCS_RESULT_ok)
		{
			const std::string message =
				std::string("TruckerToolbox failed to register for the telemetry channel ") + channel + ".";
			game_log(SCS_LOG_TYPE_warning, message.c_str());
		}
	}

	void register_flag(const scs_telemetry_init_params_v100_t &params, const char *const channel, bool &flag)
	{
		flag = false;
		register_value(params, channel, SCS_VALUE_TYPE_bool, telemetry_flag, &flag);
	}

	void register_vehicle_data(const scs_telemetry_init_params_v100_t &params)
	{
		const std::pair<const char *, float &> channels[] = {
			{SCS_TELEMETRY_TRUCK_CHANNEL_odometer, vehicle_data.odometer},
			{SCS_TELEMETRY_TRUCK_CHANNEL_brake_air_pressure, vehicle_data.air_pressure},
			{SCS_TELEMETRY_TRUCK_CHANNEL_brake_temperature, vehicle_data.brake_temperature},
			{SCS_TELEMETRY_TRUCK_CHANNEL_fuel, vehicle_data.fuel_amount},
			{SCS_TELEMETRY_TRUCK_CHANNEL_fuel_average_consumption, vehicle_data.fuel_consumption},
			{SCS_TELEMETRY_TRUCK_CHANNEL_fuel_range, vehicle_data.fuel_range},
			{SCS_TELEMETRY_TRUCK_CHANNEL_adblue, vehicle_data.adblue_amount},
			{SCS_TELEMETRY_TRUCK_CHANNEL_oil_pressure, vehicle_data.oil_pressure},
			{SCS_TELEMETRY_TRUCK_CHANNEL_oil_temperature, vehicle_data.oil_temperature},
			{SCS_TELEMETRY_TRUCK_CHANNEL_water_temperature, vehicle_data.water_temperature},
			{SCS_TELEMETRY_TRUCK_CHANNEL_battery_voltage, vehicle_data.battery_voltage}};
		vehicle_data = menu::vehicle_data();
		vehicle_speed = menu::unknown;
		register_value(params, SCS_TELEMETRY_TRUCK_CHANNEL_speed, SCS_VALUE_TYPE_float, telemetry_number, &vehicle_speed);
		for (const auto &channel : channels)
		{
			register_value(params, channel.first, SCS_VALUE_TYPE_float, telemetry_number, &channel.second);
		}
	}

	// The configurations are received through the event registered by register_cargo.
	void register_vehicle(const scs_telemetry_init_params_v100_t &params)
	{
		register_flag(params, SCS_TELEMETRY_TRAILER_CHANNEL_connected, trailer_connected);
		register_flag(params, SCS_TELEMETRY_TRUCK_CHANNEL_lift_axle, truck_axle_lifted);
		register_flag(params, SCS_TELEMETRY_TRUCK_CHANNEL_trailer_lift_axle, trailer_axle_lifted);
		register_flag(params, SCS_TELEMETRY_TRUCK_CHANNEL_differential_lock, differential_locked);
		register_flag(params, SCS_TELEMETRY_TRUCK_CHANNEL_light_low_beam, low_beam_selected);
		register_flag(params, SCS_TELEMETRY_TRUCK_CHANNEL_electric_enabled, electricity);
		register_flag(params, SCS_TELEMETRY_TRUCK_CHANNEL_engine_enabled, engine_running);
		register_flag(params, SCS_TELEMETRY_TRUCK_CHANNEL_lblinker, left_indicator);
		register_flag(params, SCS_TELEMETRY_TRUCK_CHANNEL_rblinker, right_indicator);
		register_flag(params, SCS_TELEMETRY_TRUCK_CHANNEL_light_reverse, reverse_light);
		steering = menu::unknown;
		register_value(params, SCS_TELEMETRY_TRUCK_CHANNEL_effective_steering, SCS_VALUE_TYPE_float, telemetry_number, &steering);
		register_vehicle_data(params);
	}

	void register_widget(const scs_telemetry_init_params_v100_t &params)
	{
		const std::string missing = widget::register_channels(params);
		if (!missing.empty())
		{
			const std::string message = "TruckerToolbox: the widget does not receive the telemetry channels " + missing + ".";
			game_log(SCS_LOG_TYPE_warning, message.c_str());
		}
	}

	void register_cargo(const scs_telemetry_init_params_v100_t &params)
	{
		cargo_damage = 0;
		cargo_loaded = false;
		cargo_name.clear();
		truck_configured = false;
		truck_axle_liftable = false;
		trailer_axles_liftable.fill(false);
		const scs_result_t channel_result = params.register_for_channel(SCS_TELEMETRY_JOB_CHANNEL_cargo_damage,
			SCS_U32_NIL, SCS_VALUE_TYPE_float, SCS_TELEMETRY_CHANNEL_FLAG_no_value, telemetry_cargo_damage, nullptr);
		const scs_result_t event_result =
			params.register_for_event(SCS_TELEMETRY_EVENT_configuration, telemetry_configuration, nullptr);
		if (channel_result != SCS_RESULT_ok || event_result != SCS_RESULT_ok)
		{
			game_log(SCS_LOG_TYPE_warning, "TruckerToolbox failed to register for the cargo and vehicle telemetry.");
		}
	}

	SCSAPI_VOID telemetry_pause(const scs_event_t event, const void *, const scs_context_t)
	{
		game_paused = event == SCS_TELEMETRY_EVENT_paused;
		// The game may also pause because the user switches to another program.
		const HWND foreground_window = GetForegroundWindow();
		game_menu_opened = game_paused && (foreground_window == menu::game()
			|| (foreground_window == menu::focus() && game_input::is_driving()));
	}

	// The game is paused until it reports that the player is driving.
	void register_pause(const scs_telemetry_init_params_v100_t &params)
	{
		game_paused = true;
		const scs_result_t paused_result = params.register_for_event(SCS_TELEMETRY_EVENT_paused, telemetry_pause, nullptr);
		const scs_result_t started_result = params.register_for_event(SCS_TELEMETRY_EVENT_started, telemetry_pause, nullptr);
		if (paused_result != SCS_RESULT_ok || started_result != SCS_RESULT_ok)
		{
			// Without these events the menu can always be opened.
			game_paused = false;
			game_log(SCS_LOG_TYPE_warning, "TruckerToolbox failed to register for the pause events.");
		}
	}

	void log_menu_error(const char *const message)
	{
		if (game_log)
		{
			game_log(SCS_LOG_TYPE_error, message);
		}
	}

	void log_widget_warning(const char *const message)
	{
		if (game_log)
		{
			game_log(SCS_LOG_TYPE_warning, message);
		}
	}

	void log_memory_state()
	{
		game_memory::state state;
		if (!game_memory::read_state(memory_addresses, state))
		{
			return;
		}

		float temperature = 0;
		if (snow::is_supported())
		{
			game_memory::read_temperature(memory_addresses, temperature);
		}
		char message[192]{};
		sprintf_s(message, "TruckerToolbox: time %02u:%02u (minutes %u), weather %u, temperature %.1f, skybox %llu of %llu",
			state.economy_minutes / 60 % 24, state.economy_minutes % 60, state.economy_minutes, state.current_weather,
			temperature,
			static_cast<unsigned long long>(state.skybox_available ? state.skybox_index + 1 : 0),
			static_cast<unsigned long long>(state.skybox_available ? state.skybox_count : 0));
		game_log(SCS_LOG_TYPE_message, message);
	}

	void log_fuel()
	{
		game_memory::fuel_state fuel;
		if (!game_memory::read_fuel(memory_addresses, fuel))
		{
			return;
		}
		char message[128]{};
		sprintf_s(message, "TruckerToolbox: fuel level set to %.1f of %.1f %s", fuel.amount, fuel.capacity,
			fuel.electric ? "kWh" : "l");
		game_log(SCS_LOG_TYPE_message, message);
	}

	// Parts of vehicles that are not available are skipped.
	bool repair_all(const game_memory::damage_type type)
	{
		bool repaired = false;
		for (int part = 0; part < menu::repair_parts; ++part)
		{
			repaired = game_memory::repair(memory_addresses, static_cast<game_memory::vehicle_part>(part), type) || repaired;
		}
		return repaired;
	}

	bool is_moving()
	{
		// More than 3 km/h.
		return !std::isnan(vehicle_speed) && std::abs(vehicle_speed) > 3 / 3.6f;
	}

	// The game only offers its workshops to a standing vehicle.
	bool can_open_workshop()
	{
		return workshop_supported && truck_configured && !game_paused && !is_moving();
	}

	// The vehicle must not roll away without its driver.
	bool can_leave_vehicle()
	{
		return walking::is_supported() && (!walking::is_active() || walking::is_standing()) && truck_configured && widget::vehicle_placement() && !game_paused
			&& !is_moving() && widget::is_parking_brake_on();
	}

	// The vehicle with its current position, if this is known.
	walking::vehicle_place current_vehicle_place()
	{
		walking::vehicle_place place = vehicle_place;
		const scs_value_dplacement_t *const placement = widget::vehicle_placement();
		place.available = placement != nullptr;
		if (placement)
		{
			place.x = placement->position.x;
			place.y = placement->position.y;
			place.z = placement->position.z;
			place.heading = placement->orientation.heading;
			place.pitch = placement->orientation.pitch;
			place.roll = placement->orientation.roll;
		}
		return place;
	}

	vehicle_class current_vehicle_class()
	{
		return repair_addresses_found ? game_memory::read_vehicle_class(memory_addresses) : vehicle_class::truck;
	}

	// Lowers a standing bus while its entrance doors are open. They are opposite the driver, also in vehicles for left-hand
	// traffic. The bus also returns to its height if it drives off with open doors.
	void update_kneeling()
	{
		const bool lowered = current_settings.bus_lowering && bus_lowering_supported && suspension::current().available
			&& truck_configured && !is_moving() && current_vehicle_class() == vehicle_class::bus
			&& game_memory::are_entrance_doors_open(memory_addresses);
		const suspension::side side = !lowered ? suspension::side::none
			: vehicle_place.driver_x > 0 ? suspension::side::left : suspension::side::right;
		if (suspension::current().kneeling != side)
		{
			suspension::kneel(side);
		}
	}

	bool leave_vehicle()
	{
		return can_leave_vehicle() && walking::leave_vehicle(current_vehicle_place(),
			current_vehicle_class());
	}

	// The definitions of the interior and its seats, empty without a vehicle.
	interior::definitions current_interior()
	{
		interior::definitions result;
		char name[game_memory::max_part_name]{};
		for (std::size_t index = 0; game_memory::read_part_file(memory_addresses, index, name); ++index)
		{
			if (interior::is_interior(name))
			{
				result.insert(result.begin(), name);
			}
			else if (interior::is_seat(name))
			{
				result.push_back(name);
			}
		}
		return !result.empty() && interior::is_interior(result[0]) ? result : interior::definitions();
	}

	void request_standing()
	{
		if (walking::is_standing_supported() && !walking::is_active() && can_leave_vehicle())
		{
			interior::request(current_interior());
			standing_requested = true;
		}
	}

	// Measuring the room takes a moment, and the player can do something else in the meantime.
	void update_standing_request()
	{
		if (!standing_requested)
		{
			return;
		}
		const interior::status status = interior::current_status(current_interior());
		if (status == interior::status::loading && can_leave_vehicle())
		{
			return;
		}
		standing_requested = false;
		if (status == interior::status::unavailable)
		{
			game_log(SCS_LOG_TYPE_message, "TruckerToolbox: no place to stand was found in this vehicle.");
			return;
		}
		if (status != interior::status::ready || walking::is_active() || !can_leave_vehicle())
		{
			return;
		}
		const interior::room &room = interior::current_room();
		char message[192]{};
		sprintf_s(message, "TruckerToolbox: room inside the vehicle x %.2f to %.2f, y %.2f to %.2f, z %.2f to %.2f",
			room.left, room.right, room.floor, room.ceiling, room.front, room.back);
		game_log(SCS_LOG_TYPE_message, message);
		if (walking::stand_up(current_vehicle_place(),
			current_vehicle_class(), room))
		{
			// The menu closes, because the player needs the mouse and the keyboard in the game.
			game_menu_opened = true;
		}
		else
		{
			game_log(SCS_LOG_TYPE_warning, "TruckerToolbox could not let the player stand up.");
		}
	}

	void apply_walking(const bool leave)
	{
		const bool applied = leave ? leave_vehicle() : walking::enter_vehicle();
		// The menu closes, because the player needs the mouse and the keyboard in the game.
		game_menu_opened = game_menu_opened || applied;
		if (!applied)
		{
			game_log(SCS_LOG_TYPE_warning, leave ? "TruckerToolbox could not leave the vehicle."
				: "TruckerToolbox could not return to the vehicle.");
		}
	}

	bool is_repair(const menu::action action)
	{
		return action == menu::action::repair_wear || action == menu::action::repair_damage
			|| action == menu::action::repair_all_wear || action == menu::action::repair_all_damage;
	}

	bool apply_repair(const menu::request &request)
	{
		if (!repair_addresses_found)
		{
			return false;
		}
		const bool wear = request.type == menu::action::repair_wear || request.type == menu::action::repair_all_wear;
		const game_memory::damage_type type = wear ? game_memory::damage_type::wear : game_memory::damage_type::damage;
		if (request.type == menu::action::repair_all_wear || request.type == menu::action::repair_all_damage)
		{
			return repair_all(type);
		}
		return game_memory::repair(memory_addresses, static_cast<game_memory::vehicle_part>(request.value), type);
	}

	bool is_suspension(const menu::action action)
	{
		return action == menu::action::tune_suspension_height || action == menu::action::tune_suspension_stiffness
			|| action == menu::action::move_suspension || action == menu::action::tune_suspension_speed
			|| action == menu::action::tune_suspension_travel || action == menu::action::reset_suspension;
	}

	bool is_tuning(const menu::action action)
	{
		return action == menu::action::tune_power || action == menu::action::tune_torque
			|| action == menu::action::reset_engine || action == menu::action::tune_axle
			|| action == menu::action::use_axle_preset || action == menu::action::tune_shifting
			|| action == menu::action::reset_gearbox || action == menu::action::tune_turbo
			|| action == menu::action::tune_shift_time || action == menu::action::tune_tire_grip
			|| action == menu::action::reset_grip || is_suspension(action);
	}

	// Some electric vehicles have only one gear, so their gearbox never shifts.
	bool has_single_gear()
	{
		return forward_gears == 1;
	}

	bool reset_gearbox()
	{
		// The mode can only be reset if it was found.
		const bool mode_reset = !shifting::current().is_tuned() || shifting::reset();
		const bool time_reset = response::reset(response::setting::shift_time);
		return gearbox::reset() && mode_reset && time_reset;
	}

	bool reset_engine()
	{
		const bool turbo_reset = response::reset(response::setting::turbo);
		return tuning::reset() && turbo_reset;
	}

	bool use_axle_preset(const int ratio, const shifting::mode mode)
	{
		// The ratio can also be used if the mode was not found or has no effect.
		return gearbox::change(ratio)
			&& (has_single_gear() || !shifting::current().available || shifting::change(mode));
	}

	bool apply_suspension(const menu::request &request)
	{
		switch (request.type)
		{
		case menu::action::tune_suspension_height:
			return suspension::change(suspension::setting::height, request.other_value, static_cast<int>(request.value));
		case menu::action::tune_suspension_stiffness:
			return suspension::change(suspension::setting::stiffness, request.other_value, static_cast<int>(request.value));
		case menu::action::move_suspension:
			return suspension::move(static_cast<suspension::movement>(request.value));
		case menu::action::tune_suspension_speed:
			return suspension::change_speed(static_cast<int>(request.value));
		case menu::action::tune_suspension_travel:
			return suspension::change_travel(static_cast<int>(request.value));
		default:
			return suspension::reset();
		}
	}

	bool apply_tuning(const menu::request &request)
	{
		const int value = static_cast<int>(request.value);
		return is_suspension(request.type) ? apply_suspension(request)
			: request.type == menu::action::tune_turbo ? response::change(response::setting::turbo, value)
			: request.type == menu::action::tune_shift_time ? response::change(response::setting::shift_time, value)
			: request.type == menu::action::tune_tire_grip ? grip::change(value)
			: request.type == menu::action::reset_grip ? grip::reset()
			: request.type == menu::action::tune_axle ? gearbox::change(value)
			: request.type == menu::action::use_axle_preset ? use_axle_preset(value,
				static_cast<shifting::mode>(request.other_value))
			: request.type == menu::action::tune_shifting ? shifting::change(static_cast<shifting::mode>(request.value))
			: request.type == menu::action::reset_gearbox ? reset_gearbox()
			: request.type == menu::action::reset_engine ? reset_engine()
			: tuning::change(request.type == menu::action::tune_power ? tuning::setting::power : tuning::setting::torque,
				value, static_cast<int>(request.other_value));
	}

	// The game updates the sky when the weather is set, so the temperature must be changed before.
	bool set_weather(const unsigned int weather)
	{
		const bool snowing = weather == menu::snow;
		if (!snow::change(snowing))
		{
			return false;
		}
		if (!game_memory::set_weather(memory_addresses, snowing ? 1 : static_cast<int>(weather)))
		{
			snow::change(false);
			return false;
		}
		return true;
	}

	void log_repair(const menu::request &request)
	{
		static constexpr const char *names[menu::repair_parts] = {"truck engine", "truck transmission", "truck cabin",
			"truck chassis", "truck wheels", "trailer body", "trailer chassis", "trailer wheels", "cargo"};
		const bool wear = request.type == menu::action::repair_wear || request.type == menu::action::repair_all_wear;
		const bool all = request.type == menu::action::repair_all_wear || request.type == menu::action::repair_all_damage;
		char message[128]{};
		sprintf_s(message, "TruckerToolbox: repaired %s of %s", wear ? "wear" : "damage",
			all ? "all parts" : names[request.value]);
		game_log(SCS_LOG_TYPE_message, message);
	}

	void set_settings_saved(const bool saved)
	{
		settings_saved = saved;
		if (!settings_saved)
		{
			game_log(SCS_LOG_TYPE_warning, "TruckerToolbox could not write TruckerToolbox.ini next to the DLL.");
		}
	}

	void save_settings(const bool rebuild_file = false)
	{
		save_pending = false;
		set_settings_saved(rebuild_file ? settings::rebuild(current_settings) : settings::save(current_settings));
	}

	void load_settings()
	{
		save_pending = false;
		settings_saved = true;
		const settings::load_result result = settings::load(current_settings);
		if (result == settings::load_result::invalid_value)
		{
			game_log(SCS_LOG_TYPE_warning,
				"TruckerToolbox.ini contains an invalid value. The default is used for this setting.");
		}
		// Missing entries are added and invalid values are replaced by the default.
		if (result != settings::load_result::loaded)
		{
			save_settings();
		}
		if (settings_saved)
		{
			set_settings_saved(settings::remove_unknown_entries());
		}
	}

	void change_settings(const settings::values &new_settings)
	{
		current_settings = new_settings;
		// The keys of a new hotkey are still held down and must not close the menu.
		hotkeys_down.fill(true);
		save_pending = true;
		save_time = GetTickCount64() + save_delay;
	}

	// The file is also rebuilt if all settings already have their default values, because
	// it can contain entries of earlier versions.
	void reset_settings()
	{
		settings::values defaults;
		// This is not a setting, it depends on the low beam.
		defaults.night_map_mode = current_settings.night_map_mode;
		change_settings(defaults);
		save_settings(true);
	}

	bool start_refueling(const menu::request &request)
	{
		refueling::order order;
		order.target = request.value;
		order.cost = request.cost;
		order.duration = request.duration;
		order.time_lapse = current_settings.time_lapse != settings::time_lapse_speed::off;
		return (request.cost == 0 || money_supported) && (request.duration == 0 || memory_addresses_found)
			&& refueling::start(order);
	}

	void log_refueling()
	{
		log_fuel();
		const refueling::result &result = refueling::last_result();
		if (result.cost > 0 || result.duration > 0)
		{
			char message[128]{};
			sprintf_s(message, "TruckerToolbox: refueling cost %u EUR and took %u.%u seconds", result.cost,
				result.duration / 10, result.duration % 10);
			game_log(SCS_LOG_TYPE_message, message);
		}
	}

	bool can_open_job_list()
	{
		return jobs::can_show_list() && truck_configured && !game_paused;
	}

	bool can_select_on_map()
	{
		return map_selection::is_supported() && !map_selection::is_active() && truck_configured && !game_paused;
	}

	void update_jobs()
	{
		if (!jobs::update_list())
		{
			game_log(SCS_LOG_TYPE_warning, "TruckerToolbox could not filter the list of the jobs.");
		}
		if (map_selection::is_active())
		{
			// The job planner needs the places again after the selection.
			return;
		}
		if (!menu::is_job_planner_open())
		{
			jobs::unload();
			return;
		}
		const unsigned int before = jobs::current().number;
		jobs::update();
		const jobs::result &job = jobs::current();
		if (job.number != before)
		{
			static constexpr const char *names[jobs::kind_count] = {"freight market", "cargo market", "bus line", "tourist trip", "quick job for a car",
				"dispatch market"};
			char message[128]{};
			sprintf_s(message, "TruckerToolbox: created a job, %s, %u km", names[static_cast<int>(job.type)], job.distance);
			game_log(SCS_LOG_TYPE_message, message);
		}
	}

	std::wstring translate(const char *text);

	void apply_menu_request()
	{
		const menu::request request = menu::take_request();
		if (request.type == menu::action::none)
		{
			return;
		}
		if (request.type == menu::action::change_settings)
		{
			change_settings(request.options);
			return;
		}
		if (request.type == menu::action::reset_settings)
		{
			reset_settings();
			return;
		}

		if (request.type == menu::action::set_wipers)
		{
			// Moving the slider changes the speed many times, so it is not logged.
			wipers::change(static_cast<int>(request.value));
			return;
		}

		if (request.type == menu::action::switch_auxiliary_light)
		{
			if (!game_memory::switch_auxiliary_light(memory_addresses, request.value == vehicle::roof, request.other_value != 0))
			{
				game_log(SCS_LOG_TYPE_warning, "TruckerToolbox could not switch the auxiliary lights.");
			}
			return;
		}

		if (request.type == menu::action::load_jobs)
		{
			jobs::load(translate);
			return;
		}

		if (request.type == menu::action::create_job)
		{
			jobs::start(request.job);
			return;
		}

		if (request.type == menu::action::cancel_job)
		{
			jobs::stop();
			return;
		}

		if (request.type == menu::action::show_job_list)
		{
			const bool opened = can_open_job_list() && jobs::show_list();
			// The menu closes, as for every menu of the game.
			game_menu_opened = game_menu_opened || opened;
			game_log(opened ? SCS_LOG_TYPE_message : SCS_LOG_TYPE_warning,
				opened ? "TruckerToolbox: opened the list of the jobs" : "TruckerToolbox could not open the list of the jobs.");
			return;
		}

		if (request.type == menu::action::select_on_map)
		{
			const bool opened = can_select_on_map() && map_selection::open();
			// The menu closes, as for every menu of the game.
			game_menu_opened = game_menu_opened || opened;
			if (!opened)
			{
				game_log(SCS_LOG_TYPE_warning, "TruckerToolbox could not open the map.");
			}
			return;
		}

		if (request.type == menu::action::cancel_time_lapse)
		{
			game_clock::cancel_time_lapse();
			return;
		}

		if (request.type == menu::action::stop_refueling)
		{
			refueling::stop();
			return;
		}

		if (request.type == menu::action::open_workshop)
		{
			const bool opened = can_open_workshop() && game_memory::open_workshop(memory_addresses);
			// The menu closes, as for every menu of the game.
			game_menu_opened = game_menu_opened || opened;
			game_log(opened ? SCS_LOG_TYPE_message : SCS_LOG_TYPE_warning,
				opened ? "TruckerToolbox: opened the workshop" : "TruckerToolbox could not open the workshop.");
			return;
		}

		if (request.type == menu::action::leave_vehicle || request.type == menu::action::enter_vehicle)
		{
			apply_walking(request.type == menu::action::leave_vehicle);
			return;
		}

		if (request.type == menu::action::stand_up)
		{
			request_standing();
			return;
		}

		bool applied = false;
		if (request.type == menu::action::refuel || request.type == menu::action::drain)
		{
			applied = start_refueling(request);
		}
		else if (is_repair(request.type))
		{
			applied = apply_repair(request);
		}
		else if (is_tuning(request.type))
		{
			applied = apply_tuning(request);
		}
		else if (memory_addresses_found)
		{
			switch (request.type)
			{
			case menu::action::set_time:
				applied = game_clock::set_time(request.value);
				break;
			case menu::action::start_time_lapse:
				applied = game_clock::start_time_lapse(request.value);
				break;
			case menu::action::set_weather:
				applied = set_weather(request.value);
				break;
			case menu::action::set_skybox:
				applied = game_memory::set_skybox(memory_addresses, request.value);
				break;
			default:
				break;
			}
		}
		if (!applied)
		{
			game_log(SCS_LOG_TYPE_warning, "TruckerToolbox could not apply the change in the current game state.");
			return;
		}
		if (is_tuning(request.type))
		{
			// Moving a slider changes the values many times.
			return;
		}
		if (request.type == menu::action::refuel || request.type == menu::action::drain)
		{
			// The new level is logged when it is reached.
			return;
		}
		if (is_repair(request.type))
		{
			log_repair(request);
		}
		// The time is logged as soon as it has changed.
		else if (request.type != menu::action::set_time && request.type != menu::action::start_time_lapse)
		{
			log_memory_state();
		}
	}

	void update_drunk_passengers()
	{
		const bool in_bus = current_vehicle_class() == vehicle_class::bus;
		drunk::update(in_bus ? current_settings.drunk_passengers : settings::drunk_level::off, is_moving(), game_paused);
	}

	// The driver sleeps for the time that was skipped or that charging took, if this is switched on. Refueling
	// does not take long enough.
	void sleep_after_change()
	{
		const std::uint32_t minutes = game_clock::passed_minutes();
		const bool refueled = game_clock::was_advanced() && !refueling::current().electric;
		if (!sleep_supported || !current_settings.sleep || minutes == 0 || refueled)
		{
			return;
		}
		game_memory::driver_state before;
		game_memory::driver_state after;
		if (!game_memory::let_driver_sleep(memory_addresses, minutes, before, after))
		{
			game_log(SCS_LOG_TYPE_warning, "TruckerToolbox could not let the driver sleep in the current game state.");
			return;
		}
		char message[160]{};
		sprintf_s(message, "TruckerToolbox: slept for %u min, fatigue %u -> %u min, time since the last break %u -> %u min.",
			minutes, before.fatigue, after.fatigue, before.working, after.working);
		game_log(SCS_LOG_TYPE_message, message);
	}

	void update_clock()
	{
		const double speed =
			settings::minutes_per_second(current_settings.time_lapse, current_settings.time_lapse_duration);
		const game_clock::event event = game_clock::update(speed, game_paused);
		if (event == game_clock::event::changed)
		{
			sleep_after_change();
			log_memory_state();
		}
		else if (event == game_clock::event::interrupted)
		{
			game_log(SCS_LOG_TYPE_message, "TruckerToolbox: time lapse stopped, the time was changed by the game.");
		}
		if (refueling::update(event == game_clock::event::interrupted, game_paused))
		{
			log_refueling();
		}
	}

	// Replaces the keys in a text of the game, for example 560 @@hp@@. Units are shown in the
	// language of the menu, names only exist in the language of the game.
	std::wstring translate(const char *const text)
	{
		using languages::text_id;
		const auto localized = [](const text_id id) { return languages::text(id, current_settings.menu_language); };
		const std::pair<const char *, const wchar_t *> units[] = {{"dg", localized(text_id::common_digit_separator)},
			{"hp", localized(text_id::tuning_horsepower)}, {"kw", L"kW"}, {"nm", L"Nm"},
			{"rpm", localized(text_id::tuning_revolutions_per_minute)}};
		std::string rest = text;
		std::wstring result;
		while (true)
		{
			const size_t start = rest.find("@@");
			const size_t end = start == std::string::npos ? start : rest.find("@@", start + 2);
			if (end == std::string::npos)
			{
				return result + to_wide(rest.c_str());
			}
			const std::string key = rest.substr(start + 2, end - start - 2);
			const auto unit = std::find_if(std::begin(units), std::end(units),
				[&key](const std::pair<const char *, const wchar_t *> &entry) { return key == entry.first; });
			char replacement[game_memory::max_text_length]{};
			result += to_wide(rest.substr(0, start).c_str());
			if (unit != std::end(units))
			{
				result += unit->second;
			}
			else if (game_memory::find_text(memory_addresses, key.c_str(), replacement))
			{
				result += to_wide(replacement);
			}
			rest.erase(0, end + 2);
		}
	}

	// The number as it is written in the texts of the game.
	std::string number_key(const int number)
	{
		std::string text = std::to_string(number);
		if (text.size() > 3)
		{
			text.insert(text.size() - 3, "@@dg@@");
		}
		return text;
	}

	// The texts of the game describe the engine as it was built.
	void show_tuned_engine(const tuning::state &engine, menu::state &result)
	{
		const std::string speeds = number_key(engine.first_speed)
			+ (engine.last_speed > engine.first_speed ? "-" + number_key(engine.last_speed) : "") + " @@rpm@@";
		result.engine_speeds = translate(speeds.c_str());
		result.data.power = translate((number_key(engine.power) + " @@hp@@ ("
			+ std::to_string(tuning::to_kilowatts(engine.power)) + "@@kw@@)").c_str());
		result.data.torque = translate((number_key(engine.torque) + " @@nm@@ / " + speeds).c_str());
	}

	vehicle::lights read_lights()
	{
		const widget::lamps lamps = widget::current_lamps();
		vehicle::lights result;
		result.mode = low_beam_selected ? vehicle::light_mode::low_beam
			: lamps.parking_lights ? vehicle::light_mode::parking : vehicle::light_mode::off;
		result.high_beam = lamps.high_beam;
		result.hazard_warning = lamps.hazard;
		result.beacon = lamps.beacon;
		game_memory::auxiliary_lights auxiliary;
		if (auxiliary_lights_supported && game_memory::read_auxiliary_lights(memory_addresses, auxiliary))
		{
			result.auxiliary[vehicle::front] = {auxiliary.front.mounted, auxiliary.front.selected};
			result.auxiliary[vehicle::roof] = {auxiliary.roof.mounted, auxiliary.roof.selected};
		}
		return result;
	}

	void read_parts(menu::state &state)
	{
		menu::vehicle_data &data = state.data;
		game_memory::part_texts parts;
		if (!game_memory::read_part_texts(memory_addresses, parts))
		{
			return;
		}
		const auto text = [&parts](const game_memory::part_text part)
		{
			return translate(parts.texts[static_cast<int>(part)]);
		};
		data.chassis = text(game_memory::part_text::chassis);
		data.cabin = text(game_memory::part_text::cabin);
		data.power = text(game_memory::part_text::power);
		data.torque = text(game_memory::part_text::torque);
		const std::wstring range = text(game_memory::part_text::torque_range);
		if (!data.torque.empty() && !range.empty())
		{
			data.torque += L" / " + range;
		}
		state.engine_speeds = range;
		data.transmission = text(game_memory::part_text::transmission);
	}

	int variable_value(const std::uint8_t *const variable)
	{
		// The game keeps the number of some options as a float and of others as an integer, but the text is always the same.
		float value = 0;
		float saved = 0;
		return variable && game_memory::read_variable(variable, value, saved) && std::isfinite(saved)
			? static_cast<int>(saved) : 0;
	}

	units::options read_units()
	{
		units::options result;
		result.game = game;
		result.currency = variable_value(widget_variables.currency);
		result.miles = variable_value(widget_variables.miles) != 0;
		result.fahrenheit = variable_value(widget_variables.fahrenheit) != 0;
		result.psi = variable_value(widget_variables.psi) != 0;
		const auto is_weight = [](const char *const text)
		{
			return widget_variables.weight && game_memory::is_variable_text(widget_variables.weight, text);
		};
		result.weight = is_weight("lb_only") ? units::weight_unit::pounds : is_weight("lb_short") ? units::weight_unit::short_tons
			: is_weight("lb") ? units::weight_unit::long_tons : units::weight_unit::metric;
		const int volume = variable_value(widget_variables.volume);
		result.volume = volume == 1 ? units::volume_unit::us_gallons : volume == 2 ? units::volume_unit::uk_gallons
			: units::volume_unit::liters;
		const int consumption = variable_value(widget_variables.consumption);
		result.consumption = consumption >= 1 && consumption <= 3 ? static_cast<units::consumption_unit>(consumption)
			: units::consumption_unit::standard;
		return result;
	}

	menu::state read_menu_state()
	{
		menu::state result;
		result.supported = memory_addresses_found;
		result.time_available = game_time_available;
		result.minute_of_day = game_time_minutes % (24 * 60);

		game_memory::state state;
		if (memory_addresses_found && game_memory::read_state(memory_addresses, state))
		{
			result.time_changeable = true;
			// The telemetry reports a changed time one frame later.
			result.minute_of_day = state.economy_minutes % (24 * 60);
			result.environment_available = state.skybox_available;
			result.weather = state.current_weather;
			result.snow_supported = snow::is_supported();
			float temperature = 0;
			result.temperature_available = state.skybox_available && snow::is_supported()
				&& game_memory::read_temperature(memory_addresses, temperature)
				&& std::isfinite(temperature) && std::abs(temperature) < 1000;
			result.temperature = result.temperature_available ? static_cast<int>(std::lround(temperature)) : 0;
			// Some regions are always cold enough for snow.
			result.snowing = snow::is_active() || (result.temperature_available && temperature <= 0);
			result.skybox_index = static_cast<unsigned int>(state.skybox_index);
			result.skybox_count = static_cast<unsigned int>(state.skybox_count);
		}

		result.sleep_supported = sleep_supported;
		result.time_lapse_supported = time_lapse_supported;
		result.time_lapse_active = game_clock::is_time_lapse_active();
		if (result.time_lapse_active)
		{
			result.minute_of_day = game_clock::time_lapse_minute();
			result.time_lapse_target = game_clock::time_lapse_target();
			result.time_lapse_skippable = game_clock::can_only_be_skipped();
			result.time_lapse_seconds = static_cast<unsigned int>(std::ceil(game_clock::time_lapse_remaining(
				settings::minutes_per_second(current_settings.time_lapse, current_settings.time_lapse_duration))));
		}

		game_memory::fuel_state fuel;
		result.fuel_supported = fuel_address_found;
		if (fuel_address_found && game_memory::read_fuel(memory_addresses, fuel))
		{
			result.fuel_available = true;
			result.fuel_amount = static_cast<unsigned int>(fuel.amount + 0.5f);
			result.fuel_capacity = static_cast<unsigned int>(fuel.capacity + 0.5f);
			result.electric = fuel.electric;
		}
		result.refueling = refueling::current();
		std::int64_t money = 0;
		if (money_supported && game_memory::read_money(memory_addresses, money))
		{
			result.money_available = true;
			result.money = money;
		}

		game_memory::damage_state damage;
		if (repair_addresses_found && game_memory::read_damage(memory_addresses, damage))
		{
			result.truck_available = damage.truck_available;
			result.trailer_count = damage.trailer_count;
			for (int part = 0; part < menu::truck_parts + menu::trailer_parts; ++part)
			{
				result.wear[part] = to_tenths_of_percent(damage.wear[part]);
				result.damage[part] = to_tenths_of_percent(damage.damage[part]);
			}
		}
		result.cargo_loaded = cargo_loaded;
		result.cargo_name = cargo_name;
		result.damage[menu::repair_parts - 1] = cargo_damage;
		result.repair_supported = repair_addresses_found;
		result.protection_supported = protection::is_supported();
		result.workshop_supported = workshop_supported;
		result.workshop_available = can_open_workshop();
		result.walking_supported = walking::is_supported();
		result.walking = walking::is_active();
		result.leaving_available = can_leave_vehicle();
		result.standing_supported = walking::is_standing_supported();
		result.standing = walking::is_standing();
		result.game = game;
		result.units = read_units();
		result.currencies_loaded = widget::loaded_assets() != nullptr;
		result.vehicle_type = current_vehicle_class();
		// A car is too low for it.
		result.standing_possible = result.vehicle_type != vehicle_class::car && (!result.standing_supported || !interior::is_unavailable()
			|| interior::current_status(current_interior()) != interior::status::unavailable);
		result.vehicle_supported = vehicle::is_supported();
		result.truck_configured = truck_configured;
		result.trailer_connected = trailer_connected;
		result.truck_axle_liftable = truck_axle_liftable;
		result.trailer_axle_liftable =
			std::find(trailer_axles_liftable.begin(), trailer_axles_liftable.end(), true) != trailer_axles_liftable.end();
		result.truck_axle_lifted = truck_axle_lifted;
		result.trailer_axle_lifted = trailer_axle_lifted;
		result.differential_locked = differential_locked;
		result.lights = read_lights();
		result.auxiliary_lights_supported = auxiliary_lights_supported;
		result.wipers_supported = wipers::is_supported();
		result.wipers = wipers::current();
		result.data = vehicle_data;
		read_parts(result);
		result.tuning_supported = tuning_supported;
		result.engine = tuning::current();
		result.gearbox_supported = gearbox_supported;
		result.gearbox = gearbox::current();
		result.cruising_speed = static_cast<int>(
			gearbox::engine_speed(turns_per_meter(), gearbox::highway_speed(result.vehicle_type), result.gearbox.ratio) + 0.5f);
		result.single_gear = has_single_gear();
		result.shifting = shifting::current();
		result.shifting.available = result.shifting.available && !result.single_gear;
		result.response_supported = response::is_supported();
		result.turbo = response::current(response::setting::turbo);
		result.shift_time = response::current(response::setting::shift_time);
		result.shift_time.available = result.shift_time.available && !result.single_gear;
		result.grip_supported = grip::is_supported();
		result.grip = grip::current();
		result.suspension_supported = suspension::is_supported();
		result.bus_lowering_supported = bus_lowering_supported;
		result.suspension = suspension::current();
		result.axle_presets = gearbox::calculate_presets(result.gearbox, result.engine, turns_per_meter(),
			result.vehicle_type, result.electric);
		if (result.engine.available && (result.engine.tuned || result.engine_speeds.empty()))
		{
			show_tuned_engine(result.engine, result);
		}
		result.options = current_settings;
		result.vegetation_supported = vegetation::is_supported();
		result.vegetation = vegetation::current();
		result.mirrors_supported = mirrors::is_supported();
		result.mirrors_available = mirrors::is_available();
		result.mirror_widgets_supported = mirror_widgets::is_supported();
		result.mirror_widgets_available = mirror_widgets::is_available();
		result.reversing_camera_supported = reversing_camera::is_supported();
		result.reversing_display_missing = reversing_camera::is_display_missing();
		result.navigation_supported = navigation::is_supported();
		result.navigation_available = navigation::is_available();
		result.map_zoom_supported = map_zoom::is_supported();
		result.map_zoom = map_zoom::current();
		result.map_colors_supported = map_colors::is_supported();
		result.map_colors = map_colors::current();
		result.headlights_supported = headlights::is_supported();
		result.headlights = headlights::current();
		result.daytime_lights_supported = daytime_lights::is_supported();
		result.daytime_lights = daytime_lights::current();
		result.ambient_lights_supported = ambient_lights::is_supported();
		result.ambient_lights = ambient_lights::current();
		result.beacons_supported = beacons::is_supported();
		result.beacons = beacons::current();
		result.matrix_lights_supported = matrix_lights::is_supported();
		result.matrix_lights = matrix_lights::current();
		result.cornering_lights_supported = cornering_lights::is_supported();
		result.cornering_lights = cornering_lights::current();
		result.barriers_supported = barriers::is_supported();
		result.map_mode_supported = map_mode::is_supported();
		result.road_blocks_supported = road_blocks::is_supported();
		result.toll_gates_supported = toll_gates::is_supported();
		result.rewards_supported = rewards::is_supported();
		result.car_rewards_supported = car_rewards_supported;
		result.rewards = rewards::current();
		result.passengers_supported = passengers::is_supported();
		result.passengers = passengers::current();
		result.drunk_passengers_supported = drunk::is_supported();
		result.traffic_supported = traffic::is_supported();
		result.traffic = traffic::current();
		result.road_events_supported = road_events::is_supported();
		result.jobs_supported = jobs::is_supported(jobs::kind::freight);
		result.market_jobs_supported = jobs::is_supported(jobs::kind::market);
		result.bus_jobs_supported = jobs::is_supported(jobs::kind::line);
		result.car_jobs_supported = jobs::is_supported(jobs::kind::car_quick);
		result.job_list_supported = jobs::can_show_list();
		result.job_list_available = can_open_job_list();
		result.map_selection_supported = map_selection::is_supported();
		result.map_selection_available = can_select_on_map();
		result.coaches_missing = dlc::is_coaches_missing() && result.vehicle_type != vehicle_class::bus;
		result.widget_failed = widget::current_asset_state() == widget::asset_state::failed;
		result.navi_supported = navi::is_supported();
		result.widget_view_supported = view_supported;
		result.settings_saved = settings_saved;
		return result;
	}

	widget::comfort read_comfort()
	{
		widget::comfort result;
		game_memory::passenger_force force;
		if (!passenger_force_supported || !game_memory::read_passenger_force(memory_addresses, force))
		{
			return result;
		}
		constexpr float gravity = 9.81f;
		// The driver is pressed into the opposite direction.
		const auto part = [](const float value, const float limit)
		{
			return limit > 0 ? (std::min)((std::max)(-value / limit, -1.0f), 1.0f) : 0;
		};
		result.available = true;
		result.side = -force.side / gravity;
		result.back = -force.back / gravity;
		result.side_part = part(force.side, force.side_limit);
		result.back_part = part(force.back, force.back_limit);
		result.close_to_limit = force.close_to_limit;
		result.limit_exceeded = force.limit_exceeded;
		return result;
	}

	widget::data read_widget_data()
	{
		widget::data result;
		result.time_available = game_time_available;
		result.minutes = game_time_minutes;
		result.speed = vehicle_speed;
		result.fuel = vehicle_data.fuel_amount;
		result.fuel_capacity = vehicle_data.fuel_capacity;
		game_memory::fuel_state fuel;
		result.electric = fuel_address_found && game_memory::read_fuel(memory_addresses, fuel) && fuel.electric;
		result.vehicle_type = current_vehicle_class();
		result.low_beam = low_beam_lit;
		result.differential_lock = differential_locked;
		result.cargo_loaded = cargo_loaded;
		result.cargo_damage = cargo_damage / 1000.0f;
		std::int64_t money = 0;
		result.money_available = money_supported && game_memory::read_money(memory_addresses, money);
		result.money = money;
		result.units = read_units();
		result.rest_available = variable_value(widget_variables.fatigue) != 0;
		result.break_available = variable_value(widget_variables.mandatory_break) != 0;
		result.assistants_available = widget_variables.following_distance && widget_variables.lane_assistant;
		result.following_distance = variable_value(widget_variables.following_distance);
		result.lane_assistant = variable_value(widget_variables.lane_assistant) > 0;
		result.active_lane_assistant = active_lane_assistant_supported
			&& game_memory::is_active_lane_assistant_on(memory_addresses);
		game_memory::engine_brake_state engine_brake;
		if (engine_brake_supported && game_memory::read_engine_brake(memory_addresses, engine_brake))
		{
			result.engine_brake_available = true;
			result.engine_brake_working = engine_brake.active;
			result.engine_brake_level = engine_brake.level;
			result.engine_brake_steps = engine_brake.steps;
		}
		result.passengers = read_comfort();
		game_memory::bus_schedule schedule;
		if (bus_schedule_supported && game_memory::read_bus_schedule(memory_addresses,
			variable_value(widget_variables.gradual_schedule) != 0, schedule))
		{
			result.timetable = {true, schedule.reserve, schedule.departure, schedule.distance, schedule.driving_time};
		}
		widget::read_telemetry(result);
		SYSTEMTIME now{};
		GetLocalTime(&now);
		result.real_time = now.wHour * 60 + now.wMinute;
		return result;
	}

	widget::camera_view read_camera_view()
	{
		bool inside = false;
		return !view_supported || !game_memory::read_view(memory_addresses, inside) ? widget::camera_view::unknown
			: inside ? widget::camera_view::inside : widget::camera_view::outside;
	}

	void update_widget()
	{
		widget::menu_state menu_windows;
		menu_windows.open = menu::is_visible();
		menu_windows.framed = menu::is_widget_tab_visible();
		menu_windows.window = menu::window();
		menu_windows.focus = menu::focus();
		menu_windows.game = menu::game();
		const bool needed = menu_windows.open || std::any_of(current_settings.widgets.begin(), current_settings.widgets.end(),
			[](const settings::widget_options &options) { return options.visibility != settings::widget_visibility::off; });
		widget::update(current_settings.widgets, current_settings.navi, needed ? read_widget_data() : widget::data(),
			current_settings.menu_language, !game_paused && truck_configured, read_camera_view(), menu_windows);
	}

	bool is_key_down(const int key)
	{
		return (GetAsyncKeyState(key) & 0x8000) != 0;
	}

	unsigned int held_modifiers()
	{
		return (is_key_down(VK_CONTROL) ? settings::modifier_control : 0)
			| (is_key_down(VK_SHIFT) ? settings::modifier_shift : 0)
			| (is_key_down(VK_MENU) ? settings::modifier_alt : 0);
	}

	// The keys are read globally, so other programs may be in use.
	bool is_game_in_foreground()
	{
		DWORD process = 0;
		GetWindowThreadProcessId(GetForegroundWindow(), &process);
		return process == GetCurrentProcessId();
	}

	// Without its game controller, the menu could not be opened anymore.
	bool is_default_hotkey_needed()
	{
		const settings::hotkey *const items = current_settings.hotkeys.items;
		return std::none_of(items, items + settings::menu_hotkey_count, [](const settings::hotkey &item)
			{ return item.is_assigned() && (item.device == 0 || controllers::is_connected(item.device)); });
	}

	// Must be called once per frame. Exactly the modifiers of the hotkey have to be
	// held when the key goes down.
	bool is_hotkey_pressed(const settings::hotkey &combination, bool &was_down)
	{
		const bool is_down = combination.is_assigned() && (combination.device != 0
			? controllers::is_down({combination.device, combination.key}) : is_key_down(combination.key));
		const bool pressed = is_down && !was_down && (combination.device != 0 || held_modifiers() == combination.modifiers);
		was_down = is_down;
		if (!pressed || menu::is_capturing_hotkey() || !is_game_in_foreground())
		{
			return false;
		}
		used_hotkey = combination.device == 0 ? combination.key : 0;
		return true;
	}

	bool is_hotkey_pressed(const settings::hotkey_use use)
	{
		return is_hotkey_pressed(current_settings.hotkeys[use], hotkeys_down[static_cast<int>(use)]);
	}

	bool is_menu_key_pressed()
	{
		bool pressed = false;
		for (int index = 0; index < settings::menu_hotkey_count; ++index)
		{
			pressed = is_hotkey_pressed(current_settings.hotkeys.items[index], hotkeys_down[index]) || pressed;
		}
		return is_hotkey_pressed(is_default_hotkey_needed() ? settings::values().hotkeys.items[0] : settings::hotkey(),
			hotkeys_down.back()) || pressed;
	}

	// The controllers are only read if they are needed.
	void read_controllers()
	{
		const settings::hotkey *const items = current_settings.hotkeys.items;
		if (menu::are_hotkeys_visible() || std::any_of(items, items + settings::hotkey_count,
			[](const settings::hotkey &item) { return item.device != 0; }))
		{
			controllers::start();
		}
	}

	// The hotkeys for the vehicle. They do nothing if their function is not possible at the moment.
	void apply_hotkeys()
	{
		const bool walk = is_hotkey_pressed(settings::hotkey_use::walking);
		const bool stand = is_hotkey_pressed(settings::hotkey_use::standing);
		const bool slower = is_hotkey_pressed(settings::hotkey_use::wipers_slower);
		const bool faster = is_hotkey_pressed(settings::hotkey_use::wipers_faster);
		if (game_paused || !truck_configured)
		{
			return;
		}
		if (walk && (walking::is_active() || can_leave_vehicle()))
		{
			apply_walking(!walking::is_active() || walking::is_standing());
		}
		else if (stand && walking::is_standing())
		{
			apply_walking(false);
		}
		else if (stand)
		{
			request_standing();
		}
		if (slower != faster)
		{
			const int step = current_settings.wiper_step * wipers::stage_size / 10;
			wipers::step(faster ? step : -step);
		}
		else if (hotkeys_down[static_cast<int>(settings::hotkey_use::wipers_slower)]
			|| hotkeys_down[static_cast<int>(settings::hotkey_use::wipers_faster)])
		{
			wipers::hold_step();
		}
	}

	// The game reads its devices by itself as soon as its own window has the focus.
	void update_driving()
	{
		const HWND foreground_window = GetForegroundWindow();
		const bool drive_with_menu = menu::is_visible() && foreground_window == menu::focus() && !game_paused;
		if (drive_with_menu)
		{
			game_input::start_driving(menu::game());
		}
		else
		{
			game_input::stop_driving();
		}
		const bool keyboard_drives = drive_with_menu && !menu::is_typing();
		// The key that has opened or closed the menu must not reach the game again. If the
		// user has opened a menu of the game, the key for it must not close that menu.
		const bool focus_returned = driving_with_menu && !game_paused && foreground_window == menu::game();
		if ((keyboard_drives && !keyboard_with_menu) || focus_returned)
		{
			game_input::press_held_keys(menu::game(), used_hotkey);
		}
		driving_with_menu = drive_with_menu;
		keyboard_with_menu = keyboard_drives;
	}

	void update_low_beam()
	{
		low_beam_lit = low_beam_supported ? game_memory::is_low_beam_lit(memory_addresses) : low_beam_selected && electricity;
		if (low_beam_lit)
		{
			low_beam_lit_time = GetTickCount64();
		}
	}

	// How far the headlights are tilted up in this frame, in degrees.
	float headlight_tilt()
	{
		// Also prevents a jump after a long frame.
		constexpr ULONGLONG longest_frame = 100;
		const ULONGLONG time = GetTickCount64();
		const float seconds = (std::min)(time - headlight_tilt_time, longest_frame) / 1000.0f;
		headlight_tilt_time = time;
		return leveling::update(current_settings.headlight_leveling, {truck_configured, low_beam_lit, electricity, engine_running,
			game_paused, std::abs(vehicle_speed) * 3.6f}, seconds);
	}

	// Replaces the high beam by lights that do not dazzle other vehicles.
	void update_matrix_lights(const float tilt)
	{
		// More exact than GetTickCount64, because the speed of other vehicles is calculated from it.
		static std::chrono::steady_clock::time_point last_time;
		const std::chrono::steady_clock::time_point time = std::chrono::steady_clock::now();
		const float seconds = game_paused ? 0
			: (std::min)(std::chrono::duration<float>(time - last_time).count(), matrix_lights::longest_frame);
		last_time = time;
		const walking::vehicle_place vehicle = current_vehicle_place();
		if (!matrix_lights::update(current_settings.matrix_high_beam, {{vehicle.available, vehicle.x, vehicle.y, vehicle.z,
			vehicle.heading, vehicle.pitch, {vehicle.driver_x, vehicle.driver_y, vehicle.driver_z}}, tilt, game_paused, seconds, leveling::is_moving()}))
		{
			game_log(SCS_LOG_TYPE_warning, "TruckerToolbox could not create the matrix high beam for this vehicle.");
		}
	}

	// Selects the colors of the map for the day or for the night when the low beam goes on or off.
	// In between, the other ones can be selected in the menu.
	void select_map_mode()
	{
		if (!truck_configured)
		{
			map_mode_selected = false;
			return;
		}
		const bool engine_starting = electricity && !engine_running && GetTickCount64() - low_beam_lit_time < engine_start_time;
		if (!map_mode_selected || (map_mode_low_beam != low_beam_lit && (low_beam_lit || !engine_starting)))
		{
			current_settings.night_map_mode = low_beam_lit;
			map_mode_low_beam = low_beam_lit;
			map_mode_selected = true;
		}
	}

	SCSAPI_VOID telemetry_frame_start(const scs_event_t, const void *, const scs_context_t)
	{
		tuning::update(current_settings.realistic_tuning);
		gearbox::update(current_settings.realistic_tuning);
		response::update(current_settings.realistic_tuning);
		grip::update(current_settings.realistic_tuning, current_settings.trailer_grip);
		update_kneeling();
		suspension::update(current_settings.realistic_tuning, current_settings.trailer_height, game_paused);
		// The mode of the previous vehicle could not be changed in the menu anymore.
		if (shifting::current().is_tuned() && has_single_gear())
		{
			shifting::reset();
		}
		snow::update();
		apply_menu_request();
		read_controllers();
		apply_hotkeys();
		if (walking::is_escape_pressed(is_key_down(VK_ESCAPE), !menu::is_visible() && is_game_in_foreground()))
		{
			walking::enter_vehicle();
		}
		update_standing_request();
		if (!walking::update(!game_paused && truck_configured, !menu::is_visible(), current_vehicle_place()))
		{
			game_log(SCS_LOG_TYPE_warning, "TruckerToolbox could not move the player, who is back in the vehicle.");
		}
		wipers::update();
		protection::update(current_settings.no_damage, current_settings.no_wear);
		vegetation::update(current_settings.tree_distance, current_settings.grass_distance);
		mirrors::update(current_settings.realistic_mirrors);
		mirror_widgets::update(current_settings.mirror_widget_size, current_settings.mirror_widgets_in_corners);
		reversing_camera::update(truck_configured && current_vehicle_class() == vehicle_class::truck,
			current_settings.reversing_camera_truck, current_settings.reversing_camera_trailer, trailer_connected,
			fifth_wheel);
		navigation::update(current_settings.improved_navigation);
		if (map_zoom::update(current_settings.navigation_zoom, !game_paused))
		{
			// The step that the player has selected in the game replaces the distance.
			current_settings.navigation_zoom = 0;
			save_pending = true;
			save_time = GetTickCount64() + save_delay;
		}
		update_low_beam();
		select_map_mode();
		map_colors::update(current_settings.used_map_colors());
		const float tilt = headlight_tilt();
		headlights::update({current_settings.light_range, current_settings.light_brightness, current_settings.headlight_color,
			current_settings.headlight_angle, tilt, matrix_lights::is_active(),
			current_settings.matrix_high_beam.brightness});
		update_matrix_lights(tilt);
		if (!cornering_lights::update(current_settings.cornering_lights, {low_beam_lit, left_indicator, right_indicator,
			widget::current_lamps().hazard, reverse_light, steering, std::abs(vehicle_speed) * 3.6f}))
		{
			game_log(SCS_LOG_TYPE_warning, "TruckerToolbox could not create the cornering lights for this vehicle.");
		}
		daytime_lights::update(current_settings.daytime_color, current_settings.daytime_light_brightness);
		ambient_lights::update(current_settings.ambient_color, current_settings.ambient_light_brightness);
		beacons::update(current_settings.beacon_color);
		barriers::update(current_settings.barrier_dots, current_settings.barrier_color);
		map_mode::update(current_settings.map_overlay);
		road_blocks::update(current_settings.open_road_blocks);
		toll_gates::update(current_settings.open_toll_gates);
		rewards::update(current_settings.rewards);
		passengers::update(current_settings.passengers);
		update_jobs();
		update_drunk_passengers();
		traffic::update(current_settings.traffic_density);
		road_events::update(current_settings.events);
		update_clock();
		if (widget::take_positions(current_settings.widgets, current_settings.navi))
		{
			save_pending = true;
			save_time = GetTickCount64() + save_delay;
		}
		if (save_pending && GetTickCount64() >= save_time)
		{
			save_settings();
		}
		vehicle::update(menu::held_vehicle_control(), menu::game());

		const bool menu_key_pressed = is_menu_key_pressed();
		// The menu only opens while driving. An open menu is closed if the user opens one
		// of the game's menus.
		// Another program may be in use when the map is closed.
		const map_selection::result place = map_selection::update(game_paused || !is_game_in_foreground());
		const bool place_selected = place.state == map_selection::status::selected || place.state == map_selection::status::cancelled;
		if (place.state == map_selection::status::failed)
		{
			game_log(SCS_LOG_TYPE_warning, "TruckerToolbox could not use the map to select a place.");
		}
		const bool toggle_menu = menu::is_visible()
			? menu_key_pressed || game_menu_opened
			: (menu_key_pressed || place_selected) && !game_paused;
		game_menu_opened = false;
		if (toggle_menu || menu::is_visible())
		{
			menu::update(read_menu_state());
		}
		if (toggle_menu)
		{
			menu::toggle();
		}
		if (place_selected && menu::is_visible())
		{
			menu::resume_job_planner(place);
		}
		update_widget();
		update_driving();
	}

	// Undoes all changes in the game. Every part of the plugin that changes something has to be in this list.
	void shut_down()
	{
		widget::shutdown();
		navi::shutdown();
		menu::shutdown();
		tuning::shutdown();
		gearbox::shutdown();
		response::shutdown();
		grip::shutdown();
		suspension::shutdown();
		shifting::shutdown();
		wipers::shutdown();
		snow::shutdown();
		vegetation::shutdown();
		mirrors::shutdown();
		mirror_widgets::shutdown();
		reversing_camera::shutdown();
		navigation::shutdown();
		map_zoom::shutdown();
		map_colors::shutdown();
		cornering_lights::shutdown();
		matrix_lights::shutdown();
		headlights::shutdown();
		leveling::reset();
		daytime_lights::shutdown();
		ambient_lights::shutdown();
		beacons::shutdown();
		barriers::shutdown();
		map_mode::shutdown();
		road_blocks::shutdown();
		toll_gates::shutdown();
		walking::shutdown();
		interior::shutdown();
		rewards::shutdown();
		passengers::shutdown();
		map_selection::shutdown();
		jobs::shutdown();
		drunk::shutdown();
		traffic::shutdown();
		road_events::shutdown();
		protection::shutdown();
		refueling::shutdown();
		game_clock::shutdown();
		game_input::shutdown();
		controllers::stop();
		game_log = nullptr;
	}
}

SCSAPI_RESULT scs_telemetry_init(const scs_u32_t version, const scs_telemetry_init_params_t *const params)
{
	if (version != SCS_TELEMETRY_VERSION_1_00 && version != SCS_TELEMETRY_VERSION_1_01)
	{
		return SCS_RESULT_unsupported;
	}

	const auto *const version_params = static_cast<const scs_telemetry_init_params_v100_t *>(params);
	game_log = version_params->common.log;
	game = std::strcmp(version_params->common.game_id, SCS_GAME_ID_ATS) == 0 ? game_kind::ats : game_kind::ets2;
	hotkeys_down.fill(false);
	used_hotkey = 0;
	driving_with_menu = false;
	keyboard_with_menu = false;
	game_time_available = false;
	game_time_minutes = 0;
	map_mode_selected = false;
	load_settings();
	menu::initialize(log_menu_error);
	widget::initialize(log_widget_warning);

	memory_addresses_found = game_memory::find_addresses(GetModuleHandleW(nullptr), memory_addresses);
	game_log(memory_addresses_found ? SCS_LOG_TYPE_message : SCS_LOG_TYPE_warning,
		memory_addresses_found
			? "TruckerToolbox memory: addresses found."
			: "TruckerToolbox memory: addresses not found, this game version is not supported.");
	time_lapse_supported = memory_addresses_found
		&& game_memory::find_clock_address(GetModuleHandleW(nullptr), memory_addresses);
	if (!time_lapse_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: sky not found, the time lapse is not supported.");
	}
	sleep_supported = memory_addresses_found
		&& game_memory::is_sleep_supported(GetModuleHandleW(nullptr), memory_addresses);
	if (!sleep_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: sleep not found, the driver cannot sleep while the time is changed.");
	}
	game_clock::initialize(memory_addresses);
	fuel_address_found = game_memory::find_fuel_address(GetModuleHandleW(nullptr), memory_addresses);
	if (!fuel_address_found)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: fuel not found, refueling is not supported.");
	}
	refueling::initialize(memory_addresses, fuel_address_found);
	money_supported = memory_addresses_found
		&& game_memory::is_money_supported(GetModuleHandleW(nullptr), memory_addresses);
	if (!money_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: money not found, refueling with a price is not supported.");
	}
	repair_addresses_found = memory_addresses_found
		&& game_memory::find_repair_addresses(GetModuleHandleW(nullptr), memory_addresses);
	if (!repair_addresses_found)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: damage not found, repairing is not supported.");
	}
	workshop_supported = repair_addresses_found
		&& game_memory::find_workshop_addresses(GetModuleHandleW(nullptr), memory_addresses);
	if (!workshop_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: workshop not found, it cannot be opened.");
	}
	const bool protection_supported = repair_addresses_found
		&& game_memory::are_damage_factors_supported(GetModuleHandleW(nullptr), memory_addresses);
	if (!protection_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: damage factors not found, damage and wear cannot be prevented.");
	}
	protection::initialize(memory_addresses, protection_supported);

	if (!repair_addresses_found || !game_memory::find_part_addresses(GetModuleHandleW(nullptr), memory_addresses))
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: parts not found, the info tab does not show them.");
	}

	tuning_supported = repair_addresses_found
		&& game_memory::is_engine_supported(GetModuleHandleW(nullptr), memory_addresses);
	if (!tuning_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: engine not found, tuning is not supported.");
	}
	tuning::initialize(memory_addresses, tuning_supported);
	gearbox_supported = tuning_supported && game_memory::is_gearbox_supported(GetModuleHandleW(nullptr));
	if (!gearbox_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: gearbox not found, its tuning is not supported.");
	}
	gearbox::initialize(memory_addresses, gearbox_supported);
	const bool response_supported = gearbox_supported
		&& game_memory::is_response_supported(GetModuleHandleW(nullptr), memory_addresses);
	if (!response_supported)
	{
		game_log(SCS_LOG_TYPE_warning,
			"TruckerToolbox memory: turbocharger and shift time not found, they cannot be changed.");
	}
	response::initialize(memory_addresses, response_supported);
	const bool grip_supported = repair_addresses_found
		&& game_memory::find_grip_addresses(GetModuleHandleW(nullptr), memory_addresses);
	if (!grip_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: grip not found, it cannot be changed.");
	}
	grip::initialize(memory_addresses, grip_supported);
	const bool suspension_supported = repair_addresses_found
		&& game_memory::is_suspension_supported(GetModuleHandleW(nullptr));
	if (!suspension_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: suspension not found, it cannot be changed.");
	}
	suspension::initialize(memory_addresses, suspension_supported);
	const bool doors_supported = game_memory::are_entrance_doors_supported(GetModuleHandleW(nullptr));
	if (!doors_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: entrance doors not found, buses are not lowered.");
	}
	bus_lowering_supported = suspension_supported && doors_supported;
	std::uint8_t *const shift_mode = game_memory::find_shift_mode(GetModuleHandleW(nullptr));
	if (!shift_mode)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: shifting mode not found, it cannot be changed.");
	}
	shifting::initialize(shift_mode);
	const bool wipers_supported = game_memory::find_wiper_addresses(GetModuleHandleW(nullptr), memory_addresses);
	if (!wipers_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: wipers not found, their speed cannot be changed.");
	}
	wipers::initialize(memory_addresses, wipers_supported);
	auxiliary_lights_supported = repair_addresses_found
		&& game_memory::find_auxiliary_lights(GetModuleHandleW(nullptr), memory_addresses);
	if (!auxiliary_lights_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: auxiliary lights not found, they cannot be switched.");
	}
	const bool snow_supported = memory_addresses_found && game_memory::is_snow_supported(GetModuleHandleW(nullptr));
	if (!snow_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: temperature not found, snow is not supported.");
	}
	snow::initialize(memory_addresses, snow_supported);
	const bool vegetation_supported = memory_addresses_found
		&& game_memory::is_vegetation_supported(GetModuleHandleW(nullptr), memory_addresses);
	if (!vegetation_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: vegetation not found, its distances cannot be changed.");
	}
	vegetation::initialize(memory_addresses, vegetation_supported);
	const bool mirrors_supported = memory_addresses_found
		&& game_memory::are_mirrors_supported(GetModuleHandleW(nullptr), memory_addresses);
	if (!mirrors_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: mirrors not found, their field of view cannot be changed.");
	}
	mirrors::initialize(memory_addresses, mirrors_supported);

	const bool mirror_widgets_supported = memory_addresses_found
		&& game_memory::find_mirror_widget_addresses(GetModuleHandleW(nullptr), memory_addresses);
	if (!mirror_widgets_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: mirror widgets not found, their size and position cannot be changed.");
	}
	mirror_widgets::initialize(memory_addresses, mirror_widgets_supported);

	game_memory::navi_functions navi_functions;
	const bool navi_supported = memory_addresses_found
		&& game_memory::find_navi_addresses(GetModuleHandleW(nullptr), memory_addresses, navi_functions);
	if (!navi_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: map on the screen not found, the navi widget is not available.");
	}
	navi::initialize(navi_functions, navi_supported, log_widget_warning);
	const bool navigation_supported = memory_addresses_found
		&& game_memory::find_navigation_addresses(GetModuleHandleW(nullptr), memory_addresses);
	if (!navigation_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: navigation not found, its field of view cannot be changed.");
	}
	navigation::initialize(memory_addresses, navigation_supported);
	game_memory::reversing_functions reversing_functions;
	const bool reversing_supported = navi_supported && navigation_supported && repair_addresses_found
		&& game_memory::find_reversing_addresses(GetModuleHandleW(nullptr), memory_addresses, navi_functions, reversing_functions);
	if (!reversing_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: reversing camera not found, it is not available for trucks.");
	}
	reversing_camera::initialize(memory_addresses, reversing_functions, reversing_supported, log_widget_warning);
	const bool map_colors_supported = memory_addresses_found
		&& game_memory::find_map_color_addresses(GetModuleHandleW(nullptr), memory_addresses);
	if (!map_colors_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: map colors not found, they cannot be changed.");
	}
	const bool landscape_supported = map_colors_supported
		&& game_memory::find_landscape_addresses(GetModuleHandleW(nullptr), memory_addresses);
	if (map_colors_supported && !landscape_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: landscape colors not found, they cannot be changed.");
	}
	const bool map_zoom_supported = map_colors_supported
		&& game_memory::is_map_zoom_supported(GetModuleHandleW(nullptr));
	if (!map_zoom_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: map zoom not found, it cannot be changed.");
	}
	map_zoom::initialize(memory_addresses, map_zoom_supported);
	const bool map_arrow_supported = map_colors_supported
		&& game_memory::find_map_arrow_addresses(GetModuleHandleW(nullptr), memory_addresses)
		&& game_memory::find_texture_addresses(GetModuleHandleW(nullptr), memory_addresses);
	if (!map_arrow_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: arrow on the map not found, its color cannot be changed.");
	}
	map_colors::initialize(memory_addresses, map_colors_supported, landscape_supported, map_arrow_supported);
	const bool headlights_supported = memory_addresses_found
		&& game_memory::are_headlights_supported(GetModuleHandleW(nullptr), memory_addresses);
	if (!headlights_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: headlights not found, their light cannot be changed.");
	}
	headlights::initialize(memory_addresses, headlights_supported);
	const bool daytime_lights_supported = memory_addresses_found
		&& game_memory::find_lamp_addresses(GetModuleHandleW(nullptr), memory_addresses);
	if (!daytime_lights_supported)
	{
		game_log(SCS_LOG_TYPE_warning,
			"TruckerToolbox memory: daytime running lights not found, they cannot be changed.");
	}
	daytime_lights::initialize(memory_addresses, daytime_lights_supported);
	const bool ambient_lights_supported = memory_addresses_found
		&& game_memory::are_ambient_lights_supported(GetModuleHandleW(nullptr), memory_addresses);
	if (!ambient_lights_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: ambient lighting not found, it cannot be changed.");
	}
	ambient_lights::initialize(memory_addresses, ambient_lights_supported);
	const bool cornering_lights_supported = headlights_supported && ambient_lights_supported
		&& game_memory::find_cornering_light_addresses(GetModuleHandleW(nullptr), memory_addresses);
	if (!cornering_lights_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: lights of the vehicle not found, the cornering lights are not available.");
	}
	cornering_lights::initialize(memory_addresses, cornering_lights_supported);
	const bool matrix_lights_supported = cornering_lights_supported
		&& (map_arrow_supported || game_memory::find_texture_addresses(GetModuleHandleW(nullptr), memory_addresses))
		&& game_memory::find_matrix_light_addresses(GetModuleHandleW(nullptr), memory_addresses);
	if (!matrix_lights_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: other vehicles or the beams not found, the matrix high beam is not available.");
	}
	const bool high_beam_reaction_supported = matrix_lights_supported
		&& game_memory::is_high_beam_reaction_supported(GetModuleHandleW(nullptr));
	if (matrix_lights_supported && !high_beam_reaction_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: reaction to the high beam not found, oncoming vehicles flash their headlights.");
	}
	matrix_lights::initialize(memory_addresses, matrix_lights_supported, high_beam_reaction_supported);
	const bool sight_supported = matrix_lights_supported
		&& game_memory::find_sight_addresses(GetModuleHandleW(nullptr), memory_addresses);
	if (matrix_lights_supported && !sight_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: collision of the map not found, the matrix high beam also spares hidden vehicles.");
	}
	sight::initialize(memory_addresses, sight_supported);
	const bool beacons_supported = ambient_lights_supported
		&& game_memory::find_beacon_addresses(GetModuleHandleW(nullptr), memory_addresses);
	if (!beacons_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: beacons not found, their color cannot be changed.");
	}
	// The functions for materials are the same as for the arrow on the map.
	const bool beacon_glow_supported = beacons_supported && map_arrow_supported
		&& game_memory::are_flare_colors_supported(GetModuleHandleW(nullptr));
	if (beacons_supported && !beacon_glow_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: glow of the beacons not found, it only has the most similar color.");
	}
	beacons::initialize(memory_addresses, beacons_supported, beacon_glow_supported);
	// Both need the same functions of the game to show their own pictures.
	const bool barriers_supported = map_arrow_supported;
	if (!barriers_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: road barriers not found, their symbols cannot be changed.");
	}
	barriers::initialize(memory_addresses, barriers_supported, game);
	const bool map_mode_supported = game_memory::find_map_key_address(GetModuleHandleW(nullptr), memory_addresses);
	if (!map_mode_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: map key not found, the map mode cannot be changed.");
	}
	map_mode::initialize(memory_addresses, map_mode_supported);
	const bool road_blocks_supported = memory_addresses_found
		&& game_memory::find_road_block_addresses(GetModuleHandleW(nullptr), memory_addresses);
	if (!road_blocks_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: road blocks not found, they cannot be opened.");
	}
	road_blocks::initialize(memory_addresses, road_blocks_supported);
	// They are changed in the same way as the road blocks.
	const bool toll_gates_supported = road_blocks_supported
		&& game_memory::find_toll_gate_addresses(GetModuleHandleW(nullptr), memory_addresses);
	if (!toll_gates_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: toll and border gates not found, they cannot be opened.");
	}
	else if (!game_memory::find_gate_item_addresses(GetModuleHandleW(nullptr), memory_addresses))
	{
		game_log(SCS_LOG_TYPE_warning,
			"TruckerToolbox memory: gates at the lanes of borders not found, only the other toll and border gates can be opened.");
	}
	toll_gates::initialize(memory_addresses, toll_gates_supported);
	walking::initialize(memory_addresses, road_blocks_supported);
	if (!walking::is_supported())
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: camera for walking not found, the player cannot leave the vehicle.");
	}
	else if (!walking::is_standing_supported())
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: body of the walking camera not found, the player cannot stand up.");
	}
	const bool rewards_supported = memory_addresses_found
		&& game_memory::are_rewards_supported(GetModuleHandleW(nullptr), memory_addresses);
	if (!rewards_supported)
	{
		game_log(SCS_LOG_TYPE_warning,
			"TruckerToolbox memory: base values of jobs not found, the payout and the XP cannot be changed.");
	}
	car_rewards_supported = rewards_supported && game == game_kind::ats
		&& game_memory::are_car_rewards_supported(GetModuleHandleW(nullptr));
	if (rewards_supported && game == game_kind::ats && !car_rewards_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: base values of jobs for cars not found, their payout cannot be changed.");
	}
	rewards::initialize(memory_addresses, rewards_supported, game, car_rewards_supported);
	const bool passengers_supported = memory_addresses_found
		&& game_memory::are_passengers_supported(GetModuleHandleW(nullptr), memory_addresses);
	if (!passengers_supported)
	{
		game_log(SCS_LOG_TYPE_warning,
			"TruckerToolbox memory: reactions of passengers not found, their sensitivity cannot be changed.");
	}
	passengers::initialize(memory_addresses, passengers_supported);
	dlc::initialize(game);
	if (dlc::is_coaches_missing())
	{
		game_log(SCS_LOG_TYPE_message, "TruckerToolbox: the Coaches DLC is not installed, the functions for buses are not available.");
	}
	const HMODULE module = GetModuleHandleW(nullptr);
	const bool jobs_supported = memory_addresses_found && game_memory::find_job_addresses(module, memory_addresses);
	if (!jobs_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: jobs not found, the job planner is not supported.");
	}
	else if (!memory_addresses.item_positions)
	{
		game_log(SCS_LOG_TYPE_warning,
			"TruckerToolbox memory: positions of companies not found, the job planner cannot select the nearest one.");
	}
	const bool market_jobs_supported = jobs_supported && game_memory::find_cargo_market_address(module, memory_addresses);
	if (!market_jobs_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: cargo market not found, the job planner cannot create its jobs.");
	}
	const bool bus_jobs_supported = jobs_supported && game_memory::find_bus_job_addresses(module, memory_addresses);
	if (!bus_jobs_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: jobs for buses not found, the job planner cannot create them.");
	}
	const bool car_jobs_supported = game == game_kind::ats && jobs_supported && game_memory::find_car_job_addresses(module, memory_addresses);
	if (game == game_kind::ats && !car_jobs_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: jobs for cars not found, the job planner cannot create them.");
	}
	const bool job_list_supported = jobs_supported && workshop_supported && game_memory::find_job_list_addresses(module, memory_addresses);
	if (!job_list_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: lists of jobs not found, the job planner cannot open them.");
	}
	jobs::initialize(memory_addresses, jobs_supported, market_jobs_supported, bus_jobs_supported, car_jobs_supported,
		job_list_supported);
	const bool map_selection_supported = job_list_supported && game_memory::find_map_selection_addresses(module, memory_addresses);
	if (!map_selection_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: world map not found, the job planner cannot select a place on it.");
	}
	map_selection::initialize(memory_addresses, map_selection_supported);
	drunk::initialize(memory_addresses, game_memory::find_sound_address(GetModuleHandleW(nullptr), memory_addresses));
	if (!drunk::is_supported())
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: sound system not found, drunk passengers are not available.");
	}
	const bool traffic_supported = game_memory::find_traffic_addresses(GetModuleHandleW(nullptr), memory_addresses);
	if (!traffic_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: traffic not found, its density cannot be changed.");
	}
	traffic::initialize(memory_addresses, traffic_supported);
	const bool road_events_supported = game_memory::find_road_event_addresses(GetModuleHandleW(nullptr), memory_addresses);
	if (!road_events_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: road events not found, their frequency cannot be changed.");
	}
	road_events::initialize(memory_addresses, road_events_supported);

	widget_variables = game_memory::widget_variables();
	if (!game_memory::find_widget_variables(GetModuleHandleW(nullptr), widget_variables))
	{
		widget_variables = game_memory::widget_variables();
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: options of the game not found, all units are metric, and the widget shows no sleep, breaks and assistants.");
	}
	view_supported = memory_addresses_found && game_memory::is_view_supported(GetModuleHandleW(nullptr), memory_addresses);
	if (!view_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: view from inside or outside not found, the widgets are shown in both.");
	}
	active_lane_assistant_supported = memory_addresses_found
		&& game_memory::is_active_lane_assistant_supported(GetModuleHandleW(nullptr), memory_addresses);
	if (!active_lane_assistant_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: active lane assistant not found, the widget does not show whether it is on.");
	}
	low_beam_supported = memory_addresses_found
		&& game_memory::is_low_beam_supported(GetModuleHandleW(nullptr), memory_addresses);
	if (!low_beam_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: state of the low beam not found, automatic headlights are not recognized.");
	}
	engine_brake_supported = memory_addresses_found
		&& game_memory::is_engine_brake_supported(GetModuleHandleW(nullptr), memory_addresses);
	if (!engine_brake_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: engine brake not found, the widget does not show its steps.");
	}

	passenger_force_supported = passengers_supported && game_memory::is_passenger_force_supported(GetModuleHandleW(nullptr));
	if (!passenger_force_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: acceleration of a bus not found, the widget does not show when it is too high for the passengers.");
	}

	bus_schedule_supported = passengers_supported && game_memory::is_bus_schedule_supported(GetModuleHandleW(nullptr));
	if (!bus_schedule_supported)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox memory: schedule of a bus not found, the widget shows its route and its delay only partly.");
	}

	const scs_result_t channel_registration_result = version_params->register_for_channel(
		SCS_TELEMETRY_CHANNEL_game_time,
		SCS_U32_NIL,
		SCS_VALUE_TYPE_u32,
		SCS_TELEMETRY_CHANNEL_FLAG_each_frame | SCS_TELEMETRY_CHANNEL_FLAG_no_value,
		telemetry_game_time,
		nullptr);
	if (channel_registration_result != SCS_RESULT_ok)
	{
		game_log(SCS_LOG_TYPE_warning, "TruckerToolbox failed to register for the in-game time telemetry channel.");
	}

	if (!game_input::initialize(GetModuleHandleW(nullptr)))
	{
		game_log(SCS_LOG_TYPE_warning,
			"TruckerToolbox memory: input devices not found, steering wheels do not work while the menu is open.");
	}

	register_cargo(*version_params);
	register_vehicle(*version_params);
	register_pause(*version_params);
	register_widget(*version_params);

	const scs_result_t registration_result = version_params->register_for_event(
		SCS_TELEMETRY_EVENT_frame_start,
		telemetry_frame_start,
		nullptr);
	if (registration_result != SCS_RESULT_ok)
	{
		game_log(SCS_LOG_TYPE_error, "TruckerToolbox failed to register its telemetry callback.");
		shut_down();
		return registration_result;
	}

	char message[128]{};
	const settings::hotkey *const hotkeys = current_settings.hotkeys.items;
	const settings::hotkey &menu_key = *std::find_if(hotkeys, hotkeys + settings::menu_hotkey_count - 1,
		[](const settings::hotkey &item) { return item.is_assigned(); });
	sprintf_s(message, "TruckerToolbox " TRUCKERTOOLBOX_VERSION " loaded. Press %ls to open the menu.",
		settings::hotkey_text(menu_key, settings::language::english).c_str());
	game_log(SCS_LOG_TYPE_message, message);
	return SCS_RESULT_ok;
}

SCSAPI_VOID scs_telemetry_shutdown(void)
{
	apply_menu_request();
	if (save_pending)
	{
		save_settings();
	}
	shut_down();
}
