// Otherwise Windows.h defines macros named min and max.
#define NOMINMAX
#include "vehicle/wipers.h"

#include <algorithm>
#include <array>

namespace
{
	using game_memory::wiper_speed;
	using game_memory::wiper_values;

	using speed_list = std::array<wiper_speed, game_memory::max_wiper_stages>;

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	// The data of the interior that contains the speeds, or null if they are not known yet.
	std::uint8_t *data = nullptr;
	const std::uint8_t *data_type = nullptr;
	speed_list original;
	std::uint32_t stages = 0;
	// The stage with the changed speed, or 0. The speed of the menu is only used while it is selected.
	std::uint32_t changed_stage = 0;
	wiper_speed written;
	int changed_speed = wipers::off;
	wipers::state shown;

	// In milliseconds. The game and the plugin can notice the same key in different frames.
	constexpr ULONGLONG reaction_time = 200;
	std::uint32_t last_selected = 0;
	// The speed before the game has selected another stage, and when this has happened.
	int previous_speed = wipers::off;
	ULONGLONG replaced_time = 0;
	// The speed and the stage of the last step, which are kept until this time.
	int kept_speed = wipers::off;
	std::uint32_t kept_stage = 0;
	ULONGLONG kept_until = 0;

	bool is_same(const wiper_speed &first, const wiper_speed &second)
	{
		return first.duration == second.duration && first.pause == second.pause;
	}

	// Also false if a value is not a number.
	bool is_valid(const wiper_values &values)
	{
		for (std::uint32_t index = 0; index < values.stages; ++index)
		{
			const wiper_speed &speed = values.speeds[index];
			if (!(speed.duration > 0 && speed.duration < 1000 && speed.pause >= 0 && speed.pause < 1000))
			{
				return false;
			}
		}
		return values.stages > 0;
	}

	// Other values mean that the game has loaded its data again.
	bool is_known(const wiper_values &values)
	{
		if (values.data != data || values.type != data_type || values.stages != stages)
		{
			return false;
		}
		for (std::uint32_t index = 0; index < stages; ++index)
		{
			if (!is_same(values.speeds[index], index + 1 == changed_stage ? written : original[index]))
			{
				return false;
			}
		}
		return true;
	}

	// Another vehicle can still use the data of the previous one.
	void restore_speed()
	{
		if (data && changed_stage != 0)
		{
			game_memory::restore_wiper_speed(data, data_type, changed_stage - 1, written, original[changed_stage - 1]);
		}
		changed_stage = 0;
	}

	void release_data()
	{
		restore_speed();
		data = nullptr;
		shown = wipers::state();
		replaced_time = 0;
		kept_until = 0;
	}

	bool read(wiper_values &values)
	{
		if (!supported || !game_memory::read_wipers(*memory, values) || !is_valid(values))
		{
			release_data();
			return false;
		}
		if (values.data != data)
		{
			release_data();
		}
		if (!is_known(values))
		{
			data = values.data;
			data_type = values.type;
			stages = values.stages;
			std::copy(std::begin(values.speeds), std::end(values.speeds), original.begin());
			changed_stage = 0;
		}
		return true;
	}

	bool is_automatic(const wiper_values &values)
	{
		return values.rain_sensor && values.selected == 1;
	}

	void show(const wiper_values &values)
	{
		shown.available = true;
		shown.stages = static_cast<int>(stages);
		shown.automatic = is_automatic(values);
		shown.speed = changed_stage != 0 ? changed_speed
			: static_cast<int>(std::min(values.selected, stages)) * wipers::stage_size;
	}

