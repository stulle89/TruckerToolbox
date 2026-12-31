#pragma once

#include "game/vehicleclass.h"
#include "settings/settings.h"
#include "widget/painter.h"
#include "widget/units.h"

#include <cstdint>
#include <limits>
#include <string>
#include <vector>

// What the widget shows: the values of the game, and how each entry presents them.
namespace widget
{
	constexpr float unknown = std::numeric_limits<float>::quiet_NaN();

	struct job
	{
		bool active = false;
		std::wstring city;
		std::wstring company;
		std::wstring cargo;
		// In kg, or unknown.
		float mass = unknown;
		std::uint64_t income = 0;
		// In minutes of the game, or 0 if there is no limit.
		std::uint32_t delivery_time = 0;
		std::wstring start_city;
		std::wstring start_company;
		// The name of the telemetry, for example quick_job.
		std::string market;
		bool special = false;
		// A job for a car, which can have no cargo. The game does not tell whether it is already loaded.
		bool by_car = false;
		// In km, or 0.
		std::uint32_t planned_distance = 0;
	};

	struct bus_job
	{
		bool active = false;
		// The next stop.
		std::wstring stop;
		std::uint32_t planned_arrival = 0;
		int passengers = 0;
		std::uint64_t income = 0;
		// The first and the last stop.
		std::wstring start;
		std::wstring end;
		std::string market;
		// The stops after the first one. The next one is counted from 1.
		int stop_number = 0;
		int stop_count = 0;
	};

	// How the passengers of a bus feel the forces, only during a tour.
	struct comfort
	{
		bool available = false;
		// In g, as the driver feels them.
		float side = 0;
		float back = 0;
		// Between -1 and 1, where 1 is the limit of the passengers.
		float side_part = 0;
		float back_part = 0;
		bool close_to_limit = false;
		bool limit_exceeded = false;
	};

	// The way to the next stop of a bus, and what the game adds to the driving time for the delay.
	struct schedule
	{
		bool available = false;
		// In minutes.
		int reserve = 0;
		// The earliest departure in minutes of the game, or 0.
		std::uint32_t departure = 0;
		// Like the ones in data.
		float distance = 0;
		float driving_time = 0;
	};

	// The values that are not available are unknown or have a flag. Speeds are in m/s.
	struct data
	{
		bool time_available = false;
		std::uint32_t minutes = 0;
		// Of the clock of the computer, in minutes since midnight. Negative if it is not known.
		int real_time = -1;
		// Only if the game simulates it. In minutes of the game.
		bool rest_available = false;
		int rest = 0;
		bool break_available = false;
		int mandatory_break = 0;

		float speed = unknown;
		float speed_limit = unknown;
		float cruise_control = unknown;
		// Turns per minute.
		float engine_speed = unknown;
		// The options of the game are known.
		bool assistants_available = false;
		// The distance to the vehicle ahead in meters, or 0 if the option is switched off.
		int following_distance = 0;
		// It only warns or corrects the direction.
		bool lane_assistant = false;
		// It steers by itself.
		bool active_lane_assistant = false;
		// Only shown for buses. In g, to the right and to the back, as the driver feels them.
		float side_force = unknown;
		float back_force = unknown;
		comfort passengers;
		schedule timetable;
		bool gear_available = false;
		int gear = 0;
		float fuel = unknown;
		float fuel_capacity = unknown;
		bool fuel_warning = false;
		bool electric = false;
		vehicle_class vehicle_type = vehicle_class::truck;

		bool left_blinker = false;
		bool right_blinker = false;
		bool parking_lights = false;
		bool low_beam = false;
		bool high_beam = false;
		bool beacon = false;
		bool hazard = false;
		bool parking_brake = false;
		bool engine_brake = false;
		bool retarder_available = false;
		// 0 is off.
		int retarder_level = 0;
		// 0 without a retarder, negative if the number is not known.
		int retarder_steps = -1;
		// Without the steps, engine_brake still shows whether it is active.
		bool engine_brake_available = false;
		// The key is held or the switch is on, or the game uses it automatically.
		bool engine_brake_working = false;
		// The selected step, which is kept while the brake is off. 0 if none is selected.
		int engine_brake_level = 0;
		int engine_brake_steps = 0;
		bool differential_lock = false;
		bool air_pressure_warning = false;
		bool wipers = false;

