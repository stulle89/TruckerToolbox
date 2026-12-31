#pragma once

#include "game/gamememory.h"

// Switches the windshield wipers and changes their speed without steps. The game has a few fixed stages.
// For a speed in between, the plugin selects the nearest one and changes its duration and pause.
// All functions must be called from the game's main thread.
namespace wipers
{
	// Speeds are in hundredths of a stage, so 150 is in the middle between the first and the second one.
	constexpr int stage_size = 100;
	constexpr int off = 0;
	// Below the first stage, the wipers move as often as the part of the stage says: 50 is half as often.
	constexpr int slowest = 10;

	struct state
	{
		bool available = false;
		// The fastest speed is the last stage.
		int stages = 0;
		int speed = off;
		// The rain sensor of the game selects the speed.
		bool automatic = false;
	};

	bool operator==(const state &first, const state &second);

	void initialize(const game_memory::addresses &source, bool supported);
	// Restores the speeds of the game. The selected stage remains.
	void shutdown();
	bool is_supported();
	// Call once per frame. Another stage that the player selects with the keys of the game replaces the speed.
	void update();
	const state &current();
	// Changes the speed, or switches the wipers off.
	bool change(int speed);
	// The speed after a step upwards or downwards from the shown one. A step downwards ends at the slowest speed before the
	// wipers are switched off.
	int speed_after(const state &from, int step);
	// Changes the speed by a step of a hotkey. The game can react to the same key and select one of its stages, because it ignores
	// Ctrl, Shift and Alt. The speed of the step replaces that stage.
	bool step(int step);
	// Call once per frame while the hotkey is held down.
	void hold_step();
}
