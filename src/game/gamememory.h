#pragma once

#include "game/vehicleclass.h"

#include <Windows.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <utility>

// Access to the time, weather, skybox, fuel, money, damage, engine and input devices of the game.
// Must only be used from the thread that runs the telemetry callbacks.
// Offsets were determined for Euro Truck Simulator 2 1.62.4.2.
// Memory_Addresses.md describes all of them and how to find them again after a game update.
namespace game_memory
{
	struct addresses
	{
		const std::uint8_t *game_pointer = nullptr;
		const std::uint8_t *economy_pointer = nullptr;
		const std::uint8_t *set_weather = nullptr;
		const std::uint8_t *set_skybox = nullptr;
		// Updates the sun and the sky after their time was changed.
		const std::uint8_t *show_sky = nullptr;
		// Returns the game object, or null if no game is loaded.
		const std::uint8_t *get_game = nullptr;
		// The game's functions that repair a whole truck or trailer. They are only
		// used to recognize the type of a vehicle.
		const std::uint8_t *repair_truck = nullptr;
		const std::uint8_t *repair_trailer = nullptr;
		const std::uint8_t *set_wheel_damage = nullptr;
		const std::uint8_t *set_wheel_wear = nullptr;
		// Returns the data of the installed part that has the given type.
		const std::uint8_t *find_part = nullptr;
		const std::uint8_t *cabin_type = nullptr;
		const std::uint8_t *chassis_type = nullptr;
		const std::uint8_t *engine_type = nullptr;
		// Names that are stored as a number, for the kind of the engine.
		std::uint64_t turbocharger_name = 0;
		std::uint64_t electric_name = 0;
		// Pointers to the surfaces of the ground.
		const std::uint8_t *surfaces = nullptr;
		const std::uint8_t *transmission_type = nullptr;
		// The texts of the game in its current language, sorted by the hashes of their keys.
		const std::uint8_t *texts_pointer = nullptr;
		const std::uint8_t *hash_key = nullptr;
		// Draws a text with pictures. It is only used to recognize these objects.
		const std::uint8_t *draw_text = nullptr;
		// Calculates where the pictures of a text are. It is only used to recognize these objects.
		const std::uint8_t *layout_text = nullptr;
		// Copies the colors of the maps to a map. It is only used to recognize these objects.
		const std::uint8_t *load_map_colors = nullptr;
		// Prepares a map for drawing. The areas of the landscape get their colors there.
		const std::uint8_t *prepare_map = nullptr;
		// Removes a map from the memory, together with its arrow.
		const std::uint8_t *remove_map = nullptr;
		// Releases what the game has prepared for drawing with the values of a material. Has to be
		// called after they were changed.
		const std::uint8_t *release_material = nullptr;
		// The renderer of the game and the object that contains the list of all materials.
		const std::uint8_t *graphics_pointer = nullptr;
		const std::uint8_t *materials_pointer = nullptr;
		// Returns the loaded material of a file, or null.
		const std::uint8_t *find_material = nullptr;
		const std::uint8_t *create_image = nullptr;
		const std::uint8_t *create_texture = nullptr;
		// Stores the number of a texture and counts its users.
		const std::uint8_t *assign_texture = nullptr;
		// The colors of the lamps for all vehicles that do not define their own ones.
		const std::uint8_t *lamp_setup_pointer = nullptr;
		const std::uint8_t *interior_type = nullptr;
		// Selects a stage of the wipers, like the keys of the game.
		const std::uint8_t *set_wipers = nullptr;
		// The variable for the option of the rain sensor.
		const std::uint8_t *rain_sensor = nullptr;
		// Shows the lights of the player on the dashboard after they were switched.
		const std::uint8_t *refresh_lights = nullptr;
		// Loads the model for the glow of a light and assigns it to the light.
		const std::uint8_t *load_flare = nullptr;
		const std::uint8_t *assign_flare = nullptr;
		// Creates a light like the ones of the lamps on a vehicle, without a visible glow. It is used together with the function
		// table of these lights, the list of their owners, and the function that releases an object without users.
		const std::uint8_t *create_light = nullptr;
		const std::uint8_t *vehicle_light_type = nullptr;
		const std::uint8_t *object_owners = nullptr;
		const std::uint8_t *release_object = nullptr;
		// Attaches an object to another one, so that it moves with it.
		const std::uint8_t *set_parent = nullptr;
		// Assigns the texture with the shape of a beam and counts its users.
		const std::uint8_t *assign_mask = nullptr;
		// The list of everything that takes part in the traffic, and its end. The function tables are only used to recognize the
		// vehicles of the traffic and those of the players.
		const std::uint8_t *road_users = nullptr;
		const std::uint8_t *road_users_end = nullptr;
		const std::uint8_t *traffic_vehicle_type = nullptr;
		const std::uint8_t *player_vehicle_type = nullptr;
		// The variable for the automatic high beam of the game.
		std::uint8_t *automatic_high_beam = nullptr;
		// Returns whether objects of the map with this type and these options have no collision.
		const std::uint8_t *has_no_collision = nullptr;
		// The function of the physics that searches for what a ray hits.
		const std::uint8_t *cast_ray = nullptr;
		// The jump behind the check for the convoy mode when the key for the map is pressed.
		const std::uint8_t *map_key_jump = nullptr;
		// The sound system of the game, a handle of its sound library.
		const std::uint8_t *sound_system_pointer = nullptr;
		// The variable for the density of the traffic, and the traffic itself.
		std::uint8_t *traffic_variable = nullptr;
		const std::uint8_t *traffic_pointer = nullptr;
		// Changes the highest number of vehicles and removes those that are too many.
		const std::uint8_t *set_traffic_limit = nullptr;
		// The random events at the roads.
		const std::uint8_t *road_events_pointer = nullptr;
		// Changes what an object of the physics collides with.
		const std::uint8_t *set_collision_group = nullptr;
		// The function table of the items of the map that contain a row of models, such as road blocks. It is
		// only used to recognize these objects.
		const std::uint8_t *models_item_type = nullptr;
		// The function tables of the items of the map with buildings and crossings, and of their traffic lights and
		// gates. They are only used to recognize these objects as well.
		const std::uint8_t *prefab_item_type = nullptr;
		const std::uint8_t *gate_type = nullptr;
		// Null if the gates that do not belong to a building were not found.
		const std::uint8_t *gate_item_type = nullptr;
		// Opens a screen of the game and pauses it, like driving into a workshop.
		const std::uint8_t *open_screen = nullptr;
		// The names of the screens that a workshop opens, one for each type of vehicle.
		const std::uint8_t *workshop_screens = nullptr;
		const std::uint8_t *empty_text = nullptr;
		// All screens of the game, and the function that returns whether one of them can be opened.
		const std::uint8_t *screens_pointer = nullptr;
		const std::uint8_t *is_screen_unlocked = nullptr;
		// Shows only the jobs of a city in a list of jobs, like a click on the city on its map.
		const std::uint8_t *select_job_city = nullptr;
		// Finds a control of a screen by its number, and changes the text of an input field.
		const std::uint8_t *find_control = nullptr;
		const std::uint8_t *set_control_text = nullptr;
		// The functions for the events of the world map and of its screen, and the one that calculates the position in the
		// world for a position on the screen.
		const std::uint8_t *map_event = nullptr;
		const std::uint8_t *map_screen_event = nullptr;
		const std::uint8_t *map_position = nullptr;
		// Creates a job of a company for its freight market, and calculates its jobs of the cargo market.
		const std::uint8_t *generate_job = nullptr;
		const std::uint8_t *calculate_market = nullptr;
		// The limits for the skills of the player.
		const std::uint8_t *is_cargo_allowed = nullptr;
		const std::uint8_t *longest_distance = nullptr;
		// Returns the city of a company.
		const std::uint8_t *find_city = nullptr;
		// The positions of companies and bus stops can be read.
		bool item_positions = false;
		// Returns the company that a job of the cargo market leads to.
		const std::uint8_t *find_company = nullptr;
		// The events of the economy, for example when a job expires.
		const std::uint8_t *add_event = nullptr;
		const std::uint8_t *remove_events = nullptr;
		// Creates a line or a trip of a bus stop.
		const std::uint8_t *generate_line = nullptr;
		const std::uint8_t *stop_name = nullptr;
		// Returns how many stops a line can have for a level of the skill.
		const std::uint8_t *stop_limit = nullptr;
		// Creates the job for a car at one of the places, and removes the events of a place.
		const std::uint8_t *generate_car_job = nullptr;
		const std::uint8_t *remove_place_events = nullptr;
		const std::uint8_t *courier_rating = nullptr;
		// Finds the part of a vehicle with the given type, and the type of the data of a car.
		const std::uint8_t *find_vehicle_part = nullptr;
		const std::uint8_t *car_data_type = nullptr;
	};

	// The texts that describe the parts of a truck.
	enum class part_text
	{
		chassis,
		cabin,
		power,
		torque,
		// The engine speeds with the highest torque.
		torque_range,
		transmission,
		count
	};

	constexpr std::size_t max_text_length = 160;

	// The texts contain keys like @@hp@@ that have to be replaced with find_text.
	struct part_texts
	{
		char texts[static_cast<int>(part_text::count)][max_text_length]{};
	};

	enum class vehicle_part
	{
		truck_engine,
		truck_transmission,
		truck_cabin,
		truck_chassis,
		truck_wheels,
		trailer_body,
		trailer_chassis,
		trailer_wheels,
		cargo,
		count
	};

	// Both are repaired separately. The game's workshop removes wear only by
	// replacing the part.
	enum class damage_type
	{
		wear,
		damage
	};

	// Fractions from 0 to 1, indexed by vehicle_part. The cargo is not included.
	struct damage_state
	{
		bool truck_available = false;
		unsigned int trailer_count = 0;
		// The highest values of all connected trailers.
		float wear[static_cast<int>(vehicle_part::cargo)]{};
		float damage[static_cast<int>(vehicle_part::cargo)]{};
	};

	struct state
	{
		std::uint32_t economy_minutes = 0;
		std::uint32_t environment_minutes = 0;
		std::uint32_t current_weather = 0;
		std::uint32_t target_weather = 0;
		bool skybox_available = false;
		std::uint64_t skybox_index = 0;
		std::uint64_t skybox_count = 0;
	};

	// The amounts are in liters, or in kWh for electric trucks.
	struct fuel_state
	{
		float amount = 0;
		float capacity = 0;
		bool electric = false;
		// Only used to recognize that the vehicle was changed.
		const void *vehicle = nullptr;
	};

	// A steering wheel, joystick or another game controller.
	struct input_device
	{
		// The object of the game that reads the device.
		const std::uint8_t *object = nullptr;
		// The DirectInput device it uses.
		void *direct_input = nullptr;
	};

	constexpr std::size_t max_curve_points = 256;

	// The torque as a fraction of the highest one, for every 100 revolutions per minute
	// starting at 0.
	struct torque_curve
	{
		int count = 0;
		float points[max_curve_points]{};
	};

	// The values the game calculates with. Every truck has its own copy of them, which the
	// game creates from the definition of the engine.
	struct engine_values
	{
		// In Nm.
		float torque = 0;
		// Some engines have a second torque for certain gears, otherwise it is 0.
		float second_torque = 0;
		// In kW, the highest value of both curves.
		float power = 0;
		// In revolutions per minute.
		float speed_limit = 0;
		// The throttle that keeps the engine idling, without and with additional load.
		float idle_throttle = 0;
		float loaded_idle_throttle = 0;
		torque_curve curve;
		torque_curve second_curve;
	};

	struct gearbox_values
	{
		// The data of the gearbox, which all vehicles with the same gearbox share, and its
		// type. They are only used to recognize it.
		std::uint8_t *data = nullptr;
		const std::uint8_t *type = nullptr;
		// The ratio of the differential in the shared data. The automatic gearbox uses it.
		float shared_ratio = 0;
		// The copy of the vehicle that the game calculates the driving force with.
		float own_ratio = 0;
	};

	// A number in data that all vehicles with the same part share, or in a surface. The type is only used to recognize
	// the data, because the game can remove it.
	struct shared_number
	{
		std::uint8_t *data = nullptr;
		const std::uint8_t *type = nullptr;
		float *value = nullptr;
	};

	// The pressure of a turbocharger rises as many times faster as this volume is larger than the one of the engine
	// in liters, but never slower than 1 and never faster than 5 times.
	constexpr float turbo_volume = 12.0f;
	constexpr float highest_turbo_speed = 5.0f;

	struct response_values
	{
		// The volume of the engine. The game only uses it for the pressure of the turbocharger and to decide when the
		// engine stalls with a manual clutch.
		shared_number volume;
		// In seconds.
		shared_number shift_time;
		bool turbocharged = false;
		// Electric engines and torque converters use fixed times.
		bool shift_time_used = false;
	};

	constexpr int max_tires = 128;

	// The grip of the tires of a vehicle, each one only once.
	struct tire_values
	{
		int count = 0;
		std::array<shared_number, max_tires> grips;
	};

	// What the game multiplies for the wheels of the truck, as an average of all wheels.
	struct grip_values
	{
		// The static friction.
		float surface = 0;
		float tire = 0;
		// 1 on a dry road.
		float wetness = 0;
		// The name of the surface like road_snow, or empty if the wheels are on different ones.
		std::array<char, 24> name{};
	};

	constexpr int max_suspension_wheels = 20;

	// The part of the suspension of a wheel that the plugin changes, in meters. The wheel moves between the top and the bottom.
	struct suspension_wheel
	{
		float top = 0;
		float bottom = 0;
		// From the position of the standing vehicle up to the top.
		float upper_travel = 0;
		// From the bottom to the top.
		float travel = 0;
		float damping = 0;

		bool operator==(const suspension_wheel &other) const
		{
			return top == other.top && bottom == other.bottom && upper_travel == other.upper_travel
				&& travel == other.travel && damping == other.damping;
		}
	};

	struct suspension_values
	{
		struct wheel
		{
			suspension_wheel numbers;
			// Negative values are on the left and at the front.
			float side = 0;
			float position = 0;
			bool front = false;
			// The axle is lifted or moves at the moment.
			bool lifted = false;
		};

		// The truck, bus, car or trailer in the world.
		const std::uint8_t *vehicle = nullptr;
		// These three are only used to recognize the vehicle.
		const std::uint8_t *type = nullptr;
		const std::uint8_t *chassis = nullptr;
		const std::uint8_t *springs = nullptr;
		int count = 0;
		std::array<wheel, max_suspension_wheels> wheels;
	};

	constexpr std::size_t max_input_devices = 32;

	constexpr int any = -1;

	struct code_section
	{
		const std::uint8_t *begin = nullptr;
		std::size_t size = 0;
	};

	// The name has to be shorter than 8 characters.
	inline bool find_section(const HMODULE module, const char *const name, code_section &section)
	{
		const auto *const base = reinterpret_cast<const std::uint8_t *>(module);
		const auto *const dos_header = reinterpret_cast<const IMAGE_DOS_HEADER *>(base);
		if (!base || dos_header->e_magic != IMAGE_DOS_SIGNATURE)
		{
			return false;
		}
		const auto *const nt_headers = reinterpret_cast<const IMAGE_NT_HEADERS64 *>(base + dos_header->e_lfanew);
		if (nt_headers->Signature != IMAGE_NT_SIGNATURE)
		{
			return false;
		}
		const IMAGE_SECTION_HEADER *header = IMAGE_FIRST_SECTION(nt_headers);
		for (WORD index = 0; index < nt_headers->FileHeader.NumberOfSections; ++index, ++header)
		{
			if (std::strncmp(reinterpret_cast<const char *>(header->Name), name, sizeof(header->Name)) == 0)
			{
				section.begin = base + header->VirtualAddress;
				section.size = header->Misc.VirtualSize;
				return true;
			}
		}
		return false;
	}

	inline bool find_code_section(const HMODULE module, code_section &section)
	{
		return find_section(module, ".text", section);
	}

	using byte_counts = std::array<std::uint32_t, 256>;

	// How often each byte occurs. A part of the section is enough for this.
	inline byte_counts count_bytes(const code_section &section)
	{
		constexpr std::size_t distance = 16;
		byte_counts result{};
		for (std::size_t offset = 0; offset < section.size; offset += distance)
		{
			++result[section.begin[offset]];
		}
		return result;
	}

	// Returns the match only if the pattern occurs exactly once.
	template <std::size_t length>
	const std::uint8_t *find_unique(const code_section &section, const int (&pattern)[length])
	{
		if (section.size < length)
		{
			return nullptr;
		}
		// Searches for the rarest byte of the pattern. With a common one, such as the first byte of many instructions, all searches
		// together delay the start of the game by several seconds.
		static const byte_counts counts = count_bytes(section);
		std::size_t rarest = 0;
		for (std::size_t index = 1; index < length; ++index)
		{
			if (pattern[index] != any && (pattern[rarest] == any || counts[pattern[index]] < counts[pattern[rarest]]))
			{
				rarest = index;
			}
		}
		const std::uint8_t *match = nullptr;
		const std::uint8_t *position = section.begin + rarest;
		const std::uint8_t *const end = position + section.size - length + 1;
		while (position < end)
		{
			position = static_cast<const std::uint8_t *>(
				std::memchr(position, pattern[rarest], static_cast<std::size_t>(end - position)));
			if (!position)
			{
				break;
			}
			const std::uint8_t *const start = position - rarest;
			std::size_t index = 0;
			while (index < length && (pattern[index] == any || start[index] == pattern[index]))
			{
				++index;
			}
			if (index == length)
			{
				if (match)
				{
					return nullptr;
				}
				match = start;
			}
			++position;
		}
		return match;
	}

	// Resolves a 32-bit relative operand that ends its instruction.
	inline const std::uint8_t *resolve_relative(const std::uint8_t *const operand)
	{
		std::int32_t offset = 0;
		std::memcpy(&offset, operand, sizeof(offset));
		return operand + sizeof(offset) + offset;
	}

	inline bool find_addresses(const HMODULE module, addresses &result)
	{
		static constexpr int weather_pattern[] = {
			0x41, 0xB0, 0x01, 0x48, 0x8B, 0x0D, any, any, any, any,
			0x48, 0x8B, 0x89, 0x98, 0x09, 0x00, 0x00, 0xE8, any, any, any, any,
			0x48, 0x8B, 0x7C, 0x24, 0x58};
		static constexpr int skybox_pattern[] = {
			0x48, 0x8B, 0x0D, any, any, any, any, 0x8B, 0xD0,
			0x48, 0x8B, 0x89, 0x98, 0x09, 0x00, 0x00, 0xE8, any, any, any, any,
			0x48, 0x8B, 0x5C, 0x24, 0x40, 0xB8, 0xFE, 0xFF, 0xFF, 0xFF};
		static constexpr int time_pattern[] = {
			0x45, 0x32, 0xC9, 0x48, 0x8B, 0x0D, any, any, any, any,
			0x48, 0x85, 0xC9, 0x74, 0x12, 0x41, 0xB8, 0x03, 0x00, 0x00, 0x00,
			0xC6, 0x44, 0x24, 0x20, 0x01, 0x8B, 0xD5, 0xE8, any, any, any, any};

		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const weather = find_unique(section, weather_pattern);
		const std::uint8_t *const skybox = find_unique(section, skybox_pattern);
		const std::uint8_t *const time = find_unique(section, time_pattern);
		if (!weather || !skybox || !time)
		{
			return false;
		}

		addresses found;
		found.game_pointer = resolve_relative(weather + 6);
		found.set_weather = resolve_relative(weather + 18);
		found.set_skybox = resolve_relative(skybox + 17);
		found.economy_pointer = resolve_relative(time + 6);
		if (found.game_pointer != resolve_relative(skybox + 3))
		{
			return false;
		}
		result = found;
		return true;
	}

	// Finds the function that updates the sky. The patterns contain every offset that is
	// used to access the clock and the time of the sky. Requires the addresses found by
	// find_addresses.
	inline bool find_clock_address(const HMODULE module, addresses &result)
	{
		// The game advances its clock, but not in the photo mode.
		static constexpr int update_pattern[] = {
			0x40, 0x55, 0x56, 0x48, 0x81, 0xEC, 0xA8, 0x00, 0x00, 0x00, 0x48, 0x8B, 0x35, any, any, any, any,
			0x48, 0x8B, 0xE9, 0x80, 0xBE, 0xF4, 0x08, 0x00, 0x00, 0x00, 0x0F, 0x85};
		// Subtracts a full minute from the seconds and passes the time on to the sky,
		// unless the sky is held.
		static constexpr int sky_pattern[] = {
			0xF3, 0x0F, 0x10, 0x85, 0xA0, 0x01, 0x00, 0x00, 0xF3, 0x0F, 0x5C, 0x05, any, any, any, any,
			0xF3, 0x0F, 0x11, 0x85, 0xA0, 0x01, 0x00, 0x00, 0x48, 0x8B, 0x05, any, any, any, any,
			0x48, 0x89, 0x9C, 0x24, 0xC0, 0x00, 0x00, 0x00, 0x4C, 0x8B, 0x88, 0x98, 0x09, 0x00, 0x00,
			0x45, 0x39, 0xB1, 0x14, 0x47, 0x00, 0x00, 0x75, 0x23, 0x8B, 0x8D, 0x9C, 0x01, 0x00, 0x00,
			0xE8, any, any, any, any, 0x49, 0x8B, 0xC9, 0xF3, 0x41, 0x0F, 0x11, 0xB9, 0x84, 0x3E, 0x00, 0x00,
			0x41, 0x89, 0x81, 0x80, 0x3E, 0x00, 0x00, 0xE8, any, any, any, any};

		code_section section;
		if (!result.game_pointer || !find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const update = find_unique(section, update_pattern);
		const std::uint8_t *const sky = find_unique(section, sky_pattern);
		// Both belong to the same function.
		if (!update || !sky || sky != update + 0x1A4 || resolve_relative(update + 13) != result.game_pointer
			|| resolve_relative(sky + 27) != result.game_pointer)
		{
			return false;
		}
		result.show_sky = resolve_relative(sky + 86);
		return true;
	}

	// The patterns contain every offset that is used to access the fuel.
	inline bool find_fuel_address(const HMODULE module, addresses &result)
	{
		static constexpr int write_pattern[] = {
			0x48, 0x8B, 0x83, 0xB0, 0x31, 0x00, 0x00, 0x48, 0x85, 0xC0, 0x74, 0x45,
			0x48, 0x8B, 0x40, 0x18, 0x0F, 0x57, 0xC0, 0x0F, 0x2F, 0xC8,
			0x48, 0x8B, 0x80, 0xF8, 0x01, 0x00, 0x00, 0x72, 0x16};
		static constexpr int read_pattern[] = {
			0x48, 0x8B, 0x99, 0xF8, 0x01, 0x00, 0x00, 0x0F, 0x57, 0xC0, 0x0F, 0x29, 0x74, 0x24, 0x20,
			0xF3, 0x0F, 0x10, 0x8B, 0x90, 0x01, 0x00, 0x00, 0x0F, 0x2F, 0xC8,
			0xF3, 0x0F, 0x10, 0xB3, 0xC0, 0x01, 0x00, 0x00,
			0xF3, 0x0F, 0x58, 0xB1, 0x58, 0x11, 0x00, 0x00, 0x77, 0x10};
		static constexpr int electric_pattern[] = {
			0x48, 0x3B, 0xC8, 0x75, 0x10, 0xC7, 0x83, 0x98, 0x01, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00};

		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const write = find_unique(section, write_pattern);
		if (!write || !find_unique(section, read_pattern) || !find_unique(section, electric_pattern))
		{
			return false;
		}
		// The function that contains the pattern starts by getting the game object.
		const std::uint8_t *const call = write - 0x60;
		if (call < section.begin || *call != 0xE8)
		{
			return false;
		}
		result.get_game = resolve_relative(call + 1);
		return true;
	}

	// Checks the offsets that are used to access the money. Requires the addresses found
	// by find_addresses.
	inline bool is_money_supported(const HMODULE module, const addresses &source)
	{
		// Compares the balance of the bank with an amount and gets the bank again.
		static constexpr int pattern[] = {
			0x48, 0x8B, 0x43, 0x10, 0x48, 0x2B, 0x78, 0x10, 0x4C, 0x8B, 0x93, 0x88, 0x01, 0x00, 0x00,
			0x41, 0xB1, 0x01, 0x48, 0x8B, 0x4B, 0x10, 0x48, 0x85, 0xFF};
		static constexpr std::uint8_t economy_code[] = {0x48, 0x8B, 0x1D};
		code_section section;
		if (!source.economy_pointer || !find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const match = find_unique(section, pattern);
		// The same function gets the economy shortly before.
		const std::uint8_t *const economy = match ? match - 0xA8 : nullptr;
		return economy && economy >= section.begin && std::memcmp(economy, economy_code, sizeof(economy_code)) == 0
			&& resolve_relative(economy + 3) == source.economy_pointer;
	}

	// The patterns contain every offset that is used to access damage. The offsets of
	// the individual truck parts follow from the order in which the truck function
	// clears them. Requires the addresses found by find_addresses.
	inline bool find_repair_addresses(const HMODULE module, addresses &result)
	{
		static constexpr int truck_pattern[] = {
			0x48, 0x83, 0xEC, 0x28, 0x45, 0x33, 0xDB, 0x0F, 0x57, 0xC9,
			0x4C, 0x89, 0x99, 0xA0, 0x01, 0x00, 0x00, 0x4C, 0x8B, 0xD1,
			0x4C, 0x89, 0x99, 0xA8, 0x01, 0x00, 0x00, 0x4C, 0x89, 0x99, 0xB0, 0x01, 0x00, 0x00,
			0x4C, 0x89, 0x99, 0x98, 0x00, 0x00, 0x00, 0xE8, any, any, any, any,
			0x49, 0x8B, 0xCA, 0xE8, any, any, any, any};
		static constexpr int trailer_pattern[] = {
			0x48, 0x83, 0xEC, 0x28, 0x45, 0x33, 0xDB, 0x0F, 0x57, 0xC9,
			0x4C, 0x89, 0x99, 0xC4, 0x01, 0x00, 0x00, 0x4C, 0x8B, 0xD1,
			0x4C, 0x89, 0x99, 0x98, 0x00, 0x00, 0x00, 0xE8, any, any, any, any,
			0x49, 0x8B, 0xCA, 0xE8, any, any, any, any};
		// The beginning of the functions that set the damage and the wear of all wheels.
		static constexpr std::uint8_t wheel_damage_code[] = {
			0x4C, 0x8B, 0x81, 0xA8, 0x00, 0x00, 0x00, 0x4C, 0x8B, 0xC9, 0x48, 0x8B, 0x81, 0xB0, 0x00, 0x00, 0x00};
		static constexpr std::uint8_t wheel_wear_code[] = {
			0x4C, 0x8B, 0x81, 0xD0, 0x00, 0x00, 0x00, 0x4C, 0x8B, 0xC9, 0x48, 0x8B, 0x81, 0xD8, 0x00, 0x00, 0x00};
		// Clears the damage of the cargo in all connected trailers.
		static constexpr int connected_pattern[] = {
			0x48, 0x8B, 0x05, any, any, any, any, 0x48, 0x8B, 0x88, 0xB0, 0x31, 0x00, 0x00,
			0x48, 0x8B, 0x81, 0xC8, 0x00, 0x00, 0x00, 0x48, 0x85, 0xC0, 0x74, 0x49,
			0x48, 0x8B, 0x80, 0xF8, 0x01, 0x00, 0x00};
		// Reads the damage of the cargo of the current job.
		static constexpr int cargo_pattern[] = {
			0x48, 0x8B, 0x49, 0x18, 0x39, 0x81, 0x98, 0x00, 0x00, 0x00, 0x75, 0x64,
			0x48, 0x8B, 0x89, 0xA0, 0x00, 0x00, 0x00, 0x48, 0x85, 0xC9, 0x74, 0x58,
			0x8B, 0x41, 0x08, 0xC1, 0xE8, 0x1F, 0x84, 0xC0, 0x74, 0x4E, 0x48, 0x8B, 0x41, 0x48};
		static constexpr int cargo_loop_pattern[] = {
			0xF3, 0x0F, 0x58, 0x88, 0xB0, 0x01, 0x00, 0x00, 0x48, 0x8B, 0x80, 0xB8, 0x01, 0x00, 0x00,
			0xFF, 0xC1, 0x48, 0x85, 0xC0, 0x75, 0xEA, 0x85, 0xC9, 0x74, 0x15, 0x0F, 0x57, 0xC0};

		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const truck = find_unique(section, truck_pattern);
		const std::uint8_t *const trailer = find_unique(section, trailer_pattern);
		const std::uint8_t *const connected = find_unique(section, connected_pattern);
		const std::uint8_t *const cargo = find_unique(section, cargo_pattern);
		const std::uint8_t *const cargo_loop = find_unique(section, cargo_loop_pattern);
		if (!truck || !trailer || !connected || !cargo || cargo_loop != cargo + 0x44
			|| !result.game_pointer || resolve_relative(connected + 3) != result.game_pointer)
		{
			return false;
		}
		const std::uint8_t *const set_wheel_damage = resolve_relative(truck + 42);
		const std::uint8_t *const set_wheel_wear = resolve_relative(truck + 50);
		if (set_wheel_damage != resolve_relative(trailer + 28) || set_wheel_wear != resolve_relative(trailer + 36)
			|| std::memcmp(set_wheel_damage, wheel_damage_code, sizeof(wheel_damage_code)) != 0
			|| std::memcmp(set_wheel_wear, wheel_wear_code, sizeof(wheel_wear_code)) != 0)
		{
			return false;
		}
		result.repair_truck = truck;
		result.repair_trailer = trailer;
		result.set_wheel_damage = set_wheel_damage;
		result.set_wheel_wear = set_wheel_wear;
		return true;
	}

	// Checks where the game reads the factors for new damage and wear. The patterns contain the first
	// factor of every group, so a factor that was added or removed is noticed. Requires the addresses
	// found by find_addresses.
	inline bool are_damage_factors_supported(const HMODULE module, const addresses &source)
	{
		// The truck is damaged.
		static constexpr int truck_damage_pattern[] = {
			0x48, 0x8B, 0x05, any, any, any, any, 0x4C, 0x8B, 0xD1, 0x41, 0x8B, 0x50, 0x48,
			0x48, 0x8B, 0x80, 0xE8, 0x04, 0x00, 0x00, 0xF3, 0x0F, 0x10, 0x15, any, any, any, any,
			0x0F, 0x57, 0xC9, 0x0F, 0x29, 0x34, 0x24, 0x0F, 0x57, 0xF6, 0xF3, 0x48, 0x0F, 0x2A, 0xF2,
			0xF3, 0x41, 0x0F, 0x58, 0x70, 0x4C, 0xF3, 0x0F, 0x59, 0x35, any, any, any, any,
			0xF3, 0x0F, 0x58, 0xF2, 0x0F, 0x86, any, any, any, any, 0x0F, 0x28, 0xC4,
			0xF3, 0x0F, 0x59, 0x40, 0x34};
		// The truck has driven.
		static constexpr int truck_wear_pattern[] = {
			0x48, 0x8B, 0x05, any, any, any, any, 0x0F, 0x28, 0xD1, 0xF3, 0x0F, 0x10, 0x05, any, any, any, any,
			0x48, 0x8B, 0xE9, 0x0F, 0x29, 0x74, 0x24, 0x60, 0x0F, 0x28, 0xF1, 0x8B, 0x56, 0x48,
			0x0F, 0x57, 0xC9, 0x48, 0x8B, 0x80, 0xE8, 0x04, 0x00, 0x00, 0x44, 0x0F, 0x29, 0x44, 0x24, 0x40,
			0xF3, 0x48, 0x0F, 0x2A, 0xE2, 0xF3, 0x0F, 0x59, 0x50, 0x78};
		// The trailer is damaged.
		static constexpr int trailer_damage_pattern[] = {
			0x48, 0x8B, 0x15, any, any, any, any, 0x0F, 0x28, 0xC1, 0xF3, 0x0F, 0x10, 0x15, any, any, any, any,
			0x0F, 0x28, 0xE1, 0x0F, 0x57, 0xC9, 0x4C, 0x8B, 0xD1, 0x44, 0x8B, 0x40, 0x48,
			0x48, 0x8B, 0x92, 0xE8, 0x04, 0x00, 0x00, 0xF3, 0x49, 0x0F, 0x2A, 0xE8,
			0xF3, 0x0F, 0x59, 0x42, 0x54};
		// The trailer was pulled.
		static constexpr int trailer_wear_pattern[] = {
			0x48, 0x8B, 0x05, any, any, any, any, 0x0F, 0x28, 0xC1, 0xF3, 0x0F, 0x10, 0x1D, any, any, any, any,
			0x0F, 0x57, 0xD2, 0x0F, 0x29, 0x74, 0x24, 0x60, 0x4C, 0x8B, 0xF9, 0x8B, 0x55, 0x48,
			0x0F, 0x28, 0xF1, 0x48, 0x8B, 0x80, 0xE8, 0x04, 0x00, 0x00, 0x0F, 0x29, 0x7C, 0x24, 0x50,
			0xF3, 0x48, 0x0F, 0x2A, 0xE2, 0xF3, 0x0F, 0x59, 0x80, 0x98, 0x00, 0x00, 0x00};
		// The cargo is damaged.
		static constexpr int cargo_damage_pattern[] = {
			0x48, 0x8B, 0x05, any, any, any, any, 0xF3, 0x0F, 0x58, 0xC0, 0x48, 0x8B, 0x88, 0xE8, 0x04, 0x00, 0x00,
			0xF3, 0x0F, 0x58, 0xC2, 0xF3, 0x0F, 0x59, 0x71, 0x6C, 0xF3, 0x0F, 0x59, 0xF0,
			0xF3, 0x0F, 0x58, 0xB3, 0xB0, 0x01, 0x00, 0x00};

		code_section section;
		if (!source.game_pointer || !find_code_section(module, section))
		{
			return false;
		}
		for (const std::uint8_t *const code : {find_unique(section, truck_damage_pattern),
			find_unique(section, truck_wear_pattern), find_unique(section, trailer_damage_pattern),
			find_unique(section, trailer_wear_pattern), find_unique(section, cargo_damage_pattern)})
		{
			if (!code || resolve_relative(code + 3) != source.game_pointer)
			{
				return false;
			}
		}
		return true;
	}

	// The patterns are from the function that shows the details of a truck and from the one
	// that translates a text. They contain every offset that is used to access the names of
	// the parts. Requires the addresses found by find_repair_addresses.
	inline bool find_part_addresses(const HMODULE module, addresses &result)
	{
		// Gets the data, the cabin, the chassis, the interior, the engine and the transmission.
		static constexpr int parts_pattern[] = {
			0x48, 0x8B, 0x53, 0x38, 0xE8, any, any, any, any,
			0x48, 0x8B, 0x53, 0x38, 0x48, 0x8D, 0x0D, any, any, any, any, 0x4C, 0x8B, 0xF0, 0xE8, any, any, any, any,
			0x48, 0x8B, 0x53, 0x38, 0x48, 0x8D, 0x0D, any, any, any, any, 0x4C, 0x8B, 0xF8, 0xE8, any, any, any, any,
			0x48, 0x8B, 0x53, 0x38, 0x48, 0x8D, 0x0D, any, any, any, any, 0x4C, 0x8B, 0xE0, 0xE8, any, any, any, any,
			0x48, 0x8B, 0x53, 0x38, 0x48, 0x8D, 0x0D, any, any, any, any, 0x4C, 0x8B, 0xE8, 0xE8, any, any, any, any,
			0x48, 0x8B, 0x53, 0x38, 0x48, 0x8D, 0x0D, any, any, any, any, 0x48, 0x8B, 0xF0, 0xE8, any, any, any, any,
			0x48, 0x8B, 0xCF, 0x48, 0x89, 0x44, 0x24, 0x40};
		// Shows the chassis and the name of the cabin.
		static constexpr int name_pattern[] = {
			0x48, 0x8D, 0x05, any, any, any, any, 0x33, 0xD2, 0x49, 0x8B, 0xCC, 0x48, 0x89, 0x85, 0x88, 0x04, 0x00, 0x00,
			0xE8, any, any, any, any, 0x4C, 0x8B, 0xC0, 0x48, 0x8D, 0x95, 0x88, 0x04, 0x00, 0x00, 0x48, 0x8B, 0xCF,
			0xE8, any, any, any, any, 0x48, 0x8D, 0x05, any, any, any, any, 0x48, 0x8B, 0xCF, 0x4D, 0x8D, 0x47, 0x18};
		// Returns one of the additional texts of a part.
		static constexpr int detail_pattern[] = {
			0x40, 0x53, 0x48, 0x83, 0xEC, 0x60, 0x48, 0x8B, 0xDA, 0x48, 0x3B, 0x51, 0x60, 0x73, 0x23,
			0x48, 0x83, 0xC1, 0x50, 0x48, 0x3B, 0x51, 0x10, 0x0F, 0x83, 0xF1, 0x00, 0x00, 0x00,
			0x48, 0x8B, 0x41, 0x08, 0x48, 0x83, 0xC0, 0x08, 0x48, 0xC1, 0xE3, 0x05, 0x48, 0x03, 0xC3};
		// Hashes a key and searches for it.
		static constexpr int key_pattern[] = {
			0x48, 0x8B, 0x35, any, any, any, any, 0x48, 0x85, 0xF6, 0x74, 0x7B, 0x49, 0x8B, 0x0C, 0x24,
			0x48, 0xC7, 0xC2, 0xFF, 0xFF, 0xFF, 0xFF, 0x66, 0x90, 0x48, 0xFF, 0xC2, 0x80, 0x3C, 0x11, 0x00, 0x75, 0xF7,
			0xE8, any, any, any, any, 0x48, 0x8B, 0x5E, 0x20, 0x33, 0xFF};
		static constexpr int search_pattern[] = {
			0x48, 0x85, 0xDB, 0x74, 0x45, 0x4C, 0x8B, 0x7E, 0x18, 0x0F, 0x1F, 0x00, 0x4C, 0x8B, 0xF3,
			0x48, 0x8D, 0x94, 0x24, 0x98, 0x00, 0x00, 0x00, 0x48, 0x03, 0xDF};
		static constexpr int text_pattern[] = {
			0x48, 0x8D, 0x4E, 0x60, 0x4C, 0x8B, 0xC0, 0x48, 0x3B, 0x41, 0x10, 0x73, 0x17, 0x49, 0xC1, 0xE0, 0x05,
			0x49, 0x8B, 0xD5, 0x4C, 0x03, 0x41, 0x08, 0x49, 0x8B, 0xC8, 0xE8, any, any, any, any, 0xB3, 0x01, 0xEB, 0xA6};

		code_section section;
		if (!result.repair_truck || !find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const parts = find_unique(section, parts_pattern);
		const std::uint8_t *const name = find_unique(section, name_pattern);
		const std::uint8_t *const detail = find_unique(section, detail_pattern);
		const std::uint8_t *const key = find_unique(section, key_pattern);
		const std::uint8_t *const search = find_unique(section, search_pattern);
		const std::uint8_t *const text = find_unique(section, text_pattern);
		if (!parts || name != parts + 0x124 || !detail || resolve_relative(name + 20) != detail
			|| !key || search != key + 0x3D || text != key + 0xBF)
		{
			return false;
		}
		const std::uint8_t *const find_part = resolve_relative(parts + 5);
		static constexpr int calls[] = {24, 43, 62, 81, 100};
		for (const int call : calls)
		{
			if (resolve_relative(parts + call) != find_part)
			{
				return false;
			}
		}
		result.find_part = find_part;
		result.cabin_type = resolve_relative(parts + 16);
		result.chassis_type = resolve_relative(parts + 35);
		result.engine_type = resolve_relative(parts + 73);
		result.transmission_type = resolve_relative(parts + 92);
		result.texts_pointer = resolve_relative(key + 3);
		result.hash_key = resolve_relative(key + 35);
		return true;
	}

	// Checks every offset that is used to access the values of the engine. Requires the
	// addresses found by find_repair_addresses.
	inline bool is_engine_supported(const HMODULE module, const addresses &source)
	{
		// Returns the power of the engine of a truck.
		static constexpr int power_pattern[] = {
			0x48, 0x8B, 0x41, 0x08, 0x48, 0x85, 0xC0, 0x74, 0x1E, 0x48, 0x8B, 0x80, 0x50, 0x01, 0x00, 0x00,
			0x48, 0x85, 0xC0, 0x74, 0x12, 0x48, 0x8B, 0x88, 0xA8, 0x03, 0x00, 0x00, 0x48, 0x85, 0xC9, 0x74, 0x06,
			0xF3, 0x0F, 0x10, 0x41, 0x1C, 0xC3};
		// Selects one of the two torques and its curve.
		static constexpr int torque_pattern[] = {
			0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0xB9, 0xA8, 0x03, 0x00, 0x00,
			0x48, 0x8B, 0xD9, 0xE8, any, any, any, any, 0x84, 0xC0, 0x74, 0x14, 0xF3, 0x0F, 0x10, 0x5F, 0x14,
			0x0F, 0x57, 0xC0, 0x0F, 0x2F, 0xD8, 0x76, 0x07, 0xB8, 0x48, 0x00, 0x00, 0x00, 0xEB, 0x0A,
			0xF3, 0x0F, 0x10, 0x5F, 0x10, 0xB8, 0x20, 0x00, 0x00, 0x00};
		// Calculates the torque at the idle speed.
		static constexpr int data_pattern[] = {
			0x48, 0x83, 0xEC, 0x38, 0x4C, 0x8B, 0x81, 0xA8, 0x03, 0x00, 0x00, 0x48, 0x8B, 0x81, 0x68, 0x03, 0x00, 0x00,
			0xF3, 0x41, 0x0F, 0x10, 0x58, 0x10, 0x49, 0x8D, 0x50, 0x20, 0xF3, 0x0F, 0x10, 0x90, 0x30, 0x02, 0x00, 0x00};
		// Selects the throttle that keeps the engine idling.
		static constexpr int throttle_pattern[] = {
			0x48, 0x8B, 0x41, 0x10, 0x83, 0xB8, 0xB0, 0x14, 0x00, 0x00, 0x00, 0x75, 0x0A,
			0xF3, 0x0F, 0x10, 0x91, 0x00, 0x03, 0x00, 0x00, 0xEB, 0x08, 0xF3, 0x0F, 0x10, 0x91, 0x04, 0x03, 0x00, 0x00};
		// Calculates the power from the curves up to the highest engine speed.
		static constexpr int limit_pattern[] = {
			0xF3, 0x0F, 0x10, 0x93, 0x34, 0x02, 0x00, 0x00, 0x49, 0x8D, 0x4F, 0x48, 0xE8, any, any, any, any,
			0xF3, 0x0F, 0x10, 0x93, 0x34, 0x02, 0x00, 0x00, 0x48, 0x8B, 0xCE};
		static constexpr std::uint8_t curve_code[] = {
			0x48, 0x83, 0xEC, 0x18, 0x4C, 0x8B, 0x49, 0x10, 0x33, 0xD2, 0x0F, 0x29, 0x34, 0x24,
			0x0F, 0x28, 0xE2, 0x0F, 0x28, 0xF1, 0x4C, 0x8B, 0xC1};

		code_section section;
		if (!source.repair_truck || !find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const limit = find_unique(section, limit_pattern);
		return limit && std::memcmp(resolve_relative(limit + 13), curve_code, sizeof(curve_code)) == 0
			&& find_unique(section, power_pattern) && find_unique(section, torque_pattern)
			&& find_unique(section, data_pattern) && find_unique(section, throttle_pattern);
	}

	// Checks every offset that is used to access the climates and their temperatures.
	inline bool is_snow_supported(const HMODULE module)
	{
		// Copies the temperature, the rain and the snow of a sky profile.
		static constexpr int temperature_pattern[] = {
			0x48, 0x8D, 0x8A, 0x90, 0x03, 0x00, 0x00, 0xF3, 0x0F, 0x10, 0x04, 0x98,
			0xF3, 0x0F, 0x11, 0x87, 0xB8, 0x00, 0x00, 0x00, 0x48, 0x3B, 0x59, 0x10, 0x0F, 0x83, any, any, any, any,
			0x48, 0x8B, 0x41, 0x08, 0x48, 0x8D, 0x8A, 0x48, 0x05, 0x00, 0x00, 0xF3, 0x0F, 0x10, 0x14, 0x98,
			0xF3, 0x0F, 0x11, 0x97, 0xBC, 0x00, 0x00, 0x00};
		static constexpr int rain_pattern[] = {
			0x48, 0x8D, 0x8A, 0x70, 0x05, 0x00, 0x00, 0xF3, 0x0F, 0x10, 0x04, 0x98,
			0xF3, 0x0F, 0x11, 0x87, 0xC0, 0x00, 0x00, 0x00};
		static constexpr int snow_pattern[] = {
			0x48, 0x8D, 0x8A, 0xE8, 0x05, 0x00, 0x00, 0x8B, 0x04, 0x98, 0xF3, 0x48, 0x0F, 0x2A, 0xC0,
			0xF3, 0x0F, 0x11, 0x87, 0xE8, 0x00, 0x00, 0x00, 0x48, 0x3B, 0x59, 0x10, 0x0F, 0x83, any, any, any, any,
			0x48, 0x8B, 0x41, 0x08, 0x48, 0x8D, 0x8A, 0x10, 0x06, 0x00, 0x00, 0xF3, 0x0F, 0x10, 0x04, 0x98,
			0xF3, 0x0F, 0x11, 0x87, 0xD0, 0x00, 0x00, 0x00};
		// Removes the snow if the temperature is above 0 degrees, otherwise the rain.
		static constexpr int choice_pattern[] = {
			0x0F, 0x2F, 0xD1, 0xF3, 0x0F, 0x10, 0x04, 0x98, 0xF3, 0x0F, 0x11, 0x87, 0xE4, 0x00, 0x00, 0x00,
			0x77, 0x09, 0x48, 0x89, 0xAF, 0xC0, 0x00, 0x00, 0x00, 0xEB, 0x06, 0x89, 0xAF, 0xD0, 0x00, 0x00, 0x00};
		// Selects the profiles of the weather from the current climate.
		static constexpr int climate_pattern[] = {
			0x85, 0xC9, 0x44, 0x89, 0x4C, 0x24, 0x30, 0xBA, 0x20, 0x01, 0x00, 0x00, 0x49, 0x89, 0x00,
			0xBF, 0xD0, 0x00, 0x00, 0x00, 0x0F, 0x45, 0xFA, 0xF3, 0x0F, 0x11, 0x44, 0x24, 0x28,
			0x49, 0x03, 0xBC, 0x24, 0xB8, 0x2A, 0x00, 0x00, 0x49, 0x8D, 0x94, 0x24, 0x58, 0x3F, 0x00, 0x00};
		static constexpr int next_climate_pattern[] = {
			0x49, 0x8D, 0x9C, 0x24, 0xC0, 0x2A, 0x00, 0x00, 0x44, 0x0F, 0x2F, 0x05, any, any, any, any,
			0x48, 0x8B, 0x03, 0x0F, 0x82};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const temperature = find_unique(section, temperature_pattern);
		const std::uint8_t *const rain = find_unique(section, rain_pattern);
		const std::uint8_t *const snow = find_unique(section, snow_pattern);
		const std::uint8_t *const choice = find_unique(section, choice_pattern);
		// All of them belong to the same function.
		return temperature && rain == temperature + 0x44 && snow == temperature + 0xCF && choice == temperature + 0x194
			&& find_unique(section, climate_pattern) && find_unique(section, next_climate_pattern);
	}

	// Checks every offset that is used to access the distances of the vegetation. Requires the
	// addresses found by find_addresses.
	inline bool is_vegetation_supported(const HMODULE module, const addresses &source)
	{
		// Passes the start and the length of the ranges for trees, grass and one more type to the
		// graphics card.
		static constexpr int range_pattern[] = {
			0x48, 0x8B, 0x05, any, any, any, any, 0x41, 0x0F, 0x28, 0x73, 0xE8, 0x41, 0x0F, 0x28, 0x7B, 0xD8,
			0x45, 0x0F, 0x28, 0x43, 0xC8, 0x45, 0x0F, 0x28, 0x4B, 0xB8, 0x45, 0x0F, 0x28, 0x53, 0xA8,
			0x45, 0x0F, 0x28, 0x5B, 0x98, 0x45, 0x0F, 0x28, 0x63, 0x88, 0x45, 0x0F, 0x28, 0xAB, 0x78, 0xFF, 0xFF, 0xFF,
			0x44, 0x0F, 0x28, 0x7C, 0x24, 0x70, 0xF3, 0x45, 0x0F, 0x11, 0x76, 0x34,
			0x45, 0x0F, 0x28, 0xB3, 0x68, 0xFF, 0xFF, 0xFF, 0xF3, 0x41, 0x0F, 0x11, 0x46, 0x38,
			0x48, 0x8B, 0x40, 0x70, 0xF2, 0x0F, 0x10, 0x80, 0x30, 0x01, 0x00, 0x00, 0xF2, 0x41, 0x0F, 0x11, 0x46, 0x1C,
			0x8B, 0x88, 0x38, 0x01, 0x00, 0x00, 0x41, 0x89, 0x4E, 0x24, 0xF3, 0x0F, 0x10, 0x88, 0x3C, 0x01, 0x00, 0x00,
			0xF3, 0x0F, 0x10, 0x90, 0x40, 0x01, 0x00, 0x00, 0xF3, 0x0F, 0x10, 0x80, 0x44, 0x01, 0x00, 0x00,
			0xF3, 0x0F, 0x5C, 0x88, 0x30, 0x01, 0x00, 0x00, 0xF3, 0x0F, 0x5C, 0x90, 0x34, 0x01, 0x00, 0x00};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const range = find_unique(section, range_pattern);
		return range && resolve_relative(range + 3) == source.game_pointer;
	}

	// Checks the offsets that are used to find the inside of the cabin with its mirrors and
	// displays.
	inline bool is_cabin_supported(const code_section &section, const addresses &source)
	{
		// Checks that the player and the cabin exist.
		static constexpr int player_pattern[] = {
			0x48, 0x8B, 0x1D, any, any, any, any, 0x48, 0x8B, 0xFA, 0x48, 0x85, 0xDB, 0x74, 0x43, 0x48,
			0x8B, 0x9B, 0xB0, 0x31, 0x00, 0x00, 0x48, 0x85, 0xDB, 0x74, 0x37, 0x8B, 0x43, 0x08, 0xC1, 0xE8,
			0x1F, 0x84, 0xC0, 0x74, 0x2D, 0x48, 0x83, 0x7B, 0x20, 0x00, 0x74, 0x26};
		const std::uint8_t *const player = find_unique(section, player_pattern);
		return player && resolve_relative(player + 3) == source.game_pointer;
	}

	// Checks the offsets that are used to find the objects of a window.
	inline bool are_children_supported(const code_section &section)
	{
		// Searches the objects of a window.
		static constexpr int children_pattern[] = {
			0x48, 0x8B, 0x59, 0x70, 0x48, 0x8B, 0xF2, 0x48, 0x8B, 0x41, 0x78, 0x48, 0x8B, 0xF9, 0x4C, 0x8D,
			0x04, 0xC3, 0x49, 0x3B, 0xD8, 0x74, 0x52, 0x66, 0x66, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00,
			0x00, 0x48, 0x8B, 0x03, 0x8B, 0x50, 0x14, 0x48, 0x3B, 0xD6, 0x75, 0x0D, 0x8B, 0x48, 0x64, 0xC1,
			0xE9, 0x03, 0xF6, 0xD1, 0xF6, 0xC1, 0x01, 0x75, 0x32, 0x8B, 0x48, 0x60, 0xC1, 0xE9, 0x07, 0xF6,
			0xC1, 0x01, 0x74, 0x10};
		return find_unique(section, children_pattern) != nullptr;
	}

	// Checks every offset that is used to access the field of view of the mirrors. Requires the
	// addresses found by find_addresses.
	inline bool are_mirrors_supported(const HMODULE module, const addresses &source)
	{
		// Returns the field of view of a mirror.
		static constexpr int lookup_pattern[] = {
			0x48, 0x83, 0xEC, 0x48, 0x48, 0x8B, 0x49, 0x70, 0x48, 0x83, 0xC1, 0x38, 0x48, 0x3B, 0x51, 0x10,
			0x73, 0x0E, 0x48, 0x8B, 0x41, 0x08, 0xF3, 0x0F, 0x10, 0x04, 0x90, 0x48, 0x83, 0xC4, 0x48, 0xC3};
		// Copies it to a new mirror if the vehicle does not define its own one.
		static constexpr int fov_pattern[] = {
			0x77, 0x0B, 0x49, 0x8B, 0xD4, 0x48, 0x8B, 0xCB, 0xE8, any, any, any, any, 0x4C, 0x8D, 0x45,
			0x40, 0xF3, 0x41, 0x0F, 0x11, 0x47, 0x20};
		// Copies the size and the extension of the field of view to the mirror.
		static constexpr int mirror_pattern[] = {
			0x41, 0x89, 0x87, 0x18, 0x05, 0x00, 0x00, 0x48, 0x8B, 0x8B, 0xA0, 0x00, 0x00, 0x00, 0x48, 0x85,
			0xC9, 0x74, 0x0E, 0x48, 0x83, 0xC1, 0x10, 0x49, 0x8B, 0xD4, 0xE8, any, any, any, any, 0xEB,
			0x07, 0x48, 0x8D, 0x05, any, any, any, any, 0xF2, 0x0F, 0x10, 0x00, 0xF2, 0x41, 0x0F, 0x11,
			0x87, 0x00, 0x05, 0x00, 0x00, 0x48, 0x8B, 0x8B, 0xA0, 0x00, 0x00, 0x00, 0x48, 0x85, 0xC9, 0x74,
			0x0E, 0x48, 0x83, 0xC1, 0x38, 0x49, 0x8B, 0xD4, 0xE8, any, any, any, any, 0xEB, 0x07, 0x48,
			0x8D, 0x05, any, any, any, any, 0x0F, 0x10, 0x00, 0x49, 0x8B, 0x07, 0xB2, 0x01, 0x49, 0x8B,
			0xCF, 0x41, 0x0F, 0x11, 0x87, 0x08, 0x05, 0x00, 0x00, 0xFF, 0x50, 0x70, 0x49, 0x8D, 0x8E, 0xA8,
			0x13, 0x00, 0x00};
		// Calculates the projection of a mirror for each picture.
		static constexpr int projection_pattern[] = {
			0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x70, 0x0F,
			0xB6, 0x41, 0x2C, 0x48, 0x8D, 0x51, 0x3C, 0xF3, 0x0F, 0x5E, 0xCA, 0x48, 0x8B, 0xD9, 0x88, 0x44,
			0x24, 0x20, 0xF3, 0x0F, 0x10, 0x51, 0x20, 0x48, 0x83, 0xC1, 0x38, 0x0F, 0x28, 0xD9, 0xE8, any,
			any, any, any};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const fov = find_unique(section, fov_pattern);
		// The last two belong to the same function.
		return is_cabin_supported(section, source) && find_unique(section, lookup_pattern)
			&& find_unique(section, projection_pattern) && fov && find_unique(section, mirror_pattern) == fov + 0x92;
	}

	// Checks every offset that is used to access the headlights. Requires the addresses found by
	// find_addresses.
	inline bool are_headlights_supported(const HMODULE module, const addresses &source)
	{
		// Checks that the player knows the data of the installed headlights.
		static constexpr int data_pattern[] = {
			0x48, 0x8B, 0x81, 0x50, 0x1E, 0x00, 0x00, 0x48, 0x8B, 0xF1, 0x48, 0x85, 0xC0, 0x74, 0x0E, 0x8B,
			0x40, 0x08, 0xC1, 0xE8, 0x1F, 0x84, 0xC0, 0x74, 0x04, 0x32, 0xC0, 0xEB, 0x02, 0xB0, 0x01, 0x48,
			0x89, 0x5C, 0x24, 0x60, 0x48, 0x89, 0x6C, 0x24, 0x68};
		// Selects the beam that is used at the moment.
		static constexpr int beam_pattern[] = {
			0x45, 0x84, 0xFF, 0x74, 0x07, 0xBF, 0xC8, 0x04, 0x00, 0x00, 0xEB, 0x3E, 0xBF, 0x58, 0x03, 0x00,
			0x00, 0xEB, 0x37, 0x45, 0x84, 0xFF, 0x74, 0x07, 0xBF, 0x10, 0x04, 0x00, 0x00, 0xEB, 0x2B, 0x85,
			0xFF, 0x74, 0x07, 0xBF, 0xA0, 0x02, 0x00, 0x00, 0xEB, 0x20, 0x39, 0x74, 0x24, 0x40, 0x75, 0x15,
			0x41, 0x38, 0xB6, 0x80, 0x05, 0x00, 0x00, 0x0F, 0x85, any, any, any, any, 0xF3, 0x0F, 0x10,
			0x35, any, any, any, any, 0xBF, 0xE8, 0x01, 0x00, 0x00};
		// Copies its three colors to the light.
		static constexpr int color_pattern[] = {
			0xF2, 0x42, 0x0F, 0x10, 0x44, 0x37, 0x18, 0xF2, 0x0F, 0x11, 0x43, 0x24, 0x42, 0x8B, 0x4C, 0x37,
			0x20, 0x89, 0x4B, 0x2C, 0x85, 0xC0, 0x74, 0x09, 0x49, 0x8D, 0x46, 0x24, 0x48, 0x03, 0xC7, 0xEB,
			0x07, 0x48, 0x8D, 0x05, any, any, any, any, 0xF2, 0x0F, 0x10, 0x00, 0x41, 0xBF, 0xFF, 0x3F,
			0x00, 0x00, 0xF2, 0x0F, 0x11, 0x43, 0x30, 0x8B, 0x40, 0x08, 0x89, 0x43, 0x38, 0xF2, 0x42, 0x0F,
			0x10, 0x44, 0x37, 0x30, 0xF2, 0x0F, 0x11, 0x43, 0x3C, 0x42, 0x8B, 0x44, 0x37, 0x38, 0x89, 0x43,
			0x44};
		// Copies its range and its angle.
		static constexpr int range_pattern[] = {
			0x42, 0x8B, 0x44, 0x37, 0x3C, 0x48, 0x8D, 0x4D, 0xEC, 0xF3, 0x0F, 0x10, 0x3D, any, any, any,
			any, 0x0F, 0x28, 0xC6, 0x89, 0x43, 0x48, 0xF3, 0x42, 0x0F, 0x59, 0x44, 0x37, 0x40, 0xF3, 0x0F,
			0x11, 0x43, 0x4C, 0xF3, 0x42, 0x0F, 0x10, 0x4C, 0x37, 0x44, 0xF3, 0x0F, 0x59, 0xCF, 0xF3, 0x0F,
			0x11, 0x4B, 0x50};
		// Adds the direction of the left lamp to the one of the beam.
		static constexpr int left_pattern[] = {
			0xF3, 0x41, 0x0F, 0x10, 0x9E, 0xD0, 0x01, 0x00, 0x00, 0xF3, 0x42, 0x0F, 0x10, 0x54, 0x37, 0x04,
			0xF3, 0x42, 0x0F, 0x10, 0x44, 0x37, 0x08, 0xF3, 0x42, 0x0F, 0x58, 0x1C, 0x37, 0xF3, 0x41, 0x0F,
			0x58, 0x96, 0xD4, 0x01, 0x00, 0x00, 0xF3, 0x41, 0x0F, 0x58, 0x86, 0xD8, 0x01, 0x00, 0x00};
		// The same for the right lamp.
		static constexpr int right_pattern[] = {
			0xF3, 0x42, 0x0F, 0x10, 0x54, 0x37, 0x0C, 0xF3, 0x42, 0x0F, 0x10, 0x44, 0x37, 0x14, 0xF3, 0x41,
			0x0F, 0x58, 0x96, 0xDC, 0x01, 0x00, 0x00, 0xF3, 0x41, 0x0F, 0x58, 0x86, 0xE4, 0x01, 0x00, 0x00};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const beam = find_unique(section, beam_pattern);
		// The last five belong to the same function.
		return is_cabin_supported(section, source) && find_unique(section, data_pattern) && beam
			&& find_unique(section, color_pattern) == beam + 0x7D && find_unique(section, range_pattern) == beam + 0xF0
			&& find_unique(section, left_pattern) == beam + 0x28E && find_unique(section, right_pattern) == beam + 0x31F;
	}

	// Checks every offset that is used to access the ambient lighting. Requires the addresses found
	// by find_addresses.
	inline bool are_ambient_lights_supported(const HMODULE module, const addresses &source)
	{
		// Reads the accessories inside the cabin and the vehicle to which it belongs.
		static constexpr int inside_pattern[] = {
			0x48, 0x8B, 0x81, 0xC0, 0x12, 0x00, 0x00, 0x48, 0x8B, 0xF1, 0x48, 0x8B, 0xB9, 0xB8, 0x12, 0x00,
			0x00, 0x48, 0x8B, 0x99, 0x18, 0x01, 0x00, 0x00, 0x48, 0x8D, 0x2C, 0x40, 0x48, 0xC1, 0xE5, 0x04,
			0x48, 0x03, 0xA9, 0xB8, 0x12, 0x00, 0x00};
		// Reads the accessories of the vehicle that are visible from outside.
		static constexpr int outside_pattern[] = {
			0x48, 0x8B, 0x83, 0xA0, 0x07, 0x00, 0x00, 0x48, 0x8B, 0x8B, 0x98, 0x07, 0x00, 0x00, 0x48, 0x8D,
			0x14, 0x40, 0x48, 0xC1, 0xE2, 0x04, 0x48, 0x03, 0x93, 0x98, 0x07, 0x00, 0x00};
		// Reads the lights of an accessory.
		static constexpr int lights_pattern[] = {
			0x49, 0x8B, 0x55, 0x10, 0x48, 0x8B, 0x82, 0x20, 0x03, 0x00, 0x00, 0x48, 0x8B, 0x8A, 0x28, 0x03,
			0x00, 0x00, 0x4C, 0x8B, 0xF0, 0x4C, 0x8D, 0x3C, 0xC8};
		// Multiplies the colors of a light by its brightness.
		static constexpr int color_pattern[] = {
			0x0F, 0x28, 0xCF, 0xE8, any, any, any, any, 0x48, 0x8D, 0x8B, 0x24, 0x01, 0x00, 0x00, 0x0F,
			0x28, 0xCF, 0xE8, any, any, any, any, 0x48, 0x8D, 0x8B, 0x30, 0x01, 0x00, 0x00, 0x0F, 0x28,
			0xCF, 0xE8, any, any, any, any};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const inside = find_unique(section, inside_pattern);
		// The first two belong to the same function.
		return is_cabin_supported(section, source) && inside && find_unique(section, outside_pattern) == inside + 0x4A
			&& find_unique(section, lights_pattern) && find_unique(section, color_pattern);
	}

	// Finds the functions for the flares and checks every offset that is used to access the beacons. Requires
	// are_ambient_lights_supported.
	inline bool find_beacon_addresses(const HMODULE module, addresses &result)
	{
		// Reads the small accessories that are mounted on other ones.
		static constexpr int mounted_pattern[] = {
			0x48, 0x8B, 0x87, 0xC8, 0x07, 0x00, 0x00, 0x48, 0x8D, 0x14, 0x40, 0x48, 0x8B, 0x87, 0xC0, 0x07,
			0x00, 0x00, 0x4C, 0x8B, 0xE8, 0x4C, 0x8D, 0x24, 0xD0};
		// Reads their lights.
		static constexpr int lights_pattern[] = {
			0x49, 0x8B, 0x55, 0x08, 0x48, 0x8B, 0x82, 0x20, 0x03, 0x00, 0x00, 0x48, 0x8B, 0x8A, 0x28, 0x03,
			0x00, 0x00, 0x4C, 0x8B, 0xF0, 0x4C, 0x8D, 0x3C, 0xC8};
		// Compares the purpose of a light with the lights of the vehicle that are switched on.
		static constexpr int purpose_pattern[] = {
			0x8B, 0x91, 0x30, 0x02, 0x00, 0x00, 0x48, 0x8B, 0x81, 0x38, 0x02, 0x00, 0x00, 0x81, 0xFA, 0x00,
			0x00, 0x01, 0x00, 0x75, 0x15, 0x48, 0x85, 0xC0, 0x74, 0x19, 0x8B, 0x10, 0x0F, 0xBA, 0xE2, 0x0F,
			0x72, 0x2B, 0xF7, 0xC2, 0x00, 0x40, 0x00, 0x00, 0xEB, 0x07, 0x48, 0x85, 0xC0, 0x74, 0x04, 0x85,
			0x10, 0x75, 0x1D};
		// Reads the path of the flare when a light is created.
		static constexpr int path_pattern[] = {
			0x48, 0x8D, 0x91, 0xE0, 0x00, 0x00, 0x00, 0x45, 0x33, 0xE4, 0x48, 0x8B, 0x02, 0x4D, 0x8B, 0xF9,
			0x49, 0x8B, 0xE8, 0x0F, 0xB6, 0x08, 0x84, 0xC9};
		// Loads the flare and assigns it to the light.
		static constexpr int flare_pattern[] = {
			0x48, 0x8D, 0x4C, 0x24, 0x50, 0xE8, any, any, any, any, 0x48, 0x8D, 0x8F, 0xF8, 0x00, 0x00,
			0x00, 0x48, 0x8D, 0x54, 0x24, 0x50, 0xE8, any, any, any, any};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const mounted = find_unique(section, mounted_pattern);
		const std::uint8_t *const path = find_unique(section, path_pattern);
		const std::uint8_t *const flare = find_unique(section, flare_pattern);
		if (!mounted || find_unique(section, lights_pattern) != mounted + 0x25 || !find_unique(section, purpose_pattern)
			|| !path || flare != path + 0xBC)
		{
			return false;
		}
		result.load_flare = resolve_relative(flare + 6);
		result.assign_flare = resolve_relative(flare + 0x17);
		return true;
	}

	// Finds the functions for own lights on the vehicle and checks every offset that is used to access them. Requires
	// are_headlights_supported and are_ambient_lights_supported.
	inline bool find_cornering_light_addresses(const HMODULE module, addresses &result)
	{
		// Creates a light for a lamp of a vehicle.
		static constexpr int create_pattern[] = {
			0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9, 0x48, 0x8D, 0x0D, any, any, any, any,
			0xE8, any, any, any, any, 0x4C, 0x8B, 0xD8, 0x48, 0x85, 0xC0, 0x75, 0x06, 0x48, 0x83, 0xC4,
			0x20, 0x5B, 0xC3, 0x48, 0x8B, 0xD3, 0x49, 0x8B, 0xCB, 0xE8, any, any, any, any, 0x48, 0x8D,
			0x05, any, any, any, any, 0x49, 0x89, 0x03, 0x33, 0xC0, 0x41, 0x89, 0x83, 0x30, 0x02, 0x00,
			0x00, 0x49, 0x89, 0x83, 0x38, 0x02, 0x00, 0x00};
		// Copies one. The copy has the same owner.
		static constexpr int copy_pattern[] = {
			0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x8B,
			0x41, 0x08, 0x48, 0x8B, 0xF9, 0x25, 0x00, 0x00, 0x00, 0x06, 0x48, 0x8D, 0x35, any, any, any,
			any, 0x48, 0xC1, 0xE8, 0x19, 0x48, 0x8D, 0x0D, any, any, any, any, 0x48, 0x8B, 0x34, 0xC6,
			0xE8, any, any, any, any, 0x48, 0x8B, 0xD8, 0x48, 0x85, 0xC0, 0x74, 0x65, 0x48, 0x8B, 0xD6,
			0x48, 0x8B, 0xC8, 0xE8, any, any, any, any, 0x33, 0xC0, 0x4C, 0x8D, 0x1D, any, any, any,
			any, 0x4C, 0x89, 0x1B, 0x48, 0x8B, 0xD3, 0x48, 0x8B, 0xCF, 0x89, 0x83, 0x30, 0x02, 0x00, 0x00,
			0x48, 0x89, 0x83, 0x38, 0x02, 0x00, 0x00};
		// Returns whether a light is switched on. A light without a purpose only depends on its own switch.
		static constexpr int switch_pattern[] = {
			0x8B, 0x91, 0x30, 0x02, 0x00, 0x00, 0x48, 0x8B, 0x81, 0x38, 0x02, 0x00, 0x00, 0x81, 0xFA, 0x00,
			0x00, 0x01, 0x00, 0x75, 0x15, 0x48, 0x85, 0xC0, 0x74, 0x19, 0x8B, 0x10, 0x0F, 0xBA, 0xE2, 0x0F,
			0x72, 0x2B, 0xF7, 0xC2, 0x00, 0x40, 0x00, 0x00, 0xEB, 0x07, 0x48, 0x85, 0xC0, 0x74, 0x04, 0x85,
			0x10, 0x75, 0x1D, 0x80, 0xB9, 0x98, 0x01, 0x00, 0x00, 0x00, 0x75, 0x14, 0x48, 0x8B, 0x81, 0x18,
			0x02, 0x00, 0x00, 0x48, 0x85, 0xC0, 0x74, 0x05, 0x80, 0x38, 0x00, 0x75, 0x03, 0x32, 0xC0, 0xC3,
			0xB0, 0x01, 0xC3};
		// Fades the light towards this state for each picture.
		static constexpr int fade_pattern[] = {
			0xF3, 0x0F, 0x10, 0xAB, 0x28, 0x02, 0x00, 0x00, 0x0F, 0x2E, 0xE9, 0x74, 0x74, 0xF3, 0x0F, 0x10,
			0x83, 0x04, 0x01, 0x00, 0x00};
		// Adds it to the lights of the world while it is visible, and releases the previous object at this place.
		static constexpr int register_pattern[] = {
			0x40, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x0F, 0x57, 0xC0, 0x48, 0x8B, 0xF9, 0x0F, 0x2F, 0x81, 0x68,
			0x01, 0x00, 0x00, 0x0F, 0x83, any, any, any, any, 0x0F, 0x2E, 0x81, 0x28, 0x02, 0x00, 0x00,
			0x0F, 0x84, any, any, any, any, 0x80, 0xB9, 0x10, 0x02, 0x00, 0x00, 0x00};
		static constexpr int release_pattern[] = {
			0x4C, 0x8B, 0x7C, 0x24, 0x20, 0x4C, 0x8B, 0x74, 0x24, 0x28, 0xC6, 0x06, 0x00, 0x48, 0x8B, 0x74,
			0x24, 0x50, 0x48, 0x85, 0xDB, 0x74, 0x17, 0xF0, 0x0F, 0xC1, 0x6B, 0x08, 0xFF, 0xCD, 0xF7, 0xC5,
			0xFF, 0xFF, 0xFF, 0x01, 0x75, 0x08, 0x48, 0x8B, 0xCB, 0xE8, any, any, any, any};
		// Read the values of the light for each picture: the distances from which it fades out, the size of the lit area,
		// the type, the mask, and the angle with the range.
		static constexpr int distance_pattern[] = {
			0xF3, 0x0F, 0x59, 0xB3, 0x84, 0x01, 0x00, 0x00, 0xE8, any, any, any, any, 0x0F, 0x10, 0x4D,
			0xC8, 0x48, 0x8D, 0x56, 0x24, 0xF3, 0x0F, 0x10, 0xA3, 0x88, 0x01, 0x00, 0x00};
		static constexpr int area_pattern[] = {
			0xF3, 0x0F, 0x10, 0x83, 0xA8, 0x01, 0x00, 0x00, 0x4C, 0x8D, 0x45, 0xB8, 0x0F, 0x28, 0xD0, 0x48,
			0x8D, 0x55, 0xC8};
		static constexpr int type_pattern[] = {
			0x83, 0xBB, 0x10, 0x01, 0x00, 0x00, 0x00, 0x0F, 0xBF, 0x44, 0x24, 0x4E, 0x44, 0x0F, 0xBF, 0x4C,
			0x24, 0x4C};
		static constexpr int mask_pattern[] = {
			0x0F, 0xB7, 0x83, 0x3C, 0x01, 0x00, 0x00, 0xB9, 0xFF, 0x3F, 0x00, 0x00, 0x66, 0x23, 0xC1, 0x66,
			0x3B, 0xC1};
		static constexpr int angle_pattern[] = {
			0xF3, 0x0F, 0x10, 0x83, 0x78, 0x01, 0x00, 0x00, 0xF3, 0x0F, 0x59, 0x05, any, any, any, any,
			0xC7, 0x44, 0x24, 0x50, 0x00, 0x00, 0x00, 0x00, 0xF3, 0x0F, 0x10, 0xB3, 0x68, 0x01, 0x00, 0x00};
		// Loads the mask of a light.
		static constexpr int assign_pattern[] = {
			0x0F, 0xB7, 0x54, 0x24, 0x60, 0x48, 0x8D, 0x8B, 0x3C, 0x01, 0x00, 0x00, 0xE8, any, any, any,
			any};
		// Attaches an object to another one.
		static constexpr int parent_pattern[] = {
			0x48, 0x83, 0xEC, 0x28, 0x4C, 0x8B, 0xC1, 0x4C, 0x8B, 0xCA, 0x48, 0x8B, 0x49, 0x40, 0x48, 0x3B,
			0xCA, 0x75, 0x29, 0x33, 0xD2, 0x41, 0x89, 0x50, 0x58, 0x49, 0x8B, 0x40, 0x48, 0x48, 0x85, 0xC0};
		// Copies the mask of the low beam to its light, then the place of the lamps and the distance between them.
		static constexpr int beam_mask_pattern[] = {
			0x42, 0x0F, 0xB7, 0x44, 0x37, 0x4C, 0x66, 0x41, 0x23, 0xC7, 0x66, 0x41, 0x3B, 0xC7, 0x74, 0x12,
			0x42, 0x0F, 0xB7, 0x54, 0x37, 0x4C, 0x48, 0x8D, 0x8B, 0x98, 0x00, 0x00, 0x00, 0xE8, any, any,
			any, any};
		static constexpr int front_pattern[] = {
			0xF3, 0x0F, 0x11, 0x73, 0x44, 0xF3, 0x41, 0x0F, 0x10, 0x8E, 0xC0, 0x01, 0x00, 0x00};
		static constexpr int position_pattern[] = {
			0xF3, 0x41, 0x0F, 0x10, 0x9E, 0xC4, 0x01, 0x00, 0x00, 0x48, 0x8D, 0x4D, 0xEE, 0xF3, 0x41, 0x0F,
			0x10, 0x8E, 0xC8, 0x01, 0x00, 0x00, 0xF3, 0x0F, 0x11, 0x5D, 0xE4, 0xF3, 0x0F, 0x11, 0x45, 0xE0};
		static constexpr int space_pattern[] = {
			0xF3, 0x45, 0x0F, 0x10, 0x96, 0xCC, 0x01, 0x00, 0x00};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const create = find_unique(section, create_pattern);
		const std::uint8_t *const copy = find_unique(section, copy_pattern);
		const std::uint8_t *const is_on = find_unique(section, switch_pattern);
		const std::uint8_t *const fade = find_unique(section, fade_pattern);
		const std::uint8_t *const added = find_unique(section, register_pattern);
		const std::uint8_t *const release = find_unique(section, release_pattern);
		const std::uint8_t *const assign = find_unique(section, assign_pattern);
		const std::uint8_t *const parent = find_unique(section, parent_pattern);
		const std::uint8_t *const beam_mask = find_unique(section, beam_mask_pattern);
		const std::uint8_t *const distance = find_unique(section, distance_pattern);
		if (!create || !copy || !is_on || !fade || !added || release != added + 0x119 || !assign || !parent || !beam_mask || !distance
			|| find_unique(section, area_pattern) != distance + 0xBC || find_unique(section, type_pattern) != distance + 0x24C
			|| find_unique(section, mask_pattern) != distance + 0x2D7 || find_unique(section, angle_pattern) != distance + 0x7B4
			|| find_unique(section, front_pattern) != beam_mask + 0x78 || find_unique(section, position_pattern) != beam_mask + 0x8B
			|| find_unique(section, space_pattern) != beam_mask + 0x160)
		{
			return false;
		}
		const std::uint8_t *const type = resolve_relative(create + 0x31);
		const std::uint8_t *const assign_mask = resolve_relative(assign + 0x0D);
		const auto function_at = [type](const std::size_t offset)
		{
			const std::uint8_t *function = nullptr;
			std::memcpy(&function, type + offset, sizeof(function));
			return function;
		};
		// The functions for removing, copying and updating a light are called through its table.
		if (resolve_relative(copy + 0x4D) != type || resolve_relative(beam_mask + 0x1E) != assign_mask
			|| function_at(0x10) != copy || function_at(0x88) != fade - 0xEA
			|| function_at(0xE0) != is_on)
		{
			return false;
		}
		result.create_light = create;
		result.vehicle_light_type = type;
		result.object_owners = resolve_relative(copy + 0x1D);
		result.release_object = resolve_relative(release + 0x2A);
		result.set_parent = parent;
		result.assign_mask = assign_mask;
		return true;
	}

	// Finds the other vehicles and checks the offsets of the beams that are replaced by the matrix high beam. Requires the
	// addresses found by find_cornering_light_addresses and find_texture_addresses.
	inline bool find_matrix_light_addresses(const HMODULE module, addresses &result)
	{
		// Searches for the road user that is next to a place.
		static constexpr int list_pattern[] = {
			0x48, 0x8B, 0x1D, any, any, any, any, 0x4C, 0x8D, 0x3D, any, any, any, any, 0x45, 0x33,
			0xE4, 0x0F, 0x29, 0x70, 0xC8, 0xF3, 0x0F, 0x10, 0x35, any, any, any, any, 0x4C, 0x8B, 0xF1,
			0x41, 0x8B, 0xEC, 0x49, 0x3B, 0xDF, 0x0F, 0x84};
		// Ignores it without a size.
		static constexpr int size_pattern[] = {
			0xF3, 0x0F, 0x10, 0x46, 0x54, 0x0F, 0x2F, 0x46, 0x48, 0x0F, 0x82, any, any, any, any, 0xF3,
			0x0F, 0x10, 0x46, 0x58, 0x0F, 0x2F, 0x46, 0x4C, 0x0F, 0x82, any, any, any, any, 0xF3, 0x0F,
			0x10, 0x46, 0x5C, 0x0F, 0x2F, 0x46, 0x50};
		// Calculates the place relative to it, with its position and its rotation.
		static constexpr int place_pattern[] = {
			0x41, 0x0F, 0x10, 0x06, 0x48, 0x8D, 0x56, 0x28, 0x48, 0x8D, 0x4C, 0x24, 0x20, 0x0F, 0x11, 0x44,
			0x24, 0x20, 0xE8, any, any, any, any, 0x4C, 0x8D, 0x46, 0x38};
		// Creates a vehicle of the traffic.
		static constexpr int traffic_pattern[] = {
			0x48, 0x8D, 0x05, any, any, any, any, 0x48, 0x89, 0x43, 0x10, 0x4C, 0x8D, 0x1D, any, any,
			any, any, 0x4C, 0x89, 0x1B, 0x48, 0x8D, 0x05, any, any, any, any, 0x48, 0x89, 0xBB, 0x10,
			0x04, 0x00, 0x00};
		// Deletes the vehicle of a player.
		static constexpr int player_pattern[] = {
			0x48, 0x8D, 0x05, any, any, any, any, 0x48, 0x8B, 0xD9, 0x48, 0x89, 0x01, 0x8B, 0xFA, 0x48,
			0x8D, 0x05, any, any, any, any, 0x48, 0x89, 0x41, 0x10, 0x48, 0x8D, 0x05, any, any, any,
			any, 0x48, 0x89, 0x81, 0x80, 0x00, 0x00, 0x00, 0x48, 0x81, 0xC1, 0x68, 0x03, 0x00, 0x00};
		// Checks whether the high beam of a vehicle of the traffic is on.
		static constexpr int lights_pattern[] = {
			0x48, 0x8B, 0x86, 0x10, 0x02, 0x00, 0x00, 0x8B, 0x88, 0xC0, 0x01, 0x00, 0x00, 0xC1, 0xE9, 0x02,
			0xF6, 0xC1, 0x01, 0x0F, 0x85};
		// Switches on the high beam of the player, unless the automatic one prevents it.
		static constexpr int automatic_pattern[] = {
			0x80, 0xBB, 0x4C, 0x02, 0x00, 0x00, 0x00, 0x7D, 0x24, 0x48, 0x8D, 0x0D, any, any, any, any,
			0xE8, any, any, any, any, 0x85, 0xC0, 0x74, 0x09, 0x80, 0xBB, 0x89, 0x01, 0x00, 0x00, 0x00,
			0x74, 0x0B, 0x8B, 0x83, 0x50, 0x02, 0x00, 0x00, 0x83, 0xC8, 0x04};
		// Does the same while the driver flashes the headlights.
		static constexpr int flash_pattern[] = {
			0xF6, 0x83, 0x4D, 0x02, 0x00, 0x00, 0x08, 0x74, 0x20, 0x80, 0xBB, 0xBC, 0x01, 0x00, 0x00, 0x00,
			0x74, 0x08, 0x8B, 0x83, 0x50, 0x02, 0x00, 0x00, 0xEB, 0x02, 0x33, 0xC0, 0x48, 0x8B, 0x4B, 0x18,
			0x83, 0xC8, 0x04, 0x09, 0x81, 0xA0, 0x02, 0x00, 0x00};
		// The values of a beam: its bias and its aspect ratio, and for its second light directly in front of the vehicle the
		// mask, the range, the brightness and the place.
		static constexpr int bias_pattern[] = {
			0x42, 0x8B, 0x44, 0x37, 0x3C, 0x48, 0x8D, 0x4D, 0xEC};
		static constexpr int aspect_pattern[] = {
			0x42, 0x8B, 0x44, 0x37, 0x48, 0x89, 0x43, 0x54};
		static constexpr int near_mask_pattern[] = {
			0x49, 0x8D, 0x96, 0x90, 0x00, 0x00, 0x00, 0x48, 0x03, 0xD7, 0x49, 0x8D, 0x8C, 0x24, 0x98, 0x00,
			0x00, 0x00, 0x0F, 0xB7, 0x02};
		static constexpr int near_range_pattern[] = {
			0x42, 0x8B, 0x84, 0x37, 0x80, 0x00, 0x00, 0x00, 0x41, 0x89, 0x44, 0x24, 0x48, 0x42, 0x8B, 0x84,
			0x37, 0x84, 0x00, 0x00, 0x00};
		static constexpr int near_brightness_pattern[] = {
			0xF3, 0x42, 0x0F, 0x10, 0x44, 0x37, 0x70, 0x0F, 0x28, 0xD0, 0x0F, 0x28, 0xC8, 0xF3, 0x0F, 0x59,
			0x43, 0x2C};
		static constexpr int near_place_pattern[] = {
			0xF3, 0x42, 0x0F, 0x10, 0x74, 0x37, 0x74, 0xF3, 0x42, 0x0F, 0x10, 0x7C, 0x37, 0x78, 0xF3, 0x46,
			0x0F, 0x10, 0x44, 0x37, 0x7C};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const list = find_unique(section, list_pattern);
		const std::uint8_t *const traffic = find_unique(section, traffic_pattern);
		const std::uint8_t *const player = find_unique(section, player_pattern);
		const std::uint8_t *const automatic = find_unique(section, automatic_pattern);
		const std::uint8_t *const bias = find_unique(section, bias_pattern);
		if (!list || !traffic || !player || !automatic || !bias || find_unique(section, size_pattern) != list + 0x118
			|| find_unique(section, place_pattern) != list + 0x145 || !find_unique(section, lights_pattern)
			|| find_unique(section, flash_pattern) != automatic - 0x4B || find_unique(section, aspect_pattern) != bias + 0x33
			|| find_unique(section, near_mask_pattern) != bias + 0x27B || find_unique(section, near_range_pattern) != bias + 0x2AB
			|| find_unique(section, near_brightness_pattern) != bias + 0x2EC
			|| find_unique(section, near_place_pattern) != bias + 0x3C9)
		{
			return false;
		}
		std::uint8_t *const variable = const_cast<std::uint8_t *>(resolve_relative(automatic + 0x0C));
		if (std::strcmp(reinterpret_cast<const char *>(variable + 0x08), "g_automatic_high_beams") != 0)
		{
			return false;
		}
		result.road_users = resolve_relative(list + 0x03);
		result.road_users_end = resolve_relative(list + 0x0A);
		result.traffic_vehicle_type = resolve_relative(traffic + 0x0E);
		result.player_vehicle_type = resolve_relative(player + 0x03);
		result.automatic_high_beam = variable;
		return true;
	}

	// Finds the functions that show whether something of the map is between two places, and checks the offsets for them.
	// Requires find_addresses and find_matrix_light_addresses.
	inline bool find_sight_addresses(const HMODULE module, addresses &result)
	{
		// Creates the collision of a loaded object of the map.
		static constexpr int item_pattern[] = {
			0x41, 0xF7, 0x41, 0x38, 0x00, 0x00, 0x40, 0x02, 0x75, 0x1E, 0x41, 0x0F, 0xB6, 0x49, 0x0A, 0x41,
			0x8B, 0x51, 0x34, 0xE8, any, any, any, any, 0x84, 0xC0, 0x75, 0x0C, 0x49, 0x8B, 0x01, 0x49,
			0x8B, 0xC9, 0xFF, 0x90, 0xB8, 0x01, 0x00, 0x00};
		// Waits for its model, unless it is loaded.
		static constexpr int model_pattern[] = {
			0x48, 0x8B, 0x0D, any, any, any, any, 0x48, 0x8B, 0x91, 0x38, 0x0B, 0x00, 0x00, 0x48, 0x89,
			0x50, 0x20, 0x48, 0x8B, 0x4B, 0x48, 0x8B, 0x51, 0x18, 0x8B, 0xC2, 0xC1, 0xE8, 0x08, 0xA8, 0x01,
			0x0F, 0x85, 0xAB, 0x00, 0x00, 0x00, 0xC1, 0xEA, 0x0B, 0xF6, 0xC2, 0x01, 0x0F, 0x85, 0x95, 0x00,
			0x00, 0x00};
		// Remembers that the collision exists.
		static constexpr int done_pattern[] = {
			0x81, 0x4B, 0x18, 0x00, 0x01, 0x00, 0x00, 0x48, 0x83, 0xC4, 0x20, 0x5B};
		// Searches the tree with all objects of the map, each part with its box.
		static constexpr int root_pattern[] = {
			0x48, 0x8B, 0x93, 0x68, 0x08, 0x00, 0x00, 0x48, 0x8B, 0x12, 0x48, 0x85, 0xD2, 0x75, 0x07, 0x32,
			0xC0, 0xE9, 0xD9, 0x00, 0x00, 0x00};
		static constexpr int box_pattern[] = {
			0xF3, 0x0F, 0x10, 0x43, 0x10, 0x41, 0x0F, 0x2F, 0x46, 0x2C, 0xF3, 0x41, 0x0F, 0x10, 0x4E, 0x18,
			0x41, 0x0F, 0x10, 0x46, 0x08, 0x0F, 0x97, 0xC0, 0x0F, 0x2F, 0x4B, 0x24, 0x0F, 0x10, 0x53, 0x14};
		static constexpr int node_pattern[] = {
			0x48, 0x8B, 0x53, 0x28, 0x48, 0x85, 0xD2, 0x74, 0x0E, 0x49, 0x8B, 0xCE, 0xE8, any, any, any,
			any, 0x48, 0x8B, 0x5B, 0x30, 0xEB, 0x98, 0x4C, 0x89, 0x64, 0x24, 0x50, 0x4C, 0x8D, 0x63, 0x40,
			0x4C, 0x89, 0x6C, 0x24, 0x48, 0x44, 0x8B, 0x6B, 0x38, 0x4D, 0x85, 0xED};
		// Searches the objects that are not part of the tree.
		static constexpr int groups_pattern[] = {
			0x48, 0x3B, 0x69, 0x20, 0x0F, 0x83, any, any, any, any, 0x49, 0x8B, 0x47, 0x18, 0x48, 0x8B,
			0x0C, 0xE8, 0x48, 0x85, 0xC9, 0x0F, 0x84, any, any, any, any, 0xF6, 0x81, 0xD0, 0x00, 0x00,
			0x00, 0x01, 0x0F, 0x84, any, any, any, any, 0x48, 0x83, 0x79, 0x40, 0x00, 0x0F, 0x84, any,
			any, any, any, 0x0F, 0x10, 0x07, 0x0F, 0x10, 0x91, 0x94};
		static constexpr int members_pattern[] = {
			0x48, 0x8B, 0x59, 0x38, 0x48, 0x8B, 0x41, 0x40, 0x48, 0x8D, 0x34, 0xC3, 0x45, 0x84, 0xE4, 0x74,
			0x7C, 0x48, 0x3B, 0xDE, 0x0F, 0x84, any, any, any, any, 0x90, 0x48, 0x8B, 0x13, 0xF7, 0x42,
			0x38, 0x00, 0x00, 0x00, 0x02, 0x75, 0x58};
		// Converts a place to the one in the physics, and searches for what a moving shape hits.
		static constexpr int origin_pattern[] = {
			0xF3, 0x0F, 0x5C, 0xA1, 0x10, 0x01, 0x00, 0x00, 0x0F, 0x28, 0xDD, 0x66, 0x2B, 0x81, 0x1C, 0x01,
			0x00, 0x00, 0x98, 0x0F, 0xC6, 0xDD, 0x55, 0xF3, 0x0F, 0x5C, 0x99, 0x14, 0x01, 0x00, 0x00, 0x66,
			0x0F, 0x6E, 0xC8, 0x66, 0x0F, 0xC5, 0xC5, 0x07, 0x0F, 0x5B, 0xC9, 0x66, 0x2B, 0x81, 0x1E, 0x01,
			0x00, 0x00, 0x98, 0x0F, 0xC6, 0xED, 0xAA, 0xF3, 0x0F, 0x59, 0x0D, any, any, any, any, 0xF3,
			0x0F, 0x5C, 0xA9, 0x18, 0x01, 0x00, 0x00, 0x48, 0x8B, 0x4D, 0x7F, 0x66, 0x0F, 0x6E, 0xD0};
		static constexpr int scene_pattern[] = {
			0x49, 0x8B, 0x8B, 0x78, 0x01, 0x00, 0x00, 0xB8, 0x07, 0x06, 0x00, 0x00, 0x48, 0x89, 0x54, 0x24,
			0x40, 0x48, 0x8D, 0x55, 0xC7, 0x48, 0x89, 0x54, 0x24, 0x38, 0x48, 0x8D, 0x55, 0xAF, 0x48, 0x89,
			0x54, 0x24, 0x30, 0x48, 0x8B, 0xD3, 0x66, 0x89, 0x45, 0xAF, 0x48, 0x8B, 0x01, 0x4C, 0x89, 0x54,
			0x24, 0x28, 0xF3, 0x0F, 0x11, 0x74, 0x24, 0x20, 0xFF, 0x90, 0xF8, 0x02, 0x00, 0x00};
		// Searches for what a ray hits.
		static constexpr int ray_pattern[] = {
			0xF3, 0x0F, 0x11, 0x5C, 0x24, 0x20, 0x4C, 0x8B, 0xDC, 0x53, 0x48, 0x83, 0xEC, 0x70, 0x0F, 0xAE,
			0x9C, 0x24, 0x88, 0x00, 0x00, 0x00, 0x8B, 0x9C, 0x24, 0x88, 0x00, 0x00, 0x00, 0x4C, 0x8B, 0xD1,
			0xC7, 0x84, 0x24, 0x88, 0x00, 0x00, 0x00, 0xC0, 0x9F, 0x00, 0x00, 0x0F, 0xAE, 0x94, 0x24, 0x88,
			0x00, 0x00, 0x00, 0x0F, 0x18, 0x02, 0x41, 0x0F, 0x18, 0x00, 0xF3, 0x41, 0x0F, 0x10, 0x43, 0x20,
			0x4D, 0x8D, 0x4B, 0x20, 0x48, 0x8B, 0x84, 0x24, 0xA8, 0x00, 0x00, 0x00, 0x49, 0x89, 0x53, 0xC8,
			0x49, 0x8D, 0x53, 0xC8, 0x4D, 0x89, 0x43, 0xD0, 0x4C, 0x8B, 0x84, 0x24, 0xA0, 0x00, 0x00, 0x00,
			0x0F, 0xB7, 0x08, 0x48, 0x8B, 0x84, 0x24, 0xB8, 0x00, 0x00, 0x00, 0x49, 0xC7, 0x43, 0xC0, 0x00,
			0x00, 0x00, 0x00, 0x49, 0x89, 0x43, 0xB8, 0x48, 0x8B, 0x84, 0x24, 0xB0, 0x00, 0x00, 0x00, 0x49,
			0x89, 0x43, 0xB0, 0x48, 0x8B, 0x84, 0x24, 0xC0, 0x00, 0x00, 0x00, 0xF3, 0x0F, 0x11, 0x44, 0x24,
			0x50, 0x0F, 0x57, 0xC0, 0x66, 0x41, 0x89, 0x4B, 0x20, 0x49, 0x8B, 0xCA, 0x49, 0x89, 0x43, 0xA8,
			0xF3, 0x0F, 0x11, 0x44, 0x24, 0x68, 0xF3, 0x0F, 0x7F, 0x44, 0x24, 0x58};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const item = find_unique(section, item_pattern);
		const std::uint8_t *const box = find_unique(section, box_pattern);
		const std::uint8_t *const groups = find_unique(section, groups_pattern);
		const std::uint8_t *const origin = find_unique(section, origin_pattern);
		const std::uint8_t *const ray = find_unique(section, ray_pattern);
		if (!item || !box || !groups || !origin || !ray || !find_unique(section, model_pattern) || !find_unique(section, done_pattern)
			|| !find_unique(section, root_pattern) || find_unique(section, node_pattern) != box + 0x51
			|| find_unique(section, members_pattern) != groups + 0x82 || find_unique(section, scene_pattern) != origin + 0x148)
		{
			return false;
		}
		result.has_no_collision = resolve_relative(item + 0x14);
		result.cast_ray = ray;
		return true;
	}

	// Checks the offsets that lead to the reaction of the traffic to the high beam of the player. Requires
	// find_matrix_light_addresses.
	inline bool is_high_beam_reaction_supported(const HMODULE module)
	{
		// Asks the vehicle of the player whether its high beam is on.
		static constexpr int question_pattern[] = {
			0x48, 0x8B, 0x8E, 0x08, 0x02, 0x00, 0x00, 0xBA, 0x04, 0x00, 0x00, 0x00, 0x48, 0x8B, 0x01, 0xFF,
			0x50, 0x70, 0x84, 0xC0};
		// Creates the rule for the other vehicles that it dazzles them.
		static constexpr int creation_pattern[] = {
			0x4C, 0x39, 0xB6, 0x50, 0x02, 0x00, 0x00, 0x75, 0x58, 0x48, 0x8B, 0x0D, any, any, any, any,
			0xBA, 0x00, 0x80, 0x00, 0x00, 0xE8, any, any, any, any, 0xF3, 0x0F, 0x10, 0x1D, any, any,
			any, any, 0x41, 0xB8, 0x01, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xD6, 0xF3, 0x0F, 0x11, 0x7C, 0x24,
			0x20, 0x48, 0x8B, 0xC8, 0x48, 0x89, 0x86, 0x50, 0x02, 0x00, 0x00};
		// Answers the question.
		static constexpr int answer_pattern[] = {
			0x48, 0x8B, 0x41, 0x08, 0x85, 0x90, 0xA0, 0x02, 0x00, 0x00, 0x0F, 0x95, 0xC0, 0xC3};
		// Selects the reaction of another vehicle by the kind of the rule.
		static constexpr int reaction_pattern[] = {
			0x41, 0x8B, 0x4E, 0x20, 0x41, 0x0F, 0x57, 0xFC, 0xF3, 0x0F, 0x5C, 0xF8, 0x85, 0xC9, 0x0F, 0x84,
			any, any, any, any, 0x83, 0xE9, 0x01, 0x0F, 0x84, any, any, any, any, 0x83, 0xE9, 0x01,
			0x0F, 0x84, any, any, any, any, 0x83, 0xE9, 0x01, 0x0F, 0x84, any, any, any, any, 0x83,
			0xF9, 0x04, 0x0F, 0x85};
		// Returns the distance up to which a rule applies, 0 for unknown kinds.
		static constexpr int distance_pattern[] = {
			0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0x41, 0x20, 0x48, 0x8B, 0xD9, 0x83, 0xF8, 0x07, 0x77,
			0x78};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const question = find_unique(section, question_pattern);
		return question && find_unique(section, creation_pattern) == question + 0x37 && find_unique(section, answer_pattern)
			&& find_unique(section, reaction_pattern) && find_unique(section, distance_pattern);
	}

	// Checks the offsets that lead from a flare to its material. Requires find_map_arrow_addresses and find_texture_addresses.
	inline bool are_flare_colors_supported(const HMODULE module)
	{
		// Reads the materials of a flare when it is drawn.
		static constexpr int list_pattern[] = {
			0x49, 0x8D, 0x8F, 0xC8, 0x00, 0x00, 0x00, 0x48, 0x83, 0x79, 0x10, 0x00, 0x0F, 0x86, any, any,
			any, any, 0x48, 0x8B, 0x59, 0x08};
		// Compares the first one with the materials that are drawn already.
		static constexpr int material_pattern[] = {
			0x4C, 0x8B, 0x70, 0x10, 0x49, 0x8B, 0x16, 0x66, 0x83, 0x7A, 0x14, 0x00, 0x75, 0x0D, 0x48, 0x8B,
			0x13, 0x4D, 0x8B, 0x46, 0x08, 0x4C, 0x3B, 0x42, 0x10, 0x74, 0x0A};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const list = find_unique(section, list_pattern);
		return list && find_unique(section, material_pattern) == list + 0x29;
	}

	// Finds the default colors of the lamps and checks every offset that is used to access the
	// color of the daytime running lights and their brightness with the low beam. Requires the
	// addresses found by find_addresses.
	inline bool find_lamp_addresses(const HMODULE module, addresses &result)
	{
		// Gets the vehicle in the world from the player.
		static constexpr int actor_pattern[] = {
			0x48, 0x8B, 0x41, 0x18, 0x48, 0x85, 0xC0, 0x0F, 0x84, any, any, any, any, 0x48, 0x8B, 0x80,
			0xF8, 0x01, 0x00, 0x00, 0x33, 0xFF, 0x48, 0x8B, 0x68, 0x38, 0x48, 0x8B, 0x45, 0x10};
		// Updates the lamps of this vehicle.
		static constexpr int call_pattern[] = {
			0x48, 0x8B, 0x8E, 0x20, 0x16, 0x00, 0x00, 0x0F, 0x28, 0xD7, 0x8B, 0xD3, 0xE8, any, any, any,
			any};
		// The start of the called function.
		static constexpr int update_pattern[] = {
			0x48, 0x8B, 0xC4, 0x55, 0x53, 0x41, 0x54, 0x41, 0x55, 0x41, 0x57, 0x48, 0x8D, 0x68, 0xA1, 0x48,
			0x81, 0xEC, 0xD0, 0x00, 0x00, 0x00, 0x0F, 0x29, 0x70, 0xC8, 0x8B, 0xDA, 0x48, 0x8B, 0x51, 0x30,
			0x0F, 0x28, 0xF2, 0x0F, 0x29, 0x78, 0xB8, 0x4C, 0x8B, 0xE9, 0x0F, 0x28, 0xFB, 0xE8, any, any,
			any, any};
		// Uses the default colors if the vehicle has no own ones.
		static constexpr int setup_pattern[] = {
			0x49, 0x8B, 0x85, 0xF8, 0x01, 0x00, 0x00, 0x48, 0x8B, 0x0D, any, any, any, any, 0x48, 0x85,
			0xC0, 0x48, 0x0F, 0x45, 0xC8, 0x45, 0x33, 0xFF, 0x48, 0x89, 0x4D, 0x67, 0x4C, 0x39, 0x79, 0x20};
		// Contains the number of the color for each type of lamp. The last one, 9, belongs to the
		// daytime running lights.
		static constexpr int index_pattern[] = {
			0x44, 0x8B, 0x4C, 0x85, 0xD7, 0x49, 0x8D, 0x52, 0x1C, 0xC7, 0x45, 0xA7, 0x00, 0x00, 0x00, 0x00,
			0x42, 0x8D, 0x3C, 0xBB, 0xC7, 0x45, 0xAB, 0x01, 0x00, 0x00, 0x00, 0xC7, 0x45, 0xAF, 0x02, 0x00,
			0x00, 0x00, 0xC7, 0x45, 0xB3, 0x03, 0x00, 0x00, 0x00, 0xC7, 0x45, 0xB7, 0x04, 0x00, 0x00, 0x00,
			0xC7, 0x45, 0xBB, 0x05, 0x00, 0x00, 0x00, 0xC7, 0x45, 0xBF, 0x05, 0x00, 0x00, 0x00, 0xC7, 0x45,
			0xC3, 0x06, 0x00, 0x00, 0x00, 0xC7, 0x45, 0xC7, 0x06, 0x00, 0x00, 0x00, 0xC7, 0x45, 0xCB, 0x07,
			0x00, 0x00, 0x00, 0xC7, 0x45, 0xCF, 0x08, 0x00, 0x00, 0x00, 0xC7, 0x45, 0xD3, 0x09, 0x00, 0x00,
			0x00, 0x44, 0x8B, 0x44, 0x85, 0xA7};
		// The colors start at 0x38 and have 12 bytes each.
		static constexpr int color_pattern[] = {
			0x48, 0x8B, 0x45, 0x67, 0x4F, 0x8D, 0x04, 0x40, 0x4D, 0x8D, 0x40, 0x0E, 0x4E, 0x8D, 0x04, 0x80,
			0xEB, 0x0C, 0x48, 0x8D, 0x0C, 0x5B, 0x4D, 0x8D, 0x42, 0x1C, 0x4D, 0x8D, 0x04, 0xC8, 0x45, 0x85,
			0xC9};
		// Uses the brightness from the data of the cabin while the low beam is on. This is directly
		// before the call.
		static constexpr int brightness_pattern[] = {
			0x8B, 0x99, 0xA0, 0x02, 0x00, 0x00, 0x48, 0x8B, 0xF1, 0x48, 0x8B, 0x89, 0x50, 0x10, 0x00, 0x00,
			0x0F, 0x29, 0x74, 0x24, 0x50, 0x0F, 0x29, 0x7C, 0x24, 0x40, 0x0F, 0x28, 0xF9, 0xE8, any, any,
			any, any, 0xF3, 0x0F, 0x10, 0x35, any, any, any, any, 0x8B, 0xD3, 0xD1, 0xEA, 0xF6, 0xC2,
			0x01, 0x74, 0x0A, 0xF3, 0x0F, 0x10, 0x98, 0xC0, 0x03, 0x00, 0x00, 0xEB, 0x03, 0x0F, 0x28, 0xDE};
		// Only switches the lights on if the low beam is off or if this brightness is not 0.
		static constexpr int switch_pattern[] = {
			0x48, 0x8B, 0x43, 0x18, 0x48, 0x8B, 0x88, 0x50, 0x10, 0x00, 0x00, 0xE8, any, any, any, any,
			0x80, 0xBB, 0xBC, 0x01, 0x00, 0x00, 0x00, 0x0F, 0x57, 0xF6, 0x74, 0x20, 0xF6, 0x83, 0x4D, 0x02,
			0x00, 0x00, 0x01, 0x74, 0x09, 0x0F, 0x2F, 0xB0, 0xC0, 0x03, 0x00, 0x00, 0x73, 0x0E, 0x48, 0x8B,
			0x43, 0x18, 0x81, 0x88, 0xA0, 0x02, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00};
		// Returns the data of the cabin.
		static constexpr int cabin_pattern[] = {
			0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x41, 0x38, 0x48, 0x8B,
			0xF9, 0x48, 0x85, 0xC0, 0x74, 0x19, 0x8B, 0x50, 0x08, 0xC1, 0xEA, 0x1F, 0x84, 0xD2, 0x74, 0x0F,
			0x48, 0x8B, 0x41, 0x38, 0x48, 0x8B, 0x5C, 0x24, 0x38, 0x48, 0x83, 0xC4, 0x20, 0x5F, 0xC3};
		code_section section;
		if (!find_code_section(module, section) || !is_cabin_supported(section, result)
			|| !find_unique(section, actor_pattern))
		{
			return false;
		}
		const std::uint8_t *const call = find_unique(section, call_pattern);
		const std::uint8_t *const update = find_unique(section, update_pattern);
		// The last four belong to the same function.
		if (!call || !update || resolve_relative(call + 13) != update || find_unique(section, setup_pattern) != update + 0xD7
			|| find_unique(section, index_pattern) != update + 0x17B || find_unique(section, color_pattern) != update + 0x212)
		{
			return false;
		}
		const std::uint8_t *const brightness = find_unique(section, brightness_pattern);
		const std::uint8_t *const lights = find_unique(section, switch_pattern);
		const std::uint8_t *const cabin = find_unique(section, cabin_pattern);
		if (!brightness || brightness + 0x40 != call || !lights || !cabin || resolve_relative(brightness + 0x1E) != cabin
			|| resolve_relative(lights + 0x0C) != cabin)
		{
			return false;
		}
		result.lamp_setup_pointer = resolve_relative(update + 0xD7 + 10);
		return true;
	}

	// Finds the function that draws texts with pictures and checks the offsets that are used to
	// access the maps on the displays in the cabin. Requires the addresses found by
	// find_addresses.
	inline bool find_navigation_addresses(const HMODULE module, addresses &result)
	{
		static constexpr int draw_pattern[] = {
			0x48, 0x83, 0xEC, 0x38, 0x80, 0xB9, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xC2, 0x74, 0x1A,
			0x48, 0x8D, 0x51, 0x70, 0xC7, 0x44, 0x24, 0x20, 0xFF, 0xFF, 0xFF, 0xFF, 0x48, 0x8B, 0xC8, 0x0F,
			0x57, 0xDB, 0x0F, 0x57, 0xD2, 0xE8, any, any, any, any, 0x48, 0x83, 0xC4, 0x38, 0xC3};
		// Removes the pictures from a text.
		static constexpr int clear_pattern[] = {
			0x44, 0x8B, 0xCA, 0x4C, 0x8B, 0xC1, 0xF6, 0xC2, 0x05, 0x74, 0x34, 0xC6, 0x41, 0x68, 0x00, 0xE8,
			any, any, any, any, 0x84, 0xC0, 0x75, 0x27, 0x49, 0x8B, 0x50, 0x70, 0x49, 0x8B, 0x48, 0x78,
			0x48, 0x03, 0xCA, 0x49, 0x89, 0x90, 0x88, 0x00, 0x00, 0x00, 0x49, 0x89, 0x88, 0x98, 0x00, 0x00,
			0x00, 0x49, 0x89, 0x90, 0x90, 0x00, 0x00, 0x00, 0x41, 0x88, 0x80, 0x80, 0x00, 0x00, 0x00};
		// Continues with the next picture of a text.
		static constexpr int picture_pattern[] = {
			0x49, 0x83, 0xC0, 0x60, 0x48, 0x83, 0xC1, 0x60, 0x4D, 0x3B, 0x41, 0x20, 0x0F, 0x82, 0x6C, 0xFF,
			0xFF, 0xFF};
		// Gets the installed parts of the vehicle to which the cabin belongs.
		static constexpr int parts_pattern[] = {
			0x49, 0x8B, 0x86, 0x18, 0x01, 0x00, 0x00, 0x48, 0x8D, 0x0D, any, any, any, any, 0x48, 0x8B,
			0x90, 0xF8, 0x01, 0x00, 0x00, 0x48, 0x8B, 0x52, 0x38, 0xE8, any, any, any, any, 0x4C, 0x8D,
			0x8D, 0x88, 0x03, 0x00, 0x00, 0x49, 0x8B, 0xCE, 0x4C, 0x8D, 0x85, 0x80, 0x03, 0x00, 0x00};
		// Searches the dashboard, the navigation device and the accessories with a display.
		static constexpr int windows_pattern[] = {
			0x49, 0x8B, 0x8E, 0xC0, 0x00, 0x00, 0x00, 0x8D, 0x40, 0x64, 0x8D, 0x04, 0x80, 0x4C, 0x89, 0x6D,
			0xD8, 0x03, 0xC0, 0x89, 0x85, 0x68, 0x07, 0x00, 0x00, 0x8B, 0xF8, 0x48, 0x85, 0xC9, 0x74, 0x0C,
			0x44, 0x8B, 0xC7, 0x48, 0x8D, 0x55, 0xC8, 0xE8, any, any, any, any, 0x49, 0x8B, 0x8E, 0xC8,
			0x00, 0x00, 0x00, 0x48, 0x85, 0xC9, 0x74, 0x0C, 0x4C, 0x8B, 0xC7, 0x48, 0x8D, 0x55, 0xC8, 0xE8,
			any, any, any, any, 0x49, 0x8B, 0x86, 0xA0, 0x15, 0x00, 0x00, 0x49, 0x8B, 0x8E, 0xA8, 0x15,
			0x00, 0x00, 0x48, 0x8B, 0xD8, 0x4C, 0x8D, 0x24, 0xC8, 0x49, 0x3B, 0xC4, 0x74, 0x1E, 0x66, 0x90,
			0x48, 0x8B, 0x03, 0x48, 0x8D, 0x55, 0xC8, 0x4C, 0x8B, 0xC7, 0x48, 0x8B, 0x48, 0x08};
		// Requests that all layers of a window are drawn again.
		static constexpr int request_pattern[] = {
			0xF6, 0xC2, 0x01, 0x74, 0x2D, 0x4C, 0x8D, 0x89, 0x68, 0x02, 0x00, 0x00, 0x49, 0x8B, 0x01, 0x4C,
			0x3B, 0xC8, 0x74, 0x1E, 0x0F, 0x1F, 0x40, 0x00, 0x66, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00,
			0x00, 0x4C, 0x8B, 0x40, 0x10, 0x41, 0xC6, 0x40, 0x78, 0x01, 0x48, 0x8B, 0x00, 0x4C, 0x3B, 0xC8,
			0x75, 0xEF};
		// Draws the objects of a layer again if this was requested, otherwise the stored ones are used.
		static constexpr int layer_pattern[] = {
			0x48, 0x8B, 0x77, 0x10, 0x80, 0x7E, 0x79, 0x00, 0x0F, 0x84, any, any, any, any, 0x80, 0x7E,
			0x78, 0x00, 0x0F, 0x84, any, any, any, any, 0x48, 0x8B, 0xCE, 0xC6, 0x46, 0x78, 0x00, 0xE8,
			any, any, any, any, 0x48, 0x8B, 0x9E, 0x80, 0x00, 0x00, 0x00};
		code_section section;
		if (!find_code_section(module, section) || !is_cabin_supported(section, result)
			|| !find_unique(section, request_pattern) || !find_unique(section, layer_pattern)
			|| !find_unique(section, clear_pattern) || !find_unique(section, picture_pattern)
			|| !are_children_supported(section) || !find_unique(section, parts_pattern)
			|| !find_unique(section, windows_pattern))
		{
			return false;
		}
		result.draw_text = find_unique(section, draw_pattern);
		return result.draw_text != nullptr;
	}

	// Finds the function that places the pictures of a text and checks the offsets that are used to
	// access the mirrors at the edges of the screen. Requires the addresses found by find_addresses.
	inline bool find_mirror_widget_addresses(const HMODULE module, addresses &result)
	{
		// Gets the user interface of the player to switch the mirrors.
		static constexpr int hud_pattern[] = {
			0x48, 0x8B, 0x05, any, any, any, any, 0x48, 0x8B, 0x88, 0xB0, 0x31, 0x00, 0x00, 0x48, 0x8B,
			0x49, 0x30, 0x48, 0x81, 0xC4, 0xA8, 0x00, 0x00, 0x00, 0xE9, any, any, any, any};
		// Load the windows for the left and for the right side.
		static constexpr int left_pattern[] = {
			0x48, 0x8D, 0x05, any, any, any, any, 0xC6, 0x44, 0x24, 0x28, 0x7C, 0x48, 0x89, 0x45, 0xB8,
			0x4C, 0x8D, 0x45, 0xC0, 0x48, 0x8D, 0x05, any, any, any, any, 0x4C, 0x89, 0x7D, 0xC0, 0x48,
			0x89, 0x45, 0xC8, 0x48, 0x8D, 0x55, 0xC8, 0x48, 0x8D, 0x45, 0xB8, 0x41, 0xB9, 0x00, 0x04, 0x00,
			0x00, 0x48, 0x8D, 0x8D, 0x90, 0x01, 0x00, 0x00, 0x48, 0x89, 0x44, 0x24, 0x20, 0xE8, any, any,
			any, any, 0x48, 0x8B, 0xD0, 0x48, 0x8D, 0x4F, 0x18, 0xE8, any, any, any, any};
		static constexpr int right_pattern[] = {
			0x48, 0x8D, 0x05, any, any, any, any, 0xC6, 0x44, 0x24, 0x28, 0x7C, 0x48, 0x89, 0x45, 0xE8,
			0x4C, 0x8D, 0x45, 0xF0, 0x48, 0x8D, 0x05, any, any, any, any, 0x4C, 0x89, 0x7D, 0xF0, 0x48,
			0x89, 0x45, 0xF8, 0x48, 0x8D, 0x55, 0xF8, 0x48, 0x8D, 0x45, 0xE8, 0x41, 0xB9, 0x00, 0x04, 0x00,
			0x00, 0x48, 0x8D, 0x4C, 0x24, 0x30, 0x48, 0x89, 0x44, 0x24, 0x20, 0xE8, any, any, any, any,
			0x48, 0x8B, 0xD0, 0x48, 0x8D, 0x4F, 0x20, 0xE8, any, any, any, any};
		// The end of the function that places the pictures of a text in its area. It notes that this is done.
		static constexpr int layout_end_pattern[] = {
			0x48, 0x8B, 0x4F, 0x58, 0xC6, 0x47, 0x68, 0x01, 0x48, 0x8B, 0x5C, 0x24, 0x30, 0x48, 0x83, 0xC4,
			0x20, 0x5F, 0xE9, any, any, any, any};
		static constexpr std::uint8_t layout_code[] = {
			0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x0F, 0x10, 0x41, 0x18, 0x48, 0x8B, 0xF9};
		// Calls this function before a picture is drawn, unless the note exists.
		static constexpr int prepare_pattern[] = {
			0x80, 0x7B, 0x68, 0x00, 0x75, 0x0C, 0x48, 0x8B, 0x03, 0x48, 0x8B, 0xCB, 0xFF, 0x90, 0x20, 0x01,
			0x00, 0x00, 0x80, 0xBB, 0xC0, 0x00, 0x00, 0x00, 0x00, 0x75, 0x13};
		static constexpr char left_file[] = "/ui/hud_left.sii";
		static constexpr char right_file[] = "/ui/hud_right.sii";
		code_section section;
		if (!find_code_section(module, section) || !are_children_supported(section)
			|| !find_unique(section, prepare_pattern))
		{
			return false;
		}
		const std::uint8_t *const hud = find_unique(section, hud_pattern);
		const std::uint8_t *const left = find_unique(section, left_pattern);
		const std::uint8_t *const right = find_unique(section, right_pattern);
		const std::uint8_t *const layout_end = find_unique(section, layout_end_pattern);
		if (!hud || !left || !right || !layout_end || resolve_relative(hud + 3) != result.game_pointer
			|| std::memcmp(resolve_relative(left + 3), left_file, sizeof(left_file)) != 0
			|| std::memcmp(resolve_relative(right + 3), right_file, sizeof(right_file)) != 0)
		{
			return false;
		}
		const std::uint8_t *const layout = layout_end - 0xF4;
		if (std::memcmp(layout, layout_code, sizeof(layout_code)) != 0)
		{
			return false;
		}
		result.layout_text = layout;
		return true;
	}

	// Finds the function that copies the colors to a map and checks the offsets that are used to
	// access the map of the cabin and its picture. Requires the addresses found by find_addresses.
	inline bool find_map_color_addresses(const HMODULE module, addresses &result)
	{
		// Copies the colors from the data of all maps to a map.
		static constexpr int colors_pattern[] = {
			0x48, 0x8B, 0x05, any, any, any, any, 0x48, 0x8B, 0x88, 0x98, 0x00, 0x00, 0x00, 0x8B, 0x81,
			0xA0, 0x01, 0x00, 0x00, 0x89, 0x87, 0xF4, 0x01, 0x00, 0x00, 0x8B, 0x81, 0xA4, 0x01, 0x00, 0x00,
			0x89, 0x87, 0xF8, 0x01, 0x00, 0x00};
		static constexpr int route_pattern[] = {
			0x8B, 0x81, 0x54, 0x02, 0x00, 0x00, 0x89, 0x87, 0x1C, 0x02, 0x00, 0x00, 0x8B, 0x81, 0x58, 0x02,
			0x00, 0x00, 0x89, 0x87, 0x20, 0x02, 0x00, 0x00, 0x8B, 0x81, 0x5C, 0x02, 0x00, 0x00, 0x89, 0x87,
			0x24, 0x02, 0x00, 0x00, 0x8B, 0x81, 0x60, 0x02, 0x00, 0x00, 0x89, 0x87, 0x28, 0x02, 0x00, 0x00,
			0x8B, 0x81, 0x64, 0x02, 0x00, 0x00, 0x89, 0x87, 0x2C, 0x02, 0x00, 0x00};
		static constexpr int areas_pattern[] = {
			0x8B, 0x81, 0x38, 0x02, 0x00, 0x00, 0x89, 0x87, 0x00, 0x02, 0x00, 0x00, 0x8B, 0x81, 0x3C, 0x02,
			0x00, 0x00, 0x89, 0x87, 0x04, 0x02, 0x00, 0x00, 0x8B, 0x81, 0x40, 0x02, 0x00, 0x00, 0x89, 0x87,
			0x08, 0x02, 0x00, 0x00, 0x8B, 0x81, 0x44, 0x02, 0x00, 0x00, 0x89, 0x87, 0x0C, 0x02, 0x00, 0x00,
			0x8B, 0x81, 0x48, 0x02, 0x00, 0x00, 0x89, 0x87, 0x10, 0x02, 0x00, 0x00, 0x8B, 0x81, 0x4C, 0x02,
			0x00, 0x00, 0x89, 0x87, 0x14, 0x02, 0x00, 0x00};
		// Draws the roads again if the number of the map says so.
		static constexpr int refresh_pattern[] = {
			0x85, 0xD2, 0x74, 0x36, 0x44, 0x38, 0xA7, 0x1C, 0x08, 0x00, 0x00, 0x74, 0x2D, 0x4C, 0x39, 0xA7,
			0xD0, 0x0D, 0x00, 0x00, 0x75, 0x24, 0x48, 0x8B, 0xCF, 0xE8, any, any, any, any, 0x48, 0x8B,
			0x97, 0xD0, 0x0D, 0x00, 0x00, 0x44, 0x89, 0xA7, 0xC8, 0x07, 0x00, 0x00};
		// The game itself sets this number to draw all roads again.
		static constexpr int request_pattern[] = {
			0x84, 0xC0, 0x74, 0x0A, 0xC7, 0x87, 0xC8, 0x07, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x48, 0x8B,
			0x87, 0xB8, 0x00, 0x00, 0x00};
		// Draws the route again if the map does not contain the version of the current one.
		static constexpr int version_pattern[] = {
			0x84, 0xDB, 0x75, 0x44, 0x48, 0x8B, 0x8F, 0xB0, 0x00, 0x00, 0x00, 0x48, 0x8B, 0x01, 0xFF, 0x50,
			0x30, 0x39, 0x87, 0x50, 0x01, 0x00, 0x00, 0x75, 0x2F};
		// Creates the map of the cabin.
		static constexpr int map_pattern[] = {
			0x49, 0x8B, 0x96, 0x80, 0x15, 0x00, 0x00, 0x49, 0x89, 0xB6, 0x80, 0x15, 0x00, 0x00};
		// Creates the picture into which the map is drawn.
		static constexpr int surface_pattern[] = {
			0x89, 0x4C, 0x24, 0x20, 0x48, 0x8B, 0xC8, 0xE8, any, any, any, any, 0x48, 0x8B, 0xD0, 0x49,
			0x8D, 0x8E, 0x88, 0x15, 0x00, 0x00, 0xE8, any, any, any, any};
		// Stores the size and the color with which the picture is cleared.
		static constexpr int size_pattern[] = {
			0x89, 0x43, 0x08, 0x89, 0x4B, 0x2C, 0x89, 0x53, 0x40, 0xC7, 0x43, 0x44, 0x00, 0x01, 0x00, 0x00};
		static constexpr int clear_pattern[] = {
			0x48, 0x8B, 0x44, 0x24, 0x68, 0x48, 0x85, 0xC0, 0x74, 0x07, 0x0F, 0x10, 0x00, 0x0F, 0x11, 0x43,
			0x14};
		code_section section;
		if (!find_code_section(module, section) || !is_cabin_supported(section, result))
		{
			return false;
		}
		const std::uint8_t *const colors = find_unique(section, colors_pattern);
		const std::uint8_t *const surface = find_unique(section, surface_pattern);
		const std::uint8_t *const clear = find_unique(section, clear_pattern);
		if (!colors || find_unique(section, areas_pattern) != colors + 0x26
			|| find_unique(section, route_pattern) != colors + 0x7A || !find_unique(section, refresh_pattern)
			|| !find_unique(section, request_pattern) || !find_unique(section, version_pattern)
			|| !find_unique(section, map_pattern) || !surface || !clear
			|| resolve_relative(surface + 8) != clear - 0xD6 || find_unique(section, size_pattern) != clear - 0x76)
		{
			return false;
		}
		result.load_map_colors = colors - 0xF6;
		return true;
	}

	// Finds the function that prepares a map for drawing and checks the offsets that are used to access the
	// colors of the landscape. Requires that find_map_color_addresses has returned true.
	inline bool find_landscape_addresses(const HMODULE module, addresses &result)
	{
		// Returns the color for an area of the landscape from the lists that all maps share.
		static constexpr int landscape_pattern[] = {
			0x48, 0x8B, 0x0D, any, any, any, any, 0xBB, 0xFF, 0xFF, 0xFF, 0xFF, 0x8B, 0x52, 0x70, 0x48,
			0x8B, 0x89, 0x98, 0x00, 0x00, 0x00, 0x48, 0x3B, 0x91, 0xD0, 0x01, 0x00, 0x00, 0x73, 0x1B, 0x84,
			0xC0, 0x74, 0x09, 0x48, 0x81, 0xC1, 0x10, 0x02, 0x00, 0x00, 0xEB, 0x07, 0x48, 0x81, 0xC1, 0xE8,
			0x01, 0x00, 0x00, 0xE8};
		// The start of the function that contains refresh_pattern of find_map_color_addresses.
		static constexpr int prepare_pattern[] = {
			0x40, 0x55, 0x57, 0x48, 0x8D, 0xAC, 0x24, 0x08, 0xFD, 0xFF, 0xFF, 0x48, 0x81, 0xEC, 0xF8, 0x03,
			0x00, 0x00, 0x48, 0x8B, 0xF9, 0xE8, any, any, any, any, 0x48, 0x83, 0x3D, any, any, any,
			any, 0x00, 0x0F, 0x84, any, any, any, any, 0x8B, 0x97, 0xC8, 0x07, 0x00, 0x00};
		code_section section;
		if (!find_code_section(module, section) || !find_unique(section, landscape_pattern))
		{
			return false;
		}
		result.prepare_map = find_unique(section, prepare_pattern);
		return result.prepare_map != nullptr;
	}

	// Checks the offsets that are used to change the zoom of the map in the cabin. Requires that
	// find_map_color_addresses has returned true.
	inline bool is_map_zoom_supported(const HMODULE module)
	{
		// The key of the game selects the next step.
		static constexpr int key_pattern[] = {
			0x8B, 0x86, 0xA4, 0x12, 0x00, 0x00, 0xFF, 0xC0, 0xC6, 0x86, 0xA8, 0x12, 0x00, 0x00, 0x01, 0x83,
			0xE0, 0x03, 0x89, 0x86, 0xA4, 0x12, 0x00, 0x00};
		// Applies the step once after it was changed.
		static constexpr int apply_pattern[] = {
			0x80, 0xBE, 0xA8, 0x12, 0x00, 0x00, 0x00, 0x75, 0x09, 0x40, 0x84, 0xED, 0x0F, 0x84, any, any,
			any, any, 0x8B, 0x86, 0xA4, 0x12, 0x00, 0x00};
		// Copies the values of the step from the data of all maps.
		static constexpr int step_pattern[] = {
			0x3B, 0x91, 0xE8, 0x01, 0x00, 0x00, 0x74, 0x3C, 0x48, 0x8B, 0x05, any, any, any, any, 0x89,
			0x91, 0xE8, 0x01, 0x00, 0x00, 0x44, 0x8B, 0xD2, 0x48, 0x8B, 0x88, 0x98, 0x00, 0x00, 0x00, 0x48,
			0x83, 0xC1, 0x10, 0x4C, 0x3B, 0x51, 0x10, 0x73, 0x20, 0x48, 0x8B, 0x41, 0x08, 0x42, 0x8B, 0x0C,
			0x90, 0x41, 0x89, 0x89, 0xE0, 0x01, 0x00, 0x00};
		static constexpr int threshold_pattern[] = {
			0xF3, 0x0F, 0x10, 0x81, 0xE0, 0x01, 0x00, 0x00, 0x48, 0x8B, 0xD9, 0x48, 0x8B, 0x05, any, any,
			any, any, 0xF3, 0x0F, 0x59, 0xC0, 0x48, 0x8B, 0x80, 0x98, 0x00, 0x00, 0x00, 0xF3, 0x0F, 0x59,
			0x05, any, any, any, any, 0xF3, 0x0F, 0x11, 0x81, 0x70, 0x07, 0x00, 0x00};
		static constexpr int size_pattern[] = {
			0x48, 0x8D, 0x88, 0xB0, 0x00, 0x00, 0x00, 0xF3, 0x0F, 0x59, 0x0D, any, any, any, any, 0xF3,
			0x0F, 0x11, 0x8B, 0x78, 0x07, 0x00, 0x00, 0x48, 0x3B, 0x51, 0x10, 0x0F, 0x83, any, any, any,
			any, 0x48, 0x8B, 0x49, 0x08, 0x8B, 0x0C, 0x91, 0x89, 0x8B, 0x74, 0x07, 0x00, 0x00};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const step = find_unique(section, step_pattern);
		return step && find_unique(section, threshold_pattern) == step + 0x18F
			&& find_unique(section, size_pattern) == step + 0x221 && find_unique(section, key_pattern)
			&& find_unique(section, apply_pattern);
	}

	// Finds the functions that change a material and remove a map, and checks the offsets that are used to
	// access the arrow of the vehicle on the map and its material.
	// Requires that find_map_color_addresses has returned true.
	inline bool find_map_arrow_addresses(const HMODULE module, addresses &result)
	{
		// Stores the new arrow in the map and creates its material.
		static constexpr int arrow_pattern[] = {
			0x48, 0x8B, 0x8D, 0xC0, 0x07, 0x00, 0x00, 0x48, 0x85, 0xC9, 0x74, 0x05, 0xE8, any, any, any, any,
			0x48, 0x8B, 0xCB, 0x48, 0x89, 0x9D, 0xC0, 0x07, 0x00, 0x00, 0xE8, any, any, any, any};
		// Replaces the material of the arrow, at a fixed place in the function called above.
		static constexpr std::uint8_t replace_code[] = {
			0x48, 0x8B, 0x8E, 0x38, 0x01, 0x00, 0x00, 0x48, 0x89, 0x86, 0x38, 0x01, 0x00, 0x00, 0x48, 0x85,
			0xC0, 0x74, 0x03, 0xFF, 0x40, 0x68, 0x48, 0x85, 0xC9, 0x74, 0x16, 0x83, 0x41, 0x68, 0xFF};
		static constexpr std::uint8_t outdated_code[] = {
			0xC7, 0x86, 0x20, 0x01, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF};
		static constexpr int release_pattern[] = {
			0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x83, 0x79, 0x10, 0xFF, 0x48, 0x8B,
			0xD9, 0x74, 0x08, 0x8B, 0x49, 0x10, 0xE8, any, any, any, any, 0xBF, 0xFF, 0xFF, 0x00, 0x00,
			0xC7, 0x43, 0x10, 0xFF, 0xFF, 0xFF, 0xFF, 0x66, 0x39, 0x7B, 0x14, 0x74, 0x09, 0x0F, 0xB7, 0x4B,
			0x14, 0xE8, any, any, any, any, 0x66, 0x89, 0x7B, 0x14, 0x48, 0x8B, 0x5C, 0x24, 0x30, 0x48,
			0x83, 0xC4, 0x20, 0x5F, 0xC3};
		// Removes a material from the list of unused ones, locks it and returns its values.
		static constexpr int lock_pattern[] = {
			0x33, 0xC0, 0x83, 0x63, 0x44, 0xFE, 0x48, 0x89, 0x03, 0x48, 0x89, 0x43, 0x08, 0xFF, 0x43, 0x6C,
			0x48, 0x8B, 0x43, 0x58, 0x48, 0x83, 0xC4, 0x20, 0x5B, 0xC3};
		// Called to remove a map, with the size of the map.
		static constexpr int remove_pattern[] = {
			0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0xDA, 0x48, 0x8B, 0xF9, 0xE8,
			any, any, any, any, 0xF6, 0xC3, 0x01, 0x74, 0x0D, 0xBA, 0xD8, 0x0D, 0x00, 0x00, 0x48, 0x8B, 0xCF, 0xE8};
		// Releases the arrow of the map, at a fixed place in the function called above.
		static constexpr int remove_arrow_pattern[] = {
			0x48, 0x8B, 0x8B, 0xC0, 0x07, 0x00, 0x00, 0x48, 0x85, 0xC9, 0x74, 0x05, 0xE8, any, any, any, any,
			0x48, 0x8B, 0x8B, 0xB8, 0x07, 0x00, 0x00, 0xBF, 0xFF, 0xFF, 0xFF, 0xFF};
		constexpr std::size_t remove_arrow_offset = 0xA5;
		constexpr std::size_t replace_offset = 0x191;
		constexpr std::size_t outdated_offset = 0x1C2;
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const arrow = find_unique(section, arrow_pattern);
		const std::uint8_t *const release = find_unique(section, release_pattern);
		if (!arrow || !release || !find_unique(section, lock_pattern))
		{
			return false;
		}
		const std::uint8_t *const remove = find_unique(section, remove_pattern);
		const std::uint8_t *const remove_arrow = find_unique(section, remove_arrow_pattern);
		if (!remove || !remove_arrow || resolve_relative(remove + 16) + remove_arrow_offset != remove_arrow)
		{
			return false;
		}
		const std::uint8_t *const create = resolve_relative(arrow + 28);
		if (create < section.begin || create + outdated_offset + sizeof(outdated_code) > section.begin + section.size
			|| std::memcmp(create + replace_offset, replace_code, sizeof(replace_code)) != 0
			|| std::memcmp(create + outdated_offset, outdated_code, sizeof(outdated_code)) != 0)
		{
			return false;
		}
		result.release_material = release;
		result.remove_map = remove;
		return true;
	}

	// Finds the functions that create a texture and search for a material. Requires the addresses
	// found by find_map_arrow_addresses.
	inline bool find_texture_addresses(const HMODULE module, addresses &result)
	{
		// The game creates the texture of a font from pixels in the same way: describes the picture,
		// describes its pixels, copies them and creates the texture.
		static constexpr int description_pattern[] = {
			0x41, 0xBD, 0xC1, 0x00, 0x00, 0x00, 0x0F, 0xBA, 0xEE, 0x07, 0x66, 0xC7, 0x45, 0xA8, 0x00, 0x00,
			0x45, 0x8B, 0xC5, 0xC6, 0x45, 0xAA, 0x00, 0x48, 0x8B, 0x07, 0xB2, 0x1D, 0x48, 0x8B, 0xCF, 0xC7,
			0x45, 0xCB, 0x01, 0x00, 0x00, 0x00, 0x0F, 0x11, 0x45, 0xBB, 0xC7, 0x45, 0xAB, 0x01, 0x00, 0x00,
			0x00, 0xC6, 0x45, 0xA7, 0x1D, 0x44, 0x89, 0x75, 0xAF, 0x44, 0x89, 0x7D, 0xB3, 0x89, 0x75, 0xB7};
		static constexpr int pixels_pattern[] = {
			0x41, 0xB9, 0x01, 0x00, 0x00, 0x00, 0x4C, 0x89, 0x2B, 0x45, 0x8B, 0xC7, 0x44, 0x89, 0x73, 0x08,
			0x41, 0x8B, 0xD6, 0x44, 0x89, 0x7B, 0x0C, 0xB1, 0x1D, 0x4C, 0x89, 0x63, 0x18, 0x44, 0x89, 0x6B,
			0x14, 0xE8, any, any, any, any, 0x89, 0x43, 0x10};
		static constexpr int texture_pattern[] = {
			0x48, 0x8B, 0x1D, any, any, any, any, 0x44, 0x8B, 0x45, 0xF3, 0x48, 0x8B, 0xCB, 0x0F, 0xB7,
			0x55, 0x1F, 0x48, 0x8B, 0x03, 0xFF, 0x90, 0xF8, 0x02, 0x00, 0x00, 0x48, 0x8B, 0x03, 0x48, 0x8D,
			0x55, 0xE7, 0x48, 0x8B, 0xCB, 0xFF, 0x90, 0xC8, 0x02, 0x00, 0x00, 0x48, 0x8B, 0x03, 0x48, 0x8B,
			0xCB, 0x44, 0x0F, 0xB6, 0x4D, 0x21, 0x44, 0x8B, 0x45, 0xF3, 0x0F, 0xB7, 0x55, 0x1F, 0xFF, 0x90,
			0x08, 0x03, 0x00, 0x00, 0x48, 0x8D, 0x05, any, any, any, any, 0x44, 0x89, 0x6C, 0x24, 0x20,
			0x44, 0x0F, 0xB7, 0xCF, 0x48, 0x89, 0x45, 0x6F, 0x4C, 0x8D, 0x45, 0x6F, 0x48, 0x8D, 0x55, 0x67,
			0xE8, any, any, any, any, 0x0F, 0xB7, 0x55, 0x67, 0x48, 0x8D, 0x0D, any, any, any, any,
			0xE8, any, any, any, any};
		static constexpr int image_pattern[] = {
			0x40, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x70,
			0x48, 0x8B, 0x01, 0x4D, 0x8B, 0xF0, 0x48, 0x8B, 0xF2, 0x45, 0x8B, 0xC1, 0x45, 0x8B, 0xF9, 0x48,
			0x8B, 0xF9, 0x41, 0x0F, 0xB6, 0x16, 0xFF, 0x90, 0xD0, 0x01, 0x00, 0x00};
		// Searches for the material of a file.
		static constexpr int search_pattern[] = {
			0x48, 0x8B, 0x0D, any, any, any, any, 0x49, 0x8B, 0xD0, 0x48, 0x81, 0xC1, 0xD8, 0x00, 0x00,
			0x00, 0x49, 0x8B, 0xD8, 0xE8, any, any, any, any};
		static constexpr int material_pattern[] = {
			0x48, 0x89, 0x5C, 0x24, 0x18, 0x55, 0x48, 0x83, 0xEC, 0x40, 0x48, 0x8B, 0x1A, 0x33, 0xED, 0x44,
			0x8B, 0xCD, 0x48, 0x8B, 0xD3, 0x0F, 0xB6, 0x03, 0x84, 0xC0, 0x74, 0x22};
		constexpr std::size_t name_offset = 0x47;
		constexpr std::size_t create_offset = 0x61;
		constexpr std::size_t assign_offset = 0x71;
		static constexpr char name[] = "Imgui Font";
		code_section section;
		if (!result.release_material || !find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const texture = find_unique(section, texture_pattern);
		const std::uint8_t *const image = find_unique(section, image_pattern);
		const std::uint8_t *const search = find_unique(section, search_pattern);
		const std::uint8_t *const material = find_unique(section, material_pattern);
		if (!texture || !image || !search || !material || resolve_relative(search + 21) != material
			|| std::memcmp(resolve_relative(texture + name_offset), name, sizeof(name)) != 0
			|| !find_unique(section, description_pattern) || !find_unique(section, pixels_pattern))
		{
			return false;
		}
		result.graphics_pointer = resolve_relative(texture + 3);
		result.materials_pointer = resolve_relative(search + 3);
		result.find_material = material;
		result.create_image = image;
		result.create_texture = resolve_relative(texture + create_offset);
		result.assign_texture = resolve_relative(texture + assign_offset);
		return true;
	}

	// Checks every offset that is used to access the ratio of the differential. Requires
	// that is_engine_supported has returned true.
	inline bool is_gearbox_supported(const HMODULE module)
	{
		// Copies the ratio from the data of the gearbox to the vehicle.
		static constexpr int copy_pattern[] = {
			0x48, 0x8B, 0x86, 0x60, 0x03, 0x00, 0x00, 0xF3, 0x0F, 0x11, 0x86, 0xAC, 0x02, 0x00, 0x00,
			0xF3, 0x41, 0x0F, 0x59, 0x85, 0xCC, 0x00, 0x00, 0x00, 0xF3, 0x0F, 0x11, 0x86, 0xB0, 0x02, 0x00, 0x00,
			0x8B, 0x88, 0xC4, 0x01, 0x00, 0x00, 0x89, 0x8E, 0xC0, 0x02, 0x00, 0x00};
		// Multiplies the ratio of the current gear by it.
		static constexpr int drive_pattern[] = {
			0xF3, 0x0F, 0x10, 0xB5, 0xC4, 0x02, 0x00, 0x00, 0xF3, 0x0F, 0x59, 0xB5, 0xC0, 0x02, 0x00, 0x00};
		// Uses the shared ratio to select a gear.
		static constexpr int automatic_pattern[] = {
			0x48, 0x8B, 0x88, 0xF8, 0x01, 0x00, 0x00, 0xF3, 0x44, 0x0F, 0x59, 0x93, 0xC4, 0x01, 0x00, 0x00,
			0xF3, 0x44, 0x0F, 0x5E};
		code_section section;
		return find_code_section(module, section) && find_unique(section, copy_pattern)
			&& find_unique(section, drive_pattern) && find_unique(section, automatic_pattern);
	}

	// Checks every offset that is used for the response of the turbocharger and the gearbox. Requires that
	// is_gearbox_supported has returned true.
	inline bool is_response_supported(const HMODULE module, addresses &result)
	{
		// Limits the throttle without AdBlue, then checks whether the engine has a turbocharger.
		static constexpr int turbo_pattern[] = {
			0x48, 0x8B, 0x97, 0x68, 0x03, 0x00, 0x00, 0x77, 0x10, 0xF3, 0x0F, 0x10, 0x82, 0xB0, 0x02, 0x00, 0x00,
			0x0F, 0x2F, 0xC7, 0x73, 0x03, 0x0F, 0x28, 0xF8, 0x48, 0xB8, any, any, any, any, any, any, any, any,
			0x48, 0x39, 0x82, 0xB8, 0x02, 0x00, 0x00, 0x0F, 0x85};
		static constexpr int volume_pattern[] = {
			0xF3, 0x0F, 0x10, 0x0D, any, any, any, any, 0xF3, 0x0F, 0x5E, 0x8A, 0xA0, 0x02, 0x00, 0x00,
			0xF3, 0x0F, 0x5E, 0xD0, 0x0F, 0x2F, 0xCE};
		// Divides by the time only without a torque converter and an electric engine.
		static constexpr int shift_pattern[] = {
			0x0F, 0x2F, 0xB8, 0xC0, 0x01, 0x00, 0x00, 0x72, any, 0x49, 0x8B, 0x88, 0x50, 0x01, 0x00, 0x00,
			0x48, 0x8B, 0x91, 0x68, 0x03, 0x00, 0x00, 0x48, 0xB9, any, any, any, any, any, any, any, any,
			0x48, 0x39, 0x8A, 0xC0, 0x01, 0x00, 0x00, 0x74, any, 0xF3, 0x0F, 0x10, 0x05, any, any, any, any,
			0xF3, 0x0F, 0x5E, 0x80, 0xC8, 0x01, 0x00, 0x00};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const turbo = find_unique(section, turbo_pattern);
		const std::uint8_t *const volume = find_unique(section, volume_pattern);
		const std::uint8_t *const shift = find_unique(section, shift_pattern);
		float reference = 0;
		if (volume)
		{
			std::memcpy(&reference, resolve_relative(volume + 4), sizeof(reference));
		}
		if (!turbo || !shift || reference != turbo_volume)
		{
			return false;
		}
		std::memcpy(&result.turbocharger_name, turbo + 27, sizeof(result.turbocharger_name));
		std::memcpy(&result.electric_name, shift + 25, sizeof(result.electric_name));
		return true;
	}

	// Checks the offsets that are used for the grip of the tires and finds the surfaces.
	inline bool find_grip_addresses(const HMODULE module, addresses &result)
	{
		// Multiplies the grip of the tire by the one of the surface below it, for every wheel.
		static constexpr int grip_pattern[] = {
			0x4C, 0x8D, 0x3D, any, any, any, any, 0x0F, 0x29, 0x74, 0x24, 0x50, 0xF3, 0x0F, 0x10, 0x35, any, any, any, any,
			0x66, 0x0F, 0x1F, 0x44, 0x00, 0x00, 0x48, 0x3B, 0x9F, 0x38, 0x01, 0x00, 0x00, 0x0F, 0x83, any, any, any, any,
			0x48, 0x8B, 0x8F, 0x30, 0x01, 0x00, 0x00, 0x48, 0x8B, 0x4C, 0x29, 0x40, 0xE8, any, any, any, any,
			0x48, 0x8D, 0x8F, 0x78, 0x05, 0x00, 0x00, 0x48, 0x3B, 0x59, 0x10, 0x0F, 0x83, any, any, any, any,
			0x48, 0x8B, 0x49, 0x08, 0x0F, 0x28, 0xCF, 0x48, 0x8B, 0x97, 0x50, 0x01, 0x00, 0x00,
			0xF3, 0x0F, 0x59, 0x88, 0x04, 0x02, 0x00, 0x00, 0x8B, 0x0C, 0x99, 0x4C, 0x8B, 0x42, 0x18, 0x49, 0x8B, 0x0C, 0xCF};
		static constexpr int first_pattern[] = {
			0x49, 0x8B, 0x40, 0x10, 0x0F, 0x28, 0xC1, 0xF3, 0x0F, 0x59, 0x41, 0x38, 0xF3, 0x0F, 0x11, 0x04, 0x98};
		static constexpr int last_pattern[] = {
			0xF3, 0x0F, 0x59, 0x49, 0x44, 0x49, 0x8B, 0x80, 0x88, 0x00, 0x00, 0x00, 0xF3, 0x0F, 0x11, 0x0C, 0x98};
		// Continues with the next wheel.
		static constexpr int next_pattern[] = {
			0x48, 0x83, 0xC5, 0x68, 0xF3, 0x0F, 0x5C, 0x0C, 0x98, 0xF3, 0x0F, 0x59, 0xCE, 0xF3, 0x0F, 0x58, 0x0C, 0x98};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const grip = find_unique(section, grip_pattern);
		if (!grip || !find_unique(section, first_pattern) || !find_unique(section, last_pattern)
			|| !find_unique(section, next_pattern))
		{
			return false;
		}
		result.surfaces = resolve_relative(grip + 3);
		return true;
	}

	// Checks every offset that is used for the suspension. Requires that find_repair_addresses has returned true.
	inline bool is_suspension_supported(const HMODULE module)
	{
		// Reads the number of wheels and how far their axles are lifted.
		static constexpr int wheels_pattern[] = {
			0x48, 0x8B, 0x81, 0x00, 0x02, 0x00, 0x00, 0x45, 0x33, 0xC0, 0x4C, 0x8B, 0xD1, 0x44, 0x8B, 0x98, 0x78, 0x06,
			0x00, 0x00, 0x4D, 0x85, 0xDB, 0x74, any, 0x4C, 0x8B, 0x89, 0xC8, 0x06, 0x00, 0x00, 0x0F, 0x57, 0xD2, 0x4D,
			0x85, 0xC9, 0x74, any, 0x49, 0x8B, 0xD0, 0x49, 0x8D, 0x49, 0x10, 0x48, 0xD1, 0xEA, 0x48, 0x3B, 0x51, 0x10,
			0x0F, 0x83, any, any, any, any, 0x48, 0x8B, 0x41, 0x08, 0xF3, 0x0F, 0x10, 0x0C, 0x90, 0xEB, any, 0x0F,
			0x28, 0xCA, 0x49, 0x8D, 0x8A, 0x28, 0x05, 0x00, 0x00, 0xC7, 0x44, 0x24, 0x50, 0x00, 0x00, 0x00, 0x00};
		// Calculates the travel from its upper part.
		static constexpr int travel_pattern[] = {
			0xF3, 0x0F, 0x10, 0x47, 0x14, 0x48, 0x8D, 0x8D, 0x90, 0x04, 0x00, 0x00, 0x41, 0x0F, 0x28, 0xC8, 0xF3, 0x0F,
			0x11, 0x57, 0x08, 0xF3, 0x0F, 0x5C, 0xCA, 0x4C, 0x8B, 0xCB, 0x49, 0xD1, 0xE9, 0x45, 0x8B, 0xC1, 0xF3, 0x0F,
			0x5E, 0xC1, 0xF3, 0x0F, 0x11, 0x47, 0x18};
		static constexpr int damping_pattern[] = {
			0x48, 0xFF, 0xC3, 0xF3, 0x0F, 0x11, 0x4F, 0x28, 0x49, 0x3B, 0xDF};
		// Calculate the ends of the travel.
		static constexpr int top_pattern[] = {
			0xF3, 0x0F, 0x58, 0x49, 0x14, 0x48, 0x8D, 0x8F, 0x10, 0x03, 0x00, 0x00, 0xF3, 0x0F, 0x11, 0x4C, 0x24, 0x44,
			0x48, 0x3B, 0x59, 0x10, 0x0F, 0x83, any, any, any, any, 0x48, 0x8B, 0x49, 0x08, 0xF2, 0x0F, 0x10, 0x44,
			0x24, 0x40, 0x8B, 0x44, 0x24, 0x48};
		static constexpr int bottom_pattern[] = {
			0x48, 0x8B, 0x0C, 0xD8, 0xF3, 0x0F, 0x10, 0x61, 0x08, 0xF3, 0x0F, 0x5C, 0x41, 0x08, 0xF3, 0x0F, 0x59, 0x61,
			0x14, 0x48, 0x8D, 0x8F, 0x38, 0x03, 0x00, 0x00, 0xF3, 0x0F, 0x5E, 0xE0, 0xF3, 0x0F, 0x5C, 0xF4, 0xF3, 0x0F,
			0x11, 0x74, 0x24, 0x50, 0x48, 0x3B, 0x59, 0x10, 0x0F, 0x83, any, any, any, any, 0x48, 0x8B, 0x49, 0x08,
			0x48, 0xFF, 0xC3, 0xF2, 0x0F, 0x10, 0x44, 0x24, 0x4C, 0x8B, 0x44, 0x24, 0x54, 0xF2, 0x0F, 0x11, 0x04, 0x31};
		// Selects the factor of the front or of the rear axles.
		static constexpr int front_pattern[] = {
			0xBA, 0x01, 0x00, 0x00, 0x00, 0xD3, 0xE2, 0x85, 0x96, 0xC8, 0x04, 0x00, 0x00, 0x74, any, 0xF3, 0x44, 0x0F,
			0x10, 0x96, 0xD0, 0x04, 0x00, 0x00, 0xEB, any, 0xF3, 0x44, 0x0F, 0x10, 0x96, 0xD4, 0x04, 0x00, 0x00};
		// Continues with the next trailer.
		static constexpr int trailer_pattern[] = {
			0x48, 0x8B, 0x8B, 0x58, 0x10, 0x00, 0x00, 0x48, 0x85, 0xC9, 0x74, any, 0x41, 0x0F, 0x28, 0xC8, 0xE8, any,
			any, any, any};
		code_section section;
		return find_code_section(module, section) && find_unique(section, wheels_pattern)
			&& find_unique(section, travel_pattern) && find_unique(section, damping_pattern)
			&& find_unique(section, top_pattern) && find_unique(section, bottom_pattern)
			&& find_unique(section, front_pattern) && find_unique(section, trailer_pattern);
	}

	// Checks the offset and the values of the state of the entrance doors of a bus.
	inline bool are_entrance_doors_supported(const HMODULE module)
	{
		// Starts to open them if they are closed or closing.
		static constexpr int open_pattern[] = {
			0x8B, 0x83, 0x44, 0x02, 0x00, 0x00, 0x40, 0x84, 0xF6, 0x0F, 0x84, any, any, any, any, 0x85, 0xC0, 0x74,
			any, 0x83, 0xF8, 0x03, 0x0F, 0x85, any, any, any, any, 0x48, 0x8B, 0x43, 0x18, 0xC7, 0x83, 0x44, 0x02,
			0x00, 0x00, 0x01, 0x00, 0x00, 0x00};
		// Completes the movement.
		static constexpr int finish_pattern[] = {
			0x8B, 0x87, 0x44, 0x02, 0x00, 0x00, 0x83, 0xF8, 0x01, 0x75, any, 0xC7, 0x87, 0x44, 0x02, 0x00, 0x00, 0x02,
			0x00, 0x00, 0x00, 0xEB, any, 0x83, 0xF8, 0x03, 0x75, any, 0x89, 0x9F, 0x44, 0x02, 0x00, 0x00};
		code_section section;
		return find_code_section(module, section) && find_unique(section, open_pattern) && find_unique(section, finish_pattern);
	}

	template <typename value_type>
	value_type read(const std::uint8_t *const address)
	{
		return *reinterpret_cast<const value_type *>(address);
	}

	// Checks the offsets that are used to access the console variables.
	inline bool are_variables_supported(const code_section &section)
	{
		// Returns the number of a variable and reads it from its text if it has changed.
		static constexpr int link_pattern[] = {
			0x80, 0xBB, 0x16, 0x01, 0x00, 0x00, 0x00, 0x75, 0x61, 0x48, 0x8B, 0x83, 0x20, 0x01, 0x00, 0x00,
			0x48, 0x8B, 0xD3, 0x48, 0x85, 0xC0, 0x74, 0x1B};
		static constexpr int value_pattern[] = {
			0x80, 0xBA, 0xA1, 0x00, 0x00, 0x00, 0x00, 0xB8, 0xB1, 0x00, 0x00, 0x00, 0xB9, 0x28, 0x00, 0x00, 0x00,
			0x0F, 0x44, 0xC8, 0x48, 0x03, 0xCA, 0x33, 0xD2, 0xE8, any, any, any, any, 0xF2, 0x0F, 0x5A, 0xC0,
			0xC6, 0x83, 0x16, 0x01, 0x00, 0x00, 0x01, 0xF3, 0x0F, 0x11, 0x83, 0x18, 0x01, 0x00, 0x00};
		return find_unique(section, link_pattern) && find_unique(section, value_pattern);
	}

	// Returns the variable with the shifting mode of the automatic gearbox, or null.
	inline std::uint8_t *find_shift_mode(const HMODULE module)
	{
		// Shows the name of the mode after it was switched with a key.
		static constexpr int name_pattern[] = {
			0x48, 0x8D, 0x0D, any, any, any, any, 0xE8, any, any, any, any, 0x0F, 0x57, 0xC9, 0x0F, 0x2F, 0xC1,
			0x77, 0x05, 0x45, 0x33, 0xD2, 0xEB, 0x23, 0x0F, 0x2F, 0x05, any, any, any, any,
			0x77, 0x08, 0x41, 0xBA, 0x01, 0x00, 0x00, 0x00};
		code_section section;
		if (!find_code_section(module, section))
		{
			return nullptr;
		}
		const std::uint8_t *const match = find_unique(section, name_pattern);
		if (!match || !are_variables_supported(section))
		{
			return nullptr;
		}
		std::uint8_t *const variable = const_cast<std::uint8_t *>(resolve_relative(match + 3));
		return std::strcmp(reinterpret_cast<const char *>(variable + 0x08), "g_adaptive_shift") == 0 ? variable : nullptr;
	}

	// The game saves the text of the variable, but calculates with a number that it reads
	// from the text only once. Returns that number and the one of the text.
	inline bool read_variable(const std::uint8_t *const variable, float &value, float &saved)
	{
		__try
		{
			// Another variable would be used instead.
			if (read<const std::uint8_t *>(variable + 0x120))
			{
				return false;
			}
			const std::size_t text = read<std::uint8_t>(variable + 0xA1) != 0 ? 0x28 : 0xB1;
			saved = static_cast<float>(std::atof(reinterpret_cast<const char *>(variable + text)));
			value = read<std::uint8_t>(variable + 0x116) != 0 ? read<float>(variable + 0x118) : saved;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The text of a variable, for the ones that are no numbers.
	inline bool is_variable_text(const std::uint8_t *const variable, const char *const text)
	{
		__try
		{
			return !read<const std::uint8_t *>(variable + 0x120) && std::strcmp(reinterpret_cast<const char *>(variable
				+ (read<std::uint8_t>(variable + 0xA1) != 0 ? 0x28 : 0xB1)), text) == 0;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The console variables that the widgets and the menu need.
	struct widget_variables
	{
		// 0 = kilometers, 1 = miles.
		const std::uint8_t *miles = nullptr;
		// The index of the currency, 0 = euro in ETS2 and US dollar in ATS.
		const std::uint8_t *currency = nullptr;
		// The text is kg, lb (with long tons), lb_short or lb_only.
		const std::uint8_t *weight = nullptr;
		// 0 = Celsius, 1 = Fahrenheit.
		const std::uint8_t *fahrenheit = nullptr;
		// 0 = bar, 1 = psi.
		const std::uint8_t *psi = nullptr;
		// 0 = liters, 1 = gallons of the USA, 2 = gallons of the United Kingdom.
		const std::uint8_t *volume = nullptr;
		// 0 = depends on the other units, 1 and 2 = miles per gallon as above, 3 = kilometers per liter.
		const std::uint8_t *consumption = nullptr;
		// Not 0 if the driver gets tired.
		const std::uint8_t *fatigue = nullptr;
		// Not 0 if the breaks in the driving time are simulated.
		const std::uint8_t *mandatory_break = nullptr;
		// The distance of the adaptive cruise control in meters, or 0.
		const std::uint8_t *following_distance = nullptr;
		// 0 = off, 1 = the lane assistant warns, 2 = it also corrects the direction.
		const std::uint8_t *lane_assistant = nullptr;
		// Not 0 if a bus uses up the reserve of its schedule little by little.
		const std::uint8_t *gradual_schedule = nullptr;
	};

	// Searches for the variables by their names, which are stored within them.
	inline bool find_widget_variables(const HMODULE module, widget_variables &result)
	{
		code_section code;
		code_section data;
		if (!find_code_section(module, code) || !are_variables_supported(code) || !find_section(module, ".data", data))
		{
			return false;
		}
		const std::pair<const char *, const std::uint8_t **> names[] = {{"g_mph", &result.miles},
			{"g_currency", &result.currency}, {"g_pounds", &result.weight}, {"g_fahrenheit", &result.fahrenheit},
			{"g_psi", &result.psi}, {"g_gallon", &result.volume}, {"g_mpg", &result.consumption}, {"g_fatigue", &result.fatigue}, {"g_mandatory_break", &result.mandatory_break},
			{"g_acc", &result.following_distance}, {"g_lane_assistant", &result.lane_assistant},
			{"g_bus_gradual_schedule", &result.gradual_schedule}};
		constexpr std::size_t name_offset = 0x08;
		constexpr std::size_t variable_size = 0x128;
		constexpr std::size_t alignment = 8;
		__try
		{
			for (std::size_t offset = 0; offset + variable_size <= data.size; offset += alignment)
			{
				const char *const text = reinterpret_cast<const char *>(data.begin + offset + name_offset);
				if (text[0] != 'g' || text[1] != '_')
				{
					continue;
				}
				for (const auto &name : names)
				{
					if (std::strcmp(text, name.first) == 0)
					{
						if (*name.second)
						{
							return false;
						}
						*name.second = data.begin + offset;
					}
				}
			}
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
		return result.miles && result.currency && result.weight && result.fahrenheit && result.psi && result.volume
			&& result.consumption && result.fatigue && result.mandatory_break && result.following_distance
			&& result.lane_assistant && result.gradual_schedule;
	}

	// Checks the offset for the lane assistant that steers by itself. Requires the addresses found by find_addresses.
	inline bool is_active_lane_assistant_supported(const HMODULE module, const addresses &source)
	{
		// Switches it on or off after its key was pressed.
		static constexpr int switch_pattern[] = {
			0x0F, 0xB6, 0x87, 0x4D, 0x02, 0x00, 0x00, 0x0F, 0xB6, 0xC8, 0xC0, 0xE9, 0x05, 0xF6, 0xD1, 0xC0,
			0xE1, 0x05, 0x32, 0xC8, 0x80, 0xE1, 0x20, 0x32, 0xC8, 0x88, 0x8F, 0x4D, 0x02, 0x00, 0x00, 0xF6,
			0xC1, 0x20};
		code_section section;
		return find_code_section(module, section) && is_cabin_supported(section, source) && find_unique(section, switch_pattern);
	}

	inline bool is_active_lane_assistant_on(const addresses &source)
	{
		__try
		{
			const std::uint8_t *const game = read<const std::uint8_t *>(source.game_pointer);
			const std::uint8_t *const player = game ? read<const std::uint8_t *>(game + 0x31B0) : nullptr;
			// The highest bit is only set while the object exists.
			return player && (read<std::uint32_t>(player + 0x08) & 0x80000000) != 0 && (player[0x24D] & 0x20) != 0;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Checks the offsets of the lights that are lit. Requires the addresses found by find_addresses.
	inline bool is_low_beam_supported(const HMODULE module, const addresses &source)
	{
		// Switches the low beam on if the electricity is on and if it is selected or needed by the automatic headlights.
		static constexpr int lit_pattern[] = {
			0x80, 0xBB, 0xBC, 0x01, 0x00, 0x00, 0x00, 0x74, any, 0xF6, 0x83, 0x4D, 0x02, 0x00, 0x00, 0x01,
			0x75, any, 0x40, 0x84, 0xFF, 0x74, any, 0x48, 0x8B, 0x43, 0x18, 0x83, 0x88, 0xA0, 0x02, 0x00,
			0x00, 0x02};
		code_section section;
		return find_code_section(module, section) && is_cabin_supported(section, source) && find_unique(section, lit_pattern);
	}

	// Whether the low beam of the player's vehicle really shines. Also false without a vehicle.
	inline bool is_low_beam_lit(const addresses &source)
	{
		__try
		{
			const std::uint8_t *const game = read<const std::uint8_t *>(source.game_pointer);
			const std::uint8_t *const player = game ? read<const std::uint8_t *>(game + 0x31B0) : nullptr;
			// The highest bit is only set while the object exists.
			const std::uint8_t *const actor = player && (read<std::uint32_t>(player + 0x08) & 0x80000000) != 0
				? read<const std::uint8_t *>(player + 0x18) : nullptr;
			return actor && (read<std::uint32_t>(actor + 0x2A0) & 0x02) != 0;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Checks the offsets of the view from inside or outside. Requires the addresses found by find_addresses.
	inline bool is_view_supported(const HMODULE module, const addresses &source)
	{
		// Keeps the new view and then shows or hides each widget of the game.
		static constexpr int change_pattern[] = {
			0x0F, 0xB6, 0xFA, 0x4C, 0x8B, 0xE1, 0x40, 0x38, 0xB9, 0x29, 0x02, 0x00, 0x00, 0x74};
		// The selection of a camera begins with the objects of the player.
		static constexpr int player_pattern[] = {
			0x48, 0x8B, 0x3D, any, any, any, any, 0x4D, 0x8B, 0xF0, 0x44, 0x0F, 0xB6, 0xFA, 0x48, 0x8B,
			0xBF, 0xB0, 0x31, 0x00, 0x00, 0x48, 0x85, 0xFF, 0x74, 0x0E, 0x8B, 0x47, 0x08, 0xC1, 0xE8, 0x1F,
			0x84, 0xC0, 0x74, 0x04, 0xB0, 0x01, 0xEB, 0x02, 0x32, 0xC0, 0x84, 0xC0, 0x0F, 0x84, any, any,
			any, any, 0x48, 0x8B, 0x7F, 0x30};
		// Its end reports the kind of the camera to the widgets of the game, 0 is a camera inside.
		static constexpr int camera_pattern[] = {
			0x39, 0x6B, 0x14, 0x48, 0x8B, 0x47, 0x50, 0x0F, 0x94, 0xC2, 0x48, 0x85, 0xC0, 0x74, 0x0E, 0x8B,
			0x40, 0x08, 0xC1, 0xE8, 0x1F, 0x84, 0xC0, 0x74, 0x04, 0xB0, 0x01, 0xEB, 0x02, 0x32, 0xC0, 0x84,
			0xC0, 0x74, 0x09, 0x48, 0x8B, 0x4F, 0x50, 0xE8};
		constexpr std::ptrdiff_t change_offset = 0x0C;
		constexpr std::ptrdiff_t camera_offset = 0x137;
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const change = find_unique(section, change_pattern);
		const std::uint8_t *const player = find_unique(section, player_pattern);
		const std::uint8_t *const camera = find_unique(section, camera_pattern);
		return change && player && camera == player + camera_offset && resolve_relative(player + 3) == source.game_pointer
			&& resolve_relative(camera + std::size(camera_pattern)) == change - change_offset;
	}

	// Reads the view that the game itself uses for its widgets. Returns false if there is none, for example without a vehicle.
	inline bool read_view(const addresses &source, bool &inside)
	{
		__try
		{
			// The highest bit is only set while the object exists.
			const auto existing = [](const std::uint8_t *const object)
			{
				return object && (read<std::uint32_t>(object + 0x08) & 0x80000000) != 0 ? object : nullptr;
			};
			const std::uint8_t *const game = read<const std::uint8_t *>(source.game_pointer);
			const std::uint8_t *const player = game ? existing(read<const std::uint8_t *>(game + 0x31B0)) : nullptr;
			const std::uint8_t *const display = player ? existing(read<const std::uint8_t *>(player + 0x30)) : nullptr;
			const std::uint8_t *const widgets = display ? existing(read<const std::uint8_t *>(display + 0x50)) : nullptr;
			if (!widgets || widgets[0x229] > 1)
			{
				return false;
			}
			inside = widgets[0x229] == 1;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	struct engine_brake_state
	{
		// The key is held or the switch is on, or the game uses the brake automatically.
		bool active = false;
		// The selected step. It is kept while the brake is off, and 0 if none was selected.
		int level = 0;
		int steps = 0;
	};

	// Checks the offsets of the engine brake. Requires the addresses found by find_addresses.
	inline bool is_engine_brake_supported(const HMODULE module, const addresses &source)
	{
		// Selects a step, which is limited to the number of steps of the engine.
		static constexpr int select_pattern[] = {
			0x48, 0x8B, 0x41, 0x18, 0x48, 0x8B, 0xF9, 0x8B, 0xDA, 0x48, 0x8B, 0x88, 0x40, 0x10, 0x00, 0x00,
			0xE8, any, any, any, any, 0x4C, 0x8D, 0x44, 0x24, 0x68, 0x0F, 0x57, 0xD2, 0x4C, 0x8D, 0x98,
			0x74, 0x02, 0x00, 0x00, 0x41, 0x3B, 0x1B, 0x0F, 0xB6, 0x9F, 0xCE, 0x01, 0x00, 0x00, 0x4D, 0x0F,
			0x43, 0xC3, 0x45, 0x8B, 0x08, 0x44, 0x89, 0x8F, 0xD0, 0x01, 0x00, 0x00, 0x84, 0xDB, 0x0F, 0x84,
			0xA8, 0x00, 0x00, 0x00, 0x45, 0x85, 0xC9, 0x0F, 0x84, 0x9F, 0x00, 0x00, 0x00, 0x41, 0x8B, 0x13,
			0x85, 0xD2, 0x0F, 0x84, 0x94, 0x00, 0x00, 0x00, 0x4C, 0x8B, 0x90, 0x88, 0x02, 0x00, 0x00, 0x4D,
			0x85, 0xD2, 0x75, 0x24, 0x0F, 0xB6, 0x88, 0x70, 0x02, 0x00, 0x00};
		// Shows the step on a display of the vehicle.
		static constexpr int display_pattern[] = {
			0x48, 0x8B, 0x4F, 0x28, 0x44, 0x38, 0xA9, 0xCD, 0x01, 0x00, 0x00, 0x75, 0x1C, 0x44, 0x38, 0xA9,
			0xCE, 0x01, 0x00, 0x00, 0x75, 0x13, 0x48, 0x8B, 0x47, 0x30, 0x44, 0x0F, 0x2F, 0x80, 0xA4, 0x14,
			0x00, 0x00, 0x72, 0x05, 0x40, 0x32, 0xF6, 0xEB, 0x03, 0x40, 0xB6, 0x01, 0x44, 0x8B, 0x89, 0xD0,
			0x01, 0x00, 0x00, 0x45, 0x85, 0xC9};
		// Returns the data of the engine.
		static constexpr int data_pattern[] = {
			0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x41, 0x38, 0x48, 0x8B,
			0xF9, 0x48, 0x85, 0xC0, 0x74, 0x19, 0x8B, 0x50, 0x08, 0xC1, 0xEA, 0x1F, 0x84, 0xD2, 0x74, 0x0F};
		code_section section;
		if (!find_code_section(module, section) || !is_cabin_supported(section, source) || !find_unique(section, display_pattern))
		{
			return false;
		}
		const std::uint8_t *const select = find_unique(section, select_pattern);
		const std::uint8_t *const data = find_unique(section, data_pattern);
		return select && data && resolve_relative(select + 17) == data;
	}

	// Returns false without a vehicle or if its engine has no brake.
	inline bool read_engine_brake(const addresses &source, engine_brake_state &result)
	{
		__try
		{
			// The highest bit is only set while the object exists.
			const auto exists = [](const std::uint8_t *const object)
			{
				return object && (read<std::uint32_t>(object + 0x08) & 0x80000000) != 0;
			};
			const std::uint8_t *const game = read<const std::uint8_t *>(source.game_pointer);
			const std::uint8_t *const player = game ? read<const std::uint8_t *>(game + 0x31B0) : nullptr;
			const std::uint8_t *const actor = exists(player) ? read<const std::uint8_t *>(player + 0x18) : nullptr;
			const std::uint8_t *const part = actor ? read<const std::uint8_t *>(actor + 0x1040) : nullptr;
			const std::uint8_t *const data = part ? read<const std::uint8_t *>(part + 0x38) : nullptr;
			if (!exists(data))
			{
				return false;
			}
			const std::uint32_t steps = read<std::uint32_t>(data + 0x274);
			const std::uint32_t level = read<std::uint32_t>(player + 0x1D0);
			// The strengths of the steps can be defined one by one instead of the switch for the brake.
			const bool has_brake = data[0x270] != 0 || read<std::uint64_t>(data + 0x288) > 0;
			// More steps do not exist. Protects against wrong numbers.
			constexpr std::uint32_t most_steps = 20;
			if (!has_brake || steps == 0 || steps > most_steps || level > steps)
			{
				return false;
			}
			result.active = player[0x1CD] != 0 || player[0x1CE] != 0 || read<float>(actor + 0x14A4) > 0;
			result.level = static_cast<int>(level);
			result.steps = static_cast<int>(steps);
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Changes only the number.
	inline bool write_variable(std::uint8_t *const variable, const float value)
	{
		__try
		{
			*reinterpret_cast<float *>(variable + 0x118) = value;
			variable[0x116] = 1;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Finds the function that selects a stage of the wipers and checks the offsets that are used to
	// access their speeds. Requires the addresses found by find_part_addresses.
	inline bool find_wiper_addresses(const HMODULE module, addresses &result)
	{
		static constexpr int select_pattern[] = {
			0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x41, 0x18, 0x8B, 0xFA,
			0x48, 0x8B, 0xD9, 0x48, 0x8D, 0x0D, any, any, any, any, 0x48, 0x8B, 0x90, 0xF8, 0x01, 0x00,
			0x00, 0x48, 0x8B, 0x52, 0x38, 0xE8, any, any, any, any, 0x48, 0x85, 0xC0, 0x74, 0x0C, 0x48,
			0x8B, 0x90, 0xF8, 0x0F, 0x00, 0x00, 0x48, 0xFF, 0xC2, 0xEB, 0x05, 0xBA, 0x02, 0x00, 0x00, 0x00,
			0x8D, 0x42, 0xFF, 0x3B, 0xC7, 0x0F, 0x42, 0xF8, 0x39, 0xBB, 0x30, 0x02, 0x00, 0x00, 0x74, 0x2D,
			0x33, 0xD2, 0x89, 0xBB, 0x30, 0x02, 0x00, 0x00, 0x48, 0x8B, 0xCB, 0xC7, 0x83, 0x60, 0x02, 0x00,
			0x00, 0x00, 0x00, 0x00, 0x00, 0xE8, any, any, any, any};
		// Reads the duration and the pause of a stage.
		static constexpr int duration_pattern[] = {
			0x48, 0x3B, 0xB0, 0xF8, 0x0F, 0x00, 0x00, 0x73, 0x14, 0x48, 0x8D, 0x88, 0xE8, 0x0F, 0x00, 0x00,
			0x8B, 0xD6, 0xE8, any, any, any, any, 0xF3, 0x0F, 0x10, 0x00};
		static constexpr int pause_pattern[] = {
			0x48, 0x3B, 0x98, 0xF8, 0x0F, 0x00, 0x00, 0x73, 0x1D, 0x48, 0x8D, 0x88, 0xE8, 0x0F, 0x00, 0x00,
			0x8B, 0xD3, 0xE8, any, any, any, any, 0x48, 0x8B, 0x5C, 0x24, 0x20, 0xF3, 0x0F, 0x10, 0x40,
			0x04, 0x48, 0x83, 0xC4, 0x28, 0xC3};
		// Replaces the first stage by the one for the rain if the option is on.
		static constexpr int sensor_pattern[] = {
			0x83, 0xBB, 0x30, 0x02, 0x00, 0x00, 0x01, 0xBD, 0x02, 0x00, 0x00, 0x00, 0x0F, 0x85, any, any,
			any, any, 0x48, 0x8D, 0x0D, any, any, any, any, 0xE8, any, any, any, any, 0x85, 0xC0,
			0x0F, 0x84, any, any, any, any};
		// Selects the text of a variable, in the function called above.
		static constexpr int text_pattern[] = {
			0x0F, 0xB6, 0x9E, 0xA1, 0x00, 0x00, 0x00, 0xE8, any, any, any, any, 0x84, 0xDB, 0xB9, 0x28,
			0x00, 0x00, 0x00, 0xC7, 0x00, 0x00, 0x00, 0x00, 0x00, 0xB8, 0xB1, 0x00, 0x00, 0x00, 0x0F, 0x44,
			0xC8, 0x45, 0x33, 0xC0, 0x48, 0x03, 0xCE, 0x33, 0xD2, 0xE8, any, any, any, any};
		code_section section;
		if (!result.find_part || !find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const select = find_unique(section, select_pattern);
		const std::uint8_t *const sensor = find_unique(section, sensor_pattern);
		const std::uint8_t *const text = find_unique(section, text_pattern);
		if (!select || resolve_relative(select + 38) != result.find_part || !find_unique(section, duration_pattern)
			|| !find_unique(section, pause_pattern) || !sensor || !text || resolve_relative(sensor + 26) + 0x7F != text)
		{
			return false;
		}
		const std::uint8_t *const variable = resolve_relative(sensor + 21);
		if (std::strcmp(reinterpret_cast<const char *>(variable + 0x08), "g_rain_sensor") != 0)
		{
			return false;
		}
		result.interior_type = resolve_relative(select + 22);
		result.set_wipers = select;
		result.rain_sensor = variable;
		return true;
	}

	// Finds the function that shows the lights on the dashboard, and checks the offsets of the auxiliary lights in it.
	inline bool find_auxiliary_lights(const HMODULE module, addresses &result)
	{
		static constexpr int refresh_pattern[] = {
			0x48, 0x83, 0xEC, 0x28, 0x48, 0x89, 0x5C, 0x24, 0x30, 0xBA, 0x04, 0x00, 0x00, 0x00, 0x48, 0x8B,
			0xD9, 0x48, 0x8B, 0x49, 0x20, 0x44, 0x0F, 0xB6, 0x83, 0x4C, 0x02, 0x00, 0x00, 0x41, 0xC0, 0xE8,
			0x06, 0x41, 0x80, 0xE0, 0x01, 0x80, 0xBB, 0xBC, 0x01, 0x00, 0x00, 0x00, 0x0F, 0x84, any, any,
			any, any, 0x48, 0x89, 0x74, 0x24, 0x38, 0x48, 0x89, 0x7C, 0x24, 0x20, 0xE8, any, any, any,
			any, 0xF6, 0x83, 0x4D, 0x02, 0x00, 0x00, 0x01};
		// Reads whether the lights are mounted and selected, first the ones at the front and then the ones on the roof.
		static constexpr int mounted_pattern[] = {
			0x48, 0x8B, 0x4B, 0x18, 0x80, 0xB9, 0xBF, 0x14, 0x00, 0x00, 0x00, 0x74, 0x12, 0x8B, 0x83, 0x50,
			0x02, 0x00, 0x00, 0xC1, 0xE8, 0x03, 0xA8, 0x01, 0x74, 0x05, 0x40, 0xB7, 0x01, 0xEB, 0x03, 0x40,
			0x32, 0xFF, 0x80, 0xB9, 0xBE, 0x14, 0x00, 0x00, 0x00, 0x74, 0x12, 0x8B, 0x83, 0x50, 0x02, 0x00,
			0x00, 0xC1, 0xE8, 0x04, 0xA8, 0x01, 0x74, 0x05, 0x40, 0xB6, 0x01, 0xEB, 0x03};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const refresh = find_unique(section, refresh_pattern);
		const std::uint8_t *const mounted = find_unique(section, mounted_pattern);
		if (!refresh || mounted != refresh + 0xDD)
		{
			return false;
		}
		result.refresh_lights = refresh;
		return true;
	}

	// Returns the address of the game's list of input subsystems, or null.
	inline const std::uint8_t *find_input_subsystems(const HMODULE module)
	{
		// Informs the first subsystem that the window has received the focus.
		static constexpr int pattern[] = {
			0x84, 0xDB, 0x75, any, 0x48, 0x83, 0x3D, any, any, any, any, 0x00, 0x74, any,
			0x33, 0xD2, 0xE8, any, any, any, any, 0x48, 0x83, 0x38, 0x00, 0x74};

		code_section section;
		if (!find_code_section(module, section))
		{
			return nullptr;
		}
		const std::uint8_t *const match = find_unique(section, pattern);
		// The code compares the number of subsystems, which follows the pointer to the
		// list. The operand is followed by a constant of one byte.
		return match ? resolve_relative(match + 7) + 1 - sizeof(void *) : nullptr;
	}

	inline bool is_input_device(const std::uint8_t *const object, const char *const name)
	{
		return std::strcmp(read<const char *>(object + 0x30), name) == 0;
	}

	// Returns the number of controllers the game reads through DirectInput. Several
	// subsystems have a keyboard and a mouse, so the right one is recognized by its name.
	inline std::size_t read_controllers(const std::uint8_t *const subsystems,
		input_device (&devices)[max_input_devices])
	{
		using pointer = const std::uint8_t *;
		__try
		{
			const pointer list = subsystems ? read<pointer>(subsystems) : nullptr;
			const std::uint64_t subsystem_count = list ? read<std::uint64_t>(subsystems + 8) : 0;
			for (std::uint64_t index = 0; index < subsystem_count && index < 32; ++index)
			{
				__try
				{
					const pointer subsystem = read<pointer>(list + index * sizeof(pointer));
					if (std::strcmp(read<const char *>(subsystem + 0x18), "di8") != 0)
					{
						continue;
					}
					const pointer objects = read<pointer>(subsystem + 0x50);
					const std::uint64_t count = read<std::uint64_t>(subsystem + 0x58);
					// Its first two devices are always the keyboard and the mouse.
					if (!objects || count < 2 || count > max_input_devices
						|| !is_input_device(read<pointer>(objects), "keyboard")
						|| !is_input_device(read<pointer>(objects + sizeof(pointer)), "mouse"))
					{
						return 0;
					}
					std::size_t found = 0;
					for (std::uint64_t device = 2; device < count; ++device)
					{
						const pointer object = read<pointer>(objects + device * sizeof(pointer));
						void *const direct_input = object ? read<void *>(object + 0x338) : nullptr;
						if (direct_input)
						{
							devices[found].object = object;
							devices[found].direct_input = direct_input;
							++found;
						}
					}
					return found;
				}
				__except (EXCEPTION_EXECUTE_HANDLER)
				{
					// The other subsystems have a different structure.
				}
			}
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
		}
		return 0;
	}

	// Returns false if no game is loaded or a pointer is not readable.
	inline bool read_state(const addresses &source, state &result)
	{
		using pointer = const std::uint8_t *;
		__try
		{
			const pointer game = read<pointer>(source.game_pointer);
			const pointer economy = read<pointer>(source.economy_pointer);
			if (!game || !economy)
			{
				return false;
			}
			const pointer environment = read<pointer>(game + 0x998);
			if (!environment)
			{
				return false;
			}

			result.economy_minutes = read<std::uint32_t>(economy + 0x19C);
			result.environment_minutes = read<std::uint32_t>(environment + 0x3E80);
			result.current_weather = read<std::uint32_t>(environment + 0x3E78);
			result.target_weather = read<std::uint32_t>(environment + 0x3E7C);
			result.skybox_available = false;

			const pointer climate = read<pointer>(environment + 0x2AB8);
			if (!climate || !(read<std::uint32_t>(climate + 8) & 0x80000000u))
			{
				return true;
			}
			// Each weather type has its own profiles and selected skybox indices.
			const pointer profiles = climate + (result.current_weather == 0 ? 0xD0 : 0x120);
			if (read<std::uint64_t>(profiles + 0x10) == 0 || read<std::uint64_t>(profiles + 0x38) == 0)
			{
				return true;
			}
			const pointer first_profile = read<pointer>(read<pointer>(profiles + 0x08));
			result.skybox_index = read<std::uint64_t>(read<pointer>(profiles + 0x30));
			result.skybox_count = read<std::uint64_t>(first_profile + 0x3C8);
			result.skybox_available = true;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The climates of the regions. The next one is only set while the sky changes to it.
	struct climates
	{
		const std::uint8_t *current = nullptr;
		const std::uint8_t *next = nullptr;
	};

	struct float_list
	{
		float *values = nullptr;
		std::size_t count = 0;
	};

	// The values of the sky for one height of the sun. The lists contain one value for
	// every skybox.
	struct sky_profile
	{
		bool bad_weather = false;
		// In degrees Celsius.
		float_list temperature;
		float_list rain;
		float_list snow;
	};

	constexpr std::size_t max_sky_profiles = 256;
	constexpr std::size_t max_skyboxes = 256;

	// Returns false if no game is loaded.
	inline bool read_climates(const addresses &source, climates &result)
	{
		using pointer = const std::uint8_t *;
		__try
		{
			const pointer game = read<pointer>(source.game_pointer);
			const pointer environment = game ? read<pointer>(game + 0x998) : nullptr;
			if (!environment)
			{
				return false;
			}
			const pointer current = read<pointer>(environment + 0x2AB8);
			const pointer next = read<pointer>(environment + 0x2AC0);
			// The game does not use a climate without this flag.
			result.current = current && (read<std::uint32_t>(current + 8) & 0x80000000u) ? current : nullptr;
			result.next = next && (read<std::uint32_t>(next + 8) & 0x80000000u) ? next : nullptr;
			return result.current != nullptr;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The temperature that belongs to the current sky, in degrees Celsius.
	inline bool read_temperature(const addresses &source, float &result)
	{
		using pointer = const std::uint8_t *;
		__try
		{
			const pointer game = read<pointer>(source.game_pointer);
			const pointer environment = game ? read<pointer>(game + 0x998) : nullptr;
			if (!environment)
			{
				return false;
			}
			result = read<float>(environment + 0x4014);
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Returns the number of profiles for both weather types, or 0 if one of them is not
	// readable.
	inline std::size_t read_sky_profiles(const std::uint8_t *const climate, sky_profile (&result)[max_sky_profiles])
	{
		using pointer = const std::uint8_t *;
		__try
		{
			std::size_t found = 0;
			for (const std::size_t offset : {std::size_t{0xD0}, std::size_t{0x120}})
			{
				const pointer list = read<pointer>(climate + offset + 0x08);
				const std::uint64_t count = read<std::uint64_t>(climate + offset + 0x10);
				if (!list || count == 0 || count > max_sky_profiles - found)
				{
					return 0;
				}
				for (std::uint64_t index = 0; index < count; ++index)
				{
					const pointer profile = read<pointer>(list + index * sizeof(pointer));
					sky_profile &entry = result[found++];
					entry.bad_weather = offset == 0x120;
					entry.temperature = {read<float *>(profile + 0x398), read<std::size_t>(profile + 0x3A0)};
					entry.rain = {read<float *>(profile + 0x550), read<std::size_t>(profile + 0x558)};
					entry.snow = {read<float *>(profile + 0x5F0), read<std::size_t>(profile + 0x5F8)};
					const std::size_t skyboxes = entry.temperature.count;
					if (skyboxes == 0 || skyboxes > max_skyboxes || entry.rain.count != skyboxes
						|| entry.snow.count != skyboxes || !entry.temperature.values || !entry.rain.values
						|| !entry.snow.values)
					{
						return 0;
					}
				}
			}
			return found;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return 0;
		}
	}

	// In meters. The game replaces detailed models with simple ones between start and end.
	struct vegetation_distances
	{
		float tree_start = 0;
		float tree_end = 0;
		float grass_start = 0;
		float grass_end = 0;
	};

	// The data are the ones from def/game_data.sii.
	inline bool read_vegetation(const addresses &source, const std::uint8_t *&data, vegetation_distances &result)
	{
		using pointer = const std::uint8_t *;
		__try
		{
			const pointer game = read<pointer>(source.game_pointer);
			data = game ? read<pointer>(game + 0x70) : nullptr;
			if (!data)
			{
				return false;
			}
			result.tree_start = read<float>(data + 0x130);
			result.grass_start = read<float>(data + 0x134);
			result.tree_end = read<float>(data + 0x13C);
			result.grass_end = read<float>(data + 0x140);
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	inline bool write_vegetation(const addresses &source, const vegetation_distances &distances)
	{
		__try
		{
			std::uint8_t *const game = read<std::uint8_t *>(source.game_pointer);
			std::uint8_t *const data = game ? read<std::uint8_t *>(game + 0x70) : nullptr;
			if (!data)
			{
				return false;
			}
			*reinterpret_cast<float *>(data + 0x130) = distances.tree_start;
			*reinterpret_cast<float *>(data + 0x134) = distances.grass_start;
			*reinterpret_cast<float *>(data + 0x13C) = distances.tree_end;
			*reinterpret_cast<float *>(data + 0x140) = distances.grass_end;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The game has two more entries that belong to no real mirror.
	constexpr int mirror_count = 7;

	struct mirror_values
	{
		// In degrees, for flat mirrors and cameras.
		float fov[mirror_count]{};
		// For mirrors with a real reflection: width and height in meters, and the angles in
		// radians by which the picture is extended to the left, right, bottom and top.
		float sizes[mirror_count][2]{};
		float extensions[mirror_count][4]{};
	};

	// Finds the values from def/game_data.sii and def/mirror_data.sii. Accesses memory without
	// protection.
	inline bool find_mirror_data(const addresses &source, float *&fov, float *&sizes, float *&extensions)
	{
		using pointer = const std::uint8_t *;
		const pointer game = read<pointer>(source.game_pointer);
		const pointer data = game ? read<pointer>(game + 0x70) : nullptr;
		const pointer mirror_data = game ? read<pointer>(game + 0xA0) : nullptr;
		if (!data || !mirror_data || read<std::uint64_t>(data + 0x48) < mirror_count
			|| read<std::uint64_t>(mirror_data + 0x20) < mirror_count
			|| read<std::uint64_t>(mirror_data + 0x48) < mirror_count)
		{
			return false;
		}
		fov = read<float *>(data + 0x40);
		sizes = read<float *>(mirror_data + 0x18);
		extensions = read<float *>(mirror_data + 0x40);
		return fov && sizes && extensions;
	}

	inline bool read_mirrors(const addresses &source, mirror_values &result)
	{
		__try
		{
			float *fov = nullptr;
			float *sizes = nullptr;
			float *extensions = nullptr;
			if (!find_mirror_data(source, fov, sizes, extensions))
			{
				return false;
			}
			std::memcpy(result.fov, fov, sizeof(result.fov));
			std::memcpy(result.sizes, sizes, sizeof(result.sizes));
			std::memcpy(result.extensions, extensions, sizeof(result.extensions));
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Changes the data for new mirrors and the mirrors of the current vehicle. Mirrors that do
	// not use the previous values are kept, because the vehicle defines its own ones.
	inline bool write_mirrors(const addresses &source, const mirror_values &previous, const mirror_values &values)
	{
		using pointer = std::uint8_t *;
		__try
		{
			float *fov = nullptr;
			float *sizes = nullptr;
			float *extensions = nullptr;
			if (!find_mirror_data(source, fov, sizes, extensions))
			{
				return false;
			}
			std::memcpy(fov, values.fov, sizeof(values.fov));
			std::memcpy(sizes, values.sizes, sizeof(values.sizes));
			std::memcpy(extensions, values.extensions, sizeof(values.extensions));

			const pointer player = read<pointer>(read<pointer>(source.game_pointer) + 0x31B0);
			// The highest bit is set as long as the object exists.
			const pointer vehicle = player && read<std::uint32_t>(player + 0x08) >> 31 ? read<pointer>(player + 0x20) : nullptr;
			const pointer list = vehicle ? read<pointer>(vehicle + 0x13B0) : nullptr;
			if (!list || read<std::uint64_t>(vehicle + 0x13B8) < mirror_count)
			{
				return true;
			}
			for (int index = 0; index < mirror_count; ++index)
			{
				const pointer mirror = read<pointer>(list + index * sizeof(pointer));
				if (!mirror || !(read<std::uint32_t>(mirror + 0x08) >> 31))
				{
					continue;
				}
				if (read<float>(mirror + 0x20) == previous.fov[index])
				{
					std::memcpy(mirror + 0x20, &values.fov[index], sizeof(float));
				}
				if (std::memcmp(mirror + 0x500, previous.sizes[index], sizeof(previous.sizes[index])) == 0
					&& std::memcmp(mirror + 0x508, previous.extensions[index], sizeof(previous.extensions[index])) == 0)
				{
					std::memcpy(mirror + 0x500, values.sizes[index], sizeof(values.sizes[index]));
					std::memcpy(mirror + 0x508, values.extensions[index], sizeof(values.extensions[index]));
				}
			}
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Copies values from or to the memory of the game.
	inline bool copy_floats(float *const target, const float *const source, const std::size_t count)
	{
		__try
		{
			std::memcpy(target, source, count * sizeof(float));
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Low, high, front, roof, and front and roof beam together.
	constexpr int beam_count = 5;
	// Red, green and blue of the light, its reflections and the light around it. They also
	// contain the brightness.
	constexpr int beam_color_parts = 9;

	struct headlight_beam
	{
		// Pitch, heading and roll of the left and the right lamp, in degrees.
		float direction[6];
		float colors[beam_color_parts];
		float bias;
		// In meters.
		float range;
		// In degrees.
		float angle;
		float aspect;
		// Of the second light directly in front of the vehicle: brightness, place, direction, bias, range, angle and aspect ratio.
		float near_light[8];
	};

	// The values up to the second light are next to each other in the game as well.
	static_assert(offsetof(headlight_beam, colors) == 0x18 && offsetof(headlight_beam, bias) == 0x3C
		&& offsetof(headlight_beam, range) == 0x40 && offsetof(headlight_beam, aspect) == 0x48
		&& offsetof(headlight_beam, near_light) == 0x4C);

	struct headlight_values
	{
		headlight_beam beams[beam_count];
		// Of the left and the right lamp, in degrees, positive is up. The game adds the one of the beam.
		float pitch[2];
	};

	// Accesses memory without protection.
	inline void copy_headlights(const std::uint8_t *const data, headlight_values &result)
	{
		for (int index = 0; index < beam_count; ++index)
		{
			const std::uint8_t *const beam = data + 0x1E8 + index * 0xB8;
			std::memcpy(&result.beams[index], beam, offsetof(headlight_beam, near_light));
			std::memcpy(result.beams[index].near_light, beam + 0x70, sizeof(result.beams[index].near_light));
		}
		result.pitch[0] = read<float>(data + 0x1D0);
		result.pitch[1] = read<float>(data + 0x1DC);
	}

	// Finds the data of the headlights that are installed in the player's vehicle. Returns false
	// without a vehicle, or if the game has not used its headlights yet.
	inline bool read_headlights(const addresses &source, std::uint8_t *&data, const std::uint8_t *&type,
		headlight_values &result)
	{
		__try
		{
			const std::uint8_t *const game = read<const std::uint8_t *>(source.game_pointer);
			const std::uint8_t *const player = game ? read<const std::uint8_t *>(game + 0x31B0) : nullptr;
			data = player ? read<std::uint8_t *>(player + 0x1E50) : nullptr;
			// The highest bit is only set while the object exists.
			if (!data || (read<std::uint32_t>(data + 0x08) & 0x80000000) == 0)
			{
				return false;
			}
			type = read<const std::uint8_t *>(data);
			copy_headlights(data, result);
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	inline bool write_headlights(std::uint8_t *const data, const headlight_values &values)
	{
		__try
		{
			for (int index = 0; index < beam_count; ++index)
			{
				std::uint8_t *const beam = data + 0x1E8 + index * 0xB8;
				std::memcpy(beam, &values.beams[index], offsetof(headlight_beam, near_light));
				std::memcpy(beam + 0x70, values.beams[index].near_light, sizeof(values.beams[index].near_light));
			}
			*reinterpret_cast<float *>(data + 0x1D0) = values.pitch[0];
			*reinterpret_cast<float *>(data + 0x1DC) = values.pitch[1];
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Restores the values without a vehicle, unless the game has removed the data or changed
	// the values in the meantime.
	inline bool restore_headlights(std::uint8_t *const data, const std::uint8_t *const type,
		const headlight_values &written, const headlight_values &original)
	{
		__try
		{
			headlight_values values;
			if (read<const std::uint8_t *>(data) != type)
			{
				return false;
			}
			copy_headlights(data, values);
			return std::memcmp(&values, &written, sizeof(values)) == 0 && write_headlights(data, original);
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Red, green and blue. They also contain the brightness.
	struct lamp_color
	{
		float parts[3];
	};

	// Finds the lamp setup of the player's vehicle and its color of the daytime running lights.
	// Shared means that it is the one for all vehicles without their own setup. Returns false
	// without a vehicle.
	inline bool read_daytime_color(const addresses &source, std::uint8_t *&setup, const std::uint8_t *&type, bool &shared,
		lamp_color &result)
	{
		using pointer = const std::uint8_t *;
		__try
		{
			const pointer game = read<pointer>(source.game_pointer);
			const pointer player = game ? read<pointer>(game + 0x31B0) : nullptr;
			const pointer actor = player ? read<pointer>(player + 0x18) : nullptr;
			const pointer lamps = actor ? read<pointer>(actor + 0x1620) : nullptr;
			if (!lamps)
			{
				return false;
			}
			setup = read<std::uint8_t *>(lamps + 0x1F8);
			shared = !setup;
			if (shared)
			{
				setup = read<std::uint8_t *>(source.lamp_setup_pointer);
			}
			// The highest bit is only set while the object exists.
			if (!setup || (read<std::uint32_t>(setup + 0x08) & 0x80000000) == 0)
			{
				return false;
			}
			type = read<pointer>(setup);
			result = read<lamp_color>(setup + 0xA4);
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	inline bool write_daytime_color(std::uint8_t *const setup, const lamp_color &color)
	{
		__try
		{
			*reinterpret_cast<lamp_color *>(setup + 0xA4) = color;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Restores the color without a vehicle, unless the game has removed the data or changed the
	// color in the meantime.
	inline bool restore_daytime_color(std::uint8_t *const setup, const std::uint8_t *const type,
		const lamp_color &written, const lamp_color &original)
	{
		__try
		{
			if (read<const std::uint8_t *>(setup) != type || std::memcmp(setup + 0xA4, &written, sizeof(written)) != 0)
			{
				return false;
			}
			*reinterpret_cast<lamp_color *>(setup + 0xA4) = original;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Finds the data of the cabin of the player's vehicle and the brightness of the daytime running
	// lights while the low beam is on, from 0 to 1. All vehicles with the same cabin share the
	// data. Returns false without a vehicle.
	inline bool read_daytime_brightness(const addresses &source, std::uint8_t *&data, const std::uint8_t *&type,
		float &result)
	{
		using pointer = const std::uint8_t *;
		__try
		{
			const pointer game = read<pointer>(source.game_pointer);
			const pointer player = game ? read<pointer>(game + 0x31B0) : nullptr;
			const pointer actor = player ? read<pointer>(player + 0x18) : nullptr;
			const pointer part = actor ? read<pointer>(actor + 0x1050) : nullptr;
			data = part ? read<std::uint8_t *>(part + 0x38) : nullptr;
			// The highest bit is only set while the object exists.
			if (!data || (read<std::uint32_t>(data + 0x08) & 0x80000000) == 0)
			{
				return false;
			}
			type = read<pointer>(data);
			result = read<float>(data + 0x3C0);
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	inline bool write_daytime_brightness(std::uint8_t *const data, const float brightness)
	{
		__try
		{
			*reinterpret_cast<float *>(data + 0x3C0) = brightness;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Restores the brightness without a vehicle, unless the game has removed the data or changed
	// the brightness in the meantime.
	inline bool restore_daytime_brightness(std::uint8_t *const data, const std::uint8_t *const type, const float written,
		const float original)
	{
		__try
		{
			if (read<const std::uint8_t *>(data) != type || read<float>(data + 0x3C0) != written)
			{
				return false;
			}
			*reinterpret_cast<float *>(data + 0x3C0) = original;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The truck stores its fuel as a fraction of the capacity. The fuel used most
	// recently is kept separately in the pending value until the game subtracts it.
	struct fuel_values
	{
		float *fraction = nullptr;
		float pending = 0;
		float capacity = 0;
		bool electric = false;
	};

	// Returns false if the player has no truck or a pointer is not readable.
	inline bool find_fuel_values(const addresses &source, fuel_values &result)
	{
		using pointer = const std::uint8_t *;
		using function = pointer(__fastcall *)();
		if (!source.get_game)
		{
			return false;
		}
		__try
		{
			const pointer game = reinterpret_cast<function>(reinterpret_cast<std::uintptr_t>(source.get_game))();
			const pointer player = game ? read<pointer>(game + 0x31B0) : nullptr;
			const pointer truck = player ? read<pointer>(player + 0x18) : nullptr;
			const pointer vehicle = truck ? read<pointer>(truck + 0x1F8) : nullptr;
			if (!vehicle)
			{
				return false;
			}
			result.fraction = reinterpret_cast<float *>(const_cast<std::uint8_t *>(vehicle + 0x1C0));
			result.pending = read<float>(truck + 0x1158);
			result.capacity = read<float>(vehicle + 0x190);
			result.electric = read<std::uint32_t>(vehicle + 0x198) == 2;
			const float fraction = *result.fraction + result.pending;
			// The game calculates the capacity when it is first needed, until then it is negative.
			return result.capacity > 0 && result.capacity < 100000 && fraction > -0.01f && fraction < 1.01f;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	inline bool read_fuel(const addresses &source, fuel_state &result)
	{
		fuel_values values;
		if (!find_fuel_values(source, values))
		{
			return false;
		}
		const float amount = (*values.fraction + values.pending) * values.capacity;
		result.amount = amount < 0 ? 0 : amount > values.capacity ? values.capacity : amount;
		result.capacity = values.capacity;
		result.electric = values.electric;
		result.vehicle = values.fraction;
		return true;
	}

	// Fills the tank up to the given amount, but never beyond its capacity.
	// Does not remove fuel.
	inline bool refuel(const addresses &source, const float amount)
	{
		fuel_values values;
		if (!(amount > 0) || !find_fuel_values(source, values))
		{
			return false;
		}
		float fraction = amount / values.capacity - values.pending;
		// The menu works with whole liters, which must not leave a full tank slightly empty.
		if (fraction > 1 || amount > values.capacity - 0.5f)
		{
			fraction = 1;
		}
		if (fraction <= *values.fraction)
		{
			return false;
		}
		*values.fraction = fraction;
		return true;
	}

	// Lowers the level to the given amount, which can be zero. Does not add fuel.
	inline bool drain(const addresses &source, const float amount)
	{
		fuel_values values;
		if (!(amount >= 0) || !find_fuel_values(source, values))
		{
			return false;
		}
		float fraction = amount / values.capacity - values.pending;
		fraction = fraction < 0 ? 0 : fraction;
		if (fraction >= *values.fraction)
		{
			return false;
		}
		*values.fraction = fraction;
		return true;
	}

	constexpr int max_trailers = 16;

	// Every vehicle knows the function that repairs it completely. Accesses memory
	// without protection, like the other functions that take a vehicle.
	inline bool is_vehicle(std::uint8_t *const vehicle, const std::uint8_t *const repair_function)
	{
		return vehicle && read<const std::uint8_t *>(read<std::uint8_t *>(vehicle) + 0x68) == repair_function;
	}

	inline std::uint8_t *find_truck(const addresses &source)
	{
		using pointer = std::uint8_t *;
		const pointer game = read<pointer>(source.game_pointer);
		const pointer player = game ? read<pointer>(game + 0x31B0) : nullptr;
		const pointer actor = player ? read<pointer>(player + 0x18) : nullptr;
		const pointer vehicle = actor ? read<pointer>(actor + 0x1F8) : nullptr;
		return is_vehicle(vehicle, source.repair_truck) ? vehicle : nullptr;
	}

	inline std::uint8_t *find_connected_trailer(const addresses &source)
	{
		using pointer = std::uint8_t *;
		const pointer game = read<pointer>(source.game_pointer);
		const pointer player = game ? read<pointer>(game + 0x31B0) : nullptr;
		const pointer actor = player ? read<pointer>(player + 0xC8) : nullptr;
		const pointer vehicle = actor ? read<pointer>(actor + 0x1F8) : nullptr;
		return is_vehicle(vehicle, source.repair_trailer) ? vehicle : nullptr;
	}

	// The trailer that belongs to the job, even if it is not connected.
	inline std::uint8_t *find_job_trailer(const addresses &source)
	{
		using pointer = std::uint8_t *;
		const pointer economy = read<pointer>(source.economy_pointer);
		const pointer owner = economy ? read<pointer>(economy + 0x18) : nullptr;
		const pointer job = owner && read<std::uint32_t>(owner + 0x98) == 0 ? read<pointer>(owner + 0xA0) : nullptr;
		const pointer vehicle = job && (read<std::uint32_t>(job + 8) & 0x80000000u) ? read<pointer>(job + 0x48) : nullptr;
		return is_vehicle(vehicle, source.repair_trailer) ? vehicle : nullptr;
	}

	// The game stores which type of vehicle is assigned to the player: 0 is a truck,
	// 1 a bus and 2 a car, and 3 is none. Requires the addresses found by find_repair_addresses,
	// whose patterns contain the offset. Returns a truck if there is no vehicle or if no game is loaded.
	inline vehicle_class read_vehicle_class(const addresses &source)
	{
		using pointer = const std::uint8_t *;
		__try
		{
			const pointer economy = read<pointer>(source.economy_pointer);
			const pointer owner = economy ? read<pointer>(economy + 0x18) : nullptr;
			const std::uint32_t type = owner ? read<std::uint32_t>(owner + 0x98) : 0;
			return type == 1 ? vehicle_class::bus : type == 2 ? vehicle_class::car : vehicle_class::truck;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return vehicle_class::truck;
		}
	}

	// Finds the function that opens the screen of a workshop. Requires the addresses found by find_addresses.
	inline bool find_workshop_addresses(const HMODULE module, addresses &result)
	{
		// The part for workshops of the function that is called when the player confirms an area.
		static constexpr int open_pattern[] = {
			0x48, 0x8B, 0x05, any, any, any, any, 0x48, 0x8B, 0x88, 0x30, 0x2B, 0x00, 0x00, 0x48, 0x85, 0xC9,
			0x74, 0x0E, 0x48, 0x8B, 0x01, 0xFF, 0x90, 0xE8, 0x00, 0x00, 0x00, 0x44, 0x8B, 0xF8, 0xEB, 0x03,
			0x45, 0x33, 0xFF, 0x49, 0x8B, 0x8C, 0x24, 0xB0, 0x00, 0x00, 0x00, 0x48, 0x8D, 0x93, any, any, any, any,
			0x49, 0x63, 0xC7, 0x4C, 0x8D, 0x05, any, any, any, any, 0x48, 0x8D, 0x14, 0xC2, 0xE8, any, any, any, any,
			0x49, 0x8B, 0x4C, 0x24, 0x18};
		// Checks whether the screen for managing the garages can be opened.
		static constexpr int unlocked_pattern[] = {
			0x48, 0x8B, 0x0D, any, any, any, any, 0x48, 0x8D, 0x95, 0x40, 0x15, 0x00, 0x00,
			0x48, 0x89, 0xBD, 0x40, 0x15, 0x00, 0x00, 0xE8, any, any, any, any, 0x84, 0xC0, 0x74, 0x1C,
			0x4C, 0x8B, 0x85, 0x68, 0x04, 0x00, 0x00};
		code_section section;
		if (!result.game_pointer || !find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const open = find_unique(section, open_pattern);
		const std::uint8_t *const unlocked = find_unique(section, unlocked_pattern);
		if (!open || !unlocked || resolve_relative(open + 3) != result.game_pointer)
		{
			return false;
		}
		// The list of the names is relative to the start of the module.
		std::int32_t screens = 0;
		std::memcpy(&screens, open + 47, sizeof(screens));
		result.workshop_screens = reinterpret_cast<const std::uint8_t *>(module) + screens;
		result.empty_text = resolve_relative(open + 57);
		result.open_screen = resolve_relative(open + 66);
		result.screens_pointer = resolve_relative(unlocked + 3);
		result.is_screen_unlocked = resolve_relative(unlocked + 22);
		return true;
	}

	// Opens a screen of the game and pauses it, with the name as in the game. Accesses memory without protection.
	inline bool open_game_screen(const addresses &source, const char *const *const screen)
	{
		using text = const char *const *;
		auto *const mode = read<std::uint8_t *>(read<const std::uint8_t *>(source.game_pointer) + 0x2B30);
		auto *const opener = mode ? read<std::uint8_t *>(mode + 0xB0) : nullptr;
		auto *const screens = read<std::uint8_t *>(source.screens_pointer);
		// The game would be paused without a screen if it is locked.
		if (!opener || !screens
			|| !reinterpret_cast<bool (*)(std::uint8_t *, text)>(source.is_screen_unlocked)(screens, screen))
		{
			return false;
		}
		reinterpret_cast<void (*)(std::uint8_t *, text, text)>(source.open_screen)(opener, screen,
			reinterpret_cast<text>(source.empty_text));
		return true;
	}

	// Opens the screen that the game shows in a workshop. The player does not have to be in one.
	inline bool open_workshop(const addresses &source)
	{
		using text = const char *const *;
		__try
		{
			if (!source.open_screen || !find_truck(source))
			{
				return false;
			}
			const auto *const economy = read<const std::uint8_t *>(source.economy_pointer);
			const auto *const owner = economy ? read<const std::uint8_t *>(economy + 0x18) : nullptr;
			// Truck, bus and car. Without a vehicle there is no screen.
			const std::uint32_t vehicle = owner ? read<std::uint32_t>(owner + 0x98) : 3;
			return vehicle <= 2 && open_game_screen(source, reinterpret_cast<text>(source.workshop_screens) + vehicle);
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	inline std::uint8_t *next_trailer(const addresses &source, std::uint8_t *const trailer)
	{
		std::uint8_t *const next = read<std::uint8_t *>(trailer + 0x1B8);
		return is_vehicle(next, source.repair_trailer) ? next : nullptr;
	}

	// Accesses memory without protection. Longer texts are cut off.
	inline void copy_text(const std::uint8_t *const source, char (&result)[max_text_length])
	{
		std::size_t length = 0;
		while (source && source[length] != 0 && length < max_text_length - 1)
		{
			result[length] = static_cast<char>(source[length]);
			++length;
		}
		result[length] = 0;
	}

	// Returns false without a truck or if a pointer is not readable. Texts that a part does
	// not have are empty.
	inline bool read_part_texts(const addresses &source, part_texts &result)
	{
		using pointer = const std::uint8_t *;
		if (!source.find_part)
		{
			return false;
		}
		__try
		{
			const pointer truck = find_truck(source);
			const pointer parts = truck ? read<pointer>(truck + 0x38) : nullptr;
			if (!parts)
			{
				return false;
			}
			const auto find_part = reinterpret_cast<pointer (*)(pointer, pointer)>(source.find_part);
			const auto copy_name = [&](const pointer type, const part_text text)
			{
				const pointer part = find_part(type, parts);
				copy_text(part ? read<pointer>(part + 0x18) : nullptr, result.texts[static_cast<int>(text)]);
			};
			copy_name(source.chassis_type, part_text::chassis);
			copy_name(source.cabin_type, part_text::cabin);
			copy_name(source.transmission_type, part_text::transmission);
			// The power, the torque and its range are the additional texts of the engine.
			const pointer engine = find_part(source.engine_type, parts);
			const std::uint64_t count = engine ? read<std::uint64_t>(engine + 0x60) : 0;
			for (int index = 0; index < 3; ++index)
			{
				copy_text(static_cast<std::uint64_t>(index) < count
						? read<pointer>(read<pointer>(engine + 0x58) + index * 0x20 + 8) : nullptr,
					result.texts[static_cast<int>(part_text::power) + index]);
			}
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// In seconds. The pause is after each movement of the wipers to the other side and back.
	struct wiper_speed
	{
		float duration = 0;
		float pause = 0;
	};

	constexpr std::uint32_t max_wiper_stages = 8;

	struct wiper_values
	{
		// The data of the interior with the speeds. All vehicles with the same interior share it.
		std::uint8_t *data = nullptr;
		const std::uint8_t *type = nullptr;
		std::uint32_t stages = 0;
		wiper_speed speeds[max_wiper_stages];
		// 0 is off, 1 the first stage.
		std::uint32_t selected = 0;
		bool rain_sensor = false;
	};

	// Returns false without a vehicle or if its interior does not define the speeds.
	inline bool read_wipers(const addresses &source, wiper_values &result)
	{
		using pointer = std::uint8_t *;
		if (!source.set_wipers)
		{
			return false;
		}
		__try
		{
			const pointer truck = find_truck(source);
			const pointer parts = truck ? read<pointer>(truck + 0x38) : nullptr;
			if (!parts)
			{
				return false;
			}
			const auto find_part = reinterpret_cast<pointer (*)(const std::uint8_t *, pointer)>(source.find_part);
			result.data = find_part(source.interior_type, parts);
			const pointer speeds = result.data ? read<pointer>(result.data + 0xFF0) : nullptr;
			const std::uint64_t count = result.data ? read<std::uint64_t>(result.data + 0xFF8) : 0;
			if (!speeds || count == 0 || count > max_wiper_stages)
			{
				return false;
			}
			result.type = read<pointer>(result.data);
			result.stages = static_cast<std::uint32_t>(count);
			std::memcpy(result.speeds, speeds, result.stages * sizeof(wiper_speed));
			result.selected = read<std::uint32_t>(read<pointer>(read<pointer>(source.game_pointer) + 0x31B0) + 0x230);
			const std::size_t text = read<std::uint8_t>(source.rain_sensor + 0xA1) != 0 ? 0x28 : 0xB1;
			result.rain_sensor = std::atoi(reinterpret_cast<const char *>(source.rain_sensor + text)) != 0;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The index of the first stage is 0.
	inline bool write_wiper_speed(std::uint8_t *const data, const std::uint32_t index, const wiper_speed &speed)
	{
		__try
		{
			if (index >= read<std::uint64_t>(data + 0xFF8))
			{
				return false;
			}
			std::memcpy(read<std::uint8_t *>(data + 0xFF0) + index * sizeof(speed), &speed, sizeof(speed));
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Restores the speed without a vehicle, unless the game has removed the data or changed the speed
	// in the meantime.
	inline bool restore_wiper_speed(std::uint8_t *const data, const std::uint8_t *const type, const std::uint32_t index,
		const wiper_speed &written, const wiper_speed &original)
	{
		__try
		{
			return read<const std::uint8_t *>(data) == type && index < read<std::uint64_t>(data + 0xFF8)
				&& std::memcmp(read<std::uint8_t *>(data + 0xFF0) + index * sizeof(written), &written, sizeof(written)) == 0
				&& write_wiper_speed(data, index, original);
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Shortens the current pause of the wipers if it is longer.
	inline bool limit_wiper_pause(const addresses &source, const float longest)
	{
		__try
		{
			if (!find_truck(source))
			{
				return false;
			}
			std::uint8_t *const player = read<std::uint8_t *>(read<std::uint8_t *>(source.game_pointer) + 0x31B0);
			if (read<float>(player + 0x260) > longest)
			{
				*reinterpret_cast<float *>(player + 0x260) = longest;
			}
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Selects a stage like the keys of the game, also with the sound and the movement of the lever.
	inline bool select_wiper_stage(const addresses &source, const std::uint32_t stage)
	{
		__try
		{
			if (!source.set_wipers || !find_truck(source))
			{
				return false;
			}
			std::uint8_t *const player = read<std::uint8_t *>(read<std::uint8_t *>(source.game_pointer) + 0x31B0);
			reinterpret_cast<void (*)(std::uint8_t *, std::uint32_t)>(source.set_wipers)(player, stage);
			return read<std::uint32_t>(player + 0x230) == stage;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	struct auxiliary_light
	{
		// The vehicle has accessories with lamps at this place.
		bool mounted = false;
		// They are only lit together with the low beam.
		bool selected = false;
	};

	struct auxiliary_lights
	{
		auxiliary_light front;
		auxiliary_light roof;
	};

	// Returns false without a vehicle.
	inline bool read_auxiliary_lights(const addresses &source, auxiliary_lights &result)
	{
		__try
		{
			if (!source.refresh_lights || !find_truck(source))
			{
				return false;
			}
			const std::uint8_t *const player = read<std::uint8_t *>(read<std::uint8_t *>(source.game_pointer) + 0x31B0);
			const std::uint8_t *const actor = read<std::uint8_t *>(player + 0x18);
			const std::uint32_t selected = read<std::uint32_t>(player + 0x250);
			result.front = {read<std::uint8_t>(actor + 0x14BF) != 0, (selected & 0x08) != 0};
			result.roof = {read<std::uint8_t>(actor + 0x14BE) != 0, (selected & 0x10) != 0};
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Switches the lights like the menu of the game for the lights, which also switches the low beam on with them.
	inline bool switch_auxiliary_light(const addresses &source, const bool roof, const bool on)
	{
		__try
		{
			auxiliary_lights lights;
			if (!read_auxiliary_lights(source, lights) || !(roof ? lights.roof : lights.front).mounted)
			{
				return false;
			}
			std::uint8_t *const player = read<std::uint8_t *>(read<std::uint8_t *>(source.game_pointer) + 0x31B0);
			auto &selected = *reinterpret_cast<std::uint32_t *>(player + 0x250);
			const std::uint32_t mask = roof ? 0x10 : 0x08;
			selected = on ? selected | mask : selected & ~mask;
			if (on)
			{
				// The parking lights and the low beam.
				player[0x24C] |= 0x40;
				player[0x24D] |= 0x01;
			}
			reinterpret_cast<void (*)(std::uint8_t *)>(source.refresh_lights)(player);
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The visible part of the picture with the map, from 0 to 1.
	struct map_section
	{
		float left = 0;
		float right = 0;
		float bottom = 0;
		float top = 0;
	};

	struct map_view
	{
		float *section = nullptr;
		map_section values;
		// The window of the display that shows the map.
		std::uint8_t *window = nullptr;
	};

	constexpr int max_maps = 16;

	// Returns the inside of the cabin, or null. Accesses memory without protection.
	inline std::uint8_t *find_cabin(const addresses &source)
	{
		using pointer = std::uint8_t *;
		const pointer game = read<pointer>(source.game_pointer);
		const pointer player = game ? read<pointer>(game + 0x31B0) : nullptr;
		// The highest bit is set as long as the object exists.
		return player && read<std::uint32_t>(player + 0x08) >> 31 ? read<pointer>(player + 0x20) : nullptr;
	}

	constexpr int max_ambient_lights = 128;

	// The diffuse and the specular color. They also contain the brightness.
	struct ambient_colors
	{
		lamp_color parts[2];
	};

	struct ambient_light
	{
		std::uint8_t *data = nullptr;
		const std::uint8_t *type = nullptr;
		ambient_colors colors;
	};

	// Adds the lights of the ambient lighting from a list of accessories. Accesses memory without
	// protection.
	inline void find_ambient_lights(const std::uint8_t *const accessories, ambient_light (&result)[max_ambient_lights],
		int &count)
	{
		using pointer = std::uint8_t *;
		// The name of the slot, intlight_bgr, as the game stores it.
		constexpr std::uint64_t ambient_slot = 0x5E36FF15C3C9517B;
		constexpr std::uint64_t max_accessories = 1024;
		const pointer first = read<pointer>(accessories + 0x08);
		const std::uint64_t accessory_count = read<std::uint64_t>(accessories + 0x10);
		for (std::uint64_t index = 0; first && accessory_count <= max_accessories && index < accessory_count; ++index)
		{
			const pointer accessory = first + index * 0x30;
			const pointer model = read<std::uint64_t>(accessory) == ambient_slot ? read<pointer>(accessory + 0x10) : nullptr;
			if (!model)
			{
				continue;
			}
			const pointer *const lights = read<const pointer *>(model + 0x320);
			const std::uint64_t light_count = read<std::uint64_t>(model + 0x328);
			for (std::uint64_t light = 0; lights && light < light_count && count < max_ambient_lights; ++light)
			{
				const pointer data = lights[light];
				// The highest bit is only set while the object exists.
				if (data && read<std::uint32_t>(data + 0x08) >> 31)
				{
					result[count++] = {data, read<const std::uint8_t *>(data), read<ambient_colors>(data + 0x124)};
				}
			}
		}
	}

	// Finds the lights of the ambient lighting in the player's vehicle. The game shows other ones
	// inside than outside. Returns their number, or -1 without a vehicle.
	inline int read_ambient_lights(const addresses &source, ambient_light (&result)[max_ambient_lights])
	{
		__try
		{
			const std::uint8_t *const cabin = find_cabin(source);
			const std::uint8_t *const actor = cabin ? read<const std::uint8_t *>(cabin + 0x118) : nullptr;
			if (!actor)
			{
				return -1;
			}
			int count = 0;
			find_ambient_lights(cabin + 0x12B0, result, count);
			find_ambient_lights(actor + 0x790, result, count);
			return count;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return -1;
		}
	}

	// Changes the colors, unless the game has removed the light or changed them in the meantime.
	inline bool write_ambient_light(const ambient_light &light, const ambient_colors &colors)
	{
		__try
		{
			if (read<const std::uint8_t *>(light.data) != light.type || !(read<std::uint32_t>(light.data + 0x08) >> 31)
				|| std::memcmp(light.data + 0x124, &light.colors, sizeof(light.colors)) != 0)
			{
				return false;
			}
			*reinterpret_cast<ambient_colors *>(light.data + 0x124) = colors;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	constexpr int max_beacons = 256;

	// Adds the beacons from a list of accessories. The game marks every light with its purpose, so the slot and the model do
	// not matter. Accesses memory without protection.
	inline void find_beacons(const std::uint8_t *const list, const std::size_t entry_size, const std::size_t model_offset,
		const std::uint8_t *const switched_on, ambient_light (&result)[max_beacons], int &count)
	{
		using pointer = std::uint8_t *;
		constexpr std::uint32_t beacon_purpose = 0x200;
		constexpr std::uint64_t max_accessories = 1024;
		constexpr std::uint64_t max_lights = 1024;
		const pointer first = read<pointer>(list + 0x08);
		const std::uint64_t accessory_count = read<std::uint64_t>(list + 0x10);
		for (std::uint64_t index = 0; first && accessory_count <= max_accessories && index < accessory_count; ++index)
		{
			const pointer model = read<pointer>(first + index * entry_size + model_offset);
			const pointer *const lights = model ? read<const pointer *>(model + 0x320) : nullptr;
			const std::uint64_t light_count = model ? read<std::uint64_t>(model + 0x328) : 0;
			for (std::uint64_t light = 0; lights && light_count <= max_lights && light < light_count && count < max_beacons; ++light)
			{
				const pointer data = lights[light];
				// The highest bit is only set while the object exists. Other objects, such as license plates, do not refer
				// to the lights of the vehicle.
				if (data && read<std::uint32_t>(data + 0x08) >> 31 && read<const std::uint8_t *>(data + 0x238) == switched_on
					&& read<std::uint32_t>(data + 0x230) & beacon_purpose)
				{
					result[count++] = {data, read<const std::uint8_t *>(data), read<ambient_colors>(data + 0x124)};
				}
			}
		}
	}

	// Finds the beacons of the player's vehicle. Returns their number, or -1 without a vehicle.
	inline int read_beacons(const addresses &source, ambient_light (&result)[max_beacons])
	{
		__try
		{
			const std::uint8_t *const cabin = find_cabin(source);
			const std::uint8_t *const actor = cabin ? read<const std::uint8_t *>(cabin + 0x118) : nullptr;
			if (!actor)
			{
				return -1;
			}
			int count = 0;
			find_beacons(cabin + 0x12B0, 0x30, 0x10, actor + 0x2A0, result, count);
			find_beacons(actor + 0x790, 0x30, 0x10, actor + 0x2A0, result, count);
			// Small accessories that are mounted on other ones, for example on the grill.
			find_beacons(actor + 0x7B8, 0x18, 0x08, actor + 0x2A0, result, count);
			return count;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return -1;
		}
	}

	// The number of a texture that does not exist.
	constexpr std::uint16_t no_texture = 0x3FFF;

	// Where own lights are attached to the player's vehicle, and the low beam that they follow.
	struct lamp_mounting
	{
		// The part of the vehicle that carries its lamps. The axes are the ones of the vehicle: right, up and back.
		std::uint8_t *carrier = nullptr;
		std::uint8_t *owner = nullptr;
		// In meters, the center between the headlights and the distance between them.
		float center[3] = {};
		float space = 0;
		// Diffuse and specular color. They also contain the brightness.
		lamp_color colors[2] = {};
		// In meters.
		float range = 0;
		// The texture with the shape of the beam, or no_texture.
		std::uint16_t mask = no_texture;
	};

	// Returns false without a vehicle, or if it has no lamps or its headlights are not used yet.
	inline bool read_lamp_mounting(const addresses &source, lamp_mounting &result)
	{
		using pointer = std::uint8_t *;
		constexpr std::uint64_t max_accessories = 1024;
		constexpr std::uint64_t max_lights = 1024;
		constexpr int max_depth = 16;
		__try
		{
			const pointer cabin = find_cabin(source);
			const pointer player = cabin ? read<pointer>(read<pointer>(source.game_pointer) + 0x31B0) : nullptr;
			const pointer actor = player ? read<pointer>(player + 0x18) : nullptr;
			const pointer headlights = player ? read<pointer>(player + 0x1E50) : nullptr;
			if (!actor || !headlights || !(read<std::uint32_t>(headlights + 0x08) >> 31))
			{
				return false;
			}
			std::memcpy(result.center, headlights + 0x1C0, sizeof(result.center));
			result.space = read<float>(headlights + 0x1CC);
			const pointer low_beam = headlights + 0x1E8;
			std::memcpy(result.colors, low_beam + 0x18, sizeof(result.colors));
			result.range = read<float>(low_beam + 0x40);
			result.mask = read<std::uint16_t>(low_beam + 0x4C) & no_texture;

			const pointer first = read<pointer>(actor + 0x790 + 0x08);
			const std::uint64_t accessory_count = read<std::uint64_t>(actor + 0x790 + 0x10);
			for (std::uint64_t index = 0; first && accessory_count <= max_accessories && index < accessory_count; ++index)
			{
				const pointer model = read<pointer>(first + index * 0x30 + 0x10);
				const pointer *const lights = model ? read<const pointer *>(model + 0x320) : nullptr;
				const std::uint64_t light_count = model ? read<std::uint64_t>(model + 0x328) : 0;
				for (std::uint64_t light = 0; lights && light_count <= max_lights && light < light_count; ++light)
				{
					const pointer data = lights[light];
					if (!data || read<const std::uint8_t *>(data) != source.vehicle_light_type
						|| !(read<std::uint32_t>(data + 0x08) >> 31))
					{
						continue;
					}
					pointer carrier = read<pointer>(data + 0x10 + 0x40);
					for (int depth = 0; carrier && depth < max_depth && read<pointer>(carrier + 0x40); ++depth)
					{
						carrier = read<pointer>(carrier + 0x40);
					}
					const pointer owner = read<pointer>(source.object_owners
						+ (read<std::uint32_t>(data + 0x08) >> 25 & 3) * sizeof(pointer));
					if (carrier && !read<pointer>(carrier + 0x40) && owner)
					{
						result.carrier = carrier;
						result.owner = owner;
						return true;
					}
				}
			}
			return false;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	struct own_light
	{
		// In meters, relative to the carrier.
		float position[3];
		// A quaternion with the real part first. The light shines forward without a rotation.
		float rotation[4];
		lamp_color colors[2];
		float range;
		// In degrees. The light is brightest within the inner angle.
		float inner_angle;
		float outer_angle;
		std::uint16_t mask;
	};

	// Only for objects that the plugin has created and still uses.
	inline bool is_own_light(const addresses &source, const std::uint8_t *const light)
	{
		return light && read<const std::uint8_t *>(light) == source.vehicle_light_type && read<std::uint32_t>(light + 0x08) >> 31;
	}

	// Removes the light from the world. The game deletes it when nothing uses it anymore.
	inline void remove_own_light(const addresses &source, std::uint8_t *const light)
	{
		__try
		{
			if (!is_own_light(source, light))
			{
				return;
			}
			// It can only be in the lists of the world while the game has one.
			if (read<const std::uint8_t *>(source.game_pointer))
			{
				reinterpret_cast<void (*)(std::uint8_t *)>(read<std::uintptr_t>(source.vehicle_light_type + 0x08))(light);
			}
			// When the game quits, it deletes the light after the graphics are gone, and would crash when it releases the mask.
			reinterpret_cast<void (*)(std::uint8_t *, std::uint32_t)>(
				reinterpret_cast<std::uintptr_t>(source.assign_mask))(light + 0x13C, no_texture);
			constexpr long user_mask = 0x1FFFFFF;
			if ((InterlockedDecrement(reinterpret_cast<volatile long *>(light + 0x08)) & user_mask) == 0)
			{
				reinterpret_cast<void (*)(std::uint8_t *)>(reinterpret_cast<std::uintptr_t>(source.release_object))(light);
			}
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
		}
	}

	// The light is off at first. Returns null if the game could not create it.
	inline std::uint8_t *create_own_light(const addresses &source, const lamp_mounting &mounting, const own_light &values)
	{
		__try
		{
			std::uint8_t *const light = reinterpret_cast<std::uint8_t *(*)(std::uint8_t *)>(
				reinterpret_cast<std::uintptr_t>(source.create_light))(mounting.owner);
			if (!light)
			{
				return nullptr;
			}
			// The plugin uses the object, so the game does not delete it.
			InterlockedIncrement(reinterpret_cast<volatile long *>(light + 0x08));
			const auto set = [light](const std::size_t offset, const float value)
			{
				*reinterpret_cast<float *>(light + offset) = value;
			};
			// A cone that shines in one direction.
			*reinterpret_cast<std::uint32_t *>(light + 0x110) = 1;
			set(0x168, values.range);
			set(0x16C, -1);
			set(0x174, values.inner_angle);
			set(0x178, values.outer_angle);
			// Visible from every distance, because it always belongs to the player's vehicle.
			set(0x184, 1000000);
			set(0x188, 1000000);
			light[0x199] = 1;
			// The sphere that contains the lit area.
			set(0x1A8, 0);
			set(0x1AC, values.range);
			std::memcpy(light + 0x30, values.position, sizeof(values.position));
			std::memcpy(light + 0x40, values.rotation, sizeof(values.rotation));
			reinterpret_cast<void (*)(std::uint8_t *, std::uint32_t)>(
				reinterpret_cast<std::uintptr_t>(source.assign_mask))(light + 0x13C, values.mask);
			// This also calculates its place in the world again.
			reinterpret_cast<void (*)(std::uint8_t *, std::uint8_t *)>(
				reinterpret_cast<std::uintptr_t>(source.set_parent))(light + 0x10, mounting.carrier);
			return light;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return nullptr;
		}
	}

	// The game detaches the light when it removes the vehicle.
	inline bool is_attached(const addresses &source, const std::uint8_t *const light, const std::uint8_t *const carrier)
	{
		__try
		{
			return is_own_light(source, light) && read<const std::uint8_t *>(light + 0x10 + 0x40) == carrier;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Call once per picture. Changes everything except the position and the mask. The game fades the light within the given time in
	// seconds. Returns false if it is not possible, and whether the light is still visible.
	inline bool update_own_light(const addresses &source, std::uint8_t *const light, const bool on, const float fade_time,
		const own_light &values, bool &visible)
	{
		__try
		{
			if (!is_own_light(source, light) || !read<const std::uint8_t *>(source.game_pointer))
			{
				return false;
			}
			light[0x198] = on ? 1 : 0;
			*reinterpret_cast<float *>(light + 0x104) = fade_time;
			std::memcpy(light + 0x124, values.colors, sizeof(values.colors));
			*reinterpret_cast<float *>(light + 0x168) = values.range;
			*reinterpret_cast<float *>(light + 0x174) = values.inner_angle;
			*reinterpret_cast<float *>(light + 0x178) = values.outer_angle;
			*reinterpret_cast<float *>(light + 0x1AC) = values.range;
			if (std::memcmp(light + 0x40, values.rotation, sizeof(values.rotation)) != 0)
			{
				std::memcpy(light + 0x40, values.rotation, sizeof(values.rotation));
				// The parent stays the same, but the game calculates the place in the world again.
				reinterpret_cast<void (*)(std::uint8_t *, std::uint8_t *)>(
					reinterpret_cast<std::uintptr_t>(source.set_parent))(light + 0x10, read<std::uint8_t *>(light + 0x10 + 0x40));
			}
			reinterpret_cast<void (*)(std::uint8_t *)>(read<std::uintptr_t>(source.vehicle_light_type + 0x88))(light);
			visible = on || read<float>(light + 0x228) > 0;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The textures with the shapes of the beams, while another beam uses the ones of the low beam.
	struct beam_mask
	{
		std::uint16_t original = no_texture;
		bool replaced = false;
	};
	// Of the light far away and the one directly in front of the vehicle.
	constexpr int beam_mask_count = 2;
	using beam_masks = beam_mask[beam_count][beam_mask_count];

	// Gives all other beams the shape of the low beam, or their own one again. The game counts the users of the textures, so
	// it can remove the headlights at any time.
	inline bool change_beam_masks(const addresses &source, std::uint8_t *const data, const std::uint8_t *const type,
		const bool low_beam, beam_masks &masks)
	{
		__try
		{
			const auto assign = [&source](void *const variable, const std::uint16_t texture)
			{
				reinterpret_cast<void (*)(void *, std::uint32_t)>(reinterpret_cast<std::uintptr_t>(source.assign_mask))(
					variable, texture);
			};
			// The highest bit is only set while the object exists.
			const bool exists = data && read<const std::uint8_t *>(data) == type && read<std::uint32_t>(data + 0x08) >> 31;
			for (int index = 1; index < beam_count; ++index)
			{
				for (int light = 0; light < beam_mask_count; ++light)
				{
					beam_mask &mask = masks[index][light];
					const std::size_t offset = light == 0 ? 0x4C : 0x90;
					std::uint8_t *const variable = data + 0x1E8 + index * 0xB8 + offset;
					const std::uint16_t current = exists ? read<std::uint16_t>(variable) : no_texture;
					const std::uint16_t low = exists ? read<std::uint16_t>(data + 0x1E8 + offset) : no_texture;
					if (low_beam && exists && current != low)
					{
						assign(&mask.original, current);
						assign(variable, low);
						mask.replaced = true;
					}
					else if (!low_beam && mask.replaced)
					{
						if (exists && current == low)
						{
							assign(variable, mask.original);
						}
						assign(&mask.original, no_texture);
						mask.replaced = false;
					}
				}
			}
			return exists;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	struct high_beam_state
	{
		bool lit = false;
		// While the driver flashes the headlights.
		bool flashing = false;
	};

	// Both are false without a vehicle.
	inline high_beam_state read_high_beam(const addresses &source)
	{
		high_beam_state result;
		__try
		{
			const std::uint8_t *const game = read<const std::uint8_t *>(source.game_pointer);
			const std::uint8_t *const player = game ? read<const std::uint8_t *>(game + 0x31B0) : nullptr;
			// The highest bit is only set while the object exists.
			const std::uint8_t *const actor = player && (read<std::uint32_t>(player + 0x08) & 0x80000000) != 0
				? read<const std::uint8_t *>(player + 0x18) : nullptr;
			result.lit = actor && (read<std::uint32_t>(actor + 0x2A0) & 0x04) != 0;
			result.flashing = result.lit && (read<std::uint8_t>(player + 0x24D) & 0x08) != 0;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			result = high_beam_state();
		}
		return result;
	}

	// Switches the automatic high beam of the game off without changing the option, or lets the game read its option again.
	// Returns whether something was changed.
	inline bool suspend_automatic_high_beam(const addresses &source, const bool suspended)
	{
		__try
		{
			std::uint8_t *const variable = source.automatic_high_beam;
			auto &number = *reinterpret_cast<std::uint32_t *>(variable + 0x118);
			if (!suspended)
			{
				// The number is not valid anymore.
				variable[0x116] = 0;
				return true;
			}
			if (variable[0x116] && number == 0)
			{
				return false;
			}
			number = 0;
			variable[0x116] = 1;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Oncoming vehicles flash their headlights while the high beam of the player is on. Selects whether they do this. The game creates
	// the rule for it when the high beam comes on and deletes it afterwards.
	inline void set_high_beam_reaction(const addresses &source, const bool reacts)
	{
		constexpr int max_road_users = 4096;
		constexpr std::uint32_t dazzles = 1;
		// The game also creates its rules with this kind, before it selects the real one. Nobody reacts to it.
		constexpr std::uint32_t no_kind = 8;
		__try
		{
			const std::uint8_t *const game = read<const std::uint8_t *>(source.game_pointer);
			const std::uint8_t *const player = game ? read<const std::uint8_t *>(game + 0x31B0) : nullptr;
			const std::uint8_t *const actor = player ? read<const std::uint8_t *>(player + 0x18) : nullptr;
			const std::uint8_t *entry = actor ? read<const std::uint8_t *>(source.road_users) : nullptr;
			for (int index = 0; entry && entry != source.road_users_end && index < max_road_users; ++index)
			{
				const std::uint8_t *const object = entry - 0x18;
				entry = read<const std::uint8_t *>(entry);
				if (read<const std::uint8_t *>(object) != source.player_vehicle_type)
				{
					continue;
				}
				// The other players in a convoy have such an object as well.
				const std::uint8_t *const vehicle = read<const std::uint8_t *>(object + 0x208);
				if (!vehicle || read<const std::uint8_t *>(vehicle + 0x08) != actor)
				{
					continue;
				}
				std::uint8_t *const rule = read<std::uint8_t *>(object + 0x250);
				if (rule && read<const std::uint8_t *>(rule + 0x18) == object
					&& read<std::uint32_t>(rule + 0x20) == (reacts ? no_kind : dazzles))
				{
					*reinterpret_cast<std::uint32_t *>(rule + 0x20) = reacts ? dazzles : no_kind;
				}
				return;
			}
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
		}
	}

	constexpr int max_road_vehicles = 256;

	// A vehicle of the traffic or of a player, or one of its trailers.
	struct road_vehicle
	{
		// In meters, in the same system as the telemetry.
		double position[3];
		// A quaternion with the real part first.
		float rotation[4];
		// The corners of the box around it, relative to the position: right, up and back.
		float lowest[3];
		float highest[3];
		bool player;
		// 0 for the vehicle, then its trailers.
		int trailer;
		// Only to recognize it in the next frame.
		const std::uint8_t *object;
	};

	// Reads all vehicles with lights, each one before its trailers. Parked vehicles have none. Returns their number.
	inline int read_road_vehicles(const addresses &source, road_vehicle (&result)[max_road_vehicles])
	{
		using pointer = const std::uint8_t *;
		constexpr int max_road_users = 4096;
		constexpr int max_trailers = 4;
		// The parking lights and the low beam.
		constexpr std::uint32_t visible_lights = 0x03;
		constexpr double square_size = 512;
		int count = 0;
		__try
		{
			pointer entry = read<pointer>(source.road_users);
			for (int index = 0; entry && entry != source.road_users_end && index < max_road_users; ++index)
			{
				pointer object = entry - 0x18;
				entry = read<pointer>(entry);
				const pointer type = read<pointer>(object);
				const bool player = type == source.player_vehicle_type;
				if (!player && type != source.traffic_vehicle_type)
				{
					continue;
				}
				const pointer lamps = player ? nullptr : read<pointer>(object + 0x210);
				if (lamps && !(read<std::uint32_t>(lamps + 0x1C0) & visible_lights))
				{
					continue;
				}
				for (int trailer = 0; object && trailer <= max_trailers && count < max_road_vehicles; ++trailer)
				{
					road_vehicle &vehicle = result[count++];
					vehicle.position[0] = read<float>(object + 0x28) + square_size * read<std::int16_t>(object + 0x34);
					vehicle.position[1] = read<float>(object + 0x2C);
					vehicle.position[2] = read<float>(object + 0x30) + square_size * read<std::int16_t>(object + 0x36);
					std::memcpy(vehicle.rotation, object + 0x38, sizeof(vehicle.rotation));
					std::memcpy(vehicle.lowest, object + 0x48, sizeof(vehicle.lowest));
					std::memcpy(vehicle.highest, object + 0x54, sizeof(vehicle.highest));
					vehicle.player = player;
					vehicle.trailer = trailer;
					vehicle.object = object;
					object = read<pointer>(object + 0x68);
				}
			}
			return count;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return 0;
		}
	}

	// Replaces the flare of a light like the game does when it creates the light. Without a path, the original one is loaded
	// again. Lights without a flare only light up their surroundings and stay unchanged.
	inline bool change_flare(const addresses &source, const ambient_light &light, const char *path)
	{
		__try
		{
			if (!source.load_flare || !source.assign_flare || read<const std::uint8_t *>(light.data) != light.type
				|| !(read<std::uint32_t>(light.data + 0x08) >> 31))
			{
				return false;
			}
			const char *const original = read<const char *>(light.data + 0xE0);
			if (!original || !*original || !read<const std::uint8_t *>(light.data + 0xF8))
			{
				return false;
			}
			path = path ? path : original;
			// The game copies the path.
			std::uint8_t *flare = nullptr;
			reinterpret_cast<void *(*)(std::uint8_t **, const char **)>(
				reinterpret_cast<std::uintptr_t>(source.load_flare))(&flare, &path);
			if (!flare)
			{
				return false;
			}
			// Releases the previous flare and takes over the new one.
			reinterpret_cast<void *(*)(std::uint8_t *, std::uint8_t **)>(
				reinterpret_cast<std::uintptr_t>(source.assign_flare))(light.data + 0xF8, &flare);
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Adds the maps that an object of the user interface and its children show. Accesses memory
	// without protection.
	inline void find_maps(const addresses &source, std::uint8_t *const object, const int depth, map_view (&result)[max_maps],
		int &count)
	{
		using pointer = std::uint8_t *;
		static constexpr char map_material[] = "/material/ui/dashboard/bare_map.mat";
		constexpr std::uint64_t max_children = 1024;
		constexpr std::size_t picture_size = 0x60;
		if (!object || depth > 16 || !(read<std::uint32_t>(object + 0x08) >> 31))
		{
			return;
		}
		if (read<std::uint32_t>(object + 0x60) & 0x80)
		{
			const pointer children = read<pointer>(object + 0x70);
			const std::uint64_t child_count = read<std::uint64_t>(object + 0x78);
			for (std::uint64_t index = 0; children && child_count <= max_children && index < child_count; ++index)
			{
				find_maps(source, read<pointer>(children + index * sizeof(pointer)), depth + 1, result, count);
			}
			return;
		}
		if (read<const std::uint8_t *>(read<pointer>(object) + 0x68) != source.draw_text)
		{
			return;
		}
		const pointer end = read<pointer>(object + 0x90);
		for (pointer picture = read<pointer>(object + 0x70); picture && picture < end && count < max_maps; picture += picture_size)
		{
			const char *const material = read<const char *>(picture + 0x58);
			if (material && std::strcmp(material, map_material) == 0)
			{
				result[count].section = reinterpret_cast<float *>(picture);
				std::memcpy(&result[count].values, picture, sizeof(map_section));
				++count;
			}
		}
	}

	// Finds the maps on all displays in the cabin. Returns their number, or -1 without a vehicle.
	inline int read_maps(const addresses &source, map_view (&result)[max_maps])
	{
		using pointer = std::uint8_t *;
		__try
		{
			const pointer cabin = find_cabin(source);
			if (!cabin)
			{
				return -1;
			}
			int count = 0;
			const auto find_in_window = [&source, &result, &count](const pointer window)
			{
				const int first = count;
				find_maps(source, window, 0, result, count);
				for (int index = first; index < count; ++index)
				{
					result[index].window = window;
				}
			};
			find_in_window(read<pointer>(cabin + 0xC0));
			find_in_window(read<pointer>(cabin + 0xC8));
			const pointer accessories = read<pointer>(cabin + 0x15A0);
			const std::uint64_t accessory_count = read<std::uint64_t>(cabin + 0x15A8);
			for (std::uint64_t index = 0; accessories && accessory_count <= 256 && index < accessory_count; ++index)
			{
				const pointer accessory = read<pointer>(accessories + index * sizeof(pointer));
				find_in_window(accessory ? read<pointer>(accessory + 0x08) : nullptr);
			}
			return count;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return -1;
		}
	}

	// The place of an object on the screen, in units of a window with a height of 900.
	struct widget_area
	{
		float left = 0;
		float right = 0;
		float bottom = 0;
		float top = 0;
	};

	// A mirror at the edge of the screen, its frame or the group of both.
	struct mirror_widget
	{
		std::uint8_t *data = nullptr;
		// The function table, to recognize whether the object still exists.
		const std::uint8_t *type = nullptr;
		bool is_text = false;
		widget_area area;
		bool is_right = false;
		// The window that contains the object. It ends at the edge of the screen on the side of the mirror.
		widget_area window;
	};

	constexpr int max_mirror_widgets = 64;

	// Adds the mirrors in an object of the user interface and its children. A group is directly followed by its
	// content. Accesses memory without protection.
	inline void find_mirror_widgets(const addresses &source, std::uint8_t *const object, const bool right,
		const widget_area &window, const int depth, mirror_widget (&result)[max_mirror_widgets], int &count)
	{
		using pointer = std::uint8_t *;
		constexpr std::uint64_t max_children = 64;
		if (!object || depth > 4 || !(read<std::uint32_t>(object + 0x08) >> 31) || !(read<std::uint32_t>(object + 0x60) & 0x80))
		{
			return;
		}
		const pointer children = read<pointer>(object + 0x70);
		const std::uint64_t child_count = read<std::uint64_t>(object + 0x78);
		if (!children || child_count > max_children)
		{
			return;
		}
		// One group for each shape of a mirror. The game shows the one that fits the vehicle.
		const std::uint32_t id = read<std::uint32_t>(object + 0x14);
		if (id != 110 && id != 120 && id != 130 && id != 140)
		{
			for (std::uint64_t index = 0; index < child_count; ++index)
			{
				find_mirror_widgets(source, read<pointer>(children + index * sizeof(pointer)), right, window, depth + 1, result,
					count);
			}
			return;
		}
		const auto add = [&result, &count, &window, right](const pointer data, const bool is_text)
		{
			if (count < max_mirror_widgets)
			{
				result[count++] = {data, read<const std::uint8_t *>(data), is_text, read<widget_area>(data + 0x18),
					right, window};
			}
		};
		add(object, false);
		for (std::uint64_t index = 0; index < child_count; ++index)
		{
			const pointer child = read<pointer>(children + index * sizeof(pointer));
			if (child && read<std::uint32_t>(child + 0x08) >> 31
				&& read<const std::uint8_t *>(read<pointer>(child) + 0x120) == source.layout_text)
			{
				add(child, true);
			}
		}
	}

	// Finds the mirrors at the edges of the screen, also if they are not visible. Returns their number, which is 0
	// without a game.
	inline int read_mirror_widgets(const addresses &source, mirror_widget (&result)[max_mirror_widgets])
	{
		using pointer = std::uint8_t *;
		__try
		{
			const pointer game = read<pointer>(source.game_pointer);
			const pointer player = game ? read<pointer>(game + 0x31B0) : nullptr;
			// The highest bit is set as long as the object exists.
			const pointer hud = player && read<std::uint32_t>(player + 0x08) >> 31 ? read<pointer>(player + 0x30) : nullptr;
			if (!hud || !(read<std::uint32_t>(hud + 0x08) >> 31))
			{
				return 0;
			}
			int count = 0;
			for (const bool right : {false, true})
			{
				const pointer window = read<pointer>(hud + (right ? 0x20 : 0x18));
				if (window)
				{
					find_mirror_widgets(source, window, right, read<widget_area>(window + 0x18), 0, result, count);
				}
			}
			return count;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return 0;
		}
	}

	// Changes the area, unless the game has removed the object or changed it in the meantime.
	inline bool write_mirror_widget(const addresses &source, const mirror_widget &widget, const widget_area &area)
	{
		__try
		{
			if (read<const std::uint8_t *>(widget.data) != widget.type || !(read<std::uint32_t>(widget.data + 0x08) >> 31)
				|| std::memcmp(widget.data + 0x18, &widget.area, sizeof(widget.area)) != 0
				|| (widget.is_text && read<const std::uint8_t *>(widget.type + 0x120) != source.layout_text))
			{
				return false;
			}
			std::memcpy(widget.data + 0x18, &area, sizeof(area));
			if (widget.is_text)
			{
				// The game places the pictures again before it draws them.
				widget.data[0x68] = 0;
			}
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Draws a display again. Otherwise the game keeps the old picture until one of its texts changes.
	inline void redraw_window(std::uint8_t *const window)
	{
		using pointer = std::uint8_t *;
		constexpr int max_layers = 64;
		__try
		{
			// The last entry of the list points to its beginning in the window.
			const pointer first = window + 0x268;
			pointer entry = read<pointer>(first);
			for (int index = 0; entry && entry != first && index < max_layers; ++index)
			{
				const pointer layer = read<pointer>(entry + 0x10);
				// 1 if the layer has to be drawn again, and 1 if the game stores it.
				if (layer && layer[0x78] <= 1 && layer[0x79] <= 1)
				{
					layer[0x78] = 1;
				}
				entry = read<pointer>(entry);
			}
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
		}
	}

	constexpr int map_area_count = 3;

	// Red is in the lowest byte, the opacity in the highest one.
	struct map_line_colors
	{
		// Paved areas, buildings and green areas of companies and other premises.
		std::uint32_t undiscovered_areas[map_area_count]{};
		std::uint32_t areas[map_area_count]{};
		// The roads that were not used yet. The game shows them in gray.
		std::uint32_t undiscovered_road = 0;
		std::uint32_t road = 0;
		std::uint32_t route = 0;
		std::uint32_t current_route = 0;
		std::uint32_t highlighted_route = 0;
		std::uint32_t faded_route = 0;
		// The arrows on the route.
		std::uint32_t arrow = 0;
	};

	// Linear red, green and blue, and the opacity.
	struct map_background
	{
		float parts[4]{};
	};

	// The map that all displays in the cabin show.
	struct cabin_map
	{
		std::uint8_t *map = nullptr;
		// The picture into which the map is drawn and the color with which it is cleared.
		const std::uint8_t *surface = nullptr;
		float *surface_color = nullptr;
		map_line_colors lines;
		map_background background;
	};

	// Accesses memory without protection.
	inline bool is_map(const addresses &source, const std::uint8_t *const map)
	{
		// The highest bit is only set while the object exists.
		return map && read<std::uint32_t>(map + 0x08) >> 31
			&& read<const std::uint8_t *>(read<const std::uint8_t *>(map) + 0x60) == source.load_map_colors;
	}

	// Returns false without a vehicle. The map is null if the vehicle has no display for it.
	inline bool read_cabin_map(const addresses &source, cabin_map &result)
	{
		using pointer = std::uint8_t *;
		result = cabin_map();
		__try
		{
			const pointer cabin = find_cabin(source);
			if (!cabin)
			{
				return false;
			}
			const pointer map = read<pointer>(cabin + 0x1580);
			const pointer surface = read<pointer>(cabin + 0x1588);
			constexpr std::uint32_t max_size = 16384;
			if (!is_map(source, map) || !surface || read<std::uint32_t>(surface + 0x08) - 1 >= max_size
				|| read<std::uint32_t>(surface + 0x0C) - 1 >= max_size)
			{
				return true;
			}
			std::memcpy(&result.lines.undiscovered_road, map + 0x1F4, 2 * sizeof(std::uint32_t));
			std::memcpy(result.lines.undiscovered_areas, map + 0x200, sizeof(result.lines.undiscovered_areas));
			std::memcpy(result.lines.areas, map + 0x20C, sizeof(result.lines.areas));
			std::memcpy(&result.lines.route, map + 0x21C, 5 * sizeof(std::uint32_t));
			result.background = read<map_background>(surface + 0x14);
			result.surface = surface;
			result.surface_color = reinterpret_cast<float *>(surface + 0x14);
			result.map = map;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			result = cabin_map();
			return false;
		}
	}

	// Changes the colors of the roads, the areas and the route and draws all of them again.
	inline bool write_map_lines(const addresses &source, const cabin_map &target, const map_line_colors &colors)
	{
		__try
		{
			std::uint8_t *const map = target.map;
			if (!is_map(source, map))
			{
				return false;
			}
			std::memcpy(map + 0x1F4, &colors.undiscovered_road, 2 * sizeof(std::uint32_t));
			std::memcpy(map + 0x200, colors.undiscovered_areas, sizeof(colors.undiscovered_areas));
			std::memcpy(map + 0x20C, colors.areas, sizeof(colors.areas));
			std::memcpy(map + 0x21C, &colors.route, 5 * sizeof(std::uint32_t));
			// The value the game uses itself to draw all roads and areas again.
			*reinterpret_cast<std::uint32_t *>(map + 0x7C8) = 3;
			// The game compares this number with the version of the route and corrects it.
			*reinterpret_cast<std::uint32_t *>(map + 0x150) |= 0x80000000;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	constexpr int landscape_kind_count = 4;
	// ATS has five more: red, green, blue, yellow and purple.
	constexpr int max_landscape_kinds = 9;

	// The areas of the landscape: some with the color of the roads, then paved areas, buildings and green areas.
	struct landscape_colors
	{
		std::uint32_t undiscovered[max_landscape_kinds]{};
		std::uint32_t discovered[max_landscape_kinds]{};
		// How many of them the game has.
		std::uint32_t count = 0;
	};

	// Reads the colors that all maps share and replaces them with the given ones, unless they are null.
	inline bool exchange_landscape_colors(const addresses &source, const landscape_colors *const colors,
		landscape_colors &previous)
	{
		using pointer = std::uint8_t *;
		__try
		{
			const pointer game = read<pointer>(source.game_pointer);
			const pointer data = game ? read<pointer>(game + 0x98) : nullptr;
			const std::uint64_t count = data ? read<std::uint64_t>(data + 0x1F8) : 0;
			// Mods can add more kinds, which keep their colors.
			if (count < landscape_kind_count || count > 1000 || read<std::uint64_t>(data + 0x220) != count)
			{
				return false;
			}
			const std::uint32_t used = count < max_landscape_kinds ? static_cast<std::uint32_t>(count) : max_landscape_kinds;
			if (colors && colors->count != used)
			{
				return false;
			}
			const std::size_t size = used * sizeof(std::uint32_t);
			previous = landscape_colors();
			previous.count = used;
			const pointer undiscovered = read<pointer>(data + 0x1F0);
			const pointer discovered = read<pointer>(data + 0x218);
			std::memcpy(previous.undiscovered, undiscovered, size);
			std::memcpy(previous.discovered, discovered, size);
			if (colors)
			{
				std::memcpy(undiscovered, colors->undiscovered, size);
				std::memcpy(discovered, colors->discovered, size);
			}
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	using prepare_map_function = void (*)(void *map);
	using remove_map_function = void *(*)(void *map, std::uint32_t flags);

	// A copy of the function table of a map in which some functions are replaced. It is larger than the original.
	struct map_table
	{
		const void *original = nullptr;
		// The entry in front of the functions describes the type.
		const void *entries[129]{};
	};

	inline bool has_map_table(const std::uint8_t *const map, const map_table &table)
	{
		__try
		{
			return map && read<const void *>(map) == table.entries + 1;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Only this map calls the given functions, all other ones keep the table of the game. A function that is null
	// is not replaced.
	inline bool replace_map_table(const addresses &source, std::uint8_t *const map, map_table &table,
		const prepare_map_function prepare, const remove_map_function remove)
	{
		constexpr std::size_t prepare_offset = 0x90;
		__try
		{
			const std::uint8_t *const original = read<const std::uint8_t *>(map);
			if (!is_map(source, map)
				|| (prepare && read<const std::uint8_t *>(original + prepare_offset) != source.prepare_map)
				|| (remove && read<const std::uint8_t *>(original) != source.remove_map))
			{
				return false;
			}
			std::memcpy(table.entries, original - sizeof(void *), sizeof(table.entries));
			if (prepare)
			{
				table.entries[1 + prepare_offset / sizeof(void *)] = reinterpret_cast<const void *>(prepare);
			}
			if (remove)
			{
				table.entries[1] = reinterpret_cast<const void *>(remove);
			}
			table.original = original;
			InterlockedExchangePointer(reinterpret_cast<void **>(map), table.entries + 1);
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Does nothing if the game has removed the map, because it does not have the table then.
	inline void restore_map_table(std::uint8_t *const map, map_table &table)
	{
		__try
		{
			if (map)
			{
				InterlockedCompareExchangePointer(reinterpret_cast<void **>(map), const_cast<void *>(table.original),
					table.entries + 1);
			}
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
		}
	}

	constexpr int zoom_step_count = 4;

	struct zoom_camera
	{
		float distance = 0;
		// The map is drawn again when the camera has moved further than this, squared.
		float threshold = 0;
		// The size of the arrow of the vehicle.
		float symbol_size = 0;
	};

	// The zoom of the map that all displays in the cabin show.
	struct zoom_view
	{
		std::uint8_t *cabin = nullptr;
		std::uint8_t *map = nullptr;
		// The step that the player has selected, and the one that the map uses.
		std::uint32_t step = 0;
		std::uint32_t used_step = 0;
		// The game still has to apply the selected step.
		bool pending = false;
		zoom_camera camera;
		// The values of the steps.
		float distances[zoom_step_count]{};
		float sizes[zoom_step_count]{};
	};

	// Returns false without a vehicle. The map is null if the vehicle has no display for it.
	inline bool read_zoom(const addresses &source, zoom_view &result)
	{
		using pointer = std::uint8_t *;
		result = zoom_view();
		__try
		{
			const pointer cabin = find_cabin(source);
			if (!cabin)
			{
				return false;
			}
			const pointer map = read<pointer>(cabin + 0x1580);
			const pointer data = read<pointer>(read<pointer>(source.game_pointer) + 0x98);
			if (!is_map(source, map) || !data || read<std::uint64_t>(data + 0x20) < zoom_step_count
				|| read<std::uint64_t>(data + 0xC0) < zoom_step_count)
			{
				return true;
			}
			const pointer distances = read<pointer>(data + 0x18);
			const pointer sizes = read<pointer>(data + 0xB8);
			for (int index = 0; index < zoom_step_count; ++index)
			{
				// The game uses twice the values of the data.
				result.distances[index] = 2 * read<float>(distances + index * sizeof(float));
				result.sizes[index] = read<float>(sizes + index * sizeof(float));
				// The comparisons are false for values that are not a number.
				if (!(result.distances[index] > (index ? result.distances[index - 1] : 0) && result.distances[index] < 1.0e6f
						&& result.sizes[index] > 0 && result.sizes[index] < 1.0e6f))
				{
					return true;
				}
			}
			result.step = read<std::uint32_t>(cabin + 0x12A4);
			result.used_step = read<std::uint32_t>(map + 0x1E8);
			result.pending = cabin[0x12A8] != 0;
			result.camera = {read<float>(map + 0x1E0), read<float>(map + 0x770), read<float>(map + 0x774)};
			if (result.step >= zoom_step_count || !(result.camera.distance > 0 && result.camera.distance < 1.0e6f))
			{
				return true;
			}
			result.cabin = cabin;
			result.map = map;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			result = zoom_view();
			return false;
		}
	}

	// Does the same as the key of the game, which applies the step in its next frame.
	inline bool select_zoom_step(const addresses &source, const zoom_view &target, const std::uint32_t step)
	{
		__try
		{
			if (step >= zoom_step_count || !is_map(source, target.map))
			{
				return false;
			}
			*reinterpret_cast<std::uint32_t *>(target.cabin + 0x12A4) = step;
			target.cabin[0x12A8] = 1;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	inline bool write_zoom_camera(const addresses &source, const zoom_view &target, const zoom_camera &camera)
	{
		__try
		{
			std::uint8_t *const map = target.map;
			if (!is_map(source, map))
			{
				return false;
			}
			*reinterpret_cast<float *>(map + 0x1E0) = camera.distance;
			*reinterpret_cast<float *>(map + 0x770) = camera.threshold;
			*reinterpret_cast<float *>(map + 0x774) = camera.symbol_size;
			// The value the game uses itself to draw all roads again.
			*reinterpret_cast<std::uint32_t *>(map + 0x7C8) = 3;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The arrow that shows the position of the vehicle on the map.
	struct map_arrow
	{
		std::uint8_t *arrow = nullptr;
		std::uint8_t *material = nullptr;
		// The map uses the copy of the material.
		bool copied = false;
		// The number of the picture. It is another one if the game has loaded it again.
		std::uint16_t texture = 0;
		// False if the material of a mod does not simply show a picture.
		bool plain = false;
	};

	// A copy of the material of the arrow that belongs to the plugin. The game accesses it as long as
	// the map uses it.
	struct map_arrow_material
	{
		alignas(16) std::uint8_t object[0x80];
		alignas(16) std::uint8_t values[0x180];
	};

	// Accesses memory without protection.
	inline bool has_effect(const std::uint8_t *const values, const char *const name)
	{
		const std::uint8_t *const effect = values ? read<const std::uint8_t *>(values) : nullptr;
		const char *const text = effect ? read<const char *>(effect + 0x18) : nullptr;
		return text && std::strcmp(text, name) == 0;
	}

	// If the map uses the copy, the original material is read instead.
	inline bool read_map_arrow(const cabin_map &source, const std::uint8_t *const copy, std::uint8_t *const original,
		map_arrow &result)
	{
		using pointer = std::uint8_t *;
		result = map_arrow();
		__try
		{
			map_arrow found;
			found.arrow = read<pointer>(source.map + 0x7C0);
			found.material = found.arrow ? read<pointer>(found.arrow + 0x138) : nullptr;
			if (copy && found.material == copy)
			{
				found.material = original;
				found.copied = true;
			}
			const pointer values = found.material ? read<pointer>(found.material + 0x58) : nullptr;
			if (!values)
			{
				return false;
			}
			found.texture = read<std::uint16_t>(values + 0x16);
			found.plain = has_effect(values, "ui.rfx");
			result = found;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The number of users of the copy. It is not used up in any case, so the game never releases the copy.
	constexpr std::uint32_t many_users = 0x10000000;

	// Copies the material of the arrow, but with another picture. The texture has to exist as long as
	// the copy is used.
	inline bool copy_arrow_material(const std::uint8_t *const material, const std::uint16_t texture,
		map_arrow_material &result)
	{
		__try
		{
			const std::uint8_t *const values = read<const std::uint8_t *>(material + 0x58);
			std::memset(&result, 0, sizeof(result));
			std::memcpy(result.object, material, 0x70);
			std::memcpy(result.values, values, 0x169);
			// The copy is in no list, and always locked, so that the game does not add it to one.
			std::memset(result.object, 0, 0x20);
			*reinterpret_cast<std::uint32_t *>(result.object + 0x44) &= ~1u;
			*reinterpret_cast<std::uint8_t **>(result.object + 0x58) = result.values;
			*reinterpret_cast<std::uint32_t *>(result.object + 0x68) = many_users;
			*reinterpret_cast<std::uint32_t *>(result.object + 0x6C) = 1;
			// Nothing is prepared for drawing yet.
			*reinterpret_cast<std::uint32_t *>(result.values + 0x10) = 0xFFFFFFFF;
			*reinterpret_cast<std::uint16_t *>(result.values + 0x14) = 0xFFFF;
			*reinterpret_cast<std::uint16_t *>(result.values + 0x16) = texture;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// If the game removes an arrow with the copy, it counts one user less for the copy instead of the original
	// material. The game does not quit as long as the original has users, so they are removed there as well.
	// Without users, the original stays loaded until the game removes all unused materials.
	inline void remove_lost_users(map_arrow_material &copy, std::uint8_t *const original)
	{
		std::uint32_t &copy_users = *reinterpret_cast<std::uint32_t *>(copy.object + 0x68);
		if (!original || copy_users >= many_users)
		{
			return;
		}
		const std::uint32_t lost = many_users - copy_users;
		copy_users = many_users;
		__try
		{
			std::uint32_t &users = *reinterpret_cast<std::uint32_t *>(original + 0x68);
			users -= lost < users ? lost : users;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
		}
	}

	// Has to be called after the image of the texture was replaced.
	inline bool refresh_arrow_material(const addresses &source, map_arrow_material &material)
	{
		__try
		{
			reinterpret_cast<void(__fastcall *)(void *)>(reinterpret_cast<std::uintptr_t>(source.release_material))(
				material.values);
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Shows the arrow with another material. The numbers of users stay the same, so the game keeps the
	// original material. The arrow needs it again before the game removes the map.
	inline bool write_arrow_material(const map_arrow &target, std::uint8_t *const material)
	{
		__try
		{
			*reinterpret_cast<std::uint8_t **>(target.arrow + 0x138) = material;
			*reinterpret_cast<std::uint32_t *>(target.arrow + 0x120) = 0xFFFFFFFF;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Does nothing if the arrow of the map does not have the copy.
	inline void restore_arrow_material(const std::uint8_t *const map, const std::uint8_t *const copy,
		std::uint8_t *const original)
	{
		__try
		{
			map_arrow target;
			target.arrow = read<std::uint8_t *>(map + 0x7C0);
			if (copy && original && target.arrow && read<const std::uint8_t *>(target.arrow + 0x138) == copy)
			{
				write_arrow_material(target, original);
			}
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
		}
	}

	// A loaded material with a single texture.
	struct texture_material
	{
		std::uint8_t *values = nullptr;
		std::uint16_t texture = no_texture;
	};

	// Returns false if the game has not loaded the material.
	inline bool read_texture_material(const addresses &source, const char *const file, texture_material &result)
	{
		using pointer = std::uint8_t *;
		using find_function = pointer(__fastcall *)(pointer, const char *const *);
		result = texture_material();
		__try
		{
			const pointer resources = read<pointer>(source.materials_pointer);
			const pointer material = resources ? reinterpret_cast<find_function>(
				reinterpret_cast<std::uintptr_t>(source.find_material))(resources + 0xD8, &file) : nullptr;
			const pointer values = material ? read<pointer>(material + 0x58) : nullptr;
			if (!values || !read<pointer>(source.graphics_pointer))
			{
				return false;
			}
			result.values = values;
			result.texture = read<std::uint16_t>(values + 0x16);
			return (result.texture & no_texture) != no_texture;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			result = texture_material();
			return false;
		}
	}

	// Stores the number of a texture in the variable. The game keeps a texture as long as it is
	// stored somewhere.
	inline bool assign_texture(const addresses &source, std::uint16_t &variable, const std::uint16_t texture)
	{
		__try
		{
			if (!read<const std::uint8_t *>(source.graphics_pointer))
			{
				return false;
			}
			reinterpret_cast<void(__fastcall *)(std::uint16_t *, std::uint16_t)>(
				reinterpret_cast<std::uintptr_t>(source.assign_texture))(&variable, texture);
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The variable contains no_texture afterwards.
	inline void release_texture(const addresses &source, std::uint16_t &variable)
	{
		if (variable != no_texture && !assign_texture(source, variable, no_texture))
		{
			variable = no_texture;
		}
	}

	// Shows another texture with a material.
	inline bool write_material_texture(const addresses &source, const texture_material &target, const std::uint16_t texture)
	{
		__try
		{
			if (!assign_texture(source, *reinterpret_cast<std::uint16_t *>(target.values + 0x16), texture))
			{
				return false;
			}
			reinterpret_cast<void(__fastcall *)(void *)>(reinterpret_cast<std::uintptr_t>(source.release_material))(
				target.values);
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The material that all flares of the same kind share.
	struct flare_material
	{
		std::uint8_t *values = nullptr;
		// The file, which also finds the material again without the flare.
		char file[128] = {};
		// Red, green and blue, by which the picture is multiplied.
		lamp_color color;
	};

	// The values of the material of vehicle flares with the highest brightness, which prove that the offsets are right.
	constexpr float flare_shininess = 100;
	constexpr float flare_brightness = 10000;

	// Reads the color of the values. Returns false if they do not belong to such a material. Accesses memory without protection.
	inline bool read_flare_values(std::uint8_t *const values, flare_material &result)
	{
		if (!values || read<float>(values + 0x58) != flare_shininess || read<float>(values + 0xF0) != flare_brightness)
		{
			return false;
		}
		result.values = values;
		result.color = read<lamp_color>(values + 0x38);
		return true;
	}

	// Returns false for lights that only light up their surroundings.
	inline bool has_flare(const ambient_light &light)
	{
		__try
		{
			return read<const std::uint8_t *>(light.data + 0xF8) != nullptr;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Finds the material of the flare of a light.
	inline bool read_flare_material(const ambient_light &light, flare_material &result)
	{
		using pointer = std::uint8_t *;
		__try
		{
			if (read<const std::uint8_t *>(light.data) != light.type || !(read<std::uint32_t>(light.data + 0x08) >> 31))
			{
				return false;
			}
			const pointer flare = read<pointer>(light.data + 0xF8);
			const pointer *const materials = flare && read<std::uint64_t>(flare + 0xD8) == 1 ? read<const pointer *>(flare + 0xD0)
				: nullptr;
			const pointer material = materials && *materials ? read<pointer>(*materials + 0x10) : nullptr;
			const char *const file = material ? read<const char *>(material + 0x28) : nullptr;
			if (!file || strnlen(file, sizeof(result.file)) >= sizeof(result.file))
			{
				return false;
			}
			strcpy_s(result.file, file);
			return read_flare_values(read<pointer>(material + 0x58), result);
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Finds the material by its file. Returns false if the game has removed it.
	inline bool find_flare_material(const addresses &source, const char *const file, flare_material &result)
	{
		texture_material found;
		__try
		{
			return read_texture_material(source, file, found) && read_flare_values(found.values, result);
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	inline bool write_flare_color(const addresses &source, const flare_material &target, const lamp_color &color)
	{
		__try
		{
			if (!source.release_material || !read<const std::uint8_t *>(source.graphics_pointer))
			{
				return false;
			}
			*reinterpret_cast<lamp_color *>(target.values + 0x38) = color;
			reinterpret_cast<void(__fastcall *)(void *)>(reinterpret_cast<std::uintptr_t>(source.release_material))(
				target.values);
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	constexpr int max_texture_levels = 8;

	// The pixels of a texture: red, green, blue and opacity with 8 bits each. Every level has half the
	// width and height of the previous one.
	struct texture_pixels
	{
		std::uint32_t width = 0;
		std::uint32_t height = 0;
		int levels = 0;
		const void *data[max_texture_levels]{};
	};

	// Creates a texture and stores its number in the variable, which has to be no_texture or the
	// number of another texture.
	inline bool create_texture(const addresses &source, const char *const name, const texture_pixels &pixels,
		std::uint16_t &variable)
	{
		// Red, green, blue and opacity with the usual brightness curve of the screen.
		constexpr std::uint8_t color_format = 0x1D;
		constexpr std::uint32_t usage = 0xC1;
		constexpr std::uint16_t no_image = 0xFFFF;
		struct alignas(16) description
		{
			std::uint8_t format;
			std::uint32_t depth;
			std::uint32_t width;
			std::uint32_t height;
			std::uint32_t flags;
			std::uint32_t reserved[4];
			std::uint32_t samples;
			std::uint32_t reserved_end;
		};
		static_assert(offsetof(description, flags) == 0x10 && offsetof(description, samples) == 0x24);
		struct region
		{
			std::uint32_t left;
			std::uint32_t top;
			std::uint32_t width;
			std::uint32_t height;
			std::uint32_t size;
			std::uint32_t row_size;
			const void *data;
		};
		static_assert(sizeof(region) == 0x20);
		// The game only reads the entries and their count.
		struct list
		{
			const void *type;
			const void *entries;
			std::uint64_t count;
			std::uint64_t capacity;
			const void *memory;
		};
		static_assert(sizeof(list) == 0x28);
		struct upload
		{
			std::uint64_t reserved;
			std::uint8_t format;
			std::uint32_t flags;
			list faces;
			std::uint16_t image;
			std::uint8_t use;
		};
		static_assert(offsetof(upload, flags) == 0x0C && offsetof(upload, image) == 0x38 && offsetof(upload, use) == 0x3A);
		using pointer = std::uint8_t *;
		if (pixels.levels < 1 || pixels.levels > max_texture_levels)
		{
			return false;
		}
		__try
		{
			const pointer graphics = read<pointer>(source.graphics_pointer);
			if (!graphics)
			{
				return false;
			}
			const std::uint32_t flags = 0x100001 | static_cast<std::uint32_t>(pixels.levels) << 7;
			description picture{};
			picture.format = color_format;
			picture.depth = 1;
			picture.width = pixels.width;
			picture.height = pixels.height;
			picture.flags = flags;
			picture.samples = 1;
			std::uint16_t image = no_image;
			reinterpret_cast<void *(__fastcall *)(pointer, std::uint16_t *, const description *, std::uint32_t, std::uint8_t)>(
				reinterpret_cast<std::uintptr_t>(source.create_image))(graphics, &image, &picture, usage, 0);
			if (image == no_image)
			{
				return false;
			}
			region levels[max_texture_levels]{};
			for (int index = 0; index < pixels.levels; ++index)
			{
				region &level = levels[index];
				level.width = pixels.width >> index;
				level.height = pixels.height >> index;
				level.size = level.width * level.height * 4;
				level.data = pixels.data[index];
			}
			const list face = {nullptr, levels, static_cast<std::uint64_t>(pixels.levels),
				static_cast<std::uint64_t>(pixels.levels), nullptr};
			upload copy{};
			copy.format = color_format;
			copy.flags = flags;
			copy.faces = {nullptr, &face, 1, 1, nullptr};
			copy.image = image;
			// The picture is used as a texture.
			copy.use = 4;
			const pointer functions = read<pointer>(graphics);
			reinterpret_cast<void(__fastcall *)(pointer, std::uint16_t, std::uint32_t)>(
				read<void *>(functions + 0x2F8))(graphics, image, flags);
			reinterpret_cast<void(__fastcall *)(pointer, const upload *)>(read<void *>(functions + 0x2C8))(graphics, &copy);
			reinterpret_cast<void(__fastcall *)(pointer, std::uint16_t, std::uint32_t, std::uint8_t)>(
				read<void *>(functions + 0x308))(graphics, image, flags, copy.use);
			std::uint16_t texture = no_texture;
			reinterpret_cast<void *(__fastcall *)(pointer, std::uint16_t *, const char *const *, std::uint16_t, std::uint32_t)>(
				reinterpret_cast<std::uintptr_t>(source.create_texture))(graphics, &texture, &name, image, 0);
			return (texture & no_texture) != no_texture && assign_texture(source, variable, texture);
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Gets the file of the installed interior without the first folders, for example
	// "daf.xf/interior/exclusive.sii". The text is empty if it is not known.
	inline bool read_interior_name(const addresses &source, char (&result)[max_text_length])
	{
		using pointer = const std::uint8_t *;
		result[0] = 0;
		__try
		{
			const pointer cabin = find_cabin(source);
			const pointer actor = cabin ? read<pointer>(cabin + 0x118) : nullptr;
			const pointer vehicle = actor ? read<pointer>(actor + 0x1F8) : nullptr;
			const pointer parts = vehicle ? read<pointer>(vehicle + 0x38) : nullptr;
			const pointer list = parts ? read<pointer>(parts + 0x08) : nullptr;
			const std::uint64_t count = list ? read<std::uint64_t>(parts + 0x10) : 0;
			for (std::uint64_t index = 0; count <= 4096 && index < count; ++index)
			{
				const pointer part = read<pointer>(list + index * sizeof(pointer));
				char path[max_text_length];
				copy_text(part ? read<pointer>(part + 0x18) : nullptr, path);
				// The path looks like "/def/vehicle/truck/daf.xf/interior/exclusive.sii".
				static constexpr char folder[] = "/def/vehicle/";
				const char *name = std::strncmp(path, folder, sizeof(folder) - 1) == 0
					? std::strchr(path + sizeof(folder) - 1, '/') : nullptr;
				const char *const type = name ? std::strchr(++name, '/') : nullptr;
				if (type && std::strncmp(type, "/interior/", 10) == 0)
				{
					strcpy_s(result, name);
					return true;
				}
			}
			return false;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Returns the object that simulates the engine of the truck and its torque curves, or
	// null. Accesses memory without protection.
	inline std::uint8_t *find_engine(const addresses &source, std::uint8_t *&curves)
	{
		using pointer = std::uint8_t *;
		if (!find_truck(source))
		{
			return nullptr;
		}
		const pointer player = read<pointer>(read<pointer>(source.game_pointer) + 0x31B0);
		const pointer engine = read<pointer>(read<pointer>(player + 0x18) + 0x150);
		curves = engine ? read<pointer>(engine + 0x3A8) : nullptr;
		return curves ? engine : nullptr;
	}

	inline bool read_curve(const std::uint8_t *const array, torque_curve &result)
	{
		const std::uint64_t count = read<std::uint64_t>(array + 0x10);
		if (count > max_curve_points)
		{
			return false;
		}
		result.count = static_cast<int>(count);
		if (count > 0)
		{
			std::memcpy(result.points, read<const void *>(array + 8), static_cast<std::size_t>(count) * sizeof(float));
		}
		return true;
	}

	// Requires that is_engine_supported has returned true. Returns false without a truck or
	// if a pointer is not readable.
	inline bool read_engine(const addresses &source, engine_values &result)
	{
		__try
		{
			std::uint8_t *curves = nullptr;
			const std::uint8_t *const engine = find_engine(source, curves);
			const std::uint8_t *const data = engine ? read<const std::uint8_t *>(engine + 0x368) : nullptr;
			if (!data || !read_curve(curves + 0x20, result.curve) || !read_curve(curves + 0x48, result.second_curve))
			{
				return false;
			}
			result.torque = read<float>(curves + 0x10);
			result.second_torque = read<float>(curves + 0x14);
			result.power = read<float>(curves + 0x1C);
			result.speed_limit = read<float>(data + 0x234);
			result.idle_throttle = read<float>(engine + 0x300);
			result.loaded_idle_throttle = read<float>(engine + 0x304);
			return result.torque > 0 && result.torque < 100000 && result.power > 0 && result.power < 100000
				&& result.curve.count > 1;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The curves must have as many points as those of the current engine.
	inline bool write_engine(const addresses &source, const engine_values &values)
	{
		__try
		{
			std::uint8_t *curves = nullptr;
			std::uint8_t *const engine = find_engine(source, curves);
			if (!engine || read<std::uint64_t>(curves + 0x30) != static_cast<std::uint64_t>(values.curve.count)
				|| read<std::uint64_t>(curves + 0x58) != static_cast<std::uint64_t>(values.second_curve.count))
			{
				return false;
			}
			std::memcpy(read<void *>(curves + 0x28), values.curve.points, values.curve.count * sizeof(float));
			if (values.second_curve.count > 0)
			{
				std::memcpy(read<void *>(curves + 0x50), values.second_curve.points,
					values.second_curve.count * sizeof(float));
			}
			*reinterpret_cast<float *>(curves + 0x10) = values.torque;
			*reinterpret_cast<float *>(curves + 0x14) = values.second_torque;
			*reinterpret_cast<float *>(curves + 0x1C) = values.power;
			*reinterpret_cast<float *>(engine + 0x300) = values.idle_throttle;
			*reinterpret_cast<float *>(engine + 0x304) = values.loaded_idle_throttle;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Requires that is_gearbox_supported has returned true. Returns false without a truck or
	// if a pointer is not readable.
	inline bool read_gearbox(const addresses &source, gearbox_values &result)
	{
		__try
		{
			std::uint8_t *curves = nullptr;
			const std::uint8_t *const engine = find_engine(source, curves);
			result.data = engine ? read<std::uint8_t *>(engine + 0x360) : nullptr;
			if (!result.data)
			{
				return false;
			}
			result.type = read<const std::uint8_t *>(result.data);
			result.shared_ratio = read<float>(result.data + 0x1C4);
			result.own_ratio = read<float>(engine + 0x2C0);
			return result.shared_ratio > 0.1f && result.shared_ratio < 100;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Changes both ratios. Returns false if the vehicle has another gearbox.
	inline bool write_gearbox(const addresses &source, const gearbox_values &gearbox, const float ratio)
	{
		__try
		{
			std::uint8_t *curves = nullptr;
			std::uint8_t *const engine = find_engine(source, curves);
			if (!engine || read<std::uint8_t *>(engine + 0x360) != gearbox.data)
			{
				return false;
			}
			*reinterpret_cast<float *>(gearbox.data + 0x1C4) = ratio;
			*reinterpret_cast<float *>(engine + 0x2C0) = ratio;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Restores the shared ratio without a vehicle, unless the game has removed the data or
	// changed the ratio in the meantime.
	inline bool restore_gearbox(const gearbox_values &gearbox, const float written_ratio)
	{
		__try
		{
			if (read<const std::uint8_t *>(gearbox.data) != gearbox.type
				|| read<float>(gearbox.data + 0x1C4) != written_ratio)
			{
				return false;
			}
			*reinterpret_cast<float *>(gearbox.data + 0x1C4) = gearbox.shared_ratio;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	inline shared_number find_shared_number(std::uint8_t *const data, const std::size_t offset)
	{
		return {data, read<const std::uint8_t *>(data), reinterpret_cast<float *>(data + offset)};
	}

	// Returns false if the game has removed the data.
	inline bool read_shared_number(const shared_number &number, float &result)
	{
		__try
		{
			if (!number.data || read<const std::uint8_t *>(number.data) != number.type)
			{
				return false;
			}
			result = *number.value;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Only replaces the expected value.
	inline bool write_shared_number(const shared_number &number, const float expected, const float value)
	{
		__try
		{
			float current = 0;
			if (!read_shared_number(number, current) || current != expected)
			{
				return false;
			}
			*number.value = value;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Requires that is_response_supported has returned true. Returns false without a truck or if a pointer is not
	// readable.
	inline bool read_response(const addresses &source, response_values &result)
	{
		__try
		{
			std::uint8_t *curves = nullptr;
			const std::uint8_t *const engine = find_engine(source, curves);
			std::uint8_t *const engine_data = engine ? read<std::uint8_t *>(engine + 0x368) : nullptr;
			std::uint8_t *const gearbox_data = engine ? read<std::uint8_t *>(engine + 0x360) : nullptr;
			if (!engine_data || !gearbox_data)
			{
				return false;
			}
			result.volume = find_shared_number(engine_data, 0x2A0);
			result.shift_time = find_shared_number(gearbox_data, 0x1C8);
			result.turbocharged = read<std::uint64_t>(engine_data + 0x2B8) == source.turbocharger_name;
			result.shift_time_used = read<float>(gearbox_data + 0x1C0) <= 0
				&& read<std::uint64_t>(engine_data + 0x1C0) != source.electric_name;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Accesses memory without protection.
	inline void add_tire(std::uint8_t *const data, tire_values &result)
	{
		for (int index = 0; index < result.count; ++index)
		{
			if (result.grips[index].data == data)
			{
				return;
			}
		}
		if (result.count < max_tires)
		{
			result.grips[result.count++] = find_shared_number(data, 0x204);
		}
	}

	// Requires that find_grip_addresses has returned true. Returns false without a truck or if a pointer is not readable.
	inline bool read_tires(const addresses &source, const bool trailers, tire_values &result)
	{
		using pointer = std::uint8_t *;
		constexpr std::uint64_t max_wheels = 64;
		constexpr std::uint64_t max_parts = 1024;
		constexpr int max_trailers = 8;
		__try
		{
			result.count = 0;
			if (!find_truck(source))
			{
				return false;
			}
			const pointer player = read<pointer>(read<pointer>(source.game_pointer) + 0x31B0);
			const pointer actor = read<pointer>(player + 0x18);
			const pointer wheels = read<pointer>(actor + 0x130);
			const std::uint64_t wheel_count = read<std::uint64_t>(actor + 0x138);
			if (!wheels || wheel_count > max_wheels)
			{
				return false;
			}
			for (std::uint64_t index = 0; index < wheel_count; ++index)
			{
				const pointer tire = read<pointer>(wheels + index * 0x68 + 0x40);
				const pointer data = tire ? read<pointer>(tire + 0x38) : nullptr;
				if (data)
				{
					add_tire(data, result);
				}
			}
			if (result.count == 0)
			{
				return false;
			}
			// The tires of the trailers are the parts with the same type of data.
			const std::uint8_t *const type = result.grips[0].type;
			pointer trailer = trailers ? find_connected_trailer(source) : nullptr;
			for (int index = 0; trailer && index < max_trailers; ++index)
			{
				const pointer parts = read<pointer>(trailer + 0x38);
				const std::uint64_t part_count = parts ? read<std::uint64_t>(parts + 0x10) : 0;
				for (std::uint64_t part = 0; part < part_count && part < max_parts; ++part)
				{
					const pointer item = read<pointer>(read<pointer>(parts + 8) + part * 8);
					const pointer data = item ? read<pointer>(item + 0x38) : nullptr;
					if (data && read<const std::uint8_t *>(data) == type)
					{
						add_tire(data, result);
					}
				}
				trailer = read<pointer>(trailer + 0x1B8);
			}
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Requires that find_grip_addresses has returned true. Returns false without a truck or if a pointer is not readable.
	inline bool read_grip(const addresses &source, grip_values &result)
	{
		using pointer = std::uint8_t *;
		constexpr std::uint64_t max_wheels = 64;
		constexpr std::uint32_t surface_count = 20;
		__try
		{
			result = grip_values();
			if (!find_truck(source))
			{
				return false;
			}
			const pointer actor = read<pointer>(read<pointer>(read<pointer>(source.game_pointer) + 0x31B0) + 0x18);
			const pointer engine = read<pointer>(actor + 0x150);
			const pointer wheels = read<pointer>(actor + 0x130);
			const pointer indices = read<pointer>(actor + 0x580);
			const std::uint64_t count = read<std::uint64_t>(actor + 0x138);
			if (!engine || !wheels || !indices || count == 0 || count > max_wheels
				|| read<std::uint64_t>(actor + 0x588) < count)
			{
				return false;
			}
			const std::uint32_t first = read<std::uint32_t>(indices);
			bool same = true;
			for (std::uint64_t index = 0; index < count; ++index)
			{
				const std::uint32_t kind = read<std::uint32_t>(indices + index * 4);
				const pointer surface = kind < surface_count ? read<pointer>(source.surfaces + kind * 8) : nullptr;
				const pointer tire = read<pointer>(wheels + index * 0x68 + 0x40);
				const pointer data = tire ? read<pointer>(tire + 0x38) : nullptr;
				if (!surface || !data)
				{
					return false;
				}
				same = same && kind == first;
				result.surface += read<float>(surface + 0x40) / count;
				result.tire += read<float>(data + 0x204) / count;
			}
			result.wetness = read<float>(engine + 0x2A8);
			const char *const name = same ? read<const char *>(read<pointer>(source.surfaces + first * 8) + 0x18) : nullptr;
			for (std::size_t index = 0; name && index + 1 < result.name.size() && name[index]; ++index)
			{
				result.name[index] = name[index];
			}
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The vehicle of the player and its connected trailers in the world.
	struct suspension_vehicles
	{
		static constexpr int max_trailers = 8;
		const std::uint8_t *vehicle = nullptr;
		std::array<const std::uint8_t *, max_trailers> trailers{};
		int trailer_count = 0;
	};

	// Requires that are_entrance_doors_supported has returned true. Also returns true while the doors are opening, but not
	// while they are closing.
	inline bool are_entrance_doors_open(const addresses &source)
	{
		using pointer = const std::uint8_t *;
		__try
		{
			if (!find_truck(source))
			{
				return false;
			}
			const pointer player = read<pointer>(read<pointer>(source.game_pointer) + 0x31B0);
			// 0 = closed, 1 = opening, 2 = open, 3 = closing.
			const std::uint32_t doors = read<std::uint32_t>(player + 0x244);
			return doors == 1 || doors == 2;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Requires that is_suspension_supported has returned true. Returns false without a truck, bus or car or if a pointer
	// is not readable.
	inline bool find_suspension_vehicles(const addresses &source, suspension_vehicles &result)
	{
		using pointer = const std::uint8_t *;
		__try
		{
			if (!find_truck(source))
			{
				return false;
			}
			const pointer player = read<pointer>(read<pointer>(source.game_pointer) + 0x31B0);
			result.vehicle = read<pointer>(player + 0x18);
			result.trailer_count = 0;
			pointer trailer = find_connected_trailer(source) ? read<pointer>(player + 0xC8) : nullptr;
			while (trailer && result.trailer_count < suspension_vehicles::max_trailers)
			{
				result.trailers[result.trailer_count++] = trailer;
				trailer = read<pointer>(trailer + 0x1058);
			}
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Accesses memory without protection. Returns the number of wheels, or 0 if it is no vehicle with a usable suspension.
	inline std::uint64_t count_suspension_wheels(const addresses &source, const std::uint8_t *const actor)
	{
		using pointer = std::uint8_t *;
		const pointer vehicle = read<pointer>(actor + 0x1F8);
		if (!is_vehicle(vehicle, source.repair_truck) && !is_vehicle(vehicle, source.repair_trailer))
		{
			return 0;
		}
		const pointer chassis = read<pointer>(actor + 0x200);
		const std::uint64_t count = chassis ? read<std::uint64_t>(chassis + 0x678) : 0;
		const bool usable = count >= 2 && count <= max_suspension_wheels && count % 2 == 0
			&& read<std::uint64_t>(actor + 0x538) >= count && read<std::uint64_t>(actor + 0x320) >= count
			&& read<std::uint64_t>(actor + 0x348) >= count;
		return usable ? count : 0;
	}

	// Requires that is_suspension_supported has returned true. The vehicle is one that find_suspension_vehicles has found.
	// Returns false if it does not exist anymore.
	inline bool read_suspension(const addresses &source, const std::uint8_t *const actor, suspension_values &result)
	{
		using pointer = const std::uint8_t *;
		__try
		{
			const std::uint64_t count = count_suspension_wheels(source, actor);
			if (count == 0)
			{
				return false;
			}
			const pointer springs = read<pointer>(actor + 0x530);
			const pointer tops = read<pointer>(actor + 0x318);
			const pointer bottoms = read<pointer>(actor + 0x340);
			const pointer lifting = read<pointer>(actor + 0x6C8);
			const std::uint32_t front_axles = read<std::uint32_t>(actor + 0x4C8);
			for (std::uint64_t index = 0; index < count; ++index)
			{
				const pointer spring = read<pointer>(springs + index * 8);
				if (!spring)
				{
					return false;
				}
				const std::uint64_t axle = index / 2;
				suspension_values::wheel &item = result.wheels[index];
				item.side = read<float>(tops + index * 12);
				item.numbers.top = read<float>(tops + index * 12 + 4);
				item.position = read<float>(tops + index * 12 + 8);
				item.numbers.bottom = read<float>(bottoms + index * 12 + 4);
				item.numbers.upper_travel = read<float>(spring + 0x14);
				item.numbers.travel = read<float>(spring + 0x18);
				item.numbers.damping = read<float>(spring + 0x28);
				item.front = (front_axles >> axle & 1) != 0;
				item.lifted = lifting && axle < read<std::uint64_t>(lifting + 0x20)
					&& read<float>(read<pointer>(lifting + 0x18) + axle * 4) > 0;
				// Also false for values that are no numbers.
				if (!(item.numbers.upper_travel > 0.001f && item.numbers.travel > item.numbers.upper_travel
					&& item.numbers.travel < 10 && item.numbers.damping >= 0))
				{
					return false;
				}
			}
			result.vehicle = actor;
			result.type = read<pointer>(actor);
			result.springs = springs;
			result.chassis = read<pointer>(actor + 0x200);
			result.count = static_cast<int>(count);
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Requires that read_suspension has read the vehicle before.
	inline bool write_suspension(const addresses &source, const std::uint8_t *const actor, const int index,
		const suspension_wheel &numbers)
	{
		using pointer = std::uint8_t *;
		__try
		{
			if (index < 0 || static_cast<std::uint64_t>(index) >= count_suspension_wheels(source, actor))
			{
				return false;
			}
			const pointer spring = read<pointer>(read<pointer>(actor + 0x530) + index * 8);
			float *const top = reinterpret_cast<float *>(read<pointer>(actor + 0x318) + index * 12 + 4);
			float *const bottom = reinterpret_cast<float *>(read<pointer>(actor + 0x340) + index * 12 + 4);
			*reinterpret_cast<float *>(spring + 0x14) = numbers.upper_travel;
			*reinterpret_cast<float *>(spring + 0x18) = numbers.travel;
			*reinterpret_cast<float *>(spring + 0x28) = numbers.damping;
			*top = numbers.top;
			*bottom = numbers.bottom;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Returns the text of the game for a key like cabin_high_roof.
	inline bool find_text(const addresses &source, const char *const key, char (&result)[max_text_length])
	{
		using pointer = const std::uint8_t *;
		if (!source.texts_pointer)
		{
			return false;
		}
		__try
		{
			const pointer texts = read<pointer>(source.texts_pointer);
			if (!texts)
			{
				return false;
			}
			const std::uint64_t hash =
				reinterpret_cast<std::uint64_t (*)(const char *, std::size_t)>(source.hash_key)(key, std::strlen(key));
			const pointer hashes = read<pointer>(texts + 0x18);
			const std::uint64_t count = read<std::uint64_t>(texts + 0x20);
			std::uint64_t first = 0;
			std::uint64_t last = count;
			while (first < last)
			{
				const std::uint64_t middle = first + (last - first) / 2;
				if (read<std::uint64_t>(hashes + middle * 8) < hash)
				{
					first = middle + 1;
				}
				else
				{
					last = middle;
				}
			}
			if (first >= count || first >= read<std::uint64_t>(texts + 0x70)
				|| read<std::uint64_t>(hashes + first * 8) != hash)
			{
				return false;
			}
			copy_text(read<pointer>(read<pointer>(texts + 0x68) + first * 0x20 + 8), result);
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Returns 0 for the wheels, whose values are stored separately, and for the
	// wear of the cargo, which does not exist.
	inline std::size_t damage_offset(const vehicle_part part, const damage_type type)
	{
		const bool wear = type == damage_type::wear;
		switch (part)
		{
		case vehicle_part::truck_engine:
			return wear ? 0x1AC : 0x1A0;
		case vehicle_part::truck_transmission:
			return wear ? 0x1B0 : 0x1A4;
		case vehicle_part::truck_cabin:
			return wear ? 0x1B4 : 0x1A8;
		case vehicle_part::truck_chassis:
		case vehicle_part::trailer_chassis:
			return wear ? 0x9C : 0x98;
		case vehicle_part::trailer_body:
			return wear ? 0x1C8 : 0x1C4;
		case vehicle_part::cargo:
			return wear ? 0 : 0x1B0;
		default:
			return 0;
		}
	}

	inline bool is_wheels(const vehicle_part part)
	{
		return part == vehicle_part::truck_wheels || part == vehicle_part::trailer_wheels;
	}

	inline float read_damage_value(const std::uint8_t *const vehicle, const vehicle_part part, const damage_type type)
	{
		float value = 0;
		if (is_wheels(part))
		{
			// The game shows the average of all wheels.
			const std::size_t offset = type == damage_type::wear ? 0xD0 : 0xA8;
			const float *const wheels = read<const float *>(vehicle + offset);
			const std::uint64_t count = read<std::uint64_t>(vehicle + offset + 8);
			if (count == 0 || count > 256)
			{
				return 0;
			}
			for (std::uint64_t index = 0; index < count; ++index)
			{
				value += wheels[index];
			}
			value /= static_cast<float>(count);
		}
		else
		{
			value = read<float>(vehicle + damage_offset(part, type));
		}
		return value > 1 ? 1.0f : value > 0 ? value : 0.0f;
	}

	inline void read_damage_values(const std::uint8_t *const vehicle, const vehicle_part first, const vehicle_part last,
		damage_state &result)
	{
		for (int index = static_cast<int>(first); index <= static_cast<int>(last); ++index)
		{
			const vehicle_part part = static_cast<vehicle_part>(index);
			const float wear = read_damage_value(vehicle, part, damage_type::wear);
			const float damage = read_damage_value(vehicle, part, damage_type::damage);
			result.wear[index] = wear > result.wear[index] ? wear : result.wear[index];
			result.damage[index] = damage > result.damage[index] ? damage : result.damage[index];
		}
	}

	// The factors of def/damage_data.sii that lead to damage or wear, one after the other.
	constexpr std::size_t first_damage_factor = 0x28;
	constexpr int damage_factor_count = 34;

	struct damage_factors
	{
		// The object of the game that contains the factors.
		std::uint8_t *object = nullptr;
		// The values of the factors that were set to 0, or 0 for the other ones.
		float originals[damage_factor_count]{};
	};

	// The groups for accidents and for driving are first damage and then wear, both for the truck
	// and for the trailer.
	constexpr damage_type damage_factor_type(const int index)
	{
		const std::size_t offset = first_damage_factor + index * sizeof(float);
		return (offset >= 0x40 && offset <= 0x50) || (offset >= 0x60 && offset <= 0x68)
			|| (offset >= 0x84 && offset <= 0x94) || offset >= 0xA4 ? damage_type::wear : damage_type::damage;
	}

	// Sets the factors for damage or wear to 0, or restores them. The game multiplies every new damage
	// and wear by them. Does nothing if they already have the right value. Returns false if they
	// are not available.
	inline bool change_damage_factors(const addresses &source, const bool no_damage, const bool no_wear, damage_factors &state)
	{
		__try
		{
			std::uint8_t *const game = read<std::uint8_t *>(source.game_pointer);
			std::uint8_t *const object = game ? read<std::uint8_t *>(game + 0x4E8) : nullptr;
			if (object != state.object)
			{
				// The game has loaded the factors again.
				state = damage_factors();
				state.object = object;
			}
			if (!object)
			{
				return false;
			}
			for (int index = 0; index < damage_factor_count; ++index)
			{
				float &factor = reinterpret_cast<float *>(object + first_damage_factor)[index];
				float &original = state.originals[index];
				if (damage_factor_type(index) == damage_type::wear ? no_wear : no_damage)
				{
					if (factor > 0)
					{
						original = factor;
						factor = 0;
					}
				}
				else if (original > 0)
				{
					factor = factor == 0 ? original : factor;
					original = 0;
				}
			}
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Returns false if a pointer is not readable.
	inline bool read_damage(const addresses &source, damage_state &result)
	{
		if (!source.repair_truck)
		{
			return false;
		}
		__try
		{
			if (const std::uint8_t *const truck = find_truck(source))
			{
				result.truck_available = true;
				read_damage_values(truck, vehicle_part::truck_engine, vehicle_part::truck_wheels, result);
			}
			std::uint8_t *trailer = find_connected_trailer(source);
			while (trailer && result.trailer_count < max_trailers)
			{
				++result.trailer_count;
				read_damage_values(trailer, vehicle_part::trailer_body, vehicle_part::trailer_wheels, result);
				trailer = next_trailer(source, trailer);
			}
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Removes the wear or the damage of one part. Applies to all trailers or their
	// cargo at once. Returns false if there is no such vehicle or value.
	inline bool repair(const addresses &source, const vehicle_part part, const damage_type type)
	{
		using wheel_function = void(__fastcall *)(void *vehicle, float value);
		const std::size_t offset = damage_offset(part, type);
		if (!source.repair_truck || (offset == 0 && !is_wheels(part)))
		{
			return false;
		}
		__try
		{
			const bool is_truck = part <= vehicle_part::truck_wheels;
			std::uint8_t *vehicle = is_truck ? find_truck(source)
				: part == vehicle_part::cargo ? find_job_trailer(source) : find_connected_trailer(source);
			bool repaired = false;
			for (int index = 0; vehicle && index < max_trailers; ++index)
			{
				if (is_wheels(part))
				{
					const std::uint8_t *const function =
						type == damage_type::wear ? source.set_wheel_wear : source.set_wheel_damage;
					reinterpret_cast<wheel_function>(reinterpret_cast<std::uintptr_t>(function))(vehicle, 0);
				}
				else
				{
					*reinterpret_cast<float *>(vehicle + offset) = 0;
				}
				repaired = true;
				vehicle = is_truck ? nullptr : next_trailer(source, vehicle);
			}
			return repaired;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	struct clock_state
	{
		// Only used to recognize that another game was loaded.
		const void *economy = nullptr;
		const void *environment = nullptr;
		// Minutes since the start of the game, and the seconds since the last full minute.
		std::uint32_t minutes = 0;
		float seconds = 0;
		// The time the sun and the sky are shown for.
		std::uint32_t sky_minutes = 0;
		// The game does not adjust the sky to its clock.
		bool sky_held = false;
		bool photo_mode = false;
	};

	// Returns false if no game is loaded or a pointer is not readable.
	inline bool read_clock(const addresses &source, clock_state &result)
	{
		using pointer = const std::uint8_t *;
		__try
		{
			const pointer game = source.game_pointer ? read<pointer>(source.game_pointer) : nullptr;
			const pointer economy = source.economy_pointer ? read<pointer>(source.economy_pointer) : nullptr;
			const pointer environment = game && economy ? read<pointer>(game + 0x998) : nullptr;
			if (!environment)
			{
				return false;
			}
			result.economy = economy;
			result.environment = environment;
			result.minutes = read<std::uint32_t>(economy + 0x19C);
			result.seconds = read<float>(economy + 0x1A0);
			result.sky_minutes = read<std::uint32_t>(environment + 0x3E80);
			result.sky_held = read<std::uint32_t>(environment + 0x4714) != 0;
			result.photo_mode = read<std::uint8_t>(game + 0x8F4) != 0;
			return result.seconds >= 0 && result.seconds <= 600;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	inline bool write_clock(const addresses &source, const std::uint32_t minutes, const float seconds)
	{
		__try
		{
			auto *const economy = *reinterpret_cast<std::uint8_t *const *>(source.economy_pointer);
			*reinterpret_cast<std::uint32_t *>(economy + 0x19C) = minutes;
			*reinterpret_cast<float *>(economy + 0x1A0) = seconds;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Checks the offsets that are used to let the driver sleep. Requires the addresses found by
	// find_addresses.
	inline bool is_sleep_supported(const HMODULE module, const addresses &source)
	{
		// Applies the time that has passed while the driver was resting.
		static constexpr int rest_pattern[] = {
			0x48, 0x8B, 0x87, 0x70, 0x01, 0x00, 0x00, 0x0F, 0x57, 0xD2, 0x0F, 0x57, 0xC0, 0x0F, 0x57, 0xC9,
			0x8B, 0x90, 0xC0, 0x00, 0x00, 0x00, 0x8B, 0x88, 0xC4, 0x00, 0x00, 0x00, 0x39, 0x55, 0x50, 0xF3,
			0x48, 0x0F, 0x2A, 0xD2, 0x0F, 0x42, 0x55, 0x50, 0x89, 0x55, 0x50, 0xF3, 0x48, 0x0F, 0x2A, 0xC1,
			0x41, 0x8B, 0xCE, 0xF3, 0x48, 0x0F, 0x2A, 0xC9, 0xF3, 0x0F, 0x5E, 0xD0, 0xF3, 0x0F, 0x59, 0xD1,
			0xF3, 0x4C, 0x0F, 0x2C, 0xC2, 0x44, 0x3B, 0xC2, 0x73, 0x13, 0x44, 0x3B, 0xF2, 0x73, 0x0E, 0x44,
			0x3B, 0xB0, 0xC4, 0x00, 0x00, 0x00, 0x73, 0x05, 0x41, 0x2B, 0xD0, 0xEB, 0x03, 0x41, 0x8B, 0xD4,
			0x89, 0x55, 0x50, 0x8B, 0x55, 0x5C, 0x41, 0x03, 0xD6, 0x3B, 0x90, 0xC4, 0x00, 0x00, 0x00, 0x72,
			0x0D, 0x44, 0x89, 0x65, 0x58, 0x44, 0x89, 0x65, 0x5C, 0xE9, any, any, any, any, 0x44, 0x01,
			0x75, 0x58, 0x44, 0x89, 0x65, 0x5C};
		// The screen of the game for sleeping skips the time and adds it to the time that was slept.
		static constexpr int screen_pattern[] = {
			0x48, 0x8B, 0x1D, any, any, any, any, 0x41, 0xB1, 0x01, 0x8B, 0x97, 0xB8, 0x01, 0x00, 0x00,
			0x48, 0x8B, 0xCB, 0x0F, 0xB6, 0xC0, 0x83, 0xE0, 0x1F, 0xC6, 0x44, 0x24, 0x20, 0x00, 0x83, 0xF8,
			0x02, 0x40, 0x0F, 0x95, 0xC6, 0x44, 0x8B, 0xC6, 0xE8, any, any, any, any, 0x48, 0x8B, 0x4B,
			0x18, 0x48, 0x8D, 0x54, 0x24, 0x40, 0x8B, 0x87, 0xB8, 0x01, 0x00, 0x00, 0x01, 0x41, 0x54};
		code_section section;
		if (!source.economy_pointer || !find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const screen = find_unique(section, screen_pattern);
		return screen && find_unique(section, rest_pattern) && resolve_relative(screen + 3) == source.economy_pointer;
	}

	// All values are in minutes.
	struct driver_state
	{
		// The time since the driver was fully rested. Sleeping lowers it.
		std::uint32_t fatigue = 0;
		// The time since the last mandatory break.
		std::uint32_t working = 0;
	};

	// Lets the driver sleep like the parking areas of the game, but does not change the clock. The
	// calculation is the one of the game: 9 hours are enough to be fully rested, and a shorter rest counts
	// as working time.
	inline bool let_driver_sleep(const addresses &source, const std::uint32_t minutes, driver_state &before,
		driver_state &after)
	{
		__try
		{
			auto *const economy = *reinterpret_cast<std::uint8_t *const *>(source.economy_pointer);
			auto *const driver = economy ? *reinterpret_cast<std::uint8_t *const *>(economy + 0x18) : nullptr;
			const auto *const limits = economy ? read<const std::uint8_t *>(economy + 0x170) : nullptr;
			if (!driver || !limits)
			{
				return false;
			}
			const std::uint32_t longest_drive = read<std::uint32_t>(limits + 0xC0);
			const std::uint32_t full_rest = read<std::uint32_t>(limits + 0xC4);
			if (full_rest == 0)
			{
				return false;
			}
			auto &fatigue = *reinterpret_cast<std::uint32_t *>(driver + 0x50);
			auto &slept = *reinterpret_cast<std::uint32_t *>(driver + 0x54);
			auto &working = *reinterpret_cast<std::uint32_t *>(driver + 0x58);
			auto &resting = *reinterpret_cast<std::uint32_t *>(driver + 0x5C);
			before = {fatigue, working};

			const std::uint32_t tiredness = fatigue < longest_drive ? fatigue : longest_drive;
			const std::uint64_t recovered = static_cast<std::uint64_t>(longest_drive) * minutes / full_rest;
			fatigue = minutes >= full_rest || minutes >= tiredness || recovered >= tiredness
				? 0 : tiredness - static_cast<std::uint32_t>(recovered);
			working = resting + minutes >= full_rest ? 0 : working + minutes;
			resting = 0;
			slept += minutes;
			after = {fatigue, working};
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// While the sky is held, the game does not adjust it to its clock.
	inline bool hold_sky(const addresses &source, const bool hold)
	{
		__try
		{
			auto *const game = *reinterpret_cast<std::uint8_t *const *>(source.game_pointer);
			auto *const environment = *reinterpret_cast<std::uint8_t *const *>(game + 0x998);
			*reinterpret_cast<std::uint32_t *>(environment + 0x4714) = hold ? 1 : 0;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Moves the sun and the sky without changing the clock, like the photo mode of the
	// game. The fraction belongs to the current minute.
	inline bool show_sky(const addresses &source, const std::uint32_t minutes, const float fraction)
	{
		clock_state current;
		if (!source.show_sky || !read_clock(source, current))
		{
			return false;
		}
		using function = void(__fastcall *)(void *environment);
		auto *const game = *reinterpret_cast<std::uint8_t *const *>(source.game_pointer);
		auto *const environment = *reinterpret_cast<std::uint8_t *const *>(game + 0x998);
		*reinterpret_cast<std::uint32_t *>(environment + 0x3E80) = minutes;
		*reinterpret_cast<float *>(environment + 0x3E84) = fraction;
		reinterpret_cast<function>(reinterpret_cast<std::uintptr_t>(source.show_sky))(environment);
		return true;
	}

	// The balance of the company in whole euros, or null if no game is loaded. Accesses
	// memory without protection.
	inline std::int64_t *find_money(const addresses &source)
	{
		auto *const economy = *reinterpret_cast<std::uint8_t *const *>(source.economy_pointer);
		auto *const bank = economy ? *reinterpret_cast<std::uint8_t *const *>(economy + 0x10) : nullptr;
		return bank ? reinterpret_cast<std::int64_t *>(bank + 0x10) : nullptr;
	}

	inline bool read_money(const addresses &source, std::int64_t &result)
	{
		__try
		{
			const std::int64_t *const money = source.economy_pointer ? find_money(source) : nullptr;
			if (!money)
			{
				return false;
			}
			result = *money;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Does not overdraw the account.
	inline bool withdraw_money(const addresses &source, const std::uint32_t amount)
	{
		std::int64_t balance = 0;
		if (!read_money(source, balance) || balance < amount)
		{
			return false;
		}
		__try
		{
			*find_money(source) = balance - amount;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The game function also updates the values that depend on the weather.
	inline bool set_weather(const addresses &source, const int weather)
	{
		state current;
		if ((weather != 0 && weather != 1) || !read_state(source, current) || !current.skybox_available)
		{
			return false;
		}
		using function = void(__fastcall *)(void *environment, int weather, bool immediate);
		auto *const game = *reinterpret_cast<std::uint8_t *const *>(source.game_pointer);
		reinterpret_cast<function>(reinterpret_cast<std::uintptr_t>(source.set_weather))(
			*reinterpret_cast<void **>(game + 0x998), weather, true);
		return true;
	}

	// The index is zero-based and applies to the current weather.
	inline bool set_skybox(const addresses &source, const std::uint64_t index)
	{
		state current;
		if (!read_state(source, current) || !current.skybox_available || index >= current.skybox_count)
		{
			return false;
		}
		using function = void(__fastcall *)(void *environment, std::uint64_t index);
		auto *const game = *reinterpret_cast<std::uint8_t *const *>(source.game_pointer);
		reinterpret_cast<function>(reinterpret_cast<std::uintptr_t>(source.set_skybox))(
			*reinterpret_cast<void **>(game + 0x998), index);
		return true;
	}

	// The two bytes at map_key_jump: the jump that skips the overlay without a convoy, and two
	// instructions without an effect in its place.
	constexpr std::uint8_t map_key_original[] = {0x74, 0x21};
	constexpr std::uint8_t map_key_overlay[] = {0x90, 0x90};

	// Finds the place where the game chooses between its two maps.
	inline bool find_map_key_address(const HMODULE module, addresses &result)
	{
		// Checks for a convoy and for a moving vehicle, and opens the overlay if both apply.
		static constexpr int key_pattern[] = {
			0xE8, any, any, any, any, 0x84, 0xC0, 0x74, 0x21, 0x49, 0x8B, 0xCC, 0xE8, any, any, any,
			any, 0x84, 0xC0, 0x74, 0x15, 0x49, 0x8B, 0xCC, 0xE8, any, any, any, any, 0x49, 0x8B, 0x94,
			0x24, 0x98, 0x00, 0x00, 0x00};
		static constexpr int convoy_pattern[] = {
			0x48, 0x8B, 0x0D, any, any, any, any, 0x48, 0x85, 0xC9, 0x74, 0x1F, 0x0F, 0xB6, 0x41, 0x0B,
			0x2C, 0x08, 0x3C, 0x01, 0x77, 0x15, 0x48, 0x8B, 0x41, 0x10, 0x48, 0x85, 0xC0, 0x74, 0x0C, 0x80,
			0xB8, 0xC8, 0x00, 0x00, 0x00, 0x05, 0x75, 0x03, 0xB0, 0x01, 0xC3, 0x32, 0xC0, 0xC3};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const key = find_unique(section, key_pattern);
		const std::uint8_t *const convoy = find_unique(section, convoy_pattern);
		if (!key || !convoy || resolve_relative(key + 1) != convoy)
		{
			return false;
		}
		result.map_key_jump = key + 7;
		return true;
	}

	// Changes the code of the game, so that it does not check for a convoy, or restores it. The game
	// only executes this code on the thread that also runs the telemetry callbacks.
	inline bool write_map_key(const addresses &source, const bool overlay)
	{
		const std::uint8_t *const before = overlay ? map_key_original : map_key_overlay;
		const std::uint8_t *const after = overlay ? map_key_overlay : map_key_original;
		constexpr std::size_t size = sizeof(map_key_original);
		auto *const code = const_cast<std::uint8_t *>(source.map_key_jump);
		// Something else has changed the code.
		if (!code || std::memcmp(code, before, size) != 0)
		{
			return false;
		}
		DWORD protection = 0;
		if (!VirtualProtect(code, size, PAGE_EXECUTE_READWRITE, &protection))
		{
			return false;
		}
		std::memcpy(code, after, size);
		VirtualProtect(code, size, protection, &protection);
		FlushInstructionCache(GetCurrentProcess(), code, size);
		return true;
	}

	// The game does not accept a higher value.
	constexpr float highest_traffic = 10;

	// Finds the traffic and the variable for its density.
	inline bool find_traffic_addresses(const HMODULE module, addresses &result)
	{
		// Called by the console command. Checks the value and passes it on to the traffic.
		static constexpr int command_pattern[] = {
			0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0xCA, 0x33, 0xD2, 0xE8, any, any, any, any, 0x0F, 0x57,
			0xD2, 0x0F, 0x57, 0xC9, 0xF2, 0x0F, 0x5A, 0xD0, 0x0F, 0x2F, 0xD1, 0x72, 0x24, 0x0F, 0x2F, 0x15,
			any, any, any, any, 0x77, 0x1B, 0x48, 0x8B, 0x0D, any, any, any, any, 0x48, 0x85, 0xC9,
			0x74, 0x08, 0x0F, 0x28, 0xCA, 0xE8, any, any, any, any, 0xB0, 0x01};
		static constexpr int limit_pattern[] = {
			0x40, 0x55, 0x56, 0x57, 0x48, 0x8B, 0xEC, 0x48, 0x83, 0xEC, 0x70, 0x48, 0x8B, 0x41, 0x18, 0x0F,
			0x57, 0xC0, 0x48, 0x8B, 0xF9, 0x8B, 0x50, 0x10, 0x8B, 0x81, 0x94, 0x05, 0x00, 0x00, 0xF3, 0x48,
			0x0F, 0x2A, 0xC2, 0xF3, 0x0F, 0x59, 0xC1, 0xF3, 0x48, 0x0F, 0x2C, 0xF0};
		// Returns the density for the current time and checks first whether the variable is 0.
		static constexpr int density_pattern[] = {
			0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xD9, 0x48, 0x8D, 0x0D, any, any, any, any,
			0xE8, any, any, any, any, 0x0F, 0x57, 0xE4, 0x0F, 0x2F, 0xC4, 0x0F, 0x86, any, any, any,
			any, 0x80, 0xBB, 0x05, 0x04, 0x00, 0x00, 0x00};
		code_section section;
		if (!find_code_section(module, section) || !are_variables_supported(section))
		{
			return false;
		}
		const std::uint8_t *const command = find_unique(section, command_pattern);
		const std::uint8_t *const limit = find_unique(section, limit_pattern);
		const std::uint8_t *const density = find_unique(section, density_pattern);
		if (!command || !limit || !density || resolve_relative(command + 54) != limit)
		{
			return false;
		}
		auto *const variable = const_cast<std::uint8_t *>(resolve_relative(density + 12));
		if (std::strcmp(reinterpret_cast<const char *>(variable + 0x08), "g_traffic") != 0)
		{
			return false;
		}
		result.traffic_variable = variable;
		result.traffic_pointer = resolve_relative(command + 41);
		result.set_traffic_limit = limit;
		return true;
	}

	// Returns the traffic, or null while no game is loaded.
	inline std::uint8_t *read_traffic(const addresses &source)
	{
		__try
		{
			auto *const traffic = read<std::uint8_t *>(source.traffic_pointer);
			return traffic && (read<std::uint32_t>(traffic + 0x08) & 0x80000000) != 0 && read<const std::uint8_t *>(traffic + 0x18)
				? traffic : nullptr;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return nullptr;
		}
	}

	// The highest number of vehicles.
	inline bool read_traffic_limit(const addresses &source, std::uint32_t &limit)
	{
		const std::uint8_t *const traffic = read_traffic(source);
		if (!traffic)
		{
			return false;
		}
		limit = read<std::uint32_t>(traffic + 0x594);
		return true;
	}

	// Does the same as the console command, but keeps the text of the variable, which the game saves. If
	// no game is loaded, the game uses the number as soon as it creates the traffic.
	inline bool write_traffic(const addresses &source, const float value)
	{
		if (!write_variable(source.traffic_variable, value))
		{
			return false;
		}
		if (std::uint8_t *const traffic = read_traffic(source))
		{
			using function = void(__fastcall *)(void *traffic, float value);
			reinterpret_cast<function>(reinterpret_cast<std::uintptr_t>(source.set_traffic_limit))(traffic, value);
		}
		return true;
	}

	// The groups for the collisions of the physics. Road blocks are in a group that only stops the vehicle of
	// the player. Nothing collides with the other one.
	constexpr std::uint32_t road_block_group = 3;
	constexpr std::uint32_t no_collision_group = 0;

	// Finds the place where the game creates the invisible walls at the end of the usable roads.
	inline bool find_road_block_addresses(const HMODULE module, addresses &result)
	{
		// Selects the group for the wall of a row of models, depending on its scheme.
		static constexpr int collision_pattern[] = {
			0x48, 0x8B, 0x4D, 0x28, 0x4C, 0x8B, 0xF8, 0x48, 0x89, 0x88, 0x98, 0x00, 0x00, 0x00, 0x48, 0x8B,
			0x4D, 0x28, 0x48, 0x8B, 0x51, 0x50, 0x80, 0x7A, 0x78, 0x00, 0x74, 0x15, 0xBA, 0x03, 0x00, 0x00,
			0x00, 0x48, 0x8B, 0xCB, 0xE8, any, any, any, any, 0x8B, 0x15, any, any, any, any, 0xEB,
			0x2D, 0x80, 0x7A, 0x79, 0x00};
		// Adds the wall to the scene, a little later in the same function.
		static constexpr int scene_pattern[] = {
			0x48, 0x8B, 0x05, any, any, any, any, 0x48, 0x8B, 0xCB, 0x48, 0x8B, 0x90, 0xA0, 0x2D, 0x00,
			0x00, 0xE8, any, any, any, any, 0x48, 0x8D, 0xB5, 0x48, 0x04, 0x00, 0x00};
		// Adds an actor to the list of a scene.
		static constexpr int insert_pattern[] = {
			0x48, 0x8D, 0x4D, 0x08, 0x48, 0x89, 0x74, 0x24, 0x40, 0x48, 0x8D, 0x54, 0x24, 0x30, 0x48, 0x89,
			0x7C, 0x24, 0x30, 0xE8, any, any, any, any, 0x8B, 0x97, 0x90, 0x00, 0x00, 0x00, 0x83, 0xE2,
			0x3F, 0x48, 0x89, 0x6F, 0x58};
		// Changes the group of an actor and of all its shapes.
		static constexpr int group_pattern[] = {
			0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x81,
			0xA1, 0x90, 0x00, 0x00, 0x00, 0x3F, 0xF0, 0xFF, 0xFF, 0x8B, 0xC2, 0x48, 0x8B, 0x59, 0x10, 0x83,
			0xE0, 0x3F, 0xC1, 0xE0, 0x06, 0x8B, 0xFA, 0x09, 0x81, 0x90, 0x00, 0x00, 0x00, 0x48, 0x8B, 0x41,
			0x18, 0x48, 0x8D, 0x34, 0xC3};
		// Creates an item of the map with a row of models.
		static constexpr int item_pattern[] = {
			0x48, 0x8D, 0x05, any, any, any, any, 0x48, 0x89, 0x7B, 0x50, 0x0F, 0x57, 0xC0, 0x48, 0x89,
			0x7B, 0x58, 0x48, 0x89, 0x03, 0x48, 0x8D, 0x05, any, any, any, any, 0x48, 0x89, 0x7B, 0x48,
			0x0F, 0x11, 0x43, 0x60, 0x48, 0x89, 0x7B, 0x70, 0xC7, 0x43, 0x78, 0x00, 0x00, 0x80, 0x3F};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const collision = find_unique(section, collision_pattern);
		const std::uint8_t *const scene = find_unique(section, scene_pattern);
		const std::uint8_t *const insert = find_unique(section, insert_pattern);
		const std::uint8_t *const group = find_unique(section, group_pattern);
		const std::uint8_t *const item = find_unique(section, item_pattern);
		if (!collision || !scene || !insert || !group || !item || scene != collision + 0x66
			|| resolve_relative(collision + 37) != group || resolve_relative(scene + 18) != insert - 0x6D
			|| resolve_relative(scene + 3) != result.game_pointer)
		{
			return false;
		}
		result.set_collision_group = group;
		result.models_item_type = resolve_relative(item + 3);
		return true;
	}

	// Returns the item of the map to which an object of the physics belongs, or null. It can also be something else.
	inline const std::uint8_t *read_item(const std::uint8_t *const actor)
	{
		if (read<std::uint64_t>(actor + 0x18) == 0)
		{
			return nullptr;
		}
		const auto *const shape = read<const std::uint8_t *>(read<const std::uint8_t *>(actor + 0x10));
		return shape ? read<const std::uint8_t *>(shape + 0x98) : nullptr;
	}

	// Returns whether the wall belongs to a scheme that limits the player.
	inline bool is_road_block(const addresses &source, const std::uint8_t *const actor)
	{
		const auto *const item = read_item(actor);
		if (!item || read<const std::uint8_t *>(item) != source.models_item_type)
		{
			return false;
		}
		// An odd number is not a pointer, but the name of a scheme that does not exist.
		const auto *const scheme = read<const std::uint8_t *>(item + 0x50);
		return scheme && (reinterpret_cast<std::uintptr_t>(scheme) & 1) == 0 && read<std::uint8_t>(scheme + 0x78) != 0;
	}

	// Opens or closes all road blocks that are loaded. The game only creates them near the vehicle, always closed.
	inline bool write_road_blocks(const addresses &source, const bool open)
	{
		const std::uint32_t before = open ? road_block_group : no_collision_group;
		const std::uint32_t after = open ? no_collision_group : road_block_group;
		__try
		{
			const auto *const game = read<const std::uint8_t *>(source.game_pointer);
			const auto *const scene = game ? read<const std::uint8_t *>(game + 0x2DA0) : nullptr;
			if (!scene)
			{
				return true;
			}
			const auto *const actors = read<const std::uint8_t *>(scene + 0x10);
			const auto count = read<std::uint64_t>(scene + 0x18);
			for (std::uint64_t index = 0; index < count; ++index)
			{
				auto *const actor = read<std::uint8_t *>(actors + index * sizeof(void *));
				if (actor && (read<std::uint32_t>(actor + 0x90) >> 6 & 0x3F) == before && is_road_block(source, actor))
				{
					using function = void(__fastcall *)(void *actor, std::uint32_t group);
					reinterpret_cast<function>(reinterpret_cast<std::uintptr_t>(source.set_collision_group))(actor, after);
				}
			}
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The gates of toll stations and borders are in the group of the moving objects, which stop all vehicles.
	constexpr std::uint32_t toll_gate_group = 4;

	// Finds the way from the objects of the physics to the gates of a toll station or a border. Call it after
	// find_road_block_addresses, because the group is changed with the same function.
	inline bool find_toll_gate_addresses(const HMODULE module, addresses &result)
	{
		// Creates an item of the map with a building or a crossing.
		static constexpr int prefab_pattern[] = {
			0x48, 0x8D, 0x05, any, any, any, any, 0x48, 0x89, 0x77, 0x48, 0x48, 0x89, 0x07, 0x48, 0x8D,
			0x05, any, any, any, any, 0x48, 0x89, 0x47, 0x50, 0x48, 0x8D, 0x05, any, any, any, any,
			0x89, 0x77, 0x5C, 0x48, 0x89, 0xB7, 0x90, 0x00, 0x00, 0x00};
		// Reads the file of its model.
		static constexpr int model_pattern[] = {
			0x48, 0x8B, 0x57, 0x28, 0x48, 0x8B, 0x8A, 0x90, 0x00, 0x00, 0x00, 0x48, 0x8B, 0x41, 0x38, 0x80,
			0x38, 0x00};
		// Reads the end of its list of traffic lights and gates.
		static constexpr int list_pattern[] = {
			0x48, 0x8B, 0x8F, 0x90, 0x00, 0x00, 0x00, 0x4C, 0x8B, 0x97, 0x88, 0x00, 0x00, 0x00, 0x48, 0xC1,
			0xE1, 0x04, 0x49, 0x83, 0xC2, 0xF0, 0x4C, 0x03, 0xD1};
		// Stores a traffic light or a gate in this list.
		static constexpr int store_pattern[] = {
			0x48, 0x8B, 0xC8, 0xC6, 0x44, 0x24, 0x20, 0x00, 0x48, 0x89, 0x43, 0x08, 0xE8, any, any, any,
			any, 0x48, 0x8B, 0x5C};
		// Creates a traffic light or a gate.
		static constexpr int gate_pattern[] = {
			0x48, 0x8D, 0x0D, any, any, any, any, 0x48, 0x89, 0x0F, 0x48, 0x8D, 0x0D, any, any, any,
			any, 0x48, 0x89, 0x4F, 0x10, 0x48, 0x8D, 0x0D, any, any, any, any, 0x48, 0x89, 0x8F, 0x80,
			0x00, 0x00, 0x00};
		// Checks whether it can move.
		static constexpr int moving_pattern[] = {
			0x44, 0x38, 0xA7, 0x36, 0x01, 0x00, 0x00, 0x0F, 0x95, 0xC1, 0xFE, 0xC1, 0x88, 0x8F, 0x37, 0x01,
			0x00, 0x00};
		// Selects the group for one of its objects of the physics.
		static constexpr int group_pattern[] = {
			0x48, 0x8B, 0x4E, 0x08, 0xBA, 0x04, 0x00, 0x00, 0x00, 0xE8, any, any, any, any};
		// Reads the list of these objects, a little later in the same function.
		static constexpr int objects_pattern[] = {
			0x48, 0x8B, 0x9F, 0x50, 0x01, 0x00, 0x00, 0x48, 0x8B, 0x87, 0x58, 0x01, 0x00, 0x00, 0x0F, 0x28,
			0x05, any, any, any, any, 0x0F, 0x11, 0x45, 0x28, 0xC7, 0x45, 0x38, 0xFF, 0xFF, 0x7F, 0xFF,
			0x48, 0x8D, 0x0C, 0x40, 0xC7, 0x45, 0x3C, 0xFF, 0xFF, 0x7F, 0xFF, 0x48, 0xC1, 0xE1, 0x05, 0x48,
			0x03, 0xCB, 0x48, 0x3B, 0xD9};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const prefab = find_unique(section, prefab_pattern);
		const std::uint8_t *const gate = find_unique(section, gate_pattern);
		const std::uint8_t *const group = find_unique(section, group_pattern);
		if (!prefab || !gate || !group || resolve_relative(group + 10) != result.set_collision_group
			|| !find_unique(section, model_pattern) || !find_unique(section, list_pattern) || !find_unique(section, store_pattern)
			|| !find_unique(section, moving_pattern) || !find_unique(section, objects_pattern))
		{
			return false;
		}
		result.prefab_item_type = resolve_relative(prefab + 3);
		result.gate_type = resolve_relative(gate + 3);
		return true;
	}

	// Finds the gates that do not belong to a building, but are items of the map on their own. Borders have them at the lanes
	// for trucks, buses and cars. Call it after find_toll_gate_addresses.
	inline bool find_gate_item_addresses(const HMODULE module, addresses &result)
	{
		// Creates such an item, with the list of its names and without a gate.
		static constexpr int item_pattern[] = {
			0x49, 0x8D, 0x8E, 0x88, 0x00, 0x00, 0x00, 0x49, 0x8D, 0x9E, 0xE8, 0x00, 0x00, 0x00, 0x49, 0x89,
			0x96, 0x40, 0x01, 0x00, 0x00, 0xBE, 0x02, 0x00, 0x00, 0x00, 0x66, 0x41, 0x89, 0x96, 0x78, 0x01,
			0x00, 0x00, 0x48, 0x8D, 0x05, any, any, any, any, 0x41, 0x88, 0x96, 0x7A, 0x01, 0x00, 0x00,
			0x49, 0x89, 0x06};
		// Reads one of its names.
		static constexpr int name_pattern[] = {
			0x4C, 0x8B, 0x46, 0x40, 0x48, 0x8D, 0x0D, any, any, any, any, 0x48, 0x8B, 0xD3, 0x48, 0xC1,
			0xE2, 0x05, 0x49, 0x03, 0x56, 0x08, 0x48, 0x8B, 0x52, 0x08, 0xE8};
		// Creates its gate.
		static constexpr int store_pattern[] = {
			0xBA, 0x07, 0x00, 0x00, 0x00, 0x48, 0x8B, 0x01, 0xFF, 0x50, 0x78, 0x48, 0x8D, 0x4B, 0x48, 0x48,
			0x89, 0x83, 0x40, 0x01, 0x00, 0x00};
		// Adds an item to the ones that are loaded.
		static constexpr int list_pattern[] = {
			0x4C, 0x8B, 0xF1, 0x48, 0x8B, 0xEA, 0x48, 0x81, 0xC1, 0xC8, 0x2B, 0x00, 0x00, 0xE8, any, any,
			any, any, 0x81, 0x4D, 0x38, 0x80, 0x00, 0x00, 0x00};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const item = find_unique(section, item_pattern);
		if (!item || !find_unique(section, name_pattern) || !find_unique(section, store_pattern)
			|| !find_unique(section, list_pattern))
		{
			return false;
		}
		result.gate_item_type = resolve_relative(item + 37);
		return true;
	}

	// Returns whether the building is a toll station or belongs to a border. The files of toll stations are in
	// /prefab/tollgate and /prefab2/tollgate, or their names begin with toll. The ones of borders are in /prefab/border
	// and /prefab2/border_crossing. Other buildings with gates do not contain these texts.
	inline bool is_toll_or_border(const std::uint8_t *const item)
	{
		const auto *const model = read<const std::uint8_t *>(item + 0x90);
		const auto *const file = model ? read<const char *>(model + 0x38) : nullptr;
		constexpr int longest_file = 256;
		for (int index = 0; file && index < longest_file && file[index] != 0; ++index)
		{
			if (std::strncmp(file + index, "/toll", 5) == 0 || std::strncmp(file + index, "/border", 7) == 0)
			{
				return true;
			}
		}
		return false;
	}

	// Returns whether a gate that is an item of the map on its own belongs to a border. Its names say who can open it, for example
	// universal.rect.manual.border.truck_only, and bus_only, car_only or no_truck. Other gates do not contain this text.
	inline bool is_border_gate_item(const std::uint8_t *const item)
	{
		const auto *const names = read<const std::uint8_t *>(item + 0x90);
		const auto count = read<std::uint64_t>(item + 0x98);
		for (std::uint64_t index = 0; index < count; ++index)
		{
			const auto *const name = read<const char *>(names + index * 0x20 + 0x08);
			if (name && std::strstr(name, ".border."))
			{
				return true;
			}
		}
		return false;
	}

	// Returns whether it is a gate that can move, not a traffic light.
	inline bool is_moving_gate(const addresses &source, const std::uint8_t *const gate)
	{
		return gate && read<const std::uint8_t *>(gate) == source.gate_type && read<std::uint8_t>(gate + 0x136) != 0;
	}

	// Changes the group of all objects of a gate.
	inline void write_gate(const addresses &source, const std::uint8_t *const gate, const std::uint32_t before,
		const std::uint32_t after)
	{
		// The list is empty until the vehicle is near the gate.
		const auto *const objects = read<const std::uint8_t *>(gate + 0x150);
		const auto object_count = read<std::uint64_t>(gate + 0x158);
		for (std::uint64_t object = 0; object < object_count; ++object)
		{
			auto *const actor = read<std::uint8_t *>(objects + object * 0x60 + 0x08);
			if (actor && (read<std::uint32_t>(actor + 0x90) >> 6 & 0x3F) == before)
			{
				using function = void(__fastcall *)(void *actor, std::uint32_t group);
				reinterpret_cast<function>(reinterpret_cast<std::uintptr_t>(source.set_collision_group))(actor, after);
			}
		}
	}

	// Changes the group of all loaded gates of borders that do not belong to a building.
	inline void write_border_gate_items(const addresses &source, const std::uint8_t *const game, const std::uint32_t before,
		const std::uint32_t after)
	{
		const auto count = read<std::uint64_t>(game + 0x2BD0);
		const auto *const items = read<const std::uint8_t *>(game + 0x2BD8);
		for (std::uint64_t index = 0; index < count; ++index)
		{
			const auto *const item = read<const std::uint8_t *>(items + index * sizeof(void *));
			if (!item || read<const std::uint8_t *>(item) != source.gate_item_type)
			{
				continue;
			}
			const auto *const gate = read<const std::uint8_t *>(item + 0x140);
			if (is_moving_gate(source, gate) && is_border_gate_item(item))
			{
				write_gate(source, gate, before, after);
			}
		}
	}

	// Changes the group of all gates of a building, but not that of its traffic lights.
	inline void write_gates(const addresses &source, const std::uint8_t *const item, const std::uint32_t before,
		const std::uint32_t after)
	{
		const auto *const station = read<const std::uint8_t *>(item + 0x48);
		if (!station || read<const std::uint8_t *>(station + 0x28) != item)
		{
			return;
		}
		const auto *const gates = read<const std::uint8_t *>(station + 0x88);
		const auto gate_count = read<std::uint64_t>(station + 0x90);
		for (std::uint64_t index = 0; index < gate_count; ++index)
		{
			const auto *const gate = read<const std::uint8_t *>(gates + index * 0x10 + 0x08);
			if (is_moving_gate(source, gate))
			{
				write_gate(source, gate, before, after);
			}
		}
	}

	// Lets the vehicle pass through the gates of all toll stations and borders that are loaded, or stops it there again.
	inline bool write_toll_gates(const addresses &source, const bool open)
	{
		const std::uint32_t before = open ? toll_gate_group : no_collision_group;
		const std::uint32_t after = open ? no_collision_group : toll_gate_group;
		__try
		{
			const auto *const game = read<const std::uint8_t *>(source.game_pointer);
			const auto *const scene = game ? read<const std::uint8_t *>(game + 0x2DA0) : nullptr;
			if (!scene)
			{
				return true;
			}
			const auto *const actors = read<const std::uint8_t *>(scene + 0x10);
			const auto count = read<std::uint64_t>(scene + 0x18);
			// A building consists of several objects, usually one after the other.
			const std::uint8_t *last_item = nullptr;
			// The objects of a gate only lead to the gate itself. The item of the map to which it belongs has to be searched then.
			bool search_items = false;
			for (std::uint64_t index = 0; index < count; ++index)
			{
				const auto *const actor = read<const std::uint8_t *>(actors + index * sizeof(void *));
				const auto *const item = actor ? read_item(actor) : nullptr;
				if (!item || item == last_item)
				{
					continue;
				}
				if (read<const std::uint8_t *>(item) != source.prefab_item_type)
				{
					search_items = search_items || (source.gate_item_type && is_moving_gate(source, item)
						&& (read<std::uint32_t>(actor + 0x90) >> 6 & 0x3F) == before);
					continue;
				}
				last_item = item;
				if (is_toll_or_border(item))
				{
					write_gates(source, item, before, after);
				}
			}
			if (search_items)
			{
				write_border_gate_items(source, game, before, after);
			}
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	constexpr int max_road_events = 1024;
	// Accidents, roadworks and the like, marks on the road, and events at certain places.
	constexpr int road_event_sets = 3;
	// The time of an event that never appears. A day ends with 1440.
	constexpr std::uint32_t never_minute = 1441;

	struct road_event
	{
		std::uint8_t *address = nullptr;
		// The beginning of the name.
		char name[32]{};
		std::uint32_t set = 0;
		// The event is selected in proportion to its weight.
		float weight = 0;
		// The part of the countries in which it can appear, or 0 if it is only for certain places or for left-hand traffic.
		double share = 0;
		// The time of the day in which it can appear.
		std::uint32_t first_minute = 0;
		std::uint32_t last_minute = 0;
	};

	struct road_event_data
	{
		// The object with the list of the events, which also contains the values of the sets.
		std::uint8_t *address = nullptr;
		int count = 0;
		road_event events[max_road_events];
		// The lowest distance between two events in meters, and the probability of an event for a road.
		float distances[road_event_sets]{};
		float probabilities[road_event_sets]{};
	};

	// Finds the random events and checks the offsets that are used to access them.
	inline bool find_road_event_addresses(const HMODULE module, addresses &result)
	{
		// Generates the events for the roads that were loaded, for each set.
		static constexpr int manager_pattern[] = {
			0x48, 0x8B, 0x0D, any, any, any, any, 0x4C, 0x8B, 0x37, 0x48, 0x8B, 0x35, any, any, any,
			any, 0x48, 0x85, 0xC9, 0x74, 0x2F};
		static constexpr int sets_pattern[] = {
			0x48, 0x8B, 0x86, 0xE8, 0x16, 0x00, 0x00, 0x33, 0xDB, 0x48, 0x8B, 0x48, 0x38, 0x8B, 0x69, 0x48,
			0x85, 0xED, 0x74, 0x1B};
		// Compares a random number with the probability, and the distances to the other events.
		static constexpr int probability_pattern[] = {
			0x49, 0x8B, 0x8E, 0xE8, 0x16, 0x00, 0x00, 0x8B, 0xD8, 0x49, 0x8B, 0xD4, 0xC1, 0xEB, 0x09, 0x48,
			0x8B, 0x49, 0x38, 0x48, 0x81, 0xC1, 0x88, 0x00, 0x00, 0x00, 0xE8};
		static constexpr int distance_pattern[] = {
			0x49, 0x8B, 0x86, 0xE8, 0x16, 0x00, 0x00, 0x49, 0x8B, 0xD4, 0x48, 0x8B, 0x48, 0x38, 0x48, 0x83,
			0xC1, 0x60, 0xE8};
		// Collects the events that are possible for a road: the list, the set, the countries, the time, the
		// area and the weight.
		static constexpr int list_pattern[] = {
			0x48, 0x8B, 0x87, 0xE8, 0x16, 0x00, 0x00, 0x48, 0x8B, 0x40, 0x38, 0x4C, 0x8B, 0x60, 0x18, 0x48,
			0x8B, 0x48, 0x20, 0x49, 0x8D, 0x0C, 0xCC, 0x4C, 0x3B, 0xE1};
		static constexpr int set_pattern[] = {
			0x49, 0x8B, 0x1C, 0x24, 0x8B, 0x84, 0x24, 0x28, 0x01, 0x00, 0x00, 0x39, 0x43, 0x30, 0x0F, 0x85,
			any, any, any, any, 0x48, 0x83, 0xBB, 0x10, 0x01, 0x00, 0x00, 0x00};
		static constexpr int excluded_pattern[] = {
			0x48, 0x8B, 0x93, 0x30, 0x01, 0x00, 0x00, 0x48, 0x8B, 0x8B, 0x38, 0x01, 0x00, 0x00, 0x4C, 0x8D,
			0x04, 0xCA, 0x49, 0x3B, 0xD0, 0x74, 0x12};
		static constexpr int time_pattern[] = {
			0x8B, 0x83, 0x50, 0x01, 0x00, 0x00, 0x8B, 0x8B, 0x54, 0x01, 0x00, 0x00, 0x3B, 0xC1, 0x73, 0x11,
			0x3B, 0xE8, 0x0F, 0x82, any, any, any, any, 0x3B, 0xE9, 0x76, 0x11};
		static constexpr int area_pattern[] = {
			0x48, 0x85, 0x83, 0x60, 0x01, 0x00, 0x00, 0x74, 0x3D, 0x49, 0x8B, 0xCF, 0xE8};
		static constexpr int weight_pattern[] = {
			0xF3, 0x0F, 0x10, 0x06, 0xF3, 0x0F, 0x58, 0x83, 0xFC, 0x00, 0x00, 0x00, 0xF3, 0x0F, 0x11, 0x06};
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const manager = find_unique(section, manager_pattern);
		if (!manager || find_unique(section, sets_pattern) != manager + 0x45 || !find_unique(section, probability_pattern)
			|| !find_unique(section, distance_pattern) || !find_unique(section, list_pattern) || !find_unique(section, set_pattern)
			|| !find_unique(section, excluded_pattern) || !find_unique(section, time_pattern) || !find_unique(section, area_pattern)
			|| !find_unique(section, weight_pattern))
		{
			return false;
		}
		result.road_events_pointer = resolve_relative(manager + 13);
		return true;
	}

	// Returns the object with the list of the events, or null while no game is loaded.
	inline std::uint8_t *find_road_event_list(const addresses &source)
	{
		const auto existing = [](std::uint8_t *const object)
		{
			return object && (read<std::uint32_t>(object + 0x08) & 0x80000000) != 0 ? object : nullptr;
		};
		std::uint8_t *const manager = existing(read<std::uint8_t *>(source.road_events_pointer));
		std::uint8_t *const owner = manager ? existing(read<std::uint8_t *>(manager + 0x16E8)) : nullptr;
		return owner ? existing(read<std::uint8_t *>(owner + 0x38)) : nullptr;
	}

	// Returns whether the game has a list of the events. It is released together with the game.
	inline bool are_road_events_loaded(const addresses &source)
	{
		__try
		{
			return find_road_event_list(source) != nullptr;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Adds the countries of an event to the ones that are already known.
	inline void collect_countries(const std::uint8_t *const list, std::uint64_t (&countries)[256], int &count)
	{
		const auto *const items = read<const std::uint64_t *>(list + 0x08);
		for (std::uint64_t index = 0; index < read<std::uint64_t>(list + 0x10); ++index)
		{
			if (count < 256 && std::find(countries, countries + count, items[index]) == countries + count)
			{
				countries[count++] = items[index];
			}
		}
	}

	inline bool read_road_events(const addresses &source, road_event_data &result)
	{
		__try
		{
			std::uint8_t *const list = find_road_event_list(source);
			const std::uint64_t count = list ? read<std::uint64_t>(list + 0x20) : 0;
			if (count == 0 || count > max_road_events || read<std::uint64_t>(list + 0x70) != road_event_sets
				|| read<std::uint64_t>(list + 0x98) != road_event_sets)
			{
				return false;
			}
			std::uint64_t countries[256];
			int country_count = 0;
			auto *const *const items = read<std::uint8_t *const *>(list + 0x18);
			for (std::uint64_t index = 0; index < count; ++index)
			{
				collect_countries(items[index] + 0x100, countries, country_count);
				collect_countries(items[index] + 0x128, countries, country_count);
			}
			for (std::uint64_t index = 0; index < count; ++index)
			{
				std::uint8_t *const address = items[index];
				road_event &event = result.events[index];
				event.address = address;
				strncpy_s(event.name, read<const char *>(address + 0x18), _TRUNCATE);
				event.set = read<std::uint32_t>(address + 0x30);
				event.weight = read<float>(address + 0xFC);
				event.first_minute = read<std::uint32_t>(address + 0x150);
				event.last_minute = read<std::uint32_t>(address + 0x154);
				if (event.set >= road_event_sets)
				{
					return false;
				}
				const auto allowed = static_cast<double>(read<std::uint64_t>(address + 0x110));
				const auto excluded = static_cast<double>(read<std::uint64_t>(address + 0x138));
				const bool special = read<std::uint64_t>(address + 0x160) != 0 || read<std::uint8_t>(address + 0x16C) != 0;
				event.share = special ? 0 : allowed > 0 ? allowed / country_count
					: excluded > 0 ? 1 - excluded / country_count : 1;
			}
			std::memcpy(result.distances, read<const float *>(list + 0x68), sizeof(result.distances));
			std::memcpy(result.probabilities, read<const float *>(list + 0x90), sizeof(result.probabilities));
			result.address = list;
			result.count = static_cast<int>(count);
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Returns whether the game still uses the same events with these values.
	inline bool has_road_events(const addresses &source, const road_event_data &data)
	{
		__try
		{
			const std::uint8_t *const list = find_road_event_list(source);
			if (!list || list != data.address || read<std::uint64_t>(list + 0x20) != static_cast<std::uint64_t>(data.count)
				|| read<std::uint64_t>(list + 0x70) != road_event_sets || read<std::uint64_t>(list + 0x98) != road_event_sets
				|| std::memcmp(read<const float *>(list + 0x68), data.distances, sizeof(data.distances)) != 0
				|| std::memcmp(read<const float *>(list + 0x90), data.probabilities, sizeof(data.probabilities)) != 0)
			{
				return false;
			}
			auto *const *const items = read<std::uint8_t *const *>(list + 0x18);
			for (int index = 0; index < data.count; ++index)
			{
				const road_event &event = data.events[index];
				if (items[index] != event.address || read<float>(event.address + 0xFC) != event.weight
					|| read<std::uint32_t>(event.address + 0x150) != event.first_minute
					|| read<std::uint32_t>(event.address + 0x154) != event.last_minute)
				{
					return false;
				}
			}
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The events must have been read or checked in the same frame.
	inline void write_road_events(const road_event_data &data)
	{
		__try
		{
			for (int index = 0; index < data.count; ++index)
			{
				const road_event &event = data.events[index];
				*reinterpret_cast<float *>(event.address + 0xFC) = event.weight;
				*reinterpret_cast<std::uint32_t *>(event.address + 0x150) = event.first_minute;
				*reinterpret_cast<std::uint32_t *>(event.address + 0x154) = event.last_minute;
			}
			std::memcpy(read<float *>(data.address + 0x68), data.distances, sizeof(data.distances));
			std::memcpy(read<float *>(data.address + 0x90), data.probabilities, sizeof(data.probabilities));
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
		}
	}

	// Finds the sound system of the game.
	inline bool find_sound_address(const HMODULE module, addresses &result)
	{
		// Sets a global parameter of the sound system.
		static constexpr int system_pattern[] = {
			0x83, 0x79, 0x20, 0x01, 0x75, any, 0x0F, 0x2E, 0x71, 0x18, 0x74, any, 0x8B, 0x41, 0x24, 0x41, 0xB1, 0x01,
			0x89, 0x44, 0x24, 0x50, 0x0F, 0x28, 0xD1, 0x8B, 0x41, 0x28, 0x48, 0x8B, 0x0D, any, any, any, any,
			0x89, 0x44, 0x24, 0x54};
		code_section section;
		const std::uint8_t *const code = find_code_section(module, section) ? find_unique(section, system_pattern) : nullptr;
		result.sound_system_pointer = code ? resolve_relative(code + 31) : nullptr;
		return code != nullptr;
	}

	// Requires the address found by find_sound_address. Returns null if the sound is not available.
	inline void *sound_system(const addresses &source)
	{
		__try
		{
			return source.sound_system_pointer ? read<void *>(source.sound_system_pointer) : nullptr;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return nullptr;
		}
	}

	// Checks where the game stores the base values for the money and the experience points of a job. The
	// functions that create the objects set every value that is used, so the patterns contain all offsets.
	// Requires the addresses found by find_addresses.
	inline bool are_rewards_supported(const HMODULE module, const addresses &source)
	{
		static constexpr int payout_pattern[] = {
			0x48, 0xC7, 0x83, 0x60, 0x01, 0x00, 0x00, any, any, any, any, 0xC7, 0x83, 0x68, 0x01, 0x00, 0x00, any, any, any, any,
			0xC7, 0x83, 0x6C, 0x01, 0x00, 0x00, any, any, any, any, 0x48, 0xC7, 0x83, 0x70, 0x01, 0x00, 0x00, any, any, any, any,
			0xC7, 0x83, 0x78, 0x01, 0x00, 0x00, any, any, any, any, 0xC7, 0x83, 0x7C, 0x01, 0x00, 0x00, any, any, any, any,
			0xC7, 0x83, 0x80, 0x01, 0x00, 0x00, any, any, any, any, 0xC7, 0x83, 0x84, 0x01, 0x00, 0x00, any, any, any, any,
			0xC7, 0x83, 0x88, 0x01, 0x00, 0x00, any, any, any, any, 0xC7, 0x83, 0x8C, 0x01, 0x00, 0x00, any, any, any, any,
			0x48, 0xC7, 0x83, 0x90, 0x01, 0x00, 0x00, any, any, any, any, 0xC7, 0x83, 0x98, 0x01, 0x00, 0x00, any, any, any, any,
			0xC7, 0x83, 0x9C, 0x01, 0x00, 0x00};
		static constexpr int experience_pattern[] = {
			0xC7, 0x83, 0xB4, 0x02, 0x00, 0x00, any, any, any, any, 0xC7, 0x83, 0xB8, 0x02, 0x00, 0x00, any, any, any, any,
			0xC7, 0x83, 0xBC, 0x02, 0x00, 0x00, any, any, any, any, 0xC7, 0x83, 0xC0, 0x02, 0x00, 0x00, any, any, any, any,
			0xC7, 0x83, 0xC4, 0x02, 0x00, 0x00, any, any, any, any, 0xC7, 0x83, 0xC8, 0x02, 0x00, 0x00, any, any, any, any,
			0xC7, 0x83, 0xCC, 0x02, 0x00, 0x00, any, any, any, any, 0xC7, 0x83, 0xD0, 0x02, 0x00, 0x00, any, any, any, any,
			0xC7, 0x83, 0xD4, 0x02, 0x00, 0x00, any, any, any, any, 0xC7, 0x83, 0xD8, 0x02, 0x00, 0x00, any, any, any, any,
			0xC7, 0x83, 0xDC, 0x02, 0x00, 0x00};
		static constexpr int bus_pattern[] = {
			0xC7, 0x81, 0x98, 0x00, 0x00, 0x00, any, any, any, any, 0xC7, 0x81, 0x9C, 0x00, 0x00, 0x00, any, any, any, any,
			0xC7, 0x81, 0xA0, 0x00, 0x00, 0x00, any, any, any, any, 0xC7, 0x81, 0xA4, 0x00, 0x00, 0x00, any, any, any, any,
			0x48, 0xC7, 0x81, 0xA8, 0x00, 0x00, 0x00, any, any, any, any, 0xC7, 0x81, 0xB0, 0x00, 0x00, 0x00, any, any, any, any,
			0x48, 0xC7, 0x81, 0xB8, 0x00, 0x00, 0x00, any, any, any, any, 0xC7, 0x81, 0xC0, 0x00, 0x00, 0x00, any, any, any, any,
			0x48, 0xC7, 0x81, 0xC8, 0x00, 0x00, 0x00, any, any, any, any, 0xC7, 0x81, 0xD0, 0x00, 0x00, 0x00, any, any, any, any,
			0xC7, 0x81, 0xD4, 0x00, 0x00, 0x00, any, any, any, any, 0xC7, 0x81, 0xD8, 0x00, 0x00, 0x00};
		// The experience points for a delivery and for a bus tour start by getting the objects from the economy.
		static constexpr int delivery_pattern[] = {
			0x48, 0x8B, 0xF1, 0x48, 0x8B, 0x9A, 0x70, 0x01, 0x00, 0x00, 0x0F, 0x29, 0x74, 0x24, 0x40,
			0x0F, 0x28, 0xF2, 0x0F, 0x29, 0x7C, 0x24, 0x30, 0x0F, 0x28, 0xFB, 0x49, 0x8B, 0x4E, 0x48};
		static constexpr int tour_pattern[] = {
			0x49, 0x8B, 0x80, 0x58, 0x1D, 0x00, 0x00, 0x44, 0x8B, 0xC6, 0xF3, 0x0F, 0x10, 0x2D, any, any, any, any,
			0x0F, 0x29, 0x74, 0x24, 0x40, 0xF3, 0x0F, 0x10, 0x35, any, any, any, any,
			0xF3, 0x0F, 0x10, 0x98, 0x98, 0x00, 0x00, 0x00};
		code_section section;
		return source.economy_pointer && find_code_section(module, section) && find_unique(section, payout_pattern)
			&& find_unique(section, experience_pattern) && find_unique(section, bus_pattern)
			&& find_unique(section, delivery_pattern) && find_unique(section, tour_pattern);
	}

	// Checks where ATS stores the base values for jobs with a car. It calculates their payout in this function.
	inline bool are_car_rewards_supported(const HMODULE module)
	{
		static constexpr int object_pattern[] = {
			0x48, 0x8B, 0x9A, 0x50, 0x1D, 0x00, 0x00, 0x33, 0xF6, 0x8B, 0x05, any, any, any, any,
			0x48, 0x8B, 0xFA, 0x48, 0x89, 0x31};
		// Selects the values of the dispatch market or of a quick job.
		static constexpr int payout_pattern[] = {
			0x45, 0x84, 0xC9, 0x74, 0x0B, 0x48, 0x8B, 0x43, 0x10, 0xF3, 0x0F, 0x10, 0x5B, 0x18, 0xEB, 0x09,
			0x48, 0x8B, 0x43, 0x20, 0xF3, 0x0F, 0x10, 0x5B, 0x28};
		code_section section;
		return find_code_section(module, section) && find_unique(section, object_pattern)
			&& find_unique(section, payout_pattern);
	}

	enum class reward_type
	{
		payout,
		experience
	};

	enum class reward_format
	{
		decimal,
		// Whole numbers with 4 and 8 bytes.
		count,
		amount
	};

	struct reward_field
	{
		// Trucks use def/economy_data.sii, buses def/bus_economy_data.sii and cars def/car_economy_data.sii.
		vehicle_class type_of_vehicle;
		std::size_t offset;
		reward_type type;
		reward_format format;
	};

	// The base values that the game uses at the end of a job.
	constexpr reward_field reward_fields[] = {
		// A fixed amount and the amount per kilometer of quick jobs, and of the salary of hired drivers.
		{vehicle_class::truck, 0x160, reward_type::payout, reward_format::amount},
		{vehicle_class::truck, 0x168, reward_type::payout, reward_format::decimal},
		// The amount per kilometer of the salary for the cargo market.
		{vehicle_class::truck, 0x16C, reward_type::payout, reward_format::decimal},
		// A fixed amount and the amounts per kilometer of the freight market and the cargo market.
		{vehicle_class::truck, 0x190, reward_type::payout, reward_format::amount},
		{vehicle_class::truck, 0x198, reward_type::payout, reward_format::decimal},
		{vehicle_class::truck, 0x19C, reward_type::payout, reward_format::decimal},
		// Points per kilometer.
		{vehicle_class::truck, 0x2B4, reward_type::experience, reward_format::decimal},
		// Points for parking, three without and three with a second trailer, and for parking to load.
		{vehicle_class::truck, 0x2C4, reward_type::experience, reward_format::count},
		{vehicle_class::truck, 0x2C8, reward_type::experience, reward_format::count},
		{vehicle_class::truck, 0x2CC, reward_type::experience, reward_format::count},
		{vehicle_class::truck, 0x2D0, reward_type::experience, reward_format::count},
		{vehicle_class::truck, 0x2D4, reward_type::experience, reward_format::count},
		{vehicle_class::truck, 0x2D8, reward_type::experience, reward_format::count},
		{vehicle_class::truck, 0x2DC, reward_type::experience, reward_format::count},
		// Points for satisfied passengers, for being on time and for being on time at every stop.
		{vehicle_class::bus, 0x98, reward_type::experience, reward_format::decimal},
		{vehicle_class::bus, 0xA0, reward_type::experience, reward_format::decimal},
		{vehicle_class::bus, 0xD8, reward_type::experience, reward_format::decimal},
		// Fixed amounts and amounts per kilometer of quick jobs, of your own bus and of tourist tours.
		{vehicle_class::bus, 0xA8, reward_type::payout, reward_format::amount},
		{vehicle_class::bus, 0xB0, reward_type::payout, reward_format::decimal},
		{vehicle_class::bus, 0xB8, reward_type::payout, reward_format::amount},
		{vehicle_class::bus, 0xC0, reward_type::payout, reward_format::decimal},
		{vehicle_class::bus, 0xC8, reward_type::payout, reward_format::amount},
		{vehicle_class::bus, 0xD0, reward_type::payout, reward_format::decimal},
		// Fixed amounts and amounts per kilometer of quick jobs and of the dispatch market. Cars earn no points.
		{vehicle_class::car, 0x10, reward_type::payout, reward_format::amount},
		{vehicle_class::car, 0x18, reward_type::payout, reward_format::decimal},
		{vehicle_class::car, 0x20, reward_type::payout, reward_format::amount},
		{vehicle_class::car, 0x28, reward_type::payout, reward_format::decimal}};
	constexpr int reward_field_count = sizeof(reward_fields) / sizeof(reward_fields[0]);

	struct reward_factors
	{
		// Indexed by reward_type and vehicle_class.
		double values[2][vehicle_class_count] = {{1, 1, 1}, {1, 1, 1}};
	};

	struct reward_values
	{
		// The objects of the game that contain the values, indexed by vehicle_class.
		std::uint8_t *objects[vehicle_class_count]{};
		// The base values without the factors.
		double originals[reward_field_count]{};
		// What the plugin has written, only valid for changed values.
		double written[reward_field_count]{};
		bool changed[reward_field_count]{};
		// The factors that were used last.
		reward_factors factors;
	};

	// The value without the factor.
	inline double reward_base(const reward_values &values, const vehicle_class type, const std::size_t offset)
	{
		for (int index = 0; index < reward_field_count; ++index)
		{
			if (reward_fields[index].type_of_vehicle == type && reward_fields[index].offset == offset)
			{
				return values.originals[index];
			}
		}
		return 0;
	}

	// Accesses memory without protection.
	inline double read_reward(const std::uint8_t *const address, const reward_format format)
	{
		return format == reward_format::decimal ? *reinterpret_cast<const float *>(address)
			: format == reward_format::count ? *reinterpret_cast<const std::uint32_t *>(address)
			: static_cast<double>(*reinterpret_cast<const std::int64_t *>(address));
	}

	inline void write_reward(std::uint8_t *const address, const reward_format format, const double value)
	{
		if (format == reward_format::decimal)
		{
			*reinterpret_cast<float *>(address) = static_cast<float>(value);
		}
		else if (format == reward_format::count)
		{
			*reinterpret_cast<std::uint32_t *>(address) = static_cast<std::uint32_t>(value + 0.5);
		}
		else
		{
			*reinterpret_cast<std::int64_t *>(address) = static_cast<std::int64_t>(value + 0.5);
		}
	}

	// Multiplies the base values by the factors, or restores them with the factor 1. Values that the game has
	// loaded again, for example those of a mod, become the new base values. Does nothing if they already have
	// the right value. Returns false if no game is loaded. The object for buses also exists without their DLC. The one
	// for cars is only used if are_car_rewards_supported has checked it.
	inline bool change_rewards(const addresses &source, const bool with_cars, const reward_factors &factors, reward_values &state)
	{
		__try
		{
			std::uint8_t *const economy = read<std::uint8_t *>(source.economy_pointer);
			std::uint8_t *const objects[vehicle_class_count] = {economy ? read<std::uint8_t *>(economy + 0x170) : nullptr,
				economy ? read<std::uint8_t *>(economy + 0x1D58) : nullptr,
				economy && with_cars ? read<std::uint8_t *>(economy + 0x1D50) : nullptr};
			for (int index = 0; index < reward_field_count; ++index)
			{
				const reward_field &field = reward_fields[index];
				const int type = static_cast<int>(field.type_of_vehicle);
				std::uint8_t *const object = objects[type];
				if (object != state.objects[type])
				{
					state.changed[index] = false;
				}
				if (!object)
				{
					continue;
				}
				std::uint8_t *const address = object + field.offset;
				const double current = read_reward(address, field.format);
				if (!state.changed[index] || current != state.written[index])
				{
					state.originals[index] = current;
					state.changed[index] = false;
				}
				const double factor = factors.values[static_cast<int>(field.type)][type];
				const double previous = state.factors.values[static_cast<int>(field.type)][type];
				if (factor == 1 ? state.changed[index] : !state.changed[index] || factor != previous)
				{
					write_reward(address, field.format, state.originals[index] * factor);
					state.written[index] = read_reward(address, field.format);
					state.changed[index] = factor != 1;
				}
			}
			std::copy(std::begin(objects), std::end(objects), state.objects);
			state.factors = factors;
			return objects[0] != nullptr;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The acceleration that the game compares with the limit of the passengers for its own display, in m/s^2. The
	// limits are 0 if there is none.
	struct passenger_force
	{
		// To the right and to the back.
		float side = 0;
		float back = 0;
		float side_limit = 0;
		float back_limit = 0;
		// One of the axes, also the vertical one, reached half of its limit.
		bool close_to_limit = false;
		// A limit was exceeded, and the game measures for how long.
		bool limit_exceeded = false;
	};

	// Checks the offsets that read_passenger_force needs in addition to the ones of are_passengers_supported.
	inline bool is_passenger_force_supported(const HMODULE module)
	{
		// Returns the average if there are enough samples.
		static constexpr int average_pattern[] = {
			0x49, 0x8B, 0x41, 0x28, 0x49, 0x3B, 0xC8, 0xC6, 0x42, 0x04, 0x00, 0x49, 0x0F, 0x42, 0xC8, 0x48, 0x3B, 0xC1,
			0x73, 0x07, 0xC6, 0x02, 0x00, 0x48, 0x8B, 0xC2, 0xC3, 0x41, 0x8B, 0x41, 0x50, 0xF2, 0x41, 0x0F, 0x10, 0x41, 0x48};
		// Compares it with half of the lowest limits.
		static constexpr int close_pattern[] = {
			0xF3, 0x41, 0x0F, 0x10, 0x4C, 0x82, 0x78, 0x0F, 0x2E, 0xCA, 0x74, any, 0xF3, 0x0F, 0x10, 0x44, 0x84, 0x24,
			0xF3, 0x0F, 0x59, 0xCC, 0x0F, 0x54, 0xC3, 0x0F, 0x2F, 0xC1};
		code_section section;
		return find_code_section(module, section) && find_unique(section, average_pattern) && find_unique(section, close_pattern);
	}

	// Returns false without a tour of a bus.
	inline bool read_passenger_force(const addresses &source, passenger_force &result)
	{
		__try
		{
			const std::uint8_t *const economy = read<const std::uint8_t *>(source.economy_pointer);
			const std::uint8_t *const owner = economy ? read<const std::uint8_t *>(economy + 0x18) : nullptr;
			const std::uint8_t *const tour = owner ? read<const std::uint8_t *>(owner + 0x30) : nullptr;
			const std::uint8_t *const watch = tour ? read<const std::uint8_t *>(tour + 0x150) : nullptr;
			// The average of one second.
			constexpr std::uint64_t needed_samples = 60;
			if (!watch || read<const std::uint8_t *>(watch + 8) != read<const std::uint8_t *>(economy + 0x1D58)
				|| read<std::uint64_t>(watch + 0x28) < needed_samples)
			{
				return false;
			}
			float forces[3];
			float limits[3];
			result = passenger_force();
			for (int axis = 0; axis < 3; ++axis)
			{
				forces[axis] = read<float>(watch + 0x48 + axis * 4);
				const float limit = read<float>(watch + 0x78 + axis * 4);
				if (!std::isfinite(forces[axis]) || !std::isfinite(limit))
				{
					return false;
				}
				// The game uses the largest number if there is no limit.
				limits[axis] = limit > 0 && limit < 1e30f ? limit : 0;
				result.close_to_limit = result.close_to_limit
					|| (limits[axis] > 0 && std::abs(forces[axis]) >= limits[axis] / 2);
			}
			result.side = forces[0];
			result.back = forces[2];
			result.side_limit = limits[0];
			result.back_limit = limits[2];
			result.limit_exceeded = read<std::int64_t>(watch + 0x98) > 0;
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// What the game adds to the driving time of a bus when it calculates the delay, in minutes.
	struct bus_schedule
	{
		// The part of the planned time that is not needed for driving, and has not been used up yet.
		int reserve = 0;
		// The bus does not leave its stop earlier. In minutes of the game, or 0.
		std::uint32_t departure = 0;
		// To the next stop, in meters and in seconds of the game. Not greater than 0 without a route.
		float distance = 0;
		float driving_time = 0;
	};

	// Checks the offsets of the function that calculates the delay, and of the display of the route.
	inline bool is_bus_schedule_supported(const HMODULE module)
	{
		// The bus does not leave earlier than planned.
		static constexpr int departure_pattern[] = {
			0x8B, 0x98, 0x9C, 0x01, 0x00, 0x00, 0x74, any, 0x8B, 0x41, 0x58, 0xFF, 0xC0, 0x48, 0x3B, 0x41, 0x40, 0x75, any,
			0xE8, any, any, any, any, 0x83, 0x78, 0x54, 0xFF, 0x75, any, 0x8B, 0x87, 0x64, 0x01, 0x00, 0x00,
			0x3B, 0xD8, 0x0F, 0x42, 0xD8};
		static constexpr int reserve_pattern[] = {
			0x44, 0x8B, 0x40, 0x38, 0xEB, 0x03, 0x45, 0x33, 0xC0, 0x49, 0x8B, 0xC9, 0xE8, any, any, any, any, 0x45, 0x2B, 0x41, 0x60};
		static constexpr int progress_pattern[] = {
			0x8B, 0x50, 0x28, 0x85, 0xD2, 0x75, any, 0xF3, 0x0F, 0x10, 0x0D, any, any, any, any, 0x0F, 0x28, 0xC1, 0xEB, any,
			0x8B, 0x48, 0x50, 0x0F, 0x57, 0xC9, 0x0F, 0x57, 0xC0};
		static constexpr int stage_pattern[] = {
			0x8B, 0x51, 0x58, 0x48, 0x83, 0xC1, 0x30, 0x48, 0x3B, 0x51, 0x10, 0x73, 0x0D, 0x48, 0x8B, 0x41, 0x08,
			0x48, 0x8B, 0x04, 0xD0};
		// There is no delay without a route.
		static constexpr int driving_time_pattern[] = {
			0x0F, 0x2F, 0xBD, 0xB8, 0x43, 0x00, 0x00, 0x76, any, 0xC6, 0x02, 0x00, 0x48, 0x8B, 0xC2, 0xC6, 0x42, 0x04, 0x00,
			0x0F, 0x28, 0x7C, 0x24, 0x20, 0x48, 0x83, 0xC4, 0x30, 0x5F, 0x5E, 0x5D, 0xC3};
		static constexpr int next_stop_pattern[] = {
			0x45, 0x84, 0xF6, 0x75, any, 0xF2, 0x0F, 0x10, 0x83, 0xB4, 0x43, 0x00, 0x00, 0x48, 0x8D, 0x44, 0x24, 0x48,
			0xF2, 0x0F, 0x11, 0x44, 0x24, 0x48, 0xEB, any};
		code_section section;
		return find_code_section(module, section) && find_unique(section, departure_pattern)
			&& find_unique(section, driving_time_pattern) && find_unique(section, next_stop_pattern)
			&& find_unique(section, reserve_pattern) && find_unique(section, progress_pattern) && find_unique(section, stage_pattern);
	}

	// Returns false without a tour. Requires the offsets of are_passengers_supported.
	inline bool read_bus_schedule(const addresses &source, const bool gradual, bus_schedule &result)
	{
		__try
		{
			const std::uint8_t *const economy = read<const std::uint8_t *>(source.economy_pointer);
			const std::uint8_t *const owner = economy ? read<const std::uint8_t *>(economy + 0x18) : nullptr;
			const std::uint8_t *const tour = owner ? read<const std::uint8_t *>(owner + 0x30) : nullptr;
			if (!tour)
			{
				return false;
			}
			const std::uint8_t *const *const stages = read<const std::uint8_t *const *>(tour + 0x38);
			const std::uint64_t count = read<std::uint64_t>(tour + 0x40);
			const std::uint32_t current = read<std::uint32_t>(tour + 0x58);
			const std::uint8_t *const stage = stages && current < count ? stages[current] : nullptr;
			if (!stage)
			{
				return false;
			}
			result = bus_schedule();
			const std::uint8_t *const game = read<const std::uint8_t *>(source.game_pointer);
			result.distance = read<float>(game + 0x43B4);
			result.driving_time = read<float>(game + 0x43B8);
			const bool arrived_at_last = current + 1 == count && read<std::int32_t>(stage + 0x54) != -1;
			if (tour[0x158] != 0 && !arrived_at_last)
			{
				result.departure = read<std::uint32_t>(tour + 0x164);
			}
			const std::uint32_t steps = read<std::uint32_t>(stage + 0x28);
			if (gradual && steps > 0)
			{
				const float progress = (std::min)(static_cast<float>(read<std::uint32_t>(stage + 0x50)) / steps, 1.0f);
				const std::int32_t reserve = read<std::int32_t>(stage + 0x34) - read<std::int32_t>(stage + 0x60);
				result.reserve = static_cast<int>(std::floor(reserve * (1 - progress) + 0.5f));
			}
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// Checks where the game stores how passengers of a bus react, and what it remembers about them during a
	// tour. Requires the addresses found by find_addresses.
	inline bool are_passengers_supported(const HMODULE module, const addresses &source)
	{
		// The function that watches the tour compares the acceleration with the lowest limits, measures it
		// for a while, and compares the speed.
		static constexpr int lowest_limits_pattern[] = {
			0x0F, 0x2F, 0x41, 0x78, 0x0F, 0x28, 0xC2, 0x0F, 0x54, 0xC6, 0x0F, 0x97, 0xC1, 0x0F, 0x2F, 0x47, 0x7C, 0x0F, 0x97, 0xC0,
			0x0A, 0xC1, 0x0F, 0x2F, 0x8F, 0x80, 0x00, 0x00, 0x00};
		static constexpr int measuring_pattern[] = {
			0x48, 0x29, 0x9F, 0x98, 0x00, 0x00, 0x00, 0x48, 0x83, 0xBF, 0x98, 0x00, 0x00, 0x00, 0x00};
		static constexpr int speed_pattern[] = {
			0x48, 0x89, 0xB7, 0xA0, 0x00, 0x00, 0x00, 0x33, 0xF6, 0xF3, 0x0F, 0x10, 0x8A, 0xA0, 0x01, 0x00, 0x00, 0x0F, 0x2F, 0xCF};
		static constexpr int speed_penalty_pattern[] = {
			0x48, 0x89, 0x74, 0x24, 0x28, 0x48, 0x81, 0xC2, 0xA8, 0x01, 0x00, 0x00};
		static constexpr int speed_time_pattern[] = {
			0x48, 0x8B, 0x47, 0x08, 0x8B, 0x88, 0xA4, 0x01, 0x00, 0x00, 0x48, 0x69, 0xC1, 0x40, 0x42, 0x0F, 0x00,
			0x48, 0x89, 0x87, 0xA8, 0x00, 0x00, 0x00, 0x48, 0x89, 0x87, 0xB0, 0x00, 0x00, 0x00};
		// The function that is called after measuring uses the three lists for the acceleration.
		static constexpr int limits_pattern[] = {
			0x4D, 0x8B, 0x5F, 0x08, 0x48, 0x89, 0xAC, 0x24, 0x88, 0x00, 0x00, 0x00, 0x49, 0x8B, 0x83, 0x28, 0x01, 0x00, 0x00,
			0x4C, 0x8D, 0x0C, 0x40, 0x49, 0x8B, 0x83, 0x20, 0x01, 0x00, 0x00};
		static constexpr int probabilities_pattern[] = {
			0x49, 0x8D, 0x8B, 0x68, 0x01, 0x00, 0x00, 0x48, 0x3B, 0x79, 0x10};
		static constexpr int penalties_pattern[] = {
			0x49, 0x8B, 0x4F, 0x08, 0x48, 0x81, 0xC1, 0x40, 0x01, 0x00, 0x00, 0x48, 0x3B, 0x79, 0x10};
		static constexpr int failure_pattern[] = {
			0x48, 0x8B, 0x88, 0x58, 0x1D, 0x00, 0x00, 0xF3, 0x0F, 0x10, 0x91, 0x94, 0x01, 0x00, 0x00};
		static constexpr int delay_pattern[] = {
			0xF7, 0xB1, 0x50, 0x02, 0x00, 0x00, 0xF3, 0x48, 0x0F, 0x2A, 0xC8, 0x0F, 0x28, 0xC1, 0xF3, 0x0F, 0x59, 0x89,
			0x58, 0x02, 0x00, 0x00, 0xF3, 0x0F, 0x59, 0x81, 0x54, 0x02, 0x00, 0x00};
		// The function for an offence gets the tour from the economy.
		static constexpr int tour_pattern[] = {
			0x48, 0x8B, 0x43, 0x18, 0x33, 0xDB, 0x48, 0x8B, 0x48, 0x30, 0x48, 0x85, 0xC9, 0x74, any,
			0x48, 0x8B, 0x89, 0x50, 0x01, 0x00, 0x00, 0x48, 0x39, 0x59, 0x70};
		static constexpr int offence_pattern[] = {
			0x48, 0x81, 0xC2, 0x5C, 0x02, 0x00, 0x00, 0x48, 0x89, 0x44, 0x24, 0x40};
		// The function that watches the tour also uses the lists for collisions and for new damage.
		static constexpr int collision_limits_pattern[] = {
			0x48, 0x8B, 0x57, 0x08, 0x48, 0x8B, 0x82, 0x08, 0x02, 0x00, 0x00, 0x4C, 0x8D, 0x8A, 0x00, 0x02, 0x00, 0x00,
			0x4C, 0x8B, 0x82, 0x10, 0x02, 0x00, 0x00};
		static constexpr int collision_penalties_pattern[] = {
			0x48, 0x8B, 0x4F, 0x08, 0x48, 0x81, 0xC1, 0x28, 0x02, 0x00, 0x00, 0x48, 0x3B, 0x41, 0x10};
		static constexpr int damage_limits_pattern[] = {
			0x48, 0x8B, 0x82, 0xB8, 0x01, 0x00, 0x00, 0x4C, 0x8D, 0x8A, 0xB0, 0x01, 0x00, 0x00,
			0x4C, 0x8B, 0x82, 0xC0, 0x01, 0x00, 0x00, 0x49, 0xFF, 0xC8};
		static constexpr int damage_penalties_pattern[] = {
			0x48, 0x8B, 0x4F, 0x08, 0x48, 0x81, 0xC1, 0xD8, 0x01, 0x00, 0x00, 0x48, 0x3B, 0x41, 0x10};
		code_section section;
		return source.economy_pointer && find_code_section(module, section) && find_unique(section, lowest_limits_pattern)
			&& find_unique(section, collision_limits_pattern) && find_unique(section, collision_penalties_pattern)
			&& find_unique(section, damage_limits_pattern) && find_unique(section, damage_penalties_pattern)
			&& find_unique(section, measuring_pattern) && find_unique(section, speed_pattern)
			&& find_unique(section, speed_penalty_pattern) && find_unique(section, speed_time_pattern)
			&& find_unique(section, limits_pattern) && find_unique(section, probabilities_pattern)
			&& find_unique(section, penalties_pattern) && find_unique(section, failure_pattern)
			&& find_unique(section, delay_pattern) && find_unique(section, tour_pattern) && find_unique(section, offence_pattern);
	}

	// What the passengers react to, in the order of the settings.
	enum class passenger_reaction
	{
		acceleration,
		delay,
		speed,
		offence,
		collision
	};
	constexpr int passenger_reaction_count = 5;

	enum class passenger_format
	{
		// The smallest acceleration, collision or damage that counts. The game ignores negative accelerations.
		limit,
		// An acceleration that ends the tour.
		failure,
		// A share of the satisfaction that is lost.
		penalty,
		probability,
		// The speed in km/h that counts, ignored if negative, and how many seconds it has to last.
		speed,
		seconds,
		// The minutes until a delay counts, ignored if 0.
		minutes
	};

	struct passenger_field
	{
		std::size_t offset;
		// How many values follow each other, for lists in each entry.
		int count;
		bool list;
		passenger_reaction reaction;
		passenger_format format;
	};

	// The lists have a pointer at 8 and the number of entries at 0x10.
	constexpr passenger_field passenger_fields[] = {
		{0x118, 3, true, passenger_reaction::acceleration, passenger_format::limit},
		{0x140, 2, true, passenger_reaction::acceleration, passenger_format::penalty},
		{0x168, 1, true, passenger_reaction::acceleration, passenger_format::probability},
		{0x194, 3, false, passenger_reaction::acceleration, passenger_format::failure},
		{0x250, 1, false, passenger_reaction::delay, passenger_format::minutes},
		{0x254, 2, false, passenger_reaction::delay, passenger_format::penalty},
		{0x1A0, 1, false, passenger_reaction::speed, passenger_format::speed},
		{0x1A4, 1, false, passenger_reaction::speed, passenger_format::seconds},
		{0x1A8, 2, false, passenger_reaction::speed, passenger_format::penalty},
		{0x25C, 2, false, passenger_reaction::offence, passenger_format::penalty},
		// Collisions in km/h, and the damage of the bus that they cause, from 0 to 1.
		{0x200, 1, true, passenger_reaction::collision, passenger_format::limit},
		{0x228, 2, true, passenger_reaction::collision, passenger_format::penalty},
		{0x1B0, 1, true, passenger_reaction::collision, passenger_format::limit},
		{0x1D8, 2, true, passenger_reaction::collision, passenger_format::penalty}};
	constexpr int passenger_field_count = sizeof(passenger_fields) / sizeof(passenger_fields[0]);
	constexpr int passenger_list_limit = 8;
	constexpr int passenger_value_limit = 3 * passenger_list_limit;

	struct passenger_values
	{
		std::uint8_t *object = nullptr;
		bool available[passenger_reaction_count]{};
		// 1 is the reaction of the game or a mod, 0 none, and 2 twice as sensitive.
		double sensitivities[passenger_reaction_count] = {1, 1, 1, 1, 1};
		// Indexed by the field and then by the number of the value.
		int counts[passenger_field_count]{};
		double originals[passenger_field_count][passenger_value_limit]{};
		// What the plugin has written, only valid for changed values.
		double written[passenger_field_count][passenger_value_limit]{};
		bool changed[passenger_field_count][passenger_value_limit]{};
	};

	constexpr double unlimited_acceleration = 1e30;

	inline bool is_whole(const passenger_format format)
	{
		return format == passenger_format::seconds || format == passenger_format::minutes;
	}

	// The value for a sensitivity. Half the sensitivity needs twice the acceleration, delay or time, and costs
	// half the satisfaction. The speed only changes by 15 %, otherwise normal driving would already count.
	inline double passenger_value(const passenger_format format, const double original, const double sensitivity)
	{
		constexpr double never = 1e6;
		// Mods can use such numbers for limits that are never reached.
		if (sensitivity == 1 || original < 0 || original >= unlimited_acceleration)
		{
			return original;
		}
		switch (format)
		{
		case passenger_format::failure:
			// A higher sensitivity must not end the tour earlier.
			if (sensitivity > 1)
			{
				return original;
			}
			// Falls through.
		case passenger_format::limit:
			return sensitivity > 0 ? original / sensitivity : original * never;
		case passenger_format::penalty:
			return original * sensitivity;
		case passenger_format::probability:
			return (std::min)(original * sensitivity, (std::max)(original, 1.0));
		case passenger_format::speed:
			return sensitivity > 0 ? original * std::pow(sensitivity, std::log2(130.0 / 150.0)) : -1;
		case passenger_format::seconds:
			return sensitivity > 0 && original > 0 ? (std::max)(std::floor(original / sensitivity + 0.5), 1.0) : original;
		default:
			return original == 0 ? 0 : sensitivity > 0 ? (std::max)(std::floor(original / sensitivity + 0.5), 1.0) : never;
		}
	}

	// Accesses memory without protection. The game copies the lowest limits when a tour starts. If they were lower
	// than all limits, it would stop with an error after measuring, so they change together with the limits, and
	// a measurement that has already started is discarded.
	inline void scale_lowest_limits(const std::uint8_t *const economy, const std::uint8_t *const passengers, const double factor)
	{
		const std::uint8_t *const owner = read<const std::uint8_t *>(economy + 0x18);
		const std::uint8_t *const tour = owner ? read<const std::uint8_t *>(owner + 0x30) : nullptr;
		std::uint8_t *const watch = tour ? read<std::uint8_t *>(tour + 0x150) : nullptr;
		if (!watch || read<const std::uint8_t *>(watch + 8) != passengers)
		{
			return;
		}
		// Slightly more, so that rounding never makes them lower than the limits.
		constexpr double margin = 1 + 1e-6;
		// The game uses the largest number if there is no limit.
		for (const std::size_t offset : {0x78, 0x7C, 0x80})
		{
			float &lowest = *reinterpret_cast<float *>(watch + offset);
			if (lowest < unlimited_acceleration)
			{
				lowest = static_cast<float>(lowest * factor * margin);
			}
		}
		*reinterpret_cast<std::int64_t *>(watch + 0x98) = 0;
	}

	// Accesses memory without protection. Returns the first of the values, or a null pointer.
	inline std::uint8_t *find_passenger_values(std::uint8_t *const object, const passenger_field &field, int &count)
	{
		if (!field.list)
		{
			count = field.count;
			return object + field.offset;
		}
		std::uint8_t *const entries = read<std::uint8_t *>(object + field.offset + 8);
		const std::uint64_t length = read<std::uint64_t>(object + field.offset + 0x10);
		if (!entries || length == 0 || length > passenger_list_limit)
		{
			count = 0;
			return nullptr;
		}
		count = static_cast<int>(length) * field.count;
		return entries;
	}

	// Changes how sensitive the passengers are, or restores the values with the sensitivity 1. Values that the game
	// has loaded again, for example those of a mod, become the new original ones. Does nothing if they already
	// have the right value. Returns false if no game is loaded. The values also exist without the DLC for buses.
	inline bool change_passengers(const addresses &source, const double (&sensitivities)[passenger_reaction_count],
		passenger_values &state)
	{
		__try
		{
			std::uint8_t *const economy = read<std::uint8_t *>(source.economy_pointer);
			std::uint8_t *const object = economy ? read<std::uint8_t *>(economy + 0x1D58) : nullptr;
			if (object != state.object)
			{
				state = passenger_values();
			}
			if (!object)
			{
				return false;
			}
			state.object = object;
			std::uint8_t *values[passenger_field_count];
			for (bool &available : state.available)
			{
				available = true;
			}
			for (int index = 0; index < passenger_field_count; ++index)
			{
				int count = 0;
				values[index] = find_passenger_values(object, passenger_fields[index], count);
				if (!values[index])
				{
					state.available[static_cast<int>(passenger_fields[index].reaction)] = false;
				}
				if (count != state.counts[index])
				{
					for (bool &changed : state.changed[index])
					{
						changed = false;
					}
					state.counts[index] = count;
				}
			}
			double limit_factor = 1;
			for (int index = 0; index < passenger_field_count; ++index)
			{
				const passenger_field &field = passenger_fields[index];
				const int reaction = static_cast<int>(field.reaction);
				if (!state.available[reaction])
				{
					continue;
				}
				const double sensitivity = sensitivities[reaction];
				const reward_format format = is_whole(field.format) ? reward_format::count : reward_format::decimal;
				for (int number = 0; number < state.counts[index]; ++number)
				{
					std::uint8_t *const address = values[index] + number * 4;
					const double current = read_reward(address, format);
					double &original = state.originals[index][number];
					bool &changed = state.changed[index][number];
					if (!changed || current != state.written[index][number])
					{
						original = current;
						changed = false;
					}
					if (sensitivity == 1 ? !changed : changed && sensitivity == state.sensitivities[reaction])
					{
						continue;
					}
					write_reward(address, format, passenger_value(field.format, original, sensitivity));
					const double written = read_reward(address, format);
					state.written[index][number] = written;
					changed = sensitivity != 1;
					if (field.reaction == passenger_reaction::acceleration && field.format == passenger_format::limit && current > 0
						&& current < unlimited_acceleration)
					{
						limit_factor = written / current;
					}
				}
			}
			for (int reaction = 0; reaction < passenger_reaction_count; ++reaction)
			{
				state.sensitivities[reaction] = sensitivities[reaction];
			}
			if (limit_factor != 1)
			{
				scale_lowest_limits(economy, object, limit_factor);
			}
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// --- Jobs ---------------------------------------------------------------

	// Finds the functions with which the game itself creates the jobs of its companies: the quick jobs, which are
	// the same as the ones of the freight market. The patterns contain the offsets that are used below. Requires the
	// addresses found by find_addresses.
	inline bool find_job_addresses(const HMODULE module, addresses &result)
	{
		// A company creates a new job for one of its places.
		static constexpr int generate_pattern[] = {
			0x48, 0x8B, 0x81, 0x88, 0x00, 0x00, 0x00, 0x48, 0x83, 0xF8, 0x01, 0x76, any, 0x48, 0x8B, 0x89, 0x80, 0x00,
			0x00, 0x00, 0x48, 0x8D, 0x14, 0xC1, 0x48, 0x3B, 0xCA, 0x74, any, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00,
			0x00, 0x48, 0x8B, 0x01, 0x48, 0x83, 0x78, 0x58, 0x00, 0x75, any, 0x48, 0x83, 0xC1, 0x08, 0x48, 0x3B, 0xCA,
			0x75, any, 0xB0, 0x01, 0xEB, any, 0x32, 0xC0, 0x45, 0x8B, 0xC9, 0x49, 0x8B, 0xD3, 0x49, 0x8B, 0xCA, 0x88,
			0x44, 0x24, 0x20, 0xE8, any, any, any, any};
		static constexpr int slot_pattern[] = {
			0x4C, 0x3B, 0x89, 0x88, 0x00, 0x00, 0x00, 0x0F, 0x83, any, any, any, any, 0x48, 0x8B, 0x81, 0x80, 0x00,
			0x00, 0x00, 0x45, 0x33, 0xED, 0x48, 0x89, 0x9C, 0x24, 0xC0, 0x02, 0x00, 0x00, 0x48, 0x8D, 0x0D, any, any,
			any, any, 0x48, 0x89, 0xBC, 0x24, 0x80, 0x02, 0x00, 0x00, 0x4C, 0x89, 0xA4, 0x24, 0x78, 0x02, 0x00, 0x00,
			0x4E, 0x8D, 0x24, 0xC8, 0x4C, 0x89, 0xB4, 0x24, 0x70, 0x02, 0x00, 0x00, 0x49, 0x8B, 0x04, 0x24, 0x4C, 0x89,
			0x65, 0x90, 0x4C, 0x89, 0xA8, 0xB0, 0x00, 0x00, 0x00, 0x49, 0x8B, 0x04, 0x24, 0x4C, 0x8B, 0xB0, 0x98, 0x00,
			0x00, 0x00, 0x48, 0x8B, 0x82, 0x70, 0x01, 0x00, 0x00, 0x8B, 0x98, 0x24, 0x01, 0x00, 0x00, 0x8B, 0xB8, 0x20,
			0x01, 0x00, 0x00};
		static constexpr int outgoing_pattern[] = {
			0x49, 0x8B, 0x47, 0x68, 0x4C, 0x39, 0xA8, 0xA8, 0x00, 0x00, 0x00, 0x0F, 0x84, any, any, any, any};
		static constexpr int cargos_pattern[] = {
			0x48, 0xB8, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x48, 0x89, 0x4D, 0xE8, 0xF0, 0x48, 0x0F, 0xC1,
			0x41, 0x58, 0xF3, 0x0F, 0x10, 0x1D, any, any, any, any, 0x48, 0x8D, 0x0D, any, any, any, any, 0x4C,
			0x8B, 0x87, 0xB8, 0x07, 0x00, 0x00, 0x48, 0x8D, 0x55, 0xC8, 0x48, 0x89, 0x4D, 0xC8, 0x49, 0x8B, 0xCF, 0x48,
			0x89, 0x7C, 0x24, 0x20, 0xE8, any, any, any, any};
		static constexpr int skill_pattern[] = {
			0x0F, 0x2F, 0x7B, 0x68, 0x0F, 0x83, any, any, any, any, 0x48, 0x8B, 0xD3, 0x49, 0x8B, 0xCF, 0xE8, any,
			any, any, any, 0x84, 0xC0, 0x0F, 0x84, any, any, any, any, 0x48, 0x8B, 0xBB, 0xD8, 0x00, 0x00, 0x00,
			0x48, 0x8B, 0x83, 0xE0, 0x00, 0x00, 0x00, 0x48, 0xC1, 0xE0, 0x04, 0x48, 0x03, 0xC7};
		static constexpr int distance_pattern[] = {
			0x49, 0xC7, 0xC6, 0xFF, 0xFF, 0xFF, 0xFF, 0xE8, any, any, any, any, 0x4C, 0x8B, 0x94, 0x24, 0x90, 0x00,
			0x00, 0x00, 0x44, 0x0F, 0x28, 0xC0, 0x49, 0x8B, 0x7A, 0x20, 0x4D, 0x8B, 0x7A, 0x28, 0x49, 0xC1, 0xE7, 0x04,
			0x4C, 0x03, 0xFF};
		static constexpr int target_pattern[] = {
			0x48, 0x83, 0x7B, 0x10, 0x00, 0x0F, 0x84, any, any, any, any, 0x48, 0x8B, 0x43, 0x68, 0x48, 0x85, 0xC0,
			0x74, any, 0x8B, 0x40, 0x08, 0xC1, 0xE8, 0x1F, 0x84, 0xC0, 0x74, any, 0x32, 0xC0, 0xEB, any, 0xB0, 0x01,
			0x84, 0xC0, 0x0F, 0x85, any, any, any, any, 0x0F, 0xB7, 0x47, 0x08, 0xF3, 0x0F, 0x10, 0x4D, 0x60, 0x0F,
			0x2F, 0xCE, 0x66, 0x0F, 0x6E, 0xC0, 0x0F, 0x5B, 0xC0, 0x76, any, 0x0F, 0x2F, 0xC1, 0x0F, 0x82, any, any,
			any, any};
		static constexpr int accepted_pattern[] = {
			0x48, 0x8B, 0x43, 0x68, 0x48, 0x8B, 0x90, 0xC8, 0x00, 0x00, 0x00, 0x48, 0x8B, 0x88, 0xD0, 0x00, 0x00, 0x00,
			0x4C, 0x8D, 0x04, 0xCA, 0x49, 0x3B, 0xD0, 0x74, any, 0x48, 0x39, 0x2A, 0x74, any};
		static constexpr int offer_pattern[] = {
			0x0F, 0xB7, 0x4C, 0x24, 0x48, 0x66, 0x89, 0x48, 0x50, 0xB9, 0xFF, 0xFF, 0x00, 0x00, 0x0F, 0xB7, 0x44, 0x24,
			0x4A, 0x66, 0x3B, 0xC1, 0x75, any, 0x48, 0x8B, 0x06, 0x66, 0x44, 0x89, 0x68, 0x52};
		static constexpr int city_pattern[] = {
			0x49, 0x8B, 0xCF, 0xE8, any, any, any, any, 0x48, 0x8B, 0xCF, 0x48, 0x8B, 0xD8, 0xE8, any, any, any,
			any, 0x48, 0x8B, 0x8B, 0x60, 0x01, 0x00, 0x00, 0x48, 0x8B, 0x1E, 0x48, 0x89, 0x8D, 0x90, 0x00, 0x00, 0x00,
			0x48, 0x8D, 0x4D, 0x60, 0x48, 0x8B, 0x80, 0x60, 0x01, 0x00, 0x00, 0x48, 0x89, 0x85, 0x98, 0x00, 0x00, 0x00};
		// Every place has an event at which its job is replaced.
		static constexpr int due_pattern[] = {
			0x48, 0x8B, 0x0E, 0x44, 0x8B, 0x41, 0x48, 0x4D, 0x8B, 0xCF, 0x48, 0x8B, 0x8F, 0x68, 0x01, 0x00, 0x00, 0x48,
			0x8B, 0xD7, 0x44, 0x89, 0x74, 0x24, 0x20, 0xE8, any, any, any, any};
		static constexpr int remove_pattern[] = {
			0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x41,
			0x48, 0x48, 0x8D, 0x59, 0x48, 0x48, 0x8B, 0xF2, 0x48, 0x8B, 0xE9, 0x48, 0x3B, 0xD8, 0x74, any, 0x48, 0x89,
			0x7C, 0x24, 0x30, 0x66, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00, 0x4C, 0x8B, 0x40, 0x10, 0x49, 0x39,
			0x70, 0x18, 0x75, any, 0x48, 0xFF, 0x4D, 0x40};
		static constexpr int queue_pattern[] = {
			0x8B, 0x57, 0x10, 0x44, 0x89, 0x4F, 0x20, 0x3B, 0x96, 0xA8, 0x00, 0x00, 0x00, 0x75, any, 0x48, 0x8B, 0x4F,
			0x18, 0x44, 0x8B, 0xC2, 0x49, 0x8B, 0xD6, 0x48, 0x8B, 0x01, 0xFF, 0x50, 0x60, 0x48, 0x8B, 0x07, 0x48, 0x8B,
			0xCF};
		static constexpr int companies_pattern[] = {
			0x48, 0x8B, 0x71, 0x28, 0x48, 0x8B, 0xF9, 0x48, 0x8B, 0x41, 0x30, 0x48, 0x8D, 0x2C, 0xC6, 0x48, 0x3B, 0xF5,
			0x74, any, 0x66, 0x0F, 0x1F, 0x44, 0x00, 0x00, 0x48, 0x8B, 0x1E, 0x48, 0x8B, 0xD7, 0x48, 0x8B, 0xCB, 0xE8,
			any, any, any, any, 0x48, 0x8B, 0xD7, 0x48, 0x8B, 0xCB, 0xE8, any, any, any, any, 0x48, 0x83, 0xC6,
			0x08, 0x48, 0x3B, 0xF5, 0x75, any, 0x48, 0x8B, 0xB7, 0x68, 0x1D, 0x00, 0x00, 0x48, 0x8B, 0x87, 0x70, 0x1D,
			0x00, 0x00};
		// The list of the jobs does not show companies that were not discovered.
		static constexpr int discovered_pattern[] = {
			0x49, 0x8B, 0x37, 0x83, 0x7E, 0x70, 0x02, 0x0F, 0x84, any, any, any, any, 0x38, 0x86, 0xF8, 0x00, 0x00,
			0x00, 0x75, any, 0x48, 0x85, 0xDB};
		static constexpr int clock_pattern[] = {
			0x48, 0x8B, 0x41, 0x48, 0x45, 0x32, 0xD2, 0x4C, 0x8B, 0x41, 0x50, 0x48, 0x8B, 0xEA, 0x8B, 0xBA, 0x9C, 0x01,
			0x00, 0x00, 0x48, 0x8B, 0xD9, 0x4E, 0x8D, 0x0C, 0x80, 0x49, 0x3B, 0xC1, 0x74, any, 0x3B, 0x38, 0x72, any,
			0x48, 0x8B, 0xD0};
		// Items of the map return their position with a virtual function.
		static constexpr int position_pattern[] = {
			0x48, 0x8B, 0x3C, 0xC7, 0x48, 0x8B, 0x4F, 0x10, 0x48, 0x85, 0xC9, 0x75, any, 0x8B, 0x44, 0x24, 0x4C, 0x88,
			0x4C, 0x24, 0x44, 0xEB, any, 0x48, 0x8B, 0x01, 0x33, 0xD2, 0xFF, 0x50, 0x70, 0xF2, 0x0F, 0x10, 0x00, 0x8B,
			0x40, 0x08, 0xF2, 0x0F, 0x11, 0x44, 0x24, 0x44};
		code_section section;
		if (!result.economy_pointer || !find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const generate = find_unique(section, generate_pattern);
		const std::uint8_t *const skill = find_unique(section, skill_pattern);
		const std::uint8_t *const distance = find_unique(section, distance_pattern);
		const std::uint8_t *const city = find_unique(section, city_pattern);
		const std::uint8_t *const due = find_unique(section, due_pattern);
		const std::uint8_t *const remove = find_unique(section, remove_pattern);
		if (!generate || !skill || !distance || !city || !due || !remove || !find_unique(section, slot_pattern)
			|| !find_unique(section, outgoing_pattern) || !find_unique(section, cargos_pattern)
			|| !find_unique(section, target_pattern) || !find_unique(section, accepted_pattern)
			|| !find_unique(section, offer_pattern) || !find_unique(section, queue_pattern)
			|| !find_unique(section, companies_pattern) || !find_unique(section, discovered_pattern)
			|| !find_unique(section, clock_pattern))
		{
			return false;
		}
		result.generate_job = resolve_relative(generate + 76);
		result.is_cargo_allowed = resolve_relative(skill + 17);
		result.longest_distance = resolve_relative(distance + 8);
		result.find_city = resolve_relative(city + 4);
		result.add_event = resolve_relative(due + 26);
		result.remove_events = remove;
		// The jobs of companies can also be created without it.
		result.item_positions = find_unique(section, position_pattern) != nullptr;
		return true;
	}

	// Finds the function that calculates the jobs of the cargo market, which are for the player's own trailers.
	// Requires the addresses found by find_job_addresses.
	inline bool find_cargo_market_address(const HMODULE module, addresses &result)
	{
		// Replaces the numbers that have expired and calculates the jobs again.
		static constexpr int expire_pattern[] = {
			0x48, 0x8B, 0xD5, 0x48, 0x8B, 0xCB, 0xE8, any, any, any, any, 0x48, 0x8B, 0xD5, 0x48, 0x8B, 0xCB, 0xE8,
			any, any, any, any};
		static constexpr int seed_pattern[] = {
			0x49, 0x3B, 0x56, 0x50, 0x49, 0x8D, 0x4E, 0x40, 0x0F, 0x83, any, any, any, any, 0x48, 0x8B, 0x41, 0x08,
			0x48, 0x8D, 0x8D, 0xA0, 0x01, 0x00, 0x00, 0x8B, 0x04, 0x90, 0x8B, 0xD0, 0x89, 0x85, 0xB8, 0x15, 0x00, 0x00,
			0xE8, any, any, any, any};
		static constexpr int owner_pattern[] = {
			0x48, 0x8B, 0x5F, 0x18, 0x48, 0x83, 0xBB, 0x80, 0x00, 0x00, 0x00, 0x00, 0x0F, 0x86, any, any, any, any,
			0x48, 0x8B, 0x43, 0x78, 0x48, 0x89, 0xB4, 0x24, 0x70, 0x16, 0x00, 0x00, 0x4C, 0x89, 0xAC, 0x24, 0x60, 0x16,
			0x00, 0x00, 0x48, 0x8B, 0x30, 0x48, 0x85, 0xF6, 0x74, any, 0x8B, 0x46, 0x08, 0xC1, 0xE8, 0x1F, 0x84, 0xC0,
			0x74, any, 0xB0, 0x01, 0xEB, any, 0x32, 0xC0, 0x45, 0x33, 0xED, 0x84, 0xC0, 0x74, any, 0x48, 0x8B, 0x46,
			0x48, 0x48, 0x85, 0xC0, 0x74, any, 0x8B, 0x40, 0x08, 0xC1, 0xE8, 0x1F, 0x84, 0xC0, 0x74, any, 0xB0, 0x01,
			0xEB, any, 0x32, 0xC0, 0x84, 0xC0, 0x74, any, 0x48, 0x8B, 0x76, 0x48, 0x48, 0x85, 0xF6};
		static constexpr int definition_pattern[] = {
			0x48, 0x8D, 0x55, 0xB0, 0x4C, 0x39, 0xAE, 0xB8, 0x01, 0x00, 0x00, 0x49, 0x8B, 0xCE, 0x48, 0x8B, 0xB6, 0xA0,
			0x01, 0x00, 0x00, 0x4C, 0x8B, 0xCE, 0x0F, 0x95, 0x85, 0xB0, 0x15, 0x00, 0x00, 0xE8, any, any, any, any};
		static constexpr int fit_pattern[] = {
			0x48, 0x8B, 0x8B, 0xA8, 0x00, 0x00, 0x00, 0x48, 0x8B, 0x83, 0xB0, 0x00, 0x00, 0x00, 0x48, 0x8D, 0x14, 0xC1,
			0x48, 0x3B, 0xCA, 0x0F, 0x84, any, any, any, any, 0x48, 0x8B, 0x45, 0x48, 0x90, 0x48, 0x39, 0x01, 0x74,
			any, 0x48, 0x83, 0xC1, 0x08, 0x48, 0x3B, 0xCA, 0x75, any, 0xEB, any, 0xF3, 0x0F, 0x10, 0x45, 0x40, 0x0F,
			0x2F, 0x83, 0x98, 0x00, 0x00, 0x00, 0x72, any, 0xF3, 0x0F, 0x10, 0x45, 0x38, 0xF3, 0x0F, 0x58, 0x45, 0x34,
			0xF3, 0x0F, 0x58, 0x83, 0x9C, 0x00, 0x00, 0x00, 0x0F, 0x2F, 0x45, 0x30, 0x77, any};
		// Returns the company with the name.
		static constexpr int name_pattern[] = {
			0x48, 0x81, 0xEC, 0x88, 0x00, 0x00, 0x00, 0x4C, 0x8B, 0x09, 0x48, 0x8D, 0x44, 0x24, 0x38, 0x4C, 0x8B, 0x05,
			any, any, any, any, 0x48, 0x8D, 0x15, any, any, any, any, 0x48, 0x89, 0x44, 0x24, 0x28, 0x48, 0x8D,
			0x4C, 0x24, 0x20, 0x48, 0x8D, 0x05, any, any, any, any, 0xC7, 0x44, 0x24, 0x30, 0x00, 0x00, 0x00, 0x00,
			0x48, 0x89, 0x44, 0x24, 0x20, 0xC7, 0x44, 0x24, 0x34, 0x41, 0x00, 0x00, 0x00, 0xC6, 0x44, 0x24, 0x38, 0x00,
			0xE8, any, any, any, any, 0x48, 0x8D, 0x4C, 0x24, 0x28};
		code_section section;
		const std::uint8_t *const expire = result.generate_job && find_code_section(module, section)
			? find_unique(section, expire_pattern) : nullptr;
		const std::uint8_t *const name = expire ? find_unique(section, name_pattern) : nullptr;
		if (!name || !find_unique(section, seed_pattern) || !find_unique(section, owner_pattern)
			|| !find_unique(section, definition_pattern) || !find_unique(section, fit_pattern))
		{
			return false;
		}
		result.calculate_market = resolve_relative(expire + 18);
		result.find_company = name;
		return true;
	}

	// Finds the function with which the game creates the lines and the trips of buses. Requires the addresses found
	// by find_job_addresses.
	inline bool find_bus_job_addresses(const HMODULE module, addresses &result)
	{
		// A bus stop creates a new line or trip for one of its places.
		static constexpr int start_pattern[] = {
			0x48, 0x8B, 0xC4, 0x44, 0x89, 0x40, 0x18, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55, 0x41, 0x57, 0x48, 0x81, 0xEC,
			0x90, 0x01, 0x00, 0x00, 0x48, 0x8B, 0xBA, 0x58, 0x1D, 0x00, 0x00, 0x4C, 0x8B, 0xF9, 0x48, 0x83, 0xC1, 0x68,
			0x4D, 0x8B, 0xE1, 0x41, 0x8B, 0xF0, 0x4C, 0x8B, 0xEA, 0x4C, 0x3B, 0x49, 0x10, 0x0F, 0x83, any, any, any,
			any, 0x48, 0x89, 0x58, 0x08, 0x4C, 0x8B, 0xC7, 0x48, 0x8B, 0x59, 0x08, 0x48, 0x8D, 0x4C, 0x24, 0x40, 0x48,
			0x89, 0x68, 0x10, 0x4A, 0x8B, 0x1C, 0xCB, 0x4D, 0x8B, 0xCF, 0x8B, 0x43, 0x10, 0x89, 0x44, 0x24, 0x20, 0xE8,
			any, any, any, any};
		static constexpr int chain_pattern[] = {
			0x83, 0x7C, 0x24, 0x58, 0x01, 0x75, any, 0x48, 0x8B, 0x8C, 0x24, 0x58, 0x01, 0x00, 0x00, 0x48, 0x8B, 0x54,
			0x24, 0x50, 0x48, 0x3B, 0xCA, 0x74, any, 0x48, 0x8B, 0x01, 0xFF, 0x90, 0x80, 0x00, 0x00, 0x00, 0x48, 0x85,
			0xC0, 0x74, any, 0x48, 0x8B, 0xD0, 0x48, 0x8D, 0x4C, 0x24, 0x40, 0xE8, any, any, any, any};
		static constexpr int offers_pattern[] = {
			0x4D, 0x8B, 0x4F, 0x70, 0x45, 0x33, 0xD2, 0x49, 0x8B, 0x47, 0x78, 0x4D, 0x8D, 0x1C, 0xC1, 0x4D, 0x3B, 0xCB,
			0x74, any, 0x48, 0x8B, 0x74, 0x24, 0x78, 0x4C, 0x89, 0xB4, 0x24, 0xD8, 0x01, 0x00, 0x00, 0x4C, 0x8B, 0x74,
			0x24, 0x70, 0x49, 0x8B, 0x01, 0x4C, 0x8B, 0x40, 0x30, 0x4C, 0x3B, 0xC6, 0x75, any};
		static constexpr int add_pattern[] = {
			0x48, 0x8B, 0xD3, 0x48, 0x8D, 0x4C, 0x24, 0x40, 0xE8, any, any, any, any, 0x44, 0x8B, 0x83, 0x10, 0x01,
			0x00, 0x00, 0xEB, any, 0x48, 0x8B, 0xCB, 0xE8, any, any, any, any, 0x44, 0x8B, 0x87, 0x84, 0x00, 0x00,
			0x00, 0x44, 0x03, 0xC6, 0x49, 0x8B, 0x8D, 0x68, 0x01, 0x00, 0x00, 0x4D, 0x8B, 0xCF, 0x49, 0x8B, 0xD5, 0x44,
			0x89, 0x64, 0x24, 0x20, 0xE8, any, any, any, any};
		static constexpr int stops_pattern[] = {
			0x48, 0x8B, 0xB7, 0x68, 0x1D, 0x00, 0x00, 0x48, 0x8B, 0x87, 0x70, 0x1D, 0x00, 0x00, 0x48, 0x8D, 0x2C, 0xC6,
			0x48, 0x3B, 0xF5, 0x74, any, 0x0F, 0x1F, 0x80, 0x00, 0x00, 0x00, 0x00, 0x48, 0x8B, 0x1E, 0x48, 0x8B, 0xD7,
			0x48, 0x8B, 0xCB, 0xE8, any, any, any, any, 0x48, 0x8B, 0xD7, 0x48, 0x8B, 0xCB, 0xE8, any, any, any,
			any, 0x48, 0x83, 0xC6, 0x08, 0x48, 0x3B, 0xF5, 0x75, any};
		static constexpr int type_pattern[] = {
			0x48, 0x8D, 0x4C, 0x24, 0x20, 0xE8, any, any, any, any, 0x83, 0x7B, 0x44, 0x00, 0x41, 0x0F, 0x94, 0xC0,
			0x83, 0x7F, 0x18, 0x00, 0x0F, 0x94, 0xC0, 0x41, 0x3A, 0xC0};
		static constexpr int side_pattern[] = {
			0x48, 0x8B, 0x50, 0x60, 0x48, 0x8B, 0x43, 0x60, 0x0F, 0xB6, 0x88, 0x9A, 0x00, 0x00, 0x00, 0x38, 0x8A, 0x9A,
			0x00, 0x00, 0x00, 0x0F, 0x85, any, any, any, any, 0x48, 0x8B, 0x43, 0x58, 0x48, 0x85, 0xC0, 0x74, any,
			0x8B, 0x40, 0x08, 0xC1, 0xE8, 0x1F, 0x84, 0xC0, 0x74, any, 0x48, 0x8B, 0x43, 0x58, 0x83, 0x78, 0x1C, 0xFF,
			0x0F, 0x84, any, any, any, any};
		static constexpr int trip_pattern[] = {
			0x48, 0x8B, 0x4B, 0x58, 0x80, 0x79, 0x10, 0x00, 0x74, any, 0x8B, 0x6E, 0x54, 0xEB, any, 0x8B, 0x6E, 0x50,
			0x48, 0x8B, 0xC8, 0xE8, any, any, any, any, 0x3B, 0x46, 0x4C};
		static constexpr int visible_pattern[] = {
			0x0F, 0x84, any, any, any, any, 0x49, 0x8B, 0x00, 0x83, 0x78, 0x44, 0x00, 0x75, any, 0x44, 0x38, 0x48,
			0x40, 0x75, any, 0x49, 0x83, 0xC0, 0x08, 0x4C, 0x3B, 0xC2, 0x75, any};
		static constexpr int limit_pattern[] = {
			0x49, 0x8B, 0x46, 0x08, 0x48, 0x8B, 0x50, 0x40, 0x48, 0x8B, 0xB2, 0x28, 0x01, 0x00, 0x00, 0x48, 0x85, 0xF6,
			0x74, any, 0x48, 0x8B, 0x06, 0x48, 0x8B, 0xCE, 0x8B, 0x1D, any, any, any, any, 0xFF, 0x50, 0x28, 0x48,
			0x8B, 0xD0, 0x48, 0x85, 0xC0, 0x74, any, 0x48, 0x8B, 0x4A, 0x28, 0x39, 0x19, 0x74, any, 0x48, 0x8B, 0x52,
			0x18, 0x48, 0x85, 0xD2, 0x75, any, 0x48, 0x8B, 0x48, 0x28, 0x8B, 0x05, any, any, any, any, 0x39, 0x01,
			0x75, any, 0x48, 0x8B, 0xDE, 0xEB, any, 0x49, 0x8B, 0xDF, 0x49, 0x8B, 0x46, 0x10, 0x49, 0x8D, 0x4E, 0x10,
			0xFF, 0x50, 0x40, 0x48, 0x85, 0xDB, 0x8B, 0xD0, 0x49, 0x0F, 0x44, 0xF7, 0x48, 0x8B, 0xCE, 0xE8, any, any,
			any, any, 0x48, 0x8B, 0x4F, 0x08, 0x89, 0x44, 0x24, 0x70, 0x8B, 0x51, 0x18, 0x3B, 0xC2, 0x48, 0x8D, 0x0D,
			any, any, any, any, 0x0F, 0x42, 0xD0, 0x8D, 0x5A, 0xFF};
		static constexpr int direction_pattern[] = {
			0xF3, 0x0F, 0x59, 0xF5, 0xF3, 0x0F, 0x59, 0xE7, 0xF3, 0x0F, 0x58, 0xF4, 0x0F, 0x2F, 0x70, 0x48, 0x73, any};
		// A ferry adds its own distance and time to the road.
		static constexpr int ferry_pattern[] = {
			0x48, 0x83, 0xEC, 0x48, 0x4C, 0x8B, 0xC1, 0xBA, 0xFF, 0xFF, 0x00, 0x00, 0x48, 0x8B, 0x0D, any, any, any,
			any, 0x48, 0x81, 0xC1, 0x00, 0x0A, 0x00, 0x00, 0x41, 0x0F, 0xB7, 0x40, 0x0A, 0x66, 0x3B, 0xC2, 0x74, any,
			0x8B, 0xD0, 0x48, 0x3B, 0x41, 0x10, 0x73, any, 0x48, 0x8D, 0x14, 0x40, 0x48, 0x8B, 0x41, 0x08, 0x0F, 0xB7,
			0x4C, 0x50, 0x04, 0x41, 0x0F, 0xB7, 0x40, 0x08, 0x0F, 0xB7, 0xC9, 0x03, 0xC1, 0x48, 0x83, 0xC4, 0x48, 0xC3};
		static constexpr int time_pattern[] = {
			0x48, 0x8B, 0x49, 0x08, 0x4B, 0x8D, 0x04, 0x40, 0x0F, 0xB7, 0x2C, 0x41, 0x4B, 0x8D, 0x04, 0x40, 0x44, 0x0F,
			0xB7, 0x64, 0x41, 0x02, 0x48, 0x89, 0xB4, 0x24, 0x90, 0x00, 0x00, 0x00, 0x48, 0x8D, 0x4C, 0x24, 0x50};
		static constexpr int minutes_pattern[] = {
			0x41, 0x0F, 0xB7, 0x55, 0x10, 0x4C, 0x8B, 0xCB, 0x8B, 0x47, 0x24, 0x2B, 0xD5, 0x4C, 0x8B, 0x87, 0x18, 0x01,
			0x00, 0x00, 0x8B, 0x4F, 0x18, 0x89, 0x44, 0x24, 0x20};
		static constexpr int share_pattern[] = {
			0x44, 0x8B, 0x41, 0x18, 0x48, 0x8B, 0x41, 0x08, 0x45, 0x85, 0xC0, 0x75, any, 0x44, 0x8B, 0x48, 0x40, 0xEB,
			any, 0x44, 0x8B, 0x48, 0x44, 0x8B, 0x81, 0x40, 0x01, 0x00, 0x00, 0x0F, 0x57, 0xC9, 0x0F, 0x57, 0xC0, 0xF3,
			0x48, 0x0F, 0x2A, 0xC8, 0x8B, 0x81, 0x3C, 0x01, 0x00, 0x00, 0xF3, 0x48, 0x0F, 0x2A, 0xC0, 0x41, 0x8B, 0xC1,
			0xF3, 0x0F, 0x5E, 0xC8, 0x0F, 0x57, 0xC0, 0xF3, 0x0F, 0x59, 0x0D, any, any, any, any, 0xF3, 0x48, 0x0F,
			0x2A, 0xC0, 0x0F, 0x2F, 0xC8};
		static constexpr int name_pattern[] = {
			0x83, 0x7B, 0x44, 0x00, 0x75, any, 0x48, 0x8B, 0x53, 0x48, 0x0F, 0xB6, 0x05, any, any, any, any, 0x84,
			0xC0, 0xB9, 0x58, 0x00, 0x00, 0x00, 0xB8, 0x78, 0x00, 0x00, 0x00, 0x0F, 0x45, 0xC8, 0x48, 0x03, 0xD1, 0xEB,
			any, 0x48, 0x8B, 0x53, 0x50, 0x48, 0x83, 0xC2, 0x18, 0x48, 0x8D, 0x8D, 0xC0, 0x02, 0x00, 0x00};
		code_section section;
		if (!result.add_event || !find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const start = find_unique(section, start_pattern);
		const std::uint8_t *const add = find_unique(section, add_pattern);
		const std::uint8_t *const type = find_unique(section, type_pattern);
		const std::uint8_t *const limit = find_unique(section, limit_pattern);
		const std::uint8_t *const ferry = find_unique(section, ferry_pattern);
		if (!start || !add || !type || !limit || !ferry || resolve_relative(ferry + 15) != result.game_pointer
			|| resolve_relative(add + 59) != result.add_event
			|| !find_unique(section, chain_pattern) || !find_unique(section, offers_pattern)
			|| !find_unique(section, stops_pattern) || !find_unique(section, side_pattern)
			|| !find_unique(section, trip_pattern) || !find_unique(section, visible_pattern)
			|| !find_unique(section, time_pattern) || !find_unique(section, minutes_pattern)
			|| !find_unique(section, share_pattern) || !result.item_positions || !find_unique(section, direction_pattern)
			|| !find_unique(section, name_pattern))
		{
			return false;
		}
		result.generate_line = start;
		result.stop_name = resolve_relative(type + 6);
		result.stop_limit = resolve_relative(limit + 106);
		return true;
	}

	// Finds the functions with which ATS creates the jobs for cars. Requires the addresses found by find_job_addresses.
	// The patterns contain the offsets that are used below.
	inline bool find_car_job_addresses(const HMODULE module, addresses &result)
	{
		static constexpr int generate_pattern[] = {
			0x40, 0x55, 0x56, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x40, 0x49, 0x8B, 0xF0, 0x4C, 0x8B, 0xF2, 0x48, 0x8B,
			0xE9, 0x4C, 0x3B, 0x41, 0x20, 0x0F, 0x83, any, any, any, any, 0x48, 0x83, 0xC1, 0x10, 0x48, 0x89, 0x7C,
			0x24, 0x68};
		static constexpr int event_pattern[] = {
			0x45, 0x03, 0x86, 0x9C, 0x01, 0x00, 0x00, 0x45, 0x03, 0xC1, 0x4C, 0x8B, 0xCD, 0x44, 0x89, 0x83, 0x80,
			0x00, 0x00, 0x00, 0x49, 0x8B, 0x8E, 0x68, 0x01, 0x00, 0x00, 0xE8, any, any, any, any};
		static constexpr int remove_pattern[] = {
			0x48, 0x89, 0x6C, 0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x48, 0x89, 0x7C, 0x24, 0x20, 0x41, 0x56,
			0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x41, 0x48, 0x48, 0x8D, 0x79, 0x48, 0x41, 0x8B, 0xF0, 0x48, 0x8B,
			0xEA, 0x4C, 0x8B, 0xF1, 0x48, 0x3B, 0xF8};
		static constexpr int container_pattern[] = {
			0x48, 0x8B, 0x05, any, any, any, any, 0x4C, 0x8B, 0xB8, 0xF8, 0x2F, 0x00, 0x00, 0x49, 0x81, 0xC7, 0xC8,
			0x08, 0x00, 0x00};
		static constexpr int courier_pattern[] = {
			0x49, 0x8B, 0x98, 0x40, 0x1D, 0x00, 0x00, 0x0F, 0x57, 0xF6, 0x4D, 0x8B, 0xB0, 0x50, 0x1D, 0x00, 0x00,
			0x85, 0xFF, 0x74, any, 0xF3, 0x0F, 0x10, 0x43, 0x44, 0x0F, 0x2F, 0xC6, 0x73, any, 0x83, 0x7B, 0x40, 0x05,
			0x73, any};
		static constexpr int rating_pattern[] = {
			0x0F, 0x2F, 0x73, 0x44, 0x49, 0x8B, 0x47, 0x08, 0x4C, 0x8B, 0x14, 0xF8, 0x76, any, 0x83, 0x7B, 0x40,
			0x05, 0x73, any, 0x32, 0xC0, 0xEB, any, 0xB0, 0x01, 0x84, 0xC0, 0x74, any, 0x48, 0x8B, 0xCB, 0xE8, any,
			any, any, any, 0xEB, any, 0x0F, 0x28, 0xC6, 0x41, 0x0F, 0x2F, 0x82, 0xF0, 0x00, 0x00, 0x00};
		static constexpr int cargo_pattern[] = {
			0x48, 0x8B, 0x47, 0x40, 0x49, 0x8B, 0x94, 0x24, 0xA0, 0x00, 0x00, 0x00, 0x4A, 0x8B, 0x0C, 0xC8};
		static constexpr int source_pattern[] = {
			0x48, 0x8B, 0xD7, 0x4C, 0x8D, 0xBF, 0xF8, 0x00, 0x00, 0x00, 0xE8, any, any, any, any, 0x4C, 0x8B, 0x4F,
			0x48};
		static constexpr int target_pattern[] = {
			0x4C, 0x8B, 0xBF, 0x30, 0x01, 0x00, 0x00, 0x45, 0x33, 0xE4, 0xC6, 0x85, 0x10, 0x01, 0x00, 0x00, 0x00,
			0x4D, 0x85, 0xFF, 0x0F, 0x84, any, any, any, any, 0x48, 0x8B, 0x87, 0x28, 0x01, 0x00, 0x00};
		static constexpr int vehicle_pattern[] = {
			0x48, 0x8B, 0x8D, 0x00, 0x01, 0x00, 0x00, 0x4C, 0x8D, 0x47, 0x60, 0x49, 0x8D, 0x94, 0x24, 0xA8, 0x00,
			0x00, 0x00, 0xE8, any, any, any, any, 0x84, 0xC0};
		static constexpr int distance_pattern[] = {
			0x0F, 0xB7, 0x47, 0x08, 0x48, 0x8D, 0x4C, 0x24, 0x58, 0x66, 0x41, 0x89, 0x84, 0x24, 0x90, 0x00, 0x00,
			0x00};
		static constexpr int type_pattern[] = {
			0x41, 0x89, 0x8C, 0x24, 0xC8, 0x00, 0x00, 0x00, 0x41, 0x89, 0x84, 0x24, 0x8C, 0x00, 0x00, 0x00, 0x4D,
			0x8B, 0x47, 0x10};
		static constexpr int limit_pattern[] = {
			0xF3, 0x41, 0x0F, 0x10, 0x88, 0xF0, 0x00, 0x00, 0x00, 0x4C, 0x8B, 0xF1, 0x49, 0x8B, 0xC9, 0x49, 0x8B,
			0xD9, 0x49, 0x8B, 0xF8, 0x48, 0x8B, 0xF2, 0xE8, any, any, any, any, 0x48, 0x8D, 0x8B, 0xB0, 0x00, 0x00,
			0x00, 0x4C, 0x8B, 0xC0, 0x48, 0x3B, 0x41, 0x10, 0x73, any, 0x4C, 0x8B, 0x49, 0x08, 0x41, 0xC7, 0x06,
			0x00, 0x00, 0x00, 0x00, 0x45, 0x8B, 0x14, 0x81, 0x44, 0x89, 0x16, 0x8B, 0x87, 0xEC, 0x00, 0x00, 0x00,
			0x39, 0x87, 0xE8, 0x00, 0x00, 0x00, 0x73, any, 0x41, 0x3B, 0xC2, 0x44, 0x0F, 0x42, 0xD0, 0x44, 0x89,
			0x16, 0x8B, 0x87, 0xE8, 0x00, 0x00, 0x00, 0x41, 0x3B, 0xC2, 0x44, 0x0F, 0x42, 0xD0, 0x45, 0x89, 0x16};
		static constexpr int company_car_pattern[] = {
			0x48, 0x8B, 0x7E, 0x40, 0x48, 0x8B, 0x46, 0x48, 0x4C, 0x8B, 0x4D, 0xE7, 0x48, 0x8D, 0x0C, 0xC0, 0x4C,
			0x8D, 0x34, 0xCF, 0x49, 0x3B, 0xFE, 0x0F, 0x84, any, any, any, any, 0x48, 0x8D, 0x77, 0x28, 0x0F, 0x1F,
			0x80, 0x00, 0x00, 0x00, 0x00, 0x4D, 0x8B, 0x47, 0x08, 0x49, 0x8B, 0x47, 0x10, 0x4D, 0x8D, 0x14, 0xC0,
			0x4D, 0x3B, 0xC2, 0x0F, 0x84, any, any, any, any, 0x4C, 0x8B, 0x1E, 0x48, 0x8B, 0x46, 0x08, 0x49, 0x8D,
			0x14, 0xC3, 0x49, 0x8B, 0xC3};
		static constexpr int own_car_pattern[] = {
			0x48, 0x8B, 0x05, any, any, any, any, 0x48, 0x8B, 0x48, 0x18, 0x48, 0x83, 0xC1, 0x70, 0x48, 0x83, 0x79,
			0x10, 0x02, 0x76, any, 0x48, 0x8B, 0x41, 0x08, 0x48, 0x8D, 0x0D, any, any, any, any, 0x48, 0x8B, 0x50,
			0x10, 0x48, 0x8B, 0x52, 0x10, 0x48, 0x8B, 0x52, 0x38, 0xE8, any, any, any, any, 0x48, 0x8B, 0xCE, 0x48,
			0x8D, 0x90, 0x88, 0x03, 0x00, 0x00, 0xE8, any, any, any, any};
		static constexpr int regenerate_pattern[] = {
			0x49, 0x8B, 0xB6, 0x48, 0x1D, 0x00, 0x00, 0xBB, 0x20, 0x03, 0x00, 0x00, 0x48, 0x3B, 0x5E, 0x20, 0x73,
			any, 0x66, 0x0F, 0x1F, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00, 0x49, 0x8B, 0x8E, 0x68, 0x01, 0x00, 0x00,
			0x44, 0x8B, 0xC3, 0x48, 0x8B, 0xD6, 0xE8, any, any, any, any, 0x4C, 0x8B, 0xC3, 0x49, 0x8B, 0xD6, 0x48,
			0x8B, 0xCE, 0xE8, any, any, any, any, 0x48, 0xFF, 0xC3, 0x48, 0x3B, 0x5E, 0x20, 0x72, any};
		code_section section;
		if (!result.add_event || !find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const generate = find_unique(section, generate_pattern);
		const std::uint8_t *const remove = find_unique(section, remove_pattern);
		const std::uint8_t *const event = find_unique(section, event_pattern);
		const std::uint8_t *const container = find_unique(section, container_pattern);
		const std::uint8_t *const rating = find_unique(section, rating_pattern);
		const std::uint8_t *const own_car = find_unique(section, own_car_pattern);
		const std::uint8_t *const regenerate = find_unique(section, regenerate_pattern);
		if (!generate || !remove || !event || !container || !rating || !own_car || !regenerate
			|| resolve_relative(event + 28) != result.add_event || resolve_relative(container + 3) != result.game_pointer
			|| resolve_relative(own_car + 3) != result.economy_pointer
			|| resolve_relative(regenerate + 41) != remove || resolve_relative(regenerate + 55) != generate
			|| !find_unique(section, courier_pattern) || !find_unique(section, cargo_pattern)
			|| !find_unique(section, source_pattern) || !find_unique(section, target_pattern)
			|| !find_unique(section, vehicle_pattern) || !find_unique(section, distance_pattern)
			|| !find_unique(section, type_pattern) || !find_unique(section, limit_pattern)
			|| !find_unique(section, company_car_pattern))
		{
			return false;
		}
		result.generate_car_job = generate;
		result.remove_place_events = remove;
		result.courier_rating = resolve_relative(rating + 34);
		result.car_data_type = resolve_relative(own_car + 29);
		result.find_vehicle_part = resolve_relative(own_car + 46);
		return true;
	}

	// A list of the game: an array and the number of its entries.
	struct object_list
	{
		std::uint8_t *const *items = nullptr;
		std::uint64_t count = 0;

		std::uint8_t *const *begin() const
		{
			return items;
		}

		std::uint8_t *const *end() const
		{
			return items + count;
		}
	};

	// Accesses memory without protection, like all functions up to protect_reading.
	inline object_list read_list(const std::uint8_t *const address)
	{
		object_list result;
		result.items = read<std::uint8_t *const *>(address);
		result.count = result.items ? read<std::uint64_t>(address + 8) : 0;
		return result;
	}

	inline std::uint8_t *find_economy(const addresses &source)
	{
		return source.economy_pointer ? read<std::uint8_t *>(source.economy_pointer) : nullptr;
	}

	inline std::uint32_t economy_minute(const std::uint8_t *const economy)
	{
		return read<std::uint32_t>(economy + 0x19C);
	}

	inline object_list job_companies(const std::uint8_t *const economy)
	{
		return read_list(economy + 0x28);
	}

	// The position of a company or a bus stop on the map in meters, to the east and to the south.
	struct item_position
	{
		bool available = false;
		float x = 0;
		float y = 0;
	};

	// The game gets the position with the same function of the item.
	inline item_position read_item_position(std::uint8_t *const item)
	{
		using function = const std::int32_t *(*)(std::uint8_t *item, int index);
		const std::int32_t *const position = read<function>(read<const std::uint8_t *>(item) + 0x70)(item, 0);
		constexpr float unit = 1.0f / 256;
		return position ? item_position{true, position[0] * unit, position[2] * unit} : item_position();
	}

	// What the plugin needs to know about a company at a place of the map.
	struct job_company
	{
		// The place exists, so the company can receive cargo.
		bool available = false;
		// The player has discovered it, so the game shows its jobs.
		bool visible = false;
		bool closed = false;
		// The name and the cargo, which all branches share.
		const std::uint8_t *brand = nullptr;
		const std::uint8_t *city = nullptr;
		// Can be null.
		const std::uint8_t *country = nullptr;
		std::uint64_t jobs = 0;
		std::uint64_t market_jobs = 0;
		item_position position;
	};

	// The road to another company or bus stop.
	struct job_target
	{
		const std::uint8_t *object = nullptr;
		std::uint32_t distance = 0;
	};

	inline job_company read_job_company(const addresses &source, std::uint8_t *const company)
	{
		job_company result;
		result.brand = read<const std::uint8_t *>(company + 0x68);
		result.available = read<const std::uint8_t *>(company + 0x10) && result.brand;
		if (!result.available)
		{
			return result;
		}
		constexpr std::uint32_t closed = 2;
		result.closed = read<std::uint32_t>(company + 0x70) == closed;
		result.visible = company[0xF8] == 1 && !result.closed;
		result.city = reinterpret_cast<const std::uint8_t *(*)(std::uint8_t *)>(source.find_city)(company);
		result.country = result.city ? read<const std::uint8_t *>(result.city + 0x160) : nullptr;
		result.jobs = read_list(company + 0x80).count;
		result.market_jobs = read_list(company + 0x48).count;
		if (source.item_positions)
		{
			result.position = read_item_position(read<std::uint8_t *>(company + 0x10));
		}
		return result;
	}

	// The names can be keys like @@berlin@@, see find_text.
	inline const char *brand_name(const std::uint8_t *const brand)
	{
		return read<const char *>(brand + 0x18);
	}

	inline const char *cargo_name(const std::uint8_t *const cargo)
	{
		return read<const char *>(cargo + 0x18);
	}

	// The name in the language of the game, if it has one.
	inline const char *city_name(const std::uint8_t *const city)
	{
		const char *const key = read<const char *>(city + 0x78);
		return key && *key ? key : read<const char *>(city + 0x58);
	}

	inline const char *country_name(const std::uint8_t *const country)
	{
		const char *const key = read<const char *>(country + 0x38);
		return key && *key ? key : read<const char *>(country + 0x18);
	}

	inline object_list outgoing_cargos(const std::uint8_t *const brand)
	{
		return read_list(brand + 0xA0);
	}

	inline object_list accepted_cargos(const std::uint8_t *const brand)
	{
		return read_list(brand + 0xC8);
	}

	// The targets are sorted by their distance.
	constexpr std::size_t company_target_size = 0x10;
	constexpr std::size_t stop_target_size = 0x18;

	inline std::uint64_t count_targets(const std::uint8_t *const object)
	{
		return read<const std::uint8_t *>(object + 0x20) ? read<std::uint64_t>(object + 0x28) : 0;
	}

	inline job_target read_target(const std::uint8_t *const object, const std::uint64_t index, const std::size_t size)
	{
		const std::uint8_t *const entry = read<const std::uint8_t *>(object + 0x20) + index * size;
		return {read<const std::uint8_t *>(entry), read<std::uint16_t>(entry + 8)};
	}

	// The shortest and the longest distance of a cargo in kilometers, or 0 without a limit.
	inline void read_cargo_limits(const std::uint8_t *const cargo, float &shortest, float &longest)
	{
		shortest = (std::max)(read<float>(cargo + 0x60), 0.0f);
		longest = (std::max)(read<float>(cargo + 0x64), 0.0f);
	}

	// Whether the game creates jobs with this cargo for the skills of the player.
	inline bool is_cargo_allowed(const addresses &source, const std::uint8_t *const economy, const std::uint8_t *const cargo)
	{
		const std::uint8_t *const profile = read<const std::uint8_t *>(economy + 0x7B8);
		return read<float>(cargo + 0x68) > 0 && profile
			&& reinterpret_cast<bool (*)(const std::uint8_t *, const std::uint8_t *)>(source.is_cargo_allowed)(profile, cargo);
	}

	// The longest distance in kilometers for the skills of the player.
	inline float longest_job_distance(const addresses &source, const std::uint8_t *const economy)
	{
		const std::uint8_t *const profile = read<const std::uint8_t *>(economy + 0x7B8);
		return profile ? reinterpret_cast<float (*)(const std::uint8_t *)>(source.longest_distance)(profile) : 0;
	}

	// The definition of the player's own trailer that is assigned to the truck, or null.
	inline const std::uint8_t *own_trailer(const std::uint8_t *const economy)
	{
		const std::uint8_t *const owner = read<const std::uint8_t *>(economy + 0x18);
		const object_list vehicles = owner ? read_list(owner + 0x78) : object_list();
		const std::uint8_t *const vehicle = vehicles.count > 0 ? vehicles.items[0] : nullptr;
		const std::uint8_t *const trailer = vehicle ? read<const std::uint8_t *>(vehicle + 0x48) : nullptr;
		return trailer ? read<const std::uint8_t *>(trailer + 0x1A0) : nullptr;
	}

	// The same conditions as in the game: the body, the volume and the weight.
	inline bool fits_trailer(const std::uint8_t *const cargo, const std::uint8_t *const trailer)
	{
		const std::uint64_t *const bodies = read<const std::uint64_t *>(cargo + 0xA8);
		const std::uint64_t count = bodies ? read<std::uint64_t>(cargo + 0xB0) : 0;
		return std::find(bodies, bodies + count, read<std::uint64_t>(trailer + 0x48)) != bodies + count
			&& read<float>(trailer + 0x40) >= read<float>(cargo + 0x98)
			&& read<float>(trailer + 0x38) + read<float>(trailer + 0x34) + read<float>(cargo + 0x9C)
				<= read<float>(trailer + 0x30);
	}

	// Calls a function that reads the memory of the game without protection.
	template <typename function_type>
	bool protect_reading(const function_type &function)
	{
		__try
		{
			return function();
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The place of a line between two points in the boxes of the map. Besides the east, the height and the south, they also contain
	// half of the sum and half of the difference of the first and the last one.
	struct map_box
	{
		float lowest[5];
		float highest[5];
	};

	inline map_box box_around(const double (&first)[3], const double (&second)[3], const float space)
	{
		map_box result;
		for (int part = 0; part < 5; ++part)
		{
			const auto value = [part](const double (&place)[3])
			{
				return static_cast<float>(part < 3 ? place[part] : (place[0] + (part == 3 ? place[2] : -place[2])) / 2);
			};
			result.lowest[part] = (std::min)(value(first), value(second)) - space;
			result.highest[part] = (std::max)(value(first), value(second)) + space;
		}
		return result;
	}

	// Accesses memory without protection, like the next two functions.
	inline bool is_box_touched(const std::uint8_t *const address, const map_box &box)
	{
		map_box other;
		std::memcpy(&other, address, sizeof(other));
		for (int part = 0; part < 5; ++part)
		{
			if (!(other.lowest[part] <= box.highest[part] && other.highest[part] >= box.lowest[part]))
			{
				return false;
			}
		}
		return true;
	}

	// The game only creates the collision of the objects around vehicles. This does the same for one that is farther away, but never
	// waits for objects that are not loaded yet. Later the game removes it itself, unless this is repeated. Returns false if it has to
	// be created, but there is no time left.
	inline bool create_collision(const addresses &source, std::uint8_t *const item, const std::int64_t deadline)
	{
		constexpr std::uint32_t ignored = 0x2400000;
		if (!item || (read<std::uint32_t>(item + 0x38) & ignored) || reinterpret_cast<bool (*)(std::uint32_t, std::uint32_t)>(
			reinterpret_cast<std::uintptr_t>(source.has_no_collision))(read<std::uint8_t>(item + 0x0A), read<std::uint32_t>(item + 0x34)))
		{
			return true;
		}
		const auto *const model = read<const std::uint8_t *>(item + 0x48);
		const std::uint32_t state = model ? read<std::uint32_t>(model + 0x18) : 0;
		if (!(state & 0x800))
		{
			return true;
		}
		LARGE_INTEGER now = {};
		if (!(state & 0x100) && QueryPerformanceCounter(&now) && now.QuadPart >= deadline)
		{
			return false;
		}
		const auto create = read<std::uintptr_t>(read<const std::uint8_t *>(item) + 0x1B8);
		reinterpret_cast<void (*)(std::uint8_t *)>(create)(item);
		return true;
	}

	// Creates the collision of all loaded objects around the line between two places. The deadline is a value of the performance
	// counter. Returns false if something is missing because of it.
	inline bool prepare_sight(const addresses &source, const double (&from)[3], const double (&to)[3], const float space,
		const std::int64_t deadline)
	{
		constexpr int largest_stack = 128;
		constexpr int most_nodes = 20000;
		constexpr std::uint64_t most_groups = 4096;
		const auto *const game = read<const std::uint8_t *>(source.game_pointer);
		if (!game)
		{
			return false;
		}
		const map_box box = box_around(from, to, space);
		const auto create_all = [&source, &box, deadline](std::uint8_t *const *const items, const std::uint64_t count)
		{
			bool complete = true;
			for (std::uint64_t index = 0; index < count && complete; ++index)
			{
				complete = !is_box_touched(reinterpret_cast<const std::uint8_t *>(items[index]) + 0x0C, box)
					|| create_collision(source, items[index], deadline);
			}
			return complete;
		};
		const auto *const tree = read<const std::uint8_t *>(game + 0x868);
		const std::uint8_t *nodes[largest_stack] = {tree ? read<const std::uint8_t *>(tree) : nullptr};
		int waiting = nodes[0] ? 1 : 0;
		for (int visited = 0; waiting > 0; ++visited)
		{
			const std::uint8_t *const node = nodes[--waiting];
			if (visited >= most_nodes || waiting + 2 > largest_stack)
			{
				return false;
			}
			if (!is_box_touched(node, box))
			{
				continue;
			}
			if (const auto *const child = read<const std::uint8_t *>(node + 0x28))
			{
				nodes[waiting++] = child;
				nodes[waiting++] = read<const std::uint8_t *>(node + 0x30);
			}
			else if (!create_all(reinterpret_cast<std::uint8_t *const *>(node + 0x40), read<std::uint32_t>(node + 0x38)))
			{
				return false;
			}
		}
		const auto *const manager = read<const std::uint8_t *>(game + 0x968);
		const auto *const groups = manager ? read<const std::uint8_t *const *>(manager + 0x18) : nullptr;
		const std::uint64_t count = groups ? read<std::uint64_t>(manager + 0x20) : 0;
		for (std::uint64_t index = 0; index < count && index < most_groups; ++index)
		{
			const std::uint8_t *const group = groups[index];
			if (group && (read<std::uint8_t>(group + 0xD0) & 1) && is_box_touched(group + 0x80, box)
				&& !create_all(read<std::uint8_t *const *>(group + 0x38), read<std::uint64_t>(group + 0x40)))
			{
				return false;
			}
		}
		return true;
	}

	// The object with which the physics of the game reports what a ray hits. Only the order of its parts matters.
	class ray_result
	{
	public:
		virtual bool add(const void *, std::uint32_t)
		{
			return false;
		}
		virtual void finish()
		{
		}
		virtual void unused()
		{
		}

		std::uint8_t hit[0x40] = {};
		bool blocked = false;
		const void *list = nullptr;
		std::uint32_t list_size = 0;
		std::uint32_t list_count = 0;
	};

	// Whether something of the map that cannot move is between two places: the landscape, buildings, bridges, tunnels and walls with
	// a collision, but no vehicles and no vegetation. Returns false if the physics are not available.
	inline bool read_line_of_sight(const addresses &source, const double (&from)[3], const double (&to)[3], bool &blocked)
	{
		// The layout of the library.
		struct ray_filter
		{
			std::uint32_t groups[4];
			std::uint16_t flags;
			// The ray ignores the objects of other owners. All objects of the game have the first one.
			std::uint8_t owner;
		};
		constexpr double square_size = 512;
		constexpr std::uint32_t map_group = 1;
		constexpr std::uint16_t only_static = 0x01;
		constexpr std::uint16_t any_hit = 0x10;
		constexpr std::uint16_t details = 0x07;
		const auto *const game = read<const std::uint8_t *>(source.game_pointer);
		const auto *const scene = game ? read<const std::uint8_t *>(game + 0x2DA0) : nullptr;
		auto *const physics = scene ? read<std::uint8_t *>(scene + 0x178) : nullptr;
		if (!physics || read<const std::uint8_t *>(read<const std::uint8_t *>(physics) + 0x2F0) != source.cast_ray)
		{
			return false;
		}
		const double origin[3] = {read<float>(scene + 0x110) + square_size * read<std::int16_t>(scene + 0x11C),
			read<float>(scene + 0x114), read<float>(scene + 0x118) + square_size * read<std::int16_t>(scene + 0x11E)};
		const double difference[3] = {to[0] - from[0], to[1] - from[1], to[2] - from[2]};
		const double length = std::sqrt(difference[0] * difference[0] + difference[1] * difference[1] + difference[2] * difference[2]);
		blocked = false;
		if (!(length > 0.1))
		{
			return true;
		}
		float start[3];
		float direction[3];
		for (int part = 0; part < 3; ++part)
		{
			start[part] = static_cast<float>(from[part] - origin[part]);
			direction[part] = static_cast<float>(difference[part] / length);
		}
		const ray_filter filter = {{1u << map_group}, only_static | any_hit, 0};
		ray_result result;
		using function = bool (*)(std::uint8_t *, const float *, const float *, float, ray_result *, const std::uint16_t *,
			const ray_filter *, void *, const void *);
		reinterpret_cast<function>(reinterpret_cast<std::uintptr_t>(source.cast_ray))(physics, start, direction,
			static_cast<float>(length), &result, &details, &filter, nullptr, nullptr);
		blocked = result.blocked;
		return true;
	}

	// The events of a company or a bus stop. The game creates another event whenever it creates a job, because it does
	// this only when the previous one is due. After creating a job at another time, the events have to be put in order.
	struct job_events
	{
		static constexpr int limit = 256;
		int count = 0;
		std::uint32_t minutes[limit]{};
		std::int32_t slots[limit]{};
	};

	inline bool read_job_events(const std::uint8_t *const economy, const std::uint8_t *const unit, job_events &result)
	{
		const std::uint8_t *const queue = read<const std::uint8_t *>(economy + 0x168);
		const std::uint8_t *const head = queue + 0x48;
		result.count = 0;
		for (const std::uint8_t *node = read<const std::uint8_t *>(head); node != head; node = read<const std::uint8_t *>(node))
		{
			const std::uint8_t *const event = read<const std::uint8_t *>(node + 0x10);
			if (read<const std::uint8_t *>(event + 0x18) != unit)
			{
				continue;
			}
			if (result.count == job_events::limit)
			{
				return false;
			}
			result.minutes[result.count] = read<std::uint32_t>(event + 0x10);
			result.slots[result.count++] = read<std::int32_t>(event + 0x20);
		}
		return true;
	}

	// Leaves exactly one event for the slot, at the given minute, and the other ones as they were.
	inline void write_job_events(const addresses &source, std::uint8_t *const economy, std::uint8_t *const unit,
		const job_events &events, const std::int32_t slot, const std::uint32_t minute)
	{
		using remove_function = void (*)(std::uint8_t *queue, std::uint8_t *unit);
		using add_function = void (*)(std::uint8_t *queue, std::uint8_t *economy, std::uint32_t minute, std::uint8_t *unit,
			std::int32_t slot);
		std::uint8_t *const queue = read<std::uint8_t *>(economy + 0x168);
		const auto add = reinterpret_cast<add_function>(source.add_event);
		// The game would handle an event for the current minute at once.
		const std::uint32_t earliest = read<std::uint32_t>(queue + 0xA8) + 1;
		reinterpret_cast<remove_function>(source.remove_events)(queue, unit);
		for (int index = 0; index < events.count; ++index)
		{
			if (events.slots[index] != slot)
			{
				add(queue, economy, (std::max)(events.minutes[index], earliest), unit, events.slots[index]);
			}
		}
		add(queue, economy, (std::max)(minute, earliest), unit, slot);
	}

	// Replaces a list of the game, and restores it.
	struct replaced_list
	{
		std::uint8_t *address = nullptr;
		std::uint64_t items = 0;
		std::uint64_t count = 0;
	};

	inline void replace_list(replaced_list &state, std::uint8_t *const address, const void *const items, const std::uint64_t count)
	{
		state = {address, read<std::uint64_t>(address), read<std::uint64_t>(address + 8)};
		*reinterpret_cast<std::uint64_t *>(address) = reinterpret_cast<std::uint64_t>(items);
		*reinterpret_cast<std::uint64_t *>(address + 8) = count;
	}

	inline void restore_list(replaced_list &state)
	{
		if (state.address)
		{
			*reinterpret_cast<std::uint64_t *>(state.address) = state.items;
			*reinterpret_cast<std::uint64_t *>(state.address + 8) = state.count;
			state.address = nullptr;
		}
	}

	struct created_job
	{
		std::uint32_t distance = 0;
		// The job has to be started before this minute of the game.
		std::uint32_t due = 0;
	};

	// The game shortens the offer of a short distance to a few minutes, so a created job can already be replaced again.
	inline bool is_job_offered(const std::uint8_t *const company, const std::uint8_t *const cargo, const std::uint32_t due)
	{
		const object_list offers = read_list(company + 0x80);
		return std::any_of(offers.begin(), offers.end(), [&](const std::uint8_t *const offer)
			{
				return read<const std::uint8_t *>(offer + 0x58) == cargo && read<std::uint32_t>(offer + 0x48) == due;
			});
	}

	inline bool is_bus_job_offered(const std::uint8_t *const stop, const std::uint32_t due)
	{
		const object_list offers = read_list(stop + 0x70);
		return std::any_of(offers.begin(), offers.end(), [due](const std::uint8_t *const offer)
			{
				return read<std::uint64_t>(offer + 0x30) > 0 && read<std::uint32_t>(offer + 0x110) == due;
			});
	}

	// The index in the targets of a company, or their number if the company is not one of them.
	inline std::uint64_t find_job_target(const std::uint8_t *const company, const std::uint8_t *const target)
	{
		const std::uint64_t count = count_targets(company);
		std::uint64_t index = 0;
		while (index < count && read_target(company, index, company_target_size).object != target)
		{
			++index;
		}
		return index;
	}

	// The place of a company whose job is replaced. There cannot be two jobs with the same cargo, so the one that has it
	// already comes first, then empty places and those without a trailer in the yard.
	inline std::int32_t select_job_slot(const object_list &offers, const std::uint8_t *const cargo, const std::uint32_t minute)
	{
		std::int32_t result = -1;
		std::uint64_t lowest = ~0ull;
		for (std::uint64_t index = 0; index < offers.count; ++index)
		{
			const std::uint8_t *const offer = offers.items[index];
			const std::uint8_t *const offered = read<const std::uint8_t *>(offer + 0x58);
			const std::uint32_t due = read<std::uint32_t>(offer + 0x48);
			const bool in_yard = read<const std::uint8_t *>(offer + 0x98) != nullptr;
			const std::uint64_t cost = offered == cargo ? 0 : in_yard ? 1ull << 40
				: !offered ? 1 : 2ull + (due > minute ? due - minute : 0);
			if (cost < lowest)
			{
				lowest = cost;
				result = static_cast<std::int32_t>(index);
			}
		}
		return result;
	}

	// Lets a company create a job for its freight market. The company only sees the given cargo and the given one of its
	// targets while it does this, everything else is up to the game. Returns false if the game has not created the job.
	inline bool create_job(const addresses &source, std::uint8_t *const company, const std::uint8_t *const cargo,
		const std::uint64_t target, created_job &result)
	{
		using function = void (*)(std::uint8_t *company, std::uint8_t *economy, std::uint32_t minute, std::uint64_t slot, bool always);
		// Some trailers do not fit into the yard or are not allowed at the target, and are selected randomly.
		constexpr int attempts = 6;
		static job_events events;
		const auto generate = reinterpret_cast<function>(source.generate_job);
		replaced_list cargos;
		replaced_list targets;
		__try
		{
			std::uint8_t *const economy = find_economy(source);
			std::uint8_t *const brand = economy ? read<std::uint8_t *>(company + 0x68) : nullptr;
			if (!brand || !read<const std::uint8_t *>(company + 0x10) || target >= count_targets(company)
				|| !read_job_events(economy, company, events))
			{
				return false;
			}
			const object_list offers = read_list(company + 0x80);
			const std::uint32_t minute = economy_minute(economy);
			const std::int32_t slot = select_job_slot(offers, cargo, minute);
			if (slot < 0)
			{
				return false;
			}
			const std::uint8_t *const offer = offers.items[slot];
			alignas(16) std::uint8_t entry[company_target_size];
			std::memcpy(entry, read<const std::uint8_t *>(company + 0x20) + target * company_target_size, sizeof(entry));
			const std::uint8_t *const allowed[] = {cargo};
			bool created = false;
			__try
			{
				replace_list(cargos, brand + 0xA0, allowed, 1);
				replace_list(targets, company + 0x20, entry, 1);
				if (read<const std::uint8_t *>(offer + 0x98) && read<const std::uint8_t *>(offer + 0x58) != cargo)
				{
					// The game removes the trailer from the yard if its cargo has no target.
					*reinterpret_cast<std::uint64_t *>(company + 0x28) = 0;
					generate(company, economy, minute, slot, true);
					*reinterpret_cast<std::uint64_t *>(company + 0x28) = 1;
				}
				for (int attempt = 0; attempt < attempts && !created; ++attempt)
				{
					generate(company, economy, minute, slot, true);
					created = read<const std::uint8_t *>(offer + 0x58) == cargo && read<std::uint32_t>(offer + 0xCC) > 0
						&& read<std::uint16_t>(offer + 0x50) == read<std::uint16_t>(entry + 8);
				}
			}
			__finally
			{
				restore_list(cargos);
				restore_list(targets);
			}
			// The game tries it again after two hours if a place is empty.
			constexpr std::uint32_t retry = 120;
			result.distance = read<std::uint16_t>(offer + 0x50);
			result.due = created ? read<std::uint32_t>(offer + 0x48) : minute + retry;
			write_job_events(source, economy, company, events, slot, result.due);
			return created;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The jobs of the cargo market are not stored. The game calculates each one from a number, which is also the minute
	// at which it expires. A wanted job is found by trying numbers.
	constexpr int market_batch = 10;

	struct market_job
	{
		std::uint32_t number = 0;
		const std::uint8_t *cargo = nullptr;
		std::uint32_t distance = 0;
		const std::uint8_t *target = nullptr;
	};

	inline int read_market_jobs(const addresses &source, const std::uint8_t *const company, market_job (&result)[market_batch])
	{
		int count = 0;
		for (const std::uint8_t *const offer : read_list(company + 0xA8))
		{
			if (count == market_batch)
			{
				break;
			}
			market_job &job = result[count++];
			job.number = read<std::uint32_t>(offer + 0x48);
			job.cargo = read<const std::uint8_t *>(offer + 0x58);
			job.distance = read<std::uint16_t>(offer + 0x50);
			// The job contains the name of the target.
			using function = const std::uint8_t *(*)(const std::uint8_t *name);
			job.target = reinterpret_cast<function>(source.find_company)(offer + 0x18);
		}
		return count;
	}

	// Calculates the jobs for the numbers that begin with the given one. The company has its own jobs again afterwards
	// if this is the last call. Returns the number of jobs, or -1 if the game is not in the right state.
	inline int try_market_numbers(const addresses &source, std::uint8_t *const company, const std::uint32_t first,
		const bool last, market_job (&result)[market_batch])
	{
		using function = void (*)(std::uint8_t *company, std::uint8_t *economy);
		const auto calculate = reinterpret_cast<function>(source.calculate_market);
		replaced_list numbers;
		__try
		{
			std::uint8_t *const economy = find_economy(source);
			if (!economy || !own_trailer(economy))
			{
				return -1;
			}
			std::uint32_t wanted[market_batch];
			for (int index = 0; index < market_batch; ++index)
			{
				wanted[index] = first + index;
			}
			int count = 0;
			__try
			{
				replace_list(numbers, company + 0x48, wanted, market_batch);
				calculate(company, economy);
				count = read_market_jobs(source, company, result);
			}
			__finally
			{
				restore_list(numbers);
			}
			if (last)
			{
				calculate(company, economy);
			}
			return count;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return -1;
		}
	}

	// Gives the company the number instead of the one that expires first. The game saves the numbers. Returns false
	// if the job is not the expected one, and the company then keeps its numbers.
	inline bool use_market_number(const addresses &source, std::uint8_t *const company, const market_job &expected)
	{
		using function = void (*)(std::uint8_t *company, std::uint8_t *economy);
		const auto calculate = reinterpret_cast<function>(source.calculate_market);
		// The game does not use all numbers if there are only a few kinds of cargo, but always this many.
		constexpr std::uint64_t always_used = 4;
		__try
		{
			std::uint8_t *const economy = find_economy(source);
			auto *const numbers = economy ? read<std::uint32_t *>(company + 0x48) : nullptr;
			const std::uint64_t count = numbers ? (std::min)(read<std::uint64_t>(company + 0x50), always_used) : 0;
			if (count == 0)
			{
				return false;
			}
			std::uint32_t *const replaced = std::min_element(numbers, numbers + count);
			const std::uint32_t before = *replaced;
			*replaced = expected.number;
			calculate(company, economy);
			market_job jobs[market_batch];
			const int found = read_market_jobs(source, company, jobs);
			for (int index = 0; index < found; ++index)
			{
				if (jobs[index].number == expected.number && jobs[index].cargo == expected.cargo
					&& jobs[index].target == expected.target)
				{
					return true;
				}
			}
			*replaced = before;
			calculate(company, economy);
			return false;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// The type of a bus stop, and of the places for its jobs.
	enum class stop_type : std::uint32_t
	{
		regular,
		tourist
	};

	struct job_stop
	{
		bool available = false;
		stop_type type = stop_type::regular;
		// The player has discovered it, so the game shows its lines and trips.
		bool visible = false;
		// Tourist stops can be known everywhere, and are then also offered over longer distances.
		bool famous = false;
		const std::uint8_t *city = nullptr;
		const std::uint8_t *country = nullptr;
		const char *name = nullptr;
		// Whether the traffic drives on the left. Lines do not connect both kinds of countries.
		bool left_side = false;
		// Whether there are places for lines and for trips.
		bool has_lines = false;
		bool has_trips = false;
		item_position position;
	};

	inline object_list job_stops(const std::uint8_t *const economy)
	{
		return read<const std::uint8_t *>(economy + 0x1D58) ? read_list(economy + 0x1D68) : object_list();
	}

	inline job_stop read_job_stop(std::uint8_t *const stop)
	{
		job_stop result;
		std::uint8_t *const item = read<std::uint8_t *>(stop + 0x10);
		const std::uint8_t *const country = read<const std::uint8_t *>(stop + 0x60);
		const std::uint8_t *const sight = read<const std::uint8_t *>(stop + 0x58);
		result.type = read<stop_type>(stop + 0x44);
		result.city = read<const std::uint8_t *>(stop + 0x48);
		const std::uint8_t *const description = read<const std::uint8_t *>(stop + 0x50);
		const bool regular = result.type == stop_type::regular;
		if (!item || !country || !(regular ? result.city : description)
			|| (sight ? read<std::int32_t>(sight + 0x1C) == -1 : !regular))
		{
			return result;
		}
		result.country = country;
		result.name = regular ? city_name(result.city) : read<const char *>(description + 0x18);
		result.visible = stop[0x40] != 0;
		result.famous = sight && sight[0x10] != 0;
		result.left_side = country[0x9A] != 0;
		for (const std::uint8_t *const offer : read_list(stop + 0x70))
		{
			(read<stop_type>(offer + 0x10) == stop_type::regular ? result.has_lines : result.has_trips) = true;
		}
		result.position = read_item_position(item);
		result.available = result.position.available;
		return result;
	}

	// The road to another bus stop, which can contain a ferry.
	struct stop_road
	{
		// The distance in kilometers and the time in minutes with the ferry.
		std::uint32_t distance = 0;
		std::uint32_t minutes = 0;
		std::uint32_t ferry_minutes = 0;
	};

	inline stop_road read_stop_road(const addresses &source, const std::uint8_t *const stop, const std::uint64_t index)
	{
		const std::uint8_t *const entry = read<const std::uint8_t *>(stop + 0x20) + index * stop_target_size;
		stop_road result;
		result.distance = read<std::uint16_t>(entry + 8);
		result.minutes = read<std::uint16_t>(entry + 0x10);
		const std::uint8_t *const ferries = read<const std::uint8_t *>(source.game_pointer) + 0xA00;
		constexpr std::uint16_t none = 0xFFFF;
		constexpr std::size_t ferry_size = 6;
		const std::uint16_t number = read<std::uint16_t>(entry + 0xA);
		if (number != none && number < read<std::uint64_t>(ferries + 0x10))
		{
			const std::uint8_t *const ferry = read<const std::uint8_t *>(ferries + 8) + number * ferry_size;
			result.ferry_minutes = read<std::uint16_t>(ferry);
			result.distance += read<std::uint16_t>(ferry + 4);
		}
		return result;
	}

	// The limits that the game uses for lines and trips.
	struct bus_limits
	{
		// How many stops a line can have at most after its start.
		int stops = 0;
		// The cosine of the largest change of the direction at a stop.
		float direction = 0;
		// In kilometers.
		std::uint32_t shortest_trip = 0;
		std::uint32_t longest_trip = 0;
		std::uint32_t longest_famous_trip = 0;
		// The largest part of the time on ferries in percent.
		std::uint32_t line_ferry = 0;
		std::uint32_t trip_ferry = 0;
	};

	inline bool read_bus_limits(const addresses &source, const std::uint8_t *const economy, bus_limits &result)
	{
		const std::uint8_t *const data = read<const std::uint8_t *>(economy + 0x1D58);
		std::uint8_t *const profile = read<std::uint8_t *>(economy + 0x7C0);
		if (!data || !profile)
		{
			return false;
		}
		const std::uint8_t *const settings = read<const std::uint8_t *>(read<const std::uint8_t *>(profile + 8) + 0x40);
		const std::uint8_t *const skills = read<const std::uint8_t *>(settings + 0x128);
		if (!skills)
		{
			return false;
		}
		using level_function = int (*)(std::uint8_t *skill);
		using limit_function = std::uint32_t (*)(const std::uint8_t *skills, int level);
		std::uint8_t *const skill = profile + 0x10;
		const int level = read<level_function>(read<const std::uint8_t *>(skill) + 0x40)(skill);
		const std::uint32_t allowed = reinterpret_cast<limit_function>(source.stop_limit)(skills, level);
		// The start is a stop as well.
		result.stops = static_cast<int>((std::min)(allowed, read<std::uint32_t>(data + 0x18))) - 1;
		result.direction = read<float>(data + 0x48);
		result.shortest_trip = read<std::uint32_t>(data + 0x4C);
		result.longest_trip = read<std::uint32_t>(data + 0x50);
		result.longest_famous_trip = read<std::uint32_t>(data + 0x54);
		result.line_ferry = read<std::uint32_t>(data + 0x40);
		result.trip_ferry = read<std::uint32_t>(data + 0x44);
		return true;
	}

	// The unique name of a bus stop.
	struct stop_name
	{
		std::uint64_t parts[2]{};
	};

	constexpr int max_line_stops = 16;

	// Whether the job of a bus stop leads to exactly these stops.
	inline bool has_stops(const std::uint8_t *const offer, const stop_name *const names, const int count)
	{
		return read<std::uint64_t>(offer + 0x30) == static_cast<std::uint64_t>(count)
			&& std::memcmp(read<const void *>(offer + 0x28), names, count * sizeof(stop_name)) == 0;
	}

	// Lets a bus stop create a line to the last one of the given stops, or a trip to a single tourist stop and back. The
	// first stop only sees the given ones while it does this, everything else is up to the game. The stops are sorted
	// by their distance. Returns false if the game has not created the job.
	inline bool create_bus_job(const addresses &source, std::uint8_t *const start, std::uint8_t *const *const stops,
		const int count, const stop_type type, created_job &result)
	{
		using generate_function = void (*)(std::uint8_t *stop, std::uint8_t *economy, std::uint32_t minute, std::uint64_t slot);
		using name_function = void (*)(stop_name &result, const std::uint8_t *stop);
		// The game selects the last stop and the number of stops randomly.
		constexpr int attempts = 80;
		static job_events events;
		const bool trip = type == stop_type::tourist;
		const auto generate = reinterpret_cast<generate_function>(source.generate_line);
		const auto read_name = reinterpret_cast<name_function>(source.stop_name);
		replaced_list targets;
		replaced_list next_targets;
		__try
		{
			std::uint8_t *const economy = find_economy(source);
			if (!economy || count < 1 || count > max_line_stops || (trip && count != 1)
				|| !read_job_events(economy, start, events))
			{
				return false;
			}
			std::uint8_t *const last = stops[count - 1];
			alignas(16) std::uint8_t entries[max_line_stops][stop_target_size];
			alignas(16) std::uint8_t return_entry[stop_target_size];
			// A trip also ends at its start.
			stop_name names[max_line_stops + 1];
			const auto copy_target = [](const std::uint8_t *const from, const std::uint8_t *const to, std::uint8_t (&entry)[stop_target_size])
			{
				const std::uint64_t target_count = count_targets(from);
				for (std::uint64_t index = 0; index < target_count; ++index)
				{
					if (read_target(from, index, stop_target_size).object == to)
					{
						std::memcpy(entry, read<const std::uint8_t *>(from + 0x20) + index * stop_target_size, sizeof(entry));
						return true;
					}
				}
				return false;
			};
			std::uint32_t distance = 0;
			for (int index = 0; index < count; ++index)
			{
				read_name(names[index], stops[index]);
				std::uint8_t part[stop_target_size];
				if (!copy_target(start, stops[index], entries[index])
					|| !copy_target(index == 0 ? start : stops[index - 1], stops[index], part))
				{
					return false;
				}
				distance += read<std::uint16_t>(part + 8);
			}
			if (trip && !copy_target(last, start, return_entry))
			{
				return false;
			}
			read_name(names[count], start);
			const int stages = count + (trip ? 1 : 0);

			const object_list offers = read_list(start + 0x70);
			const std::uint32_t minute = economy_minute(economy);
			std::int32_t slot = -1;
			std::uint64_t lowest = ~0ull;
			for (std::uint64_t index = 0; index < offers.count; ++index)
			{
				const std::uint8_t *const offer = offers.items[index];
				if (read<stop_type>(offer + 0x10) != type)
				{
					continue;
				}
				// The game limits how often a stop has the same line.
				const std::uint32_t due = read<std::uint32_t>(offer + 0x110);
				const std::uint64_t cost = has_stops(offer, names, stages) ? 0 : read<std::uint64_t>(offer + 0x30) == 0 ? 1
					: 2ull + (due > minute ? due - minute : 0);
				if (cost < lowest)
				{
					lowest = cost;
					slot = static_cast<std::int32_t>(index);
				}
			}
			if (slot < 0)
			{
				return false;
			}
			const std::uint8_t *const offer = offers.items[slot];
			bool created = false;
			__try
			{
				replace_list(targets, start + 0x20, entries, count);
				// The line ends there, and a trip returns.
				replace_list(next_targets, last + 0x20, return_entry, trip ? 1 : 0);
				for (int attempt = 0; attempt < attempts && !created; ++attempt)
				{
					generate(start, economy, minute, slot);
					created = has_stops(offer, names, stages);
				}
			}
			__finally
			{
				restore_list(next_targets);
				restore_list(targets);
			}
			constexpr std::uint32_t retry = 120;
			result.distance = distance;
			result.due = read<std::uint64_t>(offer + 0x30) > 0 ? read<std::uint32_t>(offer + 0x110) : minute + retry;
			write_job_events(source, economy, start, events, slot, result.due);
			return created;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// --- Jobs for cars ------------------------------------------------------

	// Only ATS has these jobs. They do not belong to the companies. The game has a list of places for offers, and creates each
	// of them from a definition, which contains the cargo, the starts, the targets and the possible vehicles.

	// The place of a company on the map, by which the definitions of the jobs for cars refer to it.
	inline const std::uint8_t *company_item(const std::uint8_t *const company)
	{
		return read<const std::uint8_t *>(company + 0x10);
	}

	// The list of all definitions. Accesses memory without protection, like the other functions up to create_car_job.
	inline std::uint8_t *car_job_list(const addresses &source)
	{
		std::uint8_t *const game = read<std::uint8_t *>(source.game_pointer);
		std::uint8_t *const definitions = game ? read<std::uint8_t *>(game + 0x2FF8) : nullptr;
		return definitions ? definitions + 0x8D0 : nullptr;
	}

	inline std::uint8_t *car_job_generator(const std::uint8_t *const economy)
	{
		return read<std::uint8_t *>(economy + 0x1D48);
	}

	// The game only uses the rating after some jobs, unless it was set.
	inline float courier_rating(const addresses &source, const std::uint8_t *const economy)
	{
		constexpr std::uint32_t needed_jobs = 5;
		const std::uint8_t *const log = read<const std::uint8_t *>(economy + 0x1D40);
		return log && (read<float>(log + 0x44) >= 0 || read<std::uint32_t>(log + 0x40) >= needed_jobs)
			? reinterpret_cast<float (*)(const std::uint8_t *)>(source.courier_rating)(log) : 0;
	}

	struct car_job_data
	{
		// Empty for most of the jobs with cargo.
		const char *name = nullptr;
		// The rating of the player that the job requires.
		float rating = 0;
		// In kilometers, both are included.
		std::uint32_t shortest = 0;
		std::uint32_t longest = 0;
		// Without cargo, the job is to drive the car somewhere.
		object_list cargos;
		// Items of the map, see company_item.
		object_list starts;
		object_list targets;
		// The types of vehicles as numbers.
		object_list vehicles;
	};

	inline car_job_data read_car_job(const std::uint8_t *const economy, const std::uint8_t *const job)
	{
		car_job_data result;
		result.name = read<const char *>(job + 0x18);
		result.rating = read<float>(job + 0xF0);
		result.cargos = read_list(job + 0x40);
		result.vehicles = read_list(job + 0x68);
		result.starts = read_list(job + 0x100);
		result.targets = read_list(job + 0x128);
		// The last tier whose rating is not higher than the one of the job limits the distance.
		const std::uint8_t *const values = read<const std::uint8_t *>(economy + 0x1D50);
		const float *const ratings = values ? read<const float *>(values + 0x68) : nullptr;
		const std::uint32_t *const distances = values ? read<const std::uint32_t *>(values + 0xB8) : nullptr;
		const std::uint64_t count = ratings && distances
			? (std::min)(read<std::uint64_t>(values + 0x70), read<std::uint64_t>(values + 0xC0)) : 0;
		if (count == 0)
		{
			return result;
		}
		std::uint64_t tier = 0;
		for (std::uint64_t index = 0; index < count && result.rating >= ratings[index]; ++index)
		{
			tier = index;
		}
		result.longest = distances[tier];
		const std::uint32_t shortest = read<std::uint32_t>(job + 0xE8);
		const std::uint32_t longest = read<std::uint32_t>(job + 0xEC);
		if (shortest < longest)
		{
			result.longest = (std::min)(result.longest, longest);
			result.shortest = (std::min)(result.longest, shortest);
		}
		return result;
	}

	inline bool have_common_type(const object_list &first, const object_list &second)
	{
		return std::any_of(first.begin(), first.end(), [&second](const std::uint8_t *const type)
			{
				return std::find(second.begin(), second.end(), type) != second.end();
			});
	}

	// Whether one of the companies' own cars can be used for the job. The game lends the player one of them.
	inline bool has_company_car(const std::uint8_t *const generator, const object_list &vehicles)
	{
		constexpr std::size_t car_size = 0x48;
		const std::uint8_t *const cars = read<const std::uint8_t *>(generator + 0x40);
		const std::uint64_t count = cars ? read<std::uint64_t>(generator + 0x48) : 0;
		for (std::uint64_t index = 0; index < count; ++index)
		{
			if (have_common_type(vehicles, read_list(cars + index * car_size + 0x28)))
			{
				return true;
			}
		}
		return false;
	}

	// The types of the player's own car. Empty if there is none.
	inline object_list own_car_types(const addresses &source, const std::uint8_t *const economy)
	{
		// The first two are the truck and the bus.
		constexpr std::uint64_t place = 2;
		const std::uint8_t *const owner = read<const std::uint8_t *>(economy + 0x18);
		const object_list vehicles = owner ? read_list(owner + 0x78) : object_list();
		const std::uint8_t *const entry = vehicles.count > place ? vehicles.items[place] : nullptr;
		const std::uint8_t *const vehicle = entry ? read<const std::uint8_t *>(entry + 0x10) : nullptr;
		const std::uint8_t *const parts = vehicle ? read<const std::uint8_t *>(vehicle + 0x38) : nullptr;
		using function = const std::uint8_t *(*)(const std::uint8_t *type, const std::uint8_t *parts);
		const std::uint8_t *const data = parts
			? reinterpret_cast<function>(source.find_vehicle_part)(source.car_data_type, parts) : nullptr;
		// The array object starts at +0x388.
		return data ? read_list(data + 0x390) : object_list();
	}

	struct created_car_job : created_job
	{
		// The place of the offer.
		std::uint32_t slot = 0;
	};

	inline bool is_car_job_offered(const std::uint8_t *const economy, const std::uint8_t *const job, const created_car_job &wanted)
	{
		const std::uint8_t *const generator = car_job_generator(economy);
		const object_list offers = generator ? read_list(generator + 0x18) : object_list();
		const std::uint8_t *const offer = wanted.slot < offers.count ? offers.items[wanted.slot] : nullptr;
		return offer && read<const std::uint8_t *>(offer + 0x98) == job && read<std::uint32_t>(offer + 0x80) == wanted.due;
	}

	// The place whose offer is replaced: an empty one, or the one that expires next. The other places are for companies in
	// the current city, for discovered companies and for a certain rating.
	inline std::int32_t select_car_place(const object_list &offers, const std::uint32_t minute)
	{
		constexpr std::uint64_t first = 100;
		constexpr std::uint64_t end = 800;
		std::int32_t result = -1;
		std::uint64_t lowest = ~0ull;
		for (std::uint64_t index = first; index < (std::min)(offers.count, end); ++index)
		{
			const std::uint8_t *const offer = offers.items[index];
			const std::uint32_t due = offer ? read<std::uint32_t>(offer + 0x80) : 0;
			const std::uint64_t cost = !offer ? ~0ull : !read<const std::uint8_t *>(offer + 0x98) ? 0
				: 1ull + (due > minute ? due - minute : 0);
			if (cost < lowest)
			{
				lowest = cost;
				result = static_cast<std::int32_t>(index);
			}
		}
		return result;
	}

	// Lets the game create a job for a car. It only sees the given job with one cargo, start and target while it does this,
	// everything else is up to the game. The cargo is null for a job without one. Returns false if the game has not created
	// the job.
	inline bool create_car_job(const addresses &source, std::uint8_t *const job, const std::uint8_t *const cargo,
		const std::uint8_t *const start, const std::uint8_t *const target, created_car_job &result)
	{
		using generate_function = void (*)(std::uint8_t *generator, std::uint8_t *economy, std::uint64_t slot);
		using remove_function = void (*)(std::uint8_t *queue, std::uint8_t *generator, std::uint32_t slot);
		const auto generate = reinterpret_cast<generate_function>(source.generate_car_job);
		const auto remove = reinterpret_cast<remove_function>(source.remove_place_events);
		replaced_list jobs;
		replaced_list cargos;
		replaced_list starts;
		replaced_list targets;
		__try
		{
			std::uint8_t *const economy = find_economy(source);
			std::uint8_t *const generator = economy ? car_job_generator(economy) : nullptr;
			std::uint8_t *const list = generator ? car_job_list(source) : nullptr;
			const std::uint8_t *const start_item = list ? company_item(start) : nullptr;
			const std::uint8_t *const target_item = list ? company_item(target) : nullptr;
			if (!start_item || !target_item)
			{
				return false;
			}
			const object_list offers = read_list(generator + 0x18);
			const std::int32_t slot = select_car_place(offers, economy_minute(economy));
			if (slot < 0)
			{
				return false;
			}
			const std::uint8_t *const offer = offers.items[slot];
			std::uint8_t *const queue = read<std::uint8_t *>(economy + 0x168);
			const std::uint8_t *const job_entry[] = {job};
			const std::uint8_t *const cargo_entry[] = {cargo};
			const std::uint8_t *const start_entry[] = {start_item};
			const std::uint8_t *const target_entry[] = {target_item};
			bool created = false;
			__try
			{
				replace_list(jobs, list, job_entry, 1);
				if (cargo)
				{
					replace_list(cargos, job + 0x40, cargo_entry, 1);
				}
				replace_list(starts, job + 0x100, start_entry, 1);
				replace_list(targets, job + 0x128, target_entry, 1);
				// The game adds the event at which the offer is replaced.
				remove(queue, generator, slot);
				generate(generator, economy, slot);
				created = read<const std::uint8_t *>(offer + 0x98) == job && read<const std::uint8_t *>(offer + 0xA0) == cargo;
			}
			__finally
			{
				restore_list(jobs);
				restore_list(cargos);
				restore_list(starts);
				restore_list(targets);
			}
			if (!created)
			{
				// The place gets any other offer.
				remove(queue, generator, slot);
				generate(generator, economy, slot);
				return false;
			}
			result.slot = static_cast<std::uint32_t>(slot);
			result.distance = read<std::uint16_t>(offer + 0x90);
			result.due = read<std::uint32_t>(offer + 0x80);
			return true;
		}
		__except (GetExceptionCode() == EXCEPTION_ACCESS_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
		{
			return false;
		}
	}

	// --- Lists of jobs ------------------------------------------------------

	// Finds what is needed to open a list of jobs of the game and to filter it. Requires the addresses found by
	// find_workshop_addresses.
	inline bool find_job_list_addresses(const HMODULE module, addresses &result)
	{
		// The player has clicked a city on the map of the list.
		static constexpr int city_click_pattern[] = {
			0x40, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0x05, any, any, any, any, 0x48, 0x8B, 0xD9, 0x48, 0x83,
			0xB8, 0xC8, 0x02, 0x00, 0x00, 0x00, 0x75, any, 0x48, 0x83, 0xB8, 0xE0, 0x02, 0x00, 0x00, 0x00, 0x75, any,
			0x4C, 0x8B, 0xC2, 0x48, 0x8D, 0x4C, 0x24, 0x40, 0x8B, 0x52, 0x0C, 0xE8, any, any, any, any, 0x48, 0x8D,
			0x4C, 0x24, 0x40, 0xE8, any, any, any, any, 0x48, 0x8B, 0x4B, 0x10, 0xBA, 0x7F, 0x01, 0x00, 0x00, 0xC6,
			0x83, 0x7A, 0x05, 0x00, 0x00, 0x01, 0xC6, 0x83, 0x78, 0x05, 0x00, 0x00, 0x01, 0xE8, any, any, any, any,
			0x48, 0x85, 0xC0, 0x74, any, 0x4C, 0x8B, 0x00, 0xB2, 0x01};
		// The button that clears the text of the search.
		static constexpr int clear_search_pattern[] = {
			0x48, 0x8B, 0x4B, 0x10, 0xBA, 0x92, 0x01, 0x00, 0x00, 0xE8, any, any, any, any, 0x48, 0x8B, 0xE8, 0x48,
			0x8B, 0x88, 0x00, 0x02, 0x00, 0x00, 0x80, 0x39, 0x00, 0x0F, 0x84, any, any, any, any, 0x45, 0x33, 0xC0,
			0x48, 0x8D, 0x15, any, any, any, any, 0x48, 0x8B, 0xC8, 0xE8, any, any, any, any, 0x48, 0x8B, 0x4B,
			0x10, 0x45, 0x33, 0xC9, 0x48, 0x8B, 0xD5, 0x4C, 0x8B, 0x11, 0x45, 0x8D, 0x41, 0x07, 0x41, 0xFF, 0x92, 0x88,
			0x00, 0x00, 0x00};
		// The number of the shown jobs, to turn the pages.
		static constexpr int job_count_pattern[] = {
			0x48, 0x8B, 0x8B, 0xB0, 0x02, 0x00, 0x00, 0x48, 0xB8, 0xCD, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0xCC, 0x48,
			0xF7, 0xE1, 0x48, 0xC1, 0xEA, 0x02, 0x48, 0x8D, 0x04, 0x92, 0x48, 0x2B, 0xC8, 0x33, 0xC0, 0x48, 0x85, 0xC9,
			0x0F, 0x95, 0xC0, 0x48, 0x8D, 0x0C, 0x10, 0x8B, 0x93, 0x18, 0x03, 0x00, 0x00, 0xFF, 0xC2, 0x48, 0x3B, 0xD1,
			0x0F, 0x83, any, any, any, any};
		// The open screens and their handlers.
		static constexpr int open_screens_pattern[] = {
			0x4C, 0x8B, 0x47, 0x70, 0x33, 0xD2, 0x4D, 0x85, 0xC0, 0x0F, 0x84, any, any, any, any, 0x49, 0x3B, 0xD0,
			0x73, any, 0x48, 0x8B, 0x47, 0x68, 0x48, 0x8B, 0x04, 0xD0, 0x48, 0x8B, 0x80, 0x40, 0x03, 0x00, 0x00, 0x48,
			0x8B, 0x48, 0x58, 0x80, 0xB9, 0xF0, 0x00, 0x00, 0x00, 0x00};
		code_section section;
		if (!result.screens_pointer || !find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const city = find_unique(section, city_click_pattern);
		const std::uint8_t *const clear = find_unique(section, clear_search_pattern);
		if (!city || !clear || !find_unique(section, job_count_pattern) || !find_unique(section, open_screens_pattern)
			|| resolve_relative(city + 9) != result.screens_pointer || resolve_relative(city + 86) != resolve_relative(clear + 10))
		{
			return false;
		}
		result.select_job_city = city;
		result.find_control = resolve_relative(clear + 10);
		result.set_control_text = resolve_relative(clear + 47);
		return true;
	}

	// Opens the first of the lists that is not locked, for example because the player has no truck.
	inline bool open_job_list(const addresses &source, const std::initializer_list<const char *> &screens)
	{
		return source.select_job_city && protect_reading([&]
		{
			return std::any_of(screens.begin(), screens.end(),
				[&source](const char *const &screen) { return open_game_screen(source, &screen); });
		});
	}

	// Shows only the jobs that start in the city and contain the text, for example the name of the cargo. Returns false
	// as long as the list is not ready. The list is filtered in the same way as by the player.
	inline bool filter_job_list(const addresses &source, const std::uint8_t *const city, const char *const text)
	{
		return protect_reading([&]
		{
			const std::uint8_t *const screens = read<const std::uint8_t *>(source.screens_pointer);
			if (!screens)
			{
				return false;
			}
			for (std::uint8_t *const page : read_list(screens + 0x68))
			{
				std::uint8_t *const handler = page ? read<std::uint8_t *>(page + 0x340) : nullptr;
				// Only the lists of jobs have this function. The other screens are not touched.
				if (!handler || read<const std::uint8_t *>(read<const std::uint8_t *>(handler) + 0x1C0) != source.select_job_city)
				{
					continue;
				}
				std::uint8_t *const root = read<std::uint8_t *>(handler + 0x10);
				if (!root || read<std::uint64_t>(handler + 0x2B0) == 0)
				{
					return false;
				}
				constexpr std::uint64_t search_field = 0x192;
				std::uint8_t *const field =
					reinterpret_cast<std::uint8_t *(*)(std::uint8_t *, std::uint64_t)>(source.find_control)(root, search_field);
				if (!field)
				{
					return false;
				}
				if (city)
				{
					reinterpret_cast<void (*)(std::uint8_t *, const std::uint8_t *)>(source.select_job_city)(handler, city);
				}
				reinterpret_cast<void (*)(std::uint8_t *, const char *const *, bool)>(source.set_control_text)(field, &text, false);
				// The event of a changed text.
				constexpr std::uint32_t text_changed = 7;
				using function = void (*)(std::uint8_t *root, std::uint8_t *field, std::uint32_t event, void *data);
				read<function>(read<const std::uint8_t *>(root) + 0x88)(root, field, text_changed, nullptr);
				return true;
			}
			return false;
		});
	}
	// --- Selection on the world map -----------------------------------------

	// Finds what is needed to select a place on the map of the game. Requires the addresses found by find_job_list_addresses.
	inline bool find_map_selection_addresses(const HMODULE module, addresses &result)
	{
		// The function of the world map that handles its events.
		static constexpr int event_pattern[] = {
			0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74, 0x24, 0x10, 0x55, 0x57, 0x41, 0x54, 0x41, 0x56, 0x41,
			0x57, 0x48, 0x8B, 0xEC, 0x48, 0x83, 0xEC, 0x70, 0x41, 0x8D, 0x40, 0xFF, 0x49, 0x8B, 0xD9, 0x45, 0x8B,
			0xF8, 0x4C, 0x8B, 0xF2, 0x48, 0x8B, 0xF9, 0x83, 0xF8, 0x11, 0x0F, 0x87};
		// The part of it that sets a waypoint after a click, with the position of the mouse in the event.
		static constexpr int click_pattern[] = {
			0xB8, 0xA7, 0xA6, 0x59, 0x8F, 0x45, 0x33, 0xE4, 0x49, 0x39, 0x01, 0x0F, 0x85, any, any, any, any, 0x4D,
			0x39, 0x61, 0x08, 0x0F, 0x85, any, any, any, any, 0x4D, 0x39, 0x61, 0x10, 0x0F, 0x85, any, any, any, any,
			0xF3, 0x41, 0x0F, 0x10, 0x51, 0x20, 0x48, 0x8B, 0xCF, 0xF3, 0x41, 0x0F, 0x10, 0x49, 0x1C};
		// The part of it that recognizes the symbols on the map by their numbers.
		static constexpr int symbols_pattern[] = {
			0x4C, 0x8B, 0x87, 0x98, 0xD5, 0x01, 0x00, 0x48, 0x8D, 0x8F, any, any, any, any, 0x4D, 0x85, 0xC0, 0x74,
			any, 0x8B, 0x47, 0x14, 0x41, 0x8B, 0x56, 0x14, 0xFF, 0xC0, 0x3B, 0xD0, 0x72, any, 0xFF, 0xC8, 0x41, 0x03,
			0xC0, 0x3B, 0xC2};
		// The beginning of the function that handles the events of the screen with the map.
		static constexpr int screen_pattern[] = {
			0x41, 0x83, 0xF8, 0x05, 0x0F, 0x84, any, any, any, any, 0x41, 0x83, 0xF8, 0x10, 0x0F, 0x85, any, any, any,
			any, 0x4C, 0x8B, 0x59, 0x10, 0xBA, 0xA0, 0x86, 0x01, 0x00, 0x49, 0x8B, 0xCB, 0xE8, any, any, any, any,
			0xBA, 0xA0, 0x86, 0x01, 0x00, 0x48, 0x8B, 0x88, 0x98, 0x00, 0x00, 0x00, 0xE8, any, any, any, any, 0xBA,
			0x99, 0x02, 0x00, 0x00};
		// Calculates the position in the world for a position on the screen.
		static constexpr int position_pattern[] = {
			0x40, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x8B, 0xDA, 0x4C, 0x8D, 0x49, 0x18, 0x48, 0x8D, 0x54, 0x24,
			0x20, 0xE8, any, any, any, any, 0x80, 0x3D, any, any, any, any, 0x00, 0x74, any, 0xF3, 0x0F, 0x10, 0x54,
			0x24, 0x20};
		// A screen is closed with the key for it.
		static constexpr int close_pattern[] = {
			0x80, 0xBB, 0x94, 0x01, 0x00, 0x00, 0x00, 0x75, any, 0x48, 0x8B, 0x05, any, any, any, any, 0x48, 0x8B,
			0x88, 0x30, 0x01, 0x00, 0x00, 0x48, 0x85, 0xC9, 0x0F, 0x84, any, any, any, any, 0xE8, any, any, any, any,
			0x84, 0xC0, 0x0F, 0x84, any, any, any, any, 0x48, 0x8B, 0x43, 0x10, 0xF7, 0x80, 0xD8, 0x00, 0x00, 0x00,
			0x00, 0x01, 0x00, 0x00, 0x0F, 0x85, any, any, any, any, 0x48, 0x8B, 0x03, 0x48, 0x8B, 0xCB, 0xFF, 0x90,
			0x98, 0x01, 0x00, 0x00, 0xB0, 0x01};
		code_section section;
		if (!result.open_screen || !result.find_control || !find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const event = find_unique(section, event_pattern);
		const std::uint8_t *const click = find_unique(section, click_pattern);
		const std::uint8_t *const symbols = find_unique(section, symbols_pattern);
		const std::uint8_t *const screen = find_unique(section, screen_pattern);
		const std::uint8_t *const position = find_unique(section, position_pattern);
		const std::uint8_t *const close = find_unique(section, close_pattern);
		constexpr std::size_t function_size = 0x900;
		if (!event || !click || !symbols || !screen || !position || !close || click < event || symbols < event
			|| click > event + function_size || symbols > event + function_size
			|| resolve_relative(screen + 33) != result.find_control || resolve_relative(close + 12) != result.screens_pointer)
		{
			return false;
		}
		constexpr std::ptrdiff_t screen_offset = 0x27;
		result.map_event = event;
		result.map_screen_event = screen - screen_offset;
		result.map_position = position;
		return true;
	}

	using map_event_function = bool (*)(std::uint8_t *map, std::uint8_t *source, std::uint32_t event, const void *data);

	inline bool open_world_map(const addresses &source)
	{
		return source.map_event && protect_reading([&]
		{
			const char *const screen = "screen.map";
			return open_game_screen(source, &screen);
		});
	}

	// Returns the map of the open screen with the world map, or null. The handler of this screen is needed to close it.
	inline std::uint8_t *find_world_map(const addresses &source, std::uint8_t *&handler)
	{
		std::uint8_t *result = nullptr;
		handler = nullptr;
		const bool finished = protect_reading([&]
		{
			const std::uint8_t *const screens = read<const std::uint8_t *>(source.screens_pointer);
			if (!screens)
			{
				return false;
			}
			for (std::uint8_t *const page : read_list(screens + 0x68))
			{
				std::uint8_t *const candidate = page ? read<std::uint8_t *>(page + 0x340) : nullptr;
				if (!candidate || read<const std::uint8_t *>(read<const std::uint8_t *>(candidate) + 0x68) != source.map_screen_event)
				{
					continue;
				}
				// The map is in a part of the screen that has the same number.
				constexpr std::uint64_t map_number = 100000;
				const auto find = reinterpret_cast<std::uint8_t *(*)(std::uint8_t *, std::uint64_t)>(source.find_control);
				std::uint8_t *const root = read<std::uint8_t *>(candidate + 0x10);
				std::uint8_t *const part = root ? find(root, map_number) : nullptr;
				std::uint8_t *const content = part ? read<std::uint8_t *>(part + 0x98) : nullptr;
				std::uint8_t *const map = content ? find(content, map_number) : nullptr;
				if (map)
				{
					result = map;
					handler = candidate;
				}
			}
			return true;
		});
		return finished ? result : nullptr;
	}

	// The map calls the given function for its events. All other maps keep the table of the game.
	inline bool replace_map_event(const addresses &source, std::uint8_t *const map, map_table &table,
		const map_event_function function)
	{
		constexpr std::size_t event_offset = 0x88;
		return protect_reading([&]
		{
			const std::uint8_t *const original = read<const std::uint8_t *>(map);
			if (read<const std::uint8_t *>(original + event_offset) != source.map_event)
			{
				return false;
			}
			std::memcpy(table.entries, original - sizeof(void *), sizeof(table.entries));
			table.entries[1 + event_offset / sizeof(void *)] = reinterpret_cast<const void *>(function);
			table.original = original;
			InterlockedExchangePointer(reinterpret_cast<void **>(map), table.entries + 1);
			return true;
		});
	}

	// Returns whether the event is a click on the map or on one of its symbols, with the position in the world.
	inline bool read_map_click(const addresses &source, std::uint8_t *const map, const std::uint8_t *const control,
		const std::uint32_t event, const void *const data, float &x, float &y)
	{
		constexpr std::uint32_t symbol_clicked = 5;
		constexpr std::uint32_t input = 0x10;
		return protect_reading([&]
		{
			float position[2]{};
			if (event == input && data)
			{
				// The names of the actions for the mouse and for a game controller.
				constexpr std::uint64_t select = 0x8F59A6A7;
				constexpr std::uint64_t select_focused = 0x7412C47A6727;
				const auto *const values = static_cast<const std::uint8_t *>(data);
				const std::uint64_t action = read<std::uint64_t>(values);
				if ((action != select && action != select_focused) || read<std::uint64_t>(values + 8) || read<std::uint64_t>(values + 16))
				{
					return false;
				}
				std::memcpy(position, values + 0x1C, sizeof(position));
			}
			else if (event == symbol_clicked && control)
			{
				// The symbols have the numbers after the one of the map.
				const std::uint32_t number = read<std::uint32_t>(control + 0x14);
				const std::uint32_t first = read<std::uint32_t>(map + 0x14) + 1;
				if (number < first || number - first >= read<std::uint64_t>(map + 0x1D598))
				{
					return false;
				}
				const auto area = read<widget_area>(control + 0x18);
				position[0] = (area.left + area.right) / 2;
				position[1] = (area.bottom + area.top) / 2;
			}
			else
			{
				return false;
			}
			float world[3]{};
			reinterpret_cast<float *(*)(std::uint8_t *, float *, const float *)>(source.map_position)(map, world, position);
			x = world[0];
			y = world[2];
			return true;
		});
	}

	// Goes back from the screen, like the player with the key for it.
	inline void close_screen(std::uint8_t *const handler)
	{
		protect_reading([&]
		{
			reinterpret_cast<void (*)(std::uint8_t *)>(read<std::uint8_t *>(read<const std::uint8_t *>(handler) + 0x198))(handler);
			return true;
		});
	}

	// The functions of the game that create and update a map in its own windows on the screen.
	struct navi_functions
	{
		// Pointer to the user interface, and the function that searches its shown windows by their names.
		const std::uint8_t *interface_pointer = nullptr;
		const std::uint8_t *find_window = nullptr;
		const std::uint8_t *find_control = nullptr;
		// The list of the systems for new objects, and the index of the one that is used.
		const std::uint8_t *systems = nullptr;
		const std::uint8_t *system_index = nullptr;
		const std::uint8_t *create_map = nullptr;
		const std::uint8_t *create_text = nullptr;
		const std::uint8_t *set_text = nullptr;
		// Adds a control to the children of a window, and prepares it as a part of this window.
		const std::uint8_t *insert_control = nullptr;
		const std::uint8_t *attach_control = nullptr;
		// The functions of the navigation that the game itself shows on the screen.
		const std::uint8_t *set_up_map = nullptr;
		const std::uint8_t *update_map = nullptr;
	};

	// Requires the addresses found by find_addresses.
	inline bool find_navi_addresses(const HMODULE module, const addresses &source, navi_functions &result)
	{
		// Searches a window by its name, and the list of the shown windows.
		static constexpr int window_pattern[] = {
			0x45, 0x33, 0xC9, 0x48, 0x8B, 0x0D, any, any, any, any, 0xE8, any, any, any, any, 0x48,
			0x85, 0xC0, 0x74, 0x0E, 0x8B, 0x48, 0x08};
		static constexpr int window_list_pattern[] = {
			0x4C, 0x8D, 0x9E, 0xD8, 0x00, 0x00, 0x00, 0x49, 0x8B, 0x03, 0x4C, 0x3B, 0xD8, 0x0F, 0x84, any,
			any, any, any, 0x49, 0x8B, 0x1E};
		// Sets up the map of the navigation on the screen for a step of the zoom.
		static constexpr int setup_pattern[] = {
			0x48, 0x8B, 0x3D, any, any, any, any, 0x48, 0x8B, 0xE9, 0x44, 0x8B, 0xCA, 0x8B, 0x51, 0x10,
			0x44, 0x89, 0x49, 0x28, 0x81, 0xC2, 0xBC, 0x02, 0x00, 0x00, 0x48, 0x8B, 0x49, 0x08, 0x48, 0x8B,
			0x9F, 0x98, 0x00, 0x00, 0x00, 0xE8, any, any, any, any, 0x4A, 0x8D, 0x14, 0xCD};
		// Handles the messages for this navigation. The message 0 updates the position of the map.
		static constexpr int message_pattern[] = {
			0x48, 0x8B, 0x02, 0x48, 0x85, 0xC0, 0x0F, 0x84, any, any, any, any, 0x48, 0x83, 0xE8, 0x01,
			0x0F, 0x84, any, any, any, any, 0x48, 0x83, 0xE8, 0x01};
		static constexpr int update_pattern[] = {
			0x8B, 0x51, 0x10, 0x48, 0x8B, 0x49, 0x08, 0x81, 0xC2, 0xBC, 0x02, 0x00, 0x00, 0x4C, 0x8B, 0x15,
			any, any, any, any, 0x4C, 0x8B, 0x0D, any, any, any, any, 0xE8, any, any, any, any,
			0x48, 0x8B, 0xD8, 0x48, 0x85, 0xC0};
		// Creates the window and the map of the cabin. The plugin does the same for its map.
		static constexpr int system_pattern[] = {
			0x8B, 0x05, any, any, any, any, 0x4C, 0x8B, 0xF1, 0x83, 0xF8, 0x04, 0x0F, 0x84, any, any,
			any, any, 0x48, 0x8D, 0x35, any, any, any, any, 0x48, 0x8B, 0x0C, 0xC6, 0x48, 0x85, 0xC9,
			0x0F, 0x84, any, any, any, any, 0xE8, any, any, any, any, 0x41, 0xBF, 0x01, 0x00, 0x00,
			0x20};
		static constexpr int create_pattern[] = {
			0xE8, any, any, any, any, 0x48, 0x8B, 0xF0, 0x48, 0x85, 0xC0, 0x74, 0x19, 0x48, 0x8D, 0x48,
			0x08};
		static constexpr int insert_pattern[] = {
			0x49, 0x8B, 0x9E, 0x78, 0x15, 0x00, 0x00, 0x4C, 0x8D, 0x45, 0x77, 0x48, 0x8B, 0xCB, 0x48, 0x89,
			0x75, 0x77, 0x48, 0x8B, 0x53, 0x78, 0x48, 0xFF, 0xCA, 0xE8, any, any, any, any, 0x48, 0x8B,
			0xD0, 0x48, 0x8B, 0xCB, 0xE8, any, any, any, any, 0x48, 0x8B, 0x5D, 0x77};
		static constexpr int load_pattern[] = {
			0x49, 0x8B, 0x8E, 0x78, 0x15, 0x00, 0x00, 0x48, 0x8B, 0x01, 0xFF, 0x50, 0x60, 0x49, 0x8B, 0x8E,
			0x78, 0x15, 0x00, 0x00, 0xB2, 0x01, 0x48, 0x8B, 0x01, 0xFF, 0x90, 0xD8, 0x00, 0x00, 0x00};
		static constexpr int area_pattern[] = {
			0x48, 0x8B, 0x01, 0xBA, 0x01, 0x00, 0x00, 0x00, 0x44, 0x0F, 0x11, 0x41, 0x18, 0xFF, 0x90, 0xF8,
			0x00, 0x00, 0x00, 0x49, 0x8B, 0x8E, 0x80, 0x15, 0x00, 0x00, 0xB2, 0x01, 0x48, 0x8B, 0x01};
		// Sets the initial values of a text.
		static constexpr int text_pattern[] = {
			0x48, 0x8D, 0x05, any, any, any, any, 0x4C, 0x8D, 0x05, any, any, any, any, 0x4C, 0x89,
			0x01, 0x48, 0x89, 0x81, 0x08, 0x01, 0x00, 0x00, 0x48, 0x8D, 0x05, any, any, any, any, 0x48,
			0x89, 0x81, 0x00, 0x01, 0x00, 0x00, 0x48, 0x8B, 0xC1, 0x48, 0x89, 0x91, 0xF8, 0x00, 0x00, 0x00};
		static constexpr std::uint8_t text_code[] = {0x40, 0x53, 0x48, 0x83, 0xEC, 0x20};
		static constexpr int set_text_pattern[] = {
			0x40, 0x53, 0x48, 0x83, 0xEC, 0x40, 0x4C, 0x8B, 0x02, 0x48, 0x8B, 0xD9, 0x48, 0x8B, 0x41, 0x08,
			0x49, 0x3B, 0xC0, 0x74, 0x46, 0x48, 0x8D, 0x0D, any, any, any, any, 0x33, 0xD2, 0x48, 0x3B,
			0xC1};
		// Read the layer and the number of a control, and whether it is shown.
		static constexpr int layer_pattern[] = {
			0x0F, 0xBF, 0x52, 0x38, 0x48, 0x8B, 0xE9, 0x4C, 0x89, 0x6C, 0x24, 0x60, 0x45, 0x0F, 0xB6, 0xE8,
			0x41, 0xB0, 0x01};
		static constexpr int number_pattern[] = {
			0x48, 0x8B, 0x03, 0x8B, 0x50, 0x14, 0x48, 0x3B, 0xD6, 0x75, 0x0D, 0x8B, 0x48, 0x64, 0xC1, 0xE9,
			0x03, 0xF6, 0xD1, 0xF6, 0xC1, 0x01, 0x75, 0x32};
		static constexpr int shown_pattern[] = {
			0x44, 0x8B, 0x41, 0x60, 0x44, 0x0F, 0xB6, 0xF2, 0x41, 0xC1, 0xE8, 0x1B, 0x48, 0x8B, 0xF9, 0x41,
			0x83, 0xE0, 0x01, 0x41, 0x3A, 0xD0, 0x75, 0x0F};
		// Use the size of the screen in the units of a window, and the distance of this window from the left edge.
		static constexpr int size_pattern[] = {
			0x8B, 0x83, 0xDC, 0x02, 0x00, 0x00, 0x0F, 0x57, 0xF6, 0x8B, 0x35, any, any, any, any, 0x8B,
			0x2D, any, any, any, any, 0xF3, 0x0F, 0x10, 0x83, 0xE4, 0x02, 0x00, 0x00, 0xF3, 0x44, 0x0F,
			0x10, 0x05, any, any, any, any, 0x0F, 0xB6, 0x3D, any, any, any, any, 0xF3, 0x0F, 0x10,
			0x3D, any, any, any, any, 0x89, 0x05, any, any, any, any, 0x8B, 0x83, 0xE0, 0x02, 0x00,
			0x00};
		static constexpr int distance_pattern[] = {
			0xF3, 0x0F, 0x11, 0x05, any, any, any, any, 0x88, 0x05, any, any, any, any, 0x84, 0xC0,
			0x74, 0x0A, 0xF3, 0x0F, 0x10, 0x83, 0xE8, 0x02, 0x00, 0x00, 0xEB, 0x03, 0x0F, 0x57, 0xC0, 0x48,
			0x8B, 0x8B, 0x40, 0x03, 0x00, 0x00};
		code_section section;
		if (!find_code_section(module, section) || !are_children_supported(section) || !find_unique(section, load_pattern)
			|| !find_unique(section, area_pattern) || !find_unique(section, layer_pattern)
			|| !find_unique(section, number_pattern) || !find_unique(section, shown_pattern)
			|| !find_unique(section, size_pattern) || !find_unique(section, distance_pattern))
		{
			return false;
		}
		const std::uint8_t *const window = find_unique(section, window_pattern);
		const std::uint8_t *const window_list = find_unique(section, window_list_pattern);
		const std::uint8_t *const setup = find_unique(section, setup_pattern);
		const std::uint8_t *const message = find_unique(section, message_pattern);
		const std::uint8_t *const update = find_unique(section, update_pattern);
		const std::uint8_t *const system = find_unique(section, system_pattern);
		const std::uint8_t *const create = find_unique(section, create_pattern);
		const std::uint8_t *const insert = find_unique(section, insert_pattern);
		const std::uint8_t *const text = find_unique(section, text_pattern);
		const std::uint8_t *const set_text = find_unique(section, set_text_pattern);
		if (!window || !window_list || !setup || !message || !update || !system || !create || !insert || !text || !set_text
			|| resolve_relative(window + 11) != window_list - 0xB8 || resolve_relative(setup + 3) != source.game_pointer
			|| resolve_relative(update + 28) != resolve_relative(setup + 38) || resolve_relative(message + 8) != update
			|| create != system + 0xD1 || insert != create + 0x64
			|| std::memcmp(text - 0x2D, text_code, sizeof(text_code)) != 0)
		{
			return false;
		}
		result.interface_pointer = resolve_relative(window + 6);
		result.find_window = resolve_relative(window + 11);
		result.find_control = resolve_relative(setup + 38);
		result.system_index = resolve_relative(system + 2);
		result.systems = resolve_relative(system + 21);
		result.create_map = resolve_relative(create + 1);
		result.create_text = text - 0x2D;
		result.set_text = set_text;
		result.insert_control = resolve_relative(insert + 26);
		result.attach_control = resolve_relative(insert + 37);
		result.set_up_map = setup - 0x1D;
		result.update_map = message - 0x31;
		return true;
	}

	struct navi_view
	{
		// A part of the screen, from 0 to 1, with the origin in the lower left corner.
		widget_area area;
		// The opacity of the background, from 0 to 1.
		float background = 1;
		// The distance of the camera, relative to the one of the game.
		float distance = 1;
		// The heights of the longest and of the shortest map with the same width, relative to this one. All of them have the same inclination
		// and size of the content, so that a longer map shows more roads.
		float longest = 1;
		float shortest = 1;
		// The vehicle is closer to the lower edge, and the road ahead is larger.
		bool improved = false;
	};

	// The tangent of half the angle that the game sees from the lower to the upper edge of a map.
	inline float navi_half_height(const float width, const float height)
	{
		constexpr float widest_ratio = 4.0f / 3;
		constexpr float wide_height = 0.6293247f;
		constexpr float narrow_width = 0.8390996f;
		return width >= height * widest_ratio ? wide_height : narrow_width * height / width;
	}

	// Where the camera of a map looks at.
	inline void read_navi_direction(const std::uint8_t *const map, float (&result)[3])
	{
		float rotation[4];
		std::memcpy(rotation, map + 0x1D0, sizeof(rotation));
		const float w = rotation[0], x = rotation[1], y = rotation[2], z = rotation[3];
		result[0] = -2 * (x * z + w * y);
		result[1] = -2 * (y * z - w * x);
		result[2] = 2 * (x * x + y * y) - 1;
	}

	// Moves the camera forward, so that the vehicle is closer to the lower edge. The camera is then also closer to the vehicle and the
	// road ahead. The game places the vehicle in the center and moves the camera back there for each update. The distance
	// from the lower edge is the same for all lengths, so that the vehicle does not move when the length is changed. The camera is higher
	// for longer maps, so that the content next to the vehicle has the same width as in the shortest one. The inclination does not change, so the upper edge stays below the horizon. The steps 2 and 3 are shown from above and can have the north at the top, where
	// the road ahead can be in any direction. Accesses memory without protection.
	inline void advance_navi_camera(std::uint8_t *const map, const float width, const float height, const float shortest)
	{
		constexpr std::uint32_t last_inclined_step = 1;
		// The distance of the vehicle from the lower edge, as a part of the height of the shortest map.
		static constexpr float vehicle_height = 0.2f;
		if (width <= 0 || height <= 0 || read<std::uint32_t>(map + 0x1E8) > last_inclined_step)
		{
			return;
		}
		float direction[3];
		read_navi_direction(map, direction);
		const float forward = std::hypot(direction[0], direction[2]);
		const float down = -direction[1];
		if (!(forward > 0.001f && down > 0.001f))
		{
			return;
		}
		const float inclination = std::atan2(down, forward);
		const float distance = read<float>(map + 0x1E0);
		// The angle between the center and the vehicle. The distance from the lower edge is a part of the height of the map.
		const auto angle = [width](const float map_height, const float edge_distance)
		{
			return std::atan((1 - 2 * edge_distance) * navi_half_height(width, map_height));
		};
		// How far the vehicle is in front of the camera for each meter of the height of the camera.
		const auto depth = [inclination](const float vehicle_angle)
		{
			return std::cos(vehicle_angle) / std::sin(inclination + vehicle_angle);
		};
		const float vehicle_angle = angle(height, vehicle_height * shortest);
		const float camera_height = down * distance * depth(angle(height * shortest, vehicle_height)) / depth(vehicle_angle);
		const float behind = camera_height * std::cos(inclination + vehicle_angle) / std::sin(inclination + vehicle_angle);
		float position[3];
		std::memcpy(position, map + 0x1A8, sizeof(position));
		position[0] += direction[0] * distance - direction[0] / forward * behind;
		position[1] += camera_height - down * distance;
		position[2] += direction[2] * distance - direction[2] / forward * behind;
		std::memcpy(map + 0x1A8, position, sizeof(position));
	}

	// The game sees a larger angle of the height if the map is less wide than 4:3. With the usual inclination of the camera, the
	// map would then reach up to the horizon and show distant symbols there, for example the flag of the destination. The camera
	// is therefore turned down around the point that it looks at, until the upper edge is as far below the horizon as in a wide map.
	// Shorter maps are inclined like the longest one, so that a longer map shows more roads instead of the same ones stretched.
	// Accesses memory without protection.
	inline void incline_navi_camera(std::uint8_t *const map, const float width, const float height, const float longest)
	{
		constexpr float widest_ratio = 4.0f / 3;
		constexpr float degree = 3.14159265f / 180;
		// The one of the steps 0 and 1. The other ones are shown from above.
		constexpr float usual_inclination = 40 * degree;
		if (width <= 0 || height <= 0 || width >= height * widest_ratio)
		{
			return;
		}
		const float inclination = (std::min)(usual_inclination + std::atan(navi_half_height(width, height * longest))
			- std::atan(navi_half_height(widest_ratio, 1)),
			90 * degree);
		float position[3];
		float rotation[4];
		std::memcpy(position, map + 0x1A8, sizeof(position));
		std::memcpy(rotation, map + 0x1D0, sizeof(rotation));
		const float distance = read<float>(map + 0x1E0);
		float before[3];
		read_navi_direction(map, before);
		const float turn = inclination - std::asin((std::max)(-1.0f, (std::min)(-before[1], 1.0f)));
		// Nothing to do for the view from above, or if the camera was already turned.
		if (!(turn > 0.001f))
		{
			return;
		}
		const float c = std::cos(turn / 2);
		const float s = std::sin(turn / 2);
		const float w = rotation[0], x = rotation[1], y = rotation[2], z = rotation[3];
		rotation[0] = w * c + x * s;
		rotation[1] = x * c - w * s;
		rotation[2] = y * c - z * s;
		rotation[3] = z * c + y * s;
		std::memcpy(map + 0x1D0, rotation, sizeof(rotation));
		float after[3];
		read_navi_direction(map, after);
		for (int axis = 0; axis < 3; ++axis)
		{
			position[axis] += (before[axis] - after[axis]) * distance;
		}
		std::memcpy(map + 0x1A8, position, sizeof(position));
	}

	enum class navi_result
	{
		shown,
		hidden,
		// The game does not show its windows at the moment, for example because no game is loaded.
		not_available,
		// An unexpected value. The map must not be used anymore.
		failed
	};

	// Shows a map in the window at the right edge of the screen, which also contains the navigation of the game. It is
	// created when it is needed for the first time and then belongs to the game, which removes it together with the
	// window. Without a view, the map is hidden. Must be called for each frame to move the map. It has to be set up again
	// if the distance of the view has changed, or if it may be from an earlier plugin.
	inline navi_result update_navi(const navi_functions &source, const navi_view *const view, const bool set_up)
	{
		using pointer = std::uint8_t *;
		// The numbers of the controls. The functions of the game expect the map at this distance from the first number.
		constexpr std::uint32_t first_number = 0x7AC0000;
		constexpr std::uint32_t map_distance = 0x2BC;
		constexpr std::uint32_t background_distance = 1;
		// The map and the background of the navigation of the game.
		constexpr std::uint32_t game_map_number = 1000 + map_distance;
		constexpr std::uint32_t game_background_number = 1000 + background_distance;
		// The layers that they have in the game.
		constexpr std::int16_t map_layer = 10;
		constexpr std::int16_t background_layer = 4;
		// The space between the map and the edge of the background.
		constexpr float border = 5;
		constexpr std::uint32_t standard_step = 1;
		constexpr std::uint32_t step_count = 4;

		navi_result result = navi_result::failed;
		protect_reading([&]
		{
			const auto window_of = [&source](const char *const name) -> pointer
			{
				const pointer user_interface = read<pointer>(source.interface_pointer);
				const char *const group = "";
				const pointer window = user_interface ? reinterpret_cast<pointer (*)(pointer, const char *const *, const char *const *,
					bool)>(source.find_window)(user_interface, &name, &group, false) : nullptr;
				return window && read<std::uint32_t>(window + 0x08) >> 31 ? window : nullptr;
			};
			const auto control_of = [&source](const pointer window, const std::uint32_t number)
			{
				return window ? reinterpret_cast<pointer (*)(pointer, std::uint64_t)>(source.find_control)(window, number) : nullptr;
			};
			const auto is_shown = [](const pointer control)
			{
				return (read<std::uint32_t>(control + 0x60) & 0x8000000) != 0;
			};
			const auto show = [&is_shown](const pointer control, const bool shown)
			{
				if (control && is_shown(control) != shown)
				{
					read<bool (*)(pointer, bool)>(read<pointer>(control) + 0xD8)(control, shown);
				}
			};
			const auto place = [](const pointer control, const widget_area &target)
			{
				if (std::memcmp(control + 0x18, &target, sizeof(target)) != 0)
				{
					std::memcpy(control + 0x18, &target, sizeof(target));
					constexpr std::uint32_t area_changed = 1;
					read<void (*)(pointer, std::uint32_t)>(read<pointer>(control) + 0xF8)(control, area_changed);
				}
			};

			const pointer window = window_of("adviser_hud_right");
			if (!window)
			{
				result = navi_result::not_available;
				return true;
			}
			if (read<std::uint64_t>(window + 0x78) == 0)
			{
				// The game has not loaded its content yet.
				result = navi_result::not_available;
				return true;
			}
			pointer map = control_of(window, first_number + map_distance);
			pointer background = control_of(window, first_number + background_distance);
			if (!view)
			{
				show(map, false);
				show(background, false);
				result = navi_result::hidden;
				return true;
			}
			// The player can move the navigation of the game to the other windows.
			pointer game_map = nullptr;
			pointer game_background = nullptr;
			for (const char *const name : {"adviser_hud_right", "adviser_hud_left", "adviser_hud_center"})
			{
				const pointer candidate = window_of(name);
				game_map = game_map ? game_map : control_of(candidate, game_map_number);
				game_background = game_background ? game_background : control_of(candidate, game_background_number);
			}

			const float width = static_cast<float>(read<std::uint32_t>(window + 0x2DC));
			const float height = static_cast<float>(read<std::uint32_t>(window + 0x2E0));
			const float distance = read<float>(window + 0x2E8);
			const widget_area &area = view->area;
			const widget_area outside = {area.left * width - distance, area.right * width - distance, area.bottom * height,
				area.top * height};
			const widget_area inside = {outside.left + border, outside.right - border, outside.bottom + border,
				outside.top - border};

			// The window becomes the owner of the control.
			const auto add = [&source, window](const pointer control, const std::uint32_t number, const std::int16_t layer,
				const widget_area &target)
			{
				*reinterpret_cast<std::uint32_t *>(control + 0x14) = number;
				*reinterpret_cast<std::int16_t *>(control + 0x38) = layer;
				std::memcpy(control + 0x18, &target, sizeof(target));
				InterlockedExchangeAdd(reinterpret_cast<volatile LONG *>(control + 0x08), 0x20000001);
				pointer owned = control;
				const std::uint64_t last = read<std::uint64_t>(window + 0x78) - 1;
				const pointer inserted = reinterpret_cast<pointer (*)(pointer, std::uint64_t, pointer *)>(source.insert_control)(
					window, last, &owned);
				if (inserted != control)
				{
					return false;
				}
				reinterpret_cast<void (*)(pointer, pointer)>(source.attach_control)(window, control);
				const pointer functions = read<pointer>(control);
				read<void (*)(pointer)>(functions + 0x60)(control);
				constexpr std::uint32_t area_changed = 1;
				read<void (*)(pointer, std::uint32_t)>(functions + 0xF8)(control, area_changed);
				return true;
			};
			const std::uint32_t system_index = read<std::uint32_t>(source.system_index);
			const pointer system = system_index < 4 ? read<pointer>(source.systems + system_index * sizeof(pointer)) : nullptr;
			if ((!map || !background) && !system)
			{
				return false;
			}
			using create_function = pointer (*)(pointer);
			// The background is a text with the same template as the one of the game, which draws the rounded corners.
			if (!background && game_background)
			{
				const pointer model = read<pointer>(game_background + 0xF8);
				background = model ? reinterpret_cast<create_function>(reinterpret_cast<std::uintptr_t>(source.create_text))(system)
					: nullptr;
				if (!background)
				{
					return false;
				}
				InterlockedIncrement(reinterpret_cast<volatile LONG *>(model + 0x08));
				*reinterpret_cast<pointer *>(background + 0xF8) = model;
				reinterpret_cast<void (*)(pointer, const pointer)>(reinterpret_cast<std::uintptr_t>(source.set_text))(
					background + 0x100, game_background + 0x108);
				if (!add(background, first_number + background_distance, background_layer, outside))
				{
					return false;
				}
			}
			// The setup functions of the game only use these values of their object.
			struct navigation
			{
				const void *functions = nullptr;
				pointer window = nullptr;
				std::uint32_t first_number = 0;
				std::uint32_t reserved[5]{};
				std::uint32_t step = 0;
				std::uint32_t reserved_end[21]{};
			};
			static_assert(offsetof(navigation, window) == 0x08 && offsetof(navigation, first_number) == 0x10
				&& offsetof(navigation, step) == 0x28);
			navigation own;
			own.window = window;
			own.first_number = first_number;
			// The key for the zoom of the navigation on the screen also applies to this map.
			std::uint32_t step = game_map ? read<std::uint32_t>(game_map + 0x1E8) : standard_step;
			step = step < step_count ? step : standard_step;
			const bool created = !map;
			if (created)
			{
				map = reinterpret_cast<create_function>(reinterpret_cast<std::uintptr_t>(source.create_map))(system);
				if (!map || !add(map, first_number + map_distance, map_layer, inside))
				{
					return false;
				}
			}
			if (created || set_up || (game_map && read<std::uint32_t>(map + 0x1E8) != step))
			{
				// The game keeps the distance if the map already has this step, also a distance that the plugin has changed.
				*reinterpret_cast<std::uint32_t *>(map + 0x1E8) = step ^ 1;
				reinterpret_cast<void (*)(navigation *, std::uint32_t)>(reinterpret_cast<std::uintptr_t>(source.set_up_map))(
					&own, step);
				*reinterpret_cast<float *>(map + 0x1E0) *= view->distance;
				// The squared distance after which the roads are drawn again.
				*reinterpret_cast<float *>(map + 0x770) *= view->distance * view->distance;
			}
			if (background)
			{
				// The opacity and the color. The game only reads them again after a change of the area.
				const float color[4] = {view->background, 1, 1, 1};
				if (std::memcmp(background + 0xE8, color, sizeof(color)) != 0)
				{
					std::memcpy(background + 0xE8, color, sizeof(color));
					constexpr std::uint32_t area_changed = 1;
					read<void (*)(pointer, std::uint32_t)>(read<pointer>(background) + 0xF8)(background, area_changed);
				}
				place(background, outside);
				show(background, true);
			}
			place(map, inside);
			show(map, true);
			// The number 0 of the message is the one for the current position.
			const std::uint64_t message[8]{};
			reinterpret_cast<void (*)(navigation *, const std::uint64_t *)>(reinterpret_cast<std::uintptr_t>(source.update_map))(
				&own, message);
			incline_navi_camera(map, inside.right - inside.left, inside.top - inside.bottom, view->longest);
			if (view->improved)
			{
				advance_navi_camera(map, inside.right - inside.left, inside.top - inside.bottom, view->shortest);
			}
			result = navi_result::shown;
			return true;
		});
		return result;
	}

	// The functions of the game for the camera with which the player walks around in a garage. It moves with the keys for walking
	// and has a body, so it stands on the ground and does not pass through walls and vehicles.
	struct walking_functions
	{
		const std::uint8_t *systems = nullptr;
		const std::uint8_t *system_index = nullptr;
		const std::uint8_t *create = nullptr;
		// Places the camera and creates its body.
		const std::uint8_t *start = nullptr;
		const std::uint8_t *update = nullptr;
		// Restores the mouse and the keys that were used before.
		const std::uint8_t *stop = nullptr;
		// Keeps an object in a variable and releases the previous one, together with its body.
		const std::uint8_t *assign = nullptr;
		const std::uint8_t *manager_pointer = nullptr;
		// Shows another camera instead of the selected one, and ends this again.
		const std::uint8_t *push_camera = nullptr;
		const std::uint8_t *remove_camera = nullptr;
		// Selects one of the cameras of the vehicle, like the keys 1 to 8.
		const std::uint8_t *select_camera = nullptr;
		// Pointer to the object with the time of the current frame.
		const std::uint8_t *application_pointer = nullptr;
		// The offsets that are only needed to stand inside the vehicle were found.
		bool standing_supported = false;
	};

	// The position of an object in the game, which divides its world into squares of 512 m.
	struct walking_place
	{
		float x = 0, y = 0, z = 0;
		std::int16_t square_x = 0, square_z = 0;
		// The rotation as a quaternion.
		float rotation_w = 1, rotation_x = 0, rotation_y = 0, rotation_z = 0;
	};
	static_assert(sizeof(walking_place) == 0x20);

	// The functions of the game that create the reversing camera of its buses and cars and its picture on a display.
	struct reversing_functions
	{
		navi_functions controls;
		// Creates an object of the given type in the system for new objects.
		const std::uint8_t *create_object = nullptr;
		const std::uint8_t *camera_type = nullptr;
		// Creates the pictures of all mirrors and cameras of the cabin again.
		const std::uint8_t *create_pictures = nullptr;
		// Creates the picture of a single mirror or camera.
		const std::uint8_t *create_picture = nullptr;
		// Returns the position of a truck or trailer.
		const std::uint8_t *read_position = nullptr;
		// The game merges the parts of the chassis and draws only the ones that a mirror can see. The parts are in a list for each
		// mirror. These are the class of the lists of all mirrors, the class of one list, and the function that copies one.
		const std::uint8_t *part_lists_class = nullptr;
		const std::uint8_t *part_list_class = nullptr;
		const std::uint8_t *copy_part_list = nullptr;
		// The list of the reversing camera.
		std::uint64_t part_list_key = 0;
	};

	// Finds what is needed to show the chassis in the picture of the reversing camera.
	inline bool find_part_lists(const code_section &section, reversing_functions &result)
	{
		// Draws the list of a mirror, or all parts for the other views.
		static constexpr int draw_pattern[] = {
			0x48, 0x8B, 0x8E, 0x20, 0x10, 0x00, 0x00, 0x4C, 0x8B, 0xC7, 0xE8, any, any, any, any, 0xEB, any, 0x48, 0x8B, 0x8E,
			0x20, 0x10, 0x00, 0x00, 0x48, 0x8B, 0xD7, 0xE8};
		static constexpr int mirror_code[] = {
			0x48, 0x89, 0x54, 0x24, 0x10, 0x53, 0x57, 0x48, 0x83, 0xEC, 0x38, 0xF6, 0x01, 0x02, 0x49, 0x8B, 0xF8, 0x48, 0x8B,
			0xD9, 0x74, any, any, any, any, any, any, any, any, any, any, any, any, any, any, any, any, 0x48, 0x83, 0xE9, 0x80,
			any, any, any, any, any, any, any, any, any, any, 0x48, 0x8B, 0x01, 0xFF, 0x50, 0x38};
		static constexpr int complete_code[] = {
			0x48, 0x89, 0x5C, 0x24, 0x20, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x48, 0x83, 0x79, 0x78, 0x00};
		// Adds an empty list for a camera that is not a mirror.
		static constexpr int list_pattern[] = {
			0x48, 0x8D, 0x05, any, any, any, any, 0x48, 0x8D, 0x8B, 0x80, 0x00, 0x00, 0x00, 0x48, 0x89, 0x85, 0x80, 0x00, 0x00,
			0x00, 0x48, 0x8B, 0x01, 0x4C, 0x8D, 0x85, 0x80, 0x00, 0x00, 0x00, 0x48, 0x8D, 0x55, 0x18, 0xFF, 0x90, 0xF0, 0x00,
			0x00, 0x00};
		static constexpr int key_table_pattern[] = {
			0x48, 0x85, 0xDB, 0x74, 0x27, 0x48, 0x8D, 0x05, any, any, any, any, 0x4A, 0x8B, 0x04, 0xE0, 0x45, 0x84, 0xF6, 0x74};
		static constexpr int class_pattern[] = {
			0x48, 0x8D, 0x05, any, any, any, any, 0x48, 0x89, 0x7E, 0x78, 0x48, 0x89, 0x86, 0x80, 0x00, 0x00, 0x00};
		// Inside the function that adds a list, and the ones that it calls.
		static constexpr int add_code[] = {
			0x48, 0x8D, 0x8F, 0xA8, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xD5, 0xE8};
		static constexpr int append_code[] = {
			0x48, 0x8D, 0x4B, 0xD8, 0xE8};
		static constexpr int copy_code[] = {
			0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x48, 0x8B, 0xFA, 0x48, 0x8B, 0xD9, 0x48, 0x3B, 0xD1,
			0x74};
		constexpr std::size_t add_offset = 0x50;
		constexpr std::size_t append_offset = 0x3E;
		constexpr std::size_t slot = 7;
		const std::uint8_t *const draw = find_unique(section, draw_pattern);
		const std::uint8_t *const list = find_unique(section, list_pattern);
		const std::uint8_t *const key_table = find_unique(section, key_table_pattern);
		const std::uint8_t *const type = find_unique(section, class_pattern);
		const auto is_code = [&section](const std::uint8_t *const code, const auto &pattern)
		{
			const std::size_t size = std::size(pattern);
			if (code < section.begin || size > section.size || code > section.begin + section.size - size)
			{
				return false;
			}
			for (std::size_t index = 0; index < size; ++index)
			{
				if (pattern[index] != any && code[index] != pattern[index])
				{
					return false;
				}
			}
			return true;
		};
		if (!draw || !list || !key_table || !type || !is_code(resolve_relative(draw + 11), mirror_code)
			|| !is_code(resolve_relative(draw + 28), complete_code))
		{
			return false;
		}
		const std::uint8_t *const lists_class = resolve_relative(type + 3);
		const std::uint8_t *add = nullptr;
		std::uint64_t key = 0;
		if (!protect_reading([&]
			{
				add = read<const std::uint8_t *>(lists_class + 0xF0);
				key = read<std::uint64_t>(resolve_relative(key_table + 8) + slot * sizeof(key));
				return true;
			})
			|| key == 0 || !is_code(add + add_offset, add_code))
		{
			return false;
		}
		const std::uint8_t *const append = resolve_relative(add + add_offset + std::size(add_code));
		if (!is_code(append + append_offset, append_code))
		{
			return false;
		}
		const std::uint8_t *const copy = resolve_relative(append + append_offset + std::size(append_code));
		if (!is_code(copy, copy_code))
		{
			return false;
		}
		result.part_lists_class = lists_class;
		result.part_list_class = resolve_relative(list + 3);
		result.copy_part_list = copy;
		result.part_list_key = key;
		return true;
	}

	// Requires the functions found by find_navi_addresses and the addresses found by find_navigation_addresses.
	inline bool find_reversing_addresses(const HMODULE module, const addresses &source, const navi_functions &controls,
		reversing_functions &result)
	{
		// Creates the cameras of the mirrors, assigns the vehicle and keeps the camera in its slot.
		static constexpr int create_pattern[] = {
			0x48, 0x8D, 0x0D, any, any, any, any, 0xE8, any, any, any, any, 0x33, 0xC9, 0x4C, 0x8B, 0xF8, 0xE8, any, any, any,
			any, 0x4D, 0x85, 0xFF, 0x74, 0x2B, 0xB9, 0x01, 0x00, 0x00, 0x20, 0xF0, 0x41, 0x0F, 0xC1, 0x4F, 0x08};
		static constexpr int object_pattern[] = {
			0x48, 0x83, 0xEC, 0x28, 0x8B, 0x05, any, any, any, any, 0x48, 0x8B, 0xD1, 0x83, 0xF8, 0x04, 0x74, any, 0x48, 0x8D,
			0x0D, any, any, any, any, 0x48, 0x8B, 0x0C, 0xC1, 0x48, 0x85, 0xC9, 0x74, any, 0x48, 0x8B, 0x42, 0x08};
		// Call the functions of a camera that assign the vehicle and switch it on, right after it was created.
		static constexpr int assign_pattern[] = {
			0x49, 0x8B, 0x07, 0x49, 0x8B, 0xCF, 0x48, 0x8B, 0x54, 0x24, any, 0xFF, 0x90, 0xF0, 0x00, 0x00, 0x00};
		static constexpr int activate_pattern[] = {
			0x49, 0x8B, 0x07, 0xB2, 0x01, 0x49, 0x8B, 0xCF, 0x41, 0x0F, 0x11, 0x87, 0x08, 0x05, 0x00, 0x00, 0xFF, 0x50, 0x70};
		static constexpr int place_pattern[] = {
			0x41, 0x0F, 0x11, 0xB7, 0xA0, 0x04, 0x00, 0x00, 0xF3, 0x41, 0x0F, 0x11, 0xBF, 0xB0, 0x04, 0x00, 0x00};
		// Only the types 0 to 3 are mirrors, for which the game calculates the place of the camera itself.
		static constexpr int type_pattern[] = {
			0x8B, 0x83, 0x18, 0x05, 0x00, 0x00, 0x85, 0xC0, 0x75, any};
		static constexpr int mirror_pattern[] = {
			0x83, 0xC0, 0xFE, 0x83, 0xF8, 0x01, 0x0F, 0x87, any, any, any, any, 0xF3, 0x0F, 0x10, 0x8B, 0x04, 0x05, 0x00, 0x00};
		static constexpr int vehicle_pattern[] = {
			0x48, 0x8B, 0x81, 0xE8, 0x03, 0x00, 0x00, 0x48, 0x8B, 0xD9, 0x48, 0x85, 0xC0, 0x0F, 0x84, any, any, any, any, 0x8B,
			0x40, 0x08, 0xC1, 0xE8, 0x1F, 0x84, 0xC0, 0x0F, 0x84, any, any, any, any, 0x48, 0x8B, 0x0D, any, any, any,
			any, 0x41, 0x0F, 0x29, 0x73, 0xD8};
		// Reads the place of the camera for its picture, and its fixed angles of view.
		static constexpr int camera_pattern[] = {
			0x0F, 0x10, 0x41, 0x40, 0x48, 0x8B, 0xD9, 0x48, 0x8B, 0xFA, 0x44, 0x0F, 0x29, 0x4C, 0x24, 0x40, 0x0F, 0x11, 0x42,
			0x24};
		static constexpr int angle_pattern[] = {
			0xF3, 0x0F, 0x10, 0x5B, 0x30, 0x0F, 0x57, 0xC9, 0x0F, 0x2F, 0xD9, 0x76, any, 0xF3, 0x0F, 0x11, 0x5B, 0x38};
		// Selects the view distance: 20 m, or the one of the settings.
		static constexpr int near_pattern[] = {
			0x80, 0xBB, 0x38, 0x05, 0x00, 0x00, 0x00, 0x74, 0x06, 0x41, 0x0F, 0x28, 0xF8, 0xEB};
		// Creates the pictures again when the settings of the mirrors were changed.
		static constexpr int pictures_pattern[] = {
			0x48, 0x8B, 0x49, 0x20, 0xE8, any, any, any, any, 0x48, 0x8B, 0x05, any, any, any, any, 0x48, 0x8B, 0x1D, any, any,
			any, any, 0x48, 0x85, 0xC0, 0x74, any};
		static constexpr int picture_pattern[] = {
			0x45, 0x33, 0xC9, 0x48, 0x89, 0x44, 0x24, 0x20, 0x45, 0x8D, 0x41, 0x07, 0xE8, any, any, any, any, 0x49, 0x8B, 0x5E, 0x38, 0x48, 0x8B, 0xF0, 0x48, 0x85, 0xDB, 0x74};
		static constexpr int picture_list_pattern[] = {
			0x48, 0x81, 0xC1, 0xA8, 0x00, 0x00, 0x00, 0x48, 0x3B, 0x71, 0x10, 0x0F, 0x83};
		// Decide whether the camera is drawn.
		static constexpr int slot_pattern[] = {
			0x48, 0x8B, 0x83, 0xB0, 0x13, 0x00, 0x00, 0x48, 0x83, 0x3C, 0xD0, 0x00, 0x0F, 0x84};
		static constexpr int shown_pattern[] = {
			0x83, 0xBB, 0xD8, 0x15, 0x00, 0x00, 0xFF, 0x75, 0x0D, 0x83, 0xBB, 0xDC, 0x15, 0x00, 0x00, 0xFF, 0x75, 0x04, 0x32,
			0xC0, 0xEB, 0x02, 0xB0, 0x01, 0x84, 0xC0, 0x74, 0x13, 0x48, 0x8B, 0x83, 0x10, 0x01, 0x00, 0x00};
		// Search the first picture of the camera on the dashboard and on the navigation of the cabin.
		static constexpr int dashboard_pattern[] = {
			0xBA, 0x8E, 0x03, 0x00, 0x00, 0xE8, any, any, any, any, 0x49, 0x8B, 0x8E, 0xC0, 0x00, 0x00, 0x00, 0x48, 0x85, 0xC0,
			0x48, 0x8B, 0xD6, 0x0F, 0x95, 0xC0, 0x41, 0x88, 0x86, 0xE0, 0x15, 0x00, 0x00};
		static constexpr int navigation_pattern[] = {
			0xBA, 0x8E, 0x03, 0x00, 0x00, 0xE8, any, any, any, any, 0x49, 0x8B, 0x8E, 0xC8, 0x00, 0x00, 0x00, 0x48, 0x85, 0xC0,
			0x48, 0x8B, 0xD6, 0x0F, 0x95, 0xC0, 0x41, 0x88, 0x86, 0xE1, 0x15, 0x00, 0x00};
		// Selects the next picture with the key for the navigation.
		static constexpr int key_pattern[] = {
			0x80, 0xBE, 0xE1, 0x15, 0x00, 0x00, 0x00, 0x74, any, 0x8B, 0x9E, 0xDC, 0x15, 0x00, 0x00};
		static constexpr int position_pattern[] = {
			0x4C, 0x8B, 0xC2, 0x48, 0x8B, 0x51, 0x38, 0x8B, 0x02, 0x83, 0xF8, 0x01, 0x74, 0x32, 0x83, 0xC0, 0xFE, 0x83, 0xF8,
			0x01, 0x77, 0x27};
		// Read the models of a vehicle and their content.
		static constexpr int models_pattern[] = {
			0x48, 0x83, 0xB9, 0x90, 0x01, 0x00, 0x00, 0x00, 0x4D, 0x8B, 0xF0, 0x48, 0x8B, 0xEA, 0x48, 0x8B, 0xF9, 0x74, 0x5A,
			0x48, 0x8B, 0x99, 0x88, 0x01, 0x00, 0x00};
		static constexpr int first_models_pattern[] = {
			0x48, 0x8D, 0x8F, 0x58, 0x01, 0x00, 0x00, 0x48, 0x83, 0x79, 0x10, 0x00, 0x76};
		static constexpr int content_pattern[] = {
			0x4D, 0x8B, 0x96, 0x20, 0x01, 0x00, 0x00, 0x4C, 0x8B, 0xCE, 0x49, 0x8B, 0x42, 0x18, 0x8B, 0x48, 0x50, 0x8B, 0x50,
			0x14};
		// Lays out a text again after a change.
		static constexpr int layout_pattern[] = {
			0xF6, 0xC2, 0x05, 0x74, any, 0xC6, 0x41, 0x68, 0x00, 0xE8};
		static constexpr int content_text_pattern[] = {
			0x48, 0x8B, 0x97, 0xD0, 0x00, 0x00, 0x00, 0x48, 0x8D, 0x4C, 0x24, 0x20, 0x45, 0x33, 0xC9};
		// Adapts the brightness of the pictures of the mirrors to the surroundings.
		static constexpr int brightness_pattern[] = {
			0x48, 0x8B, 0xB1, 0xF8, 0x15, 0x00, 0x00, 0x48, 0x8B, 0x81, 0x00, 0x16, 0x00, 0x00, 0xF3, 0x0F, 0x59, 0xF1, 0x48,
			0x8D, 0x2C, 0xC6, 0x48, 0x3B, 0xF5, 0x0F, 0x84};
		code_section section;
		if (!source.draw_text || !find_code_section(module, section) || !find_unique(section, place_pattern)
			|| !find_unique(section, type_pattern) || !find_unique(section, mirror_pattern)
			|| !find_unique(section, vehicle_pattern) || !find_unique(section, camera_pattern)
			|| !find_unique(section, angle_pattern) || !find_unique(section, picture_list_pattern)
			|| !find_unique(section, slot_pattern)
			|| !find_unique(section, shown_pattern) || !find_unique(section, key_pattern)
			|| !find_unique(section, models_pattern) || !find_unique(section, first_models_pattern)
			|| !find_unique(section, content_pattern) || !find_unique(section, layout_pattern)
			|| !find_unique(section, content_text_pattern) || !find_unique(section, near_pattern)
			|| !find_unique(section, brightness_pattern)
			|| !find_part_lists(section, result))
		{
			return false;
		}
		const std::uint8_t *const create = find_unique(section, create_pattern);
		const std::uint8_t *const object = find_unique(section, object_pattern);
		const std::uint8_t *const pictures = find_unique(section, pictures_pattern);
		const std::uint8_t *const picture = find_unique(section, picture_pattern);
		const std::uint8_t *const dashboard = find_unique(section, dashboard_pattern);
		const std::uint8_t *const navigation = find_unique(section, navigation_pattern);
		const std::uint8_t *const position = find_unique(section, position_pattern);
		const std::uint8_t *const assign = find_unique(section, assign_pattern);
		const std::uint8_t *const activate = find_unique(section, activate_pattern);
		constexpr std::ptrdiff_t function_size = 0x400;
		if (!create || !object || !pictures || !picture || !dashboard || !navigation || !position || assign < create
			|| assign - create > function_size || activate < create || activate - create > function_size
			|| resolve_relative(create + 8) != object || resolve_relative(object + 6) != controls.system_index
			|| resolve_relative(object + 21) != controls.systems || resolve_relative(dashboard + 6) != controls.find_control
			|| resolve_relative(navigation + 6) != controls.find_control)
		{
			return false;
		}
		const std::uint8_t *const create_pictures = resolve_relative(pictures + 5);
		if (picture < create_pictures || picture - create_pictures > function_size)
		{
			return false;
		}
		result.controls = controls;
		result.create_object = object;
		result.camera_type = resolve_relative(create + 3);
		result.create_pictures = create_pictures;
		result.create_picture = resolve_relative(picture + 13);
		result.read_position = position;
		return true;
	}

	// The rear end of a truck or trailer, in meters from its origin.
	struct vehicle_rear
	{
		float back = 0;
		float top = 0;
	};

	inline void rotate(const float (&rotation)[4], const float (&vector)[3], float (&result)[3])
	{
		const float w = rotation[0], x = rotation[1], y = rotation[2], z = rotation[3];
		const float cross[3] = {2 * (y * vector[2] - z * vector[1]), 2 * (z * vector[0] - x * vector[2]),
			2 * (x * vector[1] - y * vector[0])};
		result[0] = vector[0] + w * cross[0] + y * cross[2] - z * cross[1];
		result[1] = vector[1] + w * cross[1] + z * cross[0] - x * cross[2];
		result[2] = vector[2] + w * cross[2] + x * cross[1] - y * cross[0];
	}

	// Reads the position of a truck or trailer. Accesses memory without protection.
	inline bool read_vehicle_position(const reversing_functions &source, std::uint8_t *const actor, walking_place &result)
	{
		if (!actor || !(read<std::uint32_t>(actor + 0x08) >> 31))
		{
			return false;
		}
		const std::uint8_t *const function = read<const std::uint8_t *>(read<const std::uint8_t *>(actor) + 0xE8);
		return function == source.read_position
			&& reinterpret_cast<bool (*)(std::uint8_t *, walking_place *)>(reinterpret_cast<std::uintptr_t>(function))(actor, &result);
	}

	// Calculates the rear end from the parts of the models that the game has loaded, so that no data for the single vehicles is
	// needed. The models also contain flat and wider parts for the shadow on the ground, which are left out.
	inline bool measure_rear(const reversing_functions &source, std::uint8_t *const actor, vehicle_rear &result)
	{
		using pointer = const std::uint8_t *;
		constexpr std::uint32_t content_type = 0x506D6715;
		constexpr std::uint64_t max_models = 256;
		constexpr std::uint32_t max_parts = 4096;
		constexpr std::size_t part_size = 100;
		constexpr float half_width = 1.6f;
		constexpr float lowest_height = 0.05f;
		constexpr float longest = 30;
		// Parts that end in this range belong to the rear end.
		static constexpr float rear_range = 0.6f;
		constexpr float square_size = 512;
		return protect_reading([&]
		{
			walking_place place;
			if (!read_vehicle_position(source, actor, place))
			{
				return false;
			}
			const float inverse[4] = {place.rotation_w, -place.rotation_x, -place.rotation_y, -place.rotation_z};
			float back = -longest;
			float top = 0;
			bool found = false;
			const auto each_part = [&](const auto &visit)
			{
				for (const std::size_t list : {std::size_t{0x158}, std::size_t{0x180}})
				{
					const pointer models = read<pointer>(actor + list + 0x08);
					const std::uint64_t count = read<std::uint64_t>(actor + list + 0x10);
					for (std::uint64_t index = 0; models && count <= max_models && index < count; ++index)
					{
						const pointer model = read<pointer>(models + index * sizeof(pointer));
						const pointer data = model ? read<pointer>(model + 0x120) : nullptr;
						const pointer content = data ? read<pointer>(data + 0x18) : nullptr;
						if (!content || read<std::uint32_t>(content) != content_type)
						{
							continue;
						}
						const walking_place model_place = read<walking_place>(model + 0x10);
						const float distance[3] = {
							model_place.x - place.x + square_size * (model_place.square_x - place.square_x), model_place.y - place.y,
							model_place.z - place.z + square_size * (model_place.square_z - place.square_z)};
						float offset[3];
						rotate(inverse, distance, offset);
						const float model_rotation[4] = {model_place.rotation_w, model_place.rotation_x, model_place.rotation_y,
							model_place.rotation_z};
						const std::uint32_t part_count = read<std::uint32_t>(content + 0x04);
						const pointer parts = content + read<std::uint32_t>(content + 0x54);
						for (std::uint32_t part = 0; part_count <= max_parts && part < part_count; ++part)
						{
							// The lowest and the highest corner.
							float box[2][3];
							std::memcpy(box, parts + part * part_size + 0x24, sizeof(box));
							if (!(box[0][0] > -half_width && box[1][0] < half_width && box[1][1] - box[0][1] > lowest_height))
							{
								continue;
							}
							float part_back = -longest;
							float part_top = 0;
							for (int corner = 0; corner < 8; ++corner)
							{
								const float local[3] = {box[corner & 1][0], box[corner >> 1 & 1][1], box[corner >> 2 & 1][2]};
								float world[3];
								float turned[3];
								rotate(model_rotation, local, world);
								rotate(inverse, world, turned);
								part_back = (std::max)(part_back, turned[2] + offset[2]);
								part_top = (std::max)(part_top, turned[1] + offset[1]);
							}
							if (part_back > -longest && part_back < longest && part_top < longest)
							{
								visit(part_back, part_top);
							}
						}
					}
				}
			};
			each_part([&back, &found](const float part_back, float)
			{
				back = (std::max)(back, part_back);
				found = true;
			});
			each_part([&top, back](const float part_back, const float part_top)
			{
				if (part_back > back - rear_range)
				{
					top = (std::max)(top, part_top);
				}
			});
			result = {back, top};
			return found;
		});
	}

	// Where a camera looks from.
	struct reversing_view
	{
		std::uint8_t *actor = nullptr;
		// In meters from the origin of the vehicle, and how far it is turned down, in radians.
		float height = 0;
		float back = 0;
		float tilt = 0;
		// The larger angle of view in degrees.
		float angle = 100;
		// If it is not 0, the camera is turned down until the upper edge of the picture meets the ground at this distance, instead of
		// the tilt above.
		float visible_distance = 0;
	};

	struct reversing_views
	{
		static constexpr int limit = 2;
		int count = 0;
		reversing_view items[limit];
	};

	// What was found in the current cabin.
	struct reversing_state
	{
		const std::uint8_t *cabin = nullptr;
		// Counted before the displays are searched, because the game may still load them.
		int frames = 0;
		// The game controls the pictures in one of its two windows. Without a map in it, the picture is shown in another one.
		bool on_dashboard = false;
		int accessory = -1;
		bool ready = false;
		// The displays may contain the text with the picture, also one of a plugin that was loaded before.
		bool has_text = true;
		// The pictures of the mirrors were created again. Not repeated if it did not help.
		bool repaired = false;
		// The vehicle of the first picture.
		const std::uint8_t *first_vehicle = nullptr;
		// The material of the picture, after the game adapts its brightness.
		const std::uint8_t *material = nullptr;
		// The last search did not find a map.
		bool no_display = false;
		float width = 1;
		float height = 1;
	};

	enum class reversing_result
	{
		// Without a vehicle, or if it has its own camera.
		not_available,
		// There is no display with a map.
		no_display,
		off,
		on,
		// An unexpected value. The camera must not be used anymore.
		failed
	};

	// Whether a function only returns the address of a class. Another function must not be called instead of it. Accesses memory
	// without protection.
	inline bool is_type_function(const std::uint8_t *const function)
	{
		// lea rax, class; ret
		return function && function[0] == 0x48 && function[1] == 0x8D && function[2] == 0x05 && function[7] == 0xC3;
	}

	// The largest map of a window. Accesses memory without protection.
	inline void find_largest_map(const addresses &source, std::uint8_t *const object, const int depth, std::uint8_t *&result)
	{
		using pointer = std::uint8_t *;
		constexpr std::uint64_t max_children = 1024;
		if (!object || depth > 16 || !(read<std::uint32_t>(object + 0x08) >> 31))
		{
			return;
		}
		if (read<std::uint32_t>(object + 0x60) & 0x80)
		{
			const pointer children = read<pointer>(object + 0x70);
			const std::uint64_t child_count = read<std::uint64_t>(object + 0x78);
			for (std::uint64_t index = 0; children && child_count <= max_children && index < child_count; ++index)
			{
				find_largest_map(source, read<pointer>(children + index * sizeof(pointer)), depth + 1, result);
			}
			return;
		}
		map_view maps[max_maps];
		int count = 0;
		find_maps(source, object, depth, maps, count);
		const auto size = [](const pointer control)
		{
			const widget_area area = read<widget_area>(control + 0x18);
			return (area.right - area.left) * (area.top - area.bottom);
		};
		if (count > 0 && (!result || size(object) > size(result)))
		{
			result = object;
		}
	}

	// Shows the chassis in the picture of the reversing camera. The game copies the list with all parts for this camera and releases it
	// together with the truck. The lists of the mirrors stay as they are. Accesses memory without protection.
	inline void show_chassis(const reversing_functions &source, std::uint8_t *const actor)
	{
		using pointer = std::uint8_t *;
		constexpr std::uint64_t max_parts = 4096;
		constexpr std::uint32_t all_parts_drawn = 3;
		const pointer chassis = read<pointer>(actor + 0x1020);
		if (!chassis || (read<std::uint32_t>(chassis) & all_parts_drawn))
		{
			return;
		}
		const pointer lists = chassis + 0x80;
		const pointer complete = read<pointer>(chassis + 0x78);
		if (read<const std::uint8_t *>(lists) != source.part_lists_class || !complete
			|| read<const std::uint8_t *>(complete) != source.part_list_class)
		{
			return;
		}
		const std::uint64_t count = read<std::uint64_t>(complete + 0x10);
		if (count == 0 || count > max_parts || !read<pointer>(complete + 0x08))
		{
			return;
		}
		const pointer functions = read<pointer>(lists);
		const pointer list = read<pointer (*)(pointer, const std::uint64_t *)>(functions + 0x38)(lists, &source.part_list_key);
		if (!list)
		{
			// Only into free places, so that the lists of the mirrors are not moved.
			if (read<std::uint64_t>(lists + 0x18) < read<std::uint64_t>(lists + 0x20)
				&& read<std::uint64_t>(lists + 0xB8) < read<std::uint64_t>(lists + 0xC0))
			{
				read<bool (*)(pointer, const std::uint64_t *, pointer)>(functions + 0xF0)(lists, &source.part_list_key, complete);
			}
		}
		else if (read<const std::uint8_t *>(list) == source.part_list_class && read<std::uint64_t>(list + 0x10) == 0)
		{
			// The game has loaded the truck while the camera already existed.
			reinterpret_cast<pointer (*)(pointer, pointer)>(reinterpret_cast<std::uintptr_t>(source.copy_part_list))(list, complete);
		}
	}

	// Creates the reversing camera in a truck, as the game does it in its buses and cars, and shows its picture in the place of the
	// map. The camera and its picture then belong to the cabin, and the game removes them together with it. They contain no pointers to
	// the plugin. The game itself switches the picture on and off and selects the next one with its keys. Without views, the
	// picture is hidden. Must be called for each frame to move the camera.
	inline reversing_result update_reversing_camera(const reversing_functions &source, const addresses &memory,
		const reversing_views &views, reversing_state &state)
	{
		using pointer = std::uint8_t *;
		constexpr std::uint64_t slot_count = 9;
		static constexpr std::size_t slot = 7;
		// Not used by the game. It then leaves the place of the camera as it is, and the plugin recognizes its own camera.
		constexpr std::uint32_t own_type = 7;
		constexpr std::uint32_t first_number = 910;
		constexpr std::int32_t hidden = -1;
		constexpr float near_distance = 0.1f;
		constexpr float far_distance = 500;
		constexpr float widest_angle = 100;
		constexpr float degree = 3.14159265f / 180;
		constexpr std::uint32_t area_changed = 1;
		static constexpr std::uint32_t text_changed = 4;
		// The game measures from the lower edge, therefore the picture is turned over.
		static constexpr char picture_material[] = "/material/environment/mirror/park_1x1_ui.mat";
		static constexpr char picture_text[] = "<img src=/material/environment/mirror/park_1x1_ui.mat xscale=stretch yscale=stretch "
			"left=0 right=1 top=1 bottom=0>";

		reversing_result result = reversing_result::failed;
		protect_reading([&]
		{
			const navi_functions &controls = source.controls;
			const pointer cabin = find_cabin(memory);
			const pointer game = read<pointer>(memory.game_pointer);
			const pointer player = cabin ? read<pointer>(game + 0x31B0) : nullptr;
			const pointer actor = player ? read<pointer>(player + 0x18) : nullptr;
			if (!cabin || !(read<std::uint32_t>(cabin + 0x08) >> 31) || !actor || !(read<std::uint32_t>(actor + 0x08) >> 31)
				|| read<pointer>(cabin + 0x118) != actor)
			{
				state = {};
				result = reversing_result::not_available;
				return true;
			}
			if (state.cabin != cabin)
			{
				state = {};
				state.cabin = cabin;
			}
			const pointer slots = read<pointer>(cabin + 0x13B0);
			if (!slots || read<std::uint64_t>(cabin + 0x13B8) != slot_count)
			{
				result = reversing_result::not_available;
				return true;
			}
			pointer camera = read<pointer>(slots + slot * sizeof(pointer));
			if (camera && read<std::uint32_t>(camera + 0x518) != own_type)
			{
				// The camera of a vehicle that has its own one.
				result = reversing_result::not_available;
				return true;
			}
			const auto control_of = [&controls](const pointer window, const std::uint32_t number)
			{
				return window ? reinterpret_cast<pointer (*)(pointer, std::uint64_t)>(
					reinterpret_cast<std::uintptr_t>(controls.find_control))(window, number) : nullptr;
			};
			const auto show = [](const pointer control, const bool shown)
			{
				if (control && ((read<std::uint32_t>(control + 0x60) & 0x8000000) != 0) != shown)
				{
					read<bool (*)(pointer, bool)>(read<pointer>(control) + 0xD8)(control, shown);
				}
			};
			const auto accessory_window = [cabin](const int index) -> pointer
			{
				const pointer accessories = read<pointer>(cabin + 0x15A0);
				const std::uint64_t count = read<std::uint64_t>(cabin + 0x15A8);
				const pointer accessory = accessories && index >= 0 && count <= 256 && static_cast<std::uint64_t>(index) < count
					? read<pointer>(accessories + index * sizeof(pointer)) : nullptr;
				return accessory ? read<pointer>(accessory + 0x08) : nullptr;
			};
			const pointer dashboard = read<pointer>(cabin + 0xC0);
			const pointer navigation = read<pointer>(cabin + 0xC8);

			// The game searches the displays for this text when it creates the pictures of all mirrors, which it does again when a
			// setting changes. If it finds one, it assumes that the mirrors of the vehicle are displays, and mirrors made of glass
			// lose their pictures. Therefore a display only contains the text while the picture is visible.
			const auto set_text = [&controls](const pointer control, const char *const text)
			{
				const char *const current = control ? read<const char *>(control + 0xD0) : nullptr;
				if (control && std::strcmp(current ? current : "", text) != 0)
				{
					reinterpret_cast<void (*)(pointer, const char *const *)>(reinterpret_cast<std::uintptr_t>(controls.set_text))(
						control + 0xC8, &text);
					read<void (*)(pointer, std::uint32_t)>(read<pointer>(control) + 0xF8)(control, text_changed);
				}
			};
			const auto remove_texts = [&]
			{
				const std::uint64_t accessories = read<std::uint64_t>(cabin + 0x15A8);
				const int window_count = accessories <= 256 ? static_cast<int>(accessories) : 0;
				for (int window = -2; window < window_count; ++window)
				{
					for (std::uint32_t index = 0; index < reversing_views::limit; ++index)
					{
						const pointer control = control_of(window == -2 ? dashboard : window == -1 ? navigation
							: accessory_window(window), first_number + index);
						const char *const text = control ? read<const char *>(control + 0xD0) : nullptr;
						if (text && std::strcmp(text, picture_text) == 0)
						{
							set_text(control, "");
						}
					}
				}
				state.has_text = false;
			};
			// The game multiplies the pictures of the mirrors with the brightness of the surroundings. Its list contains the materials
			// of the mirrors, and the one of the camera if the vehicle has one. Without it, the picture is dark at day. The list belongs to
			// the cabin, which also releases the materials. The entries of the mirrors are not changed.
			const auto adapt_brightness = [&]
			{
				constexpr std::uint64_t most_materials = 16;
				const pointer list = read<pointer>(cabin + 0x15F8);
				const std::uint64_t count = read<std::uint64_t>(cabin + 0x1600);
				const std::uint64_t capacity = read<std::uint64_t>(cabin + 0x1608);
				if (!list || capacity > most_materials || count > capacity || !memory.find_material || !memory.materials_pointer)
				{
					return;
				}
				const auto is_listed = [list, count](const std::uint8_t *const material)
				{
					for (std::uint64_t index = 0; index < count; ++index)
					{
						if (read<pointer>(list + index * sizeof(pointer)) == material)
						{
							return true;
						}
					}
					return false;
				};
				if (state.material && is_listed(state.material))
				{
					return;
				}
				// The game loads the material together with the text.
				const pointer resources = read<pointer>(memory.materials_pointer);
				const char *const name = picture_material;
				const pointer material = resources ? reinterpret_cast<pointer (*)(pointer, const char *const *)>(
					reinterpret_cast<std::uintptr_t>(memory.find_material))(resources + 0xD8, &name) : nullptr;
				if (!material)
				{
					return;
				}
				if (!is_listed(material))
				{
					if (count == capacity)
					{
						return;
					}
					// The list is one more user of the material.
					++*reinterpret_cast<std::uint32_t *>(material + 0x68);
					*reinterpret_cast<pointer *>(list + count * sizeof(pointer)) = material;
					*reinterpret_cast<std::uint64_t *>(cabin + 0x1600) = count + 1;
				}
				state.material = material;
			};
			const auto has_picture = [game](const std::size_t index)
			{
				const pointer pictures = read<pointer>(game + 0xB0);
				return pictures && read<std::uint64_t>(game + 0xB8) > index
					&& read<pointer>(pictures + index * sizeof(pointer)) != nullptr;
			};
			// The setting was changed while the picture was visible. Without the text, a vehicle always has a picture for a mirror.
			bool has_mirrors = !camera || !has_picture(slot);
			for (std::size_t index = 0; !has_mirrors && index < slot; ++index)
			{
				has_mirrors = has_picture(index);
			}
			if (!has_mirrors && !state.repaired)
			{
				remove_texts();
				reinterpret_cast<void (*)(pointer)>(reinterpret_cast<std::uintptr_t>(source.create_pictures))(cabin);
			}
			state.repaired = !has_mirrors;

			// The game may have replaced its content.
			if (state.ready && (!camera || !control_of(state.on_dashboard ? dashboard : navigation, first_number)))
			{
				const bool repaired = state.repaired;
				state = {};
				state.cabin = cabin;
				state.repaired = repaired;
			}
			if (!state.ready && state.has_text)
			{
				remove_texts();
			}
			if (!state.ready)
			{
				if (views.count == 0)
				{
					result = reversing_result::off;
					return true;
				}
				constexpr int loading_frames = 60;
				if (++state.frames < loading_frames)
				{
					result = state.no_display ? reversing_result::no_display : reversing_result::not_available;
					return true;
				}
				state.frames = 0;
				state.on_dashboard = false;
				state.accessory = -1;
				pointer map = nullptr;
				find_largest_map(memory, navigation, 0, map);
				if (!map)
				{
					const std::uint64_t count = read<std::uint64_t>(cabin + 0x15A8);
					for (int index = 0; !map && count <= 256 && static_cast<std::uint64_t>(index) < count; ++index)
					{
						find_largest_map(memory, accessory_window(index), 0, map);
						state.accessory = map ? index : -1;
					}
				}
				if (!map)
				{
					find_largest_map(memory, dashboard, 0, map);
					state.on_dashboard = map != nullptr;
				}
				if (state.accessory >= 0)
				{
					state.on_dashboard = !navigation;
				}
				const widget_area area = map ? read<widget_area>(map + 0x18) : widget_area{};
				state.width = area.right - area.left;
				state.height = area.top - area.bottom;
				if (!(state.width > 1 && state.height > 1) || !(state.on_dashboard ? dashboard : navigation))
				{
					state.no_display = true;
					result = reversing_result::no_display;
					return true;
				}

				const std::uint32_t system_index = read<std::uint32_t>(controls.system_index);
				const pointer system = system_index < 4 ? read<pointer>(controls.systems + system_index * sizeof(pointer)) : nullptr;
				// The class of the map, whose texts have no template.
				const pointer type_function = read<pointer>(read<pointer>(map) + 0x28);
				if (!is_type_function(type_function))
				{
					return false;
				}
				const pointer type = reinterpret_cast<pointer (*)(pointer)>(reinterpret_cast<std::uintptr_t>(type_function))(map);
				if (!system || !type || !read<const void *>(type + 0x08))
				{
					return false;
				}
				const auto add = [&](const pointer window, const std::uint32_t number, const std::int16_t layer,
					const widget_area &place)
				{
					const std::uint64_t child_count = read<std::uint64_t>(window + 0x78);
					const pointer control = child_count > 0 ? reinterpret_cast<pointer (*)(pointer)>(read<std::uintptr_t>(type + 0x08))(system)
						: nullptr;
					if (!control)
					{
						return false;
					}
					*reinterpret_cast<std::uint32_t *>(control + 0x14) = number;
					*reinterpret_cast<std::int16_t *>(control + 0x38) = layer;
					std::memcpy(control + 0x18, &place, sizeof(place));
					InterlockedExchangeAdd(reinterpret_cast<volatile LONG *>(control + 0x08), 0x20000001);
					pointer owned = control;
					if (reinterpret_cast<pointer (*)(pointer, std::uint64_t, pointer *)>(
							reinterpret_cast<std::uintptr_t>(controls.insert_control))(window, child_count - 1, &owned) != control)
					{
						return false;
					}
					reinterpret_cast<void (*)(pointer, pointer)>(reinterpret_cast<std::uintptr_t>(controls.attach_control))(window, control);
					const pointer functions = read<pointer>(control);
					read<void (*)(pointer)>(functions + 0x60)(control);
					read<void (*)(pointer, std::uint32_t)>(functions + 0xF8)(control, area_changed);
					show(control, false);
					return true;
				};
				// In front of everything else that the window shows.
				const auto top_layer = [](const pointer window)
				{
					std::int32_t highest = 0;
					const pointer first = window + 0x268;
					pointer entry = read<pointer>(first);
					for (int index = 0; entry && entry != first && index < 64; ++index)
					{
						const pointer layer = read<pointer>(entry + 0x10);
						highest = (std::max)(highest, layer ? read<std::int32_t>(layer + 0x7C) : 0);
						entry = read<pointer>(entry);
					}
					return static_cast<std::int16_t>((std::min)(highest + 1, 1000));
				};

				if (!camera)
				{
					camera = reinterpret_cast<pointer (*)(const std::uint8_t *)>(reinterpret_cast<std::uintptr_t>(source.create_object))(
						source.camera_type);
					if (!camera)
					{
						return false;
					}
					InterlockedExchangeAdd(reinterpret_cast<volatile LONG *>(camera + 0x08), 0x20000001);
					const pointer functions = read<pointer>(camera);
					read<void (*)(pointer, pointer)>(functions + 0xF0)(camera, actor);
					*reinterpret_cast<float *>(camera + 0x20) = widest_angle;
					*reinterpret_cast<float *>(camera + 0x24) = near_distance;
					*reinterpret_cast<float *>(camera + 0x28) = far_distance;
					*reinterpret_cast<std::uint32_t *>(camera + 0x518) = own_type;
					read<void (*)(pointer, bool)>(functions + 0x70)(camera, true);
					*reinterpret_cast<pointer *>(slots + slot * sizeof(pointer)) = camera;
				}
				// Only the picture of this camera is created. The ones of the mirrors stay as they are.
				if (!has_picture(slot))
				{
					const pointer pictures = read<pointer>(game + 0xB0);
					if (!pictures || read<std::uint64_t>(game + 0xB8) != slot_count)
					{
						return false;
					}
					constexpr std::uint64_t size = 0x10000000100;
					pointer picture = nullptr;
					reinterpret_cast<pointer *(*)(const void *, pointer *, std::uint32_t, std::uint32_t, std::uint64_t)>(
						reinterpret_cast<std::uintptr_t>(source.create_picture))(nullptr, &picture, slot, 0, size);
					if (!picture)
					{
						return false;
					}
					*reinterpret_cast<pointer *>(pictures + slot * sizeof(pointer)) = picture;
				}
				const pointer window = state.on_dashboard ? dashboard : navigation;
				const pointer other = accessory_window(state.accessory);
				// An empty control in the window of the game lets the game select the picture for the other window.
				const std::int16_t layer = other ? 0 : top_layer(window);
				for (std::uint32_t index = 0; index < reversing_views::limit; ++index)
				{
					if (!control_of(window, first_number + index)
						&& !add(window, first_number + index, layer, other ? widget_area{} : area))
					{
						return false;
					}
				}
				if (other && !control_of(other, first_number) && !add(other, first_number, top_layer(other), area))
				{
					return false;
				}
				state.ready = true;
			}

			if (views.count > 0)
			{
				show_chassis(source, actor);
			}
			// The game switches the picture on if this value is not 0.
			const pointer window = state.on_dashboard ? dashboard : navigation;
			const pointer other = accessory_window(state.accessory);
			std::uint8_t &has_control = cabin[state.on_dashboard ? 0x15E0 : 0x15E1];
			std::int32_t &shown = *reinterpret_cast<std::int32_t *>(cabin + (state.on_dashboard ? 0x15D8 : 0x15DC));
			has_control = views.count > 0 ? 1 : 0;
			if (state.has_text && (views.count == 0 || shown == hidden))
			{
				remove_texts();
			}
			else if (!state.has_text && views.count > 0 && shown != hidden)
			{
				for (std::uint32_t index = 0; index < reversing_views::limit; ++index)
				{
					set_text(control_of(other ? other : window, first_number + index), picture_text);
				}
				state.has_text = true;
			}
			if (state.has_text)
			{
				adapt_brightness();
			}
			if (views.count == 0)
			{
				if (shown != hidden)
				{
					shown = hidden;
					for (std::uint32_t index = 0; index < reversing_views::limit; ++index)
					{
						show(control_of(window, first_number + index), false);
					}
				}
				if (other)
				{
					show(control_of(other, first_number), false);
				}
				result = reversing_result::off;
				return true;
			}
			if (other)
			{
				show(control_of(other, first_number), shown != hidden);
			}

			// The first picture is the one of the trailer while it is connected, otherwise the one of the truck.
			const std::uint8_t *const first_vehicle = views.items[0].actor;
			if (state.first_vehicle && state.first_vehicle != first_vehicle && shown > 0)
			{
				shown = 0;
				for (std::uint32_t index = 0; index < reversing_views::limit; ++index)
				{
					show(control_of(window, first_number + index), index == 0);
				}
			}
			state.first_vehicle = first_vehicle;
			const int selected = shown > 0 && shown < views.count ? shown : 0;
			const reversing_view &view = views.items[selected];
			walking_place place;
			if (!read_vehicle_position(source, view.actor, place))
			{
				result = reversing_result::on;
				return true;
			}
			const float rotation[4] = {place.rotation_w, place.rotation_x, place.rotation_y, place.rotation_z};
			const float local[3] = {0, view.height, view.back};
			float offset[3];
			rotate(rotation, local, offset);
			place.x += offset[0];
			place.y += offset[1];
			place.z += offset[2];
			// The whole picture is visible in the shape of the display.
			const float ratio = state.width / state.height;
			float half_height = std::tan(view.angle * degree / 2) / (std::max)(ratio, 1.0f);
			float tilt = view.tilt;
			if (view.visible_distance > 0)
			{
				// A high display must not show the vehicle itself at its lower edge.
				const float lowest_edge = 88 * degree;
				const float upper_edge = std::atan(view.height / view.visible_distance);
				half_height = (std::min)(half_height, std::tan((lowest_edge - upper_edge) / 2));
				tilt = upper_edge + std::atan(half_height);
			}
			// Turned to the rear and then down.
			const float y = std::cos(tilt / 2);
			const float z = std::sin(tilt / 2);
			place.rotation_w = -rotation[2] * y - rotation[3] * z;
			place.rotation_x = rotation[2] * z - rotation[3] * y;
			place.rotation_y = rotation[0] * y - rotation[1] * z;
			place.rotation_z = rotation[0] * z + rotation[1] * y;
			std::memcpy(camera + 0x40, &place, sizeof(place));
			*reinterpret_cast<float *>(camera + 0x30) = 2 * std::atan(half_height * ratio) / degree;
			*reinterpret_cast<float *>(camera + 0x34) = 2 * std::atan(half_height) / degree;
			// The game then only draws the next 20 m, which is enough if the upper edge of the picture meets the ground before. Not used
			// for the trailers, because something would be missing in the picture if the road behind them descends.
			constexpr float ground_distance = 18;
			const float upper_edge = tilt - std::atan(half_height);
			camera[0x538] = view.visible_distance <= 0 && upper_edge > 0 && view.height < ground_distance * std::tan(upper_edge) ? 1 : 0;
			result = reversing_result::on;
			return true;
		});
		return result;
	}

	// What was changed in the game to walk, so that everything can be undone.
	struct walking_state
	{
		// The game releases the camera through this variable.
		std::uint8_t *camera = nullptr;
		// The game for which it was created.
		const std::uint8_t *game = nullptr;
		bool started = false;
		bool shown = false;
		bool locked = false;
		bool view_changed = false;
		std::uint32_t view = 0;
	};

	// Whether the camera can also be moved by the plugin. Requires the functions found by find_walking_addresses.
	inline bool is_standing_supported(const code_section &section, const walking_functions &functions)
	{
		// Places the body, at the end of the function that starts the camera.
		static constexpr int place_pattern[] = {
			0x48, 0x8B, 0x8B, 0x38, 0x06, 0x00, 0x00, 0x48, 0x8D, 0x55, 0xE7, 0x48, 0x8B, 0x01, 0xFF, 0x90,
			0xE0, 0x00, 0x00, 0x00};
		// Limits the speed of the body.
		static constexpr int speed_pattern[] = {
			0x48, 0x8D, 0x55, 0xD7, 0xF3, 0x0F, 0x10, 0x45, 0xEB, 0xF3, 0x0F, 0x11, 0x75, 0xD7, 0xF3, 0x0F,
			0x11, 0x45, 0xDB, 0xF3, 0x0F, 0x11, 0x7D, 0xDF, 0x48, 0x8B, 0x01, 0xFF, 0x90, 0x40, 0x02, 0x00,
			0x00};
		// Waits until the body has reached the ground before it can be moved.
		static constexpr int ground_pattern[] = {
			0x80, 0xBB, 0x9C, 0x06, 0x00, 0x00, 0x00, 0x74, any, 0x48, 0x8B, 0xCB, 0xE8, any, any, any,
			any, 0x84, 0xC0, 0x74, any, 0xC6, 0x83, 0x9C, 0x06, 0x00, 0x00, 0x00, 0x80, 0xBB, 0x5D, 0x06,
			0x00, 0x00, 0x00};
		// Reads the keys into the direction.
		static constexpr int direction_pattern[] = {0x48, 0x8D, 0xB9, 0x48, 0x06, 0x00, 0x00};
		constexpr std::ptrdiff_t function_size = 0x4E0;
		const std::uint8_t *const place = find_unique(section, place_pattern);
		const std::uint8_t *const speed = find_unique(section, speed_pattern);
		const std::uint8_t *const ground = find_unique(section, ground_pattern);
		return place && place > functions.start && place < functions.start + function_size
			&& speed && speed > functions.update && speed < functions.start
			&& ground && ground > functions.update && ground < functions.start && find_unique(section, direction_pattern);
	}

	// Requires the addresses found by find_addresses and find_road_block_addresses, which also checks the scene of the physics.
	inline bool find_walking_addresses(const HMODULE module, const addresses &source, walking_functions &result)
	{
		// Creates the camera in a garage, and starts it a little later in the same function.
		static constexpr int create_pattern[] = {
			0x8B, 0x05, any, any, any, any, 0x83, 0xF8, 0x04, 0x0F, 0x84, any, any, any, any, 0x48,
			0x8D, 0x0D, any, any, any, any, 0x48, 0x8B, 0x0C, 0xC1, 0x48, 0x85, 0xC9, 0x0F, 0x84, any,
			any, any, any, 0xE8, any, any, any, any, 0x4C, 0x8B, 0xF8, 0x48, 0x85, 0xC0, 0x74, 0x1D,
			0x48, 0x8D, 0x78, 0x08, 0xB9, 0x01, 0x00, 0x00, 0x20};
		static constexpr int start_pattern[] = {
			0x4C, 0x8B, 0x86, 0x68, 0x05, 0x00, 0x00, 0x48, 0x8D, 0x96, 0x60, 0x04, 0x00, 0x00, 0x49, 0x8B,
			0xCF, 0xE8, any, any, any, any, 0xB8, 0xFF, 0xFF, 0xFF, 0xDF, 0xF0, 0x0F, 0xC1, 0x07, 0x49,
			0x8B, 0xD7, 0x49, 0x8B, 0xCE, 0xE8, any, any, any, any};
		// Takes the scene and its physics.
		static constexpr int scene_pattern[] = {
			0x48, 0x8B, 0xF2, 0x4C, 0x89, 0x81, 0x78, 0x06, 0x00, 0x00, 0x49, 0x8B, 0xB8, 0xD0, 0x00, 0x00,
			0x00};
		static constexpr int update_pattern[] = {
			0x48, 0x8B, 0x89, 0x38, 0x06, 0x00, 0x00, 0x0F, 0x28, 0xF1, 0x48, 0x8B, 0x01, 0xFF, 0x90, 0xF0,
			0x00, 0x00, 0x00};
		static constexpr int stop_pattern[] = {
			0x48, 0x8B, 0x15, any, any, any, any, 0x48, 0x8B, 0x05, any, any, any, any, 0x48, 0x89,
			0x82, 0x18, 0x11, 0x00, 0x00, 0x0F, 0xB6, 0x81, 0xA4, 0x06, 0x00, 0x00, 0x38, 0x82, 0x12, 0x11,
			0x00, 0x00};
		// Adds a camera to the list of the ones that are shown instead of the selected one.
		static constexpr int push_pattern[] = {
			0x48, 0x8D, 0x71, 0x60, 0xBA, 0x01, 0x00, 0x00, 0x00, 0x48, 0x8B, 0xCE, 0xE8, any, any, any,
			any, 0x84, 0xC0, 0x74, 0x42, 0x48, 0x8B, 0x4E, 0x10, 0x48, 0x8B, 0x46, 0x08};
		// Removes the last one.
		static constexpr int remove_pattern[] = {
			0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x41, 0x68, 0x48, 0x8B, 0x51, 0x70, 0x48, 0x83, 0xE8, 0x08,
			0x48, 0x83, 0xC1, 0x60, 0x48, 0x8D, 0x14, 0xD0, 0x48, 0x89, 0x54, 0x24, 0x30, 0x48, 0x8D, 0x54,
			0x24, 0x30, 0xE8, any, any, any, any};
		static constexpr int select_pattern[] = {
			0x48, 0x8B, 0x1D, any, any, any, any, 0x8B, 0xFA, 0x48, 0x8B, 0xF1, 0x83, 0x7B, 0x10, 0x0E,
			0x89, 0x53, 0x14, 0x75, 0x08};
		// Reads the time of the frame for the selected camera.
		static constexpr int frame_pattern[] = {
			0x48, 0x8B, 0x1D, any, any, any, any, 0x0F, 0x57, 0xC0, 0xF2, 0x49, 0x0F, 0x2A, 0x84, 0x24,
			0x48, 0x0B, 0x00, 0x00, 0x48, 0x8B, 0xCB};
		// Ignores the keys of the driver while something else is controlled.
		static constexpr int lock_pattern[] = {
			0x4C, 0x8B, 0x05, any, any, any, any, 0x41, 0x83, 0xB8, 0x8C, 0x36, 0x00, 0x00, 0x00, 0x0F,
			0x87, any, any, any, any};
		// Resets the pedals before the keys are read.
		static constexpr int pedal_pattern[] = {
			0x48, 0x89, 0xB3, 0x94, 0x1D, 0x00, 0x00, 0x89, 0xB3, 0x9C, 0x1D, 0x00, 0x00, 0xE8, any, any,
			any, any, 0x0F, 0x28, 0xCF, 0x48, 0x8B, 0xCB, 0xE8};
		// Lets the mouse turn the camera while one of its buttons is held in a garage, and no longer shows the mouse pointer.
		static constexpr int look_pattern[] = {
			0x48, 0x8B, 0x87, 0x40, 0x01, 0x00, 0x00, 0xC6, 0x80, 0x5E, 0x06, 0x00, 0x00, 0x00, 0xC6, 0x80,
			0x5C, 0x06, 0x00, 0x00, 0x01};
		constexpr std::ptrdiff_t start_offset = 0xC4;
		constexpr std::ptrdiff_t scene_offset = 0x25;
		constexpr std::ptrdiff_t update_offset = 0x26;
		constexpr std::ptrdiff_t push_offset = 0x21;
		constexpr std::ptrdiff_t select_offset = 0x12;
		code_section section;
		if (!find_code_section(module, section))
		{
			return false;
		}
		const std::uint8_t *const create = find_unique(section, create_pattern);
		const std::uint8_t *const start = find_unique(section, start_pattern);
		const std::uint8_t *const scene = find_unique(section, scene_pattern);
		const std::uint8_t *const update = find_unique(section, update_pattern);
		const std::uint8_t *const stop = find_unique(section, stop_pattern);
		const std::uint8_t *const push = find_unique(section, push_pattern);
		const std::uint8_t *const remove = find_unique(section, remove_pattern);
		const std::uint8_t *const select = find_unique(section, select_pattern);
		const std::uint8_t *const frame = find_unique(section, frame_pattern);
		const std::uint8_t *const lock = find_unique(section, lock_pattern);
		const std::uint8_t *const pedals = find_unique(section, pedal_pattern);
		if (!create || !start || !scene || !update || !stop || !push || !remove || !select || !frame || !lock || !pedals
			|| !find_unique(section, look_pattern) || start != create + start_offset || resolve_relative(start + 18) != scene - scene_offset
			|| resolve_relative(select + 3) != resolve_relative(frame + 3)
			|| resolve_relative(lock + 3) != source.game_pointer)
		{
			return false;
		}
		result.system_index = resolve_relative(create + 2);
		result.systems = resolve_relative(create + 18);
		result.create = resolve_relative(create + 36);
		result.start = scene - scene_offset;
		result.assign = resolve_relative(start + 38);
		result.update = update - update_offset;
		result.stop = stop;
		result.application_pointer = resolve_relative(stop + 3);
		result.push_camera = push - push_offset;
		result.remove_camera = resolve_relative(remove + 35);
		result.manager_pointer = resolve_relative(select + 3);
		result.select_camera = select - select_offset;
		result.standing_supported = source.find_part && source.set_collision_group && is_standing_supported(section, result);
		return true;
	}

	// Undoes everything that start_walking has changed, also if it was interrupted.
	inline bool stop_walking(const addresses &source, const walking_functions &functions, walking_state &state)
	{
		const bool stopped = protect_reading([&]
		{
			auto *const game = read<std::uint8_t *>(source.game_pointer);
			auto *const manager = read<std::uint8_t *>(functions.manager_pointer);
			if (!game || game != state.game || !manager)
			{
				// The game has already deleted everything.
				return false;
			}
			if (state.locked)
			{
				state.locked = false;
				auto *const locks = reinterpret_cast<std::uint32_t *>(game + 0x368C);
				*locks -= *locks > 0 ? 1 : 0;
			}
			if (state.started)
			{
				state.started = false;
				reinterpret_cast<void (*)(std::uint8_t *)>(reinterpret_cast<std::uintptr_t>(functions.stop))(state.camera);
			}
			if (state.shown)
			{
				state.shown = false;
				auto **const cameras = read<std::uint8_t **>(manager + 0x68);
				const auto count = read<std::uint64_t>(manager + 0x70);
				for (std::uint64_t index = 0; cameras && index < count; ++index)
				{
					if (cameras[index] == state.camera)
					{
						std::uint8_t **position = cameras + index;
						reinterpret_cast<void (*)(std::uint8_t *, std::uint8_t ***)>(
							reinterpret_cast<std::uintptr_t>(functions.remove_camera))(manager + 0x60, &position);
						break;
					}
				}
			}
			if (state.camera)
			{
				reinterpret_cast<void (*)(std::uint8_t **, std::uint8_t *)>(
					reinterpret_cast<std::uintptr_t>(functions.assign))(&state.camera, nullptr);
			}
			auto *const player = read<std::uint8_t *>(game + 0x31B0);
			if (state.view_changed && player)
			{
				reinterpret_cast<void (*)(std::uint8_t *, std::uint32_t)>(
					reinterpret_cast<std::uintptr_t>(functions.select_camera))(player, state.view);
			}
			return true;
		});
		state = walking_state();
		return stopped;
	}

	// Shows the camera for walking at this place, and the keys of the driver no longer control the vehicle. Inside the vehicle, its
	// body does not collide with anything and has to be placed by place_standing in every frame.
	inline bool start_walking(const addresses &source, const walking_functions &functions, const walking_place &place,
		const bool inside, walking_state &state)
	{
		// The selected cameras of the vehicle. There are 14 of them.
		constexpr std::uint32_t outside_view = 1;
		constexpr std::uint32_t inside_view = 2;
		constexpr std::uint32_t view_count = 14;
		state = walking_state();
		const bool started = protect_reading([&]
		{
			auto *const game = read<std::uint8_t *>(source.game_pointer);
			auto *const manager = read<std::uint8_t *>(functions.manager_pointer);
			auto *const player = game ? read<std::uint8_t *>(game + 0x31B0) : nullptr;
			auto *const scene = game ? read<std::uint8_t *>(game + 0x2DA0) : nullptr;
			const auto system_index = read<std::uint32_t>(functions.system_index);
			// Another camera is only shown by the game itself, for example for its photo mode.
			if (!manager || !player || !read<const std::uint8_t *>(player + 0x18) || !scene || !read<const std::uint8_t *>(scene + 0xD0)
				|| system_index >= 4 || read<std::uint64_t>(manager + 0x70) != 0)
			{
				return false;
			}
			auto *const system = read<std::uint8_t *>(functions.systems + system_index * sizeof(void *));
			auto *const camera = system ? reinterpret_cast<std::uint8_t *(*)(std::uint8_t *)>(
				reinterpret_cast<std::uintptr_t>(functions.create))(system) : nullptr;
			if (!camera)
			{
				return false;
			}
			state.game = game;
			reinterpret_cast<void (*)(std::uint8_t **, std::uint8_t *)>(
				reinterpret_cast<std::uintptr_t>(functions.assign))(&state.camera, camera);
			const auto *const table = read<const std::uint8_t *>(camera);
			if (read<const std::uint8_t *>(table + 0x68) != functions.update || read<const std::uint8_t *>(table + 0xE8) != functions.stop)
			{
				return false;
			}
			// The mode without VR.
			*reinterpret_cast<std::uint32_t *>(camera + 0x6A0) = 0;
			reinterpret_cast<void (*)(std::uint8_t *, const walking_place *, std::uint8_t *)>(
				reinterpret_cast<std::uintptr_t>(functions.start))(camera, &place, scene);
			state.started = true;
			if (inside)
			{
				// The vehicle is a solid body without a room inside.
				auto *const body = read<std::uint8_t *>(camera + 0x638);
				if (!functions.standing_supported || !body)
				{
					return false;
				}
				reinterpret_cast<void (*)(std::uint8_t *, std::uint32_t)>(
					reinterpret_cast<std::uintptr_t>(source.set_collision_group))(body, 0);
			}
			reinterpret_cast<void (*)(std::uint8_t *, std::uint8_t *)>(
				reinterpret_cast<std::uintptr_t>(functions.push_camera))(manager, camera);
			if (read<std::uint64_t>(manager + 0x70) != 1)
			{
				return false;
			}
			state.shown = true;
			++*reinterpret_cast<std::uint32_t *>(game + 0x368C);
			state.locked = true;
			// The pedals would keep their last position.
			std::memset(player + 0x1D94, 0, 3 * sizeof(float));
			// The vehicle and its sounds are different from outside.
			const std::uint32_t view = inside ? inside_view : outside_view;
			state.view = read<std::uint32_t>(manager + 0x10);
			if (state.view < view_count && state.view != view)
			{
				state.view_changed = true;
				reinterpret_cast<void (*)(std::uint8_t *, std::uint32_t)>(
					reinterpret_cast<std::uintptr_t>(functions.select_camera))(player, view);
			}
			return true;
		});
		if (!started)
		{
			stop_walking(source, functions, state);
		}
		return started;
	}

	// Moves the camera. The game only does this itself while it is paused, as in a garage. The mouse can turn it, as long as it is not
	// needed for something else.
	inline bool update_walking(const addresses &source, const walking_functions &functions, const walking_state &state,
		const bool turn, float &height)
	{
		return protect_reading([&]
		{
			const auto *const application = read<const std::uint8_t *>(functions.application_pointer);
			if (!application || !state.camera || read<const std::uint8_t *>(source.game_pointer) != state.game)
			{
				return false;
			}
			state.camera[0x65C] = turn ? 1 : 0;
			// The mouse pointer would be shown while the mouse is moved.
			state.camera[0x65E] = 0;
			const auto microseconds = read<std::int64_t>(application + 0xB48);
			reinterpret_cast<void (*)(std::uint8_t *, float)>(reinterpret_cast<std::uintptr_t>(functions.update))(
				state.camera, static_cast<float>(static_cast<double>(microseconds) * 1e-6));
			height = read<float>(state.camera + 0x44);
			return std::isfinite(height);
		});
	}

	// Puts the body of the camera to this place of the eyes, without any movement of its own. Call it before update_walking.
	inline bool place_standing(const walking_state &state, const walking_place &place)
	{
		return protect_reading([&]
		{
			// The eyes above the middle of the body.
			constexpr float eye_height = 0.75f;
			auto *const body = state.camera ? read<std::uint8_t *>(state.camera + 0x638) : nullptr;
			if (!body)
			{
				return false;
			}
			const auto *const table = read<const std::uint8_t *>(body);
			walking_place middle = place;
			middle.y -= eye_height;
			const float speed[3]{};
			reinterpret_cast<void (*)(std::uint8_t *, const walking_place *)>(read<std::uintptr_t>(table + 0xE0))(body, &middle);
			reinterpret_cast<void (*)(std::uint8_t *, const float *)>(read<std::uintptr_t>(table + 0x240))(body, speed);
			// Otherwise the keys are ignored until the body has reached the ground.
			state.camera[0x69C] = 0;
			return true;
		});
	}

	// The direction of the pressed keys and the duration of the frame. x points to the east and z to the south, both are 0 without a
	// key. Call it after update_walking.
	inline bool read_standing_direction(const walking_functions &functions, const walking_state &state, float &x, float &z,
		float &seconds)
	{
		return protect_reading([&]
		{
			const auto *const application = read<const std::uint8_t *>(functions.application_pointer);
			if (!application || !state.camera)
			{
				return false;
			}
			x = read<float>(state.camera + 0x648);
			z = read<float>(state.camera + 0x650);
			seconds = static_cast<float>(static_cast<double>(read<std::int64_t>(application + 0xB48)) * 1e-6);
			return std::isfinite(x) && std::isfinite(z);
		});
	}

	constexpr std::size_t max_part_name = 160;

	// The definition (*.sii) of an installed part. Returns false after the last one or without a vehicle.
	inline bool read_part_file(const addresses &source, const std::size_t index, char (&result)[max_part_name])
	{
		constexpr std::uint64_t max_parts = 1000;
		result[0] = 0;
		return source.find_part && protect_reading([&]
		{
			const auto *const vehicle = reinterpret_cast<const std::uint8_t *>(find_truck(source));
			const auto *const parts = vehicle ? read<const std::uint8_t *>(vehicle + 0x38) : nullptr;
			const std::uint64_t count = parts ? read<std::uint64_t>(parts + 0x10) : 0;
			if (index >= count || count > max_parts)
			{
				return false;
			}
			const auto *const part = read<const std::uint8_t *>(read<const std::uint8_t *>(parts + 0x08) + index * sizeof(void *));
			const char *const name = part ? read<const char *>(part + 0x18) : nullptr;
			std::size_t length = 0;
			while (name && length + 1 < sizeof(result) && name[length] != 0)
			{
				result[length] = name[length];
				++length;
			}
			result[length] = 0;
			return true;
		});
	}
}
