#include "graphics/matrixlights.h"

#include "graphics/headlights.h"
#include "graphics/sight.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace
{
	using game_memory::lamp_mounting;
	using game_memory::no_texture;
	using game_memory::own_light;
	using game_memory::road_vehicle;
	using matrix_lights::farthest_vehicle;
	using matrix_lights::segment_count;
	using matrix_lights::span;

	constexpr float full_turn = 6.28318531f;
	constexpr float radians = full_turn / 360;

	// In seconds. A segment goes out faster than it comes on, so that nobody is dazzled. This is also how the whole beam fades.
	constexpr float fade_in_time = 0.35f;
	constexpr float fade_out_time = 0.12f;
	constexpr float flash_time = 0.05f;
	// A segment comes on again after nobody has been in it for this long, so that it does not flicker with each vehicle of a line.
	// All free ones next to it come on together with it, because a passing vehicle leaves them one after the other.
	constexpr float rest_time = 2;
	// A narrow group of segments waits longer, so that more of them can come on together, unless it closes the gap between lit ones.
	constexpr float narrow_rest_time = 4;
	// It stays dark if it would go out again within this time.
	constexpr float look_ahead_time = 3;
	// A segment already goes out this long before a vehicle is in it, because it needs some time to get dark.
	constexpr float darken_time = 0.3f;
	// The time after which the speed of the vehicles is calculated again.
	constexpr float motion_interval = 0.25f;
	// The whole high beam goes out if fewer segments than this would stay on. It waits for the same time.
	constexpr int fewest_segments = segment_count / 4;
	// In degrees. A narrower light between two dark areas goes out as well, because it would only be a thin stripe.
	constexpr float narrowest_light = 8;

	// In degrees. Real matrix headlights light up about 40 degrees each and 80 together. The option for the angle of the headlights
	// does not change this.
	constexpr float segments_reach = 40;
	// The segments in the center are narrower, because most vehicles are there.
	constexpr float center_exponent = 1.5f;
	// Half of the width in which a segment changes to a dark one or to the end of the beam.
	constexpr float soft_edge = 0.5f;
	// The angle of the light, which contains the whole beam.
	constexpr float light_angle = 86;
	static_assert(light_angle / 2 > segments_reach + 2 * soft_edge);
	// The beam gets darker and higher to the sides without steps: the brightness there compared to the center, how much higher it is,
	// and how wide the center is in degrees. Its height is the distance upwards per meter ahead. Its center is slightly below the
	// horizon.
	constexpr float side_brightness = 0.35f;
	constexpr float side_height = 1.9f;
	constexpr float center_width = 20;
	constexpr float beam_center = -0.005f;
	constexpr float beam_above = 0.055f;
	constexpr float beam_below = 0.05f;

	constexpr int mask_width = 512;
	constexpr int mask_height = 256;
	constexpr int mask_levels = 4;
	static_assert(mask_levels <= game_memory::max_texture_levels);

	// In meters. The part of a vehicle that is not in front of the lamps is ignored. If the plugin cannot find out which vehicles are
	// hidden, it uses the distance of the game. Outside of the center, which is in degrees to each side, it then gets shorter up to the end
	// of the beam, because in bends a hill, a forest or a tunnel often hides them there.
	constexpr float farthest_without_sight = 150;
	constexpr float farthest_at_side = 50;
	constexpr float funnel_center = 10;
	constexpr float nearest_part = 1.5f;
	// Vehicles far above or below the beam, for example on a bridge.
	constexpr float highest_slope = 0.14f;
	// The distance to the side of a vehicle that stays dark, in meters and as a direction.
	constexpr float side_space = 0.15f;
	constexpr float side_slope = 0.004f;
	// This much more is needed until a segment comes on again.
	constexpr float keep_space = 0.2f;
	constexpr float keep_slope = 0.006f;
	constexpr float keep_distance = 10;

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	// Each light has the shape of the whole beam with the segments that are on, so there are no borders between them. To change the
	// segments, the other light gets the new shape, and the plugin replaces one by the other. Their sum always stays the same, so
	// only the segments that change fade. The game only draws the lights with the first 8 different masks in a picture, also counting
	// those of other vehicles and lamps.
	constexpr int light_count = 2;
	constexpr unsigned all_segments = (1u << segment_count) - 1;
	std::uint8_t *lights[light_count] = {};
	std::uint16_t masks[light_count] = {no_texture, no_texture};
	// The segments in each mask, the first one is the lowest bit.
	unsigned drawn[light_count] = {};
	// The light with the current shape, and how far it has been replaced by the other one, from 0 to 1.
	int front = 0;
	bool changing = false;
	float change = 0;
	float change_time = fade_in_time;
	// Of the whole beam, from 0 to 1.
	float level = 0;
	// The brightness of the beam with all segments for each pixel of the mask.
	std::vector<float> beam_shape[mask_levels];
	// The mounting for which the lights were created.
	lamp_mounting mounted;
	// The part of the vehicle whose lights could not be created.
	const std::uint8_t *failed = nullptr;
	bool automatic_suspended = false;
	bool reaction_supported = false;
	bool traffic_calmed = false;
	matrix_lights::state shown;
	// The segments that would not dazzle anyone, also while the whole high beam is out.
	bool free_segments[segment_count] = {};
	// How long each of them has been free, in seconds.
	float free_times[segment_count] = {};
	// The ones that are on, unless the driver flashes the headlights.
	bool lit_segments[segment_count] = {};
	bool resting = false;
	// How long enough segments have been free, in seconds.
	float free_time = 0;
	// The place of a vehicle when it was measured, and how it moves. The heading is in radians, positive is left.
	struct motion
	{
		const std::uint8_t *object = nullptr;
		double x = 0;
		double z = 0;
		float heading = 0;
		double speed_x = 0;
		double speed_z = 0;
		float turn_speed = 0;
	};

	// All other vehicles with lights.
	road_vehicle vehicles[game_memory::max_road_vehicles];
	motion motions[game_memory::max_road_vehicles];
	int vehicle_count = 0;
	// Whether it is checked which segments reach a vehicle, the ones that do not, and the ones for which this is known. The lowest bits
	// are the segments in which it is now, the next ones those in which it will be within the look-ahead time. They are separate, because a
	// vehicle can still be hidden in a segment in which it will be visible soon.
	bool by_sight = false;
	unsigned hidden_segments[game_memory::max_road_vehicles] = {};
	unsigned known_segments[game_memory::max_road_vehicles] = {};
	motion own_motion;
	// Since the last measurement in seconds, negative before the first one.
	float motion_time = -1;

	// From 0 to 1.
	float smooth_step(const float value, const float from, const float to)
	{
		const float part = (std::min)(1.0f, (std::max)(0.0f, (value - from) / (to - from)));
		return part * part * (3 - 2 * part);
	}

	// The border between two segments in degrees, positive is right. The first and the last one are the ends of the beam.
	float segment_edge(const int number)
	{
		static const std::vector<float> edges = []
		{
			std::vector<float> result;
			for (int index = 0; index <= segment_count; ++index)
			{
				const float part = 2.0f * index / segment_count - 1;
				result.push_back(std::copysign(std::pow(std::abs(part), center_exponent), part) * segments_reach);
			}
			return result;
		}();
		return edges[number];
	}

	// The game converts the colors of the texture to linear ones.
	std::uint8_t screen_color(const float linear)
	{
		const float value = linear <= 0.0031308f ? linear * 12.92f : 1.055f * std::pow(linear, 1 / 2.4f) - 0.055f;
		return static_cast<std::uint8_t>((std::min)(1.0f, (std::max)(0.0f, value)) * 255 + 0.5f);
	}

	void release_masks()
	{
		for (std::uint16_t &mask : masks)
		{
			game_memory::release_texture(*memory, mask);
		}
	}

	// The direction of a pixel, as the distance from the center per meter ahead.
	float pixel_direction(const int pixel, const int size)
	{
		return ((pixel + 0.5f) / size * 2 - 1) * std::tan(light_angle / 2 * radians);
	}

	void calculate_shape()
	{
		for (int level_index = 0; level_index < mask_levels; ++level_index)
		{
			const int width = mask_width >> level_index;
			const int height = mask_height >> level_index;
			std::vector<float> &shape = beam_shape[level_index];
			shape.reserve(static_cast<std::size_t>(width) * height);
			for (int row = 0; row < height; ++row)
			{
				for (int column = 0; column < width; ++column)
				{
					const float angle = std::atan(pixel_direction(column, width));
					const float part = angle / radians / center_width;
					const float side = 1 - std::exp(-part * part);
					const float above = -pixel_direction(row, height) * std::cos(angle) - beam_center;
					const float vertical = above / ((above > 0 ? beam_above : beam_below) * (1 + (side_height - 1) * side));
					shape.push_back((1 - (1 - side_brightness) * side) * std::exp(-vertical * vertical / 2));
				}
			}
		}
	}

	// How bright the segments are in a direction, without the shape of the beam.
	float segments_at(const unsigned segments, const float angle)
	{
		float result = 0;
		for (int number = 0; number <= segment_count; ++number)
		{
			const int before = number > 0 ? segments >> (number - 1) & 1 : 0;
			const int behind = number < segment_count ? segments >> number & 1 : 0;
			result += (behind - before) * smooth_step(angle, segment_edge(number) - soft_edge, segment_edge(number) + soft_edge);
		}
		return result;
	}

	// If the texture exists already, the game only replaces its picture, and the light uses it at once.
	bool draw_mask(const int index, const unsigned segments)
	{
		constexpr int steps = 4096;
		static std::uint32_t colors[steps + 1];
		if (beam_shape[0].empty())
		{
			calculate_shape();
			for (int step = 0; step <= steps; ++step)
			{
				const float brightness = static_cast<float>(step) / steps;
				const auto opacity = static_cast<std::uint32_t>(brightness * 255 + 0.5f);
				colors[step] = screen_color(brightness) * 0x010101u | opacity << 24;
			}
		}
		std::vector<std::uint32_t> levels[mask_levels];
		game_memory::texture_pixels pixels;
		pixels.width = mask_width;
		pixels.height = mask_height;
		pixels.levels = mask_levels;
		for (int level_index = 0; level_index < mask_levels; ++level_index)
		{
			const int width = mask_width >> level_index;
			const int height = mask_height >> level_index;
			std::vector<float> columns(width);
			for (int column = 0; column < width; ++column)
			{
				columns[column] = segments_at(segments, std::atan(pixel_direction(column, width)) / radians) * steps;
			}
			// The outer pixels stay black, because the game continues them outside of the texture.
			levels[level_index].resize(static_cast<std::size_t>(width) * height);
			for (int row = 1; row < height - 1; ++row)
			{
				const std::size_t first = static_cast<std::size_t>(row) * width;
				for (int column = 1; column < width - 1; ++column)
				{
					levels[level_index][first + column] =
						colors[static_cast<int>(beam_shape[level_index][first + column] * columns[column] + 0.5f)];
				}
			}
			pixels.data[level_index] = levels[level_index].data();
		}
		if (!game_memory::create_texture(*memory,
			index == 0 ? "/truckertoolbox/matrix_beam_1.tobj" : "/truckertoolbox/matrix_beam_2.tobj", pixels, masks[index]))
		{
			return false;
		}
		drawn[index] = segments;
		return true;
	}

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
		changing = false;
		level = 0;
	}

	// Replaces the current light by the other one with the new segments. Returns false if the game could not draw them.
	bool change_segments(const unsigned segments, const float seconds, const bool flashing)
	{
		if (changing)
		{
			// Another change has to wait for this one, so it gets faster.
			const float shortest = flashing ? flash_time : fade_out_time;
			change += seconds / (segments == drawn[1 - front] ? change_time : (std::min)(change_time, shortest));
			if (change < 1 && level > 0)
			{
				return true;
			}
			front = 1 - front;
			changing = false;
		}
		if (segments == drawn[front])
		{
			return true;
		}
		if (!draw_mask(1 - front, segments))
		{
			return false;
		}
		change = 0;
		change_time = flashing ? flash_time : (drawn[front] & ~segments) != 0 ? fade_out_time : fade_in_time;
		changing = level > 0;
		front = changing ? front : 1 - front;
		return true;
	}

	// Also false if the value is not a number.
	bool is_between(const float value, const float lowest, const float highest)
	{
		return value >= lowest && value <= highest;
	}

	bool is_valid(const lamp_mounting &mounting, const game_memory::headlight_beam &beam)
	{
		return std::all_of(std::begin(mounting.center), std::end(mounting.center), [](const float part)
			{
				return is_between(part, -100, 100);
			}) && is_between(beam.range, 0.1f, 1000000);
	}

	bool is_same_place(const lamp_mounting &first, const lamp_mounting &second)
	{
		return first.carrier == second.carrier && first.owner == second.owner
			&& std::equal(std::begin(first.center), std::end(first.center), std::begin(second.center));
	}

	own_light describe(const game_memory::headlight_beam &beam, const lamp_mounting &mounting, const int index,
		const float tilt)
	{
		const float replaced = changing ? smooth_step(change, 0, 1) : 0;
		const float brightness = level * level * (index == front ? 1 - replaced : replaced);
		own_light result = {};
		// Both lamps together, otherwise the dark areas of both would not be at the same place.
		std::copy(std::begin(mounting.center), std::end(mounting.center), std::begin(result.position));
		result.rotation[0] = std::cos(tilt * radians / 2);
		result.rotation[1] = std::sin(tilt * radians / 2);
		result.outer_angle = light_angle;
		result.inner_angle = light_angle / 2;
		result.range = beam.range;
		result.mask = masks[index];
		for (int color = 0; color < 2; ++color)
		{
			for (int part = 0; part < 3; ++part)
			{
				result.colors[color].parts[part] = beam.colors[color * 3 + part] * brightness;
			}
		}
		return result;
	}

	bool create_lights(const game_memory::headlight_beam &beam, const lamp_mounting &mounting, const float tilt)
	{
		for (int index = 0; index < light_count; ++index)
		{
			if (masks[index] != no_texture || draw_mask(index, all_segments))
			{
				lights[index] = game_memory::create_own_light(*memory, mounting, describe(beam, mounting, index, tilt));
			}
			if (!lights[index])
			{
				remove_lights();
				return false;
			}
		}
		mounted = mounting;
		return true;
	}

	// The other players are in the same list as the own vehicle.
	bool is_own_vehicle(const road_vehicle &vehicle, const matrix_lights::place &own)
	{
		constexpr double largest_distance = 4;
		return vehicle.player && vehicle.trailer == 0 && std::hypot(vehicle.position[0] - own.x, vehicle.position[2] - own.z)
			< largest_distance && std::abs(vehicle.position[1] - own.y) < largest_distance;
	}

	// From -half a turn to half a turn.
	float turned(const float radians_)
	{
		return std::remainder(radians_, full_turn);
	}

	// A positive angle turns to the left.
	void turn(double &x, double &z, const float angle)
	{
		const double previous = x;
		x = previous * std::cos(angle) + z * std::sin(angle);
		z = z * std::cos(angle) - previous * std::sin(angle);
	}

	// Whether a vehicle at this place relative to the lamps is near enough. The additional distance is for one that is already dark.
	bool is_near(const float side, const float ahead, const float additional)
	{
		const float distance = std::hypot(side, ahead) - additional;
		if (by_sight || distance < farthest_at_side || distance >= farthest_without_sight)
		{
			return distance < (by_sight ? farthest_vehicle : farthest_at_side);
		}
		const float angle = std::atan2(std::abs(side), ahead) / radians;
		const float part = (std::min)(1.0f, (std::max)(0.0f, (angle - funnel_center) / (segments_reach - funnel_center)));
		return distance < farthest_without_sight + (farthest_at_side - farthest_without_sight) * part;
	}

	// Compares a place with the previous one.
	motion moved(const motion &before, const motion &now, const float seconds)
	{
		// Faster objects were moved by the game or replaced by others.
		constexpr double highest_speed = 90;
		motion result = now;
		result.speed_x = (now.x - before.x) / seconds;
		result.speed_z = (now.z - before.z) / seconds;
		result.turn_speed = turned(now.heading - before.heading) / seconds;
		if (std::hypot(result.speed_x, result.speed_z) > highest_speed)
		{
			result.speed_x = result.speed_z = result.turn_speed = 0;
		}
		return result;
	}

	// Measures how all vehicles move. The speed of a new one is 0 at first.
	void measure_motion(const matrix_lights::place &own, const float seconds)
	{
		static motion measured[game_memory::max_road_vehicles];
		static int measured_count = 0;
		static motion measured_own;
		// After a longer frame its duration is not known.
		if (seconds >= matrix_lights::longest_frame)
		{
			motion_time = -1;
		}
		if (motion_time < 0)
		{
			measured_count = 0;
			own_motion = motion();
		}
		const bool first = motion_time < 0;
		motion_time = first ? 0 : motion_time + seconds;
		const bool due = first || motion_time >= motion_interval;
		for (int index = 0; index < vehicle_count; ++index)
		{
			const road_vehicle &vehicle = vehicles[index];
			motion now = {vehicle.object, vehicle.position[0], vehicle.position[2],
				2 * std::atan2(vehicle.rotation[2], vehicle.rotation[0])};
			const motion *const end = measured + measured_count;
			// Most of them stay at the same place of the list.
			const motion *const before = index < measured_count && measured[index].object == vehicle.object ? measured + index
				: std::find_if(static_cast<const motion *>(measured), end, [&vehicle](const motion &item)
					{
						return item.object == vehicle.object;
					});
			motions[index] = before == end ? now : due ? moved(*before, now, motion_time) : *before;
		}
		if (!due)
		{
			return;
		}
		const motion now = {nullptr, own.x, own.z, own.heading * full_turn};
		own_motion = first ? now : moved(measured_own, now, motion_time);
		measured_own = now;
		std::copy(motions, motions + vehicle_count, measured);
		measured_count = vehicle_count;
		motion_time = 0;
	}

	// Where the own vehicle and another one are after some time if they keep moving in the same way, also in a bend.
	matrix_lights::place own_place_after(const matrix_lights::place &own, const float seconds)
	{
		matrix_lights::place result = own;
		const float angle = own_motion.turn_speed * seconds;
		double x = own_motion.speed_x * seconds;
		double z = own_motion.speed_z * seconds;
		turn(x, z, angle / 2);
		result.x += x;
		result.z += z;
		result.heading += angle / full_turn;
		return result;
	}

	road_vehicle vehicle_after(const int index, const float seconds)
	{
		road_vehicle result = vehicles[index];
		const float angle = motions[index].turn_speed * seconds;
		double x = motions[index].speed_x * seconds;
		double z = motions[index].speed_z * seconds;
		turn(x, z, angle / 2);
		result.position[0] += x;
		result.position[2] += z;
		const float (&rotation)[4] = vehicles[index].rotation;
		const float real = std::cos(angle / 2);
		const float up = std::sin(angle / 2);
		result.rotation[0] = real * rotation[0] - up * rotation[2];
		result.rotation[1] = real * rotation[1] + up * rotation[3];
		result.rotation[2] = real * rotation[2] + up * rotation[0];
		result.rotation[3] = real * rotation[3] - up * rotation[1];
		return result;
	}

	// Adds the segments in which a vehicle will be within a time. For the ones in which one was before, less is enough.
	void add_dark_segments(const matrix_lights::place &own, const float (&center)[3], const float from, const float to,
		const bool (&free)[segment_count], bool (&dark)[segment_count])
	{
		constexpr float time_step = 0.1f;
		// Farther away, no part of a vehicle can be near enough.
		constexpr double farthest_center = farthest_vehicle + keep_distance + 30;
		span areas[segment_count];
		for (int segment = 0; segment < segment_count; ++segment)
		{
			areas[segment] = matrix_lights::segment_area(segment);
		}
		const int first_bit = from > 0 ? segment_count : 0;
		const int steps = static_cast<int>(std::lround((to - from) / time_step));
		for (int step = 0; step <= steps; ++step)
		{
			const float seconds = from + step * time_step;
			const matrix_lights::place place = own_place_after(own, seconds);
			for (int index = 0; index < vehicle_count; ++index)
			{
				const road_vehicle vehicle = vehicle_after(index, seconds);
				if (std::hypot(vehicle.position[0] - place.x, vehicle.position[2] - place.z) > farthest_center)
				{
					continue;
				}
				// It takes only a moment until the sight is known. Nobody is dazzled until then, because this already looks ahead. But nothing is
				// switched on before.
				const unsigned seen = ~(hidden_segments[index] >> first_bit) & (from > 0 ? ~0u : known_segments[index]);
				for (const bool keep : {false, true})
				{
					span shadow;
					if (!matrix_lights::find_shadow(vehicle, place, center, keep, shadow))
					{
						continue;
					}
					for (int segment = 0; segment < segment_count; ++segment)
					{
						dark[segment] = dark[segment] || (free[segment] != keep && (seen >> segment & 1)
							&& shadow.left < areas[segment].right
							&& shadow.right > areas[segment].left);
					}
				}
			}
		}
	}

	// A place on a vehicle: right, up and back relative to its position.
	void place_on(const road_vehicle &vehicle, const float right, const float height, const float back, double (&result)[3])
	{
		const float w = vehicle.rotation[0], x = vehicle.rotation[1], y = vehicle.rotation[2], z = vehicle.rotation[3];
		result[0] = vehicle.position[0] + (1 - 2 * (y * y + z * z)) * right + 2 * (x * y - w * z) * height
			+ 2 * (x * z + w * y) * back;
		result[1] = vehicle.position[1] + 2 * (x * y + w * z) * right + (1 - 2 * (x * x + z * z)) * height
			+ 2 * (y * z - w * x) * back;
		result[2] = vehicle.position[2] + 2 * (x * z - w * y) * right + 2 * (y * z + w * x) * height
			+ (1 - 2 * (x * x + y * y)) * back;
	}

	// The vehicles for show_view.
	struct
	{
		matrix_lights::place own;
		float center[3];
		int numbers[game_memory::max_road_vehicles];
	} viewed;

	// A vehicle after some time as the headlights see it. All places are relative to them: to the right and ahead.
	struct outline
	{
		double lamps[3];
		// The place from which the other vehicles are detected.
		double camera[3];
		float heading;
		// The vehicle with and without the distance beside it that stays dark.
		span shadow;
		span visible;
		// The corners on the ground.
		float side[4];
		float ahead[4];
		double ground;
		float height;
	};

	// A place on the own vehicle: right, up and back relative to it.
	void place_on(const matrix_lights::place &own, const float right, const float up, const float back, double (&result)[3])
	{
		const double heading = own.heading * full_turn;
		const double pitch = own.pitch * full_turn;
		const double behind = up * std::sin(pitch) + back * std::cos(pitch);
		result[0] = own.x + right * std::cos(heading) + behind * std::sin(heading);
		result[1] = own.y + up * std::cos(pitch) - back * std::sin(pitch);
		result[2] = own.z - right * std::sin(heading) + behind * std::cos(heading);
	}

	bool find_outline(const int index, const float seconds, outline &result)
	{
		// As in real cars, the camera is behind the top center of the windshield. In meters above and in front of the head of the driver,
		// but never in front of the headlights. The lines from the lamps start slightly above them, so that a guard rail does not hide anyone.
		constexpr float above_driver = 0.2f;
		constexpr float before_driver = 0.7f;
		constexpr float above_lamps = 0.3f;
		const matrix_lights::place own = own_place_after(viewed.own, seconds);
		const road_vehicle vehicle = vehicle_after(index, seconds);
		const float (&center)[3] = viewed.center;
		if (!matrix_lights::find_shadow(vehicle, own, center, true, result.shadow))
		{
			return false;
		}
		place_on(own, center[0], center[1] + above_lamps, center[2], result.lamps);
		const bool driver_known = own.driver[1] > 0;
		place_on(own, center[0], driver_known ? own.driver[1] + above_driver : center[1] + above_lamps,
			driver_known ? (std::max)(own.driver[2] - before_driver, center[2]) : center[2], result.camera);
		result.heading = own.heading * full_turn;
		const double sine = std::sin(result.heading);
		const double cosine = std::cos(result.heading);
		for (int corner = 0; corner < 4; ++corner)
		{
			double place[3];
			place_on(vehicle, corner == 0 || corner == 3 ? vehicle.lowest[0] : vehicle.highest[0], vehicle.lowest[1],
				corner < 2 ? vehicle.lowest[2] : vehicle.highest[2], place);
			const double east = place[0] - result.lamps[0];
			const double south = place[2] - result.lamps[2];
			result.side[corner] = static_cast<float>(east * cosine - south * sine);
			result.ahead[corner] = static_cast<float>(-east * sine - south * cosine);
		}
		result.visible = {1000, -1000};
		for (int corner = 0; corner < 4; ++corner)
		{
			const float ahead = result.ahead[corner];
			const bool beside = ahead < nearest_part;
			result.visible.left = (std::min)(result.visible.left, beside ? result.shadow.left : result.side[corner] / ahead);
			result.visible.right = (std::max)(result.visible.right, beside ? result.shadow.right : result.side[corner] / ahead);
		}
		result.ground = vehicle.position[1] + vehicle.lowest[1];
		result.height = vehicle.highest[1] - vehicle.lowest[1];
		return true;
	}

	// How far ahead the vehicle begins in a direction. Next to it, this is the nearest corner.
	float distance_to(const outline &vehicle, const float direction)
	{
		float crossed = 1000;
		float nearest = 1000;
		for (int corner = 0; corner < 4; ++corner)
		{
			const int next = (corner + 1) % 4;
			const float first = vehicle.side[corner] - direction * vehicle.ahead[corner];
			const float second = vehicle.side[next] - direction * vehicle.ahead[next];
			nearest = (std::min)(nearest, vehicle.ahead[corner]);
			if ((first < 0) != (second < 0))
			{
				const float ahead = vehicle.ahead[corner] + (vehicle.ahead[next] - vehicle.ahead[corner]) * first / (first - second);
				crossed = ahead > 0 ? (std::min)(crossed, ahead) : crossed;
			}
		}
		return (std::max)(nearest_part, crossed < 1000 ? crossed : nearest);
	}

	// The lines to the part of a vehicle that is in a segment, to its lamps and to the eyes of its driver. They start at the camera and
	// above the lamps, because the camera sees more behind a corner than the light reaches. Both are at the same height, because the collision
	// of a railing is often closed, although the light shines through it.
	void add_lines(const outline &vehicle, const float left, const float right, sight::line (&lines)[sight::line_count])
	{
		// In meters above the ground, and as a part of the height of the vehicle.
		constexpr float lamp_height = 0.8f;
		constexpr float upper_part = 0.9f;
		// In meters. The lines start on both sides, so that a thin pole in front of the vehicle does not hide anything. With a larger
		// distance, the segments beside a near wall would go out too early.
		constexpr float start_side = 0.1f;
		const double sine = std::sin(vehicle.heading);
		const double cosine = std::cos(vehicle.heading);
		const float middle = (left + right) / 2;
		const struct
		{
			float direction;
			float side;
		} starts[] = {{left, -start_side}, {right, start_side}, {middle, -start_side}, {middle, start_side}};
		int count = 0;
		for (const auto &start : starts)
		{
			const float ahead = distance_to(vehicle, start.direction);
			const float side = start.direction * ahead;
			for (const float height : {vehicle.height * upper_part, (std::min)(lamp_height, vehicle.height)})
			{
				const double right = start.side * cosine;
				const double back = -start.side * sine;
				lines[count++] = {{{vehicle.camera[0] + right, vehicle.camera[1], vehicle.camera[2] + back},
					{vehicle.lamps[0] + right, (std::max)(vehicle.lamps[1], vehicle.camera[1]), vehicle.lamps[2] + back}},
					{vehicle.lamps[0] + side * cosine - ahead * sine, vehicle.ground + height,
						vehicle.lamps[2] - side * sine - ahead * cosine}};
			}
		}
	}

	// Collects the lines for all segments in which a vehicle is now or within the look-ahead time.
	void show_view(const int number, sight::view &result)
	{
		static_assert(2 * segment_count <= sight::most_parts);
		// In seconds. The light already has to be dark at the first ones, so they belong together.
		constexpr float times[] = {0, darken_time / 2, darken_time, 1, 1.5f, 2, 2.5f, darken_time + look_ahead_time};
		constexpr int first_times = 3;
		const int index = viewed.numbers[number];
		struct
		{
			outline vehicle;
			span area;
			float distance;
		} selected[2 * segment_count];
		outline previous;
		bool connected = false;
		for (int step = 0; step < static_cast<int>(std::size(times)); ++step)
		{
			outline vehicle;
			if (!find_outline(index, times[step], vehicle))
			{
				connected = false;
				continue;
			}
			// Also the way since the previous step.
			const auto joined = [connected](const span &first, const span &second)
			{
				return connected ? span{(std::min)(first.left, second.left), (std::max)(first.right, second.right)} : second;
			};
			const span shadow = joined(previous.shadow, vehicle.shadow);
			const span visible = joined(previous.visible, vehicle.visible);
			previous = vehicle;
			connected = true;
			for (int segment = 0; segment < segment_count; ++segment)
			{
				const int part_number = step < first_times ? segment : segment_count + segment;
				const unsigned bit = 1u << part_number;
				const span area = matrix_lights::segment_area(segment);
				const bool known = (result.parts & bit) != 0;
				if (area.left >= shadow.right || area.right <= shadow.left || (known && step >= first_times))
				{
					continue;
				}
				// The nearest edge of the vehicle if only the distance beside it is in the segment.
				const span part = {(std::min)((std::max)(area.left, visible.left), visible.right),
					(std::max)((std::min)(area.right, visible.right), visible.left)};
				const float distance = distance_to(vehicle, (part.left + part.right) / 2);
				auto &target = selected[part_number];
				target.area = known ? span{(std::min)(target.area.left, part.left), (std::max)(target.area.right, part.right)} : part;
				if (!known || distance < target.distance)
				{
					target.vehicle = vehicle;
					target.distance = distance;
				}
				result.parts |= bit;
			}
		}
		for (int part = 0; part < 2 * segment_count; ++part)
		{
			if (result.parts >> part & 1)
			{
				add_lines(selected[part].vehicle, selected[part].area.left, selected[part].area.right, result.lines[part]);
			}
		}
	}

	// Finds the segments whose light does not reach a vehicle, because something is in front of it.
	void find_hidden_segments(const matrix_lights::place &own, const float (&center)[3], const float seconds)
	{
		// Farther away, no part of a vehicle can be near enough within the look-ahead time.
		constexpr double farthest_check = farthest_vehicle + keep_distance + 30;
		static const std::uint8_t *objects[game_memory::max_road_vehicles];
		static unsigned hidden[game_memory::max_road_vehicles];
		static unsigned known[game_memory::max_road_vehicles];
		std::fill(std::begin(hidden_segments), std::end(hidden_segments), 0u);
		std::fill(std::begin(known_segments), std::end(known_segments), ~0u);
		if (!by_sight)
		{
			return;
		}
		viewed.own = own;
		std::copy(std::begin(center), std::end(center), viewed.center);
		int count = 0;
		for (int index = 0; index < vehicle_count; ++index)
		{
			if (std::hypot(vehicles[index].position[0] - own.x, vehicles[index].position[2] - own.z) <= farthest_check)
			{
				objects[count] = vehicles[index].object;
				viewed.numbers[count++] = index;
			}
		}
		// Otherwise the distance is used.
		by_sight = sight::update(objects, count, seconds, show_view, hidden, known);
		for (int number = 0; number < count; ++number)
		{
			hidden_segments[viewed.numbers[number]] = hidden[number];
			known_segments[viewed.numbers[number]] = known[number];
		}
	}

	// Switches off the segments that would dazzle someone now or in a moment. The previous state avoids that they flicker.
	void select_segments(const matrix_lights::place &own, const float (&center)[3], const float seconds,
		bool (&segments)[segment_count])
	{
		const int found = own.available ? game_memory::read_road_vehicles(*memory, vehicles) : 0;
		vehicle_count = 0;
		bool own_vehicle = false;
		for (int vehicle = 0; vehicle < found; ++vehicle)
		{
			own_vehicle = vehicles[vehicle].trailer == 0 ? is_own_vehicle(vehicles[vehicle], own) : own_vehicle;
			if (!own_vehicle)
			{
				vehicles[vehicle_count++] = vehicles[vehicle];
			}
		}
		measure_motion(own, seconds);
		find_hidden_segments(own, center, seconds);
		bool dark[segment_count] = {};
		add_dark_segments(own, center, 0, darken_time, segments, dark);
		for (int index = 0; index < segment_count; ++index)
		{
			segments[index] = !dark[index];
		}
	}

	// The ends of the beam are no dark areas, so the outermost segments can stay on alone.
	void remove_stripes(bool (&segments)[segment_count])
	{
		int first = 0;
		for (int index = 1; index < segment_count; ++index)
		{
			if (segments[index] && !segments[index - 1])
			{
				first = index;
			}
			else if (!segments[index] && segments[index - 1] && first > 0 && segment_edge(index) - segment_edge(first) < narrowest_light)
			{
				std::fill(segments + first, segments + index, false);
			}
		}
	}

	// Like in real cars, both sides stay on while the center is dark. Only the dark part counts, not the number of vehicles or gaps,
	// because the list of the game also contains vehicles that are not visible, for example behind a forest.
	bool is_mostly_dark(const bool (&segments)[segment_count])
	{
		return std::count(std::begin(segments), std::end(segments), true) < fewest_segments;
	}

	// Switches on all free segments of a dark area together as soon as the first one has waited long enough, also those that have
	// only just become free, so that there are few steps. Those that soon have to go out again stay dark.
	void switch_on_segments(const matrix_lights::place &own, const float (&center)[3])
	{
		const bool waited = std::any_of(std::begin(free_times), std::end(free_times), [](const float &time)
			{
				return !lit_segments[&time - free_times] && time >= rest_time;
			});
		if (!waited)
		{
			return;
		}
		bool soon_dark[segment_count] = {};
		add_dark_segments(own, center, darken_time, darken_time + look_ahead_time, free_segments, soon_dark);
		for (int first = 0; first < segment_count; ++first)
		{
			float longest = 0;
			int end = first;
			for (; end < segment_count && !lit_segments[end] && !soon_dark[end] && free_times[end] > 0; ++end)
			{
				longest = (std::max)(longest, free_times[end]);
			}
			const bool closes_gap = (first == 0 || lit_segments[first - 1]) && (end == segment_count || lit_segments[end]);
			const bool narrow = segment_edge(end) - segment_edge(first) < narrowest_light;
			std::fill(lit_segments + first, lit_segments + end, longest >= (narrow && !closes_gap ? narrow_rest_time : rest_time));
			first = (std::max)(first, end - 1);
		}
	}

	void suspend_automatic(const bool suspended)
	{
		if (suspended)
		{
			automatic_suspended = game_memory::suspend_automatic_high_beam(*memory, true) || automatic_suspended;
		}
		else if (automatic_suspended)
		{
			game_memory::suspend_automatic_high_beam(*memory, false);
			automatic_suspended = false;
		}
	}

	// Nobody is dazzled, so oncoming vehicles should not complain about the high beam.
	void calm_traffic(const bool calm)
	{
		if (reaction_supported && (calm || traffic_calmed))
		{
			game_memory::set_high_beam_reaction(*memory, !calm);
		}
		traffic_calmed = calm;
	}
}

