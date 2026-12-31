#pragma once

#include "game/gamememory.h"

// The field of view of the mirrors. The game loads it from def/game_data.sii and
// def/mirror_data.sii, and every mirror has a copy that is used for each picture, so changes
// are visible at once. They are not saved by the game. All functions must be called from the
// game's main thread.
namespace mirrors
{
	void initialize(const game_memory::addresses &source, bool supported);
	// Restores the values that the game has loaded.
	void shutdown();
	bool is_supported();
	// The game has loaded the values.
	bool is_available();
	// Call once per frame.
	void update(bool realistic);
}
