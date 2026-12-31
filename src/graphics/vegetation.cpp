#include "graphics/vegetation.h"

#include <cmath>

namespace
{
	using game_memory::vegetation_distances;

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	// The data of the game that contains the distances, or null if they are not known yet.
	const std::uint8_t *data = nullptr;
	vegetation_distances original;
	vegetation_distances written;
	vegetation::state shown;

	bool is_same(const vegetation_distances &first, const vegetation_distances &second)
	{
		return first.tree_start == second.tree_start && first.tree_end == second.tree_end
			&& first.grass_start == second.grass_start && first.grass_end == second.grass_end;
	}

	bool is_valid(const float start, const float end)
	{
		return std::isfinite(start) && std::isfinite(end) && start >= 0 && end >= start && end > 0 && end < 100000;
	}

	vegetation::range to_range(const float start, const float end)
	{
		return {static_cast<int>(std::lround(start)), static_cast<int>(std::lround(end))};
	}
}

namespace vegetation
{
	bool operator==(const state &first, const state &second)
	{
		return first.available == second.available
			&& first.trees.start == second.trees.start && first.trees.end == second.trees.end
			&& first.grass.start == second.grass.start && first.grass.end == second.grass.end;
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
		update(1, 1);
		supported = false;
		data = nullptr;
		shown = state();
	}

	bool is_supported()
	{
		return supported;
	}

	void update(const int tree_factor, const int grass_factor)
	{
		const std::uint8_t *found = nullptr;
		vegetation_distances distances;
		if (!supported || !game_memory::read_vegetation(*memory, found, distances)
			|| !is_valid(distances.tree_start, distances.tree_end)
			|| !is_valid(distances.grass_start, distances.grass_end))
		{
			data = nullptr;
			shown = state();
			return;
		}
		// Other values mean that the game has loaded its data again.
		if (found != data || !is_same(distances, written))
		{
			data = found;
			original = distances;
			written = distances;
		}

		// Start and end grow by the same factor, which keeps the blending correct.
		const vegetation_distances target = {original.tree_start * tree_factor, original.tree_end * tree_factor,
			original.grass_start * grass_factor, original.grass_end * grass_factor};
		if (!is_same(target, distances) && game_memory::write_vegetation(*memory, target))
		{
			written = target;
		}
		shown.available = true;
		shown.trees = to_range(written.tree_start, written.tree_end);
		shown.grass = to_range(written.grass_start, written.grass_end);
	}

	const state &current()
	{
		return shown;
	}
}
