#pragma once

#include "game/gamememory.h"

// The size and the position of the mirrors that the game shows in the upper corners of the screen. The game loads their
// position from ui/hud_left.sii and ui/hud_right.sii when it creates the player, and the pictures fill the
// area of their objects. They are not saved by the game. All functions must be called from the
// game's main thread.
namespace mirror_widgets
{
	void initialize(const game_memory::addresses &source, bool supported);
	// Restores the areas that the game has loaded.
	void shutdown();
	bool is_supported();
	// The game has loaded the mirrors. They can still be switched off in the game.
	bool is_available();
	// Call once per frame. The size is a percentage of the one of the game. The left mirror keeps its upper
	// left corner, the right mirror its upper right one. These corners can be moved into the ones of the screen.
	void update(int size, bool in_corners);
}
