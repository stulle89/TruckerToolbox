#include "graphics/mirrors.h"

#include <cmath>
#include <cstring>

namespace
{
	using game_memory::mirror_count;
	using game_memory::mirror_values;

	constexpr float degree = 0.0174532925f;

	// Values like the ones of real mirrors, in the order of the game: main and wide angle
	// mirror of the driver, the same for the passenger, side, front and hood mirror.
	constexpr mirror_values realistic_values = {
		{28, 90, 25, 84, 65, 105, 105},
		{{0.365f, 0.19f}, {0.3f, 0.3f}, {0.365f, 0.19f}, {0.3f, 0.3f}, {0.365f, 0.19f}, {0.25f, 0.15f}, {0.2f, 0.2f}},
		{{4 * degree, 4 * degree, 6 * degree, 6 * degree},
			{22 * degree, 22 * degree, 22 * degree, 22 * degree},
			{4 * degree, 4 * degree, 6 * degree, 6 * degree},
			{22 * degree, 22 * degree, 22 * degree, 22 * degree},
			{12 * degree, 12 * degree, 15 * degree, 8 * degree},
			{18 * degree, 18 * degree, 2 * degree, 12 * degree},
			{15 * degree, 15 * degree, 15 * degree, 15 * degree}}};

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	bool available = false;
	// The values are not known until the game has loaded them.
	bool known = false;
	mirror_values original;
	mirror_values written;

	bool is_same(const mirror_values &first, const mirror_values &second)
	{
		return std::memcmp(&first, &second, sizeof(mirror_values)) == 0;
	}

	// Also false if the value is not a number.
	bool is_between(const float value, const float lowest, const float highest)
	{
		return value >= lowest && value <= highest;
	}

	bool is_valid(const mirror_values &values)
	{
		for (int index = 0; index < mirror_count; ++index)
		{
			if (!is_between(values.fov[index], 1, 179) || !is_between(values.sizes[index][0], 0.001f, 10)
				|| !is_between(values.sizes[index][1], 0.001f, 10))
			{
				return false;
			}
			for (const float extension : values.extensions[index])
			{
				if (!is_between(extension, 0, 1))
				{
					return false;
				}
			}
		}
		return true;
	}
}

namespace mirrors
{
	void initialize(const game_memory::addresses &source, const bool is_supported)
	{
		memory = &source;
		supported = is_supported;
		available = false;
		known = false;
	}

	void shutdown()
	{
		update(false);
		supported = false;
		available = false;
		known = false;
	}

	bool is_supported()
	{
		return supported;
	}

	bool is_available()
	{
		return available;
	}

	void update(const bool realistic)
	{
		mirror_values values;
		available = supported && game_memory::read_mirrors(*memory, values) && is_valid(values);
		if (!available)
		{
			known = false;
			return;
		}
		// Other values mean that the game has loaded its data again.
		if (!known || !is_same(values, written))
		{
			known = true;
			original = values;
			written = values;
		}
		const mirror_values &target = realistic ? realistic_values : original;
		if (!is_same(target, values) && game_memory::write_mirrors(*memory, values, target))
		{
			written = target;
		}
	}
}
