#include "gameplay/walking.h"

#include <algorithm>
#include <cmath>

namespace
{
	const game_memory::addresses *memory = nullptr;
	game_memory::walking_functions functions;
	game_memory::walking_state state;
	bool supported = false;
	bool active = false;
	float start_height = 0;
	// The Esc key in the previous frame, and whether it went down while walking.
	bool escape_down = false;
	bool escape_usable = false;
	bool escape_started = false;
	bool standing = false;
	interior::room standing_room;
	// The eyes of the player, as seen from the head of the driver.
	float standing_x = 0;
	float standing_y = 0;
	float standing_z = 0;

	constexpr double full_turn = 2 * 3.14159265358979;

	// Converts a point in the world to the squares of the game.
	game_memory::walking_place to_place(const double x, const double y, const double z, const double angle)
	{
		constexpr double square = 512;
		const double square_x = std::floor(x / square + 0.5);
		const double square_z = std::floor(z / square + 0.5);
		game_memory::walking_place place;
		place.x = static_cast<float>(x - square_x * square);
		place.y = static_cast<float>(y);
		place.z = static_cast<float>(z - square_z * square);
		place.square_x = static_cast<std::int16_t>(square_x);
		place.square_z = static_cast<std::int16_t>(square_z);
		// The player looks in the same direction as the vehicle, but always straight ahead.
		place.rotation_w = static_cast<float>(std::cos(angle / 2));
		place.rotation_y = static_cast<float>(std::sin(angle / 2));
		return place;
	}

	// The vehicle can be on a slope.
	game_memory::walking_place place_inside(const walking::vehicle_place &vehicle)
	{
		const double x = vehicle.driver_x + standing_x;
		const double y = vehicle.driver_y + standing_y;
		const double z = vehicle.driver_z + standing_z;
		const double heading = vehicle.heading * full_turn;
		const double pitch = vehicle.pitch * full_turn;
		const double roll = vehicle.roll * full_turn;
		const double rolled_x = x * std::cos(roll) - y * std::sin(roll);
		const double rolled_y = x * std::sin(roll) + y * std::cos(roll);
		const double pitched_y = rolled_y * std::cos(pitch) - z * std::sin(pitch);
		const double pitched_z = rolled_y * std::sin(pitch) + z * std::cos(pitch);
		return to_place(vehicle.x + rolled_x * std::cos(heading) + pitched_z * std::sin(heading), vehicle.y + pitched_y,
			vehicle.z - rolled_x * std::sin(heading) + pitched_z * std::cos(heading), heading);
	}

	// Keeps the player away from the walls, as far as the room is large enough for it.
	float limit(const float value, const float low, const float high)
	{
		constexpr float distance = 0.1f;
		const float gap = (std::min)(distance, (high - low) / 2);
		return (std::min)((std::max)(value, low + gap), high - gap);
	}

	bool update_standing(const bool turn, const walking::vehicle_place &vehicle)
	{
		// In m/s, slowly because of the small room.
		constexpr float walking_speed = 1.2f;
		constexpr float longest_frame = 0.1f;
		float height = 0;
		float x = 0;
		float z = 0;
		float seconds = 0;
		if (!vehicle.available || !game_memory::place_standing(state, place_inside(vehicle))
			|| !game_memory::update_walking(*memory, functions, state, turn, height)
			|| !game_memory::read_standing_direction(functions, state, x, z, seconds))
		{
			return false;
		}
		const float step = walking_speed * (std::min)((std::max)(seconds, 0.0f), longest_frame);
		const float angle = static_cast<float>(vehicle.heading * full_turn);
		standing_x = limit(standing_x + (x * std::cos(angle) - z * std::sin(angle)) * step, standing_room.left, standing_room.right);
		standing_z = limit(standing_z + (x * std::sin(angle) + z * std::cos(angle)) * step, standing_room.front, standing_room.back);
		return true;
	}
}

