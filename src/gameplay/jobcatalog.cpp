#include "gameplay/jobcatalog.h"

#include <Windows.h>

#include <algorithm>
#include <cmath>

namespace
{
	using namespace jobs;

	bool matches(const int selected, const int value)
	{
		return selected == any || selected == value;
	}

	int selection(const criteria &wanted, const field item)
	{
		return wanted.selected[static_cast<int>(item)];
	}

	bool is_in_range(const criteria &wanted, const std::uint32_t distance)
	{
		return wanted.distance == any || distance_ranges[wanted.distance].contains(distance);
	}

	// The cargo that matches the criteria, one set for each kind of limit for the distance.
	std::vector<cargo_set> select_cargo(const catalog &source, const criteria &wanted)
	{
		std::vector<cargo_set> result(source.limits.size(), cargo_set((source.cargos.size() + 63) / 64));
		for (std::size_t index = 0; index < source.cargos.size(); ++index)
		{
			const catalog::cargo &item = source.cargos[index];
			if (item.allowed && (wanted.type != kind::market || item.fits) && matches(selection(wanted, field::cargo), item.name))
			{
				result[item.limit][index / 64] |= 1ull << index % 64;
			}
		}
		return result;
	}

	bool allows(const catalog::cargo_limit &limit, const std::uint32_t distance)
	{
		return (limit.shortest <= 0 || distance >= limit.shortest) && (limit.longest <= 0 || distance <= limit.longest);
	}

	const std::vector<std::wstring> &names_for(const catalog &source, const kind type, const field item)
	{
		return item == field::start_country || item == field::target_country ? source.country_names
			: is_bus(type) ? source.stop_names
			: item == field::cargo ? is_car(type) ? source.car_job_names : source.cargo_names
			: item == field::start_city || item == field::target_city ? source.city_names : source.brand_names;
	}

	bool can_start(const catalog::company &company, const criteria &wanted)
	{
		return wanted.type == kind::market ? company.has_market : company.has_freight;
	}

	// Calls the function for each start and target between which there is matching cargo, with the limits of this cargo as
	// bits. The function returns false to go on with the next start.
	template <typename function_type>
	void for_each_route(const catalog &source, const criteria &wanted, const function_type &function)
	{
		const std::vector<cargo_set> cargos = select_cargo(source, wanted);
		const std::size_t words = (source.cargos.size() + 63) / 64;
		std::vector<std::uint32_t> limits(source.brands.size());
		for (std::size_t start = 0; start < source.companies.size(); ++start)
		{
			const catalog::company &company = source.companies[start];
			const catalog::brand &brand = source.brands[company.brand];
			if (!can_start(company, wanted) || !matches(selection(wanted, field::start_city), company.city)
				|| !matches(selection(wanted, field::start_country), company.country)
				|| !matches(selection(wanted, field::start_company), brand.name))
			{
				continue;
			}
			bool any_cargo = false;
			for (std::size_t other = 0; other < source.brands.size(); ++other)
			{
				limits[other] = 0;
				if (!matches(selection(wanted, field::target_company), source.brands[other].name))
				{
					continue;
				}
				for (std::size_t limit = 0; limit < cargos.size(); ++limit)
				{
					for (std::size_t word = 0; word < words; ++word)
					{
						if (brand.outgoing[word] & source.brands[other].accepted[word] & cargos[limit][word])
						{
							limits[other] |= 1u << limit;
							any_cargo = true;
							break;
						}
					}
				}
			}
			if (!any_cargo)
			{
				continue;
			}
			for (std::size_t index = 0; index < company.targets.size(); ++index)
			{
				const catalog::target &target = company.targets[index];
				if (target.distance > source.longest_distance)
				{
					break;
				}
				const catalog::company &other = source.companies[target.place];
				std::uint32_t available = limits[other.brand];
				if (!available || !matches(selection(wanted, field::target_city), other.city)
					|| !matches(selection(wanted, field::target_country), other.country) || !is_in_range(wanted, target.distance))
				{
					continue;
				}
				for (std::size_t limit = 0; limit < source.limits.size(); ++limit)
				{
					if (!allows(source.limits[limit], target.distance))
					{
						available &= ~(1u << limit);
					}
				}
				if (available && !function(static_cast<int>(start), static_cast<int>(index), available))
				{
					break;
				}
			}
		}
	}

