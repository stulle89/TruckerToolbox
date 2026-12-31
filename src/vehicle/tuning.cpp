// The macros of Windows would replace std::min and std::max.
#define NOMINMAX
#include "vehicle/tuning.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <string>

namespace
{
	using game_memory::engine_values;
	using game_memory::torque_curve;

	constexpr float ps_per_kilowatt = 1.35962f;
	// The distance between two points of a curve.
	constexpr int curve_step = 100;
	// The power in kW for 1 Nm at one step.
	constexpr float power_per_step = curve_step * 3.14159265f / 30000;
	// The full torque is not needed below this point.
	constexpr int earliest_full_torque = 1000 / curve_step;

	// Describes the original curve.
	struct curve_shape
	{
		float peak = 0;
		// The first point with the full torque and the point with the highest power.
		int full_torque = 0;
		int full_power = 0;
		// In kW.
		float power = 0;
	};

	const game_memory::addresses *memory = nullptr;
	bool is_supported = false;
	// The original values of the engine and those that were written last.
	engine_values standard;
	engine_values applied;
	curve_shape standard_shape;
	// The game rounds the power for its texts, which are used here as well.
	float kilowatts_per_ps = 1;
	tuning::state shown;
	bool realistic = false;

	bool is_same_curve(const torque_curve &first, const torque_curve &second)
	{
		return first.count == second.count
			&& std::memcmp(first.points, second.points, first.count * sizeof(float)) == 0;
	}

	bool is_same_engine(const engine_values &first, const engine_values &second)
	{
		return first.torque == second.torque && first.second_torque == second.second_torque
			&& first.power == second.power && first.speed_limit == second.speed_limit
			&& is_same_curve(first.curve, second.curve) && is_same_curve(first.second_curve, second.second_curve);
	}

	int last_point(const torque_curve &curve, const float speed_limit)
	{
		return std::max(0, std::min(curve.count - 1, static_cast<int>(speed_limit / curve_step)));
	}

	float curve_power(const torque_curve &curve, const float torque, const float speed_limit)
	{
		float power = 0;
		for (int point = 0; point <= last_point(curve, speed_limit) && point < curve.count; ++point)
		{
			power = std::max(power, curve.points[point] * torque * point * power_per_step);
		}
		return power;
	}

	curve_shape describe(const torque_curve &curve, const float torque, const float speed_limit)
	{
		curve_shape shape;
		for (int point = 0; point <= last_point(curve, speed_limit) && point < curve.count; ++point)
		{
			const float value = curve.points[point];
			// Tiny differences do not move the point to a higher speed.
			if (value > shape.peak * 1.005f)
			{
				shape.full_torque = point;
			}
			shape.peak = std::max(shape.peak, value);
			const float power = value * torque * point * power_per_step;
			if (power > shape.power)
			{
				shape.power = power;
				shape.full_power = point;
			}
		}
		return shape;
	}

	// Limits the curve to the power, or raises it between the full torque and the full power.
	torque_curve reshape(const torque_curve &original, const curve_shape &shape, const float torque, const float power)
	{
		const float full = shape.peak * torque;
		const float power_point = original.points[shape.full_power] * torque;
		const float raised = std::min(full, power / (std::max(shape.full_power, 1) * power_per_step));
		const float raise = power_point > 0 ? std::max(1.0f, raised / power_point) : 1.0f;
		torque_curve result = original;
		for (int point = 1; point < original.count; ++point)
		{
			// The torque at which the engine has exactly the wanted power.
			const float limit = power / (point * power_per_step);
			float value = original.points[point] * torque;
			if (point < shape.full_torque)
			{
				// A high torque with a low power is only possible at a lower speed.
				const bool too_late = shape.full_torque * power_per_step * full > power * 1.0001f;
				const bool needed = point >= earliest_full_torque && (point + 1) * power_per_step * full > power;
				value = too_late && needed ? full : value;
			}
			else if (point <= shape.full_power)
			{
				value = raise > 1 ? std::max(value, std::min(full, limit)) : value;
			}
			else
			{
				value *= raise;
			}
			result.points[point] = std::min(value, limit) / torque;
		}
		return result;
	}

