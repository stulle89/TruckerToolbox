#include "widget/telemetry.h"

#include "common/scssdk_telemetry_common_channels.h"
#include "common/scssdk_telemetry_job_common_channels.h"
#include "common/scssdk_telemetry_trailer_common_channels.h"
#include "common/scssdk_telemetry_truck_common_channels.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <utility>

namespace
{
	using namespace widget;

	// A whole number that can be missing.
	struct number
	{
		bool available = false;
		int value = 0;
	};

	constexpr int vehicle_parts = 5;
	constexpr int trailer_parts = 3;

	struct trailer
	{
		bool connected = false;
		std::array<float, trailer_parts> damage{};
	};

	struct channel_values
	{
		data values;
		number rest;
		number mandatory_break;
		number gear;
		number retarder;
		std::array<float, vehicle_parts> vehicle_damage{};
		std::array<trailer, SCS_TELEMETRY_trailers_count> trailers{};
		// In m/s per second, to the right, upwards and to the back.
		bool acceleration_available = false;
		scs_value_fvector_t acceleration{};
		// Only valid while the position in the values is available.
		scs_value_dplacement_t placement{};
	};
	channel_values received;
	// The game sends it separately from the job of a truck.
	job received_car_job;
	// The acceleration changes too quickly to read it, so it follows the received one slowly.
	float smooth_side = 0;
	float smooth_back = 0;
	ULONGLONG smoothed = 0;

	// The part of a bus route between two stops.
	struct stage
	{
		std::wstring start;
		std::wstring stop;
		std::uint32_t planned_arrival = 0;
		std::uint32_t entering = 0;
		std::uint32_t leaving = 0;
	};
	// Longer routes do not exist. Protects against wrong numbers.
	constexpr std::uint32_t most_stages = 256;

	// The context points to the variable that receives the value.
	SCSAPI_VOID receive_flag(const scs_string_t, const scs_u32_t, const scs_value_t *const value, const scs_context_t context)
	{
		*static_cast<bool *>(context) = value && value->type == SCS_VALUE_TYPE_bool && value->value_bool.value != 0;
	}

	SCSAPI_VOID receive_float(const scs_string_t, const scs_u32_t, const scs_value_t *const value, const scs_context_t context)
	{
		*static_cast<float *>(context) = value && value->type == SCS_VALUE_TYPE_float ? value->value_float.value : unknown;
	}

	SCSAPI_VOID receive_acceleration(const scs_string_t, const scs_u32_t, const scs_value_t *const value, const scs_context_t)
	{
		received.acceleration_available = value && value->type == SCS_VALUE_TYPE_fvector;
		received.acceleration = received.acceleration_available ? value->value_fvector : scs_value_fvector_t();
	}

	// To the east and to the south. The height does not matter.
	SCSAPI_VOID receive_position(const scs_string_t, const scs_u32_t, const scs_value_t *const value, const scs_context_t)
	{
		data &values = received.values;
		values.position_available = value && value->type == SCS_VALUE_TYPE_dplacement;
		received.placement = values.position_available ? value->value_dplacement : scs_value_dplacement_t{};
		values.x = values.position_available ? static_cast<float>(value->value_dplacement.position.x) : 0;
		values.y = values.position_available ? static_cast<float>(value->value_dplacement.position.z) : 0;
	}

	SCSAPI_VOID receive_number(const scs_string_t, const scs_u32_t, const scs_value_t *const value, const scs_context_t context)
	{
		auto &target = *static_cast<number *>(context);
		target.available = value && (value->type == SCS_VALUE_TYPE_s32 || value->type == SCS_VALUE_TYPE_u32);
		target.value = !target.available ? 0 : value->type == SCS_VALUE_TYPE_s32 ? value->value_s32.value
			: static_cast<int>(value->value_u32.value);
	}

	std::wstring to_wide(const char *const text)
	{
		const int size = MultiByteToWideChar(CP_UTF8, 0, text, -1, nullptr, 0);
		std::wstring result(size > 0 ? static_cast<std::size_t>(size) : 1, L'\0');
		if (size > 0)
		{
			MultiByteToWideChar(CP_UTF8, 0, text, -1, &result[0], size);
		}
		result.pop_back();
		return result;
	}