	// The cargo for a route, as indices.
	std::vector<int> route_cargo(const catalog &source, const std::vector<cargo_set> &cargos, const int start,
		const int target_index, const std::uint32_t limits)
	{
		const catalog::company &company = source.companies[start];
		const cargo_set &outgoing = source.brands[company.brand].outgoing;
		const cargo_set &accepted =
			source.brands[source.companies[company.targets[target_index].place].brand].accepted;
		std::vector<int> result;
		for (std::size_t index = 0; index < source.cargos.size(); ++index)
		{
			const int limit = source.cargos[index].limit;
			if ((limits >> limit & 1) && (outgoing[index / 64] & accepted[index / 64] & cargos[limit][index / 64]) >> index % 64 & 1)
			{
				result.push_back(static_cast<int>(index));
			}
		}
		return result;
	}

	// Calls the function for each start and target between which there is a matching job for a car, with these jobs. The
	// function returns false to go on with the next start.
	template <typename function_type>
	void for_each_car_route(const catalog &source, const criteria &wanted, const function_type &function)
	{
		const std::size_t words = (source.car_jobs.size() + 63) / 64;
		std::uint32_t longest = 0;
		for (const catalog::car_job &job : source.car_jobs)
		{
			longest = (std::max)(longest, job.longest);
		}
		// The matching jobs for each distance.
		std::vector<cargo_set> selected(longest + 1, cargo_set(words));
		for (std::size_t index = 0; index < source.car_jobs.size(); ++index)
		{
			const catalog::car_job &job = source.car_jobs[index];
			if ((wanted.type == kind::dispatch && !job.own_car) || !matches(selection(wanted, field::cargo), job.name))
			{
				continue;
			}
			for (std::uint32_t distance = job.shortest; distance <= job.longest; ++distance)
			{
				if (is_in_range(wanted, distance))
				{
					selected[distance][index / 64] |= 1ull << index % 64;
				}
			}
		}
		cargo_set found(words);
		for (std::size_t start = 0; start < source.companies.size(); ++start)
		{
			const catalog::company &company = source.companies[start];
			if (!company.has_cars || company.car_starts.empty() || !matches(selection(wanted, field::start_city), company.city)
				|| !matches(selection(wanted, field::start_country), company.country)
				|| !matches(selection(wanted, field::start_company), source.brands[company.brand].name))
			{
				continue;
			}
			for (std::size_t index = 0; index < company.targets.size(); ++index)
			{
				const catalog::target &target = company.targets[index];
				if (target.distance > longest)
				{
					break;
				}
				const catalog::company &other = source.companies[target.place];
				if (other.car_targets.empty() || target.place == start || !matches(selection(wanted, field::target_city), other.city)
					|| !matches(selection(wanted, field::target_country), other.country)
					|| !matches(selection(wanted, field::target_company), source.brands[other.brand].name))
				{
					continue;
				}
				bool available = false;
				for (std::size_t word = 0; word < words; ++word)
				{
					found[word] = company.car_starts[word] & other.car_targets[word] & selected[target.distance][word];
					available = available || found[word];
				}
				if (available && !function(static_cast<int>(start), static_cast<int>(index), found))
				{
					break;
				}
			}
		}
	}

	// Calls the function for each start and target of the jobs for trucks or cars.
	template <typename function_type>
	void for_each_pair(const catalog &source, const criteria &wanted, const function_type &function)
	{
		if (is_car(wanted.type))
		{
			for_each_car_route(source, wanted, [&](const int start, const int target, const cargo_set &)
			{
				return function(start, target);
			});
		}
		else
		{
			for_each_route(source, wanted, [&](const int start, const int target, std::uint32_t)
			{
				return function(start, target);
			});
		}
	}

