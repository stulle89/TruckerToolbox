#include "graphics/mapzoom.h"

#include <cmath>

namespace
{
	using game_memory::zoom_step_count;
	using game_memory::zoom_view;

	// After loading, the game sets the step of the saved game. This is no input of the player.
	constexpr int settling_frames = 60;

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	map_zoom::state current_state;
	// The map to which the following values belong. The game creates a new one for every vehicle.
	const std::uint8_t *known_map = nullptr;
	std::uint32_t known_step = 0;
	// The step that is restored.
	std::uint32_t original_step = 0;
	bool changed = false;
	int settled = 0;

	float squared_threshold(const float distance)
	{
		// The game calculates it from half the distance.
		const float half = distance / 2;
		return half * half * 0.0001f;
	}

	std::uint32_t nearest_step(const zoom_view &view, const float distance)
	{
		std::uint32_t result = 0;
		for (std::uint32_t step = 1; step < zoom_step_count; ++step)
		{
			// The border is the geometric mean of both distances.
			if (distance * distance > view.distances[step - 1] * view.distances[step])
			{
				result = step;
			}
		}
		return result;
	}

	// The size on the screen changes evenly between the steps of the game.
	float symbol_size(const zoom_view &view, const float distance)
	{
		constexpr int last = zoom_step_count - 1;
		if (distance <= view.distances[0])
		{
			return view.sizes[0] * distance / view.distances[0];
		}
		for (int step = 1; step <= last; ++step)
		{
			if (distance <= view.distances[step])
			{
				const float part = std::log(distance / view.distances[step - 1])
					/ std::log(view.distances[step] / view.distances[step - 1]);
				return view.sizes[step - 1] * std::pow(view.sizes[step] / view.sizes[step - 1], part);
			}
		}
		return view.sizes[last] * distance / view.distances[last];
	}

	game_memory::zoom_camera camera_for(const zoom_view &view, const float distance)
	{
		return {distance, squared_threshold(distance), symbol_size(view, distance)};
	}

	void restore(const zoom_view &view)
	{
		if (game_memory::select_zoom_step(*memory, view, original_step)
			&& game_memory::write_zoom_camera(*memory, view, camera_for(view, view.distances[original_step])))
		{
			known_step = original_step;
			changed = false;
		}
	}

	bool read(zoom_view &view)
	{
		current_state = map_zoom::state();
		current_state.vehicle_loaded = supported && game_memory::read_zoom(*memory, view);
		current_state.available = current_state.vehicle_loaded && view.map;
		if (!current_state.available)
		{
			known_map = nullptr;
			changed = false;
			return false;
		}
		for (int step = 0; step < zoom_step_count; ++step)
		{
			current_state.steps[step] = static_cast<int>(view.distances[step] + 0.5f);
		}
		if (view.map != known_map)
		{
			known_map = view.map;
			known_step = original_step = view.step;
			changed = false;
			settled = 0;
		}
		return true;
	}

	void show(const zoom_view &view, const int selected)
	{
		// The camera follows one frame after the step.
		const bool pending = view.pending || view.used_step != view.step;
		const float distance = selected ? static_cast<float>(selected)
			: pending ? view.distances[view.step] : view.camera.distance;
		current_state.distance = static_cast<int>(distance + 0.5f);
	}
}

namespace map_zoom
{
	bool operator==(const state &first, const state &second)
	{
		return first.available == second.available && first.vehicle_loaded == second.vehicle_loaded
			&& first.distance == second.distance && first.steps == second.steps;
	}

	void initialize(const game_memory::addresses &source, const bool is_supported)
	{
		memory = &source;
		supported = is_supported;
		current_state = state();
		known_map = nullptr;
		changed = false;
		settled = 0;
	}

	void shutdown()
	{
		zoom_view view;
		if (read(view) && changed)
		{
			restore(view);
		}
		supported = false;
		current_state = state();
		known_map = nullptr;
		changed = false;
	}

	bool is_supported()
	{
		return supported;
	}

	const state &current()
	{
		return current_state;
	}

	bool update(const int selected, const bool driving)
	{
		zoom_view view;
		if (!read(view))
		{
			return false;
		}
		if (!driving)
		{
			settled = 0;
		}
		if (view.step != known_step)
		{
			known_step = original_step = view.step;
			const bool by_player = settled >= settling_frames;
			if (by_player && selected)
			{
				changed = false;
				show(view, 0);
				return true;
			}
		}
		if (driving && settled < settling_frames)
		{
			++settled;
		}
		if (!selected)
		{
			if (changed)
			{
				restore(view);
				current_state.distance = static_cast<int>(view.distances[original_step] + 0.5f);
				return false;
			}
			show(view, 0);
			return false;
		}
		show(view, selected);
		const float distance = static_cast<float>(selected);
		const std::uint32_t step = nearest_step(view, distance);
		if (view.step != step)
		{
			if (game_memory::select_zoom_step(*memory, view, step))
			{
				known_step = step;
				changed = true;
			}
			return false;
		}
		// The game first has to apply the step, because this also sets the camera.
		if (!view.pending && view.used_step == step && view.camera.distance != distance
			&& game_memory::write_zoom_camera(*memory, view, camera_for(view, distance)))
		{
			changed = true;
		}
		return false;
	}
}
