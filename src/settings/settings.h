#pragma once

#include "defaults.h"

#include <Windows.h>

#include <array>
#include <string>

// The user settings, stored in TruckerToolbox.ini next to the DLL.
namespace settings
{
	enum class language
	{
		english,
		german,
		french,
		polish,
		turkish,
		// The one of Brazil.
		portuguese,
		spanish,
		italian,
		czech
	};
	constexpr int language_count = 9;

	constexpr unsigned int modifier_control = 1;
	constexpr unsigned int modifier_shift = 2;
	constexpr unsigned int modifier_alt = 4;

	// A key of the keyboard or a button of a game controller, or nothing.
	struct hotkey
	{
		// Only used for keys.
		unsigned int modifiers = 0;
		// The number of the key or of the button, or 0 for nothing.
		int key = 0;
		// The device of controllers::button, or 0 for the keyboard.
		unsigned int device = 0;

		bool is_assigned() const
		{
			return key != 0;
		}
	};

	bool operator==(const hotkey &first, const hotkey &second);
	bool operator!=(const hotkey &first, const hotkey &second);

	// What a hotkey does. The first ones open and close the menu.
	constexpr int menu_hotkey_count = 3;

	enum class hotkey_use
	{
		menu,
		// Gets out of the vehicle and in again.
		walking = menu_hotkey_count,
		// Stand up and sit down inside the vehicle.
		standing,
		wipers_slower,
		wipers_faster
	};

	constexpr int hotkey_count = static_cast<int>(hotkey_use::wipers_faster) + 1;

	struct hotkey_list
	{
		hotkey items[hotkey_count];

		hotkey &operator[](const hotkey_use use)
		{
			return items[static_cast<int>(use)];
		}
		const hotkey &operator[](const hotkey_use use) const
		{
			return items[static_cast<int>(use)];
		}
		// At least one of the hotkeys of the menu is assigned.
		bool opens_menu() const;
	};

	// In tenths of a stage of the wipers.
	constexpr int lowest_wiper_step = 1;
	constexpr int highest_wiper_step = 10;

	// The upper left corner of the menu in pixels, relative to the monitor of the game.
	// Left and top are only used if the menu is not centered.
	struct position
	{
		bool centered = true;
		int left = 0;
		int top = 0;
	};

	bool operator==(const position &first, const position &second);
	bool operator!=(const position &first, const position &second);

	// Options of refueling and charging. Price and duration are kept separately for
	// diesel and electric trucks, everything else applies to both.
	struct refuel_options
	{
		bool price_enabled = TRUCKERTOOLBOX_USE_PRICE;
		bool time_enabled = TRUCKERTOOLBOX_USE_TIME;
		// In cents.
		int price_per_liter = TRUCKERTOOLBOX_PRICE_PER_LITER;
		int price_per_kwh = TRUCKERTOOLBOX_PRICE_PER_KWH;
		// In tenths of a second.
		int time_per_liter = TRUCKERTOOLBOX_TIME_PER_LITER;
		int time_per_kwh = TRUCKERTOOLBOX_TIME_PER_KWH;
		// The fuel level can also be lowered.
		bool drain_enabled = TRUCKERTOOLBOX_DRAIN_ENABLED;
	};

	constexpr int price_step = 1;
	constexpr int lowest_price = price_step;
	constexpr int highest_price = 1000;
	constexpr int time_step = 5;
	constexpr int lowest_time = time_step;
	constexpr int highest_time = 600;

	constexpr bool is_valid_price(const int price)
	{
		return price >= lowest_price && price <= highest_price && price % price_step == 0;
	}

	constexpr bool is_valid_time(const int time)
	{
		return time >= lowest_time && time <= highest_time && time % time_step == 0;
	}

	static_assert(is_valid_price(TRUCKERTOOLBOX_PRICE_PER_LITER) && is_valid_price(TRUCKERTOOLBOX_PRICE_PER_KWH),
		"The prices in defaults.txt must be between 0.01 and 10.00.");
	static_assert(is_valid_time(TRUCKERTOOLBOX_TIME_PER_LITER) && is_valid_time(TRUCKERTOOLBOX_TIME_PER_KWH),
		"The times in defaults.txt must be between 0.5 and 60.0 in steps of 0.5.");

