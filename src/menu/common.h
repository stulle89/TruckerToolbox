#pragma once

#include "languages/languages.h"
#include "menu/menu.h"

#include <objidl.h>
#include <gdiplus.h>

#include <string>
#include <vector>

// What the tabs and the window of the menu have in common: sizes, colors, controls and state.
// Only the files of the menu use this header, everything else uses menu/menu.h.
namespace menu_ui
{
	using Gdiplus::Color;
	using Gdiplus::Graphics;
	using Gdiplus::RectF;
	using Gdiplus::REAL;
	using gearbox::preset_count;
	using menu::repair_parts;
	using languages::text_id;
	using menu::trailer_parts;
	using menu::truck_parts;
	using shifting::mode_count;

	// All layout values are logical pixels at 96 DPI.
	// The tabs are tiles to the left of the content. A line through which the game is
	// visible separates them.
	constexpr REAL side_padding = 8;
	// Above and below the tabs and the content.
	constexpr REAL edge_padding = 16;
	constexpr REAL tile_width = 100;
	constexpr REAL tile_height = 78;
	constexpr REAL tile_mark_width = 4;
	constexpr REAL separator_left = side_padding + tile_width + side_padding;
	constexpr REAL separator_width = 4;
	constexpr REAL content_left = separator_left + separator_width + side_padding;
	constexpr REAL content_width = 592;
	constexpr REAL menu_width = content_left + content_width + side_padding;
	constexpr REAL content_top = 62;
	// Space between the edge of a card and its buttons.
	constexpr REAL card_padding = 16;
	constexpr REAL card_content_width = content_width - 2 * card_padding;
	// Space below the content for the last line of the menu.
	constexpr REAL footer_height = 52;
	constexpr REAL corner_radius = 4;
	constexpr REAL pi = 3.14159265f;

	// Colors of the game's own menus, taken from its locale/ui_colors.sui.
	const Color color_window(224, 23, 24, 25);
	const Color color_panel(128, 47, 47, 47);
	const Color color_button(255, 59, 69, 77);
	const Color color_button_hover(255, 76, 91, 102);
	const Color color_tile(150, 66, 68, 70);
	const Color color_tile_hover(130, 76, 91, 102);
	const Color color_tile_symbol(255, 207, 207, 207);
	const Color color_button_disabled(110, 59, 69, 77);
	const Color color_selected(255, 180, 129, 12);
	const Color color_field(255, 57, 57, 57);
	const Color color_field_border(255, 110, 114, 120);
	const Color color_text(255, 236, 236, 236);
	const Color color_muted(255, 166, 166, 166);
	const Color color_disabled(255, 112, 112, 112);
	const Color color_highlight(255, 249, 182, 38);
	const Color color_error(255, 252, 76, 76);
	const Color color_removed(255, 150, 56, 56);
	const Color color_removed_hover(255, 176, 68, 68);
	const Color color_outline(255, 23, 24, 25);

	enum class tab
	{
		info,
		jobs,
		refuel,
		repair,
		tuning,
		vehicle,
		weather,
		graphics,
		gameplay,
		settings
	};

	// The tabs at the top of a tab.
	constexpr REAL category_height = 40;
	constexpr REAL category_gap = 2;
	constexpr int category_count = 5;
	constexpr int gameplay_category_count = 5;
	constexpr int tuning_category_count = 5;
	constexpr int vehicle_category_count = 3;
	constexpr int settings_category_count = 3;
	constexpr int tint_swatch_count = 7;
	constexpr int beacon_swatch_count = 6;
	static_assert(beacon_swatch_count <= tint_swatch_count);
	constexpr int light_section_count = 4;
	constexpr int map_swatch_count = 7;
	// The road, the route with its arrows, the arrow of the vehicle, the areas and the background.
	constexpr int map_part_count = 5;
	// Paved areas, buildings and green areas.
	constexpr int map_area_count = 3;

