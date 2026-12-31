#pragma once

#include "game/gamememory.h"

#include <array>

// The zoom of the map on the navigation devices in the cabin. The game has four fixed steps, which the
// player changes with a key. A step also selects the view and which roads are shown. For another
// distance, the plugin selects the nearest step and then moves the camera of the map.
// All functions must be called from the game's main thread.
namespace map_zoom
{
	struct state
	{
		// Only vehicles with a navigation device or another display with a map have a zoom.
		bool available = false;
		bool vehicle_loaded = false;
		// The distance of the camera that is used now.
		int distance = 0;
		// The distances of the steps of the game.
		std::array<int, game_memory::zoom_step_count> steps{};
	};

	bool operator==(const state &first, const state &second);

	void initialize(const game_memory::addresses &source, bool supported);
	// Restores the step of the game.
	void shutdown();
	bool is_supported();
	// Call once per frame with the selected distance, or 0 for the step of the game. Returns true if
	// the player has selected another step with the key of the game, which replaces the distance.
	bool update(int selected, bool driving);
	const state &current();
}