	bool operator==(const refuel_options &first, const refuel_options &second);
	bool operator!=(const refuel_options &first, const refuel_options &second);

	// How fast the sun and the sky move to a new time. The time changes at once if the
	// time lapse is off.
	enum class time_lapse_speed
	{
		off,
		slow,
		medium,
		fast
	};

	// The real time that an in-game hour takes at the slow speed, in seconds.
	constexpr int shortest_lapse_duration = 3;
	constexpr int longest_lapse_duration = 180;

	constexpr bool is_valid_lapse_duration(const int duration)
	{
		return duration >= shortest_lapse_duration && duration <= longest_lapse_duration;
	}

	static_assert(is_valid_lapse_duration(TRUCKERTOOLBOX_TIME_LAPSE_DURATION),
		"TimeLapseSeconds in defaults.txt must be between 3 and 180.");

	// In-game minutes per real second, or 0 if the time lapse is off. The medium speed is twice
	// and the fast one three times as fast as the slow one.
	constexpr double minutes_per_second(const time_lapse_speed speed, const int duration)
	{
		const int factor = speed == time_lapse_speed::off ? 0 : speed == time_lapse_speed::slow ? 1
			: speed == time_lapse_speed::medium ? 2 : 3;
		return factor * 60.0 / duration;
	}

	constexpr int distance_factor_count = 3;
	constexpr int distance_factors[distance_factor_count] = {1, 2, 4};

	// The size of the mirrors at the edges of the screen, in percent of the one of the game.
	constexpr int lowest_widget_size = 25;
	constexpr int highest_widget_size = 150;
	constexpr int standard_widget_size = 100;
	constexpr int widget_size_step = 5;

	constexpr int light_factor_count = 4;
	// Multiples of the range and the brightness of the headlights, in tenths.
	constexpr int light_factors[light_factor_count] = {10, 15, 20, 30};

	// The factors for the money and the experience points of a job, in tenths. The first two are the payout.
	enum class reward
	{
		truck_payout,
		bus_payout,
		truck_experience,
		bus_experience
	};
	constexpr int reward_count = 4;
	// 10 leaves the values of the game or a mod as they are.
	constexpr int standard_reward = 10;
	constexpr int lowest_reward = 0;
	constexpr int highest_reward = 500;

	struct reward_factors
	{
		// Indexed by reward.
		int values[reward_count] = {standard_reward, standard_reward, standard_reward, standard_reward};

		int &operator[](const int index)
		{
			return values[index];
		}

		int operator[](const int index) const
		{
			return values[index];
		}
	};

	bool operator==(const reward_factors &first, const reward_factors &second);
	bool operator!=(const reward_factors &first, const reward_factors &second);

	// How sensitive the passengers of a bus are, in hundredths.
	enum class passenger
	{
		acceleration,
		delay,
		speed,
		offence,
		collision
	};
	constexpr int passenger_count = 5;
	// 100 leaves the values of the game or a mod as they are, 0 switches the penalty off.
	constexpr int standard_passenger = 100;
	constexpr int highest_passenger = 200;
	constexpr int passenger_step = 5;
	constexpr int passenger_preset_count = 5;
	// The presets use the same sensitivity for everything.
	constexpr int passenger_presets[passenger_preset_count] = {0, 50, standard_passenger, 150, highest_passenger};

	struct passenger_factors
	{
		// Indexed by passenger.
		int values[passenger_count] = {standard_passenger, standard_passenger, standard_passenger, standard_passenger,
			standard_passenger};

		int &operator[](const int index)
		{
			return values[index];
		}

		int operator[](const int index) const
		{
			return values[index];
		}
	};

	bool operator==(const passenger_factors &first, const passenger_factors &second);
	bool operator!=(const passenger_factors &first, const passenger_factors &second);

