#pragma once

#include "settings/settings.h"

#include <cstdint>
#include <vector>

// Draws the arrow that shows the position of the vehicle on the map, with the shape of the picture
// of the game: two halves with different shades, a white border and a faint disc behind them.
namespace map_arrow_picture
{
	struct pixel
	{
		std::uint8_t red;
		std::uint8_t green;
		std::uint8_t blue;
		std::uint8_t opacity;
	};
	static_assert(sizeof(pixel) == 4);

	// The width and the height, as in the picture of the game.
	constexpr int size = 64;

	// The color of the right half, which is as much darker than the left one as in the game.
	settings::map_color right_color(const settings::map_color &left);
	// Returns the rows of the picture from top to bottom.
	std::vector<pixel> draw(const settings::map_color &left);
}
