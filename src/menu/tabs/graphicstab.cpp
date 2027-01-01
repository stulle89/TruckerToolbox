#include "menu/tabs/tabs.h"

#include "menu/colorpicker.h"
#include "menu/designer.h"
#include "menu/symbols.h"

#include <windowsx.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <initializer_list>
#include <string>
#include <vector>

using namespace menu_ui;

// The widget, the mirrors, the navigation with its colors, the lights and the distances of the vegetation.
namespace
{
	constexpr int category_columns = category_count <= 5 ? category_count : (category_count + 1) / 2;
	constexpr int category_rows = (category_count + category_columns - 1) / category_columns;
	// The card below the categories. Each of its rows has a heading and buttons.
	constexpr REAL graphics_label_top = content_top + category_rows * (category_height + category_gap) - category_gap + 16;
	constexpr REAL graphics_top = graphics_label_top + 22;
	constexpr REAL graphics_heading_height = 18;
	constexpr REAL graphics_button_height = 40;
	constexpr REAL graphics_button_gap = 12;
	constexpr REAL graphics_row_height = graphics_heading_height + 8 + graphics_button_height;
	constexpr REAL graphics_row_gap = 20;
	constexpr REAL graphics_notice_gap = 12;
	constexpr REAL graphics_notice_height = 18;
	// The labels below a slider.
	constexpr REAL zoom_label_height = 16;
	// The tabs of the widgets and of the lights, below the categories.
	constexpr REAL section_tab_height = 34;
	constexpr REAL section_tab_gap = 10;
	// The first card of the lights. It has a heading, unlike the one of the widgets.
	constexpr REAL light_top = graphics_top + section_tab_height + section_tab_gap;
	// The rows for the lights have their name on the left side of the buttons.
	constexpr int headlight_rows = 4;
	// The switch for the leveling is below them. The gap is as small as necessary, so that the three cards fit into the height of the menu.
	constexpr REAL leveling_gap = 10;
	constexpr REAL leveling_top = light_top + card_padding + headlight_rows * color_row_height
		+ (headlight_rows - 1) * color_row_gap + leveling_gap;
	constexpr REAL headlight_card_height = leveling_top + switch_height + card_padding - light_top;
	// From one card to the next one, with its heading.
	constexpr REAL light_card_gap = 18 + 22;
	constexpr REAL daytime_top = light_top + headlight_card_height + light_card_gap;
	// The cards of the daytime running lights, of the ambient lighting and of the beacons have the same controls.
	static_assert(settings::ambient_brightness_count == settings::daytime_brightness_count);
	constexpr int tint_controls = control_ambient_first - control_tint_default;
	constexpr REAL tint_row_gap = 12;
	// Below the upper edge of the card.
	constexpr REAL tint_top = card_padding + color_row_height + 14;
	constexpr REAL tint_brightness_top = tint_top + 2 * color_slider_height + tint_row_gap + 14;
	constexpr REAL tint_card_height = tint_brightness_top + color_row_height + card_padding;
	constexpr REAL beacon_top = daytime_top + tint_card_height + light_card_gap;
	// Without a row for the brightness.
	constexpr REAL beacon_card_height = tint_top + 2 * color_slider_height + tint_row_gap + card_padding;
	// The cards of the cornering lights: the switch with the brightness and the width, and what activates them.
	constexpr REAL cornering_row_gap = 18;
	constexpr REAL cornering_switch_top = light_top + card_padding;
	// The brightness and the width have a slider below their buttons.
	constexpr REAL preset_bar_top = color_row_height + 14;
	constexpr REAL preset_label_gap = 6;
	constexpr REAL preset_row_height = preset_bar_top + color_bar_height + preset_label_gap + zoom_label_height;
	constexpr REAL cornering_brightness_top = cornering_switch_top + switch_height + cornering_row_gap;
	constexpr REAL cornering_width_top = cornering_brightness_top + preset_row_height + cornering_row_gap;
	constexpr REAL cornering_card_height = cornering_width_top + preset_row_height + card_padding - light_top;
	constexpr REAL activation_top = light_top + cornering_card_height + light_card_gap;
	// The two switches are next to each other, each with a name and an explanation below it.
	constexpr REAL switch_cell_height = 34;
	constexpr REAL switch_cell_gap = 32;
	constexpr REAL switch_cell_width = (card_content_width - switch_cell_gap) / 2;
	constexpr REAL switches_top = activation_top + card_padding;
	// A row with a slider, its value and the button for the default, which have the same center.
	constexpr REAL limit_button_width = 74;
	constexpr REAL limit_button_height = 24;
	constexpr REAL limit_value_width = 76;
	constexpr REAL limit_bar_top = (limit_button_height - color_bar_height) / 2;
	constexpr REAL limit_row_height = limit_button_height + 4 + zoom_label_height;
	constexpr REAL always_top = switches_top + switch_cell_height + cornering_row_gap + 6;
	constexpr REAL threshold_top = always_top + limit_row_height + cornering_row_gap;
	constexpr REAL cornering_speed_top = threshold_top + limit_row_height + cornering_row_gap;
	constexpr REAL activation_card_height = cornering_speed_top + limit_row_height + card_padding - activation_top;
	// The card of the high beam: the two switches, the buttons for the range and the brightness, the segments that are on, and the notices.
	constexpr REAL matrix_switch_top = light_top + card_padding;
	constexpr REAL matrix_led_top = matrix_switch_top + switch_height + cornering_row_gap;
	constexpr REAL matrix_brightness_top = matrix_led_top + switch_height + cornering_row_gap;
	constexpr REAL matrix_display_top = matrix_brightness_top + color_row_height + cornering_row_gap;
	constexpr REAL matrix_display_height = 24;
	constexpr REAL matrix_notices_top = matrix_display_top + matrix_display_height + cornering_row_gap;
	constexpr int matrix_notice_count = 3;
	// The last notice has a second line.
	constexpr REAL matrix_card_height = matrix_notices_top + (matrix_notice_count + 1) * graphics_notice_height + card_padding - light_top;
	// The space of the largest cards. It is the same for all categories, so that the menu keeps its height.
	constexpr REAL graphics_height = beacon_top + beacon_card_height - graphics_top;
	static_assert(light_top + matrix_card_height <= graphics_top + graphics_height);
	// Hue and saturation.
	constexpr settings::light_tint tint_swatches[] = {{true, 35, 45}, {true, 210, 35}, {true, 40, 100}, {true, 0, 100},
		{true, 120, 100}, {true, 215, 100}, {true, 280, 100}};
	static_assert(sizeof(tint_swatches) / sizeof(tint_swatches[0]) == tint_swatch_count);
	// The colors for which the game has a matching glow.
	constexpr settings::light_tint beacon_swatches[] = {{true, 30, 100}, {true, 52, 100}, {true, 0, 0}, {true, 0, 100},
		{true, 120, 100}, {true, 220, 85}};
	static_assert(sizeof(beacon_swatches) / sizeof(beacon_swatches[0]) == beacon_swatch_count);
	// The colors of the map, below the card with the field of view. The card begins with the
	// buttons for the presets, followed by the ones for the day and the night. A frame in the color of the selected one surrounds the tabs
	// for the parts of the map and their colors.
	// The buttons of the field of view have no heading of their own.
	// The cards of the field of view and the zoom are lower than others, and the rows for the colors are
	// closer together, so that all three cards fit into the height of the menu.
	constexpr REAL navigation_card_padding = 8;
	constexpr REAL navigation_card_height = 2 * navigation_card_padding + color_row_height;
	constexpr REAL navigation_card_gap = 31;
	constexpr REAL zoom_top = graphics_top + navigation_card_height + navigation_card_gap;
	constexpr REAL map_top = zoom_top + navigation_card_height + navigation_card_gap;
	// Below the upper edge of the card.
	constexpr REAL zoom_bar_top = 10;
	constexpr REAL zoom_label_gap = 8;
	// For the mouse wheel, as a part of the slider.
	constexpr double zoom_wheel_step = 0.02;
	// The card for the size and the position of the mirror widgets, below the one for the field of view.
	constexpr REAL widget_top = graphics_top + 2 * card_padding + graphics_row_height + light_card_gap;
	constexpr REAL widget_default_width = color_label_width - 2 * graphics_button_gap;
	constexpr REAL widget_card_height = 2 * card_padding + 2 * graphics_row_height + graphics_row_gap + graphics_notice_gap
		+ graphics_notice_height;
	// The switches of the reversing camera are next to each other.
	constexpr REAL camera_top = widget_top + widget_card_height + light_card_gap;
	constexpr REAL camera_card_height = 2 * card_padding + switch_cell_height + graphics_notice_gap + graphics_notice_height;
	// The rows of the card for the widget of the plugin. The mirror widgets belong to the game.
	// Smaller than in other cards, so that all rows fit into the height of the menu.
	constexpr REAL hud_row_gap = 16;
	constexpr REAL hud_top = graphics_top + section_tab_height + section_tab_gap;
	constexpr REAL hud_visibility_top = hud_top + card_padding;
	constexpr REAL hud_place_top = hud_visibility_top + graphics_row_height + hud_row_gap;
	// A small screen on which the place is selected, with an explanation below.
	constexpr REAL hud_screen_width = 300;
	constexpr REAL hud_screen_height = 126;
	constexpr REAL hud_screen_top = hud_place_top + graphics_heading_height + 8;
	constexpr int hud_place_columns = 3;
	constexpr REAL hud_bar_width = 58;
	constexpr REAL hud_bar_height = 10;
	constexpr REAL hud_notice_top = hud_screen_top + hud_screen_height + graphics_notice_gap;
	constexpr REAL hud_background_top = hud_notice_top + graphics_notice_height + hud_row_gap;
	// The five rows below the place are smaller than the ones above.
	constexpr REAL hud_button_height = 30;
	constexpr REAL hud_row_height = graphics_heading_height + 4 + hud_button_height;
	constexpr REAL hud_row_step = hud_row_height + 13;
	constexpr REAL hud_label_gap = 4;
	constexpr REAL hud_brightness_top = hud_background_top + hud_row_step;
	constexpr REAL hud_size_top = hud_brightness_top + hud_row_step;
	constexpr REAL hud_style_top = hud_size_top + hud_row_step;
	constexpr REAL hud_design_top = hud_style_top + hud_row_step;
	constexpr REAL hud_card_height = hud_design_top + hud_row_height + card_padding - hud_top;
	// The navi widget has other rows at the same places.
	constexpr REAL navi_view_top = hud_background_top;
	constexpr REAL navi_format_top = hud_brightness_top;
	constexpr REAL navi_length_top = hud_size_top;
	constexpr REAL navi_size_top = hud_style_top;
	constexpr REAL navi_background_top = hud_design_top;
	// The places behind the other widgets are next to the usual ones.
	constexpr REAL navi_place_height = 24;
	constexpr REAL map_card_padding = 12;
	constexpr REAL map_preset_top = map_card_padding;
	constexpr REAL map_preset_height = 30;
	constexpr REAL map_mode_top = map_preset_top + map_preset_height + 8;
	constexpr REAL map_frame_top = map_mode_top + color_row_height;
	constexpr REAL map_frame_padding = 14;
	constexpr REAL map_frame_width = 2;
	constexpr REAL map_left = content_left + card_padding + map_frame_padding;
	constexpr REAL map_width = card_content_width - 2 * map_frame_padding;
	constexpr REAL map_parts_top = map_frame_top + map_frame_padding;
	constexpr REAL map_colors_top = map_parts_top + category_height + 14;
	// The areas have a row for their kind above the colors, which are lower then.
	constexpr REAL map_areas_top = map_parts_top + category_height + 12;
	constexpr REAL map_areas_height = color_row_height + 12;
	constexpr REAL map_slider_gap = 10;
	constexpr REAL map_row_gap = 5;
	constexpr REAL map_sliders_top = map_colors_top + color_row_height + map_slider_gap;
	constexpr REAL map_sliders_height = color_slider_count * color_slider_height + (color_slider_count - 1) * map_row_gap;
	constexpr REAL map_card_height = map_sliders_top + map_sliders_height + graphics_notice_gap + graphics_notice_height
		+ map_frame_padding + map_card_padding;
	// The roads, the route and the areas have a second color, with the same controls below the ones of the first color.
	constexpr REAL second_color_top = map_sliders_height + 2 * map_slider_gap + color_row_height;
	// The colors of the sky at noon and at night in the ring of the weather tab.
	const Color color_day(255, 122, 190, 244);
	const Color color_night(255, 44, 54, 96);
	// Hue, saturation and brightness, for the lines, for the background and for the areas.
	constexpr settings::map_color line_swatches[] = {{true, 0, 0, 95}, {true, 200, 60, 100}, {true, 215, 100, 100},
		{true, 130, 80, 80}, {true, 30, 100, 100}, {true, 0, 90, 90}, {true, 285, 75, 90}};
	constexpr settings::map_color background_swatches[] = {{true, 0, 0, 0}, {true, 0, 0, 16}, {true, 215, 70, 22},
		{true, 140, 60, 16}, {true, 30, 50, 18}, {true, 0, 0, 45}, {true, 45, 12, 88}};
	constexpr settings::map_color area_swatches[] = {{true, 0, 0, 88}, {true, 0, 0, 45}, {true, 0, 0, 20},
		{true, 40, 35, 90}, {true, 30, 70, 75}, {true, 100, 40, 60}, {true, 210, 45, 70}};
	static_assert(sizeof(area_swatches) / sizeof(area_swatches[0]) == map_swatch_count);
	static_assert(sizeof(line_swatches) / sizeof(line_swatches[0]) == map_swatch_count);
	static_assert(sizeof(background_swatches) / sizeof(background_swatches[0]) == map_swatch_count);
	// The parts of the map in the menu. The other elements are the second
	// colors and the other kinds of areas.
	constexpr settings::map_element map_parts[] = {settings::map_element::road, settings::map_element::route,
		settings::map_element::vehicle_arrow, settings::map_element::paved_area, settings::map_element::background};
	static_assert(sizeof(map_parts) / sizeof(map_parts[0]) == map_part_count);
	constexpr settings::map_element map_areas[] = {settings::map_element::paved_area, settings::map_element::building,
		settings::map_element::green_area};
	static_assert(sizeof(map_areas) / sizeof(map_areas[0]) == map_area_count);

	enum class category
	{
		widget,
		mirrors,
		navigation,
		light,
		vegetation
	};

	enum class light_section
	{
		headlights,
		high_beam,
		cornering,
		ambient
	};

	// The lights whose color is selected with a hue and a saturation, in the order of their controls.
	enum class tint_target
	{
		daytime,
		ambient,
		beacons
	};
	constexpr tint_target tint_targets[] = {tint_target::daytime, tint_target::ambient, tint_target::beacons};

	category active_category = category::widget;
	light_section active_light = light_section::headlights;
	// The widget whose settings are shown, counted from 0. The last one is the navi widget.
	int active_widget = 0;
	constexpr int navi_widget = settings::widget_count;
	constexpr int hud_tab_count = settings::widget_count + 1;
	// The part of the map whose color is shown in the menu.
	settings::map_element active_element = settings::map_element::road;
	// The kind of area that was selected last.
	settings::map_element active_area = settings::map_element::paved_area;

	bool is_distance_button(const int id)
	{
		return id >= control_trees_first && id < control_grass_first + settings::distance_factor_count;
	}

