#include "graphics/beacons.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace
{
	using game_memory::ambient_colors;
	using game_memory::ambient_light;
	using game_memory::lamp_color;
	using settings::light_tint;

	// The game calculates with linear colors.
	constexpr float screen_gamma = 2.2f;

	struct glow
	{
		const char *model;
		int hue;
	};

	// A white glow. Only this model and an orange one, which the game does not use either, have its material.
	constexpr char colored_glow[] = "/model/flare/uniform_white_amplified.pmd";
	constexpr lamp_color original_glow_color = {{1, 1, 1}};
	// Without a glow that can be colored: the models of the game with their hue in degrees.
	constexpr glow glows[] = {{"/model/flare/vehicle_beacon_red.pmd", 0}, {"/model/flare/vehicle_orange_amplified.pmd", 30},
		{"/model/flare/vehicle_yellow.pmd", 52}, {"/model/flare/vehicle_green.pmd", 120},
		{"/model/flare/vehicle_beacon_blue.pmd", 220}};
	constexpr char white_glow[] = "/model/flare/vehicle_white_amplified.pmd";
	// Colors with a lower saturation look more like white, in percent.
	constexpr int lowest_colored_saturation = 40;
	// In the game, blue beacons have about half the brightness of orange ones.
	constexpr float blue_dimming = 0.5f;

	struct changed_beacon
	{
		// Contains the colors that were written.
		ambient_light light;
		ambient_colors original;
		// The model for the glow that replaces the original one, or null.
		const char *flare = nullptr;
	};

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	// The changed beacons, also the ones of a vehicle that cannot be found at the moment. They are only used to recognize the beacons
	// again: the game removes them together with the vehicle, so only beacons found in the same frame are changed.
	std::vector<changed_beacon> changed_beacons;
	constexpr std::size_t max_changed_beacons = 1024;
	beacons::state shown;
	bool glow_supported = false;
	// The file of the material with the color that was written, or empty if it has its original color.
	std::string glow_file;
	lamp_color glow_color;
	// The game may need some time until it has loaded the material.
	int failed_frames = 0;
	constexpr int allowed_failed_frames = 300;

	// Returns the most similar model for the glow, or null for the original one.
	const char *glow_of(const light_tint &selected)
	{
		if (!selected.custom)
		{
			return nullptr;
		}
		if (glow_supported)
		{
			return colored_glow;
		}
		if (selected.saturation < lowest_colored_saturation)
		{
			return white_glow;
		}
		const auto distance = [&selected](const glow &item)
		{
			const int difference = std::abs(selected.hue - item.hue);
			return (std::min)(difference, 360 - difference);
		};
		return std::min_element(std::begin(glows), std::end(glows), [&distance](const glow &first, const glow &second)
		{
			return distance(first) < distance(second);
		})->model;
	}

	bool is_same(const ambient_colors &first, const ambient_colors &second)
	{
		return std::memcmp(&first, &second, sizeof(ambient_colors)) == 0;
	}

	// The brightness that is perceived.
	float luminance(const lamp_color &color)
	{
		return 0.2126f * color.parts[0] + 0.7152f * color.parts[1] + 0.0722f * color.parts[2];
	}

	lamp_color linear_color(const light_tint &selected)
	{
		const daytime_lights::color color = daytime_lights::color_of(selected.hue, selected.saturation);
		lamp_color result;
		for (int index = 0; index < 3; ++index)
		{
			result.parts[index] = std::pow(color.parts[index], screen_gamma);
		}
		return result;
	}

	bool is_same(const lamp_color &first, const lamp_color &second)
	{
		return std::memcmp(&first, &second, sizeof(lamp_color)) == 0;
	}

	ambient_colors apply(const ambient_colors &original, const light_tint &selected)
	{
		if (!selected.custom)
		{
			return original;
		}
		const lamp_color tint = linear_color(selected);
		const float blue = (std::max)(tint.parts[2] - (std::max)(tint.parts[0], tint.parts[1]), 0.0f);
		const float brightness = 1 - blue * blue_dimming;
		ambient_colors result = original;
		for (lamp_color &part : result.parts)
		{
			const float factor = luminance(part) / luminance(tint) * brightness;
			for (int index = 0; index < 3; ++index)
			{
				part.parts[index] = tint.parts[index] * factor;
			}
		}
		return result;
	}

	// Returns the beacon with its original values if it was changed before.
	changed_beacon identify(const ambient_light &light)
	{
		const auto known = std::find_if(changed_beacons.begin(), changed_beacons.end(), [&light](const changed_beacon &item)
		{
			// Other values mean that the game has created another light at this place.
			return item.light.data == light.data && item.light.type == light.type && is_same(item.light.colors, light.colors);
		});
		return known != changed_beacons.end() ? *known : changed_beacon{light, light.colors};
	}

	void change(changed_beacon &item, const light_tint &selected)
	{
		const ambient_colors colors = apply(item.original, selected);
		if (!is_same(colors, item.light.colors) && game_memory::write_ambient_light(item.light, colors))
		{
			item.light.colors = colors;
		}
		const char *const flare = glow_of(selected);
		if (flare != item.flare)
		{
			// Without a path, the original model is loaded again. A failure is not repeated in every frame.
			game_memory::change_flare(*memory, item.light, flare);
			item.flare = flare;
		}
	}

	void restore_glow()
	{
		game_memory::flare_material material;
		if (!glow_file.empty() && game_memory::find_flare_material(*memory, glow_file.c_str(), material)
			&& is_same(material.color, glow_color))
		{
			game_memory::write_flare_color(*memory, material, original_glow_color);
		}
		glow_file.clear();
	}

	// All replaced glows share one material, so one of them is enough.
	void color_glow(const changed_beacon &item, const light_tint &selected)
	{
		game_memory::flare_material material;
		// The material has its original color if the game has loaded it again.
		if (!game_memory::read_flare_material(item.light, material) || (!is_same(material.color, original_glow_color)
			&& (glow_file.empty() || !is_same(material.color, glow_color))))
		{
			if (++failed_frames >= allowed_failed_frames)
			{
				// The next frame uses the most similar glow.
				glow_supported = false;
				restore_glow();
			}
			return;
		}
		failed_frames = 0;
		const lamp_color color = linear_color(selected);
		if (!is_same(color, material.color) && game_memory::write_flare_color(*memory, material, color))
		{
			glow_file = material.file;
			glow_color = color;
		}
	}

	// The color as shown on the screen. Its brightest part is always 1.
	void show_original(const lamp_color &color)
	{
		const float highest = (std::max)({color.parts[0], color.parts[1], color.parts[2]});
		for (int index = 0; highest > 0 && index < 3; ++index)
		{
			shown.original.parts[index] = std::pow((std::max)(color.parts[index], 0.0f) / highest, 1 / screen_gamma);
		}
	}
}

