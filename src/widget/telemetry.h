#pragma once

#include "widget/content.h"

#include "scssdk_telemetry.h"
#include "common/scssdk_telemetry_common_configs.h"

#include <string>

// The values of the telemetry that the widget needs. The game only accepts one receiver for each channel, so other parts of
// the plugin get them from here.
namespace widget
{
	// Returns the channels that are not available, separated by commas.
	std::string register_channels(const scs_telemetry_init_params_v100_t &params);
	void read_configuration(const scs_telemetry_configuration_t &configuration);
	// Adds the received values to the ones that the plugin already has.
	void read_telemetry(data &result);
	bool is_parking_brake_on();

	struct lamps
	{
		bool parking_lights = false;
		bool high_beam = false;
		bool hazard = false;
		bool beacon = false;
	};

	lamps current_lamps();
	// The position and the rotation of the vehicle in the world, or null.
	const scs_value_dplacement_t *vehicle_placement();
}