	bool read_text(const scs_named_value_t &attribute, const char *const name, std::wstring &result)
	{
		if (std::strcmp(attribute.name, name) != 0 || attribute.value.type != SCS_VALUE_TYPE_string)
		{
			return false;
		}
		result = to_wide(attribute.value.value_string.value);
		return true;
	}

	// A name that is not shown.
	void read_name(const scs_named_value_t &attribute, const char *const name, std::string &result)
	{
		if (std::strcmp(attribute.name, name) == 0 && attribute.value.type == SCS_VALUE_TYPE_string)
		{
			result = attribute.value.value_string.value;
		}
	}

	bool read_number(const scs_named_value_t &attribute, const char *const name, std::uint32_t &result)
	{
		if (std::strcmp(attribute.name, name) != 0 || attribute.value.type != SCS_VALUE_TYPE_u32)
		{
			return false;
		}
		result = attribute.value.value_u32.value;
		return true;
	}

	bool read_income(const scs_named_value_t &attribute, std::uint64_t &result)
	{
		if (std::strcmp(attribute.name, SCS_TELEMETRY_CONFIG_ATTRIBUTE_income) != 0
			|| attribute.value.type != SCS_VALUE_TYPE_u64)
		{
			return false;
		}
		result = attribute.value.value_u64.value;
		return true;
	}

	// There are no attributes without a job.
	job read_job(const scs_telemetry_configuration_t &configuration)
	{
		job result;
		for (const scs_named_value_t *attribute = configuration.attributes; attribute->name; ++attribute)
		{
			read_text(*attribute, SCS_TELEMETRY_CONFIG_ATTRIBUTE_destination_city, result.city);
			read_text(*attribute, SCS_TELEMETRY_CONFIG_ATTRIBUTE_destination_company, result.company);
			read_text(*attribute, SCS_TELEMETRY_CONFIG_ATTRIBUTE_cargo, result.cargo);
			read_number(*attribute, SCS_TELEMETRY_CONFIG_ATTRIBUTE_delivery_time, result.delivery_time);
			read_income(*attribute, result.income);
			read_text(*attribute, SCS_TELEMETRY_CONFIG_ATTRIBUTE_source_city, result.start_city);
			read_text(*attribute, SCS_TELEMETRY_CONFIG_ATTRIBUTE_source_company, result.start_company);
			read_name(*attribute, SCS_TELEMETRY_CONFIG_ATTRIBUTE_job_market, result.market);
			read_name(*attribute, SCS_TELEMETRY_CONFIG_ATTRIBUTE_car_job_market, result.market);
			read_number(*attribute, SCS_TELEMETRY_CONFIG_ATTRIBUTE_planned_distance_km, result.planned_distance);
			if (std::strcmp(attribute->name, SCS_TELEMETRY_CONFIG_ATTRIBUTE_special_job) == 0
				&& attribute->value.type == SCS_VALUE_TYPE_bool)
			{
				result.special = attribute->value.value_bool.value != 0;
			}
			if (std::strcmp(attribute->name, SCS_TELEMETRY_CONFIG_ATTRIBUTE_cargo_mass) == 0
				&& attribute->value.type == SCS_VALUE_TYPE_float)
			{
				result.mass = attribute->value.value_float.value;
			}
		}
		result.active = !result.city.empty();
		if (result.delivery_time == SCS_U32_NIL)
		{
			result.delivery_time = 0;
		}
		if (result.planned_distance == SCS_U32_NIL)
		{
			result.planned_distance = 0;
		}
		return result;
	}