	match find_car_job(const catalog &source, const criteria &wanted, std::mt19937 &random)
	{
		match result;
		cargo_set jobs;
		std::uint64_t count = 0;
		// Every route has the same chance.
		for_each_car_route(source, wanted, [&](const int start, const int target, const cargo_set &found)
		{
			if (random() % ++count == 0)
			{
				result.start = start;
				result.target_index = target;
				jobs = found;
			}
			return true;
		});
		std::vector<int> possible;
		for (std::size_t index = 0; count > 0 && index < source.car_jobs.size(); ++index)
		{
			if (jobs[index / 64] >> index % 64 & 1)
			{
				possible.push_back(static_cast<int>(index));
			}
		}
		if (!possible.empty())
		{
			result.found = true;
			result.target = source.companies[result.start].targets[result.target_index].place;
			result.cargo = possible[random() % possible.size()];
		}
		return result;
	}

	// The rules of the game for a line without stops in between, and for a trip.
	bool is_connection(const catalog &source, const kind type, const catalog::stop &start,
		const catalog::stop_target &target)
	{
		const catalog::stop &end = source.stops[target.place];
		if (target.place == catalog::no_place)
		{
			return false;
		}
		if (type == kind::line)
		{
			return !end.tourist && end.left_side == start.left_side && target.ferry_part <= source.line_ferry;
		}
		const std::uint32_t longest = end.famous ? source.longest_famous_trip : source.longest_trip;
		return end.tourist && end.left_side == start.left_side && target.total_distance >= source.shortest_trip
			&& target.total_distance <= longest && target.ferry_part <= source.trip_ferry && (end.city == any || end.city != start.city);
	}

	template <typename function_type>
	void for_each_connection(const catalog &source, const criteria &wanted, const function_type &function)
	{
		for (std::size_t start = 0; start < source.stops.size(); ++start)
		{
			const catalog::stop &stop = source.stops[start];
			if (!(wanted.type == kind::line ? stop.has_lines : stop.has_trips)
				|| !matches(selection(wanted, field::start_city), stop.name)
				|| !matches(selection(wanted, field::start_country), stop.country))
			{
				continue;
			}
			for (std::size_t index = 0; index < stop.targets.size(); ++index)
			{
				const catalog::stop_target &target = stop.targets[index];
				if (matches(selection(wanted, field::target_city), source.stops[target.place].name)
					&& matches(selection(wanted, field::target_country), source.stops[target.place].country)
					&& is_in_range(wanted, target.distance) && is_connection(source, wanted.type, stop, target)
					&& (wanted.between.empty()
						|| !connect_selected(source, wanted.between, static_cast<int>(start), static_cast<int>(index)).empty())
					&& !function(static_cast<int>(start), static_cast<int>(index)))
				{
					break;
				}
			}
		}
	}

	// The cosine between the ways to the stop and from it.
	float direction(const catalog::stop &from, const catalog::stop &at, const catalog::stop &to)
	{
		const float first_x = at.x - from.x;
		const float first_y = at.y - from.y;
		const float second_x = to.x - at.x;
		const float second_y = to.y - at.y;
		const float length = std::hypot(first_x, first_y) * std::hypot(second_x, second_y);
		return length > 0 ? (first_x * second_x + first_y * second_y) / length : -1;
	}

	bool is_reachable(const catalog::stop &from, const int to)
	{
		return std::any_of(from.targets.begin(), from.targets.end(),
			[to](const catalog::target &target) { return target.place == to; });
	}

	// The rules of the game for a stop on the way: it is nearer than the end, and the direction does not change too much.
	bool is_on_way(const catalog &source, const int start, const int place, const int last)
	{
		const catalog::stop &first = source.stops[start];
		const catalog::stop &stop = source.stops[place];
		return place != catalog::no_place && !stop.tourist && stop.left_side == first.left_side && place != start && place != last
			&& direction(first, stop, source.stops[last]) >= source.direction;
	}

	// Whether the stop can follow after the previous two, which are the same at the start.
	bool can_follow(const catalog &source, const int start, const int previous, const int current, const int next, const int last)
	{
		const catalog::stop &stop = source.stops[next];
		return (current == start || (direction(source.stops[current], stop, source.stops[last]) >= source.direction
				&& direction(source.stops[previous], source.stops[current], stop) >= source.direction))
			&& is_reachable(source.stops[current], next);
	}

