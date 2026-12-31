#pragma once

#include "game/gamememory.h"
#include "settings/settings.h"

// The headlights of the player's vehicle with low, high and auxiliary beams. The game loads
// the values from def/vehicle and calculates the light from them for every picture, so changes
// are visible at once. They are not saved by the game. All vehicles with the same headlights
// share the values. All functions must be called from the game's main thread.
namespace headlights
{
	struct options
	{
		// In tenths, one of settings::light_factors.
		int range = 10;
		int brightness = 10;
		settings::light_color color = settings::light_color::standard;
		settings::light_angle angle = settings::light_angle::standard;
	};

	struct state
	{
		bool available = false;
		// In meters.
		int low_range = 0;
		int high_range = 0;
		// Of the low beam, in degrees.
		int angle = 0;
	};

	bool operator==(const state &first, const state &second);

	void initialize(const game_memory::addresses &source, bool supported);
	// Restores the values that the game has loaded.
	void shutdown();
	bool is_supported();
	// Call once per frame.
	void update(const options &selected);
	const state &current();
}
