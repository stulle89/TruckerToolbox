#pragma once

#include "game/vehicleclass.h"

// Asks Steam which DLCs of the game are installed. This is an official interface and needs no memory addresses.
namespace dlc
{
	// Call once when the plugin is loaded. The game has to be restarted after a DLC was installed anyway.
	void initialize(game_kind game);
	// The DLC "Coaches" contains the buses. Returns false if Steam does not answer, and always in ATS.
	bool is_coaches_missing();
}
