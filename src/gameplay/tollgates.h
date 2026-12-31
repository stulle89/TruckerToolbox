#pragma once

#include "game/gamememory.h"

// The gates of the toll stations and of the borders. The vehicle can pass through them while they are closed. The game still moves
// and shows them as usual. All functions must be called from the game's main thread.
namespace toll_gates
{
	void initialize(const game_memory::addresses &source, bool supported);
	// The vehicle is stopped by the gates again.
	void shutdown();
	bool is_supported();
	// Call once per frame, because the game creates new gates while driving.
	void update(bool open);
}
