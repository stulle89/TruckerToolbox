#include "vehicle/refueling.h"

#include "weather/gameclock.h"

#include <Windows.h>

#include <cmath>

namespace
{
	// Real time in milliseconds per liter and per kWh without a time lapse.
	constexpr double time_per_liter = 5;
	constexpr double time_per_kwh = 10;
	// The engine changes the level much less between two frames. A larger difference means that the
	// game has changed it, for example at a gas station or by loading a saved game.
	constexpr float largest_difference = 5;

	const game_memory::addresses *source = nullptr;
	bool supported = false;
	refueling::state shown;
	refueling::order task;
	refueling::result paid;
	bool follows_lapse = false;
	// Only the in-game time has to be changed.
	bool waiting_for_clock = false;
	bool ended = false;
	const void *vehicle = nullptr;
	float first_amount = 0;
	float last_amount = 0;
	double elapsed = 0;
	double fill_time = 0;
	ULONGLONG last_update = 0;

	void end()
	{
		shown.active = false;
		waiting_for_clock = false;
		ended = true;
	}

	bool is_unchanged(const game_memory::fuel_state &fuel)
	{
		return fuel.vehicle == vehicle && std::abs(fuel.amount - last_amount) <= largest_difference;
	}

	// Moves the fuel and the money to the given progress. Returns false if this is not possible.
	bool apply(const float progress)
	{
		const std::uint32_t due = static_cast<std::uint32_t>(std::lround(static_cast<double>(task.cost) * progress));
		if (due > paid.cost)
		{
			if (!game_memory::withdraw_money(*source, due - paid.cost))
			{
				return false;
			}
			paid.cost = due;
		}
		const float target = static_cast<float>(task.target);
		const float amount = progress >= 1 ? target : first_amount + (target - first_amount) * progress;
		// These functions change nothing if the level is already reached.
		if (target < first_amount)
		{
			game_memory::drain(*source, amount);
		}
		else
		{
			game_memory::refuel(*source, amount);
		}
		game_memory::fuel_state fuel;
		if (!game_memory::read_fuel(*source, fuel))
		{
			return false;
		}
		last_amount = fuel.amount;
		shown.progress = progress;
		return true;
	}

	// Without a time lapse, the time passes at the end. The clock can be busy for a few frames.
	void pass_time()
	{
		const std::uint32_t tenths =
			static_cast<std::uint32_t>(std::lround(static_cast<double>(task.duration) * shown.progress));
		if (tenths == 0)
		{
			end();
			return;
		}
		waiting_for_clock = true;
		if (game_clock::is_available() && game_clock::advance_time(tenths))
		{
			paid.duration = tenths;
			end();
		}
	}

	void finish()
	{
		if (!follows_lapse)
		{
			pass_time();
			return;
		}
		paid.duration = static_cast<std::uint32_t>(std::lround(static_cast<double>(task.duration) * shown.progress));
		game_clock::stop_time_lapse();
		end();
	}
}

namespace refueling
{
	void initialize(const game_memory::addresses &addresses, const bool fuel_supported)
	{
		source = &addresses;
		supported = fuel_supported;
		shown = state();
		waiting_for_clock = false;
		ended = false;
	}

	void shutdown()
	{
		stop();
		shown = state();
		supported = false;
		source = nullptr;
	}

	bool start(const order &new_order)
	{
		game_memory::fuel_state fuel;
		std::int64_t money = 0;
		if (shown.active || !supported || !game_memory::read_fuel(*source, fuel)
			|| (new_order.cost > 0 && (!game_memory::read_money(*source, money) || money < new_order.cost))
			|| (new_order.duration > 0 && !game_clock::is_available()))
		{
			return false;
		}
		task = new_order;
		paid = result();
		vehicle = fuel.vehicle;
		first_amount = fuel.amount;
		last_amount = fuel.amount;
		elapsed = 0;
		fill_time = std::abs(task.target - first_amount) * (fuel.electric ? time_per_kwh : time_per_liter);
		last_update = GetTickCount64();
		waiting_for_clock = false;
		ended = false;
		follows_lapse = task.duration > 0 && task.time_lapse && game_clock::advance_with_time_lapse(task.duration);
		shown.active = true;
		shown.electric = fuel.electric;
		shown.progress = 0;
		shown.first = static_cast<unsigned int>(first_amount + 0.5f);
		shown.target = task.target;
		return true;
	}

	void stop()
	{
		if (shown.active && !waiting_for_clock)
		{
			finish();
		}
	}

	bool update(const bool time_lapse_interrupted, const bool paused)
	{
		const ULONGLONG now = GetTickCount64();
		const ULONGLONG passed = now - last_update;
		last_update = now;
		if (!shown.active)
		{
			const bool result = ended;
			ended = false;
			return result;
		}
		game_memory::fuel_state fuel;
		if (!game_memory::read_fuel(*source, fuel) || !is_unchanged(fuel))
		{
			// Another saved game may be loaded, so its clock is not changed.
			if (follows_lapse)
			{
				finish();
			}
			else
			{
				end();
			}
		}
		else if (waiting_for_clock)
		{
			pass_time();
		}
		else if (follows_lapse && time_lapse_interrupted)
		{
			finish();
		}
		else
		{
			float progress = 1;
			if (follows_lapse)
			{
				progress = game_clock::is_time_lapse_active() ? game_clock::time_lapse_progress() : 1;
			}
			else
			{
				elapsed += paused ? 0 : static_cast<double>(passed);
				progress = elapsed < fill_time ? static_cast<float>(elapsed / fill_time) : 1;
			}
			if (!apply(progress < shown.progress ? shown.progress : progress) || shown.progress >= 1)
			{
				finish();
			}
		}
		const bool result = ended;
		ended = false;
		return result;
	}

	const state &current()
	{
		return shown;
	}

	const result &last_result()
	{
		return paid;
	}
}
