#include "menu/tabs/tabs.h"

#include "menu/symbols.h"

#include <windowsx.h>

#include <algorithm>
#include <cmath>
#include <string>

using namespace menu_ui;

// The controls of the vehicle, the lights and the displays, each in its own section. The first one contains the air
// suspension, the axles, the windows of a truck, the sunblinds and doors of a bus, and the wipers.
namespace
{
	constexpr REAL label_top = content_top + category_height + 16;
	constexpr REAL card_top = label_top + 22;
	// The section of the vehicle needs the whole height, so its cards are closer together than the ones of other tabs.
	constexpr REAL card_gap = 16;
	constexpr REAL column_header_gap = 8;
	constexpr REAL column_header_height = 18;
	constexpr REAL suspension_header_top = card_top + card_padding;
	constexpr REAL suspension_top = suspension_header_top + column_header_height + column_header_gap;
	constexpr REAL suspension_button_height = 46;
	constexpr REAL suspension_reset_top = suspension_top + 2 * suspension_button_height + 8 + 10;
	constexpr REAL suspension_reset_height = 40;
	constexpr REAL suspension_card_bottom = suspension_reset_top + suspension_reset_height + card_padding;
	constexpr REAL axle_label_top = suspension_card_bottom + card_gap;
	constexpr REAL axle_header_top = axle_label_top + 22 + card_padding;
	constexpr REAL axle_top = axle_header_top + column_header_height + column_header_gap;
	constexpr REAL axle_button_height = 48;
	// The state below a button.
	constexpr REAL state_gap = 8;
	constexpr REAL state_height = 16;
	constexpr REAL axle_card_bottom = axle_top + axle_button_height + state_gap + state_height + card_padding;
	// Windows of a truck, or sunblinds and doors of a bus.
	constexpr REAL cabin_label_top = axle_card_bottom + card_gap;
	constexpr REAL cabin_header_top = cabin_label_top + 22 + card_padding;
	constexpr REAL cabin_top = cabin_header_top + column_header_height + column_header_gap;
	constexpr REAL cabin_button_height = 46;
	constexpr REAL cabin_buttons_height = 2 * cabin_button_height + 8;
	// The entrance doors and the switch for lowering the bus below them.
	constexpr REAL doors_height = 64;
	constexpr REAL lowering_height = 30;
	constexpr REAL lowering_top = cabin_top + cabin_buttons_height - lowering_height;
	constexpr REAL cabin_card_bottom = cabin_top + cabin_buttons_height + card_padding;
	constexpr REAL wiper_label_top = cabin_card_bottom + card_gap;
	constexpr REAL wiper_card_top = wiper_label_top + 22;
	constexpr REAL wiper_bar_height = 14;
	constexpr REAL wiper_stage_gap = 8;
	constexpr REAL wiper_stage_height = 16;
	constexpr REAL wiper_value_width = 58;
	constexpr REAL wiper_card_bottom = wiper_card_top + card_padding + wiper_bar_height + wiper_stage_gap + wiper_stage_height + 8;
	// For the mouse wheel.
	constexpr int wiper_wheel_step = wipers::stage_size / 10;
	constexpr REAL column_gap = 12;
	// The symbols on the buttons of all sections have the same size.
	constexpr REAL icon_scale = 1.3f;

	// The rotary switch for the light modes, with a button for each mode around it.
	constexpr REAL mode_width = 136;
	constexpr REAL mode_height = 58;
	constexpr REAL switch_radius = 58;
	constexpr REAL switch_x = content_left + content_width / 2;
	constexpr REAL switch_y = card_top + card_padding + mode_height + 26 + switch_radius;
	constexpr REAL switch_card_bottom = switch_y + switch_radius + 20;
	// From one mode to the next one, in degrees. The middle one is at the top.
	constexpr REAL mode_angle = 60;
	// Degrees per second.
	constexpr REAL turning_speed = 400;
	constexpr REAL lamp_label_top = switch_card_bottom + 22;
	constexpr REAL lamp_top = lamp_label_top + 22 + card_padding;
	constexpr REAL lamp_height = 44;
	// The state is closer to its own button than to the one below it.
	constexpr REAL lamp_state_gap = 4;
	constexpr REAL lamp_row_gap = 12;
	constexpr REAL lamp_row_height = lamp_height + lamp_state_gap + state_height + lamp_row_gap;
	constexpr REAL lamp_card_bottom = lamp_top + 3 * lamp_row_height - lamp_row_gap + card_padding;
	constexpr REAL interior_label_top = lamp_card_bottom + card_gap;
	constexpr REAL interior_top = interior_label_top + 22 + card_padding;
	constexpr REAL interior_card_bottom = interior_top + lamp_height + lamp_state_gap + state_height + card_padding;
	constexpr REAL display_height = 64;
	constexpr REAL display_gap = 10;
	constexpr int display_count = vehicle::control_count - vehicle::dashboard_display;
	constexpr REAL display_card_bottom = card_top + 2 * card_padding + display_count * (display_height + display_gap) - display_gap;
	static_assert(interior_card_bottom <= wiper_card_bottom && display_card_bottom <= wiper_card_bottom);

	enum class category
	{
		vehicle,
		light,
		infotainment
	};

	category active_category = category::vehicle;

	// The angle at which the rotary switch is drawn. It follows the light mode of the game.
	REAL shown_angle = 0;
	ULONGLONG turned = 0;

	bool is_category(const int id)
	{
		return id >= control_vehicle_category_first && id < control_vehicle_category_first + vehicle_category_count;
	}

