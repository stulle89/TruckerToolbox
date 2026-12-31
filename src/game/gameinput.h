#pragma once

#include <Windows.h>

// Lets the game read its input devices while the menu has the focus. The game stops
// reading them as soon as its window loses the focus. All functions must be called
// from the game's main thread.
namespace game_input
{
	// The reasons why the game has to read its devices.
	enum reason : unsigned int
	{
		reason_vehicle_control = 1,
		reason_driving = 2
	};

	// Returns whether steering wheels and game controllers are supported while the menu
	// is open. The keyboard is always supported.
	bool initialize(HMODULE game);
	void shutdown();

	// Tells the game window that it has the focus until every reason is released.
	// This is sufficient for devices of plugins. The mouse cursor is not affected.
	void hold_focus(reason held_reason, HWND game_window);
	void release_focus(reason released_reason);

	// Lets the game use steering wheels, game controllers and the keys passed to
	// forward_key while the menu has the focus. Call once per frame while driving is
	// possible.
	void start_driving(HWND game_window);
	bool is_driving();
	// Passes on a keyboard message of the menu window while driving. The game reads the
	// keyboard through the messages of its window.
	void forward_key(UINT message, WPARAM key, LPARAM flags);
	// Reports all keys that are held down to the game window, except for ignored_key and the
	// ones it already knows. The game forgets them when the focus changes, for example the
	// key for accelerating.
	void press_held_keys(HWND game_window, int ignored_key);
	// Restores the devices. Does nothing if driving was not started.
	void stop_driving();
}