namespace walking
{
	void initialize(const game_memory::addresses &source, const bool is_supported)
	{
		memory = &source;
		functions = game_memory::walking_functions();
		state = game_memory::walking_state();
		supported = is_supported && game_memory::find_walking_addresses(GetModuleHandleW(nullptr), source, functions);
		active = false;
	}

	void shutdown()
	{
		enter_vehicle();
		supported = false;
	}

	bool is_supported()
	{
		return supported;
	}

	bool is_active()
	{
		return active;
	}

	bool is_standing_supported()
	{
		return supported && functions.standing_supported;
	}

	bool is_standing()
	{
		return active && standing;
	}

	game_memory::walking_place place_beside(const vehicle_place &vehicle, const vehicle_class type)
	{
		// From the middle of the vehicle. Vehicles are up to 2.6 m wide, without their mirrors.
		constexpr double distance = 2.2;
		// The eyes of the player. The rest of the way to the ground is a short fall.
		constexpr double height = 2.2;
		const bool right = (vehicle.driver_x > 0) != (type == vehicle_class::bus);
		const double angle = vehicle.heading * full_turn;
		const double side = right ? distance : -distance;
		const double x = vehicle.x + side * std::cos(angle) + vehicle.driver_z * std::sin(angle);
		const double z = vehicle.z - side * std::sin(angle) + vehicle.driver_z * std::cos(angle);
		return to_place(x, vehicle.y + height, z, angle);
	}

	bool leave_vehicle(const vehicle_place &vehicle, const vehicle_class type)
	{
		if (!supported || (active && !standing) || !vehicle.available)
		{
			return false;
		}
		// The game changes the view later, so the one from before standing up has to be kept.
		const bool was_standing = standing;
		const game_memory::walking_state previous = state;
		enter_vehicle();
		const game_memory::walking_place place = place_beside(vehicle, type);
		active = game_memory::start_walking(*memory, functions, place, false, state);
		if (active && was_standing)
		{
			state.view = previous.view;
			state.view_changed = state.view_changed || previous.view_changed;
		}
		start_height = place.y;
		return active;
	}

	bool stand_up(const vehicle_place &vehicle, const vehicle_class type, const interior::room &room)
	{
		// The eyes of a standing player, who stoops below a low ceiling. The cabin of a truck is so small that the real height looks
		// too high there.
		const float height = type == vehicle_class::bus ? 1.7f : 1.35f;
		constexpr float ceiling_distance = 0.3f;
		// A car is too low for it.
		if (!is_standing_supported() || active || !vehicle.available || type == vehicle_class::car)
		{
			return false;
		}
		// The place that is closest to the seat.
		standing_room = room;
		standing_x = limit(0, room.left, room.right);
		standing_y = (std::min)(room.floor + height, room.ceiling - ceiling_distance);
		standing_z = limit(0, room.front, room.back);
		active = game_memory::start_walking(*memory, functions, place_inside(vehicle), true, state);
		standing = active;
		return active;
	}

	bool enter_vehicle()
	{
		if (!active)
		{
			return false;
		}
		active = false;
		standing = false;
		return game_memory::stop_walking(*memory, functions, state);
	}

	bool is_escape_pressed(const bool down, const bool usable)
	{
		// The key that closes the menu can still be down afterwards.
		const bool possible = active && usable && escape_usable;
		const bool released = possible && escape_started && !down;
		escape_started = possible && down && (escape_started || !escape_down);
		escape_down = down;
		escape_usable = usable;
		return released;
	}

	bool update(const bool driving, const bool turn, const vehicle_place &vehicle)
	{
		// There is no ground far away from the vehicle.
		constexpr float deepest_fall = 50;
		if (!active)
		{
			return true;
		}
		if (!driving)
		{
			enter_vehicle();
			return true;
		}
		if (standing)
		{
			const bool moved = update_standing(turn, vehicle);
			if (!moved)
			{
				enter_vehicle();
			}
			return moved;
		}
		float height = 0;
		const bool moved = game_memory::update_walking(*memory, functions, state, turn, height);
		if (!moved || height < start_height - deepest_fall)
		{
			enter_vehicle();
		}
		return moved;
	}
}
