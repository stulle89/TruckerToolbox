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
		// How far all beams are tilted up, in degrees.
		float tilt = 0;
		// The high beam and the auxiliary lights shine like the low beam, because the matrix high beam replaces them.
		bool only_low_beam = false;
		// Instead of the brightness for the high beam while it is replaced, also in tenths. Its range is always the original one.
		int matrix_brightness = 10;
	};

	struct state
	{
		bool available = false;
		// In meters.
		int low_range = 0;
		int high_range = 0;
		// Of the low beam, in degrees.
		int angle = 0;
		// Whether they shine in the color of LED lights, which the vehicle has or the options contain.
		bool led = false;
	};

	bool operator==(const state &first, const state &second);

	void initialize(const game_memory::addresses &source, bool supported);
	// Restores the values that the game has loaded.
	void shutdown();
	bool is_supported();
	// Call once per frame.
	void update(const options &selected);
	// The high beam with the selected options, even if it shines like the low beam at the moment. Null without a vehicle.
	const game_memory::headlight_beam *selected_high_beam_values();
	const state &current();
}
