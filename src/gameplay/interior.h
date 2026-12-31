#pragma once

#include <cstdint>
#include <string>
#include <vector>

// Calculates the room in which the player can stand inside a vehicle. The game has no collision model for it, so the room is
// measured in the visible models of the interior and its seats, which are read from the archives of the game in the background.
namespace interior
{
	// A box without furniture. The origin is the head of the driver, x points to the right, y up and z to the back, in meters.
	struct room
	{
		float left = 0, right = 0;
		float floor = 0, ceiling = 0;
		float front = 0, back = 0;
	};

	enum class status
	{
		none,
		loading,
		ready,
		// The models were not found or have no place to stand.
		unavailable
	};

	// The definitions (*.sii) of the installed interior, which is the first one, and of the seats.
	using definitions = std::vector<std::string>;

	// Whether this installed part is needed to measure the room. The interior itself is not one of them.
	bool is_seat(const std::string &definition);
	bool is_interior(const std::string &definition);

	// Starts to measure these parts, unless this was already done.
	void request(const definitions &parts);
	// The result for these parts.
	status current_status(const definitions &parts);
	// Whether the parts that were measured last have no room, without comparing them.
	bool is_unavailable();
	// Only valid if the status is ready.
	const room &current_room();
	void shutdown();
}
