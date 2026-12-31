#pragma once

#include "game/gamememory.h"

// Changes the power and the torque of the engine the player drives with. The game only
// knows a torque curve, so a new one is calculated from the original one. All functions
// must be called from the game's main thread.
namespace tuning
{
	// In PS and Nm. No engine can be tuned beyond these values.
	constexpr int highest_power = 1500;
	constexpr int highest_torque = 10000;
	// The realistic limits are multiples of the original values, so that a strong engine
	// keeps its advantage. An engine with 770 PS just reaches the highest realistic power,
	// and the highest realistic torque is that of race trucks.
	constexpr float realistic_power_factor = 1.56f;
	constexpr float realistic_torque_factor = 1.6f;
	constexpr int highest_realistic_power = 1200;
	constexpr int highest_realistic_torque = 6000;

	enum class setting
	{
		power,
		torque
	};

	struct limits
	{
		int lowest = 0;
		int highest = 0;

		bool operator==(const limits &other) const
		{
			return lowest == other.lowest && highest == other.highest;
		}
	};

	struct state
	{
		bool available = false;
		// The values differ from those of the installed engine.
		bool tuned = false;
		int power = 0;
		int torque = 0;
		int standard_power = 0;
		int standard_torque = 0;
		limits power_limits;
		limits torque_limits;
		// The engine speeds with the highest torque.
		int first_speed = 0;
		int last_speed = 0;
		// The lowest engine speed with the original torque and the highest one with nearly
		// the original power.
		int standard_torque_speed = 0;
		int standard_power_speed = 0;

		bool operator==(const state &other) const
		{
			return available == other.available && tuned == other.tuned && power == other.power
				&& torque == other.torque && standard_power == other.standard_power
				&& standard_torque == other.standard_torque && power_limits == other.power_limits
				&& torque_limits == other.torque_limits && first_speed == other.first_speed
				&& last_speed == other.last_speed && standard_torque_speed == other.standard_torque_speed
				&& standard_power_speed == other.standard_power_speed;
		}
	};

	void initialize(const game_memory::addresses &addresses, bool supported);
	// Restores the original values.
	void shutdown();
	// Call once per frame. The game resets the values, for example in a workshop. They are
	// applied again unless another engine is installed. Values beyond the realistic limits
	// are lowered when these are switched on.
	void update(bool realistic_limits);
	const state &current();

	// The other value should stay as given, but is adjusted if both are not possible
	// together, because the power is the product of the torque and the engine speed.
	bool change(setting changed, int value, int other_value);
	bool reset();

	int to_kilowatts(int power);
}
