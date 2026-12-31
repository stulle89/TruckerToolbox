#include "gameplay/passengers.h"

namespace
{
	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	game_memory::passenger_values values;
	passengers::state shown;

	static_assert(settings::passenger_count == game_memory::passenger_reaction_count, "The reactions must match the settings.");

	// The value of a field that is shown in the menu.
	int find_field(const game_memory::passenger_reaction reaction, const game_memory::passenger_format format)
	{
		int index = 0;
		while (game_memory::passenger_fields[index].reaction != reaction || game_memory::passenger_fields[index].format != format)
		{
			++index;
		}
		return index;
	}

	// The lowest limit that the game does not ignore.
	double lowest_limit(const double (&limits)[game_memory::passenger_value_limit], const int count)
	{
		double result = -1;
		for (int index = 0; index < count; ++index)
		{
			if (limits[index] >= 0 && (result < 0 || limits[index] < result))
			{
				result = limits[index];
			}
		}
		return result;
	}

	void update_shown(const double (&sensitivities)[settings::passenger_count])
	{
		using game_memory::passenger_format;
		using game_memory::passenger_reaction;
		static const int fields[settings::passenger_count] = {
			find_field(passenger_reaction::acceleration, passenger_format::limit),
			find_field(passenger_reaction::delay, passenger_format::minutes),
			find_field(passenger_reaction::speed, passenger_format::speed),
			find_field(passenger_reaction::offence, passenger_format::penalty),
			find_field(passenger_reaction::collision, passenger_format::limit)};
		for (int index = 0; index < settings::passenger_count; ++index)
		{
			const int field = fields[index];
			shown.available[index] = values.available[index];
			shown.base[index] = game_memory::passenger_fields[field].format == passenger_format::limit
				? lowest_limit(values.originals[field], values.counts[field])
				: values.originals[field][0];
			shown.result[index] = game_memory::passenger_value(game_memory::passenger_fields[field].format, shown.base[index],
				sensitivities[index]);
		}
		constexpr int offence = static_cast<int>(settings::passenger::offence);
		shown.base_loss = values.originals[fields[offence]][1];
		shown.loss = shown.base_loss * sensitivities[offence];
	}
}

namespace passengers
{
	bool operator==(const state &first, const state &second)
	{
		return first.available == second.available && first.base == second.base && first.result == second.result
			&& first.base_loss == second.base_loss && first.loss == second.loss;
	}

	void initialize(const game_memory::addresses &source, const bool is_supported)
	{
		memory = &source;
		supported = is_supported;
		values = game_memory::passenger_values();
		shown = state();
	}

	void shutdown()
	{
		update(settings::passenger_factors());
		supported = false;
		shown = state();
	}

	bool is_supported()
	{
		return supported;
	}

	const state &current()
	{
		return shown;
	}

	void update(const settings::passenger_factors &factors)
	{
		if (!supported)
		{
			return;
		}
		double sensitivities[settings::passenger_count];
		for (int index = 0; index < settings::passenger_count; ++index)
		{
			sensitivities[index] = factors[index] / static_cast<double>(settings::standard_passenger);
		}
		shown = state();
		if (game_memory::change_passengers(*memory, sensitivities, values))
		{
			update_shown(sensitivities);
		}
	}
}
