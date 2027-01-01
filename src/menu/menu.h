#pragma once

#include "game/vehicleclass.h"
#include "gameplay/jobcatalog.h"
#include "gameplay/mapselection.h"
#include "gameplay/passengers.h"
#include "gameplay/rewards.h"
#include "gameplay/traffic.h"
#include "graphics/ambientlights.h"
#include "graphics/beacons.h"
#include "graphics/corneringlights.h"
#include "graphics/daytimelights.h"
#include "graphics/headlights.h"
#include "graphics/mapcolors.h"
#include "graphics/mapzoom.h"
#include "graphics/matrixlights.h"
#include "graphics/vegetation.h"
#include "settings/settings.h"
#include "vehicle/gearbox.h"
#include "vehicle/grip.h"
#include "vehicle/refueling.h"
#include "vehicle/shifting.h"
#include "vehicle/response.h"
#include "vehicle/suspension.h"
#include "vehicle/tuning.h"
#include "vehicle/vehicle.h"
#include "vehicle/wipers.h"
#include "widget/units.h"

#include <Windows.h>

#include <array>
#include <limits>
#include <string>

// The menu window. All functions must be called from the thread that runs the
// telemetry callbacks. The menu never touches the game itself: it shows the
// state passed to update() and hands out user requests through take_request().
namespace menu
{
	enum class action
	{
		none,
		set_time,
		// Moves the sun and the sky to the given time before the time is changed.
		start_time_lapse,
		cancel_time_lapse,
		set_weather,
		set_skybox,
		refuel,
		// Lowers the fuel level, only if this is switched on in the settings.
		drain,
		// Keeps the level that was reached.
		stop_refueling,
		repair_wear,
		repair_damage,
		repair_all_wear,
		repair_all_damage,
		// Opens the screen that the game shows in a workshop.
		open_workshop,
		// The player walks around next to the vehicle, or returns to it.
		leave_vehicle,
		enter_vehicle,
		// The player walks around inside the vehicle. Sitting down is the same as entering it.
		stand_up,
		tune_power,
		tune_torque,
		// How fast the turbocharger builds up its pressure.
		tune_turbo,
		// Also resets the turbocharger.
		reset_engine,
		tune_axle,
		// Changes the axle ratio and the shifting mode.
		use_axle_preset,
		tune_shifting,
		tune_shift_time,
		// Also resets the shifting mode and the shift time.
		reset_gearbox,
		tune_tire_grip,
		reset_grip,
		// The other value contains a bit for each wheel.
		tune_suspension_height,
		tune_suspension_stiffness,
		// The value is one of suspension::movement.
		move_suspension,
		tune_suspension_speed,
		tune_suspension_travel,
		reset_suspension,
		// Also switches the wipers off.
		set_wipers,
		// The value is the place of the lights, the other value whether they are switched on.
		switch_auxiliary_light,
		// Reads the places for the job planner.
		load_jobs,
		create_job,
		// Ends the search for a job.
		cancel_job,
		// Opens the list of the game with the created job.
		show_job_list,
		// Opens the map of the game to select a place for the job planner.
		select_on_map,
		change_settings,
		// Restores the default settings and rebuilds the settings file.
		reset_settings
	};

	// For set_weather, after the two weather types of the game, sun and rain.
	constexpr unsigned int snow = 2;

	struct request
	{
		action type = action::none;
		// Minute of the day, weather index or menu::snow, zero-based skybox index, the amount of
		// fuel in the tank after refueling or draining, the index of the part to repair, or
		// the new power, torque, axle ratio in hundredths, shifting mode or speed of the wipers.
		unsigned int value = 0;
		// The new settings, only used by change_settings.
		settings::values options{};
		// The price in euros and the duration in tenths of a second, only used by refuel.
		unsigned int cost = 0;
		unsigned int duration = 0;
		// The torque for tune_power and the power for tune_torque, which should be kept, or
		// the shifting mode for use_axle_preset, or whether auxiliary lights are switched on.
		unsigned int other_value = 0;
		// Only used by create_job.
		jobs::criteria job;
	};

	// Parts 0 to 4 are the engine, transmission, cabin, chassis and wheels of the
	// truck, 5 to 7 the body, chassis and wheels of the trailer, 8 is the cargo.
	constexpr int truck_parts = 5;
	constexpr int trailer_parts = 3;
	constexpr int repair_parts = truck_parts + trailer_parts + 1;