	// The number of the button in its row.
	int distance_index(const int id)
	{
		return id - (id >= control_grass_first ? control_grass_first : control_trees_first);
	}

	bool is_category(const int id)
	{
		return id >= control_category_first && id < control_category_first + category_count;
	}

	bool is_light_button(const int id)
	{
		return id >= control_light_range_first && id < control_tint_default;
	}

	// The buttons for the brightness of the matrix high beam.
	bool is_matrix_button(const int id)
	{
		return id >= control_matrix_brightness_first && id < control_matrix_brightness_first + settings::light_factor_count;
	}

	int matrix_factor(const int id)
	{
		return settings::light_factors[id - control_matrix_brightness_first];
	}

	bool is_light_section(const int id)
	{
		return id >= control_light_section_first && id < control_light_section_first + light_section_count;
	}

	bool is_cornering_switch(const int id)
	{
		return id >= control_cornering_enabled && id < control_cornering_brightness_first;
	}

	bool is_cornering_preset(const int id)
	{
		return id >= control_cornering_brightness_first && id < control_cornering_brightness_slider;
	}

	// The buttons select one of three values, also of the width.
	bool is_width_preset(const int id)
	{
		return id >= control_cornering_width_first;
	}

	int cornering_preset(const int id)
	{
		return is_width_preset(id) ? settings::cornering_width_presets[id - control_cornering_width_first]
			: settings::cornering_brightness_presets[id - control_cornering_brightness_first];
	}

	// A slider of the cornering lights.
	struct cornering_slider
	{
		int id;
		int settings::cornering_options::*value;
		int lowest;
		int highest;
		int step;
	};
	constexpr cornering_slider cornering_sliders[] = {
		{control_cornering_brightness_slider, &settings::cornering_options::brightness, settings::lowest_cornering_brightness,
			settings::highest_cornering_brightness, settings::cornering_brightness_step},
		{control_cornering_width_slider, &settings::cornering_options::width, settings::lowest_cornering_width,
			settings::highest_cornering_width, settings::cornering_width_step},
		{control_always_slider, &settings::cornering_options::always_speed, settings::lowest_always_speed,
			settings::highest_always_speed, settings::always_speed_step},
		{control_threshold_slider, &settings::cornering_options::steering_threshold, settings::lowest_steering_threshold,
			settings::highest_steering_threshold, settings::steering_threshold_step},
		{control_cornering_speed_slider, &settings::cornering_options::speed_limit, settings::lowest_cornering_speed,
			settings::highest_cornering_speed, settings::cornering_speed_step}};

	const cornering_slider *find_cornering_slider(const int id)
	{
		for (const cornering_slider &slider : cornering_sliders)
		{
			if (slider.id == id)
			{
				return &slider;
			}
		}
		return nullptr;
	}

	bool &cornering_switch(const int id)
	{
		settings::cornering_options &options = current_state.options.cornering_lights;
		return id == control_cornering_enabled ? options.enabled : id == control_cornering_indicators ? options.indicators
			: options.reverse;
	}

	// Only for the controls of the colors.
	tint_target target_of(const int id)
	{
		return id >= control_beacon_first ? tint_target::beacons : id >= control_ambient_first ? tint_target::ambient
			: tint_target::daytime;
	}

	// The control for the daytime running lights that does the same.
	int tint_control(const int id)
	{
		return id >= control_ambient_first && id < control_barriers_default ? id - static_cast<int>(target_of(id)) * tint_controls : id;
	}

	bool is_tint_button(const int id)
	{
		return tint_control(id) >= control_tint_default && tint_control(id) < control_hue_slider;
	}

	bool is_hue_slider(const int id)
	{
		return tint_control(id) == control_hue_slider;
	}

	bool is_tint_slider(const int id)
	{
		return is_hue_slider(id) || tint_control(id) == control_saturation_slider;
	}

	bool is_tint_brightness_button(const int id)
	{
		return tint_control(id) >= control_daytime_brightness_first && tint_control(id) < control_ambient_first;
	}

	bool is_map_part(const int id)
	{
		return id >= control_map_part_first && id < control_map_area_first;
	}

	bool is_map_area(const int id)
	{
		return id >= control_map_area_first && id < control_map_default;
	}

	// Returns whether one of the kinds of areas is selected.
	bool is_area_active()
	{
		return active_element == active_area;
	}

	bool is_active_part(const settings::map_element part)
	{
		return part == settings::map_element::paved_area ? is_area_active() : part == active_element;
	}

	bool is_map_preset(const int id)
	{
		return id >= control_map_preset_first && id < control_map_copy_colors;
	}

	bool is_map_mode_button(const int id)
	{
		return id == control_map_day || id == control_map_night;
	}

	// The controls for the color of the selected part of the map.
	bool is_map_color(const int id)
	{
		return id >= control_map_default && id < control_light_range_first;
	}

	// The arrow and the background have only one color.
	bool has_second_color()
	{
		return active_element == settings::map_element::road || active_element == settings::map_element::route
			|| is_area_active();
	}

	settings::map_element second_element()
	{
		// The color for undiscovered areas follows the one of the same kind.
		return is_area_active() ? static_cast<settings::map_element>(static_cast<int>(active_element) + 1)
			: active_element == settings::map_element::road ? settings::map_element::undiscovered_road
			: settings::map_element::route_arrows;
	}

	// Below the upper edge of the card.
	REAL color_offset(const bool second)
	{
		return (is_area_active() ? map_areas_height : 0) + (second ? second_color_top : 0);
	}

	// The first color of the selected part of the map or the second one.
	color_picker map_picker(const bool second)
	{
		const settings::map_element element = second ? second_element() : active_element;
		const REAL top = map_top + map_colors_top + color_offset(second);
		color_picker result;
		result.first = second ? control_map_second_first : control_map_default;
		result.row = RectF(map_left, top, map_width, color_row_height);
		result.sliders_top = top + color_row_height + map_slider_gap;
		result.slider_gap = map_row_gap;
		result.swatches = is_area_active() ? area_swatches : element == settings::map_element::background ? background_swatches
			: element == settings::map_element::route_arrows || element == settings::map_element::vehicle_arrow
			? arrow_swatches : line_swatches;
		result.selected = current_state.options.used_map_colors()[element];
		result.change = [](const color_picker &picker) -> settings::map_color &
		{
			return current_state.options.change_map_colors()[picker.first == control_map_second_first ? second_element() : active_element];
		};
		result.standard = current_state.map_colors.original[element];
		return result;
	}

	color_picker map_picker_of(const int id)
	{
		return map_picker(id >= control_map_second_first);
	}

	settings::light_tint &selected_tint(const tint_target target)
	{
		settings::values &options = current_state.options;
		return target == tint_target::beacons ? options.beacon_color
			: target == tint_target::ambient ? options.ambient_color : options.daytime_color;
	}

	// The ambient lighting has its own section.
	bool is_tint_shown(const tint_target target)
	{
		return active_light == (target == tint_target::ambient ? light_section::ambient : light_section::headlights);
	}

	bool is_tint_available(const tint_target target)
	{
		return target == tint_target::beacons ? current_state.beacons.available
			: target == tint_target::ambient ? current_state.ambient_lights.available : current_state.daytime_lights.available;
	}

	// The area on the right side of the name.
	RectF light_row(const REAL card_top, const int row)
	{
		return RectF(content_left + card_padding + color_label_width,
			card_top + card_padding + row * (color_row_height + color_row_gap), card_content_width - color_label_width,
			color_row_height);
	}

	RectF tint_card(const tint_target target)
	{
		if (target == tint_target::beacons)
		{
			return RectF(content_left, beacon_top, content_width, beacon_card_height);
		}
		return RectF(content_left, target == tint_target::ambient ? light_top : daytime_top, content_width, tint_card_height);
	}

	RectF tint_brightness_row(const tint_target target)
	{
		RectF row = light_row(0, 0);
		row.Y = tint_card(target).Y + tint_brightness_top;
		return row;
	}

	RectF tint_row(const int id)
	{
		return RectF(content_left + card_padding, tint_card(target_of(id)).Y + tint_top
			+ (is_hue_slider(id) ? 0 : color_slider_height + tint_row_gap), card_content_width, color_slider_height);
	}

	RectF tint_bar(const int id)
	{
		return color_bar(tint_row(id));
	}

	RectF map_area_row()
	{
		return RectF(map_left + color_label_width, map_top + map_areas_top, map_width - color_label_width, color_row_height);
	}

	// The button takes the place of the name of other sliders.
	RectF zoom_row()
	{
		return RectF(content_left + card_padding, zoom_top + navigation_card_padding, card_content_width, color_row_height);
	}

	// The labels are below the bar.
	RectF zoom_bar()
	{
		RectF bar = color_bar(zoom_row());
		bar.Y = zoom_top + zoom_bar_top;
		return bar;
	}

	// The first row is the size, the second one the position. Each has a heading above its controls.
	RectF widget_row(const int row)
	{
		return RectF(content_left + card_padding, widget_top + card_padding + row * (graphics_row_height + graphics_row_gap),
			card_content_width, graphics_row_height);
	}

	RectF widget_controls(const int row)
	{
		RectF bounds = widget_row(row);
		bounds.Y = bounds.GetBottom() - graphics_button_height;
		bounds.Height = graphics_button_height;
		return bounds;
	}

	// The value and the button for the default are behind the slider.
	RectF widget_bar()
	{
		const RectF row = widget_controls(0);
		return RectF(row.X, row.Y + 2, row.Width - color_value_width - graphics_button_gap - widget_default_width,
			color_bar_height);
	}

	// The controls of a row below the place are below its heading.
	RectF hud_controls(const REAL row_top)
	{
		return RectF(content_left + card_padding, row_top + hud_row_height - hud_button_height, card_content_width,
			hud_button_height);
	}

	// The value and the button for the default are behind the slider.
	RectF hud_bar(const RectF &row)
	{
		return RectF(row.X, row.Y + 2, row.Width - color_value_width - graphics_button_gap - widget_default_width,
			color_bar_height);
	}

	RectF hud_screen()
	{
		return RectF(content_left + (content_width - hud_screen_width) / 2, hud_screen_top, hud_screen_width, hud_screen_height);
	}

	settings::widget_options &shown_widget()
	{
		return current_state.options.widgets[active_widget];
	}

	bool is_navi_active()
	{
		return active_widget == navi_widget;
	}

	// The settings that all widgets have, also the navi widget.
	settings::widget_visibility shown_visibility()
	{
		const settings::widget_visibility selected = is_navi_active() ? current_state.options.navi.visibility : shown_widget().visibility;
		// The widget is shown in both views if they cannot be told apart.
		return current_state.widget_view_supported || selected == settings::widget_visibility::off ? selected
			: settings::widget_visibility::on;
	}

	const settings::widget_position &shown_position()
	{
		return is_navi_active() ? current_state.options.navi.position : shown_widget().position;
	}

	// The navi widget does not need the font and the symbols of the game, but functions of its own.
	bool is_shown_widget_available()
	{
		return is_navi_active() ? current_state.navi_supported : !current_state.widget_failed;
	}

	bool is_hud_tab(const int id)
	{
		return id >= control_hud_tab_first && id < control_hud_tab_first + hud_tab_count;
	}

	bool is_hud_visibility(const int id)
	{
		return id >= control_hud_visibility_first && id < control_hud_visibility_first + settings::widget_visibility_count;
	}

	bool is_navi_format(const int id)
	{
		return id >= control_navi_format_first && id < control_navi_format_first + settings::navi_format_count;
	}

	bool is_navi_length(const int id)
	{
		return id >= control_navi_length_first && id < control_navi_length_first + settings::navi_length_count;
	}

	bool is_hud_place(const int id)
	{
		return id >= control_hud_place_first && id < control_hud_place_first + settings::widget_place_count;
	}

	bool is_navi_place(const int id)
	{
		return id >= control_navi_place_first && id < control_navi_place_first + settings::widget_place_count;
	}

	// The area of the screen that selects the place.
	RectF hud_place_area(const int place)
	{
		const RectF screen = hud_screen();
		const REAL width = screen.Width / hud_place_columns;
		const REAL height = screen.Height / 2;
		return RectF(screen.X + place % hud_place_columns * width, screen.Y + place / hud_place_columns * height, width, height);
	}

	// The navi widget has two places in this area.
	RectF navi_place_area(const int place, const bool behind)
	{
		RectF area = hud_place_area(place);
		const REAL distance = behind ? navi_place_height : 0;
		area.Y = place < hud_place_columns ? area.Y + distance : area.GetBottom() - distance - navi_place_height;
		area.Height = navi_place_height;
		return area;
	}

	REAL brightness_part(const int brightness)
	{
		return static_cast<REAL>(brightness - settings::lowest_widget_brightness)
			/ (settings::highest_widget_brightness - settings::lowest_widget_brightness);
	}

	REAL hud_size_part(const int size)
	{
		return static_cast<REAL>(size - settings::lowest_hud_size) / (settings::highest_hud_size - settings::lowest_hud_size);
	}

	REAL widget_part(const int size)
	{
		return static_cast<REAL>(size - settings::lowest_widget_size)
			/ (settings::highest_widget_size - settings::lowest_widget_size);
	}

	// Equal distances on the slider multiply the zoom by the same factor. The part is between 0 and 1.
	double zoom_part(const int distance)
	{
		const double part = std::log(static_cast<double>(distance > 0 ? distance : 1) / settings::lowest_zoom)
			/ std::log(static_cast<double>(settings::highest_zoom) / settings::lowest_zoom);
		return part < 0 ? 0 : part > 1 ? 1 : part;
	}

	int zoom_at(const double part)
	{
		const double distance = settings::lowest_zoom * std::pow(static_cast<double>(settings::highest_zoom)
			/ settings::lowest_zoom, part < 0 ? 0 : part > 1 ? 1 : part);
		const int unit = distance < 1000 ? 5 : 50;
		return static_cast<int>(distance / unit + 0.5) * unit;
	}

	// The buttons of the brightness or of the width, on the right side of the name.
	RectF cornering_preset_row(const REAL top)
	{
		RectF row = light_row(0, 0);
		row.Y = top;
		return row;
	}

	bool is_limit_slider(const int id)
	{
		return id == control_always_slider || id == control_threshold_slider || id == control_cornering_speed_slider;
	}

	// The buttons for the range or the brightness, on the right side of the name.
	RectF matrix_row(const REAL top)
	{
		return RectF(content_left + card_padding + color_label_width, top, card_content_width - color_label_width, color_row_height);
	}

	RectF limit_slider_bar(const RectF &row)
	{
		return RectF(row.X + color_label_width, row.Y + limit_bar_top, row.Width - color_label_width - limit_value_width
			- graphics_button_gap - limit_button_width, color_bar_height);
	}

	// The area in which the mouse wheel moves the slider.
	RectF cornering_slider_row(const int id)
	{
		if (is_limit_slider(id))
		{
			return RectF(content_left + card_padding, id == control_always_slider ? always_top
				: id == control_threshold_slider ? threshold_top : cornering_speed_top, card_content_width, limit_row_height);
		}
		RectF row = cornering_preset_row(id == control_cornering_brightness_slider ? cornering_brightness_top : cornering_width_top);
		row.Y += preset_bar_top;
		row.Height = preset_row_height - preset_bar_top;
		return row;
	}