namespace matrix_lights
{
	bool operator==(const state &first, const state &second)
	{
		return first.available == second.available && first.high_beam == second.high_beam
			&& std::equal(std::begin(first.segments), std::end(first.segments), std::begin(second.segments));
	}

	span segment_area(const int index)
	{
		return {std::tan((segment_edge(index) - soft_edge) * radians), std::tan((segment_edge(index + 1) + soft_edge) * radians)};
	}

	bool find_shadow(const road_vehicle &vehicle, const place &own, const float (&center)[3], const bool keep, span &result)
	{
		struct point
		{
			float side;
			float height;
			float ahead;
		};
		const float heading = own.heading * full_turn;
		const float pitch = own.pitch * full_turn;
		const float w = vehicle.rotation[0], x = vehicle.rotation[1], y = vehicle.rotation[2], z = vehicle.rotation[3];
		// Relative to the lamps.
		const auto corner = [&](const int index, const float height)
		{
			const float right = index == 0 || index == 3 ? vehicle.lowest[0] : vehicle.highest[0];
			const float back = index < 2 ? vehicle.lowest[2] : vehicle.highest[2];
			const float east = static_cast<float>(vehicle.position[0] - own.x) + (1 - 2 * (y * y + z * z)) * right
				+ 2 * (x * y - w * z) * height + 2 * (x * z + w * y) * back;
			const float up = static_cast<float>(vehicle.position[1] - own.y) + 2 * (x * y + w * z) * right
				+ (1 - 2 * (x * x + z * z)) * height + 2 * (y * z - w * x) * back;
			const float south = static_cast<float>(vehicle.position[2] - own.z) + 2 * (x * z - w * y) * right
				+ 2 * (y * z + w * x) * height + (1 - 2 * (x * x + y * y)) * back;
			const float side = east * std::cos(heading) - south * std::sin(heading);
			const float behind = east * std::sin(heading) + south * std::cos(heading);
			return point{side - center[0], up * std::cos(pitch) + behind * std::sin(pitch) - center[1],
				up * std::sin(pitch) - behind * std::cos(pitch) + center[2]};
		};
		const float space = side_space + (keep ? keep_space : 0);
		const float slope = side_slope + (keep ? keep_slope : 0);
		bool near_enough = false;
		float lowest = 1000;
		float highest = -1000;
		result = {1000, -1000};
		const auto add = [&](const point &part)
		{
			near_enough = near_enough || is_near(part.side, part.ahead, keep ? keep_distance : 0);
			result.left = (std::min)(result.left, (part.side - space) / part.ahead - slope);
			result.right = (std::max)(result.right, (part.side + space) / part.ahead + slope);
			lowest = (std::min)(lowest, part.height / part.ahead);
			highest = (std::max)(highest, part.height / part.ahead);
		};
		for (const float height : {vehicle.lowest[1], vehicle.highest[1]})
		{
			for (int index = 0; index < 4; ++index)
			{
				const point first = corner(index, height);
				const point second = corner((index + 1) % 4, height);
				if (first.ahead >= nearest_part)
				{
					add(first);
				}
				// Also the place at which the edge enters the area in front of the lamps.
				if ((first.ahead >= nearest_part) != (second.ahead >= nearest_part))
				{
					const float part = (nearest_part - first.ahead) / (second.ahead - first.ahead);
					add({first.side + (second.side - first.side) * part, first.height + (second.height - first.height) * part,
						nearest_part});
				}
			}
		}
		return near_enough && lowest < highest_slope && highest > -highest_slope;
	}

