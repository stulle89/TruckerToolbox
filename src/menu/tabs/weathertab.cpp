#include "menu/tabs/tabs.h"

#include "menu/symbols.h"
#include "menu/timelapse.h"

#include <windowsx.h>

#include <cmath>
#include <cstdio>
#include <cwchar>

using namespace menu_ui;

// The weather, the skybox and the time of the day.
namespace
{
	constexpr REAL weather_card_top = content_top + 22;
	// The temperature is shown above the buttons.
	constexpr REAL weather_top = weather_card_top + 30;
	constexpr REAL weather_height = 48;
	constexpr REAL skybox_label_top = weather_top + weather_height + card_padding + 22;
	constexpr REAL skybox_top = skybox_label_top + 22 + card_padding;
	constexpr REAL skybox_height = 40;
	constexpr REAL skybox_gap = 8;
	constexpr unsigned int skyboxes_per_row = 10;
	constexpr unsigned int max_skyboxes = 50;
	constexpr REAL time_card_height = 252;
	constexpr REAL time_card_padding = 22;
	constexpr REAL set_time_height = 38;
	// The button ends at the same height as the hint below the ring.
	constexpr REAL set_time_bottom = 16;
	constexpr REAL time_input_size = 30;
	// Position of the time lapse below the in-game time.
	constexpr REAL time_lapse_offset = 64;
	// The switch for sleeping and its hint are on the right of the in-game time.
	constexpr REAL sleep_hint_gap = 3;
	constexpr REAL ring_radius = 90;
	constexpr REAL ring_width = 14;
	constexpr REAL ring_grab_distance = 18;
	constexpr REAL ring_hint_width = 224;
	constexpr int minutes_per_day = 24 * 60;
	constexpr int ring_step_minutes = 5;

	// Follows the game time until the user picks another time.
	unsigned int selected_minute = 0;
	// The user has stopped the time lapse. Its target stays selected.
	bool lapse_canceled = false;
	bool time_input_modified = false;
	bool time_input_invalid = false;
	wchar_t time_input_text[6]{};
	// The next typed character replaces the whole text.
	bool time_input_selected = false;
	bool caret_visible = false;

	unsigned int visible_skyboxes()
	{
		if (!current_state.environment_available)
		{
			return 0;
		}
		return current_state.skybox_count < max_skyboxes ? current_state.skybox_count : max_skyboxes;
	}

	REAL time_label_top()
	{
		const unsigned int count = visible_skyboxes();
		const unsigned int rows = count == 0 ? 1 : (count + skyboxes_per_row - 1) / skyboxes_per_row;
		return skybox_top + rows * (skybox_height + skybox_gap) - skybox_gap + card_padding + 22;
	}

	RectF time_card()
	{
		return RectF(content_left, time_label_top() + 22, content_width, time_card_height);
	}

	bool is_lapse_selected()
	{
		return current_state.time_lapse_supported
			&& current_state.options.time_lapse != settings::time_lapse_speed::off;
	}

	// The time must not change twice if the truck is being refueled.
	bool can_set_time()
	{
		return can_change_time() && !(is_lapse_selected() && is_refueling());
	}

	Gdiplus::PointF ring_center()
	{
		const RectF card = time_card();
		return Gdiplus::PointF(card.X + 118, card.Y + 20 + ring_radius + ring_width / 2);
	}

	RectF time_input_box()
	{
		const Gdiplus::PointF center = ring_center();
		return RectF(center.X - 52, center.Y - 21, 104, 42);
	}

	// The column on the right of the ring.
	RectF time_column()
	{
		const RectF card = time_card();
		return RectF(card.X + 236, card.Y + time_card_padding, card.Width - 236 - 18,
			card.Height - 2 * time_card_padding);
	}

	// Midnight is at the bottom and noon at the top, running clockwise.
	Gdiplus::PointF ring_point(const unsigned int minute, const REAL radius)
	{
		const REAL angle = 2 * pi * minute / minutes_per_day;
		const Gdiplus::PointF center = ring_center();
		return Gdiplus::PointF(center.X - std::sin(angle) * radius, center.Y + std::cos(angle) * radius);
	}

