#pragma once

#include "game/gamememory.h"
#include "settings/settings.h"

// Changes how often the random events at the roads appear, separately for each kind. The game selects them when it
// loads a road, so existing ones stay. The plugin changes the values that the game has loaded from its files or
// from a mod. They are not saved by the game. All functions must be called from the game's main thread.
namespace road_events
{
	void initialize(const game_memory::addresses &source, bool supported);
	// Restores the values.
	void shutdown();
	bool is_supported();
	// Call once per frame.
	void update(const settings::event_factors &factors);
}
