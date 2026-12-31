#include "graphics/reversingcamera.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace
{
	using game_memory::reversing_result;
	using game_memory::reversing_view;
	using game_memory::vehicle_rear;

	// The camera of a truck is at the back wall of its cab and looks at the fifth wheel. If the wall was not found, for example in a mod,
	// it is at the rear end like the one of a trailer.
	constexpr float cab_angle = 80;
	// The camera is behind the vehicle, so that no part of it is in the picture.
	constexpr float distance_from_rear = 0.1f;
	// The top of a truck without a trailer is its cab, not its rear end.
	constexpr float truck_height = 1.15f;
	constexpr float lowest_height = 1;
	constexpr float highest_height = 3.9f;
	constexpr float distance_from_top = 0.15f;
	// The camera looks at the ground at this distance.
	constexpr float target_distance = 4;
	// The camera of a trailer is for parking. It is turned down until nothing behind this distance is in the picture, so the game has
	// less to draw.
	constexpr float trailer_distance = 15;
	// The parts of a vehicle can change while it is in use, for example in a workshop.
	constexpr int frames_between_measurements = 120;
	constexpr float smallest_change = 0.5f;

	// The rear end of a vehicle does not move, so it is only measured from time to time.
	struct measurement
	{
		const std::uint8_t *actor = nullptr;
		vehicle_rear rear;
		bool valid = false;
		int frames = 0;
	};

	const game_memory::addresses *memory = nullptr;
	game_memory::reversing_functions functions;
	bool supported = false;
	bool display_missing = false;
	reversing_camera::log_function log_message = nullptr;
	game_memory::reversing_state state;
	measurement truck_measurement;
	measurement trailer_measurement;
	const std::uint8_t *cab_actor = nullptr;
	int cab_frames = 0;

	// The cab can also change while the truck is in use.
	void request_cab(const std::uint8_t *const actor)
	{
		if (cab_actor == actor && cab_frames-- > 0)
		{
			return;
		}
		cab_actor = actor;
		cab_frames = frames_between_measurements;
		std::string definition;
		char name[game_memory::max_part_name]{};
		for (std::size_t index = 0; definition.empty() && game_memory::read_part_file(*memory, index, name); ++index)
		{
			if (cab_wall::is_cab(name))
			{
				definition = name;
			}
		}
		cab_wall::request(definition);
		// Another cab can only be measured after this one.
		if (cab_wall::current_status() == cab_wall::status::loading)
		{
			cab_frames = 0;
		}
	}

	bool measure(std::uint8_t *const actor, measurement &result)
	{
		if (result.actor != actor)
		{
			result = {};
			result.actor = actor;
		}
		if (result.frames-- <= 0)
		{
			result.frames = frames_between_measurements;
			vehicle_rear rear;
			if (game_memory::measure_rear(functions, actor, rear) && (!result.valid
				|| std::abs(rear.back - result.rear.back) > smallest_change || std::abs(rear.top - result.rear.top) > smallest_change))
			{
				result.rear = rear;
				result.valid = true;
			}
		}
		return result.valid;
	}

	void add_view(game_memory::reversing_views &views, const std::uint8_t *const vehicle, measurement &last, const bool is_trailer)
	{
		std::uint8_t *const actor = const_cast<std::uint8_t *>(vehicle);
		if (!measure(actor, last))
		{
			return;
		}
		const float height = is_trailer
			? (std::min)((std::max)(last.rear.top - distance_from_top, lowest_height), highest_height) : truck_height;
		views.items[views.count++] = {actor, height, last.rear.back + distance_from_rear, std::atan(height / target_distance)};
		if (is_trailer)
		{
			views.items[views.count - 1].visible_distance = trailer_distance;
		}
	}

	void add_truck_view(game_memory::reversing_views &views, const std::uint8_t *const vehicle, const cab_wall::place &fifth_wheel)
	{
		request_cab(vehicle);
		cab_wall::place place;
		if (cab_wall::current_status() == cab_wall::status::loading)
		{
			return;
		}
		if (!cab_wall::find_place(fifth_wheel, place))
		{
			add_view(views, vehicle, truck_measurement, false);
			return;
		}
		views.items[views.count++] = {const_cast<std::uint8_t *>(vehicle), place.height, place.back,
			std::atan2(place.height - fifth_wheel.height, fifth_wheel.back - place.back), cab_angle};
	}
}

namespace reversing_camera
{
	void initialize(const game_memory::addresses &source, const game_memory::reversing_functions &source_functions,
		const bool is_supported, const log_function log)
	{
		memory = &source;
		functions = source_functions;
		supported = is_supported;
		log_message = log;
		display_missing = false;
		state = {};
		truck_measurement = {};
		trailer_measurement = {};
		cab_actor = nullptr;
	}

	void shutdown()
	{
		update(false, false, false, false, {});
		cab_wall::shutdown();
		supported = false;
		display_missing = false;
		log_message = nullptr;
	}

	bool is_supported()
	{
		return supported;
	}

	bool is_display_missing()
	{
		return display_missing;
	}

	void update(const bool is_truck, const bool truck, const bool trailer, const bool trailer_connected,
		const cab_wall::place &fifth_wheel)
	{
		if (!supported)
		{
			return;
		}
		game_memory::reversing_views views;
		game_memory::suspension_vehicles vehicles;
		if (is_truck && (truck || trailer) && game_memory::find_suspension_vehicles(*memory, vehicles))
		{
			// The game still knows the trailer after it was disconnected.
			if (trailer && trailer_connected && vehicles.trailer_count > 0)
			{
				add_view(views, vehicles.trailers[vehicles.trailer_count - 1], trailer_measurement, true);
			}
			if (truck)
			{
				add_truck_view(views, vehicles.vehicle, fifth_wheel);
			}
		}
		const reversing_result result = game_memory::update_reversing_camera(functions, *memory, views, state);
		display_missing = result == reversing_result::no_display;
		if (result == reversing_result::failed)
		{
			supported = false;
			if (log_message)
			{
				log_message("TruckerToolbox memory: the reversing camera could not be used, it is switched off.");
			}
		}
	}
}