	// There are no attributes without a job. The index of an attribute is the stage to which it belongs.
	bus_job read_bus_job(const scs_telemetry_configuration_t &configuration)
	{
		bus_job result;
		std::uint32_t count = 0;
		std::uint32_t current = 0;
		std::vector<stage> stages;
		for (const scs_named_value_t *attribute = configuration.attributes; attribute->name; ++attribute)
		{
			read_income(*attribute, result.income);
			read_number(*attribute, SCS_TELEMETRY_CONFIG_ATTRIBUTE_bus_stages_count, count);
			read_number(*attribute, SCS_TELEMETRY_CONFIG_ATTRIBUTE_bus_stages_current, current);
			read_name(*attribute, SCS_TELEMETRY_CONFIG_ATTRIBUTE_bus_job_market, result.market);
			if (attribute->index == SCS_U32_NIL || attribute->index >= most_stages)
			{
				continue;
			}
			if (attribute->index >= stages.size())
			{
				stages.resize(attribute->index + 1);
			}
			stage &item = stages[attribute->index];
			read_text(*attribute, SCS_TELEMETRY_CONFIG_ATTRIBUTE_source_stop_name, item.start);
			read_text(*attribute, SCS_TELEMETRY_CONFIG_ATTRIBUTE_destination_stop_name, item.stop);
			read_number(*attribute, SCS_TELEMETRY_CONFIG_ATTRIBUTE_destination_stop_arrival_time_planned, item.planned_arrival);
			read_number(*attribute, SCS_TELEMETRY_CONFIG_ATTRIBUTE_source_stop_entering_passengers_planned, item.entering);
			read_number(*attribute, SCS_TELEMETRY_CONFIG_ATTRIBUTE_destination_stop_leaving_passengers_planned, item.leaving);
		}
		if (current >= count || current >= stages.size())
		{
			return result;
		}
		std::int64_t passengers = 0;
		for (std::uint32_t index = 0; index <= current; ++index)
		{
			passengers += stages[index].entering;
			passengers -= index < current ? stages[index].leaving : 0;
		}
		result.active = true;
		result.start = stages.front().start;
		result.end = stages.back().stop;
		result.stop_number = static_cast<int>(current) + 1;
		result.stop_count = static_cast<int>(count);
		result.stop = stages[current].stop;
		result.planned_arrival = stages[current].planned_arrival;
		result.passengers = static_cast<int>((std::max)(passengers, static_cast<std::int64_t>(0)));
		return result;
	}

	// The game sends no attributes without a vehicle.
	int read_retarder_steps(const scs_telemetry_configuration_t &configuration)
	{
		std::uint32_t steps = 0;
		for (const scs_named_value_t *attribute = configuration.attributes; attribute->name; ++attribute)
		{
			if (read_number(*attribute, SCS_TELEMETRY_CONFIG_ATTRIBUTE_retarder_step_count, steps))
			{
				return static_cast<int>(steps);
			}
		}
		return -1;
	}

	// The damage of the worst part.
	template <std::size_t count>
	float worst(const std::array<float, count> &parts)
	{
		float result = unknown;
		for (const float part : parts)
		{
			result = std::isnan(result) || part > result ? part : result;
		}
		return result;
	}
}

