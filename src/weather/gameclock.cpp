#include "weather/gameclock.h"

#include <Windows.h>

#include <cmath>

namespace
{
	constexpr std::uint32_t minutes_per_day = 24 * 60;
	// The clock of the game never advances more than this between two frames by itself.
	constexpr std::uint32_t largest_step = 5;
	// Longer frames do not make the sky jump.
	constexpr double longest_frame = 0.1;

	enum class phase
	{
		idle,
		time_lapse,
		// Waits for the game to pass midnight.
		change
	};

	const game_memory::addresses *source = nullptr;
	phase current_phase = phase::idle;
	// The clock has reached its new time since the last update.
	bool clock_changed = false;

	// The game that was loaded when the time lapse or the change was started.
	const void *economy = nullptr;
	const void *environment = nullptr;
	std::uint32_t last_minutes = 0;
	// Minutes since the start of the game, like the clock of the game.
	std::uint32_t target_minutes = 0;
	float target_seconds = 0;
	// Set after the clock was moved to the end of the day.
	bool waiting_for_midnight = false;
	// The clock is changed because the time lapse has reached its target.
	bool time_lapse_ending = false;
	bool time_must_pass = false;
	// The time when the change or the time lapse was started. The game continues while the time lapse is running.
	std::uint32_t first_minutes = 0;

	// Minutes including fractions.
	double position = 0;
	double start_position = 0;
	LONGLONG last_counter = 0;
	// The time of the sky can differ from the clock.
	std::uint32_t sky_offset = 0;
	// The game does not move the sky while this is set.
	bool sky_held = false;

	std::uint32_t minutes_until(const std::uint32_t minutes, const std::uint32_t minute_of_day)
	{
		return (minute_of_day + minutes_per_day - minutes % minutes_per_day) % minutes_per_day;
	}

	void begin(const phase new_phase, const game_memory::clock_state &clock)
	{
		current_phase = new_phase;
		economy = clock.economy;
		environment = clock.environment;
		last_minutes = clock.minutes;
	}

	void hold_sky(const game_memory::clock_state &clock)
	{
		// The photo mode holds and releases the sky by itself.
		if (!clock.photo_mode && !clock.sky_held)
		{
			sky_held = game_memory::hold_sky(*source, true);
		}
	}

	void release_sky(const game_memory::clock_state &clock)
	{
		if (sky_held && !clock.photo_mode && clock.environment == environment)
		{
			game_memory::hold_sky(*source, false);
		}
		sky_held = false;
	}

	// Returns whether the clock has reached its new time.
	bool step_change(const game_memory::clock_state &clock)
	{
		if (clock.minutes > target_minutes)
		{
			return true;
		}
		const std::uint32_t day = clock.minutes / minutes_per_day;
		if (day == target_minutes / minutes_per_day || !source->show_sky)
		{
			game_memory::write_clock(*source, target_minutes, target_seconds);
			return true;
		}
		const std::uint32_t last_minute_of_day = day * minutes_per_day + minutes_per_day - 1;
		if (!waiting_for_midnight || clock.minutes != last_minute_of_day)
		{
			// A full minute makes the game itself move on to the next one.
			game_memory::write_clock(*source, last_minute_of_day, 60);
			last_minutes = last_minute_of_day;
			waiting_for_midnight = true;
		}
		return false;
	}

	void start_change(const game_memory::clock_state &clock, const std::uint32_t minutes, const float seconds)
	{
		begin(phase::change, clock);
		target_minutes = minutes;
		target_seconds = seconds;
		waiting_for_midnight = false;
		time_lapse_ending = false;
		if (step_change(clock))
		{
			release_sky(clock);
			current_phase = phase::idle;
			clock_changed = true;
			return;
		}
		// Midnight must not become visible in between.
		if (!sky_held)
		{
			hold_sky(clock);
		}
	}

	// Returns the seconds since the last call, or 0 after a pause.
	double elapsed_seconds()
	{
		LARGE_INTEGER counter{};
		LARGE_INTEGER frequency{};
		QueryPerformanceCounter(&counter);
		QueryPerformanceFrequency(&frequency);
		const double seconds = last_counter == 0 ? 0
			: static_cast<double>(counter.QuadPart - last_counter) / static_cast<double>(frequency.QuadPart);
		last_counter = counter.QuadPart;
		return seconds > longest_frame ? longest_frame : seconds;
	}