	void initialize(const game_memory::addresses &source, const bool is_supported, const bool is_reaction_supported)
	{
		memory = &source;
		supported = is_supported;
		reaction_supported = is_reaction_supported;
		traffic_calmed = false;
		std::fill(std::begin(masks), std::end(masks), no_texture);
		failed = nullptr;
		automatic_suspended = false;
		shown = state();
	}

	void shutdown()
	{
		if (supported)
		{
			suspend_automatic(false);
			calm_traffic(false);
			remove_lights();
			release_masks();
		}
		supported = false;
		shown = state();
	}

	bool is_supported()
	{
		return supported;
	}

	bool is_active()
	{
		return lights[0] != nullptr;
	}

	bool update(const settings::matrix_options &selected, const input &values)
	{
		if (!supported)
		{
			return true;
		}
		lamp_mounting mounting;
		const game_memory::headlight_beam *const beam = headlights::selected_high_beam_values();
		const bool was_lit = shown.high_beam;
		shown.available = beam && game_memory::read_lamp_mounting(*memory, mounting) && is_valid(mounting, *beam);
		if (!shown.available || !selected.enabled || (selected.only_led && !headlights::current().led))
		{
			suspend_automatic(false);
			calm_traffic(false);
			remove_lights();
			release_masks();
			failed = nullptr;
			const bool available = shown.available;
			shown = state();
			shown.available = available;
			return true;
		}
		if (is_active() && (!is_same_place(mounting, mounted)
			|| !std::all_of(std::begin(lights), std::end(lights), [&mounting](const std::uint8_t *const light)
				{
					return game_memory::is_attached(*memory, light, mounting.carrier);
				})))
		{
			remove_lights();
		}
		if (!is_active())
		{
			if (failed == mounting.carrier)
			{
				shown.high_beam = false;
				return true;
			}
			if (!create_lights(*beam, mounting, values.tilt))
			{
				failed = mounting.carrier;
				suspend_automatic(false);
				calm_traffic(false);
				return false;
			}
			failed = nullptr;
		}
		// The options of the game show the real value while it is paused.
		suspend_automatic(!values.paused);

		game_memory::high_beam_state high_beam = game_memory::read_high_beam(*memory);
		// The other vehicles see the high beam of the game also while this one waits.
		calm_traffic(high_beam.lit && !high_beam.flashing);
		high_beam.lit = high_beam.lit && (high_beam.flashing || !values.leveling);
		by_sight = sight::is_supported();
		if (!high_beam.lit || !was_lit)
		{
			sight::reset();
			std::fill(std::begin(free_segments), std::end(free_segments), true);
			std::fill(std::begin(free_times), std::end(free_times), narrow_rest_time);
			std::fill(std::begin(lit_segments), std::end(lit_segments), true);
			resting = false;
			motion_time = -1;
		}
		shown.high_beam = high_beam.lit;
		if (high_beam.lit && !high_beam.flashing)
		{
			select_segments(values.vehicle, mounting.center, values.seconds, free_segments);
			for (int index = 0; index < segment_count; ++index)
			{
				free_times[index] = free_segments[index] ? (std::min)(free_times[index] + values.seconds, narrow_rest_time) : 0;
			}
			bool usable[segment_count];
			std::copy(std::begin(free_segments), std::end(free_segments), usable);
			remove_stripes(usable);
			const bool mostly_dark = is_mostly_dark(usable);
			free_time = mostly_dark ? 0 : free_time + values.seconds;
			resting = mostly_dark || (resting && free_time < rest_time);
			for (int index = 0; index < segment_count; ++index)
			{
				lit_segments[index] = lit_segments[index] && free_segments[index] && !resting;
			}
			if (!resting)
			{
				switch_on_segments(values.vehicle, mounting.center);
			}
		}
		// The stripes are only hidden, so they are there again as soon as the light next to them comes on.
		std::copy(std::begin(lit_segments), std::end(lit_segments), shown.segments);
		remove_stripes(shown.segments);
		unsigned segments = 0;
		for (int index = 0; index < segment_count; ++index)
		{
			// Everyone should see it when the driver flashes the headlights.
			shown.segments[index] = high_beam.flashing || shown.segments[index];
			segments |= static_cast<unsigned>(shown.segments[index]) << index;
		}
		// The beam keeps its shape while it goes out.
		bool working = change_segments(high_beam.lit ? segments : drawn[changing ? 1 - front : front], values.seconds,
			high_beam.flashing);
		const float fade = values.seconds / (!high_beam.lit ? fade_out_time : high_beam.flashing ? flash_time : fade_in_time);
		level = (std::min)(1.0f, (std::max)(0.0f, level + (high_beam.lit ? fade : -fade)));
		for (int index = 0; working && index < light_count; ++index)
		{
			const bool on = level > 0 && drawn[index] != 0 && (index == front || changing);
			// The plugin fades the lights by their colors, because the fading of the game is not linear. It would darken the whole beam
			// while one light replaces the other.
			constexpr float at_once = 0;
			bool visible = false;
			working = game_memory::update_own_light(*memory, lights[index], on, at_once, describe(*beam, mounting, index, values.tilt),
				visible);
		}
		if (!working)
		{
			remove_lights();
			failed = mounting.carrier;
			suspend_automatic(false);
			calm_traffic(false);
			return false;
		}
		return true;
	}

	const state &current()
	{
		return shown;
	}
}
