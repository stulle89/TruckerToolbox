#pragma once

#include "game/vehicleclass.h"

#include <array>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

// The companies, bus stops and cargo between which the game can create jobs, and the search for the ones that match the
// criteria of the user. Does not access the game.
namespace jobs
{
	enum class kind
	{
		// The quick jobs and the freight market of the game are the same jobs.
		freight,
		// The cargo market, for the player's own trailer.
		market,
		// A bus line and a trip of a bus to a sight and back.
		line,
		trip,
		// The quick jobs for cars, with a car of a company, and the dispatch market for the player's own car. The game shows
		// the jobs of the dispatch market as quick jobs as well.
		car_quick,
		dispatch
	};
	constexpr int kind_count = 6;

	constexpr vehicle_class vehicle_of(const kind type)
	{
		return type == kind::line || type == kind::trip ? vehicle_class::bus
			: type == kind::car_quick || type == kind::dispatch ? vehicle_class::car : vehicle_class::truck;
	}

	constexpr bool is_bus(const kind type)
	{
		return vehicle_of(type) == vehicle_class::bus;
	}

	constexpr bool is_car(const kind type)
	{
		return vehicle_of(type) == vehicle_class::car;
	}

	// What the user selects from a list. Buses only have a start and a target, and lines also stops in between.
	enum class field
	{
		start_city,
		start_company,
		target_city,
		target_company,
		cargo,
		between,
		start_country,
		target_country
	};
	constexpr int field_count = 8;

	constexpr bool is_start(const field item)
	{
		return item == field::start_city || item == field::start_company || item == field::start_country;
	}
	// The most stops between the start and the end of a line that the user can select.
	constexpr int most_between = 8;

	constexpr int any = -1;

	struct distance_range
	{
		// In kilometers. The shortest distance is not included, the longest one is.
		std::uint32_t shortest;
		std::uint32_t longest;

		constexpr bool contains(const std::uint32_t distance) const
		{
			return distance > shortest && distance <= longest;
		}
	};
	constexpr std::array<distance_range, 4> distance_ranges = {{{0, 250}, {250, 500}, {500, 1000}, {1000, 0xFFFF}}};

	struct criteria
	{
		kind type = kind::freight;
		// Indexed by field, or any. The one for the stops in between is not used, because there can be several of them.
		std::array<int, field_count> selected{any, any, any, any, any, any, any, any};
		// The names of the stops on the way of a line. Their order depends on the way.
		std::vector<int> between;
		// The index of the range, or any.
		int distance = any;
		// The stops of a line between its start and its end, or any.
		int stops = any;

		bool operator==(const criteria &other) const
		{
			return type == other.type && selected == other.selected && between == other.between && distance == other.distance
				&& stops == other.stops;
		}

		bool operator!=(const criteria &other) const
		{
			return !(*this == other);
		}
	};

	struct entry
	{
		int id;
		std::wstring name;
	};

	// A set of cargo, one bit for each.
	using cargo_set = std::vector<std::uint64_t>;

	struct catalog
	{
		struct brand
		{
			int name;
			cargo_set outgoing;
			cargo_set accepted;
		};

		struct cargo
		{
			int name;
			// The index in limits.
			int limit;
			// Whether the game creates jobs with it, and whether it fits into the player's own trailer.
			bool allowed;
			bool fits;
			const std::uint8_t *object;
		};

		// The shortest and the longest distance, or 0 without a limit. Only a few kinds of cargo have one.
		struct cargo_limit
		{
			float shortest;
			float longest;
		};

		// The first company and the first bus stop only take the place of those that do not exist.
		static constexpr std::uint16_t no_place = 0;

		struct target
		{
			std::uint16_t place;
			std::uint16_t distance;
		};

		// The way to another bus stop can contain a ferry.
		struct stop_target : target
		{
			// The distance with the ferry, and its part of the time in percent.
			std::uint32_t total_distance;
			std::uint32_t ferry_part;
			// The same in minutes.
			std::uint32_t minutes;
			std::uint32_t ferry_minutes;
		};

