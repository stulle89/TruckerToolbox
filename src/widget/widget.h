#pragma once

#include "widget/content.h"

#include <Windows.h>

#include <array>

// The widgets themselves: windows above the game that show the selected values. They never have the focus, and the mouse
// reaches the game through them. Only while the menu is open, they can be moved with the mouse. In its tab for the
// widgets, they have a frame with their number. The game itself draws the map of the navi widget, which therefore only has a window for this frame.
namespace widget
{
	using log_function = void (*)(const char *message);

	enum class asset_state
	{
		// Nothing was needed yet.
		none,
		loading,
		ready,
		// The archives of the game could not be read.
		failed
	};

	// What the widgets need to know about the menu.
	struct menu_state
	{
		bool open = false;
		// The widgets have a frame. Only while the menu is open.
		bool framed = false;
		// Null if the menu was not opened yet.
		HWND window = nullptr;
		HWND focus = nullptr;
		HWND game = nullptr;
	};

	enum class camera_view
	{
		// All widgets that are not switched off are shown then.
		unknown,
		inside,
		outside
	};

	void initialize(log_function log);
	void shutdown();

	// Must be called once per frame. The widgets are hidden while the player is not driving.
	void update(const std::array<settings::widget_options, settings::widget_count> &options, const settings::navi_options &navi,
		const data &values, settings::language language, bool driving, camera_view view, const menu_state &menu);
	// Returns whether the user has moved widgets since the last call, and changes their positions.
	bool take_positions(std::array<settings::widget_options, settings::widget_count> &options, settings::navi_options &navi);

	// The font and the symbols of the game are read in the background as soon as they are needed.
	void request_assets();
	asset_state current_asset_state();
	// Null unless they are ready.
	const assets *loaded_assets();
	// The values of the last frame.
	const data &last_values();

	// The pixels for each unit of the user interface, and the units that a widget with this size in percent can be wide.
	float scale_for(const SIZE &screen);
	float available_width(const SIZE &screen, int size);
}
