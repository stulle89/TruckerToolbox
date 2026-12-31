#pragma once

#include "game/gamememory.h"
#include "settings/settings.h"

// The yellow symbols that float at roads which cannot be used. The game shows them with two pictures,
// one for dead ends and one for forbidden directions. The plugin draws its own pictures with a small
// dot and shows them with the materials of the game. Nothing is saved by the game. All functions must
// be called from the game's main thread.
namespace barriers
{
	// The color of the dots as long as no other one is selected. It is about the one of the game's symbols.
	constexpr settings::map_color standard_color = {true, 56, 84, 100};

	void initialize(const game_memory::addresses &source, bool supported, game_kind game);
	// Restores the pictures of the game.
	void shutdown();
	// Also false if the pictures could not be created.
	bool is_supported();
	// Call once per frame.
	void update(bool dots, const settings::map_color &color);
}
