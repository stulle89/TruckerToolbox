#pragma once

#include "game/gamememory.h"
#include "vehicle/tuning.h"

// Changes how fast the turbocharger builds up its pressure and how long the gearbox needs to shift. All functions must be
// called from the game's main thread.
namespace response
{
	// In percent of the original speed.
	constexpr int highest_realistic_turbo = 200;
	// In hundredths of a second.
	constexpr tuning::limits realistic_shift_times{40, 150};
	constexpr tuning::limits free_shift_times{10, 200};

	enum class setting
	{
		turbo,
		shift_time
	};
	constexpr int setting_count = 2;

	struct state
	{
		// False if the setting has no effect for the engine or the gearbox.
		bool available = false;
		bool tuned = false;
		// The speed of the turbocharger in percent, or the time in hundredths of a second.
		int value = 0;
		int standard = 0;
		tuning::limits limits;

		bool operator==(const state &other) const
		{
			return available == other.available && tuned == other.tuned && value == other.value
				&& standard == other.standard && limits == other.limits;
		}
	};

	void initialize(const game_memory::addresses &addresses, bool supported);
	bool is_supported();
	// Restores the original values.
	void shutdown();
	// Call once per frame. The original value returns if another engine or gearbox is installed. Values beyond the
	// realistic limits are changed when these are switched on.
	void update(bool realistic);
	const state &current(setting shown);

	bool change(setting changed, int value);
	bool reset(setting changed);
}
