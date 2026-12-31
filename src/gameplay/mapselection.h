#pragma once

#include "game/gamememory.h"

// Lets the user select a place with a click on the map of the game, which the game shows as usual. The click does not set a
// waypoint. All functions must be called from the game's main thread.
namespace map_selection
{
	enum class status
	{
		// The map was not opened for a selection.
		none,
		waiting,
		selected,
		// The user has closed the map without a click.
		cancelled,
		// The game did not open the map.
		failed
	};

	struct result
	{
		status state = status::none;
		// The position in the world of the game, as in the telemetry.
		float x = 0;
		float y = 0;
	};

	void initialize(const game_memory::addresses &source, bool is_supported);
	void shutdown();
	bool is_supported();

	// Opens the map, which pauses the game.
	bool open();
	// Whether the map was opened and the player is not driving again yet.
	bool is_active();
	// Must be called once per frame. The selection ends when the player is driving again. The other results than waiting are
	// only returned once.
	result update(bool paused);
}
