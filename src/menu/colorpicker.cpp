#include "menu/colorpicker.h"

#include <windowsx.h>

#include <string>

using namespace menu_ui;

namespace
{
	// The control for the first color of the map that does the same.
	int color_control(const color_picker &picker, const int id)
	{
		return id - picker.first + control_map_default;
	}

	bool is_slider(const color_picker &picker, const int id)
	{
		const int slider = color_control(picker, id);
		return slider >= control_map_hue_slider && slider <= control_map_brightness_slider;
	}

	int slider_id(const color_picker &picker, const int index)
	{
		return picker.first + control_map_hue_slider - control_map_default + index;
	}

	RectF slider_row(const color_picker &picker, const int index)
	{
		return RectF(picker.row.X, picker.sliders_top + index * (color_slider_height + picker.slider_gap), picker.row.Width,
			color_slider_height);
	}

	// Without the name.
	RectF button_row(const color_picker &picker)
	{
		RectF result = picker.row;
		result.X += color_label_width;
		result.Width -= color_label_width;
		return result;
	}

	const settings::map_color &shown_color(const color_picker &picker)
	{
		return picker.selected.custom ? picker.selected : picker.standard;
	}

	// 0 is the hue, 1 the saturation and 2 the brightness.
	int highest_value(const int index)
	{
		return index == 0 ? settings::highest_hue : index == 1 ? settings::highest_saturation : settings::highest_map_brightness;
	}

	int &color_value(settings::map_color &color, const int index)
	{
		return index == 0 ? color.hue : index == 1 ? color.saturation : color.brightness;
	}

	void select_color(const color_picker &picker, const settings::map_color &color)
	{
		if (color == picker.selected)
		{
			return;
		}
		picker.change(picker) = color;
		request_settings_change(current_state.options);
		refresh();
	}

	void move_slider(const color_picker &picker, const int index, const int value)
	{
		settings::map_color color = shown_color(picker);
		if (!color.custom)
		{
			// The other values have no visible effect on black, and the hue has none on gray.
			if (index != 2 && color.brightness == 0)
			{
				color.brightness = 30;
			}
			if (index == 0 && color.saturation == 0)
			{
				color.saturation = settings::highest_saturation;
			}
		}
		color.custom = true;
		color_value(color, index) = value;
		select_color(picker, color);
	}

	void draw_slider(Graphics &graphics, const color_picker &picker, const int index)
	{
		const bool hue = index == 0;
		settings::map_color shown = shown_color(picker);
		const int value = color_value(shown, index);
		const RectF row = slider_row(picker, index);
		draw_text(hue ? localized(text_id::common_hue) : index == 1 ? localized(text_id::common_saturation)
			: localized(text_id::common_brightness), row, 14, color_text, true);
		if (picker.selected.custom)
		{
			const std::wstring text = std::to_wstring(value) + (hue ? L"\u00b0" : L" %");
			draw_text(text.c_str(), row, 13, color_muted, false, DWRITE_TEXT_ALIGNMENT_TRAILING);
		}
		// The colors for the other values. The hue and the saturation are not visible if it is dark.
		settings::map_color stop = shown;
		if (hue)
		{
			stop.saturation = settings::highest_saturation;
		}
		if (index != 2)
		{
			stop.brightness = settings::highest_map_brightness;
		}
		Color colors[color_slider_stops];
		for (int part = 0; part < color_slider_stops; ++part)
		{
			color_value(stop, index) = part * (hue ? 360 : highest_value(index)) / (color_slider_stops - 1);
			colors[part] = screen_color(stop);
		}
		draw_color_slider(graphics, slider_id(picker, index), color_bar(row), colors,
			static_cast<REAL>(value) / highest_value(index));
	}
}

namespace menu_ui
{
	void add_color_picker(const color_picker &picker)
	{
		add_color_row(picker.first, picker.first + control_map_swatch_first - control_map_default, button_row(picker),
			map_swatch_count);
		for (int index = 0; index < color_slider_count; ++index)
		{
			add_slider(slider_id(picker, index), color_bar(slider_row(picker, index)));
		}
	}

	void draw_color_picker(Graphics &graphics, const color_picker &picker, const wchar_t *const name)
	{
		draw_color_name(graphics, button_row(picker), name, screen_color(shown_color(picker)));
		for (int index = 0; index < color_slider_count; ++index)
		{
			draw_slider(graphics, picker, index);
		}
	}

	void draw_color_button(Graphics &graphics, const color_picker &picker, const control &item)
	{
		if (is_slider(picker, item.id))
		{
			return;
		}
		if (item.id == picker.first)
		{
			draw_button(graphics, item, localized(text_id::common_default), !picker.selected.custom);
			return;
		}
		const settings::map_color &color = picker.swatches[color_control(picker, item.id) - control_map_swatch_first];
		const bool selected = picker.selected == color;
		// Dark colors would not be visible on the card.
		if (color.brightness < 30 && !selected && hovered_control != item.id && pressed_control != item.id)
		{
			fill_rounded(graphics, item.bounds, corner_radius, screen_color(color), color_muted);
			return;
		}
		draw_swatch(graphics, item, screen_color(color), selected);
	}

	void activate_color(const color_picker &picker, const int id)
	{
		if (!is_slider(picker, id))
		{
			select_color(picker, id == picker.first ? settings::map_color()
				: picker.swatches[color_control(picker, id) - control_map_swatch_first]);
		}
	}

