#pragma once

#include "menu/drawing.h"

// The buttons for the time lapse and the switch for the sleep mode, which are shown in the weather tab and in the refuel tab.
namespace menu_ui
{
	constexpr REAL lapse_heading_height = 16;
	// Distance between the heading and the buttons of the time lapse.
	constexpr REAL lapse_heading_gap = 4;
	constexpr REAL lapse_button_height = 34;
	constexpr REAL lapse_hint_gap = 7;
	constexpr REAL lapse_hint_height = 16;

	// The time cannot be changed in another way while the time lapse is active.
	bool can_change_time();
	// The area contains the heading, the buttons and the hint of the time lapse.
	void add_lapse_controls(REAL left, REAL top, REAL width, bool enabled);
	// One to three arrows like the symbols for fast forward, or a crossed circle for off.
	void draw_lapse_button(Graphics &graphics, const control &item);
	// The real time is shown on the right: what remains of a running time lapse, or how long the
	// selected one takes for the given minutes of the game. It is left out if nothing is selected.
	void draw_lapse_heading(REAL left, REAL top, REAL width, double minutes, const Color &color = color_muted);
	void request_lapse_speed(settings::time_lapse_speed speed);

	// The width of the switch and of the hint below it.
	constexpr REAL sleep_width = 190;
	void add_sleep_switch(REAL left, REAL top, bool enabled);
	void draw_sleep_switch(Graphics &graphics, const control &item);
	void draw_sleep_hint(REAL left, REAL top, const Color &color = color_muted);
	void toggle_sleep();
	bool has_sleep_tooltip(int id);
	// Explains the switch below the mouse, within the area.
	void draw_sleep_tooltip(Graphics &graphics, const RectF &area, const wchar_t *heading);
}