	void show_position()
	{
		const double full_minutes = std::floor(position);
		game_memory::show_sky(*source, static_cast<std::uint32_t>(full_minutes) + sky_offset,
			static_cast<float>(position - full_minutes));
	}

	void finish_time_lapse(const game_memory::clock_state &clock)
	{
		position = target_minutes + target_seconds / 60.0;
		if (sky_held)
		{
			show_position();
		}
		// The clock of the game may already have passed the target.
		const bool passed = clock.minutes == target_minutes && clock.seconds > target_seconds;
		start_change(clock, target_minutes, passed ? clock.seconds : target_seconds);
		time_lapse_ending = true;
	}

	void step_time_lapse(const game_memory::clock_state &clock, const double speed)
	{
		if (!sky_held)
		{
			hold_sky(clock);
			if (!sky_held)
			{
				last_counter = 0;
				return;
			}
		}
		const double end = target_minutes + target_seconds / 60.0;
		position += elapsed_seconds() * speed;
		const double clock_position = clock.minutes + clock.seconds / 60.0;
		position = position < clock_position ? clock_position : position;
		if (position < end && speed > 0)
		{
			show_position();
			return;
		}
		finish_time_lapse(clock);
	}

	bool start_lapse(const game_memory::clock_state &clock, const std::uint32_t minutes, const float seconds,
		const bool must_pass)
	{
		if (!source->show_sky || clock.photo_mode)
		{
			return false;
		}
		begin(phase::time_lapse, clock);
		target_minutes = minutes;
		target_seconds = seconds;
		time_must_pass = must_pass;
		first_minutes = clock.minutes;
		position = clock.minutes + clock.seconds / 60.0;
		start_position = position;
		sky_offset = clock.sky_minutes - clock.minutes;
		last_counter = 0;
		return true;
	}

	struct clock_time
	{
		std::uint32_t minutes;
		float seconds;
	};

	clock_time add_duration(const game_memory::clock_state &clock, const std::uint32_t tenths)
	{
		const float sum = clock.seconds + static_cast<float>(tenths % 600) / 10;
		const std::uint32_t full_minutes = static_cast<std::uint32_t>(sum / 60);
		return {clock.minutes + tenths / 600 + full_minutes, sum - static_cast<float>(full_minutes * 60)};
	}
}

namespace game_clock
{
	void initialize(const game_memory::addresses &addresses)
	{
		source = &addresses;
		current_phase = phase::idle;
		clock_changed = false;
		sky_held = false;
	}

	void shutdown()
	{
		cancel_time_lapse();
		if (current_phase == phase::change)
		{
			game_memory::clock_state clock;
			if (game_memory::read_clock(*source, clock) && clock.economy == economy && clock.environment == environment)
			{
				if (clock.minutes < target_minutes)
				{
					game_memory::write_clock(*source, target_minutes, target_seconds);
				}
				release_sky(clock);
			}
			current_phase = phase::idle;
		}
		source = nullptr;
	}

	event update(const double speed, const bool paused)
	{
		if (clock_changed)
		{
			clock_changed = false;
			return event::changed;
		}
		game_memory::clock_state clock;
		if (current_phase == phase::idle || !game_memory::read_clock(*source, clock))
		{
			return event::none;
		}
		if (clock.economy != economy || clock.environment != environment || clock.minutes < last_minutes
			|| clock.minutes - last_minutes > largest_step)
		{
			release_sky(clock);
			current_phase = phase::idle;
			return event::interrupted;
		}
		last_minutes = clock.minutes;
		if (clock.photo_mode || !clock.sky_held)
		{
			// The photo mode has taken over the sky. It is held again afterwards.
			sky_held = false;
		}
		if (paused || clock.photo_mode)
		{
			last_counter = 0;
			return event::none;
		}
		if (current_phase == phase::time_lapse)
		{
			step_time_lapse(clock, speed);
		}
		else if (step_change(clock))
		{
			release_sky(clock);
			current_phase = phase::idle;
			clock_changed = true;
		}
		return event::none;
	}