	// The density of the traffic is a multiple of the one of the game, in tenths. 0 switches the traffic off.
	constexpr int standard_traffic = 10;
	constexpr int highest_traffic = 100;

	// The random events at the roads.
	enum class road_event
	{
		accident,
		roadwork,
		// Also the customs.
		police,
		// Also traffic cones.
		barrier,
		// Tires and trash.
		debris,
		city,
		// Helicopters, planes and birds.
		sky
	};
	constexpr int event_count = 7;
	// The frequency is a multiple of the one of the game or a mod, in tenths. 0 switches the events off.
	constexpr int standard_event = 10;
	constexpr int highest_event = 50;

	struct event_factors
	{
		// Indexed by road_event.
		int values[event_count] = {standard_event, standard_event, standard_event, standard_event, standard_event,
			standard_event, standard_event};

		int &operator[](const int index)
		{
			return values[index];
		}

		int operator[](const int index) const
		{
			return values[index];
		}
	};

	bool operator==(const event_factors &first, const event_factors &second);
	bool operator!=(const event_factors &first, const event_factors &second);

	enum class light_color
	{
		standard,
		halogen,
		xenon,
		led
	};
	constexpr int light_color_count = 4;

	enum class light_angle
	{
		standard,
		wide,
		extra_wide
	};
	constexpr int light_angle_count = 3;

	// The lowest angle of the light, or 0 for the one of the game.
	constexpr int light_degrees(const light_angle angle)
	{
		return angle == light_angle::wide ? 80 : angle == light_angle::extra_wide ? 95 : 0;
	}

	// The color of the daytime running lights, of the ambient lighting or of the beacons.
	struct light_tint
	{
		// The color of the game is used otherwise.
		bool custom = false;
		// From 0 to highest_hue, in degrees.
		int hue = 0;
		// From 0 for white to highest_saturation for the pure color.
		int saturation = 0;
	};
	constexpr int highest_hue = 359;
	constexpr int highest_saturation = 100;

	bool operator==(const light_tint &first, const light_tint &second);
	bool operator!=(const light_tint &first, const light_tint &second);

	struct matrix_options
	{
		bool enabled = TRUCKERTOOLBOX_MATRIX_HIGH_BEAM;
		// A multiple of the original high beam, one of light_factors.
		int brightness = TRUCKERTOOLBOX_MATRIX_BRIGHTNESS;
		// The normal high beam of the game is used while the headlights have another color.
		bool only_led = TRUCKERTOOLBOX_MATRIX_ONLY_LED;
	};

	bool operator==(const matrix_options &first, const matrix_options &second);

	// The brightness of the cornering lights in percent of the low beam, and their width in degrees.
	constexpr int lowest_cornering_brightness = 10;
	constexpr int highest_cornering_brightness = 200;
	constexpr int cornering_brightness_step = 5;
	constexpr int lowest_cornering_width = 40;
	constexpr int highest_cornering_width = 120;
	constexpr int cornering_width_step = 5;
	// The buttons of both: weak, standard and strong, or narrow, standard and wide.
	constexpr int cornering_preset_count = 3;
	constexpr int cornering_brightness_presets[cornering_preset_count] = {25, 50, 100};
	constexpr int cornering_width_presets[cornering_preset_count] = {50, 80, 110};

	// The part of the full steering from which the cornering light of this side is on, in percent.
	constexpr int lowest_steering_threshold = 0;
	constexpr int highest_steering_threshold = 90;
	constexpr int steering_threshold_step = 5;
	// The speed from which the cornering lights stay off, in km/h.
	// Up to this speed in km/h, the lights are always on. 0 = off.
	constexpr int lowest_always_speed = 0;
	constexpr int highest_always_speed = 20;
	constexpr int always_speed_step = 1;
	constexpr int lowest_cornering_speed = 20;
	constexpr int highest_cornering_speed = 100;
	constexpr int cornering_speed_step = 5;

