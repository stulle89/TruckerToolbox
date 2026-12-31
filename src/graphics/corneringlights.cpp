#include "graphics/corneringlights.h"

#include <cmath>
#include <cstring>

namespace
{
	using game_memory::lamp_color;
	using game_memory::lamp_mounting;
	using game_memory::own_light;

	constexpr int light_count = 2;
	constexpr int left = 0;

	// In seconds. Real lights go out slower than they come on.
	constexpr float fade_in_time = 0.4f;
	constexpr float fade_out_time = 0.9f;

	// The lights stay on until the speed is this much higher, in km/h, or the steering is below this part of its limit.
	constexpr float speed_tolerance = 2;
	constexpr float steering_tolerance = 0.75f;

	// In degrees. With the standard width, the light covers the area from the edge of the low beam to the side of the vehicle.
	constexpr float turn_angle = 50;
	// The bright part of the mask ends above its center, so the light also reaches above the headlights.
	// The slope is the same for every width, otherwise the light would move towards the vehicle or away from it.
	constexpr float beam_slope = -4;
	// Without a mask, the light is a simple cone. It is narrower and its upper edge is slightly above the horizon.
	constexpr float cone_factor = 0.7f;
	constexpr float cone_edge = 4;

	// Compared to the low beam, which shines much farther.
	constexpr float range_factor = 0.6f;
	constexpr float highest_range = 60;

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	std::uint8_t *lights[light_count] = {};
	// The mounting for which the lights were created.
	lamp_mounting mounted;
	// The part of the vehicle whose lights could not be created.
	const std::uint8_t *failed = nullptr;
	cornering_lights::sides active;
	cornering_lights::state shown;

	void remove_lights()
	{
		for (std::uint8_t *&light : lights)
		{
			if (light)
			{
				game_memory::remove_own_light(*memory, light);
			}
			light = nullptr;
		}
	}

	bool has_lights()
	{
		return lights[0] && lights[1];
	}

	// Also false if the value is not a number.
	bool is_between(const float value, const float lowest, const float highest)
	{
		return value >= lowest && value <= highest;
	}

	bool is_valid(const lamp_mounting &mounting)
	{
		for (const float part : mounting.center)
		{
			if (!is_between(part, -100, 100))
			{
				return false;
			}
		}
		for (const lamp_color &color : mounting.colors)
		{
			for (const float part : color.parts)
			{
				if (!is_between(part, 0, 100000))
				{
					return false;
				}
			}
		}
		return is_between(mounting.space, 0, 20) && is_between(mounting.range, 0.1f, 1000000);
	}

	bool is_same_place(const lamp_mounting &first, const lamp_mounting &second)
	{
		return first.carrier == second.carrier && first.owner == second.owner && first.mask == second.mask
			&& first.space == second.space && std::memcmp(first.center, second.center, sizeof(first.center)) == 0;
	}

	// The game does not reduce the brightness of a wider light, it only spreads it over a larger area. So a wider light would
	// be much brighter, also in front of the vehicle. The exponent keeps the total amount of light of the standard width.
	constexpr float width_exponent = 2;

	float width_brightness(const float outer_angle, const float standard_angle)
	{
		constexpr float half_radians = 3.14159265f / 360;
		return std::pow(std::tan(standard_angle * half_radians) / std::tan(outer_angle * half_radians), width_exponent);
	}

	own_light describe(const settings::cornering_options &selected, const lamp_mounting &mounting, const int index)
	{
		constexpr float half_radians = 3.14159265f / 360;
		const bool masked = mounting.mask != game_memory::no_texture;
		const float side = index == left ? -1.0f : 1.0f;
		const float turn = -side * turn_angle * half_radians;
		own_light result = {};
		const float angle_factor = masked ? 1 : cone_factor;
		result.outer_angle = selected.width * angle_factor;
		result.inner_angle = result.outer_angle / 2;
		const float standard_angle = settings::cornering_width_presets[1] * angle_factor;
		const float slope = (masked ? beam_slope : cone_edge - result.outer_angle / 2) * half_radians;
		result.position[0] = mounting.center[0] + side * mounting.space / 2;
		result.position[1] = mounting.center[1];
		result.position[2] = mounting.center[2];
		// First down, then to the side.
		result.rotation[0] = std::cos(turn) * std::cos(slope);
		result.rotation[1] = std::cos(turn) * std::sin(slope);
		result.rotation[2] = std::sin(turn) * std::cos(slope);
		result.rotation[3] = -std::sin(turn) * std::sin(slope);
		result.mask = mounting.mask;
		const float range = mounting.range * range_factor;
		result.range = range < highest_range ? range : highest_range;
		const float brightness = selected.brightness / 100.0f
			* width_brightness(result.outer_angle, standard_angle);
		for (int color = 0; color < 2; ++color)
		{
			for (int part = 0; part < 3; ++part)
			{
				result.colors[color].parts[part] = mounting.colors[color].parts[part] * brightness;
			}
		}
		return result;
	}

