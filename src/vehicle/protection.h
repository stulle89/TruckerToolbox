#pragma once

#include "game/gamememory.h"

// Protects the vehicle, the trailers and the cargo from damage and wear. The game multiplies every new
// damage and wear by factors, which are set to 0. Existing damage and wear are repaired, also after
// another vehicle or trailer was selected. The factors are not saved by the game. All functions
// must be called from the game's main thread.
namespace protection
{
	void initialize(const game_memory::addresses &source, bool supported);
	// Restores the factors.
	void shutdown();
	bool is_supported();
	// Call once per frame.
	void update(bool no_damage, bool no_wear);
}