	RectF cornering_slider_bar(const int id)
	{
		const RectF row = cornering_slider_row(id);
		return is_limit_slider(id) ? limit_slider_bar(row)
			: RectF(row.X, row.Y, row.Width - limit_value_width, color_bar_height);
	}

	int highest_tint(const int id)
	{
		return is_hue_slider(id) ? settings::highest_hue : settings::highest_saturation;
	}

	int tint_value_at(const int id, const LPARAM position)
	{
		return slider_value(tint_bar(id), highest_tint(id), position);
	}

	REAL graphics_row_top(const int row)
	{
		return graphics_top + card_padding + row * (graphics_row_height + graphics_row_gap);
	}

	RectF graphics_card(const int rows, const bool notice)
	{
		return RectF(content_left, graphics_top, content_width, 2 * card_padding + rows * graphics_row_height
			+ (rows - 1) * graphics_row_gap + (notice ? graphics_notice_gap + graphics_notice_height : 0));
	}

	// Buttons with the same width.
	void add_light_row(const int first, const RectF &bounds, const int count)
	{
		const REAL width = (bounds.Width - (count - 1) * color_row_gap) / count;
		for (int index = 0; index < count; ++index)
		{
			controls.push_back({first + index,
				RectF(bounds.X + index * (width + color_row_gap), bounds.Y, width, bounds.Height), true});
		}
	}

	// Buttons with different widths, for longer texts.
	void add_light_row(const int first, const RectF &bounds, const std::initializer_list<REAL> &parts,
		const REAL gap = color_row_gap)
	{
		REAL sum = 0;
		for (const REAL part : parts)
		{
			sum += part;
		}
		const REAL space = bounds.Width - (parts.size() - 1) * gap;
		REAL left = bounds.X;
		int id = first;
		for (const REAL part : parts)
		{
			const REAL width = space * part / sum;
			controls.push_back({id++, RectF(left, bounds.Y, width, bounds.Height), true});
			left += width + gap;
		}
	}

	void add_map_controls()
	{
		add_light_row(control_map_preset_first, RectF(content_left + card_padding, map_top + map_preset_top, card_content_width,
			map_preset_height), {140, 85, 125, 170});
		// Only for the own colors, and disabled if there is nothing to copy.
		controls.back().enabled = current_state.options.map_colors_preset == settings::map_preset::custom
			&& current_state.options.day_map_colors != current_state.options.night_map_colors;
		add_light_row(control_map_day, RectF(content_left + card_padding, map_top + map_mode_top, card_content_width,
			color_row_height), 2);
		if (active_element == settings::map_element::vehicle_arrow && !current_state.map_colors.vehicle_arrow_available)
		{
			active_element = settings::map_element::road;
		}
		add_light_row(control_map_part_first, RectF(map_left, map_top + map_parts_top, map_width, category_height),
			// As wide as their texts need.
			{99, 93, 87, 107, 135}, category_gap);
		if (is_area_active())
		{
			add_light_row(control_map_area_first, map_area_row(), map_area_count);
		}
		for (control &item : controls)
		{
			if (is_map_part(item.id) && map_parts[item.id - control_map_part_first] == settings::map_element::vehicle_arrow)
			{
				item.enabled = current_state.map_colors.vehicle_arrow_available;
			}
		}
		for (const bool second : {false, true})
		{
			if (!second || has_second_color())
			{
				add_color_picker(map_picker(second));
			}
		}
	}

	// The button for the default is behind the slider.
	void add_default_slider(const int slider, const int standard, const RectF &row)
	{
		add_slider(slider, hud_bar(row));
		controls.push_back({standard, RectF(row.GetRight() - widget_default_width, row.Y, widget_default_width, row.Height), true});
	}

	void add_matrix_controls()
	{
		controls.push_back({control_matrix_enabled,
			RectF(content_left + card_padding, matrix_switch_top, card_content_width, switch_height), true});
		controls.push_back({control_matrix_only_led,
			RectF(content_left + card_padding, matrix_led_top, card_content_width, switch_height), true});
		add_light_row(control_matrix_brightness_first, matrix_row(matrix_brightness_top), settings::light_factor_count);
	}

	void add_cornering_controls()
	{
		// The switch is in line with the buttons below it.
		controls.push_back({control_cornering_enabled,
			RectF(content_left + card_padding, cornering_switch_top, color_label_width + switch_width, switch_height), true});
		add_light_row(control_cornering_brightness_first, cornering_preset_row(cornering_brightness_top),
			settings::cornering_preset_count);
		add_slider(control_cornering_brightness_slider, cornering_slider_bar(control_cornering_brightness_slider));
		add_light_row(control_cornering_width_first, cornering_preset_row(cornering_width_top), settings::cornering_preset_count);
		add_slider(control_cornering_width_slider, cornering_slider_bar(control_cornering_width_slider));
		for (const int id : {control_cornering_indicators, control_cornering_reverse})
		{
			const REAL left = content_left + card_padding + (id == control_cornering_reverse ? switch_cell_width + switch_cell_gap : 0);
			controls.push_back({id, RectF(left, switches_top, switch_cell_width, switch_cell_height), true});
		}
		for (const int id : {control_always_slider, control_threshold_slider, control_cornering_speed_slider})
		{
			const RectF row = cornering_slider_row(id);
			add_slider(id, cornering_slider_bar(id));
			controls.push_back({id == control_always_slider ? control_always_default
					: id == control_threshold_slider ? control_threshold_default : control_cornering_speed_default,
				RectF(row.GetRight() - limit_button_width, row.Y, limit_button_width, limit_button_height), true});
		}
	}

	void add_controls()
	{
		constexpr REAL tab_width = (content_width - (category_columns - 1) * category_gap) / category_columns;
		for (int index = 0; index < category_count; ++index)
		{
			controls.push_back({control_category_first + index,
				RectF(content_left + index % category_columns * (tab_width + category_gap),
					content_top + index / category_columns * (category_height + category_gap), tab_width, category_height),
				true});
		}
		const auto add_buttons = [](const int first, const REAL top, const int count, const bool enabled = true,
			const REAL height = graphics_button_height)
		{
			const REAL width = (card_content_width - (count - 1) * graphics_button_gap) / count;
			for (int index = 0; index < count; ++index)
			{
				controls.push_back({first + index,
					RectF(content_left + card_padding + index * (width + graphics_button_gap),
						top, width, height), enabled});
			}
		};
		const auto add_row = [&add_buttons](const int first, const int row, const int count)
		{
			add_buttons(first, graphics_row_top(row) + graphics_row_height - graphics_button_height, count);
		};
		if (active_category == category::vegetation && current_state.vegetation.available)
		{
			add_row(control_trees_first, 0, settings::distance_factor_count);
			add_row(control_grass_first, 1, settings::distance_factor_count);
		}
		else if (active_category == category::mirrors)
		{
			if (current_state.mirrors_available)
			{
				add_row(control_mirrors_default, 0, 2);
			}
			if (current_state.mirror_widgets_available)
			{
				const RectF row = widget_controls(0);
				controls.push_back({control_widget_size_default, RectF(row.GetRight() - widget_default_width, row.Y,
					widget_default_width, row.Height), true});
				add_slider(control_widget_size_slider, widget_bar());
				add_buttons(control_widget_position_default, widget_controls(1).Y, 2);
			}
			if (current_state.reversing_camera_supported)
			{
				for (const int id : {control_camera_truck, control_camera_trailer})
				{
					const REAL left = content_left + card_padding
						+ (id == control_camera_trailer ? switch_cell_width + switch_cell_gap : 0);
					controls.push_back({id, RectF(left, camera_top + card_padding, switch_cell_width, switch_cell_height), true});
				}
			}
		}
		else if (active_category == category::navigation)
		{
			if (current_state.navigation_available)
			{
				add_light_row(control_navigation_default, RectF(content_left + card_padding, graphics_top + navigation_card_padding,
					card_content_width, color_row_height), 2);
			}
			if (current_state.map_zoom.available)
			{
				const RectF row = zoom_row();
				controls.push_back({control_zoom_default, RectF(row.X, row.Y, color_label_width - 2 * graphics_button_gap,
					row.Height), true});
				add_slider(control_zoom_slider, zoom_bar());
			}
			if (current_state.map_colors.available)
			{
				add_map_controls();
			}
		}
		else if (active_category == category::widget)
		{
			constexpr REAL tab_width = (content_width - (hud_tab_count - 1) * category_gap) / hud_tab_count;
			for (int index = 0; index < hud_tab_count; ++index)
			{
				controls.push_back({control_hud_tab_first + index, RectF(content_left + index * (tab_width + category_gap),
					graphics_label_top, tab_width, section_tab_height), true});
			}
			if (!is_shown_widget_available())
			{
				return;
			}
			add_buttons(control_hud_visibility_first, hud_visibility_top + graphics_row_height - graphics_button_height,
				settings::widget_visibility_count);
			for (control &item : controls)
			{
				if (is_hud_visibility(item.id) && item.id > control_hud_visibility_first + static_cast<int>(settings::widget_visibility::on))
				{
					item.enabled = current_state.widget_view_supported;
				}
			}
			for (int place = 0; place < settings::widget_place_count; ++place)
			{
				controls.push_back({control_hud_place_first + place,
					is_navi_active() ? navi_place_area(place, false) : hud_place_area(place), true});
				if (is_navi_active())
				{
					controls.push_back({control_navi_place_first + place, navi_place_area(place, true), true});
				}
			}
			if (is_navi_active())
			{
				add_buttons(control_navi_view_default, hud_controls(navi_view_top).Y, 2, true, hud_button_height);
				add_buttons(control_navi_format_first, hud_controls(navi_format_top).Y, settings::navi_format_count, true,
					hud_button_height);
				add_buttons(control_navi_length_first, hud_controls(navi_length_top).Y, settings::navi_length_count,
					current_state.options.navi.format != settings::navi_format::square, hud_button_height);
				add_default_slider(control_navi_size_slider, control_navi_size_default, hud_controls(navi_size_top));
				add_default_slider(control_navi_background_slider, control_navi_background_default, hud_controls(navi_background_top));
				return;
			}
			add_default_slider(control_hud_background_slider, control_hud_background_default, hud_controls(hud_background_top));
			add_default_slider(control_hud_brightness_slider, control_hud_brightness_default, hud_controls(hud_brightness_top));
			add_default_slider(control_hud_size_slider, control_hud_size_default, hud_controls(hud_size_top));
			add_buttons(control_hud_separate, hud_controls(hud_style_top).Y, 2, true, hud_button_height);
			add_buttons(control_hud_designer, hud_controls(hud_design_top).Y, 1, true, hud_button_height);
		}
		else if (active_category == category::light)
		{
			constexpr REAL tab_width = (content_width - (light_section_count - 1) * category_gap) / light_section_count;
			for (int index = 0; index < light_section_count; ++index)
			{
				controls.push_back({control_light_section_first + index, RectF(content_left + index * (tab_width + category_gap),
					graphics_label_top, tab_width, section_tab_height), true});
			}
			if (active_light == light_section::high_beam && current_state.matrix_lights.available)
			{
				add_matrix_controls();
			}
			if (active_light == light_section::cornering && current_state.cornering_lights.available)
			{
				add_cornering_controls();
			}
			if (active_light == light_section::headlights && current_state.headlights.available)
			{
				add_light_row(control_light_range_first, light_row(light_top, 0), settings::light_factor_count);
				add_light_row(control_light_brightness_first, light_row(light_top, 1), settings::light_factor_count);
				add_light_row(control_light_color_first, light_row(light_top, 2), settings::light_color_count);
				add_light_row(control_light_angle_first, light_row(light_top, 3), settings::light_angle_count);
				controls.push_back({control_headlight_leveling,
					RectF(content_left + card_padding, leveling_top, card_content_width, switch_height), true});
			}
			for (const tint_target target : tint_targets)
			{
				if (!is_tint_shown(target) || !is_tint_available(target))
				{
					continue;
				}
				const int first = static_cast<int>(target) * tint_controls;
				add_color_row(first + control_tint_default, first + control_tint_first, light_row(tint_card(target).Y, 0),
					target == tint_target::beacons ? beacon_swatch_count : tint_swatch_count);
				for (const int id : {first + control_hue_slider, first + control_saturation_slider})
				{
					add_slider(id, tint_bar(id));
				}
				if (target != tint_target::beacons)
				{
					add_light_row(first + control_daytime_brightness_first, tint_brightness_row(target),
						settings::daytime_brightness_count);
				}
			}
		}
	}

	// At the top of the row.
	void draw_heading(const RectF &row, const wchar_t *const text)
	{
		draw_text(text, RectF(row.X, row.Y, row.Width, graphics_heading_height), 14, color_text, true);
	}

	// The value is shown on the right side.
	void draw_row_heading(const int row, const wchar_t *const text, const std::wstring &value = {})
	{
		const RectF bounds(content_left + card_padding, graphics_row_top(row), card_content_width, graphics_heading_height);
		draw_heading(bounds, text);
		if (!value.empty())
		{
			draw_text(value.c_str(), bounds, 13, color_muted, false, DWRITE_TEXT_ALIGNMENT_TRAILING);
		}
	}

	void draw_card_notice(Graphics &graphics, const RectF &card, const wchar_t *const text)
	{
		draw_notice(graphics, text, card.GetBottom() - card_padding - graphics_notice_height);
	}

	const wchar_t *missing_game_text()
	{
		return localized(text_id::common_available_once_a_game_is_loaded);
	}

	std::wstring length_number(const int meters)
	{
		return std::to_wstring(std::lround(units::length(current_state.units, static_cast<float>(meters)).value));
	}

	std::wstring distance_range(const vegetation::range &range)
	{
		return length_number(range.start) + L" \u2013 " + length_text(range.end);
	}

	void draw_vegetation(Graphics &graphics)
	{
		const RectF card = graphics_card(2, true);
		if (!draw_card(graphics, card, localized(text_id::graphics_vegetation_lod_label),
				localized(text_id::graphics_distance_up_to_which_detailed_models_are_shown),
				current_state.vegetation.available, current_state.vegetation_supported ? missing_game_text()
					: localized(text_id::graphics_the_vegetation_is_not_supported_in_this_game)))
		{
			return;
		}
		draw_row_heading(0, localized(text_id::graphics_trees), distance_range(current_state.vegetation.trees));
		draw_row_heading(1, localized(text_id::common_grass), distance_range(current_state.vegetation.grass));
		draw_card_notice(graphics, card, localized(text_id::graphics_higher_values_show_more_details_but_need_a));
	}

	// A part of a slider, from 0 to 1, and its text.
	struct slider_label
	{
		REAL part;
		std::wstring text;
	};