		// In meters and in seconds of the game, or 0 without a destination. During a tour of a bus to the next stop.
		float distance = unknown;
		float driving_time = unknown;
		// Of the vehicle on the map in meters, to the east and to the south. Only used by the job planner.
		bool position_available = false;
		float x = 0;
		float y = 0;

		job freight;
		bus_job line;
		// Between 0 and 1.
		float satisfaction = unknown;

		// The most damaged part of each, between 0 and 1.
		float vehicle_damage = unknown;
		bool trailer = false;
		float trailer_damage = 0;
		bool cargo_loaded = false;
		float cargo_damage = 0;

		bool money_available = false;
		std::int64_t money = 0;
		// The units that are selected in the game.
		units::options units;
	};

	// Typical values for the preview in the designer.
	data example(vehicle_class type, game_kind game, settings::language language, const data &units);

	std::wstring clock_text(std::uint32_t minutes);
	std::wstring day_and_clock_text(std::uint32_t minutes, settings::language language);
	// As in the game, for example 20h 15min.
	std::wstring duration_text(std::int64_t minutes);
	std::wstring percent_text(float part);
	// In the unit and the currency of the game. Without the currencies of the game, the amount is shown in its first one.
	std::wstring distance_text(float meters, bool miles, settings::language language);
	// How much of the currency is worth one unit of the first one.
	double currency_ratio(const units::options &units, const assets *source);
	std::wstring money_text(double amount, const units::options &units, const assets *source, settings::language language,
		int decimals = 0);
	bool has_route(const data &values);
	// The damage of the cargo is known.
	bool has_cargo_damage(const data &values);
	// Without breaks. For a bus with the reserve of its schedule, as the game calculates the delay.
	std::uint32_t arrival_time(const data &values);
	// The expected delay at the next stop of a bus, or 0 if it is as small as the game accepts it.
	std::int64_t bus_delay(const data &values);
	// Until a truck has to arrive, negative if it is too late.
	std::int64_t time_left(const data &values);
	bool is_late(const data &values);

	const wchar_t *item_name(settings::widget_item item, settings::language language);
	symbol item_symbol(settings::widget_item item);

	// A symbol or a text within an entry. All sizes are units of the user interface of the game, whose screen is
	// 900 of them high.
	struct piece
	{
		enum class kind
		{
			symbol,
			text,
			gauge,
			sign
		};
		kind type = kind::text;
		symbol shown = symbol::calendar;
		std::wstring text;
		bool bold = false;
		// The factor for a normal text.
		float size = 1;
		color tint = 0;
		float left = 0;
		float width = 0;
		float height = 0;
		// Below the center of the entry.
		float shift = 0;
		// How much of the gauge is filled.
		float part = 0;
	};

	struct box
	{
		area bounds;
		std::vector<piece> pieces;
		// A traffic sign has no background.
		bool background = true;
	};

	struct layout
	{
		float width = 0;
		float height = 0;
		std::vector<box> boxes;
	};

	bool operator==(const layout &first, const layout &second);

	// Entries without a value are left out. A new row begins when the entries do not fit into the width. The alignment
	// of shorter rows is 0 for the left side and 1 for the right side.
	layout arrange(const settings::widget_items &items, const data &values, const assets &source, settings::language language,
		float available_width, float alignment = 0.5f);
	// The position and the scale are pixels, the opacity of the background and the brightness of the texts and symbols
	// are between 0 and 1. A continuous background has no gaps between the entries.
	void draw(const canvas &target, const layout &content, const assets &source, float x, float y, float scale,
		float background, float brightness, bool continuous);
}
