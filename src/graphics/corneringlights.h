#pragma once

#include "game/gamememory.h"
#include "settings/settings.h"

// Cornering lights for the player's vehicle, which the game does not have. They are two additional lights at the headlights
// that shine to the sides with the color, the brightness and the shape of the low beam. Like real ones, they only work
// together with the low beam and at a low speed. The game itself fades and draws them. They are not saved by the game. All
// functions must be called from the game's main thread.
namespace cornering_lights
{
	// What the driver does at the moment.
	struct input
	{
		// Whether it is lit. The switch can be on without it, and the other way round.
		bool low_beam = false;
		bool left_indicator = false;
		bool right_indicator = false;
		bool hazard_warning = false;
		bool reverse = false;
		// From -1 for right to 1 for left.
		float steering = 0;
		// In km/h, not negative, or not a number if it is not known.
		float speed = 0;
	};

	struct sides
	{
		bool left = false;
		bool right = false;
	};

	struct state
	{
		// A vehicle is loaded and its headlights are known.
		bool available = false;
	};

	bool operator==(const state &first, const state &second);

	// Returns which lights have to be on. The previous ones avoid that they flicker close to a limit.
	sides select(const settings::cornering_options &selected, const input &values, const sides &previous);

	void initialize(const game_memory::addresses &source, bool supported);
	// Removes the lights.
	void shutdown();
	bool is_supported();
	// Call once per frame, after the values of the headlights were changed. Returns false once for each vehicle if the
	// lights could not be created.
	bool update(const settings::cornering_options &selected, const input &values);
	const state &current();
}
