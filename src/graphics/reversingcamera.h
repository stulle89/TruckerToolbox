#pragma once

#include "game/gamememory.h"
#include "graphics/cabwall.h"

// A reversing camera for trucks, like the ones of the buses in ETS2 and the cars in ATS. The game shows its picture on the display with
// the map while the reverse gear is engaged. With a trailer, there is a second picture. Nothing is created in the game until one of
// them is switched on. All functions must be called from the game's main thread.
namespace reversing_camera
{
	using log_function = void (*)(const char *message);

	void initialize(const game_memory::addresses &source, const game_memory::reversing_functions &functions, bool supported,
		log_function log);
	// Hides the picture.
	void shutdown();
	bool is_supported();
	// The current truck has no display with a map.
	bool is_display_missing();
	// Call once per frame. The pictures of the truck and of its last trailer, if they are switched on. The one of the trailer is only
	// available while it is connected. The camera of the truck looks from the back wall of its cab at the fifth wheel.
	void update(bool is_truck, bool truck, bool trailer, bool trailer_connected, const cab_wall::place &fifth_wheel);
}
