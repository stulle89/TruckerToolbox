#pragma once

#include "game/gamememory.h"

// The map that the key of the game opens. Without a convoy, it is a menu that pauses the game. In a
// convoy, it is an overlay and the game continues, except while the vehicle is standing, which opens
// the menu as well. The plugin can choose the behavior of the convoy for the single player, too. All
// functions must be called from the game's main thread.
namespace map_mode
{
	void initialize(const game_memory::addresses &source, bool supported);
	// Restores the behavior of the game.
	void shutdown();
	bool is_supported();
	// Call once per frame.
	void update(bool overlay);
}
