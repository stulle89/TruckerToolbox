#pragma once

#include <string>

// Finds the back wall of the cab of a truck. It is measured in the visible model of the cab, which is read from the archives of the game
// in the background. So no data for the single trucks is needed.
namespace cab_wall
{
	// The place of a camera at the wall and of the fifth wheel, in meters from the origin of the truck: up and to the back.
	struct place
	{
		float height = 0;
		float back = 0;
	};

	enum class status
	{
		none,
		loading,
		ready,
		// The model was not found, for example the one of a mod.
		unavailable
	};

	// Whether this installed part (*.sii) is the cab.
	bool is_cab(const std::string &definition);
	// Starts to measure this cab, unless this was already done.
	void request(const std::string &definition);
	// The result for the cab that was requested last.
	status current_status();
	// Calculates the place above the fifth wheel. Returns false if the wall cannot be used.
	bool find_place(const place &fifth_wheel, place &result);
	void shutdown();
}
