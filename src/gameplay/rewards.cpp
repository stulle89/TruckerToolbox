#include "gameplay/rewards.h"

namespace
{
	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	game_memory::reward_values values;
	rewards::state shown;

	game_kind current_game = game_kind::ets2;
	bool with_cars = false;

	// The base values that are shown in the menu: the freight market, the own bus, a delivery and punctuality.
	constexpr std::size_t shown_offsets[settings::reward_count] = {0x198, 0xC0, 0x2B4, 0xA0};
	// The dispatch market.
	constexpr std::size_t car_offset = 0x28;

	// Each setting for trucks is followed by the one for the other vehicles of the game.
	vehicle_class class_of(const int reward)
	{
		return reward % 2 == 0 ? vehicle_class::truck : second_class(current_game);
	}
}

namespace rewards
{
	bool operator==(const state &first, const state &second)
	{
		return first.available == second.available && first.base == second.base;
	}

	void initialize(const game_memory::addresses &source, const bool is_supported, const game_kind game,
		const bool cars_supported)
	{
		memory = &source;
		supported = is_supported;
		current_game = game;
		with_cars = cars_supported;
		values = game_memory::reward_values();
		shown = state();
	}

	void shutdown()
	{
		update(settings::reward_factors());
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

	void update(const settings::reward_factors &factors)
	{
		if (!supported)
		{
			return;
		}
		game_memory::reward_factors multiples;
		for (int reward = 0; reward < settings::reward_count; ++reward)
		{
			multiples.values[reward / 2][static_cast<int>(class_of(reward))] = factors[reward] / 10.0;
		}
		shown = state();
		if (!game_memory::change_rewards(*memory, with_cars, multiples, values))
		{
			return;
		}
		for (int reward = 0; reward < settings::reward_count; ++reward)
		{
			const vehicle_class type = class_of(reward);
			shown.available[reward] = values.objects[static_cast<int>(type)] != nullptr;
			shown.base[reward] = shown.available[reward] ? game_memory::reward_base(values, type,
				type == vehicle_class::car ? car_offset : shown_offsets[reward]) : 0;
		}
	}
}