	bool contains(const std::vector<int> &list, const int value)
	{
		return std::find(list.begin(), list.end(), value) != list.end();
	}

	// The stops with the selected names on the way, sorted by their distance from the start.
	std::vector<int> find_selected(const catalog &source, const std::vector<int> &names, const int start, const int target_index)
	{
		const catalog::stop &first = source.stops[start];
		const int last = first.targets[target_index].place;
		std::vector<int> result;
		if (contains(names, first.name) || contains(names, source.stops[last].name))
		{
			return result;
		}
		for (int index = 0; index < target_index; ++index)
		{
			const int place = first.targets[index].place;
			if (contains(names, source.stops[place].name) && is_on_way(source, start, place, last))
			{
				result.push_back(place);
			}
		}
		return result;
	}

	// Connects the stops, which are sorted by their distance, until each of the names was reached. Returns an empty list if
	// this is not possible, otherwise the stops including the last one.
	std::vector<int> connect_stops(const catalog &source, const std::vector<int> &places, const std::size_t names, const int start,
		const int last)
	{
		std::vector<int> result;
		int previous = start;
		int current = start;
		for (const int place : places)
		{
			// Several stops can have the same name.
			const bool known = std::any_of(result.begin(), result.end(),
				[&](const int other) { return source.stops[other].name == source.stops[place].name; });
			if (!known && can_follow(source, start, previous, current, place, last))
			{
				previous = current;
				current = place;
				result.push_back(place);
			}
		}
		if (result.size() != names)
		{
			return {};
		}
		result.push_back(last);
		std::uint32_t minutes = 0;
		std::uint32_t ferry_minutes = 0;
		current = start;
		for (const int place : result)
		{
			const std::vector<catalog::stop_target> &targets = source.stops[current].targets;
			const auto road = std::find_if(targets.begin(), targets.end(),
				[place](const catalog::stop_target &target) { return target.place == place; });
			if (road == targets.end())
			{
				return {};
			}
			minutes += road->minutes;
			ferry_minutes += road->ferry_minutes;
			current = place;
		}
		// Several short ferries can take too much of the time.
		return 100 * ferry_minutes <= source.line_ferry * minutes ? result : std::vector<int>();
	}

	std::vector<int> connect_selected(const catalog &source, const std::vector<int> &names, const int start, const int target_index)
	{
		return connect_stops(source, find_selected(source, names, start, target_index), names.size(), start,
			source.stops[start].targets[target_index].place);
	}

	// Selects stops on the way, including the ones with the given names. Returns an empty list if there are none.
	std::vector<int> find_stops(const catalog &source, const std::vector<int> &names, const int start, const int target_index,
		const int count, std::mt19937 &random)
	{
		const catalog::stop &first = source.stops[start];
		const int last = first.targets[target_index].place;
		constexpr int attempts = 24;
		std::vector<int> candidates;
		for (int index = 0; index < target_index; ++index)
		{
			const int place = first.targets[index].place;
			if (is_on_way(source, start, place, last))
			{
				candidates.push_back(place);
			}
		}
		for (int attempt = 0; attempt < attempts && static_cast<int>(candidates.size()) >= count; ++attempt)
		{
			std::vector<int> result;
			int previous = start;
			int current = start;
			std::vector<int> missing = names;
			for (std::size_t index = 0; index < candidates.size() && static_cast<int>(result.size()) < count; ++index)
			{
				const auto name = std::find(missing.begin(), missing.end(), source.stops[candidates[index]].name);
				const bool selected = name != missing.end();
				// The selected stops always have a place left.
				const int needed = count - static_cast<int>(result.size() + missing.size());
				const int left = static_cast<int>(candidates.size() - index);
				if ((!selected && static_cast<int>(random() % left) >= 2 * needed)
					|| !can_follow(source, start, previous, current, candidates[index], last))
				{
					continue;
				}
				if (selected)
				{
					missing.erase(name);
				}
				previous = current;
				current = candidates[index];
				result.push_back(current);
			}
			if (static_cast<int>(result.size()) == count && missing.empty() && is_reachable(source.stops[current], last))
			{
				result.push_back(last);
				return result;
			}
		}
		return {};
	}