	// The power is given as it is shown.
	engine_values calculate(const int power, const int torque)
	{
		engine_values result = standard;
		const float torque_factor = torque / standard.torque;
		const float power_factor = power * kilowatts_per_ps / standard.power;
		result.torque = static_cast<float>(torque);
		result.curve = reshape(standard.curve, standard_shape, result.torque, standard_shape.power * power_factor);
		result.power = curve_power(result.curve, result.torque, standard.speed_limit);
		if (standard.second_torque > 0 && standard.second_curve.count > 1)
		{
			const curve_shape shape = describe(standard.second_curve, standard.second_torque, standard.speed_limit);
			result.second_torque = std::min(standard.second_torque * torque_factor,
				std::max(standard.second_torque, static_cast<float>(shown.torque_limits.highest)));
			result.second_curve = reshape(standard.second_curve, shape, result.second_torque, shape.power * power_factor);
			result.power = std::max(result.power,
				curve_power(result.second_curve, result.second_torque, standard.speed_limit));
		}
		// The friction of the engine stays the same, so it needs less throttle to idle.
		result.idle_throttle = standard.idle_throttle / torque_factor;
		result.loaded_idle_throttle = standard.loaded_idle_throttle / torque_factor;
		return result;
	}

	// The lowest or highest power in PS that is possible with a torque of 1 Nm.
	float power_ratio(const bool highest)
	{
		const int point = highest ? standard_shape.full_power : std::min(standard_shape.full_torque, earliest_full_torque);
		// The factor converts the power of the first curve to the shown one.
		return standard_shape.peak * point * power_per_step * standard.power
			/ (standard_shape.power * kilowatts_per_ps);
	}

	int limit(const int value, const tuning::limits &range)
	{
		return std::max(range.lowest, std::min(range.highest, value));
	}

	// Returns the power from a text like 560 @@hp@@ (412@@kw@@), or 0.
	int read_named_power()
	{
		game_memory::part_texts texts;
		if (!game_memory::read_part_texts(*memory, texts))
		{
			return 0;
		}
		std::string text = texts.texts[static_cast<int>(game_memory::part_text::power)];
		const size_t unit = text.find("@@hp@@");
		if (unit == std::string::npos)
		{
			return 0;
		}
		text.erase(unit);
		static const std::string separator = "@@dg@@";
		for (size_t found = text.find(separator); found != std::string::npos; found = text.find(separator))
		{
			text.erase(found, separator.size());
		}
		return std::atoi(text.c_str());
	}

	void show_speeds(const engine_values &values)
	{
		const float peak = *std::max_element(values.curve.points, values.curve.points + values.curve.count);
		shown.first_speed = 0;
		shown.last_speed = 0;
		bool found = false;
		for (int point = 0; point <= last_point(values.curve, values.speed_limit); ++point)
		{
			if (values.curve.points[point] >= 0.99f * peak)
			{
				shown.first_speed = found ? shown.first_speed : point * curve_step;
				shown.last_speed = point * curve_step;
				found = true;
			}
		}
	}

	void show_standard()
	{
		shown.tuned = false;
		shown.power = shown.standard_power;
		shown.torque = shown.standard_torque;
		show_speeds(standard);
	}

	// The power often stays nearly the same up to a much higher speed.
	int find_power_speed(const engine_values &values)
	{
		const float needed = 0.98f * standard_shape.power;
		int point = last_point(values.curve, values.speed_limit);
		while (point > 0 && values.curve.points[point] * values.torque * point * power_per_step < needed)
		{
			--point;
		}
		return point * curve_step;
	}

	int multiply(const int value, const float factor, const int step)
	{
		return static_cast<int>(value * factor / step + 0.5f) * step;
	}

	void update_limits()
	{
		tuning::limits &power = shown.power_limits;
		tuning::limits &torque = shown.torque_limits;
		power.highest = tuning::highest_power;
		torque.highest = tuning::highest_torque;
		if (realistic)
		{
			power.highest = std::min(tuning::highest_realistic_power,
				multiply(shown.standard_power, tuning::realistic_power_factor, 10));
			torque.highest = std::min(tuning::highest_realistic_torque,
				multiply(shown.standard_torque, tuning::realistic_torque_factor, 50));
		}
		// Engines with less than half of their torque could not keep idling.
		power.lowest = std::min((shown.standard_power + 1) / 2, power.highest);
		torque.lowest = std::min((shown.standard_torque + 1) / 2, torque.highest);
		// Engines that only run slowly do not reach the highest power.
		power.highest = std::max(power.lowest,
			std::min(power.highest, static_cast<int>(torque.highest * power_ratio(true))));
		if (torque.highest * power_ratio(false) > power.highest)
		{
			torque.highest = std::max(torque.lowest, static_cast<int>(power.highest / power_ratio(false)));
		}
	}