	bool create_lights(const settings::cornering_options &selected, const lamp_mounting &mounting)
	{
		for (int index = 0; index < light_count; ++index)
		{
			lights[index] = game_memory::create_own_light(*memory, mounting, describe(selected, mounting, index));
		}
		if (!has_lights())
		{
			remove_lights();
			return false;
		}
		mounted = mounting;
		return true;
	}
}

namespace cornering_lights
{
	bool operator==(const state &first, const state &second)
	{
		return first.available == second.available;
	}

	sides select(const settings::cornering_options &selected, const input &values, const sides &previous)
	{
		const bool was_active = previous.left || previous.right;
		// Also false if the speed is not known.
		if (!selected.enabled || !values.low_beam
			|| !(values.speed < selected.speed_limit + (was_active ? speed_tolerance : 0)))
		{
			return {};
		}
		const bool slow = selected.always_speed > 0
			&& values.speed < selected.always_speed + (previous.left && previous.right ? speed_tolerance : 0);
		if (slow || (selected.reverse && values.reverse))
		{
			return {true, true};
		}
		sides result;
		if (selected.indicators && !values.hazard_warning && values.left_indicator != values.right_indicator)
		{
			result.left = values.left_indicator;
			result.right = values.right_indicator;
		}
		if (selected.steering_threshold > 0)
		{
			const float threshold = selected.steering_threshold / 100.0f;
			result.left = result.left || values.steering >= threshold * (previous.left ? steering_tolerance : 1);
			result.right = result.right || -values.steering >= threshold * (previous.right ? steering_tolerance : 1);
		}
		return result;
	}

	void initialize(const game_memory::addresses &source, const bool is_supported)
	{
		memory = &source;
		supported = is_supported;
		failed = nullptr;
		active = sides();
		shown = state();
	}

	void shutdown()
	{
		remove_lights();
		supported = false;
		active = sides();
		shown = state();
	}

	bool is_supported()
	{
		return supported;
	}

	bool update(const settings::cornering_options &selected, const input &values)
	{
		lamp_mounting mounting;
		shown.available = supported && game_memory::read_lamp_mounting(*memory, mounting) && is_valid(mounting);
		active = shown.available ? select(selected, values, active) : sides();
		if (!shown.available)
		{
			remove_lights();
			failed = nullptr;
			return true;
		}
		if (has_lights() && (!is_same_place(mounting, mounted) || !game_memory::is_attached(*memory, lights[0], mounting.carrier)
			|| !game_memory::is_attached(*memory, lights[1], mounting.carrier)))
		{
			remove_lights();
		}
		if (!has_lights())
		{
			// They are only needed once they are switched on.
			if ((!active.left && !active.right) || failed == mounting.carrier)
			{
				return true;
			}
			if (!create_lights(selected, mounting))
			{
				failed = mounting.carrier;
				return false;
			}
			failed = nullptr;
		}

		bool any_visible = false;
		for (int index = 0; index < light_count; ++index)
		{
			const bool on = index == left ? active.left : active.right;
			bool visible = false;
			if (!game_memory::update_own_light(*memory, lights[index], on, on ? fade_in_time : fade_out_time,
				describe(selected, mounting, index), visible))
			{
				remove_lights();
				failed = mounting.carrier;
				return false;
			}
			any_visible = any_visible || visible;
		}
		if (!selected.enabled && !any_visible)
		{
			remove_lights();
		}
		return true;
	}

	const state &current()
	{
		return shown;
	}
}