	// Marks the names of the stops that can be added to the selected ones.
	void find_between(const catalog &source, const criteria &wanted, std::vector<bool> &found)
	{
		for (const int name : wanted.between)
		{
			found[name] = true;
		}
		if (static_cast<int>(wanted.between.size()) >= between_limit(source))
		{
			return;
		}
		for_each_connection(source, wanted, [&](const int start, const int target)
		{
			const catalog::stop &first = source.stops[start];
			const int last = first.targets[target].place;
			const std::vector<int> selected = find_selected(source, wanted.between, start, target);
			std::size_t before = 0;
			for (int index = 0; index < target; ++index)
			{
				const int place = first.targets[index].place;
				if (before < selected.size() && selected[before] == place)
				{
					++before;
					continue;
				}
				const int name = source.stops[place].name;
				if (found[name] || name == first.name || name == source.stops[last].name || !is_on_way(source, start, place, last))
				{
					continue;
				}
				std::vector<int> places = selected;
				places.insert(places.begin() + before, place);
				found[name] = !connect_stops(source, places, wanted.between.size() + 1, start, last).empty();
			}
			return true;
		});
	}

	match find_bus_job(const catalog &source, const criteria &wanted, std::mt19937 &random)
	{
		struct route
		{
			int start;
			int target;
		};
		std::vector<route> routes;
		for_each_connection(source, wanted, [&](const int start, const int target)
		{
			routes.push_back({start, target});
			return true;
		});
		std::shuffle(routes.begin(), routes.end(), random);
		// Many short routes have no stops in between.
		constexpr std::size_t most_routes = 400;
		if (routes.size() > most_routes)
		{
			routes.resize(most_routes);
		}
		match result;
		for (const route &item : routes)
		{
			result.start = item.start;
			result.target_index = item.target;
			result.target = source.stops[item.start].targets[item.target].place;
			if (!wanted.between.empty())
			{
				const bool enough = wanted.stops <= static_cast<int>(wanted.between.size());
				result.stops = enough ? connect_selected(source, wanted.between, item.start, item.target)
					: find_stops(source, wanted.between, item.start, item.target, wanted.stops, random);
			}
			else if (wanted.type == kind::trip || wanted.stops <= 0)
			{
				result.stops = {result.target};
				// Some of the lines get stops in between if the user has not decided it.
				const int most = between_limit(source);
				if (wanted.type == kind::line && wanted.stops == any && most > 0)
				{
					const int count = static_cast<int>(random() % (most + 1));
					const std::vector<int> stops = count > 0 ? find_stops(source, {}, item.start, item.target, count, random)
						: std::vector<int>();
					result.stops = stops.empty() ? result.stops : stops;
				}
			}
			else
			{
				result.stops = find_stops(source, {}, item.start, item.target, wanted.stops, random);
			}
			if (!result.stops.empty())
			{
				result.found = true;
				break;
			}
		}
		return result;
	}
}

namespace jobs
{
	int add_name(std::vector<std::wstring> &names, const std::wstring &name)
	{
		const auto existing = std::find(names.begin(), names.end(), name);
		if (existing != names.end())
		{
			return static_cast<int>(existing - names.begin());
		}
		names.push_back(name);
		return static_cast<int>(names.size()) - 1;
	}

	std::wstring name_of(const catalog &source, const kind type, const field item, const int id)
	{
		const std::vector<std::wstring> &names = names_for(source, type, item);
		return id >= 0 && id < static_cast<int>(names.size()) ? names[id] : std::wstring();
	}

	int country_of(const catalog &source, const kind type, const int id)
	{
		int result = any;
		bool found = false;
		// Returns false if the countries are different.
		const auto add = [&](const int country)
		{
			const bool same = !found || country == result;
			result = same ? country : any;
			found = true;
			return same;
		};
		if (is_bus(type))
		{
			for (const catalog::stop &stop : source.stops)
			{
				if (stop.name == id && !add(stop.country))
				{
					break;
				}
			}
		}
		else
		{
			for (const catalog::company &company : source.companies)
			{
				if (company.city == id && !add(company.country))
				{
					break;
				}
			}
		}
		return result;
	}

