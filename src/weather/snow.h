#pragma once

#include "game/gamememory.h"

// The game has no weather type for snow. In bad weather, it snows instead of raining as soon
// as the temperature is not above 0 degrees. Snow is therefore bad weather in a climate that
// is made colder. The changed values are not saved by the game. All functions must be called
// from the game's main thread.
namespace snow
{
	// The highest temperature of a climate in degrees Celsius while it snows. All other
	// temperatures keep their distance to it.
	constexpr float highest_temperature = -2;

	void initialize(const game_memory::addresses &source, bool supported);
	// Restores the temperatures.
	void shutdown();
	bool is_supported();
	// Makes the current climate colder, or restores all climates. The new temperatures are
	// used as soon as the game updates the sky, for example when the weather is set.
	bool change(bool active);
	bool is_active();
	// Call once per frame. Every region has its own climate, which has to be changed when
	// the player gets there.
	void update();
}