	// A slider with a mark for each label, and its value on the right side.
	void draw_labeled_slider(Graphics &graphics, const int id, const RectF &bar, const REAL part,
		const std::vector<slider_label> &labels, const std::wstring &value, const REAL label_gap = zoom_label_gap,
		const REAL value_width = color_value_width)
	{
		fill_rounded(graphics, bar, corner_radius, color_field);
		fill_tile(graphics, bar, RectF(bar.X, bar.Y, bar.Width * part, bar.Height), color_selected);
		constexpr REAL label_width = 80;
		for (const slider_label &label : labels)
		{
			const REAL position = bar.X + bar.Width * label.part;
			draw_slider_mark(graphics, bar, position);
			// The outer labels end at the edges of the bar.
			const REAL shift = label.part <= 0 ? 0 : label.part >= 1 ? 1 : 0.5f;
			draw_text(label.text.c_str(), RectF(position - label_width * shift, bar.GetBottom() + label_gap, label_width,
				zoom_label_height), 11, color_muted, false, shift == 0 ? DWRITE_TEXT_ALIGNMENT_LEADING
					: shift == 1 ? DWRITE_TEXT_ALIGNMENT_TRAILING : DWRITE_TEXT_ALIGNMENT_CENTER);
		}
		draw_slider_handle(graphics, {bar.X + bar.Width * part, bar.Y + bar.Height / 2},
			hovered_control == id || pressed_control == id);
		constexpr REAL value_height = 20;
		draw_text(value.c_str(), RectF(bar.GetRight(), bar.Y + (bar.Height - value_height) / 2, value_width, value_height),
			13, color_text, true, DWRITE_TEXT_ALIGNMENT_TRAILING);
	}

	void draw_zoom_slider(Graphics &graphics)
	{
		std::vector<slider_label> labels;
		for (const int distance : current_state.map_zoom.steps)
		{
			// A mod may use other distances.
			if (distance >= settings::lowest_zoom && distance <= settings::highest_zoom)
			{
				labels.push_back({static_cast<REAL>(zoom_part(distance)), length_number(distance)});
			}
		}
		draw_labeled_slider(graphics, control_zoom_slider, zoom_bar(),
			static_cast<REAL>(zoom_part(current_state.map_zoom.distance)), labels,
			length_text(current_state.map_zoom.distance));
	}

	void draw_mirror_widgets(Graphics &graphics)
	{
		const RectF card(content_left, widget_top, content_width, widget_card_height);
		if (!draw_card(graphics, card, localized(text_id::graphics_mirror_widgets_label),
				localized(text_id::graphics_size_and_position_of_the_side_mirrors_on),
				current_state.mirror_widgets_available, current_state.mirror_widgets_supported ? missing_game_text()
					: localized(text_id::graphics_the_mirror_widgets_are_not_supported_in_this)))
		{
			return;
		}
		std::vector<slider_label> labels;
		for (int size = settings::lowest_widget_size; size <= settings::highest_widget_size; size += 25)
		{
			labels.push_back({widget_part(size), std::to_wstring(size)});
		}
		const int size = current_state.options.mirror_widget_size;
		draw_labeled_slider(graphics, control_widget_size_slider, widget_bar(), widget_part(size), labels,
			std::to_wstring(size) + L" %");
		draw_heading(widget_row(0), localized(text_id::graphics_size));
		draw_heading(widget_row(1), localized(text_id::graphics_position));
		draw_card_notice(graphics, card, localized(text_id::graphics_only_visible_if_the_side_mirrors_are_switched));
	}

	void draw_reversing_camera(Graphics &graphics)
	{
		const RectF card(content_left, camera_top, content_width, camera_card_height);
		if (draw_card(graphics, card, localized(text_id::graphics_reversing_camera_label),
				localized(text_id::graphics_shown_on_the_infotainment_in_reverse), current_state.reversing_camera_supported,
				localized(text_id::graphics_the_reversing_camera_is_not_supported_in_this)))
		{
			draw_card_notice(graphics, card, localized(current_state.reversing_display_missing
				? text_id::graphics_this_truck_has_no_display_for_the_camera : text_id::graphics_the_key_switches_the_camera_with_a_trailer));
		}
	}

	const wchar_t *hud_place_name(const settings::widget_place place)
	{
		switch (place)
		{
		case settings::widget_place::top_left:
			return localized(text_id::graphics_top_left);
		case settings::widget_place::top:
			return localized(text_id::graphics_top_center);
		case settings::widget_place::top_right:
			return localized(text_id::graphics_top_right);
		case settings::widget_place::bottom_left:
			return localized(text_id::graphics_bottom_left);
		case settings::widget_place::bottom:
			return localized(text_id::graphics_bottom_center);
		case settings::widget_place::bottom_right:
			return localized(text_id::graphics_bottom_right);
		default:
			return localized(text_id::graphics_moved_with_the_mouse);
		}
	}

	// The screen shows where the widget is. Its places are controls of their own.
	void draw_hud_screen(Graphics &graphics)
	{
		const RectF screen = hud_screen();
		fill_rounded(graphics, screen, corner_radius, color_field, color_field_border);
		const settings::widget_position &position = shown_position();
		if (position.place == settings::widget_place::free)
		{
			const REAL space = 4;
			const REAL x = screen.X + screen.Width * position.x / settings::highest_widget_position - hud_bar_width / 2;
			const REAL y = screen.Y + screen.Height * position.y / settings::highest_widget_position - hud_bar_height / 2;
			fill_rounded(graphics, RectF((std::min)((std::max)(x, screen.X + space), screen.GetRight() - space - hud_bar_width),
				(std::min)((std::max)(y, screen.Y + space), screen.GetBottom() - space - hud_bar_height), hud_bar_width,
				hud_bar_height), 3, color_highlight);
		}
	}

	void draw_hud_place(Graphics &graphics, const control &item)
	{
		const bool behind = is_navi_place(item.id);
		const int place = item.id - (behind ? control_navi_place_first : control_hud_place_first);
		const bool selected = static_cast<int>(shown_position().place) == place && shown_position().behind == behind;
		const bool active = hovered_control == item.id || pressed_control == item.id;
		constexpr REAL space = 8;
		const int column = place % hud_place_columns;
		const RectF bar(column == 0 ? item.bounds.X + space : column == 1
				? item.bounds.X + (item.bounds.Width - hud_bar_width) / 2 : item.bounds.GetRight() - space - hud_bar_width,
			(place < hud_place_columns) != behind ? item.bounds.Y + space : item.bounds.GetBottom() - space - hud_bar_height,
			hud_bar_width, hud_bar_height);
		if (active)
		{
			RectF area = item.bounds;
			area.Inflate(-3, -3);
			fill_rounded(graphics, area, corner_radius, color_tile_hover);
		}
		fill_rounded(graphics, bar, 3, selected ? color_highlight : active ? color_muted : color_disabled);
	}

	void draw_hud_heading(const REAL top, const wchar_t *const text, const wchar_t *const value = L"")
	{
		const RectF row(content_left + card_padding, top, card_content_width, graphics_heading_height);
		draw_heading(row, text);
		draw_text(value, row, 13, color_muted, false, DWRITE_TEXT_ALIGNMENT_TRAILING);
	}

	// The dot shows whether the widget is switched on.
	void draw_hud_tab(Graphics &graphics, const control &item)
	{
		const int index = item.id - control_hud_tab_first;
		const std::wstring name = index == navi_widget ? localized(text_id::graphics_navi) : L"W" + std::to_wstring(index + 1);
		const bool enabled = (index == navi_widget ? current_state.options.navi.visibility
			: current_state.options.widgets[index].visibility) != settings::widget_visibility::off;
		draw_symbol_tab(graphics, item, name.c_str(), index == active_widget, [&graphics, enabled]
			{
				if (enabled)
				{
					draw_dot(graphics, {0, 0}, 4.5f, color_highlight);
				}
				else
				{
					const Gdiplus::Pen pen(color_muted, 1.5f);
					graphics.DrawEllipse(&pen, -4.0f, -4.0f, 8.0f, 8.0f);
				}
			});
	}

	// The rows that all widgets have.
	void draw_hud_place_rows(Graphics &graphics)
	{
		draw_hud_heading(hud_visibility_top, localized(text_id::graphics_show_widget),
			current_state.widget_view_supported ? L"" : localized(text_id::graphics_the_view_is_not_recognized_in_this_game));
		const settings::widget_position &position = shown_position();
		std::wstring place = hud_place_name(position.place);
		if (position.place != settings::widget_place::free && position.behind)
		{
			place += position.place < settings::widget_place::bottom_left
				? localized(text_id::graphics_below_the_widgets)
				: localized(text_id::graphics_above_the_widgets);
		}
		draw_hud_heading(hud_place_top, localized(text_id::graphics_position), place.c_str());
		draw_hud_screen(graphics);
		draw_notice(graphics, localized(text_id::graphics_the_widget_can_be_moved_with_the_mouse), hud_notice_top);
	}

	void draw_background_slider(Graphics &graphics, const int id, const REAL top, const int background)
	{
		std::vector<slider_label> labels;
		for (int value = 0; value <= settings::highest_widget_background; value += 25)
		{
			labels.push_back({static_cast<REAL>(value) / settings::highest_widget_background, std::to_wstring(value)});
		}
		draw_hud_heading(top, localized(text_id::graphics_background_transparency));
		draw_labeled_slider(graphics, id, hud_bar(hud_controls(top)), static_cast<REAL>(background) / settings::highest_widget_background,
			labels, std::to_wstring(background) + L" %", hud_label_gap);
	}

	void draw_size_slider(Graphics &graphics, const int id, const REAL top, const int size)
	{
		std::vector<slider_label> labels;
		for (int value = settings::lowest_hud_size; value <= settings::highest_hud_size; value += 25)
		{
			labels.push_back({hud_size_part(value), std::to_wstring(value)});
		}
		draw_hud_heading(top, localized(text_id::graphics_size));
		draw_labeled_slider(graphics, id, hud_bar(hud_controls(top)), hud_size_part(size), labels, std::to_wstring(size) + L" %",
			hud_label_gap);
	}

	void draw_navi(Graphics &graphics)
	{
		const RectF card(content_left, hud_top, content_width, hud_card_height);
		if (!draw_card(graphics, card, localized(text_id::graphics_navi_label), localized(text_id::graphics_shows_the_map_while_driving),
				current_state.navi_supported, localized(text_id::graphics_the_navi_widget_is_not_supported_in_this)))
		{
			return;
		}
		draw_hud_place_rows(graphics);
		draw_hud_heading(navi_view_top, localized(text_id::graphics_field_of_view));
		draw_hud_heading(navi_format_top, localized(text_id::graphics_format));
		draw_hud_heading(navi_length_top, localized(text_id::graphics_length));
		draw_size_slider(graphics, control_navi_size_slider, navi_size_top, current_state.options.navi.size);
		draw_background_slider(graphics, control_navi_background_slider, navi_background_top, current_state.options.navi.background);
	}

	void draw_hud(Graphics &graphics)
	{
		if (is_navi_active())
		{
			draw_navi(graphics);
			return;
		}
		const RectF card(content_left, hud_top, content_width, hud_card_height);
		const std::wstring heading = L"W" + std::to_wstring(active_widget + 1);
		if (!draw_card(graphics, card, heading.c_str(), localized(text_id::graphics_shows_information_while_driving),
				!current_state.widget_failed, localized(text_id::common_the_font_and_the_symbols_of_the_game)))
		{
			return;
		}
		draw_hud_place_rows(graphics);
		draw_background_slider(graphics, control_hud_background_slider, hud_background_top, shown_widget().background);
		draw_size_slider(graphics, control_hud_size_slider, hud_size_top, shown_widget().size);
		draw_hud_heading(hud_brightness_top, localized(text_id::graphics_brightness_of_text_and_symbols));
		draw_hud_heading(hud_style_top, localized(text_id::graphics_background_style));
		draw_hud_heading(hud_design_top, localized(text_id::graphics_content_and_order));
		std::vector<slider_label> labels;
		for (int brightness = settings::lowest_widget_brightness; brightness <= settings::highest_widget_brightness; brightness += 20)
		{
			labels.push_back({brightness_part(brightness), std::to_wstring(brightness)});
		}
		const int brightness = shown_widget().brightness;
		draw_labeled_slider(graphics, control_hud_brightness_slider, hud_bar(hud_controls(hud_brightness_top)), brightness_part(brightness), labels,
			std::to_wstring(brightness) + L" %", hud_label_gap);
	}

	void draw_mirrors(Graphics &graphics)
	{
		if (draw_card(graphics, graphics_card(1, false), localized(text_id::graphics_mirror_fov_label),
				localized(text_id::graphics_realistic_shows_distances_like_the_mirrors_of_real),
				current_state.mirrors_available, current_state.mirrors_supported ? missing_game_text()
					: localized(text_id::graphics_the_mirrors_are_not_supported_in_this_game)))
		{
			draw_row_heading(0, localized(text_id::graphics_field_of_view));
		}
	}

	void draw_navigation_view(Graphics &graphics)
	{
		draw_card(graphics, RectF(content_left, graphics_top, content_width, navigation_card_height),
			localized(text_id::graphics_field_of_view_label), L"", current_state.navigation_available,
			current_state.navigation_supported ? missing_game_text()
				: localized(text_id::graphics_the_navigation_is_not_supported_in_this_game));
	}

	const wchar_t *missing_vehicle_text()
	{
		return localized(text_id::graphics_available_once_a_vehicle_is_loaded);
	}

	// The value is shown below the name.
	void draw_light_name(RectF bounds, const wchar_t *const text, const std::wstring &value = {})
	{
		bounds.X = content_left + card_padding;
		bounds.Width = color_label_width;
		if (!value.empty())
		{
			constexpr REAL value_height = 15;
			draw_text(value.c_str(), RectF(bounds.X, bounds.GetBottom() - value_height, bounds.Width, value_height), 12,
				color_muted);
			bounds.Height -= value_height;
		}
		draw_text(text, bounds, 14, color_text, true);
	}

	void draw_headlights(Graphics &graphics)
	{
		const RectF card(content_left, light_top, content_width, headlight_card_height);
		if (!draw_card(graphics, card, localized(text_id::graphics_headlights_label),
				localized(text_id::graphics_all_beams_also_of_vehicles_with_the_same),
				current_state.headlights.available, current_state.headlights_supported ? missing_vehicle_text()
					: localized(text_id::graphics_the_headlights_are_not_supported_in_this_game)))
		{
			return;
		}
		const headlights::state &light = current_state.headlights;
		draw_light_name(light_row(light_top, 0), localized(text_id::graphics_range),
			length_text(light.low_range) + L" / " + length_text(light.high_range));
		draw_light_name(light_row(light_top, 1), localized(text_id::common_brightness));
		draw_light_name(light_row(light_top, 2), localized(text_id::graphics_light_color));
		draw_light_name(light_row(light_top, 3), localized(text_id::graphics_beam_angle),
			std::to_wstring(light.angle) + L"\u00b0");
	}



	void draw_tint_slider(Graphics &graphics, const int id)
	{
		const settings::light_tint &tint = selected_tint(target_of(id));
		const bool hue = is_hue_slider(id);
		const int value = hue ? tint.hue : tint.saturation;
		const RectF row = tint_row(id);
		draw_text(hue ? localized(text_id::common_hue) : localized(text_id::common_saturation), row, 14, color_text, true);
		if (tint.custom)
		{
			const std::wstring text = std::to_wstring(value) + (hue ? L"\u00b0" : L" %");
			draw_text(text.c_str(), row, 13, color_muted, false, DWRITE_TEXT_ALIGNMENT_TRAILING);
		}

		Color colors[color_slider_stops];
		for (int index = 0; index < color_slider_stops; ++index)
		{
			colors[index] = screen_color(hue ? daytime_lights::color_of(index * 60, settings::highest_saturation)
				: daytime_lights::color_of(tint.hue, index * settings::highest_saturation / (color_slider_stops - 1)));
		}
		draw_color_slider(graphics, id, tint_bar(id), colors, static_cast<REAL>(value) / highest_tint(id));
	}

