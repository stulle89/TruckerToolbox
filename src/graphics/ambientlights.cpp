#include "graphics/ambientlights.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>
#include <vector>

namespace
{
	using game_memory::ambient_colors;
	using game_memory::ambient_light;
	using game_memory::lamp_color;

	// The game calculates with linear colors.
	constexpr float screen_gamma = 2.2f;

	struct changed_light
	{
		// Contains the colors that were written.
		ambient_light light;
		ambient_colors original;
	};

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	std::vector<changed_light> changed_lights;
	ambient_lights::state shown;

	bool is_same(const ambient_colors &first, const ambient_colors &second)
	{
		return std::memcmp(&first, &second, sizeof(ambient_colors)) == 0;
	}

	bool is_valid(const ambient_colors &colors)
	{
		for (const lamp_color &color : colors.parts)
		{
			for (const float part : color.parts)
			{
				// Also false if the value is not a number.
				if (!(part >= 0 && part <= 100000))
				{
					return false;
				}
			}
		}
		return true;
	}

	// The brightness that is perceived.
	float luminance(const lamp_color &color)
	{
		return 0.2126f * color.parts[0] + 0.7152f * color.parts[1] + 0.0722f * color.parts[2];
	}

	lamp_color selected_color(const settings::light_tint &selected)
	{
		const daytime_lights::color color = daytime_lights::color_of(selected.hue, selected.saturation);
		lamp_color result;
		for (int index = 0; index < 3; ++index)
		{
			result.parts[index] = std::pow(color.parts[index], screen_gamma);
		}
		return result;
	}

	// All colors look about as bright as the original one, otherwise blue would be very dark.
	ambient_colors apply(const ambient_colors &original, const settings::light_tint &selected, const float level)
	{
		ambient_colors result = original;
		const lamp_color tint = selected_color(selected);
		for (lamp_color &color : result.parts)
		{
			const float factor = luminance(color) / luminance(tint);
			for (int index = 0; index < 3; ++index)
			{
				color.parts[index] = (selected.custom ? tint.parts[index] * factor : color.parts[index]) * level;
			}
		}
		return result;
	}

	void restore(const changed_light &item)
	{
		if (!is_same(item.light.colors, item.original))
		{
			game_memory::write_ambient_light(item.light, item.original);
		}
	}

	void restore_all()
	{
		std::for_each(changed_lights.begin(), changed_lights.end(), restore);
		changed_lights.clear();
	}

	// The color as shown on the screen. Its brightest part is always 1.
	void show_original(const lamp_color &color)
	{
		const float highest = (std::max)({color.parts[0], color.parts[1], color.parts[2]});
		for (int index = 0; highest > 0 && index < 3; ++index)
		{
			shown.original.parts[index] = std::pow(color.parts[index] / highest, 1 / screen_gamma);
		}
	}
}

namespace ambient_lights
{
	bool operator==(const state &first, const state &second)
	{
		return first.available == second.available && first.vehicle_loaded == second.vehicle_loaded
			&& std::equal(first.original.parts, first.original.parts + 3, second.original.parts);
	}

	void initialize(const game_memory::addresses &source, const bool is_supported)
	{
		memory = &source;
		supported = is_supported;
		changed_lights.clear();
		shown = state();
	}

	void shutdown()
	{
		restore_all();
		shown = state();
		supported = false;
	}

	bool is_supported()
	{
		return supported;
	}

	void update(const settings::light_tint &selected, const settings::ambient_brightness brightness)
	{
		shown = state();
		ambient_light found[game_memory::max_ambient_lights];
		const int count = supported ? game_memory::read_ambient_lights(*memory, found) : -1;
		if (count <= 0)
		{
			restore_all();
			shown.vehicle_loaded = count == 0;
			return;
		}
		shown.vehicle_loaded = true;

		std::vector<changed_light> next;
		for (int index = 0; index < count; ++index)
		{
			const bool listed_twice = std::any_of(found, found + index, [&found, index](const ambient_light &other)
			{
				return other.data == found[index].data;
			});
			if (listed_twice || !is_valid(found[index].colors))
			{
				continue;
			}
			changed_light item{found[index], found[index].colors};
			const auto known = std::find_if(changed_lights.begin(), changed_lights.end(), [&item](const changed_light &other)
			{
				return other.light.data == item.light.data;
			});
			if (known != changed_lights.end())
			{
				// Other colors mean that the game has loaded the light again.
				if (known->light.type == item.light.type && is_same(known->light.colors, item.light.colors))
				{
					item.original = known->original;
				}
				changed_lights.erase(known);
			}
			const ambient_colors target = apply(item.original, selected, settings::ambient_level(brightness));
			if (!is_same(target, item.light.colors) && game_memory::write_ambient_light(item.light, target))
			{
				item.light.colors = target;
			}
			next.push_back(item);
		}
		// The remaining ones belong to the previous vehicle.
		restore_all();
		changed_lights = std::move(next);
		shown.available = !changed_lights.empty();
		if (shown.available)
		{
			show_original(changed_lights.front().original.parts[0]);
		}
	}

	const state &current()
	{
		return shown;
	}
}
