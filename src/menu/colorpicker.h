#pragma once

#include "menu/drawing.h"

// The controls for a color, which several tabs use: a button for the default, the swatches, and the sliders.
namespace menu_ui
{
	// A row has its name on the left side and its value on the right side of the slider.
	constexpr REAL color_label_width = 112;
	constexpr REAL color_value_width = 58;
	constexpr REAL color_row_height = 34;
	constexpr REAL color_row_gap = 8;
	constexpr REAL color_slider_height = 24;
	constexpr REAL color_bar_height = 14;
	// Hue, saturation and brightness.
	constexpr int color_slider_count = 3;
	constexpr int color_slider_stops = 7;
	constexpr int color_wheel_step = 5;

	// For the arrows of the navigation and the dots at blocked roads.
	constexpr settings::map_color arrow_swatches[] = {{true, 0, 0, 95}, {true, 0, 100, 100}, {true, 30, 100, 100},
		{true, 55, 100, 100}, {true, 120, 100, 100}, {true, 190, 100, 100}, {true, 285, 100, 100}};
	static_assert(sizeof(arrow_swatches) / sizeof(arrow_swatches[0]) == map_swatch_count);

	struct color_picker
	{
		// The first control. The others follow in the same order as after control_map_default.
		int first = control_none;
		// The name, the button for the default and the swatches.
		RectF row;
		REAL sliders_top = 0;
		REAL slider_gap = 0;
		// Contains map_swatch_count colors.
		const settings::map_color *swatches = nullptr;
		settings::map_color selected;
		// Returns the setting that contains the selected color. Only called to change it.
		settings::map_color &(*change)(const color_picker &picker) = nullptr;
		// Shown as long as no color is selected.
		settings::map_color standard;
	};

	void add_color_picker(const color_picker &picker);
	void draw_color_picker(Graphics &graphics, const color_picker &picker, const wchar_t *name);
	// The button for the default or a swatch.
	void draw_color_button(Graphics &graphics, const color_picker &picker, const control &item);
	void activate_color(const color_picker &picker, int id);
	// Returns whether the control is one of the sliders.
	bool hold_color(const color_picker &picker, int id, LPARAM position);
	void scroll_color(const color_picker &picker, REAL x, REAL y, int delta);

	// The parts are also used on their own.
	Color screen_color(const daytime_lights::color &color);
	Color screen_color(const settings::map_color &color);
	// The slider in a row.
	RectF color_bar(const RectF &row);
	// From 0 to the highest value.
	int slider_value(const RectF &bar, int highest, LPARAM position);
	void add_slider(int id, RectF bar);
	// The button for the default and the swatches.
	void add_color_row(int default_id, int first_swatch, const RectF &bounds, int count);
	// The handle always looks the same, only the bar shows colors. The part is between 0 and 1.
	void draw_color_slider(Graphics &graphics, int id, const RectF &bar, const Color (&colors)[color_slider_stops], REAL part);
	// The current color on the right side of the name. The row does not contain the name.
	void draw_color_name(Graphics &graphics, RectF name, const wchar_t *text, const Color &color);
	void draw_swatch(Graphics &graphics, const control &item, const Color &color, bool selected);
}
