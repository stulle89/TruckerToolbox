#pragma once

#include "game/gamememory.h"

#include <cstdint>

// Refuels, charges or drains the current vehicle little by little. The fuel and the money change
// together, also while the menu is closed. The in-game time changes once at the end, by the part that
// belongs to the added amount. All functions must be called from the thread that runs the
// telemetry callbacks.
namespace refueling
{
	struct order
	{
		// The new level in liters or kWh.
		unsigned int target = 0;
		// In euros for the whole amount.
		std::uint32_t cost = 0;
		// In tenths of a second for the whole amount.
		std::uint32_t duration = 0;
		// Shows the duration with the time lapse, if this is possible.
		bool time_lapse = false;
	};

	struct state
	{
		bool active = false;
		// The vehicle is charged. Stays valid after the end.
		bool electric = false;
		// From 0 at the first level to 1 at the target.
		float progress = 0;
		unsigned int first = 0;
		unsigned int target = 0;
	};

	// What was really paid and how much time has passed.
	struct result
	{
		std::uint32_t cost = 0;
		std::uint32_t duration = 0;
	};

	void initialize(const game_memory::addresses &addresses, bool fuel_supported);
	// Stops at the current level.
	void shutdown();
	// Nothing is changed unless the player can pay and the time can be changed.
	bool start(const order &new_order);
	// Keeps the amount that was already added. Only this part is paid and takes time.
	void stop();
	// Call once per frame after the update of the clock. Returns true once when it has ended.
	bool update(bool time_lapse_interrupted, bool paused);
	const state &current();
	// Valid after the end.
	const result &last_result();
}
