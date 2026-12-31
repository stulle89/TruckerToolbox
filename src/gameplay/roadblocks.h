#pragma once

#include "game/gamememory.h"

// The invisible walls at roads that cannot be used, where the game shows its symbols for road barriers. They
// can be opened, so that the vehicle passes through them. All functions must be called from the game's main
// thread.
namespace road_blocks
{
	void initialize(const game_memory::addresses &source, bool supported);
	// Closes the road blocks again.
	void shutdown();
	bool is_supported();
	// Call once per frame, because the game creates new road blocks while driving.
	void update(bool open);
}
