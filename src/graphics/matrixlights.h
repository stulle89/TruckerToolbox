#pragma once

#include "game/gamememory.h"
#include "settings/settings.h"

// A matrix high beam for the player's vehicle, which the game does not have. The high beam is divided into segments next to each
// other. The low beam always stays on below it. The segments that would dazzle another vehicle go out, all others stay on. If too
// few are left, only the low beam stays on for a while. The lamps on the vehicle look the same, also the auxiliary ones, whose light
// is replaced as well. All segments are one light with the shape of the whole beam, and a second one replaces it when the segments
// change. They are not saved by the game. All functions must be called from the game's main thread.
namespace matrix_lights
{
	constexpr int segment_count = 16;
	// In meters. The automatic high beam of the game only uses 150 m, but on a motorway, oncoming vehicles are already visible before.
	constexpr float farthest_vehicle = 200;
	// In seconds. The time of longer frames has to be limited to this, so that the high beam does not come on earlier.
	constexpr float longest_frame = 0.1f;

	// Horizontal directions as the distance to the side per meter ahead, negative is left.
	struct span
	{
		float left;
		float right;
	};

	// The place of the vehicle in the world as in the telemetry, angles from 0 to 1 for a full turn.
	struct place
	{
		bool available = false;
		double x = 0;
		double y = 0;
		double z = 0;
		float heading = 0;
		float pitch = 0;
		// The head of the driver relative to the place: right, up and back. All are 0 if it is not known.
		float driver[3] = {};
	};

	struct input
	{
		place vehicle;
		// How far the headlights are tilted up, in degrees.
		float tilt = 0;
		bool paused = false;
		// Since the last frame, 0 while the game is paused.
		float seconds = 0;
		// The high beam stays off while the headlights are being moved, except while the driver flashes them.
		bool leveling = false;
	};

	struct state
	{
		// A vehicle is loaded and its headlights are known.
		bool available = false;
		bool high_beam = false;
		// Which of them are on with the high beam, from left to right.
		bool segments[segment_count] = {};
	};

	bool operator==(const state &first, const state &second);

	// The area that a segment lights up, including its soft edges.
	span segment_area(int index);
	// Returns false if the vehicle is not in front of the lamps or too far away. Keeping a segment off needs less than
	// switching it off, so that it does not flicker. The center of the lamps is relative to the place: right, up and back.
	bool find_shadow(const game_memory::road_vehicle &vehicle, const place &own, const float (&center)[3], bool keep, span &result);

	// Without the reaction, oncoming vehicles still flash their headlights as with the normal high beam.
	void initialize(const game_memory::addresses &source, bool supported, bool reaction_supported);
	// Removes the lights. The headlights must be updated or shut down afterwards.
	void shutdown();
	bool is_supported();
	// Whether the lights exist, so that the other high beam has to be off.
	bool is_active();
	// Call once per frame, after the values of the headlights were changed. Returns false once for each vehicle if the
	// lights could not be created.
	bool update(const settings::matrix_options &selected, const input &values);
	const state &current();
}
