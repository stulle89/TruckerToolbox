#pragma once

#include "game/gamememory.h"
#include "vehicle/tuning.h"

#include <array>

// Changes the ratio of the differential of the current vehicle. All functions must be
// called from the game's main thread.
namespace gearbox
{
	// All ratios are in hundredths.
	constexpr tuning::limits realistic_limits{200, 450};
	constexpr tuning::limits free_limits{150, 600};

	struct state
	{
		bool available = false;
		// The ratio differs from the one of the installed gearbox.
		bool tuned = false;
		int ratio = 0;
		int standard_ratio = 0;
		tuning::limits ratio_limits;

		bool operator==(const state &other) const
		{
			return available == other.available && tuned == other.tuned && ratio == other.ratio
				&& standard_ratio == other.standard_ratio && ratio_limits == other.ratio_limits;
		}
	};

	// Examples for certain purposes, in the order of their buttons in the menu.
	enum class preset
	{
		// The engine turns 10 percent slower than with the one for highways, but the ratio is
		// never higher than the original one.
		eco,
		// The full torque is just reached at 85 km/h in the highest gear.
		highway,
		// 1.5 times the original ratio.
		heavy_load,
		// The full power is reached at 130 km/h.
		racing
	};
	// Buses and cars have no heavy cargo and drive faster on highways, so the route matters there.
	enum class route_preset
	{
		// Buses just reach their full torque at 100 km/h in the highest gear. The engines of cars are too different for
		// that, so they use 0.9 times the original ratio.
		highway,
		// 1.2 times the original ratio.
		country,
		// 1.4 times the original ratio.
		mountains
	};
	// Electric engines have their full torque from the start and nearly the same power up to
	// their highest speed, so their examples do not depend on engine speeds. They use 0.9 times
	// the original ratio for highways, 1.15 times for racing and 1.3 times for heavy loads, which
	// stays within the realistic limits for the electric trucks of the game. Eco does not exist.
	constexpr int preset_count = 4;
	constexpr int route_preset_count = 3;
	using preset_ratios = std::array<int, preset_count>;

	// In km/h.
	constexpr int truck_highway_speed = 85;
	constexpr int fast_highway_speed = 100;
	constexpr int racing_speed = 130;

	constexpr bool has_route_presets(const vehicle_class type)
	{
		return type != vehicle_class::truck;
	}

	constexpr int highway_speed(const vehicle_class type)
	{
		return type == vehicle_class::truck ? truck_highway_speed : fast_highway_speed;
	}

	// The engine speed at a vehicle speed in km/h. The turns are those of the engine per
	// meter in the highest gear with an axle ratio of 1.
	float engine_speed(float turns_per_meter, int vehicle_speed, int ratio);
	// The ratios never exceed the limits. They are 0 if they cannot be calculated or if there
	// is no such example for the vehicle.
	preset_ratios calculate_presets(const state &values, const tuning::state &engine, float turns_per_meter,
		vehicle_class type, bool electric);

	void initialize(const game_memory::addresses &addresses, bool supported);
	// Restores the original ratio.
	void shutdown();
	// Call once per frame. The original ratio returns if another gearbox is installed. A
	// ratio beyond the realistic limits is changed when these are switched on.
	void update(bool realistic);
	const state &current();

	bool change(int ratio);
	bool reset();
}
