// The macros of Windows would replace std::min and std::max.
#define NOMINMAX
#include "vehicle/suspension.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
	using game_memory::suspension_values;
	using game_memory::suspension_wheel;
	using suspension::max_wheels;

	// In meters per second.
	constexpr float height_speed = 0.12f;
	// Real buses are lowered by 6 to 8 cm.
	constexpr float kneeling_depth = 0.07f;
	constexpr float kneeling_speed = 0.04f;
	constexpr float full_circle = 6.2831853f;
	// In seconds. The game can stand still for longer, for example while it loads.
	constexpr float longest_frame = 0.05f;

	struct changed_wheel
	{
		suspension_wheel original;
		suspension_wheel written;
		bool changed = false;
		// In meters, on the way to the selected height.
		float height = 0;
	};

	using changed_wheels = std::array<changed_wheel, max_wheels>;

	struct changed_trailer
	{
		// Only used to recognize the trailer, its wheels are not up to date.
		suspension_values identity;
		changed_wheels wheels;
		bool connected = false;
	};

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	suspension::state shown;
	// Both are only used to recognize the vehicle.
	const std::uint8_t *known_vehicle = nullptr;
	const std::uint8_t *known_chassis = nullptr;
	changed_wheels wheels;
	// Also those that were disconnected and still move back to their original height.
	std::vector<changed_trailer> trailers;
	tuning::limits movement_heights = suspension::free_heights;
	// How far the sides are lowered at the moment, in meters.
	float lowered_left = 0;
	float lowered_right = 0;
	// The position within the automatic movement, from 0 to a full circle.
	float phase = 0;
	LONGLONG last_time = 0;

	int limit(const int value, const tuning::limits &range)
	{
		return std::max(range.lowest, std::min(range.highest, value));
	}

	float passed_seconds()
	{
		LARGE_INTEGER time{};
		LARGE_INTEGER frequency{};
		QueryPerformanceCounter(&time);
		QueryPerformanceFrequency(&frequency);
		const LONGLONG previous = last_time;
		last_time = time.QuadPart;
		return previous == 0 ? 0 : std::min(longest_frame, static_cast<float>(time.QuadPart - previous) / frequency.QuadPart);
	}

	// The game calculates its values again when the player changes the stiffness in its options, for example. It uses the
	// changed travel for it, so the original values follow from the new ones.
	void follow_game(changed_wheel &item, const suspension_wheel &found)
	{
		if (!item.changed || found.upper_travel != item.written.upper_travel)
		{
			item.original = found;
			return;
		}
		if (found == item.written)
		{
			return;
		}
		const float scale = item.written.upper_travel / item.original.upper_travel;
		if (found.travel != item.written.travel)
		{
			item.original.travel = found.travel / scale;
			item.original.damping = found.damping * std::sqrt(scale);
		}
		const float rest = found.top - found.upper_travel;
		item.original.top = rest + item.original.upper_travel;
		item.original.bottom = item.original.top - item.original.travel;
	}

	// The force of the spring only depends on how far it is compressed in relation to its travel. A longer travel
	// makes it softer without changing the height. Moving the whole travel changes the height without changing the force.
	suspension_wheel calculate(const changed_wheel &item, const int stiffness)
	{
		if (stiffness == 100 && item.height == 0)
		{
			return item.original;
		}
		const float scale = 100.0f / stiffness;
		suspension_wheel result = item.original;
		result.upper_travel = item.original.upper_travel * scale;
		result.travel = item.original.travel * scale;
		// Keeps the relation between the damping and the stiffness.
		result.damping = item.original.damping * std::sqrt(scale);
		result.top = item.original.top - item.original.upper_travel - item.height + result.upper_travel;
		result.bottom = result.top - result.travel;
		return result;
	}

	void follow_vehicle(const suspension_values &values)
	{
		if (values.chassis != known_chassis || values.count != shown.count)
		{
			known_chassis = values.chassis;
			shown.wheels.fill(suspension::wheel());
			shown.count = values.count;
			shown.moving = suspension::movement::none;
			shown.kneeling = suspension::side::none;
		}
		if (values.vehicle != known_vehicle)
		{
			// The wheels of the previous vehicle do not exist anymore.
			known_vehicle = values.vehicle;
			wheels.fill(changed_wheel());
			lowered_left = 0;
			lowered_right = 0;
		}
		for (int index = 0; index < values.count; ++index)
		{
			suspension::wheel &item = shown.wheels[index];
			item.side = values.wheels[index].side;
			item.position = values.wheels[index].position;
			item.front = values.wheels[index].front;
		}
	}

	// The height is in meters. It moves there with the given step.
	void apply_wheel(const suspension_values &values, const int index, changed_wheel &item, const float height,
		const int stiffness, const float step)
	{
		const suspension_wheel &found = values.wheels[index].numbers;
		follow_game(item, found);
		item.height = std::fabs(height - item.height) <= step ? height : item.height + (height > item.height ? step : -step);
		const suspension_wheel wanted = calculate(item, stiffness);
		if (wanted == found || game_memory::write_suspension(*memory, values.vehicle, index, wanted))
		{
			item.written = wanted;
			item.changed = !(wanted == item.original);
		}
	}

	bool is_moving(const suspension::wheel &wheel)
	{
		using suspension::movement;
		return shown.moving == movement::all || (shown.moving == movement::front && wheel.front)
			|| (shown.moving == movement::rear && !wheel.front);
	}

	// The selected height in meters, or the current one of the automatic movement.
	float selected_height(const suspension::wheel &wheel)
	{
		if (!is_moving(wheel))
		{
			return wheel.height / 100.0f;
		}
		// The movement never leaves the free limits of the height.
		const float distance = shown.travel / 2.0f;
		const float middle = std::max(movement_heights.lowest + distance,
			std::min(movement_heights.highest - distance, static_cast<float>(wheel.height)));
		return (middle - distance * std::cos(phase)) / 100.0f;
	}

	float wanted_height(const suspension::wheel &wheel)
	{
		const float lowered = wheel.side < 0 ? lowered_left : lowered_right;
		return lowered > 0 ? std::max(movement_heights.lowest / 100.0f, selected_height(wheel) - lowered) : selected_height(wheel);
	}

	void continue_kneeling(const float seconds)
	{
		const auto move = [seconds](float &lowered, const suspension::side side)
		{
			const float step = shown.kneeling == side ? kneeling_speed * seconds : -kneeling_speed * seconds;
			lowered = std::max(0.0f, std::min(kneeling_depth, lowered + step));
		};
		move(lowered_left, suspension::side::left);
		move(lowered_right, suspension::side::right);
	}

	// The movement slows down before it turns around. The selected speed is the highest one. It is lower with a short travel,
	// because the vehicle would only vibrate otherwise.
	void continue_movement(const float seconds)
	{
		constexpr float most_circles = 3;
		const float angle = std::min(most_circles * full_circle, shown.speed / (shown.travel / 2.0f));
		phase = shown.moving == suspension::movement::none ? 0 : std::fmod(phase + angle * seconds, full_circle);
	}

	void apply(const suspension_values &values, const float step, const float moving_step)
	{
		for (int index = 0; index < values.count; ++index)
		{
			// The travel is also the distance by which an axle is lifted, so it must not become shorter.
			apply_wheel(values, index, wheels[index], wanted_height(shown.wheels[index]),
				values.wheels[index].lifted ? 100 : shown.wheels[index].stiffness,
				is_moving(shown.wheels[index]) ? moving_step : step);
		}
	}

	// The average height of the rear wheels in meters, because the trailer rests there.
	float rear_height()
	{
		float sum = 0;
		int count = 0;
		for (int index = 0; index < shown.count; ++index)
		{
			if (!shown.wheels[index].front)
			{
				sum += wanted_height(shown.wheels[index]);
				++count;
			}
		}
		return count > 0 ? sum / count : 0;
	}

	bool is_same_vehicle(const suspension_values &first, const suspension_values &second)
	{
		return first.vehicle == second.vehicle && first.type == second.type && first.chassis == second.chassis
			&& first.springs == second.springs && first.count == second.count;
	}

	// The memory of a disconnected trailer can already contain another one. It then has other values.
	bool is_unchanged(const changed_trailer &trailer, const suspension_values &values)
	{
		for (int index = 0; index < values.count; ++index)
		{
			if (trailer.wheels[index].changed && !(values.wheels[index].numbers == trailer.wheels[index].written))
			{
				return false;
			}
		}
		return true;
	}

	bool is_original(const changed_trailer &trailer)
	{
		return std::none_of(trailer.wheels.begin(), trailer.wheels.end(), [](const changed_wheel &item)
		{
			return item.changed || item.height != 0;
		});
	}

	void find_trailers(const game_memory::suspension_vehicles &found)
	{
		for (changed_trailer &item : trailers)
		{
			item.connected = false;
		}
		for (int index = 0; index < found.trailer_count; ++index)
		{
			suspension_values values;
			if (!game_memory::read_suspension(*memory, found.trailers[index], values))
			{
				continue;
			}
			const auto known = std::find_if(trailers.begin(), trailers.end(), [&values](const changed_trailer &item)
			{
				return is_same_vehicle(item.identity, values);
			});
			const std::size_t position = known - trailers.begin();
			if (known == trailers.end())
			{
				trailers.emplace_back();
			}
			changed_trailer &trailer = trailers[position];
			trailer.identity = values;
			trailer.connected = true;
		}
	}

	void apply_trailers(const float height, const float step, const float moving_step)
	{
		for (auto item = trailers.begin(); item != trailers.end();)
		{
			suspension_values values;
			const bool usable = game_memory::read_suspension(*memory, item->identity.vehicle, values)
				&& is_same_vehicle(item->identity, values) && (item->connected || is_unchanged(*item, values));
			if (!usable || (!item->connected && is_original(*item)))
			{
				item = trailers.erase(item);
				continue;
			}
			for (int index = 0; index < values.count; ++index)
			{
				apply_wheel(values, index, item->wheels[index], item->connected ? height : 0, 100,
					item->connected ? moving_step : step);
			}
			++item;
		}
	}

	void restore(const suspension_values &values, changed_wheels &changed)
	{
		for (int index = 0; index < values.count; ++index)
		{
			follow_game(changed[index], values.wheels[index].numbers);
			if (changed[index].changed)
			{
				game_memory::write_suspension(*memory, values.vehicle, index, changed[index].original);
			}
		}
	}

	void use_limits(const bool realistic, const bool car)
	{
		shown.heights = car ? (realistic ? suspension::realistic_car_heights : suspension::free_car_heights)
			: realistic ? suspension::realistic_heights : suspension::free_heights;
		shown.stiffness = realistic ? suspension::realistic_stiffness : suspension::free_stiffness;
		movement_heights = car ? suspension::free_car_heights : suspension::free_heights;
		shown.travels = {suspension::lowest_travel, movement_heights.highest - movement_heights.lowest};
		shown.travel = limit(shown.travel, shown.travels);
		for (suspension::wheel &item : shown.wheels)
		{
			item.height = limit(item.height, shown.heights);
			item.stiffness = limit(item.stiffness, shown.stiffness);
		}
	}
}

