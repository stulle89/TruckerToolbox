#pragma once

#include <string>

// Reads the buttons of game controllers and steering wheels, also while the menu has the focus. It only listens, so the game keeps
// its own access to them with the force feedback. An own thread reads them, everything else is called from the game's main thread.
namespace controllers
{
	// All controllers with XInput, such as those of the Xbox.
	constexpr unsigned int gamepad = 1;
	// The buttons of a gamepad are numbered in the order of settings::hotkey_text, those of other controllers by the device.
	constexpr int gamepad_buttons = 12;
	// Followed by up, right, down and left of each directional pad.
	constexpr int first_direction = 1000;
	constexpr int direction_count = 4;
	constexpr int highest_button = 512;
	constexpr int highest_pad = 4;

	struct button
	{
		// gamepad, or the vendor and the product of the device. 0 means no button.
		unsigned int device = 0;
		int number = 0;
	};

	// Starts reading. Does nothing if it was already started.
	void start();
	// Must be called before the DLL is unloaded.
	void stop();
	bool is_down(const button &wanted);
	bool is_connected(unsigned int device);
	// The name of the device, or an empty text if it is not connected.
	std::wstring name(unsigned int device);
	// Changes when a device is connected or removed.
	unsigned int changes();
	// Returns the first button that went down since the last call of discard_pressed, or no button.
	button take_pressed();
	void discard_pressed();
}