namespace beacons
{
	bool operator==(const state &first, const state &second)
	{
		return first.available == second.available && first.vehicle_loaded == second.vehicle_loaded
			&& std::equal(first.original.parts, first.original.parts + 3, second.original.parts);
	}

	void initialize(const game_memory::addresses &source, const bool is_supported, const bool is_glow_supported)
	{
		memory = &source;
		supported = is_supported;
		glow_supported = is_glow_supported;
		glow_file.clear();
		failed_frames = 0;
		changed_beacons.clear();
		shown = state();
	}

	void shutdown()
	{
		update(light_tint());
		changed_beacons.clear();
		shown = state();
		supported = false;
	}

	bool is_supported()
	{
		return supported;
	}

	void update(const light_tint &selected)
	{
		shown = state();
		static ambient_light found[game_memory::max_beacons];
		const int count = supported ? game_memory::read_beacons(*memory, found) : -1;
		shown.vehicle_loaded = count >= 0;
		std::vector<changed_beacon> next;
		for (int index = 0; index < count; ++index)
		{
			const bool listed_twice = std::any_of(found, found + index, [index](const ambient_light &other)
			{
				return other.data == found[index].data;
			});
			if (!listed_twice)
			{
				next.push_back(identify(found[index]));
			}
		}
		changed_beacons.erase(std::remove_if(changed_beacons.begin(), changed_beacons.end(), [&next](const changed_beacon &item)
		{
			return std::any_of(next.begin(), next.end(), [&item](const changed_beacon &other)
			{
				return other.light.data == item.light.data;
			});
		}), changed_beacons.end());
		if (changed_beacons.size() > max_changed_beacons)
		{
			// The first ones belong to the oldest vehicle.
			changed_beacons.erase(changed_beacons.begin(), changed_beacons.end() - max_changed_beacons);
		}
		if (!selected.custom)
		{
			restore_glow();
		}
		bool colored = false;
		for (changed_beacon &item : next)
		{
			change(item, selected);
			if (item.flare == colored_glow && !colored && game_memory::has_flare(item.light))
			{
				color_glow(item, selected);
				colored = true;
			}
			if (item.flare || !is_same(item.light.colors, item.original))
			{
				changed_beacons.push_back(item);
			}
		}
		shown.available = !next.empty();
		if (shown.available)
		{
			show_original(next.front().original.parts[0]);
		}
	}

	const state &current()
	{
		return shown;
	}
}