	enum control_id
	{
		control_none,
		control_close,
		control_tab_info,
		control_tab_jobs,
		control_tab_refuel,
		control_tab_repair,
		control_tab_tuning,
		control_tab_vehicle,
		control_tab_weather,
		control_tab_graphics,
		control_tab_gameplay,
		control_tab_settings,
		control_settings_category_first,
		// Indexed by settings::hotkey_use. The first ones remove the hotkey.
		control_language_first = control_settings_category_first + settings_category_count,
		control_hotkey_clear_first = control_language_first + settings::language_count,
		control_hotkey_first = control_hotkey_clear_first + settings::hotkey_count,
		control_wiper_step_lower = control_hotkey_first + settings::hotkey_count,
		control_wiper_step_raise,
		control_center_menu,
		control_fill,
		control_fill_and_drain,
		control_realistic_limits,
		control_free_limits,
		control_lapse_duration_lower,
		control_lapse_duration_raise,
		control_website,
		control_default_values,
		control_sun,
		control_rain,
		control_snow,
		control_set_time,
		control_time_ring,
		control_time_input,
		control_sleep,
		control_lapse_off,
		control_lapse_slow,
		control_lapse_medium,
		control_lapse_fast,
		control_fuel_slider,
		control_refuel,
		control_price_enabled,
		control_price_lower,
		control_price_raise,
		control_time_enabled,
		control_time_lower,
		control_time_raise,
		control_power_slider,
		control_torque_slider,
		control_axle_slider,
		control_turbo_slider,
		control_shift_time_slider,
		control_tire_grip_slider,
		control_suspension_height_slider,
		control_suspension_stiffness_slider,
		control_suspension_travel_slider,
		control_suspension_speed_slider,
		control_trailer_grip,
		control_reset_grip,
		control_suspension_all,
		control_suspension_front,
		control_suspension_rear,
		control_suspension_wheel_first,
		control_suspension_axle_first = control_suspension_wheel_first + suspension::max_wheels,
		control_move_all = control_suspension_axle_first + suspension::max_wheels / 2,
		control_move_front,
		control_move_rear,
		control_trailer_height,
		control_bus_lowering,
		control_reset_suspension,
		control_tuning_category_first,
		control_reset_engine = control_tuning_category_first + tuning_category_count,
		// The original axle ratio, in front of the examples.
		control_preset_default,
		control_preset_first,
		control_mode_first = control_preset_first + preset_count,
		control_reset_gearbox = control_mode_first + mode_count,
		control_trees_first,
		control_grass_first = control_trees_first + settings::distance_factor_count,
		control_mirrors_default = control_grass_first + settings::distance_factor_count,
		control_mirrors_realistic,
		control_widget_size_default,
		control_widget_size_slider,
		control_widget_position_default,
		control_widget_position_corners,
		control_camera_truck,
		control_camera_trailer,
		control_navigation_default,
		control_navigation_improved,
		control_zoom_default,
		control_zoom_slider,
		control_map_preset_first,
		control_map_copy_colors = control_map_preset_first + settings::map_preset_count,
		control_map_day,
		control_map_night,
		control_map_part_first,
		control_map_area_first = control_map_part_first + map_part_count,
		control_map_default = control_map_area_first + map_area_count,
		control_map_swatch_first,
		control_map_hue_slider = control_map_swatch_first + map_swatch_count,
		control_map_saturation_slider,
		control_map_brightness_slider,
		// The second color has the same controls in the same order.
		control_map_second_first,
		control_light_range_first = 2 * control_map_second_first - control_map_default,
		control_light_brightness_first = control_light_range_first + settings::light_factor_count,
		control_light_color_first = control_light_brightness_first + settings::light_factor_count,
		control_light_angle_first = control_light_color_first + settings::light_color_count,
		control_tint_default = control_light_angle_first + settings::light_angle_count,
		control_tint_first,
		control_hue_slider = control_tint_first + tint_swatch_count,
		control_saturation_slider,
		control_daytime_brightness_first,
		// The ambient lighting and the beacons have the same controls in the same order. The beacons do not use the ones for the brightness.
		control_ambient_first = control_daytime_brightness_first + settings::daytime_brightness_count,
		control_beacon_first = 2 * control_ambient_first - control_tint_default,
		control_barriers_default = control_beacon_first + control_ambient_first - control_tint_default,
		control_barriers_dots,
		// The dots have the same controls as a color of the map, in the same order.
		control_barrier_color_first,
		control_map_mode_menu = control_barrier_color_first + control_map_second_first - control_map_default,
		control_map_mode_overlay,
		control_headlight_leveling,
		control_light_section_first,
		control_cornering_enabled = control_light_section_first + light_section_count,
		control_cornering_indicators,
		control_cornering_reverse,
		control_cornering_brightness_first,
		control_cornering_width_first = control_cornering_brightness_first + settings::cornering_preset_count,
		control_cornering_brightness_slider = control_cornering_width_first + settings::cornering_preset_count,
		control_cornering_width_slider,
		control_always_slider,
		control_always_default,
		control_threshold_slider,
		control_threshold_default,
		control_cornering_speed_slider,
		control_cornering_speed_default,
		control_matrix_enabled,
		control_matrix_only_led,
		control_matrix_brightness_first,
		control_category_first = control_matrix_brightness_first + settings::light_factor_count,
		control_repair_all_wear = control_category_first + category_count,
		control_repair_all_damage,
		control_repair_wear_first,
		control_repair_damage_first = control_repair_wear_first + repair_parts,
		control_no_wear = control_repair_damage_first + repair_parts,
		control_no_damage,
		control_open_workshop,
		control_wiper_slider,
		control_vehicle_category_first,
		// Turns to the next mode.
		control_light_switch = control_vehicle_category_first + vehicle_category_count,
		// Indexed by vehicle::auxiliary_place.
		control_auxiliary_first,
		control_gameplay_category_first = control_auxiliary_first + vehicle::auxiliary_count,
		// The payout of trucks and buses, then the experience points of both.
		control_reward_slider_first = control_gameplay_category_first + gameplay_category_count,
		control_reward_default_first = control_reward_slider_first + settings::reward_count,
		control_after_rewards = control_reward_default_first + settings::reward_count,
		// Indexed by settings::passenger.
		control_passenger_slider_first = control_after_rewards,
		control_passenger_default_first = control_passenger_slider_first + settings::passenger_count,
		control_passenger_preset_first = control_passenger_default_first + settings::passenger_count,
		control_after_passengers = control_passenger_preset_first + settings::passenger_preset_count,
		// Indexed by settings::drunk_level.
		control_drunk_first = control_after_passengers,
		control_after_drunk = control_drunk_first + settings::drunk_level_count,
		control_traffic_slider = control_after_drunk,
		control_traffic_default,
		control_after_traffic,
		// Indexed by settings::road_event.
		control_event_slider_first = control_after_traffic,
		control_event_default_first = control_event_slider_first + settings::event_count,
		// The name, which shows the explanation.
		control_event_name_first = control_event_default_first + settings::event_count,
		control_after_events = control_event_name_first + settings::event_count,
		control_road_blocks_closed = control_after_events,
		control_road_blocks_open,
		control_toll_gates_closed,
		control_toll_gates_open,
		control_hud_tab_first,
		// The last tab is the navi widget.
		// Indexed by settings::widget_visibility.
		control_hud_visibility_first = control_hud_tab_first + settings::widget_count + 1,
		control_hud_place_first = control_hud_visibility_first + settings::widget_visibility_count,
		control_hud_background_slider = control_hud_place_first + settings::widget_place_count,
		control_hud_background_default,
		control_hud_brightness_slider,
		control_hud_brightness_default,
		control_hud_size_slider,
		control_hud_size_default,
		control_hud_separate,
		control_hud_continuous,
		control_hud_designer,
		control_navi_view_default,
		control_navi_view_improved,
		// Indexed by settings::navi_format.
		control_navi_format_first,
		// Indexed by settings::navi_length.
		control_navi_length_first = control_navi_format_first + settings::navi_format_count,
		control_navi_size_slider = control_navi_length_first + settings::navi_length_count,
		control_navi_size_default,
		control_navi_background_slider,
		control_navi_background_default,
		// The places behind the other widgets, indexed by settings::widget_place.
		control_navi_place_first,
		control_after_navi = control_navi_place_first + settings::widget_place_count - 1,
		control_job_planner,
		control_leave_vehicle,
		control_enter_vehicle,
		control_stand_up,
		control_sit_down,
		control_vehicle_first,
		control_skybox_first = control_vehicle_first + vehicle::control_count
	};

