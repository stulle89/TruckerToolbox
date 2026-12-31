#pragma once

#include "game/gamememory.h"
#include "graphics/daytimelights.h"
#include "settings/settings.h"

// The color and the brightness of the ambient lighting in the player's vehicle. Each vehicle has
// its own lights, and the game reads their colors for every picture, so changes are visible at
// once. Glowing surfaces are textures and keep their color. The changes are not
// saved by the game. All functions must be called from the game's main thread.
namespace ambient_lights
{
	struct state
	{
		// Only some vehicles have an ambient lighting.
		bool available = false;
		bool vehicle_loaded = false;
		daytime_lights::color original;
	};

	bool operator==(const state &first, const state &second);

	void initialize(const game_memory::addresses &source, bool supported);
	// Restores the values that the game has loaded.
	void shutdown();
	bool is_supported();
	// Call once per frame.
	void update(const settings::light_tint &selected, settings::ambient_brightness brightness);
	const state &current();
}