	struct cornering_options
	{
		bool enabled = TRUCKERTOOLBOX_CORNERING_LIGHTS;
		int brightness = TRUCKERTOOLBOX_CORNERING_LIGHT_BRIGHTNESS;
		int width = TRUCKERTOOLBOX_CORNERING_LIGHT_WIDTH;
		// Not by the hazard warning.
		bool indicators = TRUCKERTOOLBOX_CORNERING_LIGHT_INDICATORS;
		// In percent of the full steering, 0 = off.
		int steering_threshold = TRUCKERTOOLBOX_CORNERING_LIGHT_THRESHOLD;
		// Both sides below this speed in km/h, 0 = off.
		int always_speed = TRUCKERTOOLBOX_CORNERING_LIGHT_ALWAYS;
		// Both sides while the reverse gear is used.
		bool reverse = TRUCKERTOOLBOX_CORNERING_LIGHT_REVERSE;
		int speed_limit = TRUCKERTOOLBOX_CORNERING_LIGHT_SPEED;
	};

	bool operator==(const cornering_options &first, const cornering_options &second);

	// How many sounds of drunk passengers play at the same time in a bus.
	enum class drunk_level
	{
		off,
		medium,
		strong
	};
	constexpr int drunk_level_count = 3;

	// The brightness of the daytime running lights, with and without the low beam. The standard is
	// the full brightness without it and depends on the vehicle with it.
	enum class daytime_brightness
	{
		standard,
		off,
		dimmed,
		full
	};
	constexpr int daytime_brightness_count = 4;

	// From 0 to 1, or a negative number for the one of the game.
	constexpr float daytime_level(const daytime_brightness brightness)
	{
		return brightness == daytime_brightness::standard ? -1.0f : brightness == daytime_brightness::off ? 0.0f
			: brightness == daytime_brightness::dimmed ? 0.4f : 1.0f;
	}

	// The brightness of the ambient lighting.
	enum class ambient_brightness
	{
		standard,
		off,
		dimmed,
		bright
	};
	constexpr int ambient_brightness_count = 4;

	// A multiple of the brightness of the game.
	constexpr float ambient_level(const ambient_brightness brightness)
	{
		return brightness == ambient_brightness::standard ? 1.0f : brightness == ambient_brightness::off ? 0.0f
			: brightness == ambient_brightness::dimmed ? 0.4f : 3.0f;
	}

	constexpr int lowest_zoom = 100;
	constexpr int highest_zoom = 10000;

	// The parts of the map on the navigation devices whose color can be changed.
	enum class map_element
	{
		// The roads that were already discovered.
		road,
		undiscovered_road,
		route,
		// The arrows on the route.
		route_arrows,
		// The arrow that shows the position of the vehicle.
		vehicle_arrow,
		background,
		// The areas of companies, service stations and other premises. Each kind is followed by the
		// one for the areas that are not discovered.
		paved_area,
		undiscovered_paved_area,
		building,
		undiscovered_building,
		green_area,
		undiscovered_green_area
	};
	constexpr int map_element_count = 12;

	struct map_color
	{
		// The color of the game is used otherwise.
		bool custom = false;
		int hue = 0;
		int saturation = 0;
		// From 0 for black to highest_map_brightness.
		int brightness = 0;
	};
	constexpr int highest_map_brightness = 100;

	bool operator==(const map_color &first, const map_color &second);
	bool operator!=(const map_color &first, const map_color &second);

	// All colors of the map.
	struct map_palette
	{
		// Indexed by map_element.
		map_color colors[map_element_count];

		map_color &operator[](const map_element element)
		{
			return colors[static_cast<int>(element)];
		}

		const map_color &operator[](const map_element element) const
		{
			return colors[static_cast<int>(element)];
		}
	};

	bool operator==(const map_palette &first, const map_palette &second);
	bool operator!=(const map_palette &first, const map_palette &second);

	enum class map_preset
	{
		// The colors of the game.
		game,
		// Based on Google Maps.
		maps,
		// The own colors of the player.
		custom
	};
	constexpr int map_preset_count = 3;

