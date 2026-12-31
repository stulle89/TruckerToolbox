#pragma once

#include "gameplay/mapselection.h"

#include <Windows.h>

// The job planner: a window of its own, because the menu is too small for it. The user selects what a job has to be
// like, and the game creates one.
namespace planner
{
	// Opens the window above the menu.
	void open(HWND game, HWND focus);
	// Opens the window again after a place was selected on the map of the game, with the criteria that it had before.
	void resume(HWND game, HWND focus, const map_selection::result &place);
	void close();
	bool is_open();
	// A name is typed at the moment.
	bool is_typing();
	void type(wchar_t character);
	// Moves the list.
	void scroll(int delta);
	// Must be called once per frame while the menu is visible.
	void update();
	// The plugin is unloaded.
	void shutdown();
}
