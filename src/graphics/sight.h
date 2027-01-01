#pragma once

#include "game/gamememory.h"

// Finds out which vehicles are hidden from the camera of the player's vehicle by something of the map that cannot move, for example a hill, a
// building or the wall of a tunnel. This is checked for each part of the light, because often only a part of a vehicle is hidden. It
// uses the collision of these objects, so vegetation does not hide anything. All functions must be called from the game's main thread.
namespace sight
{
	constexpr int most_parts = 32;
	constexpr int line_count = 8;

	// From the camera and from above the lamps to the same place. It is only visible if both reach it.
	constexpr int start_count = 2;

	struct line
	{
		double from[start_count][3];
		double to[3];
	};

	// The lines to a vehicle through each part of the light in which it is or soon will be.
	struct view
	{
		// The first part is the lowest bit.
		unsigned parts;
		line lines[most_parts][line_count];
	};

	using view_builder = void (*)(int index, view &result);

	void initialize(const game_memory::addresses &source, bool supported);
	bool is_supported();
	// Forgets all vehicles, so that the next call of update checks all of them at once.
	void reset();
	// Checks the vehicles again from time to time. The objects are only used to recognize them in the next frame. The result are the parts
	// of the light that do not reach a vehicle, because one of both starts of each line does not reach it, and the parts for which this is
	// known. A new vehicle and a part that it only enters now are unknown for a moment, until the next check. If this takes too long, they
	// count as known and not hidden, so that nobody is dazzled. Returns false if nothing can be checked at the moment.
	bool update(const std::uint8_t *const *objects, int count, float seconds, view_builder build, unsigned *hidden, unsigned *known);
}