	unsigned int ring_minute_at(const LPARAM position)
	{
		const Gdiplus::PointF center = ring_center();
		const REAL x = GET_X_LPARAM(position) / scale - center.X;
		const REAL y = GET_Y_LPARAM(position) / scale - center.Y;
		REAL turn = std::atan2(-x, y) / (2 * pi);
		if (turn < 0)
		{
			turn += 1;
		}
		const int steps = static_cast<int>(turn * minutes_per_day / ring_step_minutes + 0.5f);
		return static_cast<unsigned int>(steps * ring_step_minutes % minutes_per_day);
	}

	void add_controls()
	{
		const REAL left = content_left + card_padding;
		const REAL card_width = (card_content_width - 2 * 12) / 3;
		controls.push_back({control_sun, RectF(left, weather_top, card_width, weather_height),
			current_state.environment_available});
		controls.push_back({control_rain, RectF(left + card_width + 12, weather_top, card_width, weather_height),
			current_state.environment_available});
		controls.push_back({control_snow, RectF(left + 2 * (card_width + 12), weather_top, card_width, weather_height),
			current_state.environment_available && current_state.snow_supported});

		const REAL skybox_width = (card_content_width - (skyboxes_per_row - 1) * skybox_gap) / skyboxes_per_row;
		for (unsigned int index = 0; index < visible_skyboxes(); ++index)
		{
			controls.push_back({control_skybox_first + static_cast<int>(index),
				RectF(left + (index % skyboxes_per_row) * (skybox_width + skybox_gap),
					skybox_top + (index / skyboxes_per_row) * (skybox_height + skybox_gap),
					skybox_width, skybox_height),
				true});
		}

		const RectF column = time_column();
		controls.push_back({control_set_time,
			RectF(column.X, time_card().GetBottom() - set_time_bottom - set_time_height, column.Width, set_time_height),
			current_state.time_lapse_active || can_set_time()});
		const Gdiplus::PointF center = ring_center();
		const REAL reach = ring_radius + ring_grab_distance;
		controls.push_back({control_time_input, time_input_box(), can_change_time() && current_state.time_available});
		controls.push_back({control_time_ring, RectF(center.X - reach, center.Y - reach, 2 * reach, 2 * reach),
			can_change_time()});

		add_sleep_switch(column.GetRight() - sleep_width, column.Y, true);
		add_lapse_controls(column.X, column.Y + time_lapse_offset, column.Width, true);
	}

	void draw_weather_card(Graphics &graphics, const control &item)
	{
		const int shown = current_state.weather == 0 ? control_sun : current_state.snowing ? control_snow : control_rain;
		const bool selected = item.enabled && item.id == shown;
		fill_rounded(graphics, item.bounds, corner_radius, button_color(item, selected));
		const REAL icon_x = item.bounds.X + 38;
		const REAL icon_y = item.bounds.Y + item.bounds.Height / 2;
		const Color icon = item.enabled ? color_text : color_disabled;
		const Color accent = !item.enabled ? color_disabled : selected ? color_text : color_highlight;
		if (item.id == control_rain)
		{
			draw_rain(graphics, icon_x, icon_y - 1, icon, accent);
		}
		else if (item.id == control_snow)
		{
			draw_snow(graphics, icon_x, icon_y - 1, icon, accent);
		}
		else
		{
			draw_sun(graphics, icon_x, icon_y, icon, accent);
		}
		draw_text(item.id == control_rain ? localized(text_id::weather_rain)
				: item.id == control_snow ? localized(text_id::common_snow) : localized(text_id::weather_sun),
			RectF(item.bounds.X + 70, item.bounds.Y, item.bounds.Width - 80, item.bounds.Height), 15,
			item.enabled ? color_text : color_disabled, true);
	}

	void draw_skybox(Graphics &graphics, const control &item)
	{
		const int index = item.id - control_skybox_first;
		wchar_t text[8]{};
		swprintf_s(text, L"%d", index + 1);
		draw_button(graphics, item, text, static_cast<unsigned int>(index) == current_state.skybox_index);
	}

