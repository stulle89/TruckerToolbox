#pragma once

#include "game/vehicleclass.h"

// The units that the player has selected in the options of the game. The menu and the widgets use them for all values.
namespace units
{
	enum class weight_unit
	{
		metric,
		// Pounds together with the tons of the United Kingdom or of the USA.
		long_tons,
		short_tons,
		pounds
	};

	enum class volume_unit
	{
		liters,
		us_gallons,
		uk_gallons
	};

	enum class consumption_unit
	{
		// Depends on the units for distances and volumes.
		standard,
		miles_per_us_gallon,
		miles_per_uk_gallon,
		kilometers_per_liter
	};

	struct options
	{
		// Decides what the first currency is.
		game_kind game = game_kind::ets2;
		// The index of the currency in the definitions of the game.
		int currency = 0;
		bool miles = false;
		bool fahrenheit = false;
		bool psi = false;
		weight_unit weight = weight_unit::metric;
		volume_unit volume = volume_unit::liters;
		consumption_unit consumption = consumption_unit::standard;
	};

	bool operator==(const options &first, const options &second);
	bool operator!=(const options &first, const options &second);

	struct amount
	{
		float value;
		// The symbol of the unit without a space.
		const wchar_t *unit;
	};

	// Kilometers per kilometer or mile, and liters per liter or gallon.
	float distance_size(const options &selected);
	float volume_size(const options &selected);

	amount distance(const options &selected, float kilometers);
	// Meters or feet.
	amount length(const options &selected, float meters);
	// Centimeters or inches.
	amount short_length(const options &selected, float centimeters);
	amount speed(const options &selected, float kilometers_per_hour);
	amount temperature(const options &selected, float celsius);
	// The telemetry uses psi.
	amount pressure(const options &selected, float psi);
	amount volume(const options &selected, float liters);
	// Tons, or pounds if the player does not want tons.
	amount weight(const options &selected, float kilograms);
	amount consumption(const options &selected, float liters_per_kilometer);
	// The game has no other unit for the energy of a battery.
	amount electric_consumption(const options &selected, float kilowatt_hours_per_kilometer);
}
