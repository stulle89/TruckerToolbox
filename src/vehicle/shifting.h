#pragma once

#include "game/gamememory.h"

// Changes how the automatic gearbox shifts, like the option of the game. The option itself
// stays the same, so the game does not save the change. All functions must be called from
// the game's main thread.
namespace shifting
{
	// In the order of the buttons in the menu.
	enum class mode
	{
		eco,
		normal,
		power,
		disabled
	};
	constexpr int mode_count = 4;

	struct state
	{
		bool available = false;
		mode selected = mode::disabled;
		// The one selected in the options of the game.
		mode standard = mode::disabled;

		bool is_tuned() const
		{
			return available && selected != standard;
		}

		bool operator==(const state &other) const
		{
			return available == other.available && selected == other.selected && standard == other.standard;
		}
	};

	// The variable of the game, or null if it was not found.
	void initialize(std::uint8_t *variable);
	// Returns to the option of the game.
	void shutdown();
	// A new selection in the options of the game replaces the one of the menu.
	state current();
	bool change(mode selected);
	bool reset();
}
