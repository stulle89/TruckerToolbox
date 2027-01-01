#include "graphics/leveling.h"

namespace
{
	// The headlights move to each angle in this time, one after the other. Angles in degrees, positive is up, times in seconds.
	struct step
	{
		float angle;
		float time;
	};
	constexpr step steps[] = {{-4, 0.7f}, {-4, 0.15f}, {2, 1.1f}, {2, 0.15f}, {0, 0.8f}};

	// In km/h. A standing vehicle can still move a little on its springs.
	constexpr float standstill_speed = 0.5f;

	// Without a vehicle the low beam counts as lit, so that loading a game with the lights on does not count as switching on.
	bool was_lit = true;
	// The low beam was already switched on since the ignition is on, at standstill or not.
	bool used = false;
	bool moving = false;
	float passed = 0;

	float angle_at(float time)
	{
		float previous = 0;
		for (const step &item : steps)
		{
			if (time < item.time)
			{
				// Starts and ends slowly.
				const float part = time / item.time;
				return previous + (item.angle - previous) * part * part * (3 - 2 * part);
			}
			time -= item.time;
			previous = item.angle;
		}
		moving = false;
		return 0;
	}
}

namespace leveling
{
	bool is_moving()
	{
		return moving;
	}

	void reset()
	{
		was_lit = true;
		used = false;
		moving = false;
		passed = 0;
	}

	float update(const bool enabled, const input &values, const float seconds)
	{
		if (!values.vehicle_loaded)
		{
			reset();
			return 0;
		}
		const bool switched_on = values.low_beam && !was_lit;
		was_lit = values.low_beam;
		if (!enabled || !values.electricity)
		{
			used = false;
			moving = false;
			return 0;
		}
		if (moving && !values.low_beam)
		{
			moving = false;
			// The low beam goes out while the engine is being started. The movement begins again afterwards.
			used = values.engine_running;
		}
		if (switched_on && !used)
		{
			used = true;
			moving = values.speed < standstill_speed;
			passed = 0;
			return 0;
		}
		if (!moving)
		{
			return 0;
		}
		passed += values.paused ? 0 : seconds;
		return angle_at(passed);
	}
}