	int between_limit(const catalog &source)
	{
		return (std::max)((std::min)(source.most_stops - 1, most_between), 0);
	}

	std::vector<entry> find_options(const catalog &source, const criteria &wanted, const field changed)
	{
		criteria others = wanted;
		others.selected[static_cast<int>(changed)] = any;
		const std::vector<std::wstring> &names = names_for(source, wanted.type, changed);
		std::vector<bool> found(names.size());
		const bool country = changed == field::start_country || changed == field::target_country;
		const auto add = [&found](const int id)
		{
			if (id != any)
			{
				found[id] = true;
			}
		};
		if (changed == field::between)
		{
			find_between(source, wanted, found);
		}
		else if (is_bus(wanted.type))
		{
			for_each_connection(source, others, [&](const int start, const int target)
			{
				const catalog::stop &first = source.stops[start];
				const catalog::stop &stop = is_start(changed) ? first : source.stops[first.targets[target].place];
				add(country ? stop.country : stop.name);
				return !is_start(changed);
			});
		}
		else if (changed == field::cargo && is_car(wanted.type))
		{
			cargo_set jobs((source.car_jobs.size() + 63) / 64);
			for_each_car_route(source, others, [&](int, int, const cargo_set &possible)
			{
				for (std::size_t word = 0; word < jobs.size(); ++word)
				{
					jobs[word] |= possible[word];
				}
				return true;
			});
			for (std::size_t index = 0; index < source.car_jobs.size(); ++index)
			{
				if (jobs[index / 64] >> index % 64 & 1)
				{
					found[source.car_jobs[index].name] = true;
				}
			}
		}
		else if (changed == field::cargo)
		{
			const std::vector<cargo_set> cargos = select_cargo(source, others);
			// Many targets belong to the same company, whose cargo is the same.
			std::vector<std::vector<std::uint32_t>> known(source.brands.size(), std::vector<std::uint32_t>(source.brands.size()));
			for_each_route(source, others, [&](const int start, const int target, const std::uint32_t limits)
			{
				const catalog::company &company = source.companies[start];
				std::uint32_t &done = known[company.brand][source.companies[company.targets[target].place].brand];
				if (limits & ~done)
				{
					done |= limits;
					for (const int cargo : route_cargo(source, cargos, start, target, limits))
					{
						found[source.cargos[cargo].name] = true;
					}
				}
				return true;
			});
		}
		else
		{
			for_each_pair(source, others, [&](const int start, const int target)
			{
				const catalog::company &first = source.companies[start];
				const catalog::company &company = is_start(changed) ? first : source.companies[first.targets[target].place];
				add(country ? company.country : changed == field::start_city || changed == field::target_city ? company.city
					: source.brands[company.brand].name);
				return !is_start(changed);
			});
		}
		std::vector<entry> result;
		for (std::size_t index = 0; index < names.size(); ++index)
		{
			if (found[index])
			{
				result.push_back({static_cast<int>(index), names[index]});
			}
		}
		std::sort(result.begin(), result.end(), [](const entry &first, const entry &second)
		{
			return CompareStringEx(LOCALE_NAME_USER_DEFAULT, LINGUISTIC_IGNORECASE | SORT_DIGITSASNUMBERS, first.name.c_str(), -1,
				second.name.c_str(), -1, nullptr, nullptr, 0) == CSTR_LESS_THAN;
		});
		return result;
	}

	bool has_positions(const catalog &source, const kind type)
	{
		return is_bus(type) || std::any_of(source.companies.begin(), source.companies.end(), [](const catalog::company &company)
		{
			return company.located;
		});
	}

