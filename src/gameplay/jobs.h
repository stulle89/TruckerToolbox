#pragma once

#include "game/gamememory.h"
#include "gameplay/jobcatalog.h"

#include <string>

// Lets the game create jobs that match the criteria of the user. The game creates them with its own functions and
// rules, and they then appear in its lists like any other job. The external contracts of World of Trucks come from a
// server and are never touched. All functions must be called from the game's main thread.
namespace jobs
{
	enum class status
	{
		idle,
		searching,
		created,
		// There is no job for the criteria, or the game did not create it after several attempts.
		not_found
	};

	struct result
	{
		status state = status::idle;
		kind type = kind::freight;
		// The city and the company, or the name of a bus stop.
		std::wstring start;
		std::wstring target;
		std::wstring cargo;
		// The stops of a line between its start and its end.
		int stops = 0;
		std::wstring between;
		std::uint32_t distance = 0;
		// The job has to be started before this minute of the game.
		std::uint32_t due = 0;
		// Counts the created jobs.
		unsigned int number = 0;
	};

	// Replaces the keys in a text of the game.
	using translate_function = std::wstring (*)(const char *text);

	void initialize(const game_memory::addresses &source, bool freight_supported, bool market_supported, bool bus_supported,
		bool car_supported, bool list_supported);
	void shutdown();
	bool is_supported(kind type);

	// Reads the companies, bus stops and cargo of the current game. This takes a moment, so it is only done for the
	// job planner.
	void load(translate_function translate);
	void unload();
	// Null if they are not loaded.
	const catalog *loaded();
	// Only for tests without the game.
	void use(const catalog &example);

	void start(const criteria &wanted);
	void stop();
	const result &current();
	// Must be called once per frame. Continues the search for a short time.
	void update();

	// Whether the list of the game can be opened that contains the created job.
	bool can_show_list();
	// Opens this list, and shows only the jobs of the same city with the same cargo or target.
	bool show_list();
	// Must be called once per frame, because the list needs a moment to open. Returns false if it could not be filtered.
	bool update_list();
}