	// What the widget can show. Everything that exists for trucks and for buses is one entry.
	enum class widget_item
	{
		time,
		real_time,
		rest,
		mandatory_break,
		speed,
		speed_limit,
		engine_speed,
		gear,
		retarder,
		engine_brake,
		cruise_control,
		adaptive_cruise_control,
		lane_assistant,
		fuel,
		blinkers,
		lights,
		lamps,
		g_force,
		destination,
		distance,
		driving_time,
		arrival,
		remaining_time,
		cargo,
		income,
		satisfaction,
		damage,
		money
	};
	constexpr int widget_item_count = static_cast<int>(widget_item::money) + 1;

	// The selected entries in their order. Each one can only be there once.
	struct widget_items
	{
		int count = 0;
		widget_item items[widget_item_count]{};

		bool contains(widget_item item) const;
		// Moves the entry to the position. It is added if it is not there yet.
		void place(widget_item item, int index);
		void remove(widget_item item);
	};

	bool operator==(const widget_items &first, const widget_items &second);
	bool operator!=(const widget_items &first, const widget_items &second);

	enum class widget_place
	{
		top_left,
		top,
		top_right,
		bottom_left,
		bottom,
		bottom_right,
		// Moved with the mouse.
		free
	};
	// The places at the edges of the screen, three at the top and three at the bottom.
	constexpr int widget_place_count = static_cast<int>(widget_place::free);

	// The center of the widget as a part of the screen, so that it does not depend on the resolution.
	struct widget_position
	{
		widget_place place = widget_place::top;
		// Only used for a free position.
		int x = 0;
		int y = 0;
		// Behind the widgets at the edge of the screen: below the upper ones or above the lower ones. Only for the navi widget.
		bool behind = false;
	};
	constexpr int highest_widget_position = 10000;

	bool operator==(const widget_position &first, const widget_position &second);
	bool operator!=(const widget_position &first, const widget_position &second);

	// The opacity of the background in percent, like the option for the widgets of the game.
	constexpr int highest_widget_background = 100;
	constexpr int widget_background_step = 5;
	// The brightness of the texts and symbols in percent. They would not be visible at 0.
	constexpr int lowest_widget_brightness = 20;
	constexpr int highest_widget_brightness = 100;
	constexpr int widget_brightness_step = 5;
	// The size of the widgets and of the navi widget in percent of the standard size. The mirror widgets have their own limits.
	constexpr int lowest_hud_size = 50;
	constexpr int highest_hud_size = 200;
	constexpr int hud_size_step = 5;

	// When a widget is shown, like the option for the widgets of the game.
	enum class widget_visibility
	{
		off,
		on,
		// Only while the camera is in the vehicle.
		inside,
		// Only while the camera is outside of the vehicle.
		outside
	};
	constexpr int widget_visibility_count = static_cast<int>(widget_visibility::outside) + 1;

	struct widget_options
	{
		widget_visibility visibility = TRUCKERTOOLBOX_WIDGET_VISIBILITY;
		widget_position position = {TRUCKERTOOLBOX_WIDGET_PLACE};
		int background = TRUCKERTOOLBOX_WIDGET_BACKGROUND;
		int brightness = TRUCKERTOOLBOX_WIDGET_BRIGHTNESS;
		int size = TRUCKERTOOLBOX_WIDGET_SIZE;
		// One background for the whole widget instead of one for each entry.
		bool continuous = TRUCKERTOOLBOX_WIDGET_CONTINUOUS;
		widget_items items = {TRUCKERTOOLBOX_WIDGET_ITEM_COUNT, {TRUCKERTOOLBOX_WIDGET_ITEMS}};
	};

	bool operator==(const widget_options &first, const widget_options &second);
	bool operator!=(const widget_options &first, const widget_options &second);

	constexpr int widget_count = 6;
	// All widgets have the default settings from defaults.txt, but each one has a place of its own.
	std::array<widget_options, widget_count> default_widgets();

