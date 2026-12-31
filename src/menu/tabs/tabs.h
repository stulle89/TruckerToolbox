#pragma once

#include "menu/drawing.h"

// The tabs of the menu. Each one has its own file, and the window calls the active one.
namespace menu_ui
{
	// What a tab does. Everything that it does not need can be left out.
	struct page
	{
		// Adds the buttons and sliders of the tab to the controls of the menu.
		void (*add_controls)() = [] {};
		// The lower end of the content, only needed for the tabs that determine the height
		// of the menu.
		REAL (*bottom)() = [] { return 0.0f; };
		// Draws everything that is not a control.
		void (*draw)(Graphics &graphics) = [](Graphics &) {};
		void (*draw_control)(Graphics &graphics, const control &item) = [](Graphics &, const control &) {};
		// A control was clicked.
		void (*activate)(int id) = [](int) {};
		// A control is held down. Called when the mouse button is pressed and whenever the
		// mouse is moved after that. Returns whether the control is a slider.
		bool (*hold)(int id, LPARAM position, bool pressed) = [](int, LPARAM, bool) { return false; };
		// The mouse button was released, or the menu has lost the focus.
		void (*release)() = [] {};
		void (*scroll)(REAL x, REAL y, int delta) = [](REAL, REAL, int) {};
		void (*type)(wchar_t character) = [](wchar_t) {};
		// Returns whether something is explained while the mouse is over the control.
		bool (*has_tooltip)(int id) = [](int) { return false; };
		// The explanation of the control is within this area.
		RectF (*tooltip_area)(int id) = [](int) { return RectF(); };
		// Explains the control below the mouse, if it has a tooltip. Called after the text of the menu was drawn.
		void (*draw_tooltip)(Graphics &graphics) = [](Graphics &) {};

		// The functions below are called for all tabs, not only for the active one.
		// The menu is opened or closed.
		void (*open)() = [] {};
		void (*close)() = [] {};
		// The state of the game changes. current_state is still the previous one.
		void (*change_state)(const menu::state &new_state) = [](const menu::state &) {};
		// Called after a change while the menu is visible.
		void (*follow_state)() = [] {};
		// Called once per frame while the menu is visible.
		void (*update)() = [] {};
		// The plugin is started.
		void (*initialize)() = [] {};
	};

	extern const page info_page;
	extern const page weather_page;
	extern const page refuel_page;
	extern const page repair_page;
	extern const page vehicle_page;
	extern const page tuning_page;
	extern const page graphics_page;
	extern const page gameplay_page;
	extern const page jobs_page;
	extern const page settings_page;

	// Vehicle tab.
	bool is_vehicle_control_available(int id);

	// Graphics tab.
	// The part for the widgets of the plugin is selected.
	bool are_widgets_selected();

	// Refuel tab.
	// The name of the tab, which is different for electric vehicles.
	const wchar_t *refuel_text();
	bool can_drain();
	// The new values are used at once, because several steps can follow before the
	// next update.
	void change_refuel_options(const settings::refuel_options &options);
	void follow_current_fuel();
	// Returns whether the level changes at the moment.
	bool is_refueling();

	// Weather tab.
	bool is_on_ring(REAL x, REAL y);
	// The time is typed at the moment.
	extern bool time_input_focused;
	// An incomplete time is replaced by the selected one.
	void leave_time_input();

	// Settings tab.
	// The part with the hotkeys is selected.
	bool are_hotkeys_selected();
	// The next pressed key or button becomes the new hotkey.
	extern bool capturing_hotkey;
	void stop_hotkey_capture();
	void capture_hotkey(int key);
}