	bool is_available()
	{
		game_memory::clock_state clock;
		return source && current_phase == phase::idle && game_memory::read_clock(*source, clock);
	}

	bool set_time(const std::uint32_t minute_of_day)
	{
		game_memory::clock_state clock;
		if (minute_of_day >= minutes_per_day || !is_available() || !game_memory::read_clock(*source, clock))
		{
			return false;
		}
		first_minutes = clock.minutes;
		time_must_pass = false;
		start_change(clock, clock.minutes + minutes_until(clock.minutes, minute_of_day), clock.seconds);
		return true;
	}

	bool advance_time(const std::uint32_t tenths)
	{
		game_memory::clock_state clock;
		if (!is_available() || !game_memory::read_clock(*source, clock))
		{
			return false;
		}
		const clock_time target = add_duration(clock, tenths);
		first_minutes = clock.minutes;
		time_must_pass = true;
		start_change(clock, target.minutes, target.seconds);
		return true;
	}

	bool start_time_lapse(const std::uint32_t minute_of_day)
	{
		game_memory::clock_state clock;
		if (minute_of_day >= minutes_per_day || !is_available() || !game_memory::read_clock(*source, clock))
		{
			return false;
		}
		const std::uint32_t duration = minutes_until(clock.minutes, minute_of_day);
		return duration > 0 && start_lapse(clock, clock.minutes + duration, 0, false);
	}

	bool advance_with_time_lapse(const std::uint32_t tenths)
	{
		game_memory::clock_state clock;
		if (!is_available() || !game_memory::read_clock(*source, clock))
		{
			return false;
		}
		const clock_time target = add_duration(clock, tenths);
		return start_lapse(clock, target.minutes, target.seconds, true);
	}

	void cancel_time_lapse()
	{
		if (current_phase != phase::time_lapse)
		{
			return;
		}
		current_phase = phase::idle;
		game_memory::clock_state clock;
		if (!game_memory::read_clock(*source, clock) || clock.economy != economy || clock.environment != environment)
		{
			return;
		}
		if (time_must_pass)
		{
			finish_time_lapse(clock);
			return;
		}
		const bool was_held = sky_held && !clock.photo_mode;
		release_sky(clock);
		if (was_held)
		{
			// The game does not update the sky while it is paused.
			position = clock.minutes + clock.seconds / 60.0;
			show_position();
		}
	}

	void stop_time_lapse()
	{
		game_memory::clock_state clock;
		if (current_phase != phase::time_lapse || !game_memory::read_clock(*source, clock) || clock.economy != economy
			|| clock.environment != environment)
		{
			return;
		}
		const double full_minutes = std::floor(position);
		target_minutes = static_cast<std::uint32_t>(full_minutes);
		target_seconds = static_cast<float>((position - full_minutes) * 60);
		finish_time_lapse(clock);
	}

	bool is_time_lapse_active()
	{
		return current_phase == phase::time_lapse || (current_phase == phase::change && time_lapse_ending);
	}

	bool can_only_be_skipped()
	{
		return is_time_lapse_active() && time_must_pass;
	}

	std::uint32_t time_lapse_minute()
	{
		return static_cast<std::uint32_t>(position) % minutes_per_day;
	}

	std::uint32_t time_lapse_target()
	{
		return target_minutes % minutes_per_day;
	}

	float time_lapse_progress()
	{
		const double length = target_minutes + target_seconds / 60.0 - start_position;
		const double passed = position - start_position;
		return length <= 0 || passed >= length ? 1.0f : static_cast<float>(passed / length);
	}

	std::uint32_t passed_minutes()
	{
		return target_minutes - first_minutes;
	}

	bool was_advanced()
	{
		return time_must_pass;
	}

	double time_lapse_remaining(const double speed)
	{
		const double remaining = target_minutes + target_seconds / 60.0 - position;
		return remaining > 0 && speed > 0 ? remaining / speed : 0;
	}
}