	// The shape of the widget with the map, like a navigation on a phone.
	enum class navi_format
	{
		landscape,
		portrait,
		square
	};
	constexpr int navi_format_count = static_cast<int>(navi_format::square) + 1;

	// The longer side of the widget with the map. A square one has only one length.
	enum class navi_length
	{
		shorter,
		standard,
		longer
	};
	constexpr int navi_length_count = static_cast<int>(navi_length::longer) + 1;

	struct navi_options
	{
		widget_visibility visibility = TRUCKERTOOLBOX_NAVI_WIDGET_VISIBILITY;
		widget_position position = {TRUCKERTOOLBOX_NAVI_WIDGET_PLACE};
		// The vehicle is closer to the lower edge, and the road ahead is larger, as in improved_navigation.
		bool improved = TRUCKERTOOLBOX_NAVI_WIDGET_IMPROVED;
		navi_format format = TRUCKERTOOLBOX_NAVI_WIDGET_FORMAT;
		navi_length length = TRUCKERTOOLBOX_NAVI_WIDGET_LENGTH;
		int size = TRUCKERTOOLBOX_NAVI_WIDGET_SIZE;
		int background = TRUCKERTOOLBOX_NAVI_WIDGET_BACKGROUND;
	};

	bool operator==(const navi_options &first, const navi_options &second);
	bool operator!=(const navi_options &first, const navi_options &second);

