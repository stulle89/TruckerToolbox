#pragma once

// Both games share the base game and most of their functions, but not all vehicles.
enum class game_kind
{
	ets2,
	ats
};

enum class vehicle_class
{
	truck,
	// Only in the Coach mode of ETS2.
	bus,
	// Only in the Road Trip mode of ATS.
	car
};
constexpr int vehicle_class_count = 3;

// The vehicles that the game has in addition to its trucks.
constexpr vehicle_class second_class(const game_kind game)
{
	return game == game_kind::ats ? vehicle_class::car : vehicle_class::bus;
}