	category category_of(const int id)
	{
		return id >= vehicle::dashboard_display ? category::infotainment
			: id >= vehicle::lights_off ? category::light : category::vehicle;
	}

	bool is_light_mode(const int id)
	{
		return id >= vehicle::lights_off && id <= vehicle::lights_low_beam;
	}

	REAL angle_of(const vehicle::light_mode mode)
	{
		return (static_cast<int>(mode) - 1) * mode_angle;
	}

	Gdiplus::PointF switch_point(const REAL angle, const REAL distance)
	{
		const REAL radians = angle * pi / 180;
		return {switch_x + distance * std::sin(radians), switch_y - distance * std::cos(radians)};
	}

	// The columns are the front of the truck, the rear of the truck and the trailer
	// for the suspension, and the axle and the differential of the truck and the axle
	// of the trailer below.
	RectF vehicle_column(const int column, const REAL top, const REAL height)
	{
		constexpr REAL width = (card_content_width - 2 * column_gap) / 3;
		return RectF(content_left + card_padding + column * (width + column_gap), top, width, height);
	}

	// The windows have only two columns.
	RectF window_column(const int column, const REAL top, const REAL height)
	{
		constexpr REAL width = (card_content_width - column_gap) / 2;
		return RectF(content_left + card_padding + column * (width + column_gap), top, width, height);
	}

	RectF light_button(const int id)
	{
		if (is_light_mode(id))
		{
			// The outer buttons are next to the switch, at the height of their marks.
			const int side = id - vehicle::lights_parking;
			return RectF(switch_x + side * 180 - mode_width / 2, side == 0 ? card_top + card_padding : switch_y - 58,
				mode_width, mode_height);
		}
		// The hazard warning and the interior light have the whole width.
		return id == vehicle::high_beam ? window_column(0, lamp_top, lamp_height)
			: id == vehicle::beacon ? window_column(0, lamp_top + lamp_row_height, lamp_height)
			: RectF(content_left + card_padding, id == vehicle::hazard_warning ? lamp_top + 2 * lamp_row_height : interior_top,
				card_content_width, lamp_height);
	}

	// Next to the high beam and the beacon.
	RectF auxiliary_button(const int place)
	{
		return window_column(1, place == vehicle::roof ? lamp_top : lamp_top + lamp_row_height, lamp_height);
	}

	bool is_auxiliary(const int id)
	{
		return id >= control_auxiliary_first && id < control_auxiliary_first + vehicle::auxiliary_count;
	}

	bool is_auxiliary_available(const int place)
	{
		return current_state.auxiliary_lights_supported && current_state.truck_configured && current_state.lights.auxiliary[place].mounted;
	}

	RectF display_button(const int id)
	{
		return RectF(content_left + card_padding, card_top + card_padding + (id - vehicle::dashboard_display) * (display_height + display_gap),
			card_content_width, display_height);
	}

	RectF vehicle_button(const int id)
	{
		if (category_of(id) != category::vehicle)
		{
			return category_of(id) == category::light ? light_button(id) : display_button(id);
		}
		if (id == vehicle::entrance_doors)
		{
			return vehicle_column(2, cabin_top, doors_height);
		}
		if (id >= vehicle::left_window_close)
		{
			const REAL top = cabin_top + id % 2 * (cabin_button_height + 8);
			return id < vehicle::left_blind_up ? window_column((id - vehicle::left_window_close) / 2, top, cabin_button_height)
				: vehicle_column((id - vehicle::left_blind_up) / 2, top, cabin_button_height);
		}
		if (id == vehicle::reset_suspension)
		{
			return RectF(content_left + card_padding, suspension_reset_top, card_content_width, suspension_reset_height);
		}
		if (id >= vehicle::truck_axle)
		{
			return vehicle_column(id - vehicle::truck_axle, axle_top, axle_button_height);
		}
		const REAL top = suspension_top + id % 2 * (suspension_button_height + 8);
		return vehicle_column(id / 2, top, suspension_button_height);
	}

	const wchar_t *no_vehicle_text()
	{
		return vehicle_text(text_id::vehicle_no_truck, text_id::vehicle_no_bus, text_id::vehicle_no_car);
	}

	// Buses have other controls in the cabin than trucks and cars.
	bool is_vehicle_control_shown(const int id)
	{
		return id < vehicle::left_window_close || category_of(id) != category::vehicle
			|| (id >= vehicle::left_blind_up) == (current_state.vehicle_type == vehicle_class::bus);
	}

	RectF wiper_bar()
	{
		return RectF(content_left + card_padding, wiper_card_top + card_padding, card_content_width - wiper_value_width,
			wiper_bar_height);
	}

	// The stages and the position for off have the same distance to each other.
	REAL wiper_position(const RectF &bar, const int speed)
	{
		return bar.X + bar.Width * speed / (current_state.wipers.stages * wipers::stage_size);
	}

	// At the left end, the slider jumps from the slowest speed to off.
	int wiper_speed_at(const REAL position)
	{
		const RectF bar = wiper_bar();
		const int highest = current_state.wipers.stages * wipers::stage_size;
		const int speed = static_cast<int>(std::lround((position - bar.X) / bar.Width * highest));
		return speed < wipers::slowest / 2 ? wipers::off : (std::min)((std::max)(speed, wipers::slowest), highest);
	}

	void select_wiper_speed(const int speed)
	{
		wipers::state &state = current_state.wipers;
		if (!state.available || (speed == state.speed && !state.automatic))
		{
			return;
		}
		state.speed = speed;
		state.automatic = false;
		pending_request = {menu::action::set_wipers, static_cast<unsigned int>(speed)};
		refresh();
	}

