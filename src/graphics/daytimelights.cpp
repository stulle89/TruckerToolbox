#include "graphics/daytimelights.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace
{
	using game_memory::lamp_color;

	// The game calculates with linear colors.
	constexpr float screen_gamma = 2.2f;

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	// The data of the game that contains the color, or null if it is not known yet.
	std::uint8_t *setup = nullptr;
	const std::uint8_t *setup_type = nullptr;
	lamp_color original;
	lamp_color written;
	// The data of the cabin that contains the factor for the low beam, or null if it is not known
	// yet.
	std::uint8_t *cabin = nullptr;
	const std::uint8_t *cabin_type = nullptr;
	float original_brightness = 0;
	float written_brightness = 0;
	daytime_lights::state shown;

	bool is_same(const lamp_color &first, const lamp_color &second)
	{
		return std::memcmp(&first, &second, sizeof(lamp_color)) == 0;
	}

	float highest_part(const lamp_color &color)
	{
		return (std::max)({color.parts[0], color.parts[1], color.parts[2]});
	}

	bool is_valid(const lamp_color &color)
	{
		for (const float part : color.parts)
		{
			// Also false if the value is not a number.
			if (!(part >= 0 && part <= 100000))
			{
				return false;
			}
		}
		return highest_part(color) > 0;
	}

	// The color also contains the brightness.
	lamp_color apply(const settings::light_tint &selected, const settings::daytime_brightness brightness)
	{
		const float level = brightness == settings::daytime_brightness::standard ? 1 : settings::daytime_level(brightness);
		lamp_color result = original;
		if (!selected.custom)
		{
			for (float &part : result.parts)
			{
				part *= level;
			}
			return result;
		}
		const daytime_lights::color color = daytime_lights::color_of(selected.hue, selected.saturation);
		for (int index = 0; index < 3; ++index)
		{
			result.parts[index] = std::pow(color.parts[index], screen_gamma) * highest_part(original) * level;
		}
		return result;
	}

	// Other vehicles can still use the data of the previous one.
	void release_setup()
	{
		if (setup)
		{
			game_memory::restore_daytime_color(setup, setup_type, written, original);
		}
		setup = nullptr;
	}

	void release_cabin()
	{
		if (cabin)
		{
			game_memory::restore_daytime_brightness(cabin, cabin_type, written_brightness, original_brightness);
		}
		cabin = nullptr;
	}

	void update_color(const settings::light_tint &selected, const settings::daytime_brightness brightness)
	{
		std::uint8_t *found = nullptr;
		const std::uint8_t *type = nullptr;
		bool shared = false;
		lamp_color color;
		if (!supported || !game_memory::read_daytime_color(*memory, found, type, shared, color)
			// The color is black after the lights were switched off here.
			|| (!is_valid(color) && !(found == setup && type == setup_type && is_same(color, written))))
		{
			release_setup();
			return;
		}
		if (found != setup)
		{
			release_setup();
		}
		// Another color means that the game has loaded its data again.
		if (!setup || type != setup_type || !is_same(color, written))
		{
			setup = found;
			setup_type = type;
			original = color;
			written = color;
		}

		const lamp_color target = apply(selected, brightness);
		if (!is_same(target, color) && game_memory::write_daytime_color(setup, target))
		{
			written = target;
		}
		shown.available = true;
		shown.shared = shared;
		for (int index = 0; index < 3; ++index)
		{
			shown.original.parts[index] = std::pow(original.parts[index] / highest_part(original), 1 / screen_gamma);
		}
	}

	void update_brightness(const settings::daytime_brightness selected)
	{
		std::uint8_t *found = nullptr;
		const std::uint8_t *type = nullptr;
		float brightness = 0;
		// The comparison is also false if the value is not a number.
		if (!shown.available || !game_memory::read_daytime_brightness(*memory, found, type, brightness)
			|| !(brightness >= 0 && brightness <= 100))
		{
			release_cabin();
			return;
		}
		if (found != cabin)
		{
			release_cabin();
		}
		// Another value means that the game has loaded its data again.
		if (!cabin || type != cabin_type || brightness != written_brightness)
		{
			cabin = found;
			cabin_type = type;
			original_brightness = brightness;
			written_brightness = brightness;
		}

		// The game multiplies the color, which already contains the selected brightness, by it.
		const float target = selected == settings::daytime_brightness::standard ? original_brightness
			: selected == settings::daytime_brightness::off ? 0.0f : 1.0f;
		if (target != brightness && game_memory::write_daytime_brightness(cabin, target))
		{
			written_brightness = target;
		}
		shown.off_with_low_beam = original_brightness == 0;
	}
}

namespace daytime_lights
{
	bool operator==(const state &first, const state &second)
	{
		return first.available == second.available && first.shared == second.shared
			&& first.off_with_low_beam == second.off_with_low_beam
			&& std::equal(first.original.parts, first.original.parts + 3, second.original.parts);
	}

	color color_of(const int hue, const int saturation)
	{
		color result;
		for (int index = 0; index < 3; ++index)
		{
			// Red, green and blue have their full brightness at 0, 120 and 240 degrees.
			const int distance = std::abs((hue - index * 120 + 540) % 360 - 180);
			const float pure = distance <= 60 ? 1 : distance >= 120 ? 0 : (120 - distance) / 60.0f;
			result.parts[index] = 1 - saturation / 100.0f * (1 - pure);
		}
		return result;
	}

	void initialize(const game_memory::addresses &source, const bool is_supported)
	{
		memory = &source;
		supported = is_supported;
		setup = nullptr;
		cabin = nullptr;
		shown = state();
	}

	void shutdown()
	{
		release_setup();
		release_cabin();
		shown = state();
		supported = false;
	}

	bool is_supported()
	{
		return supported;
	}

	void update(const settings::light_tint &selected, const settings::daytime_brightness selected_brightness)
	{
		shown = state();
		update_color(selected, selected_brightness);
		update_brightness(selected_brightness);
	}

	const state &current()
	{
		return shown;
	}
}
