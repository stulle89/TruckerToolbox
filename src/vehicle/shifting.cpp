#include "vehicle/shifting.h"

namespace
{
	std::uint8_t *game_variable = nullptr;

	// The game compares the value with the same limits.
	shifting::mode to_mode(const float value)
	{
		return value <= 0 ? shifting::mode::disabled : value <= 1.6667f ? shifting::mode::power
			: value <= 3 ? shifting::mode::normal : shifting::mode::eco;
	}

	// The values the game uses when a key switches between the modes.
	float to_value(const shifting::mode mode)
	{
		return mode == shifting::mode::eco ? 10.0f : mode == shifting::mode::normal ? 3.0f
			: mode == shifting::mode::power ? 1.6667f : 0.0f;
	}
}

namespace shifting
{
	void initialize(std::uint8_t *const variable)
	{
		game_variable = variable;
	}

	void shutdown()
	{
		reset();
		game_variable = nullptr;
	}

	state current()
	{
		state result;
		float value = 0;
		float saved = 0;
		if (game_variable && game_memory::read_variable(game_variable, value, saved))
		{
			result.available = true;
			result.selected = to_mode(value);
			result.standard = to_mode(saved);
		}
		return result;
	}

	bool change(const mode selected)
	{
		const state now = current();
		if (!now.available)
		{
			return false;
		}
		return selected == now.standard ? reset() : game_memory::write_variable(game_variable, to_value(selected));
	}

	bool reset()
	{
		float value = 0;
		float saved = 0;
		return game_variable && game_memory::read_variable(game_variable, value, saved)
			&& (value == saved || game_memory::write_variable(game_variable, saved));
	}
}