namespace suspension
{
	bool state::is_tuned() const
	{
		return moving != movement::none || speed != standard_speed || travel != standard_travel
			|| std::any_of(wheels.begin(), wheels.begin() + count, [](const wheel &item)
		{
			return item.height != 0 || item.stiffness != 100;
		});
	}

	bool state::operator==(const state &other) const
	{
		return available == other.available && count == other.count && wheels == other.wheels
			&& heights == other.heights && stiffness == other.stiffness && moving == other.moving
			&& speed == other.speed && travel == other.travel && travels == other.travels
			&& kneeling == other.kneeling;
	}

	void initialize(const game_memory::addresses &addresses, const bool is_supported)
	{
		memory = &addresses;
		supported = is_supported;
		shown = state();
		known_vehicle = nullptr;
		known_chassis = nullptr;
		wheels.fill(changed_wheel());
		trailers.clear();
		lowered_left = 0;
		lowered_right = 0;
		last_time = 0;
	}

	bool is_supported()
	{
		return supported;
	}

	void shutdown()
	{
		game_memory::suspension_vehicles found;
		suspension_values values;
		if (supported && game_memory::find_suspension_vehicles(*memory, found) && found.vehicle == known_vehicle
			&& game_memory::read_suspension(*memory, found.vehicle, values))
		{
			restore(values, wheels);
		}
		for (changed_trailer &item : trailers)
		{
			if (game_memory::read_suspension(*memory, item.identity.vehicle, values) && is_same_vehicle(item.identity, values)
				&& is_unchanged(item, values))
			{
				restore(values, item.wheels);
			}
		}
		trailers.clear();
		supported = false;
		shown = state();
		known_vehicle = nullptr;
		wheels.fill(changed_wheel());
	}