	// Color of the sky for the given minute, blended between fixed points.
	Color daylight_color(const int minute)
	{
		struct color_stop
		{
			int minute;
			int red;
			int green;
			int blue;
		};
		static constexpr color_stop stops[] = {
			{0, 44, 54, 96}, {5 * 60, 44, 54, 96}, {6 * 60 + 30, 232, 138, 92}, {8 * 60 + 30, 122, 190, 244},
			{17 * 60, 122, 190, 244}, {19 * 60 + 30, 232, 118, 82}, {21 * 60, 44, 54, 96}, {24 * 60, 44, 54, 96}};
		int index = 0;
		while (minute >= stops[index + 1].minute && stops[index + 1].minute < minutes_per_day)
		{
			++index;
		}
		const color_stop &from = stops[index];
		const color_stop &to = stops[index + 1];
		const auto blend = [&](const int first, const int second)
		{
			return static_cast<BYTE>(first + (second - first) * (minute - from.minute) / (to.minute - from.minute));
		};
		return Color(255, blend(from.red, to.red), blend(from.green, to.green), blend(from.blue, to.blue));
	}

	// The selected time in the middle of the ring can be clicked and typed.
	void draw_time_input(Graphics &graphics, const bool enabled)
	{
		const RectF box = time_input_box();
		if (!enabled)
		{
			draw_text(L"--:--", box, time_input_size, color_disabled, true, DWRITE_TEXT_ALIGNMENT_CENTER);
			return;
		}

		if (time_input_focused || time_input_invalid)
		{
			fill_rounded(graphics, box, corner_radius, color_field, time_input_invalid ? color_error : color_highlight);
		}
		else if (can_change_time() && hovered_control == control_time_input)
		{
			fill_rounded(graphics, box, corner_radius, color_field, color_field_border);
		}
		const REAL text_width = measure_text(time_input_text, time_input_size, true);
		const REAL left = box.X + (box.Width - text_width) / 2;
		if (time_input_focused && time_input_selected && time_input_text[0] != L'\0')
		{
			const Gdiplus::SolidBrush brush(color_selected);
			graphics.FillRectangle(&brush, left - 3, box.Y + 5, text_width + 6, box.Height - 10);
		}
		draw_text(time_input_text, box, time_input_size, color_text, true, DWRITE_TEXT_ALIGNMENT_CENTER);
		if (time_input_focused && !time_input_selected && caret_visible)
		{
			const Gdiplus::SolidBrush brush(color_text);
			graphics.FillRectangle(&brush, left + text_width + 1, box.Y + 7, 2.0f, box.Height - 14);
		}
	}

	void draw_time_ring(Graphics &graphics)
	{
		const bool enabled = current_state.time_changeable && current_state.time_available;
		const Gdiplus::PointF center = ring_center();
		const RectF circle(center.X - ring_radius, center.Y - ring_radius, 2 * ring_radius, 2 * ring_radius);
		if (enabled)
		{
			constexpr int segment_minutes = 4;
			for (int minute = 0; minute < minutes_per_day; minute += segment_minutes)
			{
				// Segments overlap slightly so that no gaps are visible between them.
				const Gdiplus::Pen pen(daylight_color(minute), ring_width);
				graphics.DrawArc(&pen, circle, 90 + minute / 4.0f, segment_minutes / 4.0f + 0.6f);
			}
		}
		else
		{
			const Gdiplus::Pen pen(color_button_disabled, ring_width);
			graphics.DrawEllipse(&pen, circle);
		}

		const Color label_color = enabled ? color_muted : color_disabled;
		const Gdiplus::PointF noon = ring_point(minutes_per_day / 2, ring_radius - 19);
		const Gdiplus::PointF midnight = ring_point(0, ring_radius - 19);
		draw_text(localized(text_id::weather_noon), RectF(noon.X - 30, noon.Y - 8, 60, 16), 11, label_color, false,
			DWRITE_TEXT_ALIGNMENT_CENTER);
		draw_text(localized(text_id::common_night), RectF(midnight.X - 30, midnight.Y - 8, 60, 16), 11, label_color, false,
			DWRITE_TEXT_ALIGNMENT_CENTER);

		draw_time_input(graphics, enabled);
		if (!enabled)
		{
			return;
		}

		if (selected_minute < current_state.minute_of_day)
		{
			draw_text(localized(text_id::weather_next_day), RectF(center.X - 40, center.Y + 24, 80, 16), 11, color_highlight, true,
				DWRITE_TEXT_ALIGNMENT_CENTER);
		}
		if (selected_minute != current_state.minute_of_day)
		{
			draw_dot(graphics, ring_point(current_state.minute_of_day, ring_radius), 3, color_text);
		}
		const bool active = can_change_time()
			&& (hovered_control == control_time_ring || pressed_control == control_time_ring);
		const Gdiplus::PointF handle = ring_point(selected_minute, ring_radius);
		draw_dot(graphics, handle, active ? 14.0f : 12.0f, color_outline);
		draw_dot(graphics, handle, active ? 11.0f : 9.0f, color_highlight);
		draw_dot(graphics, handle, 4, color_text);
	}