namespace widget
{
	std::string register_channels(const scs_telemetry_init_params_v100_t &params)
	{
		received = channel_values();
		std::string failed;
		const auto add = [&](const std::string &name, const scs_value_type_t type, const scs_telemetry_channel_callback_t callback,
			void *const target)
		{
			if (params.register_for_channel(name.c_str(), SCS_U32_NIL, type, SCS_TELEMETRY_CHANNEL_FLAG_no_value, callback, target)
				!= SCS_RESULT_ok)
			{
				failed += (failed.empty() ? "" : ", ") + name;
			}
		};
		data &values = received.values;
		const std::pair<const char *, bool &> flags[] = {
			{SCS_TELEMETRY_TRUCK_CHANNEL_fuel_warning, values.fuel_warning},
			{SCS_TELEMETRY_TRUCK_CHANNEL_light_lblinker, values.left_blinker},
			{SCS_TELEMETRY_TRUCK_CHANNEL_light_rblinker, values.right_blinker},
			{SCS_TELEMETRY_TRUCK_CHANNEL_light_parking, values.parking_lights},
			{SCS_TELEMETRY_TRUCK_CHANNEL_light_high_beam, values.high_beam},
			{SCS_TELEMETRY_TRUCK_CHANNEL_light_beacon, values.beacon},
			{SCS_TELEMETRY_TRUCK_CHANNEL_hazard_warning, values.hazard},
			{SCS_TELEMETRY_TRUCK_CHANNEL_parking_brake, values.parking_brake},
			{SCS_TELEMETRY_TRUCK_CHANNEL_motor_brake, values.engine_brake},
			{SCS_TELEMETRY_TRUCK_CHANNEL_brake_air_pressure_warning, values.air_pressure_warning},
			{SCS_TELEMETRY_TRUCK_CHANNEL_wipers, values.wipers}};
		for (const auto &flag : flags)
		{
			add(flag.first, SCS_VALUE_TYPE_bool, receive_flag, &flag.second);
		}
		const std::pair<const char *, float &> numbers[] = {
			{SCS_TELEMETRY_TRUCK_CHANNEL_cruise_control, values.cruise_control},
			{SCS_TELEMETRY_TRUCK_CHANNEL_engine_rpm, values.engine_speed},
			{SCS_TELEMETRY_TRUCK_CHANNEL_navigation_distance, values.distance},
			{SCS_TELEMETRY_TRUCK_CHANNEL_navigation_time, values.driving_time},
			{SCS_TELEMETRY_TRUCK_CHANNEL_navigation_speed_limit, values.speed_limit},
			{SCS_TELEMETRY_BUS_JOB_CHANNEL_average_satisfaction, values.satisfaction},
			{SCS_TELEMETRY_TRUCK_CHANNEL_wear_engine, received.vehicle_damage[0]},
			{SCS_TELEMETRY_TRUCK_CHANNEL_wear_transmission, received.vehicle_damage[1]},
			{SCS_TELEMETRY_TRUCK_CHANNEL_wear_cabin, received.vehicle_damage[2]},
			{SCS_TELEMETRY_TRUCK_CHANNEL_wear_chassis, received.vehicle_damage[3]},
			{SCS_TELEMETRY_TRUCK_CHANNEL_wear_wheels, received.vehicle_damage[4]}};
		received.vehicle_damage.fill(unknown);
		for (const auto &item : numbers)
		{
			add(item.first, SCS_VALUE_TYPE_float, receive_float, &item.second);
		}
		add(SCS_TELEMETRY_CHANNEL_next_rest_stop, SCS_VALUE_TYPE_s32, receive_number, &received.rest);
		add(SCS_TELEMETRY_CHANNEL_next_mandatory_break, SCS_VALUE_TYPE_s32, receive_number, &received.mandatory_break);
		add(SCS_TELEMETRY_TRUCK_CHANNEL_local_linear_acceleration, SCS_VALUE_TYPE_fvector, receive_acceleration, nullptr);
		add(SCS_TELEMETRY_TRUCK_CHANNEL_world_placement, SCS_VALUE_TYPE_dplacement, receive_position, nullptr);
		add(SCS_TELEMETRY_TRUCK_CHANNEL_displayed_gear, SCS_VALUE_TYPE_s32, receive_number, &received.gear);
		add(SCS_TELEMETRY_TRUCK_CHANNEL_retarder_level, SCS_VALUE_TYPE_u32, receive_number, &received.retarder);
		for (std::size_t index = 0; index < received.trailers.size(); ++index)
		{
			// The names in the header are the ones for the first trailer.
			static constexpr const char *parts[trailer_parts] = {"wear.body", "wear.chassis", "wear.wheels"};
			const std::string prefix = "trailer." + std::to_string(index) + ".";
			trailer &item = received.trailers[index];
			add(prefix + "connected", SCS_VALUE_TYPE_bool, receive_flag, &item.connected);
			for (int part = 0; part < trailer_parts; ++part)
			{
				add(prefix + parts[part], SCS_VALUE_TYPE_float, receive_float, &item.damage[part]);
			}
		}
		return failed;
	}