	void update(const bool realistic, const bool with_trailers, const bool paused)
	{
		const float seconds = passed_seconds();
		game_memory::suspension_vehicles found;
		suspension_values values;
		shown.available = supported && game_memory::find_suspension_vehicles(*memory, found)
			&& game_memory::read_suspension(*memory, found.vehicle, values);
		// The values are kept, because the vehicle can be missing for a moment.
		if (!shown.available)
		{
			return;
		}
		follow_vehicle(values);
		use_limits(realistic, game_memory::read_vehicle_class(*memory) == vehicle_class::car);
		const float step = paused ? 0 : height_speed * seconds;
		continue_movement(paused ? 0 : seconds);
		continue_kneeling(paused ? 0 : seconds);
		const float moving_step = paused ? 0 : std::max(height_speed, shown.speed / 100.0f) * seconds;
		apply(values, step, moving_step);
		find_trailers(found);
		const bool rear_moves = shown.moving == movement::all || shown.moving == movement::rear;
		apply_trailers(with_trailers ? rear_height() : 0, step, with_trailers && rear_moves ? moving_step : step);
	}

	const state &current()
	{
		return shown;
	}

	bool change(const setting changed, const unsigned int selected, const int value)
	{
		if (!shown.available)
		{
			return false;
		}
		for (int index = 0; index < shown.count; ++index)
		{
			if (!(selected >> index & 1))
			{
				continue;
			}
			wheel &item = shown.wheels[index];
			if (changed == setting::height)
			{
				item.height = limit(value, shown.heights);
			}
			else
			{
				item.stiffness = limit(value, shown.stiffness);
			}
		}
		return true;
	}

	bool move(const movement moving)
	{
		if (!shown.available)
		{
			return false;
		}
		shown.moving = moving;
		return true;
	}

	bool change_speed(const int value)
	{
		if (!shown.available)
		{
			return false;
		}
		shown.speed = limit(value, speed_limits);
		return true;
	}

	bool change_travel(const int value)
	{
		if (!shown.available)
		{
			return false;
		}
		shown.travel = limit(value, shown.travels);
		return true;
	}

	bool kneel(const side lowered)
	{
		if (!shown.available)
		{
			return false;
		}
		shown.kneeling = lowered;
		return true;
	}

	bool reset()
	{
		shown.travel = standard_travel;
		shown.moving = movement::none;
		shown.speed = standard_speed;
		for (wheel &item : shown.wheels)
		{
			item.height = 0;
			item.stiffness = 100;
		}
		return true;
	}
}
