#pragma once

// The movement of the headlights when they are switched on, like the one of an automatic headlight leveling. It is only an
// effect: the load of the vehicle has no influence. It happens once after the ignition was switched on, and only at standstill.
namespace leveling
{
	struct input
	{
		bool vehicle_loaded = false;
		// Whether the low beam really shines.
		bool low_beam = false;
		bool electricity = false;
		bool engine_running = false;
		bool paused = false;
		// In km/h, without a direction. Not a number if it is not known.
		float speed = 0;
	};

	// Call once per frame with the time since the last one. Returns how far the headlights are tilted up, in degrees.
	float update(bool enabled, const input &values, float seconds);
	// Whether the headlights are being moved since the last update.
	bool is_moving();
	void reset();
}
