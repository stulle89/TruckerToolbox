#include "widget/units.h"

#include <limits>

namespace
{
	constexpr float kilometers_per_mile = 1.609344f;
	constexpr float liters_per_us_gallon = 3.785412f;
	constexpr float liters_per_uk_gallon = 4.54609f;
}

namespace units
{
	bool operator==(const options &first, const options &second)
	{
		return first.game == second.game && first.currency == second.currency && first.miles == second.miles
			&& first.fahrenheit == second.fahrenheit && first.psi == second.psi && first.weight == second.weight
			&& first.volume == second.volume && first.consumption == second.consumption;
	}

	bool operator!=(const options &first, const options &second)
	{
		return !(first == second);
	}

	float distance_size(const options &selected)
	{
		return selected.miles ? kilometers_per_mile : 1;
	}

	float volume_size(const options &selected)
	{
		return selected.volume == volume_unit::us_gallons ? liters_per_us_gallon
			: selected.volume == volume_unit::uk_gallons ? liters_per_uk_gallon : 1;
	}

	amount distance(const options &selected, const float kilometers)
	{
		return {kilometers / distance_size(selected), selected.miles ? L"mi" : L"km"};
	}

	amount length(const options &selected, const float meters)
	{
		constexpr float feet_per_meter = 3.28084f;
		return {selected.miles ? meters * feet_per_meter : meters, selected.miles ? L"ft" : L"m"};
	}

	amount short_length(const options &selected, const float centimeters)
	{
		constexpr float centimeters_per_inch = 2.54f;
		return {selected.miles ? centimeters / centimeters_per_inch : centimeters, selected.miles ? L"in" : L"cm"};
	}

	amount speed(const options &selected, const float kilometers_per_hour)
	{
		return {kilometers_per_hour / distance_size(selected), selected.miles ? L"mph" : L"km/h"};
	}

	amount temperature(const options &selected, const float celsius)
	{
		return {selected.fahrenheit ? celsius * 1.8f + 32 : celsius, selected.fahrenheit ? L"\u00b0F" : L"\u00b0C"};
	}

	amount pressure(const options &selected, const float psi)
	{
		constexpr float bar_per_psi = 0.0689476f;
		return {selected.psi ? psi : psi * bar_per_psi, selected.psi ? L"psi" : L"bar"};
	}

	amount volume(const options &selected, const float liters)
	{
		return {liters / volume_size(selected), selected.volume == volume_unit::liters ? L"L" : L"gal"};
	}

	amount weight(const options &selected, const float kilograms)
	{
		constexpr float kilograms_per_pound = 0.45359237f;
		constexpr float kilograms_per_long_ton = 1016.0469f;
		constexpr float kilograms_per_short_ton = 907.18474f;
		return selected.weight == weight_unit::pounds ? amount{kilograms / kilograms_per_pound, L"lb"}
			: amount{kilograms / (selected.weight == weight_unit::long_tons ? kilograms_per_long_ton
				: selected.weight == weight_unit::short_tons ? kilograms_per_short_ton : 1000), L"t"};
	}

	amount consumption(const options &selected, const float liters_per_kilometer)
	{
		const auto distance_per = [liters_per_kilometer](const float size)
		{
			return liters_per_kilometer > 0 ? size / liters_per_kilometer : std::numeric_limits<float>::quiet_NaN();
		};
		if (selected.consumption == consumption_unit::kilometers_per_liter)
		{
			return {distance_per(1), L"km/L"};
		}
		// The game only uses miles per gallon by itself if both units are selected.
		if (selected.consumption != consumption_unit::standard || (selected.miles && selected.volume != volume_unit::liters))
		{
			const bool uk = selected.consumption == consumption_unit::miles_per_uk_gallon
				|| (selected.consumption == consumption_unit::standard && selected.volume == volume_unit::uk_gallons);
			return {distance_per((uk ? liters_per_uk_gallon : liters_per_us_gallon) / kilometers_per_mile), L"mpg"};
		}
		return {liters_per_kilometer * 100 * distance_size(selected), selected.miles ? L"L/100 mi" : L"L/100 km"};
	}

	amount electric_consumption(const options &selected, const float kilowatt_hours_per_kilometer)
	{
		return {kilowatt_hours_per_kilometer * 100 * distance_size(selected), selected.miles ? L"kWh/100 mi" : L"kWh/100 km"};
	}
}
