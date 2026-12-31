#include "vehicle/vehicle.h"

#include "game/gameinput.h"

#include "scssdk_input.h"

#include <array>

namespace
{
	// Short clicks are extended, so that the game does not miss them.
	constexpr ULONGLONG shortest_press = 100;
	constexpr ULONGLONG response_timeout = 1000;

	enum class input_state
	{
		unknown,
		released,
		pressed
	};

	scs_log_t game_log = nullptr;
	bool device_registered = false;
	// The states the game knows about.
	std::array<input_state, vehicle::control_count> reported_states{};

	int active_control = vehicle::no_control;
	bool releasing = false;
	// The game did not react. The control is not pressed again while it is still held.
	bool unanswered = false;
	ULONGLONG press_time = 0;

	// The game calls this function until there is nothing left to report. It ignores
	// states that have not changed.
	SCSAPI_RESULT next_input_event(scs_input_event_t *const event, const scs_u32_t flags, const scs_context_t)
	{
		if (flags & SCS_INPUT_EVENT_CALLBACK_FLAG_first_after_activation)
		{
			reported_states.fill(input_state::unknown);
		}
		for (int index = 0; index < vehicle::control_count; ++index)
		{
			const bool pressed = index == active_control && !releasing;
			const input_state state = pressed ? input_state::pressed : input_state::released;
			if (reported_states[index] != state)
			{
				reported_states[index] = state;
				event->input_index = static_cast<scs_u32_t>(index);
				event->value_bool.value = pressed ? 1 : 0;
				return SCS_RESULT_ok;
			}
		}
		return SCS_RESULT_not_found;
	}

	void finish_press()
	{
		active_control = vehicle::no_control;
		releasing = false;
		unanswered = false;
		game_input::release_focus(game_input::reason_vehicle_control);
	}

	void reset_state()
	{
		device_registered = false;
		reported_states.fill(input_state::unknown);
		finish_press();
	}
}

namespace vehicle
{
	bool is_supported()
	{
		return device_registered;
	}

	void update(const int held_control, const HWND game_window)
	{
		if (!device_registered)
		{
			return;
		}
		const ULONGLONG now = GetTickCount64();
		if (active_control == no_control)
		{
			if (held_control != no_control)
			{
				active_control = held_control;
				press_time = now;
				// The game does not read any input device while the menu has the focus.
				game_input::hold_focus(game_input::reason_vehicle_control, game_window);
			}
			return;
		}

		const input_state reported = reported_states[active_control];
		if (!releasing)
		{
			const bool noticed = reported == input_state::pressed && now - press_time >= shortest_press;
			const bool timed_out = reported != input_state::pressed && now - press_time >= response_timeout;
			if (timed_out)
			{
				game_log(SCS_LOG_TYPE_warning, "TruckerToolbox: the game does not accept input for the vehicle.");
			}
			if (timed_out || (noticed && held_control != active_control))
			{
				releasing = true;
				unanswered = timed_out;
				press_time = now;
			}
			return;
		}
		if (unanswered && held_control == active_control)
		{
			return;
		}
		// The game must notice the release before its input is disabled again.
		if (reported == input_state::released || now - press_time >= response_timeout)
		{
			finish_press();
		}
	}
}

SCSAPI_RESULT scs_input_init(const scs_u32_t version, const scs_input_init_params_t *const params)
{
	if (version != SCS_INPUT_VERSION_1_00)
	{
		return SCS_RESULT_unsupported;
	}
	const auto *const version_params = static_cast<const scs_input_init_params_v100_t *>(params);
	game_log = version_params->common.log;
	reset_state();

	// The names are those of the game's controls, in the order of vehicle::control.
	static const scs_input_device_input_t inputs[vehicle::control_count] = {
		{"frontsuspup", "Front suspension up", SCS_VALUE_TYPE_bool},
		{"frontsuspdwn", "Front suspension down", SCS_VALUE_TYPE_bool},
		{"rearsuspup", "Rear suspension up", SCS_VALUE_TYPE_bool},
		{"rearsuspdwn", "Rear suspension down", SCS_VALUE_TYPE_bool},
		{"trlrsuspup", "Trailer suspension up", SCS_VALUE_TYPE_bool},
		{"trlrsuspdwn", "Trailer suspension down", SCS_VALUE_TYPE_bool},
		{"suspreset", "Reset suspension", SCS_VALUE_TYPE_bool},
		{"liftaxle", "Truck lift axle", SCS_VALUE_TYPE_bool},
		{"diflock", "Differential lock", SCS_VALUE_TYPE_bool},
		{"liftaxlet", "Trailer lift axle", SCS_VALUE_TYPE_bool},
		{"lwinclose", "Close left window", SCS_VALUE_TYPE_bool},
		{"lwinopen", "Open left window", SCS_VALUE_TYPE_bool},
		{"rwinclose", "Close right window", SCS_VALUE_TYPE_bool},
		{"rwinopen", "Open right window", SCS_VALUE_TYPE_bool},
		{"winlshadeup", "Left sunblind up", SCS_VALUE_TYPE_bool},
		{"winlshadedwn", "Left sunblind down", SCS_VALUE_TYPE_bool},
		{"winrshadeup", "Right sunblind up", SCS_VALUE_TYPE_bool},
		{"winrshadedwn", "Right sunblind down", SCS_VALUE_TYPE_bool},
		{"entrdoors", "Entrance doors", SCS_VALUE_TYPE_bool},
		{"lightoff", "Lights off", SCS_VALUE_TYPE_bool},
		{"lightpark", "Parking lights", SCS_VALUE_TYPE_bool},
		{"lighton", "Low beam", SCS_VALUE_TYPE_bool},
		{"hblight", "High beam", SCS_VALUE_TYPE_bool},
		{"flasher4way", "Hazard warning", SCS_VALUE_TYPE_bool},
		{"beacon", "Beacon", SCS_VALUE_TYPE_bool},
		{"cabinlight", "Interior lights", SCS_VALUE_TYPE_bool},
		{"display", "Dashboard display mode", SCS_VALUE_TYPE_bool},
		{"infotainment", "Infotainment display mode", SCS_VALUE_TYPE_bool},
		{"dashmapzoom", "Navigation zoom mode", SCS_VALUE_TYPE_bool},
		{"parking_cams", "Parking camera mode", SCS_VALUE_TYPE_bool}};

	scs_input_device_t device{};
	device.name = "truckertoolbox";
	device.display_name = "Trucker Toolbox";
	device.type = SCS_INPUT_DEVICE_TYPE_semantical;
	device.input_count = vehicle::control_count;
	device.inputs = inputs;
	device.input_event_callback = next_input_event;
	device_registered = version_params->register_device(&device) == SCS_RESULT_ok;
	if (!device_registered)
	{
		game_log(SCS_LOG_TYPE_warning,
			"TruckerToolbox failed to register its input device, the vehicle tab is not supported.");
		return SCS_RESULT_generic_error;
	}
	return SCS_RESULT_ok;
}

SCSAPI_VOID scs_input_shutdown(void)
{
	reset_state();
	game_log = nullptr;
}
