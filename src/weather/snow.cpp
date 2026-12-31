// The macros of Windows would replace std::min and std::max.
#define NOMINMAX
#include "weather/snow.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
	using game_memory::float_list;

	// One list of a sky profile, with its original values and the ones that replace them.
	struct changed_list
	{
		float *values = nullptr;
		std::vector<float> original;
		std::vector<float> written;
	};

	struct changed_climate
	{
		const std::uint8_t *climate = nullptr;
		std::vector<changed_list> lists;
	};

	// The game could load the climates again. The climates are checked this often.
	constexpr ULONGLONG check_interval = 1000;

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	bool active = false;
	std::vector<changed_climate> changed_climates;
	game_memory::climates checked;
	ULONGLONG check_time = 0;

	bool has_values(const changed_list &list, const std::vector<float> &values)
	{
		std::vector<float> current(values.size());
		return game_memory::copy_floats(current.data(), list.values, current.size()) && current == values;
	}

	bool write(const changed_list &list, const std::vector<float> &values)
	{
		return has_values(list, values) || game_memory::copy_floats(list.values, values.data(), values.size());
	}

	// Reads the original values, even if the list has already been changed.
	bool read_original(const float_list &source, const changed_climate *const previous, changed_list &result)
	{
		result.values = source.values;
		result.original.resize(source.count);
		if (!game_memory::copy_floats(result.original.data(), source.values, source.count))
		{
			return false;
		}
		if (previous)
		{
			const auto known = std::find_if(previous->lists.begin(), previous->lists.end(),
				[&source](const changed_list &list) { return list.values == source.values; });
			if (known != previous->lists.end() && known->written == result.original)
			{
				result.original = known->original;
			}
		}
		return std::all_of(result.original.begin(), result.original.end(),
			[](const float value) { return std::isfinite(value) && std::abs(value) < 1000; });
	}

	bool cool(const std::uint8_t *const climate)
	{
		static game_memory::sky_profile profiles[game_memory::max_sky_profiles];
		const std::size_t count = game_memory::read_sky_profiles(climate, profiles);
		if (count == 0)
		{
			return false;
		}
		const auto previous = std::find_if(changed_climates.begin(), changed_climates.end(),
			[climate](const changed_climate &entry) { return entry.climate == climate; });
		const changed_climate *const known = previous != changed_climates.end() ? &*previous : nullptr;

		changed_climate result;
		result.climate = climate;
		float highest = -1000;
		for (std::size_t index = 0; index < count; ++index)
		{
			changed_list temperature;
			if (!read_original(profiles[index].temperature, known, temperature))
			{
				return false;
			}
			highest = std::max(highest, *std::max_element(temperature.original.begin(), temperature.original.end()));
			result.lists.push_back(std::move(temperature));
		}
		const float difference = std::min(0.0f, snow::highest_temperature - highest);
		for (changed_list &list : result.lists)
		{
			list.written = list.original;
			for (float &temperature : list.written)
			{
				temperature += difference;
			}
		}

		// Some climates of mods have no snow, so it would not snow or rain.
		for (std::size_t index = 0; index < count; ++index)
		{
			if (!profiles[index].bad_weather)
			{
				continue;
			}
			changed_list rain;
			changed_list snow;
			if (!read_original(profiles[index].rain, nullptr, rain) || !read_original(profiles[index].snow, known, snow))
			{
				return false;
			}
			snow.written = snow.original;
			for (std::size_t skybox = 0; skybox < snow.written.size(); ++skybox)
			{
				if (snow.written[skybox] <= 0)
				{
					snow.written[skybox] = rain.original[skybox];
				}
			}
			if (snow.written != snow.original)
			{
				result.lists.push_back(std::move(snow));
			}
		}

		// Kept even if writing fails, so that everything can be restored.
		if (!known)
		{
			changed_climates.emplace_back();
		}
		changed_climate &entry = known ? *previous : changed_climates.back();
		entry = std::move(result);
		return std::all_of(entry.lists.begin(), entry.lists.end(),
			[](const changed_list &list) { return write(list, list.written); });
	}

	void restore()
	{
		for (const changed_climate &entry : changed_climates)
		{
			for (const changed_list &list : entry.lists)
			{
				// Other values mean that the game has replaced the climate.
				if (has_values(list, list.written))
				{
					write(list, list.original);
				}
			}
		}
		changed_climates.clear();
	}

	// The next climate is already mixed with the current one.
	bool cool_climates(const game_memory::climates &found)
	{
		checked = found;
		check_time = GetTickCount64() + check_interval;
		const bool changed = found.current && cool(found.current);
		return (!found.next || cool(found.next)) && changed;
	}
}

namespace snow
{
	void initialize(const game_memory::addresses &source, const bool is_supported)
	{
		memory = &source;
		supported = is_supported;
		active = false;
	}

	void shutdown()
	{
		change(false);
		supported = false;
	}

	bool is_supported()
	{
		return supported;
	}

	bool change(const bool is_active)
	{
		if (!is_active)
		{
			restore();
			active = false;
			return true;
		}
		game_memory::climates found;
		if (!supported || !game_memory::read_climates(*memory, found))
		{
			return false;
		}
		if (!cool_climates(found))
		{
			change(false);
			return false;
		}
		active = true;
		return true;
	}

	bool is_active()
	{
		return active;
	}

	void update()
	{
		game_memory::climates found;
		if (!active || !game_memory::read_climates(*memory, found))
		{
			return;
		}
		if (found.current != checked.current || found.next != checked.next || GetTickCount64() >= check_time)
		{
			cool_climates(found);
		}
	}
}