	// The speed changes evenly between two stages of the game. Below the first one, only the pause is longer.
	wiper_speed speed_for(const int speed)
	{
		if (speed < wipers::stage_size)
		{
			const wiper_speed &slow = original[0];
			return {slow.duration, (slow.duration + slow.pause) * wipers::stage_size / speed - slow.duration};
		}
		const int lower = speed / wipers::stage_size;
		const float part = static_cast<float>(speed % wipers::stage_size) / wipers::stage_size;
		const wiper_speed &first = original[lower - 1];
		if (part == 0)
		{
			return first;
		}
		const wiper_speed &second = original[lower];
		return {first.duration + (second.duration - first.duration) * part, first.pause + (second.pause - first.pause) * part};
	}

	bool apply(const int speed)
	{
		wiper_values values;
		if (!read(values))
		{
			return false;
		}
		restore_speed();
		std::uint32_t stage = 0;
		if (speed > wipers::off)
		{
			const int allowed = std::min(std::max(speed, wipers::slowest), static_cast<int>(stages) * wipers::stage_size);
			// With the rain sensor, the first stage of the game has no speed of its own.
			const std::uint32_t lowest = values.rain_sensor && stages > 1 ? 2 : 1;
			stage = std::max(static_cast<std::uint32_t>((allowed + wipers::stage_size / 2) / wipers::stage_size), lowest);
			const wiper_speed target = speed_for(allowed);
			if (!is_same(target, original[stage - 1]))
			{
				if (!game_memory::write_wiper_speed(data, stage - 1, target))
				{
					return false;
				}
				written = target;
				changed_stage = stage;
				changed_speed = allowed;
			}
		}
		if (values.selected != stage)
		{
			if (!game_memory::select_wiper_stage(*memory, stage))
			{
				restore_speed();
				return false;
			}
			values.selected = stage;
		}
		else if (stage != 0)
		{
			// Otherwise a long pause of the previous speed would have to end first.
			game_memory::limit_wiper_pause(*memory, changed_stage != 0 ? written.pause : original[stage - 1].pause);
		}
		last_selected = values.selected;
		show(values);
		return true;
	}
}

namespace wipers
{
	bool operator==(const state &first, const state &second)
	{
		return first.available == second.available && first.stages == second.stages && first.speed == second.speed
			&& first.automatic == second.automatic;
	}

	void initialize(const game_memory::addresses &source, const bool is_supported)
	{
		memory = &source;
		supported = is_supported;
		data = nullptr;
		changed_stage = 0;
		shown = state();
		replaced_time = 0;
		kept_until = 0;
	}

	void shutdown()
	{
		release_data();
		supported = false;
	}

	bool is_supported()
	{
		return supported;
	}

	const state &current()
	{
		return shown;
	}

	void update()
	{
		wiper_values values;
		if (!read(values))
		{
			return;
		}
		const ULONGLONG now = GetTickCount64();
		if (values.selected != last_selected)
		{
			if (now < kept_until && values.selected != kept_stage)
			{
				apply(kept_speed);
				return;
			}
			previous_speed = shown.speed;
			replaced_time = shown.available ? now : 0;
			last_selected = values.selected;
		}
		if (changed_stage != 0 && (values.selected != changed_stage || is_automatic(values)))
		{
			restore_speed();
		}
		show(values);
	}

	bool change(const int speed)
	{
		kept_until = 0;
		return apply(speed);
	}

	bool step(const int step)
	{
		state from = shown;
		const ULONGLONG now = GetTickCount64();
		if (replaced_time != 0 && now - replaced_time < reaction_time)
		{
			from.speed = previous_speed;
		}
		replaced_time = 0;
		const int speed = speed_after(from, step);
		if (!from.available || !apply(speed))
		{
			return false;
		}
		kept_speed = speed;
		kept_stage = last_selected;
		kept_until = now + reaction_time;
		return true;
	}

	void hold_step()
	{
		if (kept_until != 0)
		{
			kept_until = GetTickCount64() + reaction_time;
		}
	}

	int speed_after(const state &from, const int step)
	{
		const int speed = from.speed + step;
		if (speed >= slowest)
		{
			return std::min(speed, from.stages * stage_size);
		}
		return speed > off && (step > 0 || from.speed > slowest) ? slowest : off;
	}
}
