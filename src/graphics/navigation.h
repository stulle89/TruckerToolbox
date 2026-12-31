#pragma once

#include "game/gamememory.h"

// The section of the map that navigation devices, dashboards, tablets and phones in the cabin
// show. The game reads it from the files in /ui for every device. It stores the drawn displays, so
// they are drawn again after a change. The changes are not saved by the game.
// All functions must be called from the game's main thread.
namespace navigation
{
	void initialize(const game_memory::addresses &source, bool supported);
	// Restores the sections that the game has loaded.
	void shutdown();
	bool is_supported();
	// There is a vehicle whose devices can be changed.
	bool is_available();
	// Call once per frame.
	void update(bool improved);
}
