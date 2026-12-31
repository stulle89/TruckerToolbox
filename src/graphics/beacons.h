#pragma once

#include "game/gamememory.h"
#include "graphics/daytimelights.h"
#include "settings/settings.h"

// The color of the beacons on the player's vehicle. The game marks every light with its purpose, so all accessories with
// beacons are found, also new ones. A beacon consists of a light and of a visible glow. For another color, the glow is replaced with
// a white one that the game itself does not use anywhere, whose material gets the color. The housing keeps its color. The changes are not saved by the game. All functions
// must be called from the game's main thread.
namespace beacons
{
	struct state
	{
		// The vehicle has at least one beacon.
		bool available = false;
		bool vehicle_loaded = false;
		daytime_lights::color original;
	};

	bool operator==(const state &first, const state &second);

	// If the glow cannot be colored, the model of the game with the most similar color is used.
	void initialize(const game_memory::addresses &source, bool supported, bool glow_supported);
	// Restores the values that the game has loaded.
	void shutdown();
	bool is_supported();
	// Call once per frame.
	void update(const settings::light_tint &selected);
	const state &current();
}
