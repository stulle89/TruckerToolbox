#include "vehicle/protection.h"

#include <algorithm>
#include <iterator>

namespace
{
	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	game_memory::damage_factors factors;

	void repair_all(const game_memory::damage_type type)
	{
		for (int part = 0; part < static_cast<int>(game_memory::vehicle_part::cargo); ++part)
		{
			game_memory::repair(*memory, static_cast<game_memory::vehicle_part>(part), type);
		}
	}

	template <std::size_t count>
	bool has_value(const float (&values)[count])
	{
		return std::any_of(std::begin(values), std::end(values), [](const float value) { return value > 0; });
	}
}

namespace protection
{
	void initialize(const game_memory::addresses &source, const bool is_supported)
	{
		memory = &source;
		supported = is_supported;
		factors = game_memory::damage_factors();
	}

	void shutdown()
	{
		update(false, false);
		supported = false;
	}

	bool is_supported()
	{
		return supported;
	}

	void update(const bool no_damage, const bool no_wear)
	{
		if (!supported)
		{
			return;
		}
		game_memory::change_damage_factors(*memory, no_damage, no_wear, factors);
		if (!no_damage && !no_wear)
		{
			return;
		}
		game_memory::damage_state state;
		if (!game_memory::read_damage(*memory, state))
		{
			return;
		}
		if (no_wear && has_value(state.wear))
		{
			repair_all(game_memory::damage_type::wear);
		}
		if (no_damage)
		{
			if (has_value(state.damage))
			{
				repair_all(game_memory::damage_type::damage);
			}
			// The state does not contain the cargo.
			game_memory::repair(*memory, game_memory::vehicle_part::cargo, game_memory::damage_type::damage);
		}
	}
}
