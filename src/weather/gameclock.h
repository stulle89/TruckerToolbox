#pragma once

#include "game/gamememory.h"

#include <cstdint>

// Changes the in-game clock and runs the time lapse. All functions must be called from
// the thread that runs the telemetry callbacks.
//
// The time lapse only moves the sun and the sky, in the same way as the photo mode of
// the game. The clock is changed once, when the time lapse has reached its target.
//
// The game processes a new day only if its own clock passes midnight. Changes that go
// beyond midnight therefore take a few frames: the clock is set to the end of the day,
// and the rest is added after the game has started the next day.
namespace game_clock
{
	enum class event
	{
		none,
		// The clock has reached the new time.
		changed,
		// The time lapse was stopped because the time was changed by something else, for
		// example by sleeping or by loading another game.
		interrupted
	};

	void initialize(const game_memory::addresses &addresses);
	// Completes a change of the clock that has already begun and stops the time lapse.
	void shutdown();
	// Must be called once per frame. The speed is given in minutes per second. A running
	// time lapse is completed at once if it is 0.
	event update(double speed, bool paused);

	// Moves the clock forward to the next occurrence of the given minute of the day.
	bool set_time(std::uint32_t minute_of_day);
	// Moves the clock forward by a duration in tenths of a second.
	bool advance_time(std::uint32_t tenths);
	// Returns whether the clock can be changed now.
	bool is_available();

	bool start_time_lapse(std::uint32_t minute_of_day);
	// Like advance_time, but with a time lapse. This time must pass, so it can only be
	// skipped and not be canceled.
	bool advance_with_time_lapse(std::uint32_t tenths);
	// Returns the sky to the current time of the game, or changes the clock at once if
	// the time must pass.
	void cancel_time_lapse();
	// Ends the time lapse at the time it has reached and changes the clock to it.
	void stop_time_lapse();
	bool is_time_lapse_active();
	bool can_only_be_skipped();
	// Minutes of the day, only valid while the time lapse is active.
	std::uint32_t time_lapse_minute();
	std::uint32_t time_lapse_target();
	// From 0 at the start to 1 at the target.
	float time_lapse_progress();
	// The minutes from the start of the last change or time lapse to its new time. Valid when update
	// reports a change.
	std::uint32_t passed_minutes();
	// The last change was made by advance_time or advance_with_time_lapse.
	bool was_advanced();
	// The real time in seconds until the target is reached, with the speed in minutes per second.
	double time_lapse_remaining(double speed);
}