	// Values that the telemetry has not reported.
	constexpr float unknown = std::numeric_limits<float>::quiet_NaN();

	// The values of the truck or bus shown in the info tab, in the units of the telemetry.
	struct vehicle_data
	{
		std::wstring brand;
		std::wstring model;
		std::wstring license_plate;
		float odometer = unknown;
		float air_pressure = unknown;
		float brake_temperature = unknown;
		// The amounts are in kWh for electric trucks.
		float fuel_amount = unknown;
		float fuel_capacity = unknown;
		float fuel_consumption = unknown;
		float fuel_range = unknown;
		float adblue_amount = unknown;
		float adblue_capacity = unknown;
		float oil_pressure = unknown;
		float oil_temperature = unknown;
		float water_temperature = unknown;
		float battery_voltage = unknown;
		// The parts of the truck. They come from the memory of the game, not from the telemetry.
		std::wstring chassis;
		std::wstring cabin;
		std::wstring power;
		std::wstring torque;
		std::wstring transmission;
	};

	struct state
	{
		bool supported = false;
		bool time_available = false;
		bool time_changeable = false;
		// The time shown in the sky while the time lapse is active.
		unsigned int minute_of_day = 0;
		// The driver can sleep while the time is set or passes because of charging.
		bool sleep_supported = false;
		bool time_lapse_supported = false;
		bool time_lapse_active = false;
		// Minute of the day, only valid while the time lapse is active.
		unsigned int time_lapse_target = 0;
		// The time passes because of refueling, so the time lapse cannot be canceled.
		bool time_lapse_skippable = false;
		// The real time until the time lapse ends, rounded up.
		unsigned int time_lapse_seconds = 0;
		bool environment_available = false;
		unsigned int weather = 0;
		bool snow_supported = false;
		// It snows instead of raining.
		bool snowing = false;
		// Outside, in whole degrees Celsius.
		bool temperature_available = false;
		int temperature = 0;
		unsigned int skybox_index = 0;
		unsigned int skybox_count = 0;
		bool fuel_supported = false;
		bool fuel_available = false;
		// In liters, or in kWh for electric trucks.
		unsigned int fuel_amount = 0;
		unsigned int fuel_capacity = 0;
		refueling::state refueling;
		bool electric = false;
		// The balance of the company in euros.
		bool money_available = false;
		long long money = 0;
		// In tenths of a percent. The highest values if there are several trailers.
		// Wear is permanent in the game. The cargo has no wear.
		std::array<int, repair_parts> wear{};
		std::array<int, repair_parts> damage{};
		bool truck_available = false;
		unsigned int trailer_count = 0;
		bool cargo_loaded = false;
		std::wstring cargo_name;
		bool repair_supported = false;
		// Damage and wear can be prevented.
		bool protection_supported = false;
		bool workshop_supported = false;
		// The vehicle is standing.
		bool workshop_available = false;
		bool walking_supported = false;
		// The player has left the vehicle. This is never saved.
		bool walking = false;
		// The vehicle is standing with its parking brake on, and the player is inside.
		bool leaving_available = false;
		bool standing_supported = false;
		// The player stands inside the vehicle.
		bool standing = false;
		// False after no place to stand was found in this vehicle.
		bool standing_possible = true;
		game_kind game = game_kind::ets2;
		units::options units;
		// Until then, amounts are shown in the first currency of the game.
		bool currencies_loaded = false;
		// The vehicle that the player drives.
		vehicle_class vehicle_type = vehicle_class::truck;
		bool vehicle_supported = false;
		bool truck_configured = false;
		bool trailer_connected = false;
		bool truck_axle_liftable = false;
		bool trailer_axle_liftable = false;
		bool truck_axle_lifted = false;
		bool trailer_axle_lifted = false;
		bool differential_locked = false;
		vehicle::lights lights;
		bool auxiliary_lights_supported = false;
		bool wipers_supported = false;
		wipers::state wipers;
		bool tuning_supported = false;
		tuning::state engine;
		// The engine speeds with the highest torque.
		std::wstring engine_speeds;
		bool gearbox_supported = false;
		gearbox::state gearbox;
		// The engine speed at 85 km/h, or 100 km/h for buses and cars, in the highest gear, or 0 if it is not known.
		int cruising_speed = 0;
		// 0 if a ratio is not known.
		gearbox::preset_ratios axle_presets{};
		// Not available for a gearbox with a single gear, which never shifts.
		shifting::state shifting;
		bool single_gear = false;
		bool response_supported = false;
		response::state turbo;
		response::state shift_time;
		bool grip_supported = false;
		grip::state grip;
		bool suspension_supported = false;
		bool bus_lowering_supported = false;
		suspension::state suspension;
		bool vegetation_supported = false;
		vegetation::state vegetation;
		bool mirrors_supported = false;
		bool mirrors_available = false;
		bool mirror_widgets_supported = false;
		bool mirror_widgets_available = false;
		bool reversing_camera_supported = false;
		// The truck has no display for its picture.
		bool reversing_display_missing = false;
		bool navigation_supported = false;
		bool navigation_available = false;
		bool map_zoom_supported = false;
		map_zoom::state map_zoom;
		bool map_colors_supported = false;
		map_colors::state map_colors;
		bool headlights_supported = false;
		headlights::state headlights;
		bool daytime_lights_supported = false;
		daytime_lights::state daytime_lights;
		bool ambient_lights_supported = false;
		ambient_lights::state ambient_lights;
		bool beacons_supported = false;
		beacons::state beacons;
		bool matrix_lights_supported = false;
		matrix_lights::state matrix_lights;
		bool cornering_lights_supported = false;
		cornering_lights::state cornering_lights;
		bool barriers_supported = false;
		bool map_mode_supported = false;
		bool road_blocks_supported = false;
		bool toll_gates_supported = false;
		bool rewards_supported = false;
		rewards::state rewards;
		bool car_rewards_supported = false;
		bool passengers_supported = false;
		passengers::state passengers;
		bool drunk_passengers_supported = false;
		bool traffic_supported = false;
		traffic::state traffic;
		bool road_events_supported = false;
		// The quick jobs and the freight market, the cargo market, and the jobs for buses and cars.
		bool jobs_supported = false;
		bool market_jobs_supported = false;
		bool bus_jobs_supported = false;
		bool car_jobs_supported = false;
		// The list of the game with the created job. It cannot be opened without a vehicle or while the game is paused.
		bool job_list_supported = false;
		bool job_list_available = false;
		// The user can select a place on the map of the game. It cannot be opened without a vehicle or while the game is paused.
		bool map_selection_supported = false;
		bool map_selection_available = false;
		// The functions for buses have no effect without the DLC.
		bool coaches_missing = false;
		// The font and the symbols of the game could not be read, so there is no widget.
		bool widget_failed = false;
		bool navi_supported = false;
		// The widgets can be limited to the view from inside or outside.
		bool widget_view_supported = false;
		vehicle_data data;
		settings::values options;
		bool settings_saved = true;
	};

	using log_function = void (*)(const char *message);

	void initialize(log_function log);
	void shutdown();
	void toggle();
	bool is_visible();
	// Returns whether the menu shows the settings of the widgets.
	bool is_widget_tab_visible();
	// The window of the menu itself, or null.
	HWND window();
	// The window that is in the foreground while the menu is used.
	HWND focus();
	// The window that was in the foreground when the menu was opened.
	HWND game();
	// Returns whether the menu is waiting for the user to press a new hotkey.
	bool is_capturing_hotkey();
	// Returns whether the menu shows the hotkeys, for which it needs the game controllers.
	bool are_hotkeys_visible();
	// Returns whether the keyboard is used by the menu and not for driving. Steering
	// wheels and game controllers are not affected.
	bool is_typing();
	// The places are needed until it is closed.
	bool is_job_planner_open();
	// Shows the job planner again after the map of the game was closed, with the place that was selected there. Without a
	// place, nothing is changed. The menu must be visible.
	void resume_job_planner(const map_selection::result &place);
	// Returns the vehicle control whose button is held down, or vehicle::no_control.
	// Call before update(), so that short clicks are not missed.
	int held_vehicle_control();

	// Call once per frame while the menu is visible.
	void update(const state &new_state);
	request take_request();
}
