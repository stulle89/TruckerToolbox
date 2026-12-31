#include "menu/timelapse.h"

#include <cmath>
#include <string>

using namespace menu_ui;

namespace
{
	constexpr REAL lapse_button_gap = 8;

	std::wstring real_time_text(const unsigned int seconds)
	{
		const std::wstring rest = std::to_wstring(seconds % 60) + L" s";
		return localized(text_id::weather_realtime)
			+ (seconds < 60 ? rest : std::to_wstring(seconds / 60) + L" min " + rest);
	}
}

namespace menu_ui
{
	bool can_change_time()
	{
		return current_state.time_changeable && !current_state.time_lapse_active;
	}

	void add_lapse_controls(const REAL left, const REAL top, const REAL width, const bool enabled)
	{
		const REAL button_top = top + lapse_heading_height + lapse_heading_gap;
		const REAL button_width = (width - 3 * lapse_button_gap) / 4;
		for (int index = 0; index < 4; ++index)
		{
			controls.push_back({control_lapse_off + index,
				RectF(left + index * (button_width + lapse_button_gap), button_top, button_width, lapse_button_height),
				current_state.time_lapse_supported && enabled});
		}
	}

	void draw_lapse_button(Graphics &graphics, const control &item)
	{
		const int arrows = item.id - control_lapse_off;
		const bool selected = item.enabled && static_cast<int>(current_state.options.time_lapse) == arrows;
		fill_rounded(graphics, item.bounds, corner_radius, button_color(item, selected));
		const Color color = item.enabled ? color_text : color_disabled;
		const REAL x = item.bounds.X + item.bounds.Width / 2;
		const REAL y = item.bounds.Y + item.bounds.Height / 2;
		if (arrows == 0)
		{
			constexpr REAL radius = 7;
			constexpr REAL diagonal = radius * 0.707f;
			const Gdiplus::Pen pen(color, 2.2f);
			graphics.DrawEllipse(&pen, x - radius, y - radius, 2 * radius, 2 * radius);
			graphics.DrawLine(&pen, x - diagonal, y - diagonal, x + diagonal, y + diagonal);
			return;
		}
		constexpr REAL width = 10;
		constexpr REAL half_height = 6.5f;
		const Gdiplus::SolidBrush brush(color);
		for (int index = 0; index < arrows; ++index)
		{
			const REAL left = x + (index - arrows / 2.0f) * width;
			const Gdiplus::PointF arrow[] = {{left, y - half_height}, {left + width, y}, {left, y + half_height}};
			graphics.FillPolygon(&brush, arrow, 3);
		}
	}

	void draw_lapse_heading(const REAL left, const REAL top, const REAL width, const double minutes, const Color &color)
	{
		draw_text(localized(text_id::weather_time_lapse), RectF(left, top, 200, lapse_heading_height), 12, color);
		const bool active = current_state.time_lapse_active;
		const double speed = current_state.time_lapse_supported ? settings::minutes_per_second(
			current_state.options.time_lapse, current_state.options.time_lapse_duration) : 0;
		if (!active && (minutes <= 0 || speed <= 0))
		{
			return;
		}
		const unsigned int seconds = active ? current_state.time_lapse_seconds
			: static_cast<unsigned int>(std::ceil(minutes / speed - 0.001));
		draw_text(real_time_text(seconds).c_str(), RectF(left, top, width, lapse_heading_height), 12,
			active ? color_highlight : color_muted, active, DWRITE_TEXT_ALIGNMENT_TRAILING);
	}

	void request_lapse_speed(const settings::time_lapse_speed speed)
	{
		settings::values options = current_state.options;
		options.time_lapse = speed;
		request_settings_change(options);
	}

	void add_sleep_switch(const REAL left, const REAL top, const bool enabled)
	{
		controls.push_back({control_sleep, RectF(left, top, sleep_width, switch_height),
			current_state.sleep_supported && enabled});
	}

	void draw_sleep_switch(Graphics &graphics, const control &item)
	{
		draw_switch(graphics, item, localized(text_id::weather_sleep_mode), current_state.options.sleep, color_selected,
			color_highlight);
	}

	void draw_sleep_hint(const REAL left, const REAL top, const Color &color)
	{
		if (current_state.supported)
		{
			draw_text(current_state.sleep_supported ? localized(text_id::weather_9_h_fully_rested)
					: localized(text_id::weather_not_supported_in_this_version),
				RectF(left, top, sleep_width, lapse_hint_height), 11, color);
		}
	}

	void toggle_sleep()
	{
		settings::values options = current_state.options;
		options.sleep = !options.sleep;
		request_settings_change(options);
	}

	bool has_sleep_tooltip(const int id)
	{
		return id == control_sleep && current_state.sleep_supported;
	}

	void draw_sleep_tooltip(Graphics &graphics, const RectF &area, const wchar_t *const heading)
	{
		const wchar_t *const lines[tooltip_lines] = {heading,
			localized(text_id::weather_the_longer_you_sleep_the_more_your_fatigue),
			localized(text_id::weather_9_h_also_count_as_rest_period_less)};
		draw_tooltip_box(graphics, area, control_sleep, lines);
	}
}