	bool select_nearest(const catalog &source, criteria &wanted, const field changed, const float x, const float y)
	{
		criteria others = wanted;
		others.selected[static_cast<int>(changed)] = any;
		int nearest = any;
		float shortest = 0;
		const auto compare = [&](const int index, const float other_x, const float other_y)
		{
			const float distance = std::hypot(other_x - x, other_y - y);
			if (nearest == any || distance < shortest)
			{
				nearest = index;
				shortest = distance;
			}
		};
		if (is_bus(wanted.type))
		{
			for_each_connection(source, others, [&](const int start, const int target)
			{
				const int place = is_start(changed) ? start : source.stops[start].targets[target].place;
				compare(place, source.stops[place].x, source.stops[place].y);
				return !is_start(changed);
			});
			if (nearest != any)
			{
				wanted.selected[static_cast<int>(changed)] = source.stops[nearest].name;
			}
			return nearest != any;
		}
		std::vector<bool> cities(source.city_names.size());
		for_each_pair(source, others, [&](const int start, const int target)
		{
			const catalog::company &company = source.companies[is_start(changed) ? start : source.companies[start].targets[target].place];
			cities[company.city] = true;
			return !is_start(changed);
		});
		// A city is where its companies are, also those without a matching job.
		for (std::size_t index = 0; index < source.companies.size(); ++index)
		{
			const catalog::company &company = source.companies[index];
			if (company.located && company.city != any && cities[company.city])
			{
				compare(static_cast<int>(index), company.x, company.y);
			}
		}
		if (nearest != any)
		{
			wanted.selected[static_cast<int>(changed)] = source.companies[nearest].city;
		}
		return nearest != any;
	}

	std::array<bool, distance_ranges.size()> find_distances(const catalog &source, const criteria &wanted)
	{
		std::array<bool, distance_ranges.size()> result{};
		criteria others = wanted;
		others.distance = any;
		const auto add = [&result](const std::uint32_t distance)
		{
			for (std::size_t index = 0; index < distance_ranges.size(); ++index)
			{
				result[index] = result[index] || distance_ranges[index].contains(distance);
			}
			return std::find(result.begin(), result.end(), false) != result.end();
		};
		bool searching = true;
		if (is_bus(wanted.type))
		{
			for_each_connection(source, others, [&](const int start, const int target)
			{
				searching = searching && add(source.stops[start].targets[target].distance);
				return searching;
			});
		}
		else
		{
			for_each_pair(source, others, [&](const int start, const int target)
			{
				searching = searching && add(source.companies[start].targets[target].distance);
				return searching;
			});
		}
		return result;
	}

	match find_job(const catalog &source, const criteria &wanted, std::mt19937 &random)
	{
		if (is_bus(wanted.type))
		{
			return find_bus_job(source, wanted, random);
		}
		if (is_car(wanted.type))
		{
			return find_car_job(source, wanted, random);
		}
		match result;
		std::uint32_t result_limits = 0;
		std::uint64_t count = 0;
		// Every route has the same chance.
		for_each_route(source, wanted, [&](const int start, const int target, const std::uint32_t limits)
		{
			if (random() % ++count == 0)
			{
				result.start = start;
				result.target_index = target;
				result_limits = limits;
			}
			return true;
		});
		if (count == 0)
		{
			return result;
		}
		result.found = true;
		result.target = source.companies[result.start].targets[result.target_index].place;
		const std::vector<int> cargos =
			route_cargo(source, select_cargo(source, wanted), result.start, result.target_index, result_limits);
		result.cargo = cargos[random() % cargos.size()];
		return result;
	}

	bool matches_market_job(const catalog &source, const criteria &wanted, const int start, const int target, const int cargo,
		const std::uint32_t distance)
	{
		const catalog::company &from = source.companies[start];
		const catalog::company &to = source.companies[target];
		return matches(selection(wanted, field::start_city), from.city)
			&& matches(selection(wanted, field::start_country), from.country)
			&& matches(selection(wanted, field::target_country), to.country)
			&& matches(selection(wanted, field::start_company), source.brands[from.brand].name)
			&& matches(selection(wanted, field::target_city), to.city)
			&& matches(selection(wanted, field::target_company), source.brands[to.brand].name)
			&& matches(selection(wanted, field::cargo), source.cargos[cargo].name) && is_in_range(wanted, distance);
	}
}
