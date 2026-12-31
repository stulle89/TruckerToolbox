#pragma once

#include "game/gamememory.h"
#include "vehicle/tuning.h"

#include <array>

// Changes the height and the stiffness of the suspension, separately for each wheel of the vehicle. The game keeps
// both in the wheels themselves, so other vehicles are not affected. The trailers can follow the height of the rear wheels. All functions must be called from the game's main thread.
namespace suspension
{
	constexpr int max_wheels = game_memory::max_suspension_wheels;

	enum class setting
	{
		// In centimeters, compared with the original height. Positive values raise the vehicle.
		height,
		// In percent of the original stiffness.
		stiffness
	};

	// Trucks and buses have more space above the road than cars.
	constexpr tuning::limits realistic_heights{-10, 10};
	constexpr tuning::limits free_heights{-20, 40};
	constexpr tuning::limits realistic_car_heights{-6, 10};
	constexpr tuning::limits free_car_heights{-12, 30};
	constexpr tuning::limits realistic_stiffness{60, 200};
	constexpr tuning::limits free_stiffness{30, 400};

	// In centimeters per second. The vehicle jumps at the highest speeds, much more than 150 would throw it into the air.
	constexpr tuning::limits speed_limits{5, 150};
	constexpr int standard_speed = 90;

	// In centimeters.
	constexpr int lowest_travel = 2;
	constexpr int standard_travel = 25;

	// The wheels that move up and down by themselves, around their selected height. The movement always uses the free limits.
	enum class movement
	{
		none,
		all,
		front,
		rear
	};

	// The side of the vehicle that is lowered so that passengers can get in more easily.
	enum class side
	{
		none,
		left,
		right
	};

	struct wheel
	{
		int height = 0;
		int stiffness = 100;
		// In meters. Negative values are on the left and at the front.
		float side = 0;
		float position = 0;
		// Belongs to the front suspension, which can also have several axles.
		bool front = false;

		bool operator==(const wheel &other) const
		{
			return height == other.height && stiffness == other.stiffness && side == other.side
				&& position == other.position && front == other.front;
		}
	};

	struct state
	{
		// False without a vehicle.
		bool available = false;
		// The left and the right wheel of each axle, from the front to the rear.
		int count = 0;
		std::array<wheel, max_wheels> wheels{};
		tuning::limits heights;
		tuning::limits stiffness;
		movement moving = movement::none;
		int speed = standard_speed;
		// How far the wheels move from the bottom to the top, in centimeters. The highest value is the distance between the
		// free limits of the height.
		int travel = standard_travel;
		tuning::limits travels;
		side kneeling = side::none;

		bool is_tuned() const;
		bool operator==(const state &other) const;
	};

	void initialize(const game_memory::addresses &addresses, bool supported);
	bool is_supported();
	// Restores the original values.
	void shutdown();
	// Call once per frame. The values are kept until the vehicle has another chassis. The height changes slowly
	// like an air suspension, because the vehicle would jump otherwise.
	void update(bool realistic, bool with_trailers, bool paused);
	const state &current();

	// Bit 0 of the wheels is the first one.
	bool change(setting changed, unsigned int wheels, int value);
	// The wheels return to their selected height when the movement stops.
	bool move(movement moving);
	bool change_speed(int value);
	bool change_travel(int value);
	// Lowers one side of a bus slowly, in addition to the selected height. It is no tuning and not changed by a reset.
	bool kneel(side lowered);
	bool reset();
}
