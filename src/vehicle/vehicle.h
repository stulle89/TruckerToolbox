#pragma once

#include <Windows.h>

#include <array>

// Operates the air suspension, the lift axles, the differential lock, the windows,
// the sunblinds, the entrance doors, the lights and the displays in the vehicle through the
// input API of the game, as if the user pressed the assigned keys. The key bindings of the user do not matter. All functions must be called from the game's main thread.
namespace vehicle
{
	// The first six are moved for as long as the control is held.
	enum control
	{
		front_up,
		front_down,
		rear_up,
		rear_down,
		trailer_up,
		trailer_down,
		reset_suspension,
		truck_axle,
		differential_lock,
		trailer_axle,
		// Only trucks have the windows, only buses the sunblinds and the doors.
		left_window_close,
		left_window_open,
		right_window_close,
		right_window_open,
		left_blind_up,
		left_blind_down,
		right_blind_up,
		right_blind_down,
		entrance_doors,
		// Each of the first three selects its mode directly, in the order of light_mode.
		lights_off,
		lights_parking,
		lights_low_beam,
		high_beam,
		hazard_warning,
		beacon,
		interior_light,
		// Each press switches to the next mode of the display.
		dashboard_display,
		infotainment_display,
		navigation_zoom,
		parking_camera,
		control_count
	};

	enum class light_mode
	{
		off,
		parking,
		low_beam
	};

	constexpr int light_mode_count = 3;

	// The lamps of accessories at the front and on the roof. The game has no key for them, so they are switched in its memory.
	enum auxiliary_place
	{
		front,
		roof,
		auxiliary_count
	};

	struct auxiliary_light
	{
		bool mounted = false;
		// It is only lit together with the low beam.
		bool selected = false;

		bool operator==(const auxiliary_light &other) const
		{
			return mounted == other.mounted && selected == other.selected;
		}
	};

	// The telemetry does not contain the interior light.
	struct lights
	{
		light_mode mode = light_mode::off;
		bool high_beam = false;
		bool hazard_warning = false;
		bool beacon = false;
		// Indexed by auxiliary_place.
		std::array<auxiliary_light, auxiliary_count> auxiliary{};

		bool operator==(const lights &other) const
		{
			return mode == other.mode && high_beam == other.high_beam && hazard_warning == other.hazard_warning
				&& beacon == other.beacon && auxiliary == other.auxiliary;
		}
	};

	constexpr int no_control = -1;

	// Returns whether the game has accepted the input device.
	bool is_supported();

	// Call once per frame with the control that is held down, or no_control.
	void update(int held_control, HWND game_window);
}
