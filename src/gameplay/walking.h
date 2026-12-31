#pragma once

#include "game/gamememory.h"
#include "gameplay/interior.h"

// The player leaves the vehicle and walks around with the keys of the game for walking, which the game itself only uses in its
// garages. This is only known while the game is running and never saved. All functions must be called from the game's main thread.
namespace walking
{
	// The position of the vehicle and its driver, from the telemetry.
	struct vehicle_place
	{
		bool available = false;
		// In the world, in meters. x points to the east and z to the south.
		double x = 0, y = 0, z = 0;
		// A turn is 1. 0 is north and 0.25 is west.
		float heading = 0;
		// The driver as seen from the vehicle. x points to the right and z to the back.
		float driver_x = 0, driver_z = 0;
		// Above the ground.
		float driver_y = 0;
		// A turn is 1. The front or the right side goes up when they increase.
		float pitch = 0, roll = 0;
	};

	void initialize(const game_memory::addresses &source, bool supported);
	// The player is back in the vehicle.
	void shutdown();
	bool is_supported();
	bool is_active();
	// Whether the player can also stand inside the vehicle.
	bool is_standing_supported();
	bool is_standing();
	// The place next to the door. The one of a bus is opposite the driver.
	game_memory::walking_place place_beside(const vehicle_place &vehicle, vehicle_class type);
	// Also possible while the player stands inside.
	bool leave_vehicle(const vehicle_place &vehicle, vehicle_class type);
	// The player gets up from the seat and walks within this room.
	bool stand_up(const vehicle_place &vehicle, vehicle_class type, const interior::room &room);
	// Also ends standing.
	bool enter_vehicle();
	// Call once per frame with the state of the Esc key. Returns true when the key was pressed and released while the player walks, so
	// the game does not see it in the vehicle. usable is false while the key belongs to the menu or to another program.
	bool is_escape_pressed(bool down, bool usable);
	// Call once per frame. The player returns to the vehicle when driving is not possible, for example in a menu of the game,
	// because another saved game could be loaded there. The mouse turns the player, except while it is used for the menu. Returns
	// false if walking had to be ended because of an error. The place of the vehicle is only used while the player stands inside.
	bool update(bool driving, bool turn, const vehicle_place &vehicle);
}