	struct control
	{
		int id;
		RectF bounds;
		bool enabled;
	};

	extern menu::state current_state;
	extern menu::request pending_request;
	extern std::vector<control> controls;
	extern tab active_tab;
	extern REAL scale;
	extern int hovered_control;
	extern int pressed_control;
	// The button of the vehicle tab that is held down, or vehicle::no_control.
	extern int held_control;
	// The part of a step that the mouse wheel has been turned.
	extern int wheel_remainder;
	extern bool redraw_needed;
	// The parts to be redrawn if only the control below the mouse or the values in the
	// info tab have changed.
	extern std::vector<RectF> hover_areas;
	extern menu::log_function log_message;

	void log_error(const char *message);
	// The text in the language of the menu.
	const wchar_t *localized(text_id id);
	// The text for the class of the vehicle.
	const wchar_t *vehicle_text(text_id truck, text_id bus, text_id car);
	// "Truck", "Bus" or "Car".
	const wchar_t *class_name(vehicle_class shown);
	// Explains that a vehicle is needed.
	const wchar_t *vehicle_needed_text();
	bool is_vehicle_button(int id);
	// The messages of the mouse are not reliable here, because the game may capture
	// the mouse while a vehicle button is held.
	bool is_left_button_down();
	// Returns the number of whole steps the mouse wheel was turned.
	int wheel_steps(int delta);
	// For the buttons that lower and raise a value. The step is done at once, and repeatedly while
	// the button is held down.
	void start_step(int id, void (*step)(int id));
	void stop_step();
	// Must be called once per frame while the menu is visible.
	void repeat_step();
	void request_settings_change(const settings::values &options);
	std::wstring grouped_digits(std::wstring text);
	// Values that are unknown are shown as a dash.
	std::wstring data_text(float value, int decimals, const wchar_t *unit);
	std::wstring data_text(const units::amount &shown, int decimals);
	// Replaces the only %s of the text.
	std::wstring filled_text(text_id id, const std::wstring &value);
	// Rounded, with its unit.
	std::wstring speed_text(int kilometers_per_hour);
	std::wstring length_text(int meters);
	// Centimeters, or inches with one decimal.
	std::wstring short_length_text(int centimeters);
	// Tons with one decimal, or pounds.
	std::wstring weight_text(float kilograms);
	// In the currency that is selected in the game, with a true minus sign.
	std::wstring money_text(double amount, int decimals = 0);

	// Provided by the window.
	// Adds the controls again and redraws the whole menu.
	void refresh();
	REAL menu_height();
	void set_hovered_control(int id);
}
