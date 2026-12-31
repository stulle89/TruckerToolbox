#pragma once

#include "game/gamememory.h"
#include "vehicle/tuning.h"

#include <string>

// Changes the grip of the tires. The game multiplies the grip of the surface, of the tire and of the wet road.
// All functions must be called from the game's main thread.
namespace grip
{
	// In percent of the original grip.
	constexpr tuning::limits realistic_limits{80, 130};
	constexpr tuning::limits free_limits{25, 200};

	struct state
	{
		// False without a vehicle.
		bool available = false;
		int tires = 100;
		tuning::limits limits;
		// The values that the game uses at the moment, in hundredths, as an average of all wheels of the vehicle.
		bool values_known = false;
		int surface_grip = 0;
		int tire_grip = 0;
		int wetness = 0;
		int total_grip = 0;
		// The name in the game like road_snow, or empty if the wheels are on different surfaces.
		std::string surface;

		bool is_tuned() const
		{
			return tires != 100;
		}

		bool operator==(const state &other) const
		{
			return available == other.available && tires == other.tires && limits == other.limits
				&& values_known == other.values_known && surface_grip == other.surface_grip
				&& tire_grip == other.tire_grip && wetness == other.wetness && total_grip == other.total_grip
				&& surface == other.surface;
		}
	};

	void initialize(const game_memory::addresses &addresses, bool supported);
	bool is_supported();
	// Restores the original values.
	void shutdown();
	// Call once per frame. The grip stays the same with other tires, trailers and vehicles.
	void update(bool realistic, bool trailers);
	const state &current();

	bool change(int percent);
	bool reset();
}