	void read_configuration(const scs_telemetry_configuration_t &configuration)
	{
		if (std::strcmp(configuration.id, SCS_TELEMETRY_CONFIG_job) == 0)
		{
			received.values.freight = read_job(configuration);
		}
		else if (std::strcmp(configuration.id, SCS_TELEMETRY_CONFIG_car_job) == 0)
		{
			received_car_job = read_job(configuration);
			received_car_job.by_car = true;
		}
		else if (std::strcmp(configuration.id, SCS_TELEMETRY_CONFIG_bus_job) == 0)
		{
			received.values.line = read_bus_job(configuration);
		}
		else if (std::strcmp(configuration.id, SCS_TELEMETRY_CONFIG_truck) == 0)
		{
			received.values.retarder_steps = read_retarder_steps(configuration);
		}
	}

	bool is_parking_brake_on()
	{
		return received.values.parking_brake;
	}

	const scs_value_dplacement_t *vehicle_placement()
	{
		return received.values.position_available ? &received.placement : nullptr;
	}

	lamps current_lamps()
	{
		const data &values = received.values;
		return {values.parking_lights, values.high_beam, values.hazard, values.beacon};
	}

	void read_telemetry(data &result)
	{
		// These values come from the caller.
		const data given = result;
		result = received.values;
		result.time_available = given.time_available;
		result.minutes = given.minutes;
		result.speed = given.speed;
		result.fuel = given.fuel;
		result.fuel_capacity = given.fuel_capacity;
		result.electric = given.electric;
		result.vehicle_type = given.vehicle_type;
		if (received_car_job.active)
		{
			result.freight = received_car_job;
		}
		result.engine_brake_available = given.engine_brake_available;
		result.engine_brake_working = given.engine_brake_working;
		result.engine_brake_level = given.engine_brake_level;
		result.engine_brake_steps = given.engine_brake_steps;
		result.low_beam = given.low_beam;
		result.differential_lock = given.differential_lock;
		result.cargo_loaded = given.cargo_loaded;
		result.cargo_damage = given.cargo_damage;
		result.money_available = given.money_available;
		result.money = given.money;
		result.units = given.units;
		result.rest_available = given.rest_available && received.rest.available;
		result.rest = received.rest.value;
		result.assistants_available = given.assistants_available;
		result.following_distance = given.following_distance;
		result.lane_assistant = given.lane_assistant;
		result.active_lane_assistant = given.active_lane_assistant;
		result.passengers = given.passengers;
		result.timetable = given.timetable;
		// The telemetry only has the route to the last stop, but the schedule and the display of the game are about the next one.
		if (result.line.active && result.timetable.available)
		{
			result.distance = result.timetable.distance;
			result.driving_time = result.timetable.driving_time;
		}
		else if (result.line.active && result.line.stop_number < result.line.stop_count)
		{
			result.distance = unknown;
			result.driving_time = unknown;
		}
		if (received.acceleration_available)
		{
			constexpr float gravity = 9.81f;
			constexpr float duration = 250;
			const ULONGLONG now = GetTickCount64();
			const float part = 1 - std::exp(-static_cast<float>(now - smoothed) / duration);
			smoothed = now;
			// The driver is pressed into the opposite direction.
			smooth_side += (-received.acceleration.x / gravity - smooth_side) * part;
			smooth_back += (-received.acceleration.z / gravity - smooth_back) * part;
			result.side_force = smooth_side;
			result.back_force = smooth_back;
		}
		result.break_available = given.break_available && received.mandatory_break.available;
		result.mandatory_break = received.mandatory_break.value;
		result.gear_available = received.gear.available;
		result.gear = received.gear.value;
		result.retarder_available = received.retarder.available;
		result.retarder_level = received.retarder.value;
		result.vehicle_damage = worst(received.vehicle_damage);
		for (const trailer &item : received.trailers)
		{
			const float damage = worst(item.damage);
			if (item.connected)
			{
				result.trailer = true;
				result.trailer_damage = damage > result.trailer_damage ? damage : result.trailer_damage;
			}
		}
	}
}
