#pragma once

#include "game/gamememory.h"
#include "settings/settings.h"

#include <array>

// Changes how sensitive the passengers of a bus are to the way of driving. The plugin changes the values that the
// game has loaded from its files or from a mod. They are not saved by the game. All functions must be called
// from the game's main thread.
namespace passengers
{
	struct state
	{
		// The values are only known while a game is loaded. Indexed by settings::passenger.
		std::array<bool, settings::passenger_count> available{};
		// From when the passengers react, without and with the setting: the acceleration in m/s^2, the delay in
		// minutes, the speed and the collision in km/h, and for offences the smallest loss of satisfaction from 0 to 1.
		std::array<double, settings::passenger_count> base{};
		std::array<double, settings::passenger_count> result{};
		// The largest loss of satisfaction for offences.
		double base_loss = 0;
		double loss = 0;
	};

	bool operator==(const state &first, const state &second);

	void initialize(const game_memory::addresses &source, bool supported);
	// Restores the values.
	void shutdown();
	bool is_supported();
	const state &current();
	// Call once per frame.
	void update(const settings::passenger_factors &factors);
}