	void add_controls()
	{
		constexpr REAL tab_width = (content_width - (vehicle_category_count - 1) * category_gap) / vehicle_category_count;
		for (int index = 0; index < vehicle_category_count; ++index)
		{
			controls.push_back({control_vehicle_category_first + index,
				RectF(content_left + index * (tab_width + category_gap), content_top, tab_width, category_height), true});
		}
		if (active_category == category::light)
		{
			controls.push_back({control_light_switch, RectF(switch_x - switch_radius, switch_y - switch_radius,
				2 * switch_radius, 2 * switch_radius), is_vehicle_control_available(vehicle::lights_off)});
			for (int place = 0; place < vehicle::auxiliary_count; ++place)
			{
				controls.push_back({control_auxiliary_first + place, auxiliary_button(place),
					is_auxiliary_available(place)});
			}
		}
		if (active_category == category::vehicle && current_state.wipers.available)
		{
			RectF area = wiper_bar();
			area.Inflate(10, 7);
			controls.push_back({control_wiper_slider, area, true});
		}
		if (active_category == category::vehicle && current_state.vehicle_type == vehicle_class::bus)
		{
			controls.push_back({control_bus_lowering, vehicle_column(2, lowering_top, lowering_height), current_state.bus_lowering_supported});
		}
		for (int id = 0; id < vehicle::control_count; ++id)
		{
			if (category_of(id) == active_category && is_vehicle_control_shown(id))
			{
				controls.push_back({control_vehicle_first + id, vehicle_button(id), is_vehicle_control_available(id)});
			}
		}
	}

	// Returns whether pressing the button lowers something.
	bool is_lowering(const int id)
	{
		return id == vehicle::truck_axle ? current_state.truck_axle_lifted
			: id == vehicle::trailer_axle ? current_state.trailer_axle_lifted : id % 2 != 0;
	}

	const wchar_t *vehicle_button_text(const int id)
	{
		if (id == vehicle::reset_suspension)
		{
			return localized(text_id::vehicle_reset_suspension);
		}
		if (id == vehicle::differential_lock)
		{
			return current_state.differential_locked ? localized(text_id::vehicle_unlock) : localized(text_id::vehicle_lock);
		}
		if (id == vehicle::entrance_doors)
		{
			return localized(text_id::vehicle_open_close);
		}
		if (id >= vehicle::left_blind_up)
		{
			return is_lowering(id) ? localized(text_id::vehicle_down) : localized(text_id::vehicle_up);
		}
		if (id >= vehicle::left_window_close)
		{
			return is_lowering(id) ? localized(text_id::vehicle_open) : localized(text_id::vehicle_close);
		}
		return is_lowering(id) ? localized(text_id::vehicle_lower) : localized(text_id::vehicle_raise);
	}

