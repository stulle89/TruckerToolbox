#pragma once

#include "game/gamememory.h"

// The distance at which the game replaces detailed trees and grass with simple ones. The game
// loads the distances from def/game_data.sii and reads them again for every picture, so changes
// are visible at once. They are not saved by the game. All functions must be called from the
// game's main thread.
namespace vegetation
{
	// The models are blended between both distances, in meters.
	struct range
	{
		int start = 0;
		int end = 0;
	};

	struct state
	{
		bool available = false;
		range trees;
		range grass;
	};

	bool operator==(const state &first, const state &second);

	void initialize(const game_memory::addresses &source, bool supported);
	// Restores the distances that the game has loaded.
	void shutdown();
	bool is_supported();
	// Call once per frame. The distances are multiples of the ones that the game has loaded,
	// which can come from a mod.
	void update(int tree_factor, int grass_factor);
	const state &current();
}
