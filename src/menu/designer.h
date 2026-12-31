#pragma once

#include <Windows.h>

// The widget designer: a window of its own, because the menu is too small for it. The user drags the entries of a
// widget into the order in which they are shown.
namespace designer
{
	// Opens the window above the menu. The widgets are counted from 0.
	void open(HWND game, HWND focus, int widget);
	void close();
	bool is_open();
	// Must be called once per frame while the menu is visible.
	void update();
	// The plugin is unloaded.
	void shutdown();
}
