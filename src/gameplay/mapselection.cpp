#include "gameplay/mapselection.h"

#include <cmath>

namespace
{
	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	bool active = false;
	// The game has paused, so the map is open.
	bool opened = false;
	ULONGLONG open_time = 0;
	// The saved game that was loaded when the map was opened.
	const std::uint8_t *economy = nullptr;

	std::uint8_t *hooked_map = nullptr;
	game_memory::map_table hooked_table;
	bool clicked = false;
	float clicked_x = 0;
	float clicked_y = 0;

	// The map calls this instead of its own function while a place is selected. Moving the map and its zoom are not changed.
	bool handle_event(std::uint8_t *const map, std::uint8_t *const source, const std::uint32_t event, const void *const data)
	{
		float x = 0;
		float y = 0;
		if (!game_memory::read_map_click(*memory, map, source, event, data, x, y))
		{
			return reinterpret_cast<game_memory::map_event_function>(memory->map_event)(map, source, event, data);
		}
		if (!clicked && std::isfinite(x) && std::isfinite(y))
		{
			clicked = true;
			clicked_x = x;
			clicked_y = y;
		}
		// The game does not get the click, so it does not set a waypoint.
		return true;
	}

	void release_map()
	{
		game_memory::restore_map_table(hooked_map, hooked_table);
		hooked_map = nullptr;
	}

	void hook_map(std::uint8_t *const map)
	{
		if (map && (map != hooked_map || !game_memory::has_map_table(map, hooked_table)))
		{
			release_map();
			hooked_map = game_memory::replace_map_event(*memory, map, hooked_table, handle_event) ? map : nullptr;
		}
	}

	map_selection::result finish(const map_selection::status state)
	{
		release_map();
		active = false;
		return {state, clicked_x, clicked_y};
	}
}

namespace map_selection
{
	void initialize(const game_memory::addresses &source, const bool is_supported)
	{
		memory = &source;
		supported = is_supported;
		active = false;
	}

	void shutdown()
	{
		release_map();
		active = false;
		supported = false;
	}

	bool is_supported()
	{
		return supported;
	}

	bool open()
	{
		if (!supported || active || !game_memory::open_world_map(*memory))
		{
			return false;
		}
		active = true;
		opened = false;
		clicked = false;
		open_time = GetTickCount64();
		economy = game_memory::find_economy(*memory);
		return true;
	}

	bool is_active()
	{
		return active;
	}

	result update(const bool paused)
	{
		if (!active)
		{
			return {};
		}
		if (game_memory::find_economy(*memory) != economy)
		{
			// Another game is loaded, so the places are different.
			return finish(status::failed);
		}
		if (!paused)
		{
			constexpr ULONGLONG longest_time = 5000;
			return opened ? finish(clicked ? status::selected : status::cancelled)
				: GetTickCount64() - open_time > longest_time ? finish(status::failed) : result{status::waiting};
		}
		opened = true;
		std::uint8_t *handler = nullptr;
		std::uint8_t *const map = game_memory::find_world_map(*memory, handler);
		if (!clicked)
		{
			hook_map(map);
		}
		else if (hooked_map)
		{
			// The map must not be closed while it still handles the click.
			release_map();
			if (map)
			{
				game_memory::close_screen(handler);
			}
		}
		return {status::waiting};
	}
}
