// The macros of Windows would replace std::min and std::max.
#define NOMINMAX
#include "vehicle/grip.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
	using game_memory::shared_number;

	struct changed_number
	{
		shared_number number;
		float standard = 0;
		// The value that was written last.
		float written = 0;
	};

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	bool with_trailers = true;
	grip::state shown;
	std::vector<changed_number> tires;

	void restore(const changed_number &item)
	{
		game_memory::write_shared_number(item.number, item.written, item.standard);
	}

	void restore_all(std::vector<changed_number> &items)
	{
		for (const changed_number &item : items)
		{
			restore(item);
		}
		items.clear();
	}

	// Multiplies the original value of all numbers, and restores those that do not belong to them anymore.
	void multiply(std::vector<changed_number> &items, const shared_number *const numbers, const int count, const int percent)
	{
		if (percent == 100)
		{
			restore_all(items);
			return;
		}
		const auto is_unused = [&](const changed_number &item)
		{
			const bool used = std::any_of(numbers, numbers + count, [&](const shared_number &number)
			{
				return number.value == item.number.value && number.type == item.number.type;
			});
			if (!used)
			{
				restore(item);
			}
			return !used;
		};
		items.erase(std::remove_if(items.begin(), items.end(), is_unused), items.end());
		for (int index = 0; index < count; ++index)
		{
			float value = 0;
			if (!game_memory::read_shared_number(numbers[index], value))
			{
				continue;
			}
			auto item = std::find_if(items.begin(), items.end(), [&](const changed_number &known)
			{
				return known.number.value == numbers[index].value;
			});
			if (item == items.end())
			{
				items.push_back({numbers[index], value, value});
				item = items.end() - 1;
			}
			// The game has read the data again, or something else has changed it.
			else if (value != item->written)
			{
				item->standard = value;
			}
			const float wanted = item->standard * percent / 100;
			if (value != wanted && game_memory::write_shared_number(numbers[index], value, wanted))
			{
				item->written = wanted;
			}
		}
	}

	int limit(const int value, const tuning::limits &range)
	{
		return std::max(range.lowest, std::min(range.highest, value));
	}

	int hundredths(const float value)
	{
		return std::isfinite(value) && std::fabs(value) < 1000 ? static_cast<int>(std::lround(value * 100)) : 0;
	}

	void read_values()
	{
		game_memory::grip_values values;
		shown.values_known = supported && game_memory::read_grip(*memory, values);
		shown.surface_grip = hundredths(values.surface);
		shown.tire_grip = hundredths(values.tire);
		shown.wetness = hundredths(values.wetness);
		shown.total_grip = hundredths(values.surface * values.tire * values.wetness);
		shown.surface = values.name.data();
	}

	void apply()
	{
		game_memory::tire_values values;
		shown.available = supported && game_memory::read_tires(*memory, with_trailers, values);
		// The values are kept, because the vehicle can be missing for a moment.
		if (shown.available)
		{
			multiply(tires, values.grips.data(), values.count, shown.tires);
		}
	}
}

namespace grip
{
	void initialize(const game_memory::addresses &addresses, const bool is_supported)
	{
		memory = &addresses;
		supported = is_supported;
		shown = state();
		tires.clear();
	}

	bool is_supported()
	{
		return supported;
	}

	void shutdown()
	{
		restore_all(tires);
		supported = false;
		shown = state();
	}

	void update(const bool realistic, const bool trailers)
	{
		with_trailers = trailers;
		shown.limits = realistic ? realistic_limits : free_limits;
		shown.tires = limit(shown.tires, shown.limits);
		apply();
		read_values();
	}

	const state &current()
	{
		return shown;
	}

	bool change(const int percent)
	{
		if (!shown.available)
		{
			return false;
		}
		shown.tires = limit(percent, shown.limits);
		apply();
		return true;
	}

	bool reset()
	{
		shown.tires = 100;
		restore_all(tires);
		return true;
	}
}