	bool hold_color(const color_picker &picker, const int id, const LPARAM position)
	{
		if (!is_slider(picker, id))
		{
			return false;
		}
		const int index = color_control(picker, id) - control_map_hue_slider;
		move_slider(picker, index, slider_value(color_bar(slider_row(picker, index)), highest_value(index), position));
		return true;
	}

	void scroll_color(const color_picker &picker, const REAL x, const REAL y, const int delta)
	{
		for (int index = 0; index < color_slider_count; ++index)
		{
			if (pressed_control != control_none || !slider_row(picker, index).Contains(x, y))
			{
				continue;
			}
			const int steps = wheel_steps(delta);
			if (steps != 0)
			{
				settings::map_color shown = shown_color(picker);
				const int value = color_value(shown, index) + steps * color_wheel_step;
				move_slider(picker, index, value < 0 ? 0 : value > highest_value(index) ? highest_value(index) : value);
			}
		}
	}

	Color screen_color(const daytime_lights::color &color)
	{
		const auto part = [&color](const int index)
		{
			return static_cast<BYTE>(color.parts[index] * 255 + 0.5f);
		};
		return Color(255, part(0), part(1), part(2));
	}

	Color screen_color(const settings::map_color &color)
	{
		daytime_lights::color result = daytime_lights::color_of(color.hue, color.saturation);
		for (float &part : result.parts)
		{
			part *= color.brightness / static_cast<float>(settings::highest_map_brightness);
		}
		return screen_color(result);
	}

	RectF color_bar(const RectF &row)
	{
		return RectF(row.X + color_label_width, row.Y + (row.Height - color_bar_height) / 2,
			row.Width - color_label_width - color_value_width, color_bar_height);
	}

	int slider_value(const RectF &bar, const int highest, const LPARAM position)
	{
		const REAL part = (GET_X_LPARAM(position) / scale - bar.X) / bar.Width;
		return static_cast<int>((part <= 0 ? 0 : part >= 1 ? 1 : part) * highest + 0.5f);
	}

	void add_slider(const int id, RectF bar)
	{
		bar.Inflate(10, (color_slider_height - color_bar_height) / 2 + 2);
		controls.push_back({id, bar, true});
	}

	void add_color_row(const int default_id, const int first_swatch, const RectF &bounds, const int count)
	{
		// The first button is as wide as the ones of the headlights.
		const REAL width = (bounds.Width - 3 * color_row_gap) / 4;
		controls.push_back({default_id, RectF(bounds.X, bounds.Y, width, bounds.Height), true});
		const REAL left = bounds.X + width + color_row_gap;
		const REAL swatch_width = (bounds.GetRight() - left - (count - 1) * color_row_gap) / count;
		for (int index = 0; index < count; ++index)
		{
			controls.push_back({first_swatch + index,
				RectF(left + index * (swatch_width + color_row_gap), bounds.Y, swatch_width, bounds.Height), true});
		}
	}

	void draw_color_slider(Graphics &graphics, const int id, const RectF &bar, const Color (&colors)[color_slider_stops],
		const REAL part)
	{
		REAL positions[color_slider_stops];
		for (int index = 0; index < color_slider_stops; ++index)
		{
			positions[index] = index / (color_slider_stops - 1.0f);
		}
		// The brush repeats its colors at the edges.
		Gdiplus::LinearGradientBrush brush(Gdiplus::PointF(bar.X - 1, 0), Gdiplus::PointF(bar.GetRight() + 1, 0), colors[0],
			colors[color_slider_stops - 1]);
		brush.SetInterpolationColors(colors, positions, color_slider_stops);
		Gdiplus::GraphicsPath path;
		add_rounded_rectangle(path, bar, corner_radius);
		graphics.FillPath(&brush, &path);

		const bool active = hovered_control == id || pressed_control == id;
		const Gdiplus::PointF handle(bar.X + bar.Width * part, bar.Y + bar.Height / 2);
		draw_dot(graphics, handle, active ? 12.0f : 11.0f, color_outline);
		draw_dot(graphics, handle, active ? 10.0f : 9.0f, color_muted);
		draw_dot(graphics, handle, 6, color_field);
	}

	void draw_color_name(Graphics &graphics, RectF name, const wchar_t *const text, const Color &color)
	{
		name.X -= color_label_width;
		name.Width = color_label_width;
		constexpr REAL dot_distance = 18;
		draw_text(text, name, 14, color_text, true);
		draw_dot(graphics, {name.GetRight() - dot_distance, name.Y + name.Height / 2}, 9, color_text);
		draw_dot(graphics, {name.GetRight() - dot_distance, name.Y + name.Height / 2}, 7.5f, color);
	}

	void draw_swatch(Graphics &graphics, const control &item, const Color &color, const bool selected)
	{
		RectF bounds = item.bounds;
		if (selected)
		{
			fill_rounded(graphics, bounds, corner_radius, color_highlight);
			bounds.Inflate(-2, -2);
			fill_rounded(graphics, bounds, corner_radius, color_outline);
			bounds.Inflate(-2, -2);
		}
		else if (hovered_control == item.id || pressed_control == item.id)
		{
			fill_rounded(graphics, bounds, corner_radius, color_text);
			bounds.Inflate(-2, -2);
		}
		fill_rounded(graphics, bounds, corner_radius, color);
	}
}
