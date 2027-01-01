#include "graphics/headlights.h"

#include <cmath>
#include <cstring>

namespace
{
	using game_memory::headlight_beam;
	using game_memory::headlight_values;

	// Colors of the headlights of the game. Only the ratio of their parts is used.
	constexpr float halogen_color[] = {6.0f, 5.417f, 3.229f};
	constexpr float xenon_color[] = {7.0f, 6.712f, 5.512f};
	constexpr float led_color[] = {5.118f, 5.557f, 6.5f};
	// Blue compared to red. It is 0.79 for xenon lights, 1 for the white lights of modern cars in ATS, and 1.27 for LED lights.
	constexpr float lowest_led_blue = 0.9f;

	constexpr int low_beam = 0;
	constexpr int high_beam = 1;

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	// The data of the game that contains the values, or null if they are not known yet.
	std::uint8_t *data = nullptr;
	const std::uint8_t *data_type = nullptr;
	headlight_values original;
	headlight_values written;
	// The high beam with the selected options, also while it is replaced.
	headlight_beam selected_high_beam;
	game_memory::beam_masks masks;
	headlights::state shown;

	bool is_same(const headlight_values &first, const headlight_values &second)
	{
		return std::memcmp(&first, &second, sizeof(headlight_values)) == 0;
	}

	// Also false if the value is not a number.
	bool is_between(const float value, const float lowest, const float highest)
	{
		return value >= lowest && value <= highest;
	}

	bool is_valid(const headlight_values &values)
	{
		for (const headlight_beam &beam : values.beams)
		{
			if (!is_between(beam.range, 0, 100000) || !is_between(beam.angle, 0, 180))
			{
				return false;
			}
			for (const float part : beam.colors)
			{
				if (!is_between(part, 0, 100000))
				{
					return false;
				}
			}
		}
		for (const float pitch : values.pitch)
		{
			if (!is_between(pitch, -90, 90))
			{
				return false;
			}
		}
		return values.beams[low_beam].range > 0 && values.beams[low_beam].angle > 0;
	}

	const float *color_of(const settings::light_color color)
	{
		return color == settings::light_color::halogen ? halogen_color
			: color == settings::light_color::xenon ? xenon_color
			: color == settings::light_color::led ? led_color : nullptr;
	}

	// How bright a color appears.
	float luminance(const float *const color)
	{
		return 0.2126f * color[0] + 0.7152f * color[1] + 0.0722f * color[2];
	}

	bool is_led(const float *const color)
	{
		return color[2] > 0 && color[2] >= lowest_led_blue * color[0];
	}

	headlight_values apply(const headlights::options &selected)
	{
		headlight_values result = original;
		for (float &pitch : result.pitch)
		{
			pitch += selected.tilt;
		}
		const float *const color = color_of(selected.color);
		const float lowest_angle = static_cast<float>(settings::light_degrees(selected.angle));
		for (headlight_beam &beam : result.beams)
		{
			const bool matrix = selected.only_low_beam && &beam == result.beams + high_beam;
			beam.range *= matrix ? 1 : selected.range / 10.0f;
			const float factor = (matrix ? selected.matrix_brightness : selected.brightness) / 10.0f;
			beam.angle = beam.angle < lowest_angle ? lowest_angle : beam.angle;
			for (int first = 0; first < game_memory::beam_color_parts; first += 3)
			{
				float *const parts = beam.colors + first;
				// Another color keeps the brightness of the original one.
				const float brightness = color ? luminance(parts) / luminance(color) : 1;
				for (int index = 0; index < 3; ++index)
				{
					parts[index] = (color ? color[index] * brightness : parts[index]) * factor;
				}
			}
		}
		selected_high_beam = result.beams[high_beam];
		if (selected.only_low_beam)
		{
			for (int index = low_beam + 1; index < game_memory::beam_count; ++index)
			{
				result.beams[index] = result.beams[low_beam];
			}
		}
		return result;
	}

	// The function for it is only known if the matrix high beam is supported.
	void change_masks(const bool only_low_beam)
	{
		if (memory->assign_mask)
		{
			game_memory::change_beam_masks(*memory, data, data_type, only_low_beam, masks);
		}
	}

	// Other vehicles can still use the data of the previous one.
	void release_data()
	{
		if (data)
		{
			game_memory::restore_headlights(data, data_type, written, original);
			change_masks(false);
		}
		data = nullptr;
		shown = headlights::state();
	}
}

namespace headlights
{
	bool operator==(const state &first, const state &second)
	{
		return first.available == second.available && first.low_range == second.low_range
			&& first.high_range == second.high_range && first.angle == second.angle && first.led == second.led;
	}

	void initialize(const game_memory::addresses &source, const bool is_supported)
	{
		memory = &source;
		supported = is_supported;
		data = nullptr;
		shown = state();
	}

	void shutdown()
	{
		release_data();
		supported = false;
	}

	bool is_supported()
	{
		return supported;
	}

	void update(const options &selected)
	{
		std::uint8_t *found = nullptr;
		const std::uint8_t *type = nullptr;
		headlight_values values;
		if (!supported || !game_memory::read_headlights(*memory, found, type, values) || !is_valid(values))
		{
			release_data();
			return;
		}
		if (found != data)
		{
			release_data();
		}
		// Other values mean that the game has loaded its data again.
		if (!data || type != data_type || !is_same(values, written))
		{
			data = found;
			data_type = type;
			original = values;
			written = values;
		}

		const headlight_values target = apply(selected);
		if (!is_same(target, values) && game_memory::write_headlights(data, target))
		{
			written = target;
		}
		change_masks(selected.only_low_beam);
		shown.available = true;
		shown.low_range = static_cast<int>(std::lround(written.beams[low_beam].range));
		shown.high_range = static_cast<int>(std::lround(selected_high_beam.range));
		shown.angle = static_cast<int>(std::lround(written.beams[low_beam].angle));
		shown.led = is_led(written.beams[low_beam].colors);
	}

	const game_memory::headlight_beam *selected_high_beam_values()
	{
		return shown.available ? &selected_high_beam : nullptr;
	}

	const state &current()
	{
		return shown;
	}
}