		struct company
		{
			int brand;
			int city;
			// Or any if it is not known.
			int country;
			// Jobs can start there.
			bool has_freight;
			bool has_market;
			// The position is known.
			bool located;
			float x;
			float y;
			std::vector<target> targets;
			std::uint8_t *object;
			// Jobs for cars can start there. The jobs that start and end there, see car_jobs. The sets can be empty.
			bool has_cars = false;
			cargo_set car_starts = {};
			cargo_set car_targets = {};
		};

		// A job for a car with one of its cargos, or without cargo.
		struct car_job
		{
			// The cargo or the name of the job.
			int name;
			// In kilometers, both are included.
			std::uint32_t shortest;
			std::uint32_t longest;
			// Possible with the player's own car.
			bool own_car;
			std::uint8_t *object;
			const std::uint8_t *cargo;
		};

		struct stop
		{
			int name;
			int city;
			int country;
			bool tourist;
			bool famous;
			bool left_side;
			// Lines and trips can start there.
			bool has_lines;
			bool has_trips;
			float x;
			float y;
			std::vector<stop_target> targets;
			std::uint8_t *object;
		};

		std::vector<std::wstring> city_names;
		// Empty if the countries are not known.
		std::vector<std::wstring> country_names;
		std::vector<std::wstring> brand_names;
		std::vector<std::wstring> cargo_names;
		std::vector<std::wstring> stop_names;
		std::vector<brand> brands;
		std::vector<cargo> cargos;
		std::vector<cargo_limit> limits;
		// In kilometers, for the skills of the player.
		float longest_distance = 0;
		// The player has an own trailer.
		bool has_trailer = false;
		std::vector<company> companies;

		std::vector<car_job> car_jobs;
		std::vector<std::wstring> car_job_names;
		// The player has an own car.
		bool has_car = false;

		std::vector<stop> stops;
		// The stops of a line after its start, and the cosine of the largest change of its direction.
		int most_stops = 0;
		float direction = 0;
		std::uint32_t shortest_trip = 0;
		std::uint32_t longest_trip = 0;
		std::uint32_t longest_famous_trip = 0;
		// The largest part of the time on ferries in percent.
		std::uint32_t line_ferry = 0;
		std::uint32_t trip_ferry = 0;
	};

	// Returns the number of the name, which is added if it is new.
	int add_name(std::vector<std::wstring> &names, const std::wstring &name);

	// How many stops on the way the user can select.
	int between_limit(const catalog &source);
	// What the user can select for one field without changing the other ones, sorted by name. For the stops in between,
	// these are the selected ones and those that can be added.
	std::vector<entry> find_options(const catalog &source, const criteria &wanted, field changed);
	// Whether there are jobs for each of the distances, with the other criteria.
	std::array<bool, distance_ranges.size()> find_distances(const catalog &source, const criteria &wanted);
	// Whether the positions are known where jobs can start.
	bool has_positions(const catalog &source, kind type);
	// Selects the city or bus stop that is closest to the position and possible with the other criteria. Returns false and
	// changes nothing if there is none.
	bool select_nearest(const catalog &source, criteria &wanted, field changed, float x, float y);
	std::wstring name_of(const catalog &source, kind type, field item, int id);
	// The country of a city or bus stop. Any if it is not known or if places in several countries have this name.
	int country_of(const catalog &source, kind type, int id);

	// A job that the game can create.
	struct match
	{
		bool found = false;
		// Indices in companies or stops.
		int start = 0;
		int target = 0;
		// The index of the target in the list of the start.
		int target_index = 0;
		// Not used for the cargo market, where the game selects it. The index in car_jobs for cars.
		int cargo = 0;
		// The stops of a line after its start, ending with the target.
		std::vector<int> stops;
	};

	// Selects one of the matching jobs randomly.
	match find_job(const catalog &source, const criteria &wanted, std::mt19937 &random);
	// Whether a job that the game has calculated for the cargo market matches.
	bool matches_market_job(const catalog &source, const criteria &wanted, int start, int target, int cargo, std::uint32_t distance);
}