	// The initial values are the default settings from defaults.txt.
	struct values
	{
		// Only the menu has a hotkey by default.
		hotkey_list hotkeys = {{{TRUCKERTOOLBOX_HOTKEY_MODIFIERS, TRUCKERTOOLBOX_HOTKEY_KEY}}};
		// The change of the speed by a hotkey for the wipers.
		int wiper_step = TRUCKERTOOLBOX_WIPER_STEP;
		language menu_language = TRUCKERTOOLBOX_LANGUAGE;
		position menu_position;
		refuel_options refuel;
		time_lapse_speed time_lapse = TRUCKERTOOLBOX_TIME_LAPSE_SPEED;
		int time_lapse_duration = TRUCKERTOOLBOX_TIME_LAPSE_DURATION;
		// The driver sleeps while the time is set in the weather tab or passes because of charging.
		bool sleep = TRUCKERTOOLBOX_SLEEP;
		// The limits for tuning depend on the installed engine.
		bool realistic_tuning = TRUCKERTOOLBOX_REALISTIC_TUNING;
		// A changed grip of the tires also applies to the trailers.
		bool trailer_grip = TRUCKERTOOLBOX_TRAILER_GRIP;
		// The trailers get the same height as the rear wheels of the truck.
		bool trailer_height = TRUCKERTOOLBOX_TRAILER_HEIGHT;
		// A standing bus is lowered on the side of its entrance doors while they are open.
		bool bus_lowering = TRUCKERTOOLBOX_BUS_LOWERING;
		// Multiples of the distances for detailed vegetation, one of distance_factors.
		int tree_distance = TRUCKERTOOLBOX_TREE_DISTANCE;
		int grass_distance = TRUCKERTOOLBOX_GRASS_DISTANCE;
		// The mirrors use a field of view like real ones instead of the one of the game.
		bool realistic_mirrors = TRUCKERTOOLBOX_REALISTIC_MIRRORS;
		int mirror_widget_size = TRUCKERTOOLBOX_MIRROR_WIDGET_SIZE;
		// They are moved from their place in the game into the corners of the screen.
		bool mirror_widgets_in_corners = TRUCKERTOOLBOX_MIRROR_WIDGETS_IN_CORNERS;
		// Trucks show the pictures of a reversing camera on their display.
		bool reversing_camera_truck = TRUCKERTOOLBOX_REVERSING_CAMERA_TRUCK;
		bool reversing_camera_trailer = TRUCKERTOOLBOX_REVERSING_CAMERA_TRAILER;
		// Navigation devices show the road ahead larger than defined by the game.
		bool improved_navigation = TRUCKERTOOLBOX_IMPROVED_NAVIGATION;
		// The distance of the camera from the map, or 0 for the step that is selected in the game.
		int navigation_zoom = TRUCKERTOOLBOX_NAVIGATION_ZOOM;
		// Which colors the map uses. The own ones are kept while another preset is selected.
		map_preset map_colors_preset = TRUCKERTOOLBOX_NAVIGATION_COLORS;
		// The own colors of the map for the day and for the night.
		map_palette day_map_colors = {{TRUCKERTOOLBOX_NAVIGATION_ROAD_COLOR, TRUCKERTOOLBOX_NAVIGATION_ROAD_COLOR_2,
			TRUCKERTOOLBOX_NAVIGATION_ROUTE_COLOR, TRUCKERTOOLBOX_NAVIGATION_ROUTE_COLOR_2, TRUCKERTOOLBOX_NAVIGATION_ARROW_COLOR,
			TRUCKERTOOLBOX_NAVIGATION_BACKGROUND_COLOR, TRUCKERTOOLBOX_NAVIGATION_PAVED_AREA_COLOR, TRUCKERTOOLBOX_NAVIGATION_PAVED_AREA_COLOR_2,
			TRUCKERTOOLBOX_NAVIGATION_BUILDING_COLOR, TRUCKERTOOLBOX_NAVIGATION_BUILDING_COLOR_2,
			TRUCKERTOOLBOX_NAVIGATION_GREEN_AREA_COLOR, TRUCKERTOOLBOX_NAVIGATION_GREEN_AREA_COLOR_2}};
		map_palette night_map_colors = {{TRUCKERTOOLBOX_NAVIGATION_NIGHT_ROAD_COLOR,
			TRUCKERTOOLBOX_NAVIGATION_NIGHT_ROAD_COLOR_2,
			TRUCKERTOOLBOX_NAVIGATION_NIGHT_ROUTE_COLOR, TRUCKERTOOLBOX_NAVIGATION_NIGHT_ROUTE_COLOR_2,
			TRUCKERTOOLBOX_NAVIGATION_NIGHT_ARROW_COLOR, TRUCKERTOOLBOX_NAVIGATION_NIGHT_BACKGROUND_COLOR,
			TRUCKERTOOLBOX_NAVIGATION_NIGHT_PAVED_AREA_COLOR, TRUCKERTOOLBOX_NAVIGATION_NIGHT_PAVED_AREA_COLOR_2,
			TRUCKERTOOLBOX_NAVIGATION_NIGHT_BUILDING_COLOR, TRUCKERTOOLBOX_NAVIGATION_NIGHT_BUILDING_COLOR_2,
			TRUCKERTOOLBOX_NAVIGATION_NIGHT_GREEN_AREA_COLOR, TRUCKERTOOLBOX_NAVIGATION_NIGHT_GREEN_AREA_COLOR_2}};
		// The colors for the night are used now. The file does not contain this, the low beam selects it.
		bool night_map_mode = false;
		// Multiples of the values of the headlights, one of light_factors.
		int light_range = TRUCKERTOOLBOX_LIGHT_RANGE;
		int light_brightness = TRUCKERTOOLBOX_LIGHT_BRIGHTNESS;
		light_color headlight_color = TRUCKERTOOLBOX_LIGHT_COLOR;
		light_angle headlight_angle = TRUCKERTOOLBOX_LIGHT_ANGLE;
		// The headlights move down and up when they are switched on for the first time.
		bool headlight_leveling = TRUCKERTOOLBOX_HEADLIGHT_LEVELING;
		light_tint daytime_color = TRUCKERTOOLBOX_DAYTIME_LIGHT_COLOR;
		daytime_brightness daytime_light_brightness = TRUCKERTOOLBOX_DAYTIME_LIGHT_BRIGHTNESS;
		light_tint ambient_color = TRUCKERTOOLBOX_AMBIENT_LIGHT_COLOR;
		ambient_brightness ambient_light_brightness = TRUCKERTOOLBOX_AMBIENT_LIGHT_BRIGHTNESS;
		light_tint beacon_color = TRUCKERTOOLBOX_BEACON_COLOR;
		matrix_options matrix_high_beam;
		cornering_options cornering_lights;
		// Small dots instead of the symbols of the game at roads that cannot be used.
		bool barrier_dots = TRUCKERTOOLBOX_BARRIER_DOTS;
		map_color barrier_color = TRUCKERTOOLBOX_BARRIER_COLOR;
		// The key for the map opens the overlay of the convoy mode instead of the menu.
		bool map_overlay = TRUCKERTOOLBOX_MAP_OVERLAY;
		// The vehicle passes through the invisible walls at roads that cannot be used.
		bool open_road_blocks = TRUCKERTOOLBOX_OPEN_ROAD_BLOCKS;
		// The vehicle passes through the closed gates of toll stations and borders.
		bool open_toll_gates = TRUCKERTOOLBOX_OPEN_TOLL_GATES;
		reward_factors rewards = {{TRUCKERTOOLBOX_TRUCK_PAYOUT, TRUCKERTOOLBOX_BUS_PAYOUT, TRUCKERTOOLBOX_TRUCK_XP,
			TRUCKERTOOLBOX_BUS_XP}};
		passenger_factors passengers = {{TRUCKERTOOLBOX_PASSENGER_G_FORCE, TRUCKERTOOLBOX_PASSENGER_DELAY,
			TRUCKERTOOLBOX_PASSENGER_SPEED, TRUCKERTOOLBOX_PASSENGER_OFFENCES, TRUCKERTOOLBOX_PASSENGER_COLLISIONS}};
		drunk_level drunk_passengers = TRUCKERTOOLBOX_DRUNK_PASSENGERS;
		int traffic_density = TRUCKERTOOLBOX_TRAFFIC_DENSITY;
		event_factors events = {{TRUCKERTOOLBOX_EVENT_ACCIDENTS, TRUCKERTOOLBOX_EVENT_ROADWORKS, TRUCKERTOOLBOX_EVENT_POLICE,
			TRUCKERTOOLBOX_EVENT_BARRIERS, TRUCKERTOOLBOX_EVENT_DEBRIS, TRUCKERTOOLBOX_EVENT_CITY, TRUCKERTOOLBOX_EVENT_SKY}};
		// The widget of the plugin, not the ones of the game.
		std::array<widget_options, widget_count> widgets = default_widgets();
		navi_options navi;
		// Existing damage or wear is repaired and new one is prevented.
		bool no_damage = TRUCKERTOOLBOX_NO_DAMAGE;
		bool no_wear = TRUCKERTOOLBOX_NO_WEAR;