	void use_engine(const engine_values &values)
	{
		standard = values;
		applied = values;
		standard_shape = describe(values.curve, values.torque, values.speed_limit);
		shown = tuning::state();
		if (standard_shape.power <= 0 || standard_shape.full_power < 1)
		{
			return;
		}
		const float calculated = values.power * ps_per_kilowatt;
		const int named = read_named_power();
		const bool plausible = named > 0 && std::fabs(named - calculated) < 0.15f * calculated;
		shown.standard_power = plausible ? named : std::max(1, static_cast<int>(calculated + 0.5f));
		kilowatts_per_ps = values.power / shown.standard_power;
		shown.standard_torque = static_cast<int>(values.torque + 0.5f);
		update_limits();
		shown.available = true;
		show_standard();
		shown.standard_torque_speed = shown.first_speed;
		shown.standard_power_speed = find_power_speed(values);
	}

	bool apply(const engine_values &values)
	{
		if (!game_memory::write_engine(*memory, values))
		{
			return false;
		}
		applied = values;
		return true;
	}

	// Reads the engine and applies the values again if the game has reset them.
	void follow_engine()
	{
		engine_values values;
		if (!is_supported || !game_memory::read_engine(*memory, values))
		{
			// The values are kept, because the truck can be missing for a moment.
			shown.available = false;
			return;
		}
		if (is_same_engine(values, applied))
		{
			shown.available = shown.standard_power > 0;
			return;
		}
		if (shown.tuned && is_same_engine(values, standard))
		{
			standard = values;
			apply(calculate(shown.power, shown.torque));
			shown.available = true;
			return;
		}
		use_engine(values);
	}
}

namespace tuning
{
	void initialize(const game_memory::addresses &addresses, const bool supported)
	{
		memory = &addresses;
		is_supported = supported;
		standard = engine_values();
		applied = engine_values();
		shown = state();
	}

	void shutdown()
	{
		follow_engine();
		reset();
		is_supported = false;
		shown = state();
	}

	void update(const bool realistic_limits)
	{
		follow_engine();
		if (!shown.available || realistic == realistic_limits)
		{
			return;
		}
		realistic = realistic_limits;
		update_limits();
		if (shown.tuned && (shown.power > shown.power_limits.highest || shown.torque > shown.torque_limits.highest))
		{
			change(setting::power, shown.power, shown.torque);
		}
	}

	const state &current()
	{
		return shown;
	}

	bool change(const setting changed, const int value, const int other_value)
	{
		if (!shown.available)
		{
			return false;
		}
		int power = limit(changed == setting::power ? value : other_value, shown.power_limits);
		int torque = limit(changed == setting::torque ? value : other_value, shown.torque_limits);
		if (changed == setting::power)
		{
			const int lowest = static_cast<int>(std::ceil(power / power_ratio(true)));
			const float highest = power_ratio(false) > 0 ? power / power_ratio(false) : highest_torque;
			torque = limit(std::max(lowest, std::min(torque, static_cast<int>(highest))), shown.torque_limits);
		}
		else
		{
			const int lowest = static_cast<int>(std::ceil(torque * power_ratio(false)));
			const int highest = static_cast<int>(torque * power_ratio(true));
			power = limit(std::max(lowest, std::min(power, highest)), shown.power_limits);
		}
		if (power == shown.standard_power && torque == shown.standard_torque)
		{
			return reset();
		}
		const engine_values values = calculate(power, torque);
		if (!apply(values))
		{
			return false;
		}
		shown.tuned = true;
		shown.power = power;
		shown.torque = torque;
		show_speeds(values);
		return true;
	}

	bool reset()
	{
		if (!shown.available)
		{
			return false;
		}
		if (shown.tuned && !apply(standard))
		{
			return false;
		}
		show_standard();
		return true;
	}

	int to_kilowatts(const int power)
	{
		return static_cast<int>(power / ps_per_kilowatt + 0.5f);
	}
}