	void draw_time_card(Graphics &graphics)
	{
		const RectF card = time_card();
		fill_rounded(graphics, card, corner_radius, color_panel);
		draw_time_ring(graphics);

		const RectF column = time_column();
		wchar_t text[8] = L"--:--";
		if (current_state.time_available)
		{
			swprintf_s(text, L"%02u:%02u", current_state.minute_of_day / 60, current_state.minute_of_day % 60);
		}
		const bool lapse = current_state.time_lapse_active;
		draw_text(lapse ? localized(text_id::weather_time_lapse) : localized(text_id::weather_in_game_time),
			RectF(column.X, column.Y, column.Width, 18), 13, color_muted);
		draw_text(text, RectF(column.X, column.Y + 20, column.Width, 34), 26,
			lapse ? color_highlight : current_state.time_available ? color_text : color_disabled, true);

		draw_sleep_hint(column.GetRight() - sleep_width, column.Y + switch_height + sleep_hint_gap);

		const REAL lapse_top = column.Y + time_lapse_offset;
		const bool selected = can_set_time() && current_state.time_available;
		draw_lapse_heading(column.X, lapse_top, column.Width, selected
			? (selected_minute + minutes_per_day - current_state.minute_of_day) % minutes_per_day : 0);
		RectF hint(column.X, lapse_top + lapse_heading_height + lapse_heading_gap + lapse_button_height + lapse_hint_gap,
			column.Width, lapse_hint_height);
		if (current_state.supported && !current_state.time_lapse_supported)
		{
			draw_text(localized(text_id::common_time_lapse_not_supported_in_this_game_version),
				hint, 11, color_muted);
		}
		else
		{
			// Both sentences do not fit in one line.
			draw_text(localized(text_id::weather_time_lapse_is_only_visual_and_only_starts),
				hint, 11, color_muted);
			hint.Y += hint.Height - 1;
			draw_text(localized(text_id::weather_the_in_game_time_changes_at_the_end), hint, 11,
				color_muted);
		}
		const Gdiplus::PointF center = ring_center();
		draw_text(time_input_invalid ? localized(text_id::weather_use_hh_mm_e_g_08_30)
				: localized(text_id::weather_drag_the_ring_or_use_the_mouse_wheel),
			RectF(center.X - ring_hint_width / 2, center.Y + ring_radius + ring_width / 2 + 8, ring_hint_width, lapse_hint_height),
			11, time_input_invalid ? color_error : color_muted, false, DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	void draw_tab(Graphics &graphics)
	{
		draw_section_label(localized(text_id::weather_weather_label), content_top);
		draw_section_label(localized(text_id::weather_skybox_label), skybox_label_top);
		draw_section_label(localized(text_id::weather_time_of_day_label), time_label_top());
		fill_rounded(graphics,
			RectF(content_left, weather_card_top, content_width, weather_top + weather_height + card_padding - weather_card_top),
			corner_radius, color_panel);
		if (current_state.temperature_available)
		{
			const std::wstring temperature = filled_text(text_id::weather_outside_temperature,
				data_text(units::temperature(current_state.units, static_cast<float>(current_state.temperature)), 0));
			draw_text(temperature.c_str(), RectF(content_left + card_padding, weather_card_top + 8, card_content_width, 14), 11,
				color_muted, false, DWRITE_TEXT_ALIGNMENT_TRAILING);
		}
		const REAL skybox_card_top = skybox_top - card_padding;
		fill_rounded(graphics,
			RectF(content_left, skybox_card_top, content_width, time_label_top() - 22 - skybox_card_top),
			corner_radius, color_panel);
		if (visible_skyboxes() == 0)
		{
			draw_text(localized(text_id::common_available_once_a_game_is_loaded),
				RectF(content_left + card_padding, skybox_top, card_content_width, skybox_height), 14, color_muted);
		}
		draw_time_card(graphics);
	}

	void draw_control(Graphics &graphics, const control &item)
	{
		switch (item.id)
		{
		case control_time_ring:
		case control_time_input:
			break;
		case control_sun:
		case control_rain:
		case control_snow:
			draw_weather_card(graphics, item);
			break;
		case control_set_time:
			draw_button(graphics, item, current_state.time_lapse_skippable ? localized(text_id::weather_skip)
					: current_state.time_lapse_active ? localized(text_id::common_cancel)
					: localized(text_id::weather_set_time));
			break;
		case control_sleep:
			draw_sleep_switch(graphics, item);
			break;
		case control_lapse_off:
		case control_lapse_slow:
		case control_lapse_medium:
		case control_lapse_fast:
			draw_lapse_button(graphics, item);
			break;
		default:
			draw_skybox(graphics, item);
			break;
		}
	}

	RectF tooltip_area(int)
	{
		return RectF(content_left, time_column().Y + switch_height + 4, content_width, tooltip_height);
	}

	void draw_tooltip(Graphics &graphics)
	{
		draw_sleep_tooltip(graphics, tooltip_area(hovered_control),
			localized(text_id::weather_sleep_while_the_time_is_set));
	}

	void show_time_in_input(const unsigned int minute)
	{
		time_input_text[0] = L'\0';
		if (current_state.time_available)
		{
			swprintf_s(time_input_text, L"%02u:%02u", minute / 60, minute % 60);
		}
	}

	// Shows the target while the time lapse is active.
	void follow_current_time()
	{
		selected_minute = current_state.time_lapse_active ? current_state.time_lapse_target
			: current_state.minute_of_day;
		show_time_in_input(selected_minute);
	}

	void select_time(const unsigned int minute)
	{
		selected_minute = minute;
		time_input_modified = true;
		time_input_invalid = false;
		show_time_in_input(minute);
		refresh();
	}

	bool read_time_input(unsigned int &minute_of_day)
	{
		const wchar_t *const text = time_input_text;
		if (wcslen(text) != 5 || text[2] != L':')
		{
			return false;
		}
		for (const int index : {0, 1, 3, 4})
		{
			if (text[index] < L'0' || text[index] > L'9')
			{
				return false;
			}
		}
		const unsigned int hour = static_cast<unsigned int>((text[0] - L'0') * 10 + (text[1] - L'0'));
		const unsigned int minute = static_cast<unsigned int>((text[3] - L'0') * 10 + (text[4] - L'0'));
		minute_of_day = hour * 60 + minute;
		return hour <= 23 && minute <= 59;
	}

	void request_time_change()
	{
		if (!can_set_time())
		{
			return;
		}
		unsigned int minute_of_day = 0;
		time_input_invalid = !read_time_input(minute_of_day);
		if (!time_input_invalid)
		{
			const bool lapse = is_lapse_selected() && minute_of_day != current_state.minute_of_day;
			pending_request = {lapse ? menu::action::start_time_lapse : menu::action::set_time, minute_of_day};
			time_input_modified = false;
			time_input_focused = false;
		}
		refresh();
	}

	void type_character(const wchar_t character)
	{
		if (!time_input_focused)
		{
			return;
		}
		if (character == VK_RETURN)
		{
			request_time_change();
			return;
		}
		const bool is_digit = character >= L'0' && character <= L'9';
		if (!is_digit && character != L':' && character != VK_BACK)
		{
			return;
		}

		if (time_input_selected)
		{
			time_input_text[0] = L'\0';
		}
		size_t length = wcslen(time_input_text);
		if (character == VK_BACK)
		{
			if (length > 0)
			{
				time_input_text[length - 1] = L'\0';
			}
		}
		else if (is_digit && length < 5)
		{
			// The colon is added automatically, so 0830 becomes 08:30.
			if (length == 2)
			{
				time_input_text[length++] = L':';
			}
			time_input_text[length++] = character;
			time_input_text[length] = L'\0';
		}
		else if (character == L':' && (length == 1 || length == 2))
		{
			// 8:30 becomes 08:30.
			if (length == 1)
			{
				time_input_text[1] = time_input_text[0];
				time_input_text[0] = L'0';
			}
			time_input_text[2] = L':';
			time_input_text[3] = L'\0';
		}

		time_input_selected = false;
		time_input_modified = true;
		time_input_invalid = false;
		unsigned int minute_of_day = 0;
		if (read_time_input(minute_of_day))
		{
			selected_minute = minute_of_day;
		}
		refresh();
	}

	void activate(const int id)
	{
		switch (id)
		{
		case control_time_ring:
		case control_time_input:
			break;
		case control_sun:
			pending_request = {menu::action::set_weather, 0};
			break;
		case control_rain:
			pending_request = {menu::action::set_weather, 1};
			break;
		case control_snow:
			pending_request = {menu::action::set_weather, menu::snow};
			break;
		case control_set_time:
			if (current_state.time_lapse_active)
			{
				pending_request = {menu::action::cancel_time_lapse};
				lapse_canceled = !current_state.time_lapse_skippable;
			}
			else
			{
				request_time_change();
			}
			break;
		case control_sleep:
			toggle_sleep();
			break;
		case control_lapse_off:
		case control_lapse_slow:
		case control_lapse_medium:
		case control_lapse_fast:
			request_lapse_speed(static_cast<settings::time_lapse_speed>(id - control_lapse_off));
			break;
		default:
			pending_request = {menu::action::set_skybox, static_cast<unsigned int>(id - control_skybox_first)};
			break;
		}
	}

	REAL bottom()
	{
		return time_card().GetBottom();
	}

	bool hold(const int id, const LPARAM position, const bool pressed)
	{
		if (pressed)
		{
			time_input_selected = id == control_time_input && !time_input_focused;
			if (id == control_time_input)
			{
				time_input_focused = true;
			}
			else if (id != control_set_time)
			{
				leave_time_input();
			}
		}
		if (id != control_time_ring)
		{
			return false;
		}
		select_time(ring_minute_at(position));
		return true;
	}

	void scroll(const REAL x, const REAL y, const int delta)
	{
		if (!can_change_time() || !current_state.time_available || pressed_control != control_none
			|| !time_card().Contains(x, y))
		{
			return;
		}
		wheel_remainder += delta;
		const int steps = wheel_remainder / WHEEL_DELTA;
		wheel_remainder %= WHEEL_DELTA;
		if (steps != 0)
		{
			const int minute = (static_cast<int>(selected_minute) + steps) % minutes_per_day;
			select_time(static_cast<unsigned int>((minute + minutes_per_day) % minutes_per_day));
		}
	}

	void initialize()
	{
		lapse_canceled = false;
	}

	void open()
	{
		time_input_modified = false;
		time_input_invalid = false;
		follow_current_time();
	}

	void change_state(const menu::state &new_state)
	{
		if (new_state.time_lapse_active != current_state.time_lapse_active)
		{
			time_input_modified = lapse_canceled;
			lapse_canceled = false;
			leave_time_input();
			pressed_control = pressed_control == control_time_ring ? control_none : pressed_control;
		}
	}

	void follow_state()
	{
		if (!time_input_modified)
		{
			follow_current_time();
		}
	}

	void update()
	{
		const bool show_caret = time_input_focused && GetTickCount64() / 500 % 2 == 0;
		if (show_caret != caret_visible)
		{
			caret_visible = show_caret;
			redraw_needed = true;
		}
	}
}

namespace menu_ui
{
	bool time_input_focused = false;

	bool is_on_ring(const REAL x, const REAL y)
	{
		const Gdiplus::PointF center = ring_center();
		return std::fabs(std::hypot(x - center.X, y - center.Y) - ring_radius) <= ring_grab_distance;
	}

	void leave_time_input()
	{
		time_input_focused = false;
		time_input_invalid = false;
		unsigned int minute_of_day = 0;
		if (!read_time_input(minute_of_day))
		{
			show_time_in_input(selected_minute);
		}
	}

	const page weather_page = []
	{
		page result;
		result.add_controls = add_controls;
		result.bottom = bottom;
		result.draw = draw_tab;
		result.draw_control = draw_control;
		result.activate = activate;
		result.hold = hold;
		result.scroll = scroll;
		result.type = type_character;
		result.open = open;
		result.change_state = change_state;
		result.follow_state = follow_state;
		result.update = update;
		result.initialize = initialize;
		result.has_tooltip = has_sleep_tooltip;
		result.tooltip_area = tooltip_area;
		result.draw_tooltip = draw_tooltip;
		return result;
	}();
}
