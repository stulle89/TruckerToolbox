// The macros of Windows would replace std::min and std::max.
#define NOMINMAX
#include "vehicle/response.h"

#include <algorithm>

namespace
{
	using game_memory::shared_number;
	using response::setting;

	struct channel
	{
		response::state shown;
		shared_number number;
		float standard = 0;
		// The value that was written last.
		float written = 0;
	};

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	bool is_realistic = false;
	channel channels[response::setting_count];

	// How many times faster the pressure rises than with the slowest turbochargers.
	float turbo_speed(const float volume)
	{
		return std::max(1.0f, std::min(game_memory::highest_turbo_speed, game_memory::turbo_volume / volume));
	}

	void update_limits(const setting kind, channel &item)
	{
		tuning::limits &limits = item.shown.limits;
		if (kind == setting::turbo)
		{
			limits.lowest = 100;
			limits.highest = static_cast<int>(100 * game_memory::highest_turbo_speed / turbo_speed(item.standard) + 0.01f);
			limits.highest = is_realistic ? std::min(response::highest_realistic_turbo, limits.highest) : limits.highest;
			return;
		}
		limits = is_realistic ? response::realistic_shift_times : response::free_shift_times;
		limits.lowest = std::min(limits.lowest, item.shown.standard);
		limits.highest = std::max(limits.highest, item.shown.standard);
	}

	float to_number(const setting kind, const channel &item, const int value)
	{
		return kind == setting::turbo ? game_memory::turbo_volume * 100 / (turbo_speed(item.standard) * value)
			: value / 100.0f;
	}

	// All vehicles with the same part use the number, so it must be restored even if the vehicle does not exist anymore.
	void restore(const channel &item)
	{
		if (item.shown.tuned)
		{
			game_memory::write_shared_number(item.number, item.written, item.standard);
		}
	}

	void use_number(const setting kind, channel &item, const shared_number &number, const float value)
	{
		item = channel();
		item.number = number;
		item.standard = value;
		item.shown.standard = kind == setting::turbo ? 100 : static_cast<int>(value * 100 + 0.5f);
		item.shown.value = item.shown.standard;
		update_limits(kind, item);
	}

	void follow(const setting kind, const shared_number &number, const bool used)
	{
		channel &item = channels[static_cast<int>(kind)];
		float value = 0;
		if (!game_memory::read_shared_number(number, value) || !(value > 0.01f && value < 100))
		{
			item.shown.available = false;
			return;
		}
		if (number.data != item.number.data || number.type != item.number.type)
		{
			restore(item);
			use_number(kind, item, number, value);
		}
		else if (value != (item.shown.tuned ? item.written : item.standard))
		{
			// The game has read the data again, or something else has changed it.
			if (value != item.standard || !game_memory::write_shared_number(number, value, item.written))
			{
				use_number(kind, item, number, value);
			}
		}
		item.shown.available = used && item.shown.limits.highest > item.shown.limits.lowest;
	}

	void follow_vehicle()
	{
		game_memory::response_values values;
		if (!supported || !game_memory::read_response(*memory, values))
		{
			// The values are kept, because the vehicle can be missing for a moment.
			for (channel &item : channels)
			{
				item.shown.available = false;
			}
			return;
		}
		follow(setting::turbo, values.volume, values.turbocharged);
		follow(setting::shift_time, values.shift_time, values.shift_time_used);
	}
}

namespace response
{
	void initialize(const game_memory::addresses &addresses, const bool is_supported)
	{
		memory = &addresses;
		supported = is_supported;
		for (channel &item : channels)
		{
			item = channel();
		}
	}

	bool is_supported()
	{
		return supported;
	}

	void shutdown()
	{
		for (channel &item : channels)
		{
			restore(item);
			item = channel();
		}
		supported = false;
	}

	void update(const bool realistic)
	{
		const bool limits_changed = is_realistic != realistic;
		is_realistic = realistic;
		follow_vehicle();
		for (int index = 0; index < setting_count; ++index)
		{
			channel &item = channels[index];
			const auto kind = static_cast<setting>(index);
			if (limits_changed && item.standard > 0)
			{
				update_limits(kind, item);
			}
			// Also changes the value as soon as the vehicle is there again.
			if (item.shown.tuned && item.shown.available
				&& (item.shown.value < item.shown.limits.lowest || item.shown.value > item.shown.limits.highest))
			{
				change(kind, item.shown.value);
			}
		}
	}

	const state &current(const setting shown)
	{
		return channels[static_cast<int>(shown)].shown;
	}

	bool change(const setting changed, const int value)
	{
		channel &item = channels[static_cast<int>(changed)];
		if (!item.shown.available)
		{
			return false;
		}
		const int limited = std::max(item.shown.limits.lowest, std::min(item.shown.limits.highest, value));
		if (limited == item.shown.standard)
		{
			return reset(changed);
		}
		const float number = to_number(changed, item, limited);
		if (!game_memory::write_shared_number(item.number, item.shown.tuned ? item.written : item.standard, number))
		{
			return false;
		}
		item.written = number;
		item.shown.value = limited;
		item.shown.tuned = true;
		return true;
	}

	bool reset(const setting changed)
	{
		channel &item = channels[static_cast<int>(changed)];
		if (item.shown.tuned && !game_memory::write_shared_number(item.number, item.written, item.standard))
		{
			return false;
		}
		item.shown.tuned = false;
		item.shown.value = item.shown.standard;
		return true;
	}
}
