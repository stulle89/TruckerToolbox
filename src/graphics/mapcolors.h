#pragma once

#include "game/gamememory.h"
#include "settings/settings.h"

// The colors of the map on the navigation devices in the cabin. Every map of the game has its own
// copy of the colors, so the world map and the route advisor keep theirs. Only the colors of the
// landscape are shared, so they are changed just while the game prepares the map in the cabin. They
// follow the ones of the roads and the other areas. The background is the
// color with which the game clears the picture of the map. The changes are visible at once and
// are not saved by the game. The arrow of the vehicle is a picture, so the map gets its own copy of
// the material with a picture in other colors: the selected one for the left half and a darker one
// for the right half. All functions must be called from the game's main thread.
namespace map_colors
{
	struct state
	{
		// Only vehicles with a navigation device or another display with a map have these colors.
		bool available = false;
		bool vehicle_loaded = false;
		// The arrow of the vehicle can only be changed if its material is known.
		bool vehicle_arrow_available = false;
		settings::map_palette original;
	};

	bool operator==(const state &first, const state &second);

	void initialize(const game_memory::addresses &source, bool supported, bool landscape_supported,
		bool arrow_supported);
	// Restores the values that the game has loaded.
	void shutdown();
	bool is_supported();
	// Call once per frame.
	void update(const settings::map_palette &selected);
	const state &current();
}
