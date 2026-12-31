#pragma once

#include "game/gamememory.h"
#include "settings/settings.h"

// Drunk passengers in a bus. The plugin does not play any files. It creates additional instances of the event that
// the game uses for its passengers, and sets the same parameters as the game when they are dissatisfied. All
// functions must be called from the game's main thread.
namespace drunk
{
	void initialize(const game_memory::addresses &source, bool supported);
	// Removes the instances.
	void shutdown();
	bool is_supported();
	// Call once per frame. Moving passengers also scream.
	void update(settings::drunk_level level, bool moving, bool paused);
}