	const wchar_t *missing_display_text()
	{
		return localized(text_id::graphics_this_vehicle_has_no_display_with_a_map);
	}

	// The reason why the colors of the map cannot be changed.
	const wchar_t *missing_map_text()
	{
		return !current_state.map_colors_supported ? localized(text_id::graphics_the_colors_are_not_supported_in_this_game)
			: !current_state.map_colors.vehicle_loaded ? missing_vehicle_text() : missing_display_text();
	}

	void draw_zoom(Graphics &graphics)
	{
		const map_zoom::state &zoom = current_state.map_zoom;
		if (draw_card(graphics, RectF(content_left, zoom_top, content_width, navigation_card_height), localized(text_id::graphics_zoom_label),
				localized(text_id::graphics_the_zoom_key_of_the_game_also_moves), zoom.available,
				!current_state.map_zoom_supported ? localized(text_id::graphics_the_zoom_is_not_supported_in_this_game)
				: !zoom.vehicle_loaded ? missing_vehicle_text() : missing_display_text()))
		{
			draw_zoom_slider(graphics);
		}
	}

	// The frame is open at the corner to which the selected button is attached.
	void draw_map_frame(Graphics &graphics, const RectF &card)
	{
		const bool night = current_state.options.night_map_mode;
		RectF frame(card.X + card_padding, card.Y + map_frame_top, card_content_width,
			card.Height - map_frame_top - map_card_padding);
		frame.Inflate(-map_frame_width / 2, -map_frame_width / 2);
		constexpr REAL size = 2 * corner_radius;
		const REAL right = frame.GetRight();
		const REAL bottom = frame.GetBottom();
		Gdiplus::GraphicsPath path;
		if (night)
		{
			path.AddArc(frame.X, frame.Y, size, size, 180, 90);
			path.AddLine(right, frame.Y, right, frame.Y);
		}
		else
		{
			path.AddLine(frame.X, frame.Y, frame.X, frame.Y);
			path.AddArc(right - size, frame.Y, size, size, 270, 90);
		}
		path.AddArc(right - size, bottom - size, size, size, 0, 90);
		path.AddArc(frame.X, bottom - size, size, size, 90, 90);
		path.CloseFigure();
		const Gdiplus::Pen pen(night ? color_night : color_day, map_frame_width);
		graphics.DrawPath(&pen, &path);
	}

	void draw_map_colors(Graphics &graphics)
	{
		const map_colors::state &map = current_state.map_colors;
		const bool second = map.available && has_second_color();
		const RectF card(content_left, map_top, content_width, map_card_height + (map.available ? color_offset(second) : 0));
		const REAL notice_top = card.GetBottom() - map_card_padding - map_frame_padding - graphics_notice_height;
		if (!draw_card(graphics, card, localized(text_id::graphics_colors_label),
				localized(text_id::graphics_only_for_the_navigation_in_the_cabin_not), map.available, missing_map_text()))
		{
			return;
		}
		draw_map_frame(graphics, card);
		if (is_area_active())
		{
			RectF name = map_area_row();
			name.X = map_left;
			name.Width = color_label_width;
			draw_text(localized(text_id::graphics_type_of_area), name, 14, color_text, true);
		}
		const bool route = active_element == settings::map_element::route;
		draw_color_picker(graphics, map_picker(false), !second ? localized(text_id::common_color)
			: route ? localized(text_id::graphics_route) : localized(text_id::graphics_explored));
		if (second)
		{
			draw_color_picker(graphics, map_picker(true), route ? localized(text_id::graphics_arrows)
				: localized(text_id::graphics_unexplored));
		}
		draw_notice(graphics, localized(text_id::graphics_the_low_beam_switches_the_colors_off_day), notice_top);
	}

	void draw_navigation(Graphics &graphics)
	{
		draw_navigation_view(graphics);
		draw_zoom(graphics);
		draw_map_colors(graphics);
	}

	// Next to the heading, so that the card always has the same height.
	void draw_tint_notice(Graphics &graphics, const tint_target target, const wchar_t *const text)
	{
		draw_notice(graphics, text, tint_card(target).Y - 23, true);
	}

	void draw_tint_settings(Graphics &graphics, const tint_target target, const daytime_lights::color &original)
	{
		const settings::light_tint &tint = selected_tint(target);
		draw_color_name(graphics, light_row(tint_card(target).Y, 0), localized(text_id::common_color),
			screen_color(tint.custom ? daytime_lights::color_of(tint.hue, tint.saturation) : original));
		const int first = static_cast<int>(target) * tint_controls;
		draw_tint_slider(graphics, first + control_hue_slider);
		draw_tint_slider(graphics, first + control_saturation_slider);
		if (target != tint_target::beacons)
		{
			draw_light_name(tint_brightness_row(target), localized(text_id::common_brightness));
		}
	}

	void draw_daytime_lights(Graphics &graphics)
	{
		const daytime_lights::state &light = current_state.daytime_lights;
		if (!draw_card(graphics, tint_card(tint_target::daytime), localized(text_id::graphics_daytime_running_lights_label),
				L"", light.available, current_state.daytime_lights_supported ? missing_vehicle_text()
					: localized(text_id::graphics_the_daytime_running_lights_are_not_supported_in)))
		{
			return;
		}
		draw_tint_settings(graphics, tint_target::daytime, light.original);
		if (light.off_with_low_beam && light.shared)
		{
			draw_tint_notice(graphics, tint_target::daytime, localized(text_id::graphics_off_with_low_beam_by_default_also_changes));
		}
		else if (light.off_with_low_beam)
		{
			draw_tint_notice(graphics, tint_target::daytime, localized(text_id::graphics_by_default_off_with_the_low_beam));
		}
		else if (light.shared)
		{
			draw_tint_notice(graphics, tint_target::daytime, localized(text_id::graphics_also_changes_other_vehicles_on_the_road));
		}
	}

	void draw_ambient_lights(Graphics &graphics)
	{
		const ambient_lights::state &light = current_state.ambient_lights;
		if (draw_card(graphics, tint_card(tint_target::ambient), localized(text_id::graphics_ambient_lighting_label),
				L"", light.available, !current_state.ambient_lights_supported
					? localized(text_id::graphics_the_ambient_lighting_is_not_supported_in_this)
					: !light.vehicle_loaded ? missing_vehicle_text()
					: localized(text_id::graphics_this_vehicle_has_no_adjustable_ambient_lighting)))
		{
			draw_tint_notice(graphics, tint_target::ambient, localized(text_id::graphics_only_light_sources_no_colored_textures));
			draw_tint_settings(graphics, tint_target::ambient, light.original);
		}
	}

	void draw_beacons(Graphics &graphics)
	{
		const beacons::state &light = current_state.beacons;
		if (draw_card(graphics, tint_card(tint_target::beacons), localized(text_id::graphics_beacons_label), L"", light.available,
				!current_state.beacons_supported ? localized(text_id::graphics_the_beacons_are_not_supported_in_this_game)
					: !light.vehicle_loaded ? missing_vehicle_text() : localized(text_id::graphics_this_vehicle_has_no_beacons)))
		{
			draw_tint_notice(graphics, tint_target::beacons, localized(text_id::graphics_only_the_light_the_housing_keeps_its_color));
			draw_tint_settings(graphics, tint_target::beacons, light.original);
		}
	}

	// The name in line with the slider, and an explanation below it.
	void draw_limit_name(const REAL top, const wchar_t *const name, const wchar_t *const details)
	{
		const REAL left = content_left + card_padding;
		draw_text(name, RectF(left, top, color_label_width, limit_button_height), 14, color_text, true);
		draw_text(details, RectF(left, top + limit_button_height, color_label_width, limit_row_height - limit_button_height), 12,
			color_muted);
	}

	void draw_cornering_slider(Graphics &graphics, const int id, const std::initializer_list<int> &marks, const wchar_t *const unit)
	{
		const cornering_slider &slider = *find_cornering_slider(id);
		// Without a unit, it is a speed.
		const auto number = [unit](const int value)
		{
			return std::to_wstring(unit ? value : std::lround(units::speed(current_state.units, static_cast<float>(value)).value));
		};
		const auto part = [&slider](const int value)
		{
			return static_cast<REAL>(value - slider.lowest) / (slider.highest - slider.lowest);
		};
		std::vector<slider_label> labels;
		for (const int mark : marks)
		{
			labels.push_back({part(mark), mark == 0 ? localized(text_id::common_off) : number(mark)});
		}
		const int value = current_state.options.cornering_lights.*slider.value;
		draw_labeled_slider(graphics, id, cornering_slider_bar(id), part(value), labels,
			value == 0 ? localized(text_id::common_off) : unit ? number(value) + unit : speed_text(value),
			preset_label_gap, limit_value_width);
	}

	// The segments of the high beam from left to right, as the driver sees them.
	void draw_matrix_segments(Graphics &graphics, const RectF &area)
	{
		const matrix_lights::state &light = current_state.matrix_lights;
		constexpr int count = matrix_lights::segment_count;
		constexpr REAL gap = 4;
		const REAL width = (area.Width - (count - 1) * gap) / count;
		for (int index = 0; index < count; ++index)
		{
			const bool on = light.high_beam && light.segments[index];
			fill_rounded(graphics, RectF(area.X + index * (width + gap), area.Y, width, area.Height), corner_radius,
				on ? color_highlight : color_button);
		}
	}

