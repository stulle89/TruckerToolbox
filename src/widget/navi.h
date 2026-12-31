#pragma once

#include "game/gamememory.h"

// The map of the widget for the navigation. The game draws it itself, with a second object of the kind that it uses for
// the navigation on the screen. It contains only the map, without the information above and below it. The game
// owns this object, so the plugin only hides it when it is unloaded. All functions must be called from the
// game's main thread.
namespace navi
{
	using log_function = void (*)(const char *message);

	void initialize(const game_memory::navi_functions &source, bool supported, log_function log);
	// Hides the map.
	void shutdown();
	bool is_supported();
	// Must be called once per frame. Null hides the map.
	void update(const game_memory::navi_view *view);
}