	// This button is higher than the others, the icon is above the text.
	void draw_doors_button(Graphics &graphics, const control &item)
	{
		constexpr REAL doors_scale = 1.2f;
		const Color color = item.enabled ? color_text : color_disabled;
		fill_rounded(graphics, item.bounds, corner_radius, button_color(item));
		const Gdiplus::GraphicsState previous = graphics.Save();
		graphics.TranslateTransform(item.bounds.X + item.bounds.Width / 2, item.bounds.Y + 23);
		graphics.ScaleTransform(doors_scale, doors_scale);
		draw_doors_icon(graphics, color);
		graphics.Restore(previous);
		draw_text(vehicle_button_text(vehicle::entrance_doors), RectF(item.bounds.X, item.bounds.Y + 40, item.bounds.Width, 20),
			15, color, true, DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	std::wstring wiper_speed_text(const wipers::state &state)
	{
		if (state.automatic)
		{
			return localized(text_id::vehicle_auto);
		}
		if (state.speed == wipers::off)
		{
			return localized(text_id::common_off);
		}
		const int tenths = (state.speed * 10 + wipers::stage_size / 2) / wipers::stage_size;
		return std::to_wstring(tenths / 10) + localized(text_id::common_decimal_separator) + std::to_wstring(tenths % 10);
	}

	void draw_wiper_slider(Graphics &graphics)
	{
		const wipers::state &state = current_state.wipers;
		const RectF bar = wiper_bar();
		fill_rounded(graphics, bar, corner_radius, color_field);
		if (!state.available)
		{
			return;
		}
		const REAL position = wiper_position(bar, state.speed);
		fill_tile(graphics, bar, RectF(bar.X, bar.Y, position - bar.X, bar.Height), color_selected);

		constexpr REAL label_width = 80;
		for (int stage = 0; stage <= state.stages; ++stage)
		{
			const REAL mark = wiper_position(bar, stage * wipers::stage_size);
			draw_slider_mark(graphics, bar, mark);
			// The outer labels end at the edges of the bar.
			const REAL shift = stage == 0 ? 0 : stage == state.stages ? 1 : 0.5f;
			const std::wstring text = stage == 0 ? localized(text_id::common_off)
				: localized(text_id::vehicle_stage) + std::to_wstring(stage);
			draw_text(text.c_str(), RectF(mark - label_width * shift, bar.GetBottom() + wiper_stage_gap, label_width, wiper_stage_height),
				11, color_muted, false, shift == 0 ? DWRITE_TEXT_ALIGNMENT_LEADING : shift == 1 ? DWRITE_TEXT_ALIGNMENT_TRAILING
					: DWRITE_TEXT_ALIGNMENT_CENTER);
		}

		draw_slider_handle(graphics, {position, bar.Y + bar.Height / 2},
			hovered_control == control_wiper_slider || pressed_control == control_wiper_slider);
		constexpr REAL value_height = 20;
		draw_text(wiper_speed_text(state).c_str(), RectF(bar.GetRight(), bar.Y + (bar.Height - value_height) / 2,
			wiper_value_width, value_height), 13, color_text, true, DWRITE_TEXT_ALIGNMENT_TRAILING);
	}

	void draw_wipers(Graphics &graphics)
	{
		draw_section_label(localized(text_id::common_windshield_wipers_label), wiper_label_top);
		const wchar_t *const text = !current_state.wipers_supported
				? localized(text_id::common_not_supported_in_this_game_version)
			: !current_state.truck_configured ? no_vehicle_text()
			: !current_state.wipers.available ? localized(text_id::vehicle_not_available_in_this_vehicle)
			: nullptr;
		if (text)
		{
			draw_text(text, RectF(content_left, wiper_label_top, content_width, 16), 12, color_muted, false,
				DWRITE_TEXT_ALIGNMENT_TRAILING);
		}
		fill_rounded(graphics, RectF(content_left, wiper_card_top, content_width, wiper_card_bottom - wiper_card_top), corner_radius,
			color_panel);
		draw_wiper_slider(graphics);
	}

	// The reason why the controls do not work, or null.
	const wchar_t *missing_text()
	{
		return !current_state.vehicle_supported
				? localized(text_id::common_not_supported_in_this_game_version)
			: current_state.truck_configured ? nullptr
			: no_vehicle_text();
	}

	// The colors of the indicators in a real vehicle. Lights without an own indicator use the color of the menu.
	const Color color_green_light(255, 0, 255, 103);
	const Color color_blue_light(255, 51, 102, 255);
	const Color color_orange_light(255, 255, 128, 24);
	const Color color_red_light(255, 255, 0, 0);

	const Color &light_color(const int id)
	{
		return id == vehicle::lights_parking || id == vehicle::lights_low_beam ? color_green_light
			: id == vehicle::high_beam ? color_blue_light
			: id == vehicle::beacon ? color_orange_light
			: id == vehicle::hazard_warning ? color_red_light
			: id == vehicle::lights_off ? color_text : color_highlight;
	}

	void draw_state_text(const wchar_t *const text, const RectF &bounds, const bool active, const Color &active_color = color_highlight)
	{
		draw_text(text, bounds, 12, active ? active_color : color_muted, false, DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	void draw_light_mode(Graphics &graphics, const control &item, const int id)
	{
		static constexpr text_id names[vehicle::light_mode_count] = {text_id::common_off,
			text_id::vehicle_parking_lights, text_id::vehicle_low_beam};
		const int index = id - vehicle::lights_off;
		const bool selected = item.enabled && index == static_cast<int>(current_state.lights.mode);
		const Color &color = item.enabled ? color_text : color_disabled;
		// Only the symbol shows the selected mode. The button does not light up while it is pressed.
		fill_rounded(graphics, item.bounds, corner_radius, !item.enabled ? color_button_disabled
			: hovered_control == item.id ? color_button_hover : color_button);
		const Gdiplus::GraphicsState previous = graphics.Save();
		graphics.TranslateTransform(item.bounds.X + item.bounds.Width / 2, item.bounds.Y + 20);
		graphics.ScaleTransform(icon_scale, icon_scale);
		draw_light_icon(graphics, id, selected ? light_color(id) : color);
		graphics.Restore(previous);
		draw_text(localized(names[index]), RectF(item.bounds.X, item.bounds.Y + 34, item.bounds.Width, 20), 14,
			color, true, DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	// A button with its state below it.
	void draw_lamp(Graphics &graphics, const control &item, const wchar_t *const name, const wchar_t *const state, const bool on,
		const Color &on_color, void (*const draw_icon)(Graphics &graphics, int id, const Color &color))
	{
		constexpr REAL half_icon = 22;
		constexpr REAL text_distance = 36;
		// The symbols of two buttons above each other are aligned, the content of a wide button is centered.
		const REAL icon_left = item.bounds.Width < card_content_width ? 40
			: (item.bounds.Width - half_icon - text_distance - measure_text(name, 15, true)) / 2 + half_icon;
		const REAL text_left = icon_left + text_distance;
		const Color &color = item.enabled ? color_text : color_disabled;
		fill_rounded(graphics, item.bounds, corner_radius, button_color(item));
		const Gdiplus::GraphicsState previous = graphics.Save();
		graphics.TranslateTransform(item.bounds.X + icon_left, item.bounds.Y + item.bounds.Height / 2);
		graphics.ScaleTransform(icon_scale, icon_scale);
		draw_icon(graphics, item.id, on ? on_color : color);
		graphics.Restore(previous);
		draw_text(name, RectF(item.bounds.X + text_left, item.bounds.Y, item.bounds.Width - text_left, item.bounds.Height), 15, color, true);
		draw_state_text(state, RectF(item.bounds.X, item.bounds.GetBottom() + lamp_state_gap, item.bounds.Width, state_height), on, on_color);
	}

	void draw_auxiliary_button(Graphics &graphics, const control &item)
	{
		const int place = item.id - control_auxiliary_first;
		const bool selected = item.enabled && current_state.lights.auxiliary[place].selected;
		const bool on = selected && current_state.lights.mode == vehicle::light_mode::low_beam;
		const wchar_t *const state = !current_state.auxiliary_lights_supported
				? localized(text_id::common_not_supported_in_this_game_version)
			: !current_state.truck_configured ? missing_text()
			: !item.enabled ? localized(text_id::vehicle_not_mounted)
			: on ? localized(text_id::common_on)
			: selected ? localized(text_id::vehicle_only_with_the_low_beam) : localized(text_id::common_off);
		draw_lamp(graphics, item, place == vehicle::front ? localized(text_id::vehicle_front_auxiliary)
				: localized(text_id::vehicle_roof_auxiliary), state, on, color_highlight,
			[](Graphics &target, const int id, const Color &color)
			{
				draw_auxiliary_icon(target, id == control_auxiliary_first + vehicle::roof, color);
			});
	}

	void draw_lamp_button(Graphics &graphics, const control &item, const int id)
	{
		static constexpr text_id names[] = {text_id::vehicle_high_beam_headlights,
			text_id::vehicle_hazard_warning, text_id::vehicle_beacon, text_id::vehicle_interior_lights};
		const int index = id - vehicle::high_beam;
		const vehicle::lights &lights = current_state.lights;
		const bool on = item.enabled && (id == vehicle::high_beam ? lights.high_beam
			: id == vehicle::hazard_warning ? lights.hazard_warning : id == vehicle::beacon && lights.beacon);
		const wchar_t *const missing = missing_text();
		const wchar_t *const text = missing ? missing
			: id == vehicle::interior_light ? localized(text_id::vehicle_only_in_compatible_vehicles)
			: on ? localized(text_id::common_on) : localized(text_id::common_off);
		draw_lamp(graphics, item, localized(names[index]), text, on, light_color(id),
			[](Graphics &target, const int control, const Color &color)
			{
				draw_light_icon(target, control - control_vehicle_first, color);
			});
	}

	void draw_display_button(Graphics &graphics, const control &item, const int id)
	{
		static constexpr text_id names[display_count] = {text_id::vehicle_dashboard_display_mode,
			text_id::vehicle_infotainment_display_mode, text_id::vehicle_navigation_zoom_mode,
			text_id::vehicle_parking_camera_mode};
		static constexpr text_id hints[display_count] = {
			text_id::vehicle_changes_the_display_in_the_dashboard,
			text_id::vehicle_changes_the_display_in_the_infotainment,
			text_id::vehicle_changes_the_zoom_of_the_navigation_in_the,
			text_id::vehicle_shows_or_hides_the_camera_only_in_compatible};
		constexpr REAL icon_left = 42;
		constexpr REAL text_left = 84;
		const int index = id - vehicle::dashboard_display;
		const Color &color = item.enabled ? color_text : color_disabled;
		fill_rounded(graphics, item.bounds, corner_radius, button_color(item));
		const Gdiplus::GraphicsState previous = graphics.Save();
		graphics.TranslateTransform(item.bounds.X + icon_left, item.bounds.Y + item.bounds.Height / 2);
		graphics.ScaleTransform(icon_scale, icon_scale);
		draw_display_icon(graphics, id, color);
		graphics.Restore(previous);
		const REAL width = item.bounds.Width - text_left;
		draw_text(localized(names[index]), RectF(item.bounds.X + text_left, item.bounds.Y + 11, width, 22), 15, color, true);
		draw_text(localized(hints[index]), RectF(item.bounds.X + text_left, item.bounds.Y + 34, width, 18), 12,
			item.enabled ? color_muted : color_disabled);
	}

	// About 20 units high, around the origin.
	void draw_category_symbol(Graphics &graphics, const category shown)
	{
		if (shown == category::light)
		{
			draw_headlight(graphics, color_tile_symbol, color_highlight);
			return;
		}
		Gdiplus::Pen pen(color_tile_symbol, 1.6f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		Gdiplus::GraphicsPath outline;
		if (shown == category::vehicle)
		{
			// A truck or a bus from the front, with its mirrors, windshield, lamps and wheels.
			add_rounded_rectangle(outline, RectF(-6.8f, -9.0f, 13.6f, 16.0f), 2.4f);
			graphics.DrawPath(&pen, &outline);
			fill_rounded(graphics, RectF(-4.2f, -6.2f, 8.4f, 5.4f), 1, color_highlight);
			for (const REAL side : {-1.0f, 1.0f})
			{
				graphics.DrawLine(&pen, side * 9.4f, -5.0f, side * 9.4f, -1.4f);
				graphics.DrawLine(&pen, side * 4.4f, 7.4f, side * 4.4f, 9.2f);
				draw_dot(graphics, {side * 3.6f, 3.4f}, 1.2f, color_tile_symbol);
			}
			return;
		}
		// A screen with a note.
		add_rounded_rectangle(outline, RectF(-10, -8.4f, 20, 16.8f), 2.4f);
		graphics.DrawPath(&pen, &outline);
		const Gdiplus::SolidBrush brush(color_highlight);
		graphics.FillEllipse(&brush, -4.6f, 1.2f, 4.2f, 3.4f);
		graphics.FillEllipse(&brush, 1.0f, 0.4f, 4.2f, 3.4f);
		Gdiplus::Pen stem(color_highlight, 1.6f);
		stem.SetLineJoin(Gdiplus::LineJoinRound);
		const Gdiplus::PointF stems[] = {{-1.2f, 2.8f}, {-1.2f, -4.0f}, {4.4f, -4.8f}, {4.4f, 2.0f}};
		graphics.DrawLines(&stem, stems, 4);
	}

	// Like the light switch of a vehicle: a knob with a grip whose line points to the selected mode.
	void draw_light_switch(Graphics &graphics, const control &item)
	{
		constexpr REAL knob_radius = switch_radius - 9;
		constexpr REAL grip_width = 20;
		const bool active = item.enabled && (hovered_control == item.id || pressed_control == item.id);
		for (int index = 0; index < vehicle::light_mode_count; ++index)
		{
			const auto mode = static_cast<vehicle::light_mode>(index);
			Gdiplus::Pen mark(item.enabled && current_state.lights.mode == mode ? light_color(vehicle::lights_off + index) : color_disabled, 3);
			mark.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
			graphics.DrawLine(&mark, switch_point(angle_of(mode), switch_radius + 7), switch_point(angle_of(mode), switch_radius + 15));
		}
		draw_dot(graphics, {switch_x, switch_y}, switch_radius, color_outline);
		const Gdiplus::Pen rim(color_field_border, 1.5f);
		graphics.DrawEllipse(&rim, switch_x - switch_radius, switch_y - switch_radius, 2 * switch_radius, 2 * switch_radius);
		draw_dot(graphics, {switch_x, switch_y}, knob_radius, !item.enabled ? color_field : active ? color_button_hover : color_button);

		const Gdiplus::GraphicsState previous = graphics.Save();
		graphics.TranslateTransform(switch_x, switch_y);
		graphics.RotateTransform(shown_angle);
		fill_rounded(graphics, RectF(-grip_width / 2, -knob_radius + 3, grip_width, 2 * knob_radius - 6), grip_width / 2,
			color_field, color_field_border);
		Gdiplus::Pen line(item.enabled ? color_text : color_disabled, 4);
		line.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		graphics.DrawLine(&line, 0.0f, -knob_radius + 11, 0.0f, -knob_radius + 25);
		graphics.Restore(previous);
	}

	void draw_vehicle_button(Graphics &graphics, const control &item)
	{
		if (is_category(item.id))
		{
			const auto shown = static_cast<category>(item.id - control_vehicle_category_first);
			draw_symbol_tab(graphics, item, shown == category::vehicle ? localized(text_id::vehicle_vehicle)
					: shown == category::light ? localized(text_id::common_light) : localized(text_id::vehicle_infotainment),
				shown == active_category, [&graphics, shown]
				{
					draw_category_symbol(graphics, shown);
				});
			return;
		}
		if (item.id == control_light_switch)
		{
			draw_light_switch(graphics, item);
			return;
		}
		if (is_auxiliary(item.id))
		{
			draw_auxiliary_button(graphics, item);
			return;
		}
		if (item.id == control_bus_lowering)
		{
			draw_switch(graphics, item, localized(text_id::vehicle_lower), current_state.options.bus_lowering,
				color_selected, color_highlight);
			return;
		}
		// The slider is drawn together with its card.
		if (!is_vehicle_button(item.id))
		{
			return;
		}
		if (active_category != category::vehicle)
		{
			const int light = item.id - control_vehicle_first;
			if (active_category == category::infotainment)
			{
				draw_display_button(graphics, item, light);
			}
			else if (is_light_mode(light))
			{
				draw_light_mode(graphics, item, light);
			}
			else
			{
				draw_lamp_button(graphics, item, light);
			}
			return;
		}
		constexpr REAL icon_width = 34 * icon_scale;
		constexpr REAL gap = 12;
		const int id = item.id - control_vehicle_first;
		if (id == vehicle::entrance_doors)
		{
			draw_doors_button(graphics, item);
			return;
		}
		const Color color = item.enabled ? color_text : color_disabled;
		const wchar_t *const text = vehicle_button_text(id);
		REAL text_width = measure_text(text, 15, true);
		// The icons of two buttons above each other are aligned.
		if (id < vehicle::reset_suspension || id >= vehicle::left_window_close)
		{
			const REAL other_width = measure_text(vehicle_button_text(id ^ 1), 15, true);
			text_width = other_width > text_width ? other_width : text_width;
		}
		const REAL left = item.bounds.X + (item.bounds.Width - icon_width - gap - text_width) / 2;
		fill_rounded(graphics, item.bounds, corner_radius, button_color(item));

		const Gdiplus::GraphicsState previous = graphics.Save();
		graphics.TranslateTransform(left + icon_width / 2, item.bounds.Y + item.bounds.Height / 2);
		graphics.ScaleTransform(icon_scale, icon_scale);
		if (id >= vehicle::left_blind_up)
		{
			draw_blind_icon(graphics, id < vehicle::right_blind_up, is_lowering(id), color);
		}
		else if (id >= vehicle::left_window_close)
		{
			draw_window_icon(graphics, id < vehicle::right_window_close, is_lowering(id), color);
		}
		else if (id == vehicle::truck_axle || id == vehicle::trailer_axle)
		{
			draw_axle_icon(graphics, id == vehicle::trailer_axle, is_lowering(id), color);
		}
		else if (id == vehicle::differential_lock)
		{
			draw_differential_icon(graphics, color);
		}
		else if (id == vehicle::trailer_up || id == vehicle::trailer_down)
		{
			draw_trailer_suspension_icon(graphics, id == vehicle::trailer_up, color);
		}
		else
		{
			draw_suspension_icon(graphics, id, color);
		}
		graphics.Restore(previous);
		draw_text(text, RectF(left + icon_width + gap, item.bounds.Y, item.bounds.Width, item.bounds.Height), 15, color, true);
	}

	void draw_column_header(const wchar_t *const text, const RectF &bounds)
	{
		draw_text(text, bounds, 14, color_highlight, true, DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	void draw_column_header(const wchar_t *const text, const int column, const REAL top)
	{
		draw_column_header(text, vehicle_column(column, top, column_header_height));
	}

	// Active states are highlighted, like the indicators on the dashboard.
	void draw_vehicle_state(const int column, const wchar_t *const text, const bool active)
	{
		draw_state_text(text, vehicle_column(column, axle_top + axle_button_height + state_gap, state_height), active);
	}

	void draw_axle_state(const int column, const bool liftable, const bool lifted, const wchar_t *const missing_vehicle)
	{
		if (missing_vehicle)
		{
			draw_vehicle_state(column, missing_vehicle, false);
			return;
		}
		draw_vehicle_state(column, !liftable ? localized(text_id::vehicle_no_lift_axle)
				: lifted ? localized(text_id::vehicle_raised) : localized(text_id::vehicle_lowered),
			liftable && lifted);
	}

	// The text at the right end of a heading: a hint, or the reason why the controls do not work.
	void draw_hint(const wchar_t *const hint)
	{
		const wchar_t *const missing = missing_text();
		draw_text(missing ? missing : hint, RectF(content_left, label_top, content_width, 16), 12, color_muted, false,
			DWRITE_TEXT_ALIGNMENT_TRAILING);
	}

	void draw_lights(Graphics &graphics)
	{
		draw_section_label(localized(text_id::vehicle_light_modes_label), label_top);
		draw_hint(localized(text_id::vehicle_click_or_turn_with_the_mouse_wheel));
		fill_rounded(graphics, RectF(content_left, card_top, content_width, switch_card_bottom - card_top), corner_radius, color_panel);
		draw_section_label(localized(text_id::vehicle_more_lights_label), lamp_label_top);
		fill_rounded(graphics, RectF(content_left, lamp_label_top + 22, content_width, lamp_card_bottom - lamp_label_top - 22),
			corner_radius, color_panel);
		draw_section_label(localized(text_id::vehicle_interior_label), interior_label_top);
		fill_rounded(graphics, RectF(content_left, interior_label_top + 22, content_width, interior_card_bottom - interior_label_top - 22),
			corner_radius, color_panel);
	}

	void draw_displays(Graphics &graphics)
	{
		draw_section_label(localized(text_id::vehicle_displays_in_the_vehicle_label), label_top);
		draw_hint(localized(text_id::vehicle_each_click_switches_to_the_next_mode));
		fill_rounded(graphics, RectF(content_left, card_top, content_width, display_card_bottom - card_top), corner_radius, color_panel);
	}

	void draw_vehicle(Graphics &graphics)
	{
		const bool bus = current_state.vehicle_type == vehicle_class::bus;
		draw_section_label(localized(text_id::vehicle_suspension_label), label_top);
		draw_text(current_state.vehicle_supported ? localized(text_id::vehicle_hold_the_button_to_move)
				: localized(text_id::common_not_supported_in_this_game_version),
			RectF(content_left, label_top, content_width, 16), 12, color_muted, false, DWRITE_TEXT_ALIGNMENT_TRAILING);
		fill_rounded(graphics, RectF(content_left, card_top, content_width, suspension_card_bottom - card_top),
			corner_radius, color_panel);
		draw_column_header(vehicle_text(text_id::vehicle_truck_front, text_id::vehicle_bus_front, text_id::vehicle_car_front), 0, suspension_header_top);
		draw_column_header(vehicle_text(text_id::vehicle_truck_rear, text_id::vehicle_bus_rear, text_id::vehicle_car_rear), 1, suspension_header_top);
		draw_column_header(localized(text_id::vehicle_trailer), 2, suspension_header_top);

		draw_section_label(localized(text_id::vehicle_axle_label), axle_label_top);
		fill_rounded(graphics, RectF(content_left, axle_label_top + 22, content_width, axle_card_bottom - axle_label_top - 22),
			corner_radius, color_panel);
		draw_column_header(class_name(current_state.vehicle_type), 0, axle_header_top);
		draw_column_header(vehicle_text(text_id::vehicle_truck_differential, text_id::vehicle_bus_differential,
			text_id::vehicle_car_differential), 1, axle_header_top);
		draw_column_header(localized(text_id::vehicle_trailer), 2, axle_header_top);
		const wchar_t *const no_truck = current_state.truck_configured ? nullptr : no_vehicle_text();
		const wchar_t *const no_trailer =
			current_state.trailer_connected ? nullptr : localized(text_id::vehicle_no_trailer_connected);
		draw_axle_state(0, current_state.truck_axle_liftable, current_state.truck_axle_lifted, no_truck);
		draw_vehicle_state(1, no_truck ? no_truck
				: current_state.differential_locked ? localized(text_id::vehicle_locked) : localized(text_id::vehicle_unlocked),
			!no_truck && current_state.differential_locked);
		draw_axle_state(2, current_state.trailer_axle_liftable, current_state.trailer_axle_lifted, no_trailer);

		draw_section_label(bus ? localized(text_id::vehicle_sunblinds_and_doors_label) : localized(text_id::vehicle_windows_label),
			cabin_label_top);
		fill_rounded(graphics, RectF(content_left, cabin_label_top + 22, content_width, cabin_card_bottom - cabin_label_top - 22),
			corner_radius, color_panel);
		if (bus)
		{
			draw_column_header(localized(text_id::vehicle_left_sunblind), 0, cabin_header_top);
			draw_column_header(localized(text_id::vehicle_right_sunblind), 1, cabin_header_top);
			draw_column_header(localized(text_id::vehicle_entrance_doors), 2, cabin_header_top);
		}
		else
		{
			draw_column_header(localized(text_id::vehicle_left_window), window_column(0, cabin_header_top, column_header_height));
			draw_column_header(localized(text_id::vehicle_right_window), window_column(1, cabin_header_top, column_header_height));
		}
		draw_wipers(graphics);
	}

	void draw_tab(Graphics &graphics)
	{
		if (active_category == category::vehicle)
		{
			draw_vehicle(graphics);
		}
		else if (active_category == category::light)
		{
			draw_lights(graphics);
		}
		else
		{
			draw_displays(graphics);
		}
	}

	void activate(const int id)
	{
		if (is_category(id))
		{
			active_category = static_cast<category>(id - control_vehicle_category_first);
			wheel_remainder = 0;
			refresh();
		}
		else if (id == control_bus_lowering)
		{
			settings::values options = current_state.options;
			options.bus_lowering = !options.bus_lowering;
			request_settings_change(options);
		}
		else if (is_auxiliary(id) && is_auxiliary_available(id - control_auxiliary_first))
		{
			const int place = id - control_auxiliary_first;
			pending_request = {menu::action::switch_auxiliary_light, static_cast<unsigned int>(place)};
			pending_request.other_value = current_state.lights.auxiliary[place].selected ? 0 : 1;
		}
	}

	REAL bottom()
	{
		return wiper_card_bottom;
	}

	// The buttons work while they are held down, so there is nothing to do after a click.
	bool hold(const int id, const LPARAM position, const bool pressed)
	{
		if (id == control_wiper_slider)
		{
			if (current_state.wipers.available)
			{
				select_wiper_speed(wiper_speed_at(GET_X_LPARAM(position) / scale));
			}
			return true;
		}
		if (pressed && id == control_light_switch)
		{
			held_control = vehicle::lights_off + (static_cast<int>(current_state.lights.mode) + 1) % vehicle::light_mode_count;
		}
		if (pressed && is_vehicle_button(id))
		{
			held_control = id - control_vehicle_first;
		}
		return false;
	}

	// The mouse wheel presses the button of the mode for a moment, like a short click.
	void scroll_lights(const REAL x, const REAL y, const int delta)
	{
		if (!is_vehicle_control_available(vehicle::lights_off) || pressed_control != control_none || held_control != vehicle::no_control
			|| !RectF(content_left, card_top, content_width, switch_card_bottom - card_top).Contains(x, y))
		{
			return;
		}
		const int mode = static_cast<int>(current_state.lights.mode);
		const int selected = (std::min)((std::max)(mode + wheel_steps(delta), 0), vehicle::light_mode_count - 1);
		if (selected != mode)
		{
			held_control = vehicle::lights_off + selected;
		}
	}

	// Turns the switch to the light mode of the game.
	void update()
	{
		const ULONGLONG now = GetTickCount64();
		const REAL step = turning_speed * (std::min)(now - turned, 100ULL) / 1000;
		turned = now;
		const REAL target = angle_of(current_state.lights.mode);
		if (shown_angle == target)
		{
			return;
		}
		if (active_tab != tab::vehicle || active_category != category::light)
		{
			shown_angle = target;
			return;
		}
		shown_angle = shown_angle < target ? (std::min)(shown_angle + step, target) : (std::max)(shown_angle - step, target);
		redraw_needed = true;
	}

	void initialize()
	{
		active_category = category::vehicle;
		shown_angle = angle_of(vehicle::light_mode::off);
	}

	void scroll(const REAL x, const REAL y, const int delta)
	{
		if (active_category == category::light)
		{
			scroll_lights(x, y, delta);
			return;
		}
		const wipers::state &state = current_state.wipers;
		if (active_category != category::vehicle || !state.available || pressed_control != control_none
			|| !RectF(content_left, wiper_card_top, content_width, wiper_card_bottom - wiper_card_top).Contains(x, y))
		{
			return;
		}
		const int steps = wheel_steps(delta);
		if (steps == 0)
		{
			return;
		}
		// One step leads from off to the slowest speed and back.
		const int speed = state.speed == wipers::off ? (steps > 0 ? wipers::slowest + (steps - 1) * wiper_wheel_step : wipers::off)
			: state.speed + steps * wiper_wheel_step;
		select_wiper_speed(speed >= wipers::slowest ? (std::min)(speed, state.stages * wipers::stage_size)
			: state.speed > wipers::slowest ? wipers::slowest : wipers::off);
	}
}

namespace menu_ui
{
	bool is_vehicle_control_available(const int id)
	{
		if (!current_state.vehicle_supported || !current_state.truck_configured || !is_vehicle_control_shown(id))
		{
			return false;
		}
		switch (id)
		{
		case vehicle::trailer_up:
		case vehicle::trailer_down:
			return current_state.trailer_connected;
		case vehicle::truck_axle:
			return current_state.truck_axle_liftable;
		case vehicle::trailer_axle:
			return current_state.trailer_connected && current_state.trailer_axle_liftable;
		default:
			return true;
		}
	}

	const page vehicle_page = []
	{
		page result;
		result.add_controls = add_controls;
		result.bottom = bottom;
		result.draw = draw_tab;
		result.draw_control = draw_vehicle_button;
		result.activate = activate;
		result.hold = hold;
		result.scroll = scroll;
		result.update = update;
		result.initialize = initialize;
		return result;
	}();
}
