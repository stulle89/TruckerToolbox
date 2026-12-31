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

	constexpr int low_beam = 0;
	constexpr int high_beam = 1;

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	// The data of the game that contains the values, or null if they are not known yet.
	std::uint8_t *data = nullptr;
	const std::uint8_t *data_type = nullptr;
	headlight_values original;
	headlight_values written;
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

	headlight_values apply(const headlights::options &selected)
	{
		headlight_values result = original;
		const float *const color = color_of(selected.color);
		const float lowest_angle = static_cast<float>(settings::light_degrees(selected.angle));
		for (headlight_beam &beam : result.beams)
		{
			beam.range *= selected.range / 10.0f;
			beam.angle = beam.angle < lowest_angle ? lowest_angle : beam.angle;
			for (int first = 0; first < game_memory::beam_color_parts; first += 3)
			{
				float *const parts = beam.colors + first;
				// Another color keeps the brightness of the original one.
				const float brightness = color ? luminance(parts) / luminance(color) : 1;
				for (int index = 0; index < 3; ++index)
				{
					parts[index] = (color ? color[index] * brightness : parts[index]) * (selected.brightness / 10.0f);
				}
			}
		}
		return result;
	}

	// Other vehicles can still use the data of the previous one.
	void release_data()
	{
		if (data)
		{
			game_memory::restore_headlights(data, data_type, written, original);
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
			&& first.high_range == second.high_range && first.angle == second.angle;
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
		shown.available = true;
		shown.low_range = static_cast<int>(std::lround(written.beams[low_beam].range));
		shown.high_range = static_cast<int>(std::lround(written.beams[high_beam].range));
		shown.angle = static_cast<int>(std::lround(written.beams[low_beam].angle));
	}

	const state &current()
	{
		return shown;
	}
}