	void draw_matrix_lights(Graphics &graphics)
	{
		if (!draw_card(graphics, RectF(content_left, light_top, content_width, matrix_card_height),
				localized(text_id::graphics_matrix_label), L"", current_state.matrix_lights.available,
				current_state.matrix_lights_supported ? missing_vehicle_text()
					: localized(text_id::graphics_the_matrix_high_beam_is_not_supported_in_this)))
		{
			return;
		}
		draw_light_name(matrix_row(matrix_brightness_top), localized(text_id::common_brightness));
		const REAL left = content_left + card_padding;
		draw_text(localized(text_id::graphics_segments_on), RectF(left, matrix_display_top, color_label_width, matrix_display_height),
			14, color_text, true);
		draw_matrix_segments(graphics, RectF(left + color_label_width, matrix_display_top, card_content_width - color_label_width,
			matrix_display_height));
		const text_id notices[matrix_notice_count] = {text_id::graphics_roof_and_front_lamps_only_glow_on_the_model,
			text_id::graphics_replaces_the_automatic_high_beams,
			text_id::graphics_turn_off_the_matrix_high_beam_in_a_convoy};
		for (int index = 0; index < matrix_notice_count; ++index)
		{
			draw_notice(graphics, localized(notices[index]), matrix_notices_top + index * graphics_notice_height, false);
		}
		draw_text(localized(text_id::graphics_others_see_the_normal_high_beam), RectF(left, matrix_notices_top
			+ matrix_notice_count * graphics_notice_height, card_content_width, graphics_notice_height), 12, color_muted, false,
			DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	void draw_cornering_lights(Graphics &graphics)
	{
		const RectF card(content_left, light_top, content_width, cornering_card_height);
		const bool available = current_state.cornering_lights.available;
		if (!draw_card(graphics, card, localized(text_id::graphics_cornering_lights_label), L"", available,
				current_state.cornering_lights_supported ? missing_vehicle_text()
					: localized(text_id::graphics_the_cornering_lights_are_not_supported_in_this)))
		{
			return;
		}
		draw_notice(graphics, localized(text_id::graphics_only_with_the_low_beam), light_top - 23, true);
		draw_light_name(cornering_preset_row(cornering_brightness_top), localized(text_id::common_brightness));
		draw_cornering_slider(graphics, control_cornering_brightness_slider, {10, 25, 50, 100, 200}, L" %");
		draw_light_name(cornering_preset_row(cornering_width_top), localized(text_id::graphics_width));
		draw_cornering_slider(graphics, control_cornering_width_slider, {40, 50, 80, 110, 120}, L"\u00b0");

		draw_card(graphics, RectF(content_left, activation_top, content_width, activation_card_height),
			localized(text_id::graphics_activation_label), L"", true, L"");
		draw_limit_name(always_top, localized(text_id::graphics_always_on), localized(text_id::graphics_both_sides_up_to));
		draw_cornering_slider(graphics, control_always_slider, {0, 5, 10, 15, 20}, nullptr);
		draw_limit_name(threshold_top, localized(text_id::graphics_steering_angle), localized(text_id::graphics_on_from));
		draw_cornering_slider(graphics, control_threshold_slider, {0, 20, 40, 60, 90}, L" %");
		draw_limit_name(cornering_speed_top, localized(text_id::graphics_speed), localized(text_id::graphics_off_from));
		draw_cornering_slider(graphics, control_cornering_speed_slider, {20, 50, 80, 100}, nullptr);
	}

	// The space is reserved for every category and every vehicle.
	REAL bottom()
	{
		constexpr REAL result = graphics_top + graphics_height;
		static_assert(hud_top + hud_card_height <= result);
		static_assert(map_top + map_card_height + map_areas_height + second_color_top <= result);
		static_assert(camera_top + camera_card_height <= result);
		static_assert(beacon_top + beacon_card_height <= result);
		static_assert(activation_top + activation_card_height <= result);
		static_assert(light_top + matrix_card_height <= result);
		return result;
	}

	void draw_tab(Graphics &graphics)
	{
		switch (active_category)
		{
		case category::vegetation:
			draw_vegetation(graphics);
			break;
		case category::mirrors:
			draw_mirrors(graphics);
			draw_mirror_widgets(graphics);
			draw_reversing_camera(graphics);
			break;
		case category::navigation:
			draw_navigation(graphics);
			break;
		case category::light:
			if (active_light == light_section::ambient)
			{
				draw_ambient_lights(graphics);
				break;
			}
			if (active_light == light_section::high_beam)
			{
				draw_matrix_lights(graphics);
				break;
			}
			if (active_light == light_section::cornering)
			{
				draw_cornering_lights(graphics);
				break;
			}
			draw_headlights(graphics);
			draw_daytime_lights(graphics);
			draw_beacons(graphics);
			break;
		case category::widget:
			draw_hud(graphics);
			break;
		}
	}

	// About 20 units high, around the origin.
	void draw_category_symbol(Graphics &graphics, const category shown)
	{
		Gdiplus::Pen pen(color_tile_symbol, 1.6f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		Gdiplus::Pen accent(color_highlight, 1.6f);
		accent.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		switch (shown)
		{
		case category::vegetation:
		{
			const Gdiplus::SolidBrush trunk(color_tile_symbol);
			graphics.FillRectangle(&trunk, -1.2f, 5.0f, 2.4f, 4.6f);
			const Gdiplus::SolidBrush crown(color_highlight);
			const Gdiplus::PointF outline[] = {{0, -9.4f}, {5, -2.4f}, {2.8f, -2.4f}, {6.6f, 5.2f}, {-6.6f, 5.2f},
				{-2.8f, -2.4f}, {-5, -2.4f}};
			graphics.FillPolygon(&crown, outline, 7);
			break;
		}
		case category::mirrors:
		{
			// A mirror, and a camera below it.
			Gdiplus::GraphicsPath glass;
			add_rounded_rectangle(glass, RectF(-5.4f, -10, 13, 8.6f), 2.2f);
			graphics.DrawPath(&pen, &glass);
			const Gdiplus::PointF arm[] = {{-5.4f, -7.4f}, {-9, -7.4f}, {-9, -3}};
			graphics.DrawLines(&pen, arm, 3);
			graphics.DrawLine(&accent, -0.8f, -3.8f, 3.0f, -7.6f);
			Gdiplus::GraphicsPath body;
			add_rounded_rectangle(body, RectF(-7.4f, 2, 10.4f, 7.6f), 1.8f);
			graphics.DrawPath(&pen, &body);
			const Gdiplus::PointF lens[] = {{3, 4.8f}, {7.6f, 2.6f}, {7.6f, 9}, {3, 6.8f}};
			graphics.DrawLines(&pen, lens, 4);
			draw_dot(graphics, {-2.2f, 5.8f}, 1.7f, color_highlight);
			break;
		}
		case category::navigation:
		{
			Gdiplus::GraphicsPath pin;
			pin.AddArc(-6.4f, -9.4f, 12.8f, 12.8f, 160, 220);
			pin.AddLine(6.0f, -0.8f, 0.0f, 9.4f);
			pin.CloseFigure();
			graphics.DrawPath(&pen, &pin);
			draw_dot(graphics, {0, -3}, 2.3f, color_highlight);
			break;
		}
		case category::light:
			draw_headlight(graphics, color_tile_symbol, color_highlight);
			break;
		case category::widget:
		{
			// A screen with a bar at its lower edge.
			Gdiplus::GraphicsPath screen;
			add_rounded_rectangle(screen, RectF(-10, -7.4f, 20, 14.8f), 2.4f);
			graphics.DrawPath(&pen, &screen);
			for (const REAL x : {-5.8f, -1.0f, 3.8f})
			{
				graphics.DrawLine(&accent, x, 3.2f, x + 2, 3.2f);
			}
			break;
		}
		}
	}

	void draw_category(Graphics &graphics, const control &item)
	{
		static constexpr text_id names[category_count] = {text_id::graphics_widget,
			text_id::graphics_mirrors, text_id::graphics_navigation, text_id::common_light, text_id::graphics_vegetation};
		const int index = item.id - control_category_first;
		draw_symbol_tab(graphics, item, localized(names[index]),
			static_cast<int>(active_category) == index, [&graphics, index]
			{
				draw_category_symbol(graphics, static_cast<category>(index));
			});
	}

	void draw_map_part_symbol(Graphics &graphics, const settings::map_element element, const bool enabled)
	{
		const Color line_color = enabled ? color_tile_symbol : color_disabled;
		const Color accent_color = enabled ? color_highlight : color_disabled;
		Gdiplus::Pen pen(line_color, 1.6f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		Gdiplus::Pen accent(accent_color, 1.6f);
		accent.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		switch (element)
		{
		case settings::map_element::road:
			graphics.DrawLine(&pen, -3.4f, -8.6f, -8.4f, 8.6f);
			graphics.DrawLine(&pen, 3.4f, -8.6f, 8.4f, 8.6f);
			graphics.DrawLine(&accent, 0.0f, -8.2f, 0.0f, -5.8f);
			graphics.DrawLine(&accent, 0.0f, -2.0f, 0.0f, 1.2f);
			graphics.DrawLine(&accent, 0.0f, 5.0f, 0.0f, 8.6f);
			break;
		case settings::map_element::route:
		{
			// From one place to another one.
			Gdiplus::GraphicsPath way;
			way.AddLine(-3.4f, 6.4f, 3.0f, 6.4f);
			way.AddArc(-0.2f, 0.0f, 6.4f, 6.4f, 90, -180);
			way.AddLine(3.0f, 0.0f, -3.0f, 0.0f);
			way.AddArc(-6.2f, -6.4f, 6.4f, 6.4f, 90, 180);
			way.AddLine(-3.0f, -6.4f, 3.4f, -6.4f);
			graphics.DrawPath(&pen, &way);
			draw_dot(graphics, {-6.2f, 6.4f}, 2.8f, accent_color);
			draw_dot(graphics, {6.2f, -6.4f}, 2.8f, accent_color);
			break;
		}
		case settings::map_element::vehicle_arrow:
		{
			const Gdiplus::SolidBrush fill(accent_color);
			const Gdiplus::PointF outline[] = {{0, -8.8f}, {7.4f, 8.2f}, {0, 4.4f}, {-7.4f, 8.2f}};
			graphics.FillPolygon(&fill, outline, 4);
			break;
		}
		case settings::map_element::paved_area:
		{
			// The premises of a company.
			const Gdiplus::PointF hall[] = {{-8.8f, 8}, {-8.8f, -1}, {-3, -5}, {-3, -1}, {2.8f, -5}, {2.8f, 8}};
			graphics.DrawPolygon(&pen, hall, 6);
			const Gdiplus::PointF yard[] = {{6, -6}, {8.8f, -6}, {8.8f, 8}, {6, 8}};
			graphics.DrawLines(&accent, yard, 4);
			graphics.DrawLine(&accent, -5.8f, 3.6f, -4.8f, 3.6f);
			graphics.DrawLine(&accent, -1.2f, 3.6f, -0.2f, 3.6f);
			break;
		}
		default:
		{
			// The area behind a road.
			Gdiplus::GraphicsPath frame;
			add_rounded_rectangle(frame, RectF(-8.6f, -7.6f, 17.2f, 15.2f), 2.4f);
			graphics.DrawPath(&pen, &frame);
			for (const REAL offset : {-5.0f, 0.0f, 5.0f})
			{
				graphics.DrawLine(&accent, offset - 2.2f, 3.6f, offset + 2.2f, -3.6f);
			}
			break;
		}
		}
	}

	// A headlight whose beams bend to the side.
	void draw_cornering_light(Graphics &graphics)
	{
		Gdiplus::Pen pen(color_tile_symbol, 1.6f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		Gdiplus::GraphicsPath lamp;
		lamp.AddArc(-10.4f, -8.0f, 14.0f, 12.4f, 90, 180);
		lamp.AddBezier(-3.4f, -8.0f, -1.0f, -4.6f, -1.0f, 1.0f, -3.4f, 4.4f);
		lamp.CloseFigure();
		graphics.DrawPath(&pen, &lamp);
		Gdiplus::Pen beam(color_highlight, 1.6f);
		beam.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		graphics.DrawBezier(&beam, 1.4f, -6.6f, 6.4f, -6.6f, 9.6f, -3.4f, 9.6f, 2.6f);
		graphics.DrawBezier(&beam, 1.4f, -2.0f, 4.0f, -2.0f, 5.6f, 0.4f, 5.6f, 5.0f);
		graphics.DrawBezier(&beam, 1.0f, 2.6f, 1.6f, 3.2f, 1.8f, 4.8f, 1.8f, 7.4f);
	}

	// The symbol of the high beam with a gap in its beams.
	void draw_matrix_light(Graphics &graphics)
	{
		Gdiplus::Pen pen(color_tile_symbol, 1.6f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		Gdiplus::GraphicsPath lamp;
		lamp.AddArc(-2.6f, -6.2f, 13.0f, 12.4f, 270, 180);
		lamp.AddBezier(3.4f, 6.2f, 1.0f, 2.8f, 1.0f, -2.8f, 3.4f, -6.2f);
		lamp.CloseFigure();
		graphics.DrawPath(&pen, &lamp);
		Gdiplus::Pen beam(color_highlight, 1.6f);
		beam.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		for (const REAL height : {-5.4f, -1.8f, 1.8f, 5.4f})
		{
			const bool dark = height == -1.8f;
			graphics.DrawLine(&beam, dark ? -3.6f : -10.0f, height, -1.6f, height);
		}
	}

	void draw_light_section(Graphics &graphics, const control &item)
	{
		const auto section = static_cast<light_section>(item.id - control_light_section_first);
		draw_symbol_tab(graphics, item, localized(section == light_section::ambient ? text_id::graphics_ambient_lighting
			: section == light_section::cornering ? text_id::graphics_cornering_lights
			: section == light_section::high_beam ? text_id::graphics_high_beam : text_id::graphics_lights),
			section == active_light, [&graphics, section]
			{
				if (section == light_section::headlights)
				{
					draw_headlight(graphics, color_tile_symbol, color_highlight);
					return;
				}
				if (section == light_section::high_beam)
				{
					draw_matrix_light(graphics);
					return;
				}
				if (section == light_section::cornering)
				{
					draw_cornering_light(graphics);
					return;
				}
				// A lamp that shines in all directions.
				draw_dot(graphics, {0, 0}, 3.4f, color_highlight);
				Gdiplus::Pen pen(color_tile_symbol, 1.6f);
				pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
				constexpr int rays = 8;
				for (int index = 0; index < rays; ++index)
				{
					const REAL angle = index * 6.2831853f / rays;
					graphics.DrawLine(&pen, 6 * std::cos(angle), 6 * std::sin(angle), 8.8f * std::cos(angle), 8.8f * std::sin(angle));
				}
			});
	}

	void draw_map_part(Graphics &graphics, const control &item)
	{
		const wchar_t *const names[map_part_count] = {localized(text_id::graphics_road), localized(text_id::graphics_route),
			localized(text_id::graphics_arrow), localized(text_id::graphics_areas), localized(text_id::graphics_background)};
		const int index = item.id - control_map_part_first;
		const settings::map_element element = map_parts[index];
		draw_symbol_tab(graphics, item, names[index], is_active_part(element), [&graphics, element, &item]
		{
			draw_map_part_symbol(graphics, element, item.enabled);
		});
	}

	void draw_map_area_button(Graphics &graphics, const control &item)
	{
		const wchar_t *const names[map_area_count] = {localized(text_id::graphics_paved_areas),
			localized(text_id::graphics_buildings), localized(text_id::graphics_green_areas)};
		const int index = item.id - control_map_area_first;
		draw_button(graphics, item, names[index], map_areas[index] == active_area);
	}

	void draw_map_preset(Graphics &graphics, const control &item)
	{
		const wchar_t *const names[settings::map_preset_count] = {localized(text_id::graphics_game_default),
			localized(text_id::graphics_maps), localized(text_id::graphics_own_colors)};
		const int index = item.id - control_map_preset_first;
		draw_button(graphics, item, names[index], current_state.options.map_colors_preset == static_cast<settings::map_preset>(index));
	}

	void draw_map_copy_button(Graphics &graphics, const control &item)
	{
		draw_button(graphics, item, current_state.options.night_map_mode ? localized(text_id::graphics_copy_from_day)
			: localized(text_id::graphics_copy_from_night));
	}

	void draw_map_mode_button(Graphics &graphics, const control &item)
	{
		const bool night = item.id == control_map_night;
		const wchar_t *const text = night ? localized(text_id::common_night) : localized(text_id::graphics_day);
		if (night != current_state.options.night_map_mode)
		{
			// With a gap to the frame.
			control button = item;
			button.bounds.Height -= 4;
			draw_button(graphics, button, text);
			return;
		}
		// Only the upper corners are round, the lower edge belongs to the frame.
		RectF shape = item.bounds;
		shape.Height += corner_radius;
		RectF visible = item.bounds;
		visible.Height += map_frame_width;
		fill_tile(graphics, shape, visible, night ? color_night : color_day);
		draw_text(text, item.bounds, 15, night ? color_text : color_outline, true, DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	const settings::light_tint &swatch_of(const tint_target target, const int index)
	{
		return target == tint_target::beacons ? beacon_swatches[index] : tint_swatches[index];
	}

	void draw_tint_button(Graphics &graphics, const control &item)
	{
		const tint_target target = target_of(item.id);
		const settings::light_tint &selected = selected_tint(target);
		const int id = tint_control(item.id);
		if (id == control_tint_default)
		{
			draw_button(graphics, item, localized(text_id::common_default), !selected.custom);
			return;
		}
		const settings::light_tint &tint = swatch_of(target, id - control_tint_first);
		draw_swatch(graphics, item, screen_color(daytime_lights::color_of(tint.hue, tint.saturation)), selected == tint);
	}

	std::wstring factor_name(const int tenths)
	{
		if (tenths == 10)
		{
			return localized(text_id::common_default);
		}
		const std::wstring whole = std::to_wstring(tenths / 10);
		return (tenths % 10 == 0 ? whole : whole + localized(text_id::common_decimal_separator) + std::to_wstring(tenths % 10)) + L"x";
	}

	void draw_tint_brightness_button(Graphics &graphics, const control &item)
	{
		const settings::values &options = current_state.options;
		const bool ambient = target_of(item.id) == tint_target::ambient;
		const int index = tint_control(item.id) - control_daytime_brightness_first;
		const wchar_t *const names[settings::daytime_brightness_count] = {localized(text_id::common_default),
			localized(text_id::common_off), localized(text_id::graphics_dimmed),
			ambient ? localized(text_id::graphics_bright) : localized(text_id::graphics_full)};
		draw_button(graphics, item, names[index], index == (ambient ? static_cast<int>(options.ambient_light_brightness)
			: static_cast<int>(options.daytime_light_brightness)));
	}

	void draw_light_button(Graphics &graphics, const control &item)
	{
		const settings::values &options = current_state.options;
		if (item.id < control_light_color_first)
		{
			const bool range = item.id < control_light_brightness_first;
			const int factor = settings::light_factors[item.id
				- (range ? control_light_range_first : control_light_brightness_first)];
			draw_button(graphics, item, factor_name(factor).c_str(),
				factor == (range ? options.light_range : options.light_brightness));
			return;
		}
		if (item.id < control_light_angle_first)
		{
			const int index = item.id - control_light_color_first;
			const wchar_t *const names[settings::light_color_count] = {localized(text_id::common_default), localized(text_id::graphics_halogen),
				localized(text_id::graphics_xenon), localized(text_id::graphics_led)};
			draw_button(graphics, item, names[index], index == static_cast<int>(options.headlight_color));
			return;
		}
		const int index = item.id - control_light_angle_first;
		const wchar_t *const names[settings::light_angle_count] = {localized(text_id::common_default),
			localized(text_id::graphics_wide), localized(text_id::graphics_extra_wide)};
		draw_button(graphics, item, names[index], index == static_cast<int>(options.headlight_angle));
	}

	void draw_named_switch(Graphics &graphics, const control &item, const bool on, const wchar_t *const name)
	{
		draw_switch(graphics, item, L"", on, color_selected, color_highlight);
		RectF text = item.bounds;
		text.Width -= switch_width;
		draw_text(name, text, 14, color_text, true);
	}

	// The explanation is between the name and the switch.
	void draw_explained_switch(Graphics &graphics, const control &item, const bool on, const wchar_t *const name,
		const wchar_t *const details)
	{
		draw_switch(graphics, item, L"", on, color_selected, color_highlight);
		RectF text = item.bounds;
		text.Width -= switch_width + graphics_button_gap;
		draw_text(name, text, 14, color_text, true);
		const REAL name_width = std::ceil(measure_text(name, 14, true)) + graphics_button_gap;
		text.X += name_width;
		text.Width -= name_width;
		draw_text(details, text, 12, color_muted);
	}

	void draw_cornering_switch(Graphics &graphics, const control &item)
	{
		draw_switch(graphics, item, L"", cornering_switch(item.id), color_selected, color_highlight);
		RectF text = item.bounds;
		text.Width -= switch_width;
		if (item.id == control_cornering_enabled)
		{
			draw_text(localized(text_id::graphics_cornering_lights_switch), text, 14, color_text, true);
			return;
		}
		// The name and the explanation.
		const bool indicators = item.id == control_cornering_indicators;
		const text_id lines[2] = {indicators ? text_id::graphics_indicators : text_id::graphics_reverse_gear,
			indicators ? text_id::graphics_not_by_the_hazard_warning : text_id::graphics_on_both_sides};
		constexpr REAL name_height = 18;
		draw_text(localized(lines[0]), RectF(text.X, text.Y, text.Width, name_height), 14, color_text, true);
		draw_text(localized(lines[1]), RectF(text.X, text.Y + name_height, text.Width, text.Height - name_height), 12, color_muted);
	}

	void draw_cornering_preset(Graphics &graphics, const control &item)
	{
		const bool width = is_width_preset(item.id);
		const int index = item.id - (width ? control_cornering_width_first : control_cornering_brightness_first);
		const text_id names[settings::cornering_preset_count] = {width ? text_id::graphics_narrow : text_id::graphics_weak,
			text_id::common_default, width ? text_id::graphics_wide : text_id::graphics_strong};
		const settings::cornering_options &options = current_state.options.cornering_lights;
		draw_button(graphics, item, localized(names[index]), cornering_preset(item.id) == (width ? options.width : options.brightness));
	}

	void draw_control(Graphics &graphics, const control &item)
	{
		switch (item.id)
		{
		case control_matrix_enabled:
			draw_named_switch(graphics, item, current_state.options.matrix_high_beam.enabled, localized(text_id::graphics_matrix_switch));
			break;
		case control_matrix_only_led:
			draw_named_switch(graphics, item, current_state.options.matrix_high_beam.only_led,
				localized(text_id::graphics_only_with_led_lights));
			break;
		case control_always_default:
			draw_button(graphics, item, localized(text_id::common_default),
				current_state.options.cornering_lights.always_speed == settings::cornering_options().always_speed);
			break;
		case control_threshold_default:
			draw_button(graphics, item, localized(text_id::common_default),
				current_state.options.cornering_lights.steering_threshold == settings::cornering_options().steering_threshold);
			break;
		case control_cornering_speed_default:
			draw_button(graphics, item, localized(text_id::common_default),
				current_state.options.cornering_lights.speed_limit == settings::cornering_options().speed_limit);
			break;
		case control_mirrors_default:
			draw_button(graphics, item, localized(text_id::common_default), !current_state.options.realistic_mirrors);
			break;
		case control_mirrors_realistic:
			draw_button(graphics, item, localized(text_id::common_realistic), current_state.options.realistic_mirrors);
			break;
		case control_widget_size_default:
			draw_button(graphics, item, localized(text_id::common_default),
				current_state.options.mirror_widget_size == settings::standard_widget_size);
			break;
		case control_widget_position_default:
			draw_button(graphics, item, localized(text_id::common_default), !current_state.options.mirror_widgets_in_corners);
			break;
		case control_widget_position_corners:
			draw_button(graphics, item, localized(text_id::graphics_screen_corners),
				current_state.options.mirror_widgets_in_corners);
			break;
		case control_camera_truck:
			draw_switch(graphics, item, localized(text_id::common_truck), current_state.options.reversing_camera_truck, color_selected,
				color_highlight);
			break;
		case control_camera_trailer:
			draw_switch(graphics, item, localized(text_id::vehicle_trailer), current_state.options.reversing_camera_trailer,
				color_selected, color_highlight);
			break;
		case control_headlight_leveling:
			draw_explained_switch(graphics, item, current_state.options.headlight_leveling,
				localized(text_id::graphics_headlight_leveling), localized(text_id::graphics_visual_effect_when_switched_on));
			break;
		case control_navigation_default:
			draw_button(graphics, item, localized(text_id::common_default), !current_state.options.improved_navigation);
			break;
		case control_navigation_improved:
			draw_button(graphics, item, localized(text_id::graphics_improved), current_state.options.improved_navigation);
			break;
		case control_zoom_default:
			draw_button(graphics, item, localized(text_id::common_default), current_state.options.navigation_zoom == 0);
			break;
		case control_hud_visibility_first + static_cast<int>(settings::widget_visibility::off):
			draw_button(graphics, item, localized(text_id::common_off),
				shown_visibility() == settings::widget_visibility::off);
			break;
		case control_hud_visibility_first + static_cast<int>(settings::widget_visibility::on):
			draw_button(graphics, item, localized(text_id::common_on),
				shown_visibility() == settings::widget_visibility::on);
			break;
		case control_hud_visibility_first + static_cast<int>(settings::widget_visibility::inside):
			draw_button(graphics, item, localized(text_id::graphics_inside_only),
				shown_visibility() == settings::widget_visibility::inside);
			break;
		case control_hud_visibility_first + static_cast<int>(settings::widget_visibility::outside):
			draw_button(graphics, item, localized(text_id::graphics_outside_only),
				shown_visibility() == settings::widget_visibility::outside);
			break;
		case control_hud_background_default:
			draw_button(graphics, item, localized(text_id::common_default),
				shown_widget().background == settings::widget_options().background);
			break;
		case control_hud_brightness_default:
			draw_button(graphics, item, localized(text_id::common_default),
				shown_widget().brightness == settings::widget_options().brightness);
			break;
		case control_hud_size_default:
			draw_button(graphics, item, localized(text_id::common_default),
				shown_widget().size == settings::widget_options().size);
			break;
		case control_hud_separate:
			draw_button(graphics, item, localized(text_id::common_default), !shown_widget().continuous);
			break;
		case control_hud_continuous:
			draw_button(graphics, item, localized(text_id::graphics_continuous), shown_widget().continuous);
			break;
		case control_navi_view_default:
			draw_button(graphics, item, localized(text_id::common_default), !current_state.options.navi.improved);
			break;
		case control_navi_view_improved:
			draw_button(graphics, item, localized(text_id::graphics_improved), current_state.options.navi.improved);
			break;
		case control_navi_format_first + static_cast<int>(settings::navi_format::landscape):
			draw_button(graphics, item, localized(text_id::graphics_landscape),
				current_state.options.navi.format == settings::navi_format::landscape);
			break;
		case control_navi_format_first + static_cast<int>(settings::navi_format::portrait):
			draw_button(graphics, item, localized(text_id::graphics_portrait),
				current_state.options.navi.format == settings::navi_format::portrait);
			break;
		case control_navi_format_first + static_cast<int>(settings::navi_format::square):
			draw_button(graphics, item, localized(text_id::graphics_square),
				current_state.options.navi.format == settings::navi_format::square);
			break;
		case control_navi_length_first + static_cast<int>(settings::navi_length::shorter):
			draw_button(graphics, item, localized(text_id::graphics_short),
				current_state.options.navi.length == settings::navi_length::shorter);
			break;
		case control_navi_length_first + static_cast<int>(settings::navi_length::standard):
			draw_button(graphics, item, localized(text_id::common_default),
				current_state.options.navi.length == settings::navi_length::standard);
			break;
		case control_navi_length_first + static_cast<int>(settings::navi_length::longer):
			draw_button(graphics, item, localized(text_id::graphics_long),
				current_state.options.navi.length == settings::navi_length::longer);
			break;
		case control_navi_size_default:
			draw_button(graphics, item, localized(text_id::common_default),
				current_state.options.navi.size == settings::navi_options().size);
			break;
		case control_navi_background_default:
			draw_button(graphics, item, localized(text_id::common_default),
				current_state.options.navi.background == settings::navi_options().background);
			break;
		case control_hud_designer:
			draw_button(graphics, item, localized(text_id::graphics_open_widget_designer));
			break;
		default:
			if (is_distance_button(item.id))
			{
				const int factor = settings::distance_factors[distance_index(item.id)];
				draw_button(graphics, item,
					factor == 1 ? localized(text_id::common_default) : (std::to_wstring(factor) + L"x").c_str(),
					factor == (item.id >= control_grass_first ? current_state.options.grass_distance
						: current_state.options.tree_distance));
			}
			else if (is_map_mode_button(item.id))
			{
				draw_map_mode_button(graphics, item);
			}
			else if (is_map_part(item.id))
			{
				draw_map_part(graphics, item);
			}
			else if (is_map_preset(item.id))
			{
				draw_map_preset(graphics, item);
			}
			else if (item.id == control_map_copy_colors)
			{
				draw_map_copy_button(graphics, item);
			}
			else if (is_map_area(item.id))
			{
				draw_map_area_button(graphics, item);
			}
			else if (is_map_color(item.id))
			{
				draw_color_button(graphics, map_picker_of(item.id), item);
			}
			else if (is_matrix_button(item.id))
			{
				const int factor = matrix_factor(item.id);
				draw_button(graphics, item, factor_name(factor).c_str(),
					factor == current_state.options.matrix_high_beam.brightness);
			}
			else if (is_light_button(item.id))
			{
				draw_light_button(graphics, item);
			}
			else if (is_tint_button(item.id))
			{
				draw_tint_button(graphics, item);
			}
			else if (is_tint_brightness_button(item.id))
			{
				draw_tint_brightness_button(graphics, item);
			}
			else if (is_light_section(item.id))
			{
				draw_light_section(graphics, item);
			}
			else if (is_cornering_switch(item.id))
			{
				draw_cornering_switch(graphics, item);
			}
			else if (is_cornering_preset(item.id))
			{
				draw_cornering_preset(graphics, item);
			}
			else if (is_category(item.id))
			{
				draw_category(graphics, item);
			}
			else if (is_hud_tab(item.id))
			{
				draw_hud_tab(graphics, item);
			}
			else if (is_hud_place(item.id) || is_navi_place(item.id))
			{
				draw_hud_place(graphics, item);
			}
			break;
		}
	}

	void select_light(const int id)
	{
		settings::values &options = current_state.options;
		if (id < control_light_brightness_first)
		{
			options.light_range = settings::light_factors[id - control_light_range_first];
		}
		else if (id < control_light_color_first)
		{
			options.light_brightness = settings::light_factors[id - control_light_brightness_first];
		}
		else if (id < control_light_angle_first)
		{
			options.headlight_color = static_cast<settings::light_color>(id - control_light_color_first);
		}
		else
		{
			options.headlight_angle = static_cast<settings::light_angle>(id - control_light_angle_first);
		}
		request_settings_change(options);
		refresh();
	}

	// Rounds to the next step of the slider.
	void select_cornering_value(const cornering_slider &slider, const double value)
	{
		int &selected = current_state.options.cornering_lights.*slider.value;
		const int rounded = (std::max)(slider.lowest,
			(std::min)(static_cast<int>(std::lround(value / slider.step)) * slider.step, slider.highest));
		if (rounded != selected)
		{
			selected = rounded;
			request_settings_change(current_state.options);
			refresh();
		}
	}

	void select_tint(const tint_target target, const settings::light_tint &tint)
	{
		if (tint == selected_tint(target))
		{
			return;
		}
		selected_tint(target) = tint;
		request_settings_change(current_state.options);
		refresh();
	}

	void move_tint_slider(const int id, const int value)
	{
		const tint_target target = target_of(id);
		if (!is_tint_available(target))
		{
			return;
		}
		settings::light_tint tint = selected_tint(target);
		if (!tint.custom && is_hue_slider(id))
		{
			// The hue is not visible in white light.
			tint.saturation = settings::highest_saturation;
		}
		tint.custom = true;
		(is_hue_slider(id) ? tint.hue : tint.saturation) = value;
		select_tint(target, tint);
	}

	// Applies to the colors for the day and for the night. The own colors are kept.
	void select_map_preset(const settings::map_preset preset)
	{
		if (preset != current_state.options.map_colors_preset)
		{
			current_state.options.map_colors_preset = preset;
			request_settings_change(current_state.options);
			refresh();
		}
	}

	// Replaces all colors of the shown mode with the ones of the other mode.
	void copy_map_colors()
	{
		settings::values &options = current_state.options;
		if (options.night_map_mode)
		{
			options.night_map_colors = options.day_map_colors;
		}
		else
		{
			options.day_map_colors = options.night_map_colors;
		}
		request_settings_change(options);
		refresh();
	}

	// Shows the colors for the day or for the night, which can be changed then.
	void select_map_mode(const bool night)
	{
		if (night != current_state.options.night_map_mode)
		{
			current_state.options.night_map_mode = night;
			request_settings_change(current_state.options);
			refresh();
		}
	}

	// 0 selects the step of the game.
	void select_zoom(const int distance)
	{
		if (!current_state.map_zoom.available || distance == current_state.options.navigation_zoom)
		{
			return;
		}
		current_state.options.navigation_zoom = distance;
		if (distance != 0)
		{
			current_state.map_zoom.distance = distance;
		}
		request_settings_change(current_state.options);
		refresh();
	}

	// Rounds to the next step of the slider.
	void select_widget_size(const double size)
	{
		int selected = static_cast<int>(std::lround(size / settings::widget_size_step)) * settings::widget_size_step;
		selected = selected < settings::lowest_widget_size ? settings::lowest_widget_size
			: selected > settings::highest_widget_size ? settings::highest_widget_size : selected;
		if (!current_state.mirror_widgets_available || selected == current_state.options.mirror_widget_size)
		{
			return;
		}
		current_state.options.mirror_widget_size = selected;
		request_settings_change(current_state.options);
		refresh();
	}

	void scroll_widget_size(const REAL x, const REAL y, const int delta)
	{
		if (!current_state.mirror_widgets_available || pressed_control != control_none || !widget_controls(0).Contains(x, y))
		{
			return;
		}
		const int steps = wheel_steps(delta);
		if (steps != 0)
		{
			select_widget_size(current_state.options.mirror_widget_size + steps * settings::widget_size_step);
		}
	}

	void change_hud(const settings::widget_options &options)
	{
		if (!current_state.widget_failed && options != shown_widget())
		{
			shown_widget() = options;
			request_settings_change(current_state.options);
			refresh();
		}
	}

	void change_navi(const settings::navi_options &options)
	{
		if (current_state.navi_supported && options != current_state.options.navi)
		{
			current_state.options.navi = options;
			request_settings_change(current_state.options);
			refresh();
		}
	}

	void select_hud_visibility(const settings::widget_visibility visibility)
	{
		if (is_navi_active())
		{
			settings::navi_options options = current_state.options.navi;
			options.visibility = visibility;
			change_navi(options);
			return;
		}
		settings::widget_options options = shown_widget();
		options.visibility = visibility;
		change_hud(options);
	}

	void select_hud_place(const settings::widget_place place, const bool behind)
	{
		settings::widget_position position;
		position.place = place;
		position.behind = behind;
		if (is_navi_active())
		{
			settings::navi_options options = current_state.options.navi;
			options.position = position;
			change_navi(options);
			return;
		}
		settings::widget_options options = shown_widget();
		options.position = position;
		change_hud(options);
	}

	// The next step of the slider.
	int hud_size_step_at(const double size)
	{
		const int selected = static_cast<int>(std::lround(size / settings::hud_size_step)) * settings::hud_size_step;
		return (std::max)(settings::lowest_hud_size, (std::min)(selected, settings::highest_hud_size));
	}

	void select_navi_size(const double size)
	{
		settings::navi_options options = current_state.options.navi;
		options.size = hud_size_step_at(size);
		change_navi(options);
	}

	void select_hud_size(const double size)
	{
		settings::widget_options options = shown_widget();
		options.size = hud_size_step_at(size);
		change_hud(options);
	}

	// Rounds to the next step of the slider.
	void select_navi_background(const double background)
	{
		const int selected = static_cast<int>(std::lround(background / settings::widget_background_step))
			* settings::widget_background_step;
		settings::navi_options options = current_state.options.navi;
		options.background = (std::max)(0, (std::min)(selected, settings::highest_widget_background));
		change_navi(options);
	}

	// Rounds to the next step of the slider.
	void select_hud_background(const double background)
	{
		const int selected = static_cast<int>(std::lround(background / settings::widget_background_step))
			* settings::widget_background_step;
		settings::widget_options options = shown_widget();
		options.background = selected < 0 ? 0
			: selected > settings::highest_widget_background ? settings::highest_widget_background : selected;
		change_hud(options);
	}

	void select_hud_brightness(const double brightness)
	{
		const int selected = static_cast<int>(std::lround(brightness / settings::widget_brightness_step))
			* settings::widget_brightness_step;
		settings::widget_options options = shown_widget();
		options.brightness = selected < settings::lowest_widget_brightness ? settings::lowest_widget_brightness
			: selected > settings::highest_widget_brightness ? settings::highest_widget_brightness : selected;
		change_hud(options);
	}

	void scroll_hud(const REAL x, const REAL y, const int delta)
	{
		if (is_navi_active())
		{
			const bool size = hud_controls(navi_size_top).Contains(x, y);
			const int steps = current_state.navi_supported && pressed_control == control_none
				&& (size || hud_controls(navi_background_top).Contains(x, y)) ? wheel_steps(delta) : 0;
			if (steps != 0 && size)
			{
				select_navi_size(current_state.options.navi.size + steps * settings::hud_size_step);
			}
			else if (steps != 0)
			{
				select_navi_background(current_state.options.navi.background + steps * settings::widget_background_step);
			}
			return;
		}
		const bool background = hud_controls(hud_background_top).Contains(x, y);
		const bool size = hud_controls(hud_size_top).Contains(x, y);
		if (current_state.widget_failed || pressed_control != control_none
			|| (!background && !size && !hud_controls(hud_brightness_top).Contains(x, y)))
		{
			return;
		}
		const int steps = wheel_steps(delta);
		if (steps != 0 && background)
		{
			select_hud_background(shown_widget().background + steps * settings::widget_background_step);
		}
		else if (steps != 0 && size)
		{
			select_hud_size(shown_widget().size + steps * settings::hud_size_step);
		}
		else if (steps != 0)
		{
			select_hud_brightness(shown_widget().brightness + steps * settings::widget_brightness_step);
		}
	}

	void scroll_zoom(const REAL x, const REAL y, const int delta)
	{
		if (!current_state.map_zoom.available || pressed_control != control_none || !zoom_row().Contains(x, y))
		{
			return;
		}
		const int steps = wheel_steps(delta);
		if (steps != 0)
		{
			select_zoom(zoom_at(zoom_part(current_state.map_zoom.distance) + steps * zoom_wheel_step));
		}
	}

	void scroll_tint(const REAL x, const REAL y, const int delta)
	{
		for (int id = control_tint_default; id < control_barriers_default; ++id)
		{
			if (!is_tint_slider(id) || active_category != category::light || !is_tint_shown(target_of(id))
				|| !is_tint_available(target_of(id))
				|| pressed_control != control_none || !tint_row(id).Contains(x, y))
			{
				continue;
			}
			const int steps = wheel_steps(delta);
			if (steps != 0)
			{
				const settings::light_tint &tint = selected_tint(target_of(id));
				const int value = (is_hue_slider(id) ? tint.hue : tint.saturation) + steps * color_wheel_step;
				move_tint_slider(id, value < 0 ? 0 : value > highest_tint(id) ? highest_tint(id) : value);
			}
		}
	}

	void scroll_cornering_lights(const REAL x, const REAL y, const int delta)
	{
		for (const cornering_slider &slider : cornering_sliders)
		{
			if (!current_state.cornering_lights.available || pressed_control != control_none
				|| !cornering_slider_row(slider.id).Contains(x, y))
			{
				continue;
			}
			const int steps = wheel_steps(delta);
			if (steps != 0)
			{
				select_cornering_value(slider, current_state.options.cornering_lights.*slider.value + steps * slider.step);
			}
		}
	}

	void scroll(const REAL x, const REAL y, const int delta)
	{
		if (active_category == category::navigation)
		{
			if (current_state.map_colors.available)
			{
				scroll_color(map_picker(false), x, y, delta);
				if (has_second_color())
				{
					scroll_color(map_picker(true), x, y, delta);
				}
			}
			scroll_zoom(x, y, delta);
		}
		else if (active_category == category::mirrors)
		{
			scroll_widget_size(x, y, delta);
		}
		else if (active_category == category::widget)
		{
			scroll_hud(x, y, delta);
		}
		else if (active_category == category::light && active_light == light_section::cornering)
		{
			scroll_cornering_lights(x, y, delta);
		}
		else
		{
			scroll_tint(x, y, delta);
		}
	}

	void activate(const int id)
	{
		switch (id)
		{
		case control_mirrors_default:
		case control_mirrors_realistic:
			current_state.options.realistic_mirrors = id == control_mirrors_realistic;
			request_settings_change(current_state.options);
			refresh();
			break;
		case control_widget_size_default:
			select_widget_size(settings::standard_widget_size);
			break;
		case control_widget_position_default:
		case control_widget_position_corners:
			current_state.options.mirror_widgets_in_corners = id == control_widget_position_corners;
			request_settings_change(current_state.options);
			refresh();
			break;
		case control_camera_truck:
		case control_camera_trailer:
		{
			settings::values &options = current_state.options;
			bool &selected = id == control_camera_truck ? options.reversing_camera_truck : options.reversing_camera_trailer;
			selected = !selected;
			request_settings_change(options);
			refresh();
			break;
		}
		case control_navigation_default:
		case control_navigation_improved:
			current_state.options.improved_navigation = id == control_navigation_improved;
			request_settings_change(current_state.options);
			refresh();
			break;
		case control_zoom_default:
			select_zoom(0);
			break;
		case control_hud_separate:
		case control_hud_continuous:
		{
			settings::widget_options options = shown_widget();
			options.continuous = id == control_hud_continuous;
			change_hud(options);
			break;
		}
		case control_hud_background_default:
			select_hud_background(settings::widget_options().background);
			break;
		case control_hud_brightness_default:
			select_hud_brightness(settings::widget_options().brightness);
			break;
		case control_hud_size_default:
			select_hud_size(settings::widget_options().size);
			break;
		case control_navi_view_default:
		case control_navi_view_improved:
		{
			settings::navi_options options = current_state.options.navi;
			options.improved = id == control_navi_view_improved;
			change_navi(options);
			break;
		}
		case control_navi_size_default:
			select_navi_size(settings::navi_options().size);
			break;
		case control_navi_background_default:
			select_navi_background(settings::navi_options().background);
			break;
		case control_matrix_enabled:
			current_state.options.matrix_high_beam.enabled = !current_state.options.matrix_high_beam.enabled;
			request_settings_change(current_state.options);
			refresh();
			break;
		case control_matrix_only_led:
			current_state.options.matrix_high_beam.only_led = !current_state.options.matrix_high_beam.only_led;
			request_settings_change(current_state.options);
			refresh();
			break;
		case control_always_default:
			select_cornering_value(*find_cornering_slider(control_always_slider), settings::cornering_options().always_speed);
			break;
		case control_threshold_default:
			select_cornering_value(*find_cornering_slider(control_threshold_slider), settings::cornering_options().steering_threshold);
			break;
		case control_cornering_speed_default:
			select_cornering_value(*find_cornering_slider(control_cornering_speed_slider), settings::cornering_options().speed_limit);
			break;
		case control_headlight_leveling:
			current_state.options.headlight_leveling = !current_state.options.headlight_leveling;
			request_settings_change(current_state.options);
			refresh();
			break;
		case control_hud_designer:
			designer::open(menu::game(), menu::focus(), active_widget);
			break;
		default:
			if (is_distance_button(id))
			{
				settings::values &options = current_state.options;
				(id >= control_grass_first ? options.grass_distance : options.tree_distance) =
					settings::distance_factors[distance_index(id)];
				request_settings_change(options);
				refresh();
			}
			else if (is_map_preset(id))
			{
				select_map_preset(static_cast<settings::map_preset>(id - control_map_preset_first));
			}
			else if (id == control_map_copy_colors)
			{
				copy_map_colors();
			}
			else if (is_map_mode_button(id))
			{
				select_map_mode(id == control_map_night);
			}
			else if (is_map_part(id))
			{
				const settings::map_element part = map_parts[id - control_map_part_first];
				active_element = part == settings::map_element::paved_area ? active_area : part;
				refresh();
			}
			else if (is_map_area(id))
			{
				active_area = map_areas[id - control_map_area_first];
				active_element = active_area;
				refresh();
			}
			else if (is_map_color(id))
			{
				activate_color(map_picker_of(id), id);
			}
			else if (is_matrix_button(id))
			{
				current_state.options.matrix_high_beam.brightness = matrix_factor(id);
				request_settings_change(current_state.options);
				refresh();
			}
			else if (is_light_button(id))
			{
				select_light(id);
			}
			else if (is_tint_button(id))
			{
				const int button = tint_control(id);
				select_tint(target_of(id), button == control_tint_default ? settings::light_tint()
					: swatch_of(target_of(id), button - control_tint_first));
			}
			else if (is_tint_brightness_button(id))
			{
				const int index = tint_control(id) - control_daytime_brightness_first;
				if (target_of(id) == tint_target::ambient)
				{
					current_state.options.ambient_light_brightness = static_cast<settings::ambient_brightness>(index);
				}
				else
				{
					current_state.options.daytime_light_brightness = static_cast<settings::daytime_brightness>(index);
				}
				request_settings_change(current_state.options);
				refresh();
			}
			else if (is_light_section(id))
			{
				active_light = static_cast<light_section>(id - control_light_section_first);
				refresh();
			}
			else if (is_cornering_switch(id))
			{
				bool &selected = cornering_switch(id);
				selected = !selected;
				request_settings_change(current_state.options);
				refresh();
			}
			else if (is_cornering_preset(id))
			{
				select_cornering_value(*find_cornering_slider(is_width_preset(id) ? control_cornering_width_slider
					: control_cornering_brightness_slider), cornering_preset(id));
			}
			else if (is_category(id))
			{
				active_category = static_cast<category>(id - control_category_first);
				refresh();
			}
			else if (is_hud_tab(id))
			{
				active_widget = id - control_hud_tab_first;
				refresh();
			}
			else if (is_hud_visibility(id))
			{
				select_hud_visibility(static_cast<settings::widget_visibility>(id - control_hud_visibility_first));
			}
			else if (is_hud_place(id))
			{
				select_hud_place(static_cast<settings::widget_place>(id - control_hud_place_first), false);
			}
			else if (is_navi_place(id))
			{
				select_hud_place(static_cast<settings::widget_place>(id - control_navi_place_first), true);
			}
			else if (is_navi_format(id))
			{
				settings::navi_options options = current_state.options.navi;
				options.format = static_cast<settings::navi_format>(id - control_navi_format_first);
				change_navi(options);
			}
			else if (is_navi_length(id))
			{
				settings::navi_options options = current_state.options.navi;
				options.length = static_cast<settings::navi_length>(id - control_navi_length_first);
				change_navi(options);
			}
			break;
		}
	}

	bool hold(const int id, const LPARAM position, const bool)
	{
		if (is_map_color(id))
		{
			return current_state.map_colors.available && hold_color(map_picker_of(id), id, position);
		}
		if (id == control_zoom_slider)
		{
			const RectF bar = zoom_bar();
			select_zoom(zoom_at((GET_X_LPARAM(position) / scale - bar.X) / bar.Width));
			return true;
		}
		if (id == control_hud_background_slider)
		{
			const RectF bar = hud_bar(hud_controls(hud_background_top));
			select_hud_background((GET_X_LPARAM(position) / scale - bar.X) / bar.Width * settings::highest_widget_background);
			return true;
		}
		if (id == control_hud_brightness_slider)
		{
			const RectF bar = hud_bar(hud_controls(hud_brightness_top));
			select_hud_brightness(settings::lowest_widget_brightness + (GET_X_LPARAM(position) / scale - bar.X) / bar.Width
				* (settings::highest_widget_brightness - settings::lowest_widget_brightness));
			return true;
		}
		if (id == control_navi_size_slider || id == control_hud_size_slider)
		{
			const bool navi = id == control_navi_size_slider;
			const RectF bar = hud_bar(hud_controls(navi ? navi_size_top : hud_size_top));
			const double size = settings::lowest_hud_size + (GET_X_LPARAM(position) / scale - bar.X) / bar.Width
				* (settings::highest_hud_size - settings::lowest_hud_size);
			navi ? select_navi_size(size) : select_hud_size(size);
			return true;
		}
		if (id == control_navi_background_slider)
		{
			const RectF bar = hud_bar(hud_controls(navi_background_top));
			select_navi_background((GET_X_LPARAM(position) / scale - bar.X) / bar.Width * settings::highest_widget_background);
			return true;
		}
		if (const cornering_slider *const slider = find_cornering_slider(id))
		{
			const RectF bar = cornering_slider_bar(id);
			select_cornering_value(*slider, slider->lowest + (GET_X_LPARAM(position) / scale - bar.X) / bar.Width
				* (slider->highest - slider->lowest));
			return true;
		}
		if (id == control_widget_size_slider)
		{
			const RectF bar = widget_bar();
			select_widget_size(settings::lowest_widget_size + (GET_X_LPARAM(position) / scale - bar.X) / bar.Width
				* (settings::highest_widget_size - settings::lowest_widget_size));
			return true;
		}
		if (!is_tint_slider(id))
		{
			return false;
		}
		move_tint_slider(id, tint_value_at(id, position));
		return true;
	}

	bool has_tooltip(const int id)
	{
		return id == control_headlight_leveling;
	}

	// Below the row.
	RectF tooltip_area(int)
	{
		return RectF(content_left, leveling_top + switch_height + 4, content_width, tooltip_height);
	}

	void draw_tooltip(Graphics &graphics)
	{
		const wchar_t *const lines[tooltip_lines] = {localized(text_id::graphics_the_headlights_move_when_switched_on),
			localized(text_id::graphics_as_with_real_headlights_the_light_moves),
			localized(text_id::graphics_only_at_standstill_after_the_ignition)};
		draw_tooltip_box(graphics, tooltip_area(hovered_control), hovered_control, lines);
	}

	void initialize()
	{
		active_category = category::widget;
		active_light = light_section::headlights;
		active_widget = 0;
		active_element = settings::map_element::road;
		active_area = settings::map_element::paved_area;
	}
}

namespace menu_ui
{
	bool are_widgets_selected()
	{
		return active_category == category::widget;
	}

	const page graphics_page = []
	{
		page result;
		result.add_controls = add_controls;
		result.bottom = bottom;
		result.draw = draw_tab;
		result.draw_control = draw_control;
		result.activate = activate;
		result.hold = hold;
		result.scroll = scroll;
		result.has_tooltip = has_tooltip;
		result.tooltip_area = tooltip_area;
		result.draw_tooltip = draw_tooltip;
		result.close = designer::close;
		result.update = designer::update;
		result.initialize = initialize;
		return result;
	}();
}
