#include "graphics/barriers.h"

#include "graphics/daytimelights.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace
{
	using game_memory::no_texture;

	struct pixel_color
	{
		std::uint8_t red;
		std::uint8_t green;
		std::uint8_t blue;
		std::uint8_t opacity;
	};
	static_assert(sizeof(pixel_color) == 4);

	// A picture consists of two halves side by side, between which the game changes. The models show each
	// half mirrored above and below its lower edge, and the one of the dead ends also mirrored at its right
	// edge. Together, the parts form one symbol.
	struct barrier
	{
		// The file of the material and the name of the new texture.
		const char *material;
		const char *texture;
		// The size of a half in pixels.
		int width;
		int height;
		// The center of the symbol in a half, and the pixels per meter there.
		float center_x;
		float center_y;
		float scale_x;
		float scale_y;
	};

	constexpr int barrier_count = 2;
	constexpr barrier ets2_barriers[barrier_count] = {
		{"/automat/2d/2d73ab4e6d0477d9.mat", "/truckertoolbox/dead_end.tobj", 128, 128, 126.0f, 125.2f, 228, 234},
		{"/automat/c8/c8b9e2c1ab806aa0.mat", "/truckertoolbox/direction_blocker.tobj", 256, 128, 128, 125.8f, 206, 195}};
	// The second one is also used by a model for curves.
	constexpr barrier ats_barriers[barrier_count] = {
		{"/automat/e1/e147e0e918767fa0.mat", "/truckertoolbox/dead_end.tobj", 128, 128, 126.7f, 128.0f, 233, 240},
		{"/automat/59/59220af9a2a5a3ff.mat", "/truckertoolbox/direction_blocker.tobj", 256, 128, 128, 125.8f, 206, 195}};
	const barrier *barrier_types = ets2_barriers;
	constexpr int half_count = 2;
	// In smaller levels, the dot would shine through at the opposite edge of the picture.
	constexpr int level_count = 3;
	static_assert(level_count <= game_memory::max_texture_levels);
	// In meters.
	constexpr float dot_radius = 0.065f;
	constexpr float dot_edge = 0.02f;
	constexpr pixel_color dot_colors[half_count] = {{255, 205, 70, 215}, {255, 240, 40, 255}};
	// The brightness of the first half in relation to the second one, for other colors.
	constexpr float dark_half = 0.8f;

	// The number of the texture is no_texture as long as it does not exist.
	struct barrier_state
	{
		std::uint16_t dots = no_texture;
		// The texture of the game while the material shows the dots.
		std::uint16_t original = no_texture;
		// The color of the dots in their texture.
		settings::map_color color;
		// From 0 to 1 for each pixel of a half, once the dots have been drawn. Only the color can change.
		std::vector<float> shape[level_count];
	};

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	barrier_state states[barrier_count];

	// From 0 to 1, for a position in the largest level.
	float coverage(const barrier &type, const float x, const float y)
	{
		const float distance = std::hypot((x - type.center_x) / type.scale_x, (y - type.center_y) / type.scale_y);
		return (std::min)(1.0f, (std::max)(0.0f, (dot_radius - distance) / dot_edge + 0.5f));
	}

	std::vector<float> draw_shape(const barrier &type, const int level)
	{
		// The average of some positions in each pixel.
		constexpr int samples = 4;
		const int size = 1 << level;
		const int width = type.width / size;
		const int height = type.height / size;
		std::vector<float> result;
		result.reserve(static_cast<std::size_t>(width) * height);
		for (int row = 0; row < height; ++row)
		{
			for (int column = 0; column < width; ++column)
			{
				float sum = 0;
				for (int sample = 0; sample < samples * samples; ++sample)
				{
					sum += coverage(type, (column + (sample % samples + 0.5f) / samples) * size,
						(row + (sample / samples + 0.5f) / samples) * size);
				}
				result.push_back(sum / (samples * samples));
			}
		}
		return result;
	}

	pixel_color half_color(const settings::map_color &selected, const int half)
	{
		pixel_color result = dot_colors[half];
		if (selected.custom)
		{
			const daytime_lights::color color = daytime_lights::color_of(selected.hue, selected.saturation);
			const float brightness = selected.brightness / static_cast<float>(settings::highest_map_brightness)
				* (half == 0 ? dark_half : 1);
			const auto part = [&color, brightness](const int index)
			{
				return static_cast<std::uint8_t>(color.parts[index] * brightness * 255 + 0.5f);
			};
			result.red = part(0);
			result.green = part(1);
			result.blue = part(2);
		}
		return result;
	}

	std::vector<pixel_color> color_level(const std::vector<float> &shape, const int width, const settings::map_color &selected)
	{
		std::vector<pixel_color> result;
		result.reserve(half_count * shape.size());
		for (std::size_t row = 0; row < shape.size(); row += width)
		{
			for (int half = 0; half < half_count; ++half)
			{
				// The color stays the same outside of the dot, so that its edge does not get darker.
				const pixel_color color = half_color(selected, half);
				for (int column = 0; column < width; ++column)
				{
					result.push_back(color);
					result.back().opacity = static_cast<std::uint8_t>(color.opacity * shape[row + column] + 0.5f);
				}
			}
		}
		return result;
	}

	// If the texture exists already, the game only replaces its picture and releases the previous one.
	bool create_dots(const barrier &type, barrier_state &state, const settings::map_color &color)
	{
		std::vector<pixel_color> levels[level_count];
		game_memory::texture_pixels pixels;
		pixels.width = half_count * type.width;
		pixels.height = type.height;
		pixels.levels = level_count;
		for (int level = 0; level < level_count; ++level)
		{
			if (state.shape[level].empty())
			{
				state.shape[level] = draw_shape(type, level);
			}
			levels[level] = color_level(state.shape[level], type.width >> level, color);
			pixels.data[level] = levels[level].data();
		}
		state.color = color;
		return game_memory::create_texture(*memory, type.texture, pixels, state.dots);
	}

	void update_barrier(const barrier &type, barrier_state &state, const bool dots, const settings::map_color &color)
	{
		game_memory::texture_material material;
		if (!game_memory::read_texture_material(*memory, type.material, material))
		{
			// The game loads the material again as soon as such a barrier is near.
			game_memory::release_texture(*memory, state.original);
			return;
		}
		const bool shows_dots = state.dots != no_texture && material.texture == state.dots;
		if (dots && (state.dots == no_texture || state.color != color) && !create_dots(type, state, color))
		{
			supported = false;
			return;
		}
		if (dots == shows_dots)
		{
			if (!shows_dots)
			{
				game_memory::release_texture(*memory, state.original);
			}
			return;
		}
		if (!dots)
		{
			if (state.original != no_texture && game_memory::write_material_texture(*memory, material, state.original))
			{
				game_memory::release_texture(*memory, state.original);
			}
			return;
		}
		// The game would release its texture otherwise, because nothing uses it anymore.
		if (game_memory::assign_texture(*memory, state.original, material.texture))
		{
			game_memory::write_material_texture(*memory, material, state.dots);
		}
	}

	void update_barriers(const bool dots, const settings::map_color &color)
	{
		for (int index = 0; index < barrier_count; ++index)
		{
			update_barrier(barrier_types[index], states[index], dots, color);
		}
	}
}

namespace barriers
{
	void initialize(const game_memory::addresses &source, const bool is_supported, const game_kind game)
	{
		memory = &source;
		barrier_types = game == game_kind::ats ? ats_barriers : ets2_barriers;
		supported = is_supported;
		for (barrier_state &state : states)
		{
			state = barrier_state();
		}
	}

	void shutdown()
	{
		if (!memory || !memory->assign_texture)
		{
			return;
		}
		update_barriers(false, settings::map_color());
		for (barrier_state &state : states)
		{
			game_memory::release_texture(*memory, state.dots);
		}
		supported = false;
	}

	bool is_supported()
	{
		return supported;
	}

	void update(const bool dots, const settings::map_color &color)
	{
		if (memory && memory->assign_texture)
		{
			// The pictures of the game are also restored if the other one could not be created.
			update_barriers(dots && supported, color);
		}
	}
}
