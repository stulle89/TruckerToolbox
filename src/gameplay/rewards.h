#pragma once

#include "game/gamememory.h"
#include "settings/settings.h"

#include <array>

// Multiplies the money and the experience points that the game pays at the end of a job, separately for
// trucks and for buses or cars. The plugin changes the base values that the game has loaded from its files or from a
// mod, like a mod for the economy does. The game uses the ones for trucks for hired drivers as well. They are
// not saved by the game. All functions must be called from the game's main thread.
namespace rewards
{
	struct state
	{
		// The base values are only known while a game is loaded.
		// Indexed by settings::reward.
		std::array<bool, settings::reward_count> available{};
		// An example of the base values without the factor: money or points per kilometer, or the points for
		// a bus that is on time.
		std::array<double, settings::reward_count> base{};
	};

	bool operator==(const state &first, const state &second);

	// Cars only exist in ATS. They use the settings for buses there, because each game has its own settings.
	void initialize(const game_memory::addresses &source, bool supported, game_kind game, bool cars_supported);
	// Restores the base values.
	void shutdown();
	bool is_supported();
	const state &current();
	// Call once per frame.
	void update(const settings::reward_factors &factors);
}
