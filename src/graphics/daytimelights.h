#pragma once

#include "game/gamememory.h"
#include "settings/settings.h"

// The color and the brightness of the daytime running lights of the player's vehicle. The game
// loads the color, which contains the brightness, from the lamp setup of the vehicle, and the
// factor that applies while the low beam is on from the data of its cabin. It reads them for
// every picture, so changes are visible at once. They are not saved by the game. All functions must be called from the game's main thread.
namespace daytime_lights
{
	// Red, green and blue as shown on the screen, from 0 to 1.
	struct color
	{
		float parts[3] = {1, 1, 1};
	};

	struct state
	{
		bool available = false;
		// The vehicle has no lamp setup of its own and uses the one of the traffic.
		bool shared = false;
		color original;
		// The vehicle switches the lights off while the low beam is on, unless this was changed.
		bool off_with_low_beam = false;
	};

	bool operator==(const state &first, const state &second);

	color color_of(int hue, int saturation);

	void initialize(const game_memory::addresses &source, bool supported);
	// Restores the values that the game has loaded.
	void shutdown();
	bool is_supported();
	// Call once per frame.
	void update(const settings::light_tint &selected, settings::daytime_brightness selected_brightness);
	const state &current();
}
