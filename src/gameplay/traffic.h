#pragma once

#include "game/gamememory.h"

// Changes how many vehicles the traffic of the game has, like its console variable g_traffic. The variable
// itself stays the same, so the game does not save the change. All functions must be called from the game's
// main thread.
namespace traffic
{
	struct state
	{
		// The traffic only exists while a game is loaded.
		bool available = false;
		// The highest number of vehicles.
		unsigned int limit = 0;

		bool operator==(const state &other) const
		{
			return available == other.available && limit == other.limit;
		}
	};

	void initialize(const game_memory::addresses &source, bool supported);
	// Restores the value of the game.
	void shutdown();
	bool is_supported();
	state current();
	// The density is a multiple of the value of the game, in tenths. Call once per frame.
	void update(int density);
}