		// The colors of the selected preset.
		const map_palette &map_colors_for(bool night) const;
		const map_palette &used_map_colors() const
		{
			return map_colors_for(night_map_mode);
		}
		// For changing the used colors. The ones of another preset are taken over as own colors before.
		map_palette &change_map_colors();
	};

	bool operator==(const values &first, const values &second);
	bool operator!=(const values &first, const values &second);

	enum class hotkey_check
	{
		valid,
		// The key is used for typing and must be combined with Ctrl or Alt.
		modifier_required,
		not_supported
	};
	hotkey_check check_hotkey(const hotkey &combination);

	// The English text is also used in the file. It contains the device of a button.
	std::wstring hotkey_text(const hotkey &combination, language text_language);
	// The name of a button without its device.
	std::wstring button_text(const hotkey &combination, language text_language);

	enum class load_result
	{
		loaded,
		// The file or some of its entries do not exist yet.
		incomplete,
		// The default is used for each setting that could not be read.
		invalid_value
	};
	load_result load(values &result);
	bool save(const values &new_values);
	// Deletes the entries that this version does not use, for example those of earlier versions. The
	// known ones are those that save writes, so new settings need no change here.
	bool remove_unknown_entries();
	// Writes a new file. Everything else in the old one is removed, for example
	// entries of earlier versions.
	bool rebuild(const values &new_values);
}
