#include "graphics/maparrow.h"

#include "graphics/daytimelights.h"

#include <algorithm>
#include <cmath>

namespace
{
	// The difference between the two halves in the game, #12AEFF and #0D82D0. Their saturation is the same.
	constexpr int hue_difference = 3;
	constexpr float brightness_ratio = 208.0f / 255;

	// The shape in pixels, measured in the picture of the game. The left half mirrors the right one.
	constexpr float center = map_arrow_picture::size / 2.0f;
	constexpr float tip_y = 16.75f;
	constexpr float corner_x = 16.5f;
	constexpr float corner_y = 41.85f;
	constexpr float notch_y = 38.6f;
	constexpr float border = 0.95f;
	constexpr float disc_width = 25;
	constexpr float disc_height = 20;
	constexpr float disc_opacity = 38.0f / 255;

	// How much of a pixel is covered, from 0 to 1.
	struct coverage
	{
		float color = 0;
		// The color and the border.
		float arrow = 0;
		float disc = 0;
	};

	float line_distance(const float x, const float y, const float start_y, const float end_x, const float end_y)
	{
		const float height = end_y - start_y;
		const float position = (x * end_x + (y - start_y) * height) / (end_x * end_x + height * height);
		const float nearest = (std::min)(1.0f, (std::max)(0.0f, position));
		return std::hypot(x - nearest * end_x, y - start_y - nearest * height);
	}

	coverage cover(const int column, const int row)
	{
		// The average of some positions in the pixel.
		constexpr int samples = 8;
		constexpr float share = 1.0f / (samples * samples);
		coverage result;
		for (int sample = 0; sample < samples * samples; ++sample)
		{
			// The distance from the center line.
			const float x = std::abs(column + (sample % samples + 0.5f) / samples - center);
			const float y = row + (sample / samples + 0.5f) / samples;
			const bool inside = y > tip_y + (corner_y - tip_y) * x / corner_x
				&& y < notch_y + (corner_y - notch_y) * x / corner_x;
			const bool covered = inside || line_distance(x, y, tip_y, corner_x, corner_y) < border
				|| line_distance(x, y, notch_y, corner_x, corner_y) < border;
			result.color += inside ? share : 0;
			result.arrow += covered ? share : 0;
			result.disc += std::hypot(x / disc_width, (y - center) / disc_height) < 1 ? share : 0;
		}
		return result;
	}

	// Only the colors change, so the shape is calculated once.
	const std::vector<coverage> &arrow_shape()
	{
		static const std::vector<coverage> shape = []
		{
			std::vector<coverage> result;
			result.reserve(map_arrow_picture::size * map_arrow_picture::size);
			for (int row = 0; row < map_arrow_picture::size; ++row)
			{
				for (int column = 0; column < map_arrow_picture::size; ++column)
				{
					result.push_back(cover(column, row));
				}
			}
			return result;
		}();
		return shape;
	}

	// Blends a part of the color with the white border like the game, which uses linear colors for it.
	std::uint8_t blend_with_white(const float part, const float amount)
	{
		const float linear = part <= 0.04045f ? part / 12.92f : std::pow((part + 0.055f) / 1.055f, 2.4f);
		const float blended = 1 - amount + linear * amount;
		const float screen = blended <= 0.0031308f ? blended * 12.92f : 1.055f * std::pow(blended, 1 / 2.4f) - 0.055f;
		return static_cast<std::uint8_t>((std::min)(1.0f, (std::max)(0.0f, screen)) * 255 + 0.5f);
	}
}

namespace map_arrow_picture
{
	settings::map_color right_color(const settings::map_color &left)
	{
		settings::map_color result = left;
		result.hue = (left.hue + hue_difference) % 360;
		result.brightness = static_cast<int>(left.brightness * brightness_ratio + 0.5f);
		return result;
	}

	std::vector<pixel> draw(const settings::map_color &left)
	{
		const settings::map_color sides[] = {left, right_color(left)};
		daytime_lights::color colors[2];
		for (int side = 0; side < 2; ++side)
		{
			colors[side] = daytime_lights::color_of(sides[side].hue, sides[side].saturation);
			for (float &part : colors[side].parts)
			{
				part *= sides[side].brightness / static_cast<float>(settings::highest_map_brightness);
			}
		}
		std::vector<pixel> result;
		result.reserve(size * size);
		for (const coverage &covered : arrow_shape())
		{
			const int column = static_cast<int>(result.size()) % size;
			const daytime_lights::color &color = colors[column < size / 2 ? 0 : 1];
			const float opacity = covered.arrow + (1 - covered.arrow) * covered.disc * disc_opacity;
			// White outside of the arrow, so that its edge does not get darker.
			result.push_back({blend_with_white(color.parts[0], covered.color),
				blend_with_white(color.parts[1], covered.color), blend_with_white(color.parts[2], covered.color),
				static_cast<std::uint8_t>(opacity * 255 + 0.5f)});
		}
		return result;
	}
}
