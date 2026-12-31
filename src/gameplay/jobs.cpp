#include "gameplay/jobs.h"

#include <Windows.h>

#include <algorithm>
#include <memory>
#include <unordered_map>

namespace
{
	using namespace jobs;

	const game_memory::addresses *memory = nullptr;
	std::array<bool, kind_count> supported{};
	std::unique_ptr<catalog> places;
	// The objects are only valid while the same game is loaded.
	const std::uint8_t *loaded_economy = nullptr;
	const void *loaded_companies = nullptr;
	const void *loaded_trailer = nullptr;
	std::mt19937 random_numbers;

	criteria current_criteria;
	result current_result;
	int attempts = 0;

	// The search in the cargo market: the company, and the number that is tried next, in minutes from now.
	struct market_search
	{
		int start = -1;
		std::uint32_t next = 0;
		int batches = 0;
	};
	market_search search;
	// The game uses numbers between 3 and 30 hours itself. Jobs that can be started for up to a week give more choice.
	constexpr std::uint32_t first_number = 180;
	constexpr std::uint32_t last_number = 7 * 24 * 60;

	// What the list of the game has to show, only valid for the same game.
	struct list_filter
	{
		const std::uint8_t *economy = nullptr;
		const std::uint8_t *city = nullptr;
		std::string text;
	};
	bool list_supported = false;
	list_filter created_filter;

	// What the game needs to create the same job again.
	struct job_source
	{
		// The company or the bus stop.
		std::uint8_t *start = nullptr;
		const std::uint8_t *target = nullptr;
		const std::uint8_t *cargo = nullptr;
		// The stops of a line or a trip after its start.
		std::vector<std::uint8_t *> stops;
		// The definition of a job for a car.
		std::uint8_t *car_job = nullptr;
		game_memory::created_car_job car_offer;
	};
	job_source created_source;
	// The list was opened and is not filtered yet.
	bool list_opening = false;
	ULONGLONG list_time = 0;

	using object_index = std::unordered_map<const std::uint8_t *, int>;

	cargo_set read_cargo_set(const game_memory::object_list &list, const object_index &cargos)
	{
		cargo_set result((cargos.size() + 63) / 64);
		for (const std::uint8_t *const object : list)
		{
			const auto item = cargos.find(object);
			if (item != cargos.end())
			{
				result[item->second / 64] |= 1ull << item->second % 64;
			}
		}
		return result;
	}

	// The names consist of keys and texts.
	std::wstring read_name(const translate_function translate, const char *const text)
	{
		return text && *text ? translate(text) : std::wstring();
	}

	// Returns any without a name.
	int add_country(catalog &target, const std::uint8_t *const country, object_index &countries, const translate_function translate)
	{
		if (!country)
		{
			return any;
		}
		const auto known = countries.find(country);
		if (known != countries.end())
		{
			return known->second;
		}
		const std::wstring name = read_name(translate, game_memory::country_name(country));
		return countries[country] = name.empty() ? any : add_name(target.country_names, name);
	}

	catalog::target read_target(const std::uint8_t *const object, const std::uint64_t index, const std::size_t size,
		const object_index &places_index)
	{
		const game_memory::job_target target = game_memory::read_target(object, index, size);
		const auto place = places_index.find(target.object);
		return {place == places_index.end() ? catalog::no_place : static_cast<std::uint16_t>(place->second),
			static_cast<std::uint16_t>(target.distance)};
	}

	// The index in the list of the game is needed later, so nothing is left out.
	std::vector<catalog::target> read_company_targets(const std::uint8_t *const company, const object_index &companies)
	{
		std::vector<catalog::target> result;
		const std::uint64_t count = game_memory::count_targets(company);
		result.reserve(static_cast<std::size_t>(count));
		for (std::uint64_t index = 0; index < count; ++index)
		{
			result.push_back(read_target(company, index, game_memory::company_target_size, companies));
		}
		return result;
	}

	std::vector<catalog::stop_target> read_stop_targets(const std::uint8_t *const stop, const object_index &stops)
	{
		std::vector<catalog::stop_target> result;
		const std::uint64_t count = game_memory::count_targets(stop);
		result.reserve(static_cast<std::size_t>(count));
		for (std::uint64_t index = 0; index < count; ++index)
		{
			const game_memory::stop_road road = game_memory::read_stop_road(*memory, stop, index);
			catalog::stop_target target{};
			static_cast<catalog::target &>(target) = read_target(stop, index, game_memory::stop_target_size, stops);
			target.total_distance = road.distance;
			target.ferry_part = road.minutes > 0 ? 100 * road.ferry_minutes / road.minutes : 0;
			target.minutes = road.minutes;
			target.ferry_minutes = road.ferry_minutes;
			result.push_back(target);
		}
		return result;
	}

	void read_cargos(catalog &target, const std::uint8_t *const economy, const std::vector<const std::uint8_t *> &brands,
		object_index &cargos, const translate_function translate)
	{
		const std::uint8_t *const trailer = supported[static_cast<int>(kind::market)] ? game_memory::own_trailer(economy) : nullptr;
		target.has_trailer = trailer != nullptr;
		loaded_trailer = trailer;
		for (const std::uint8_t *const brand : brands)
		{
			for (const game_memory::object_list &list : {game_memory::outgoing_cargos(brand), game_memory::accepted_cargos(brand)})
			{
				for (const std::uint8_t *const object : list)
				{
					if (!object || !cargos.emplace(object, static_cast<int>(target.cargos.size())).second)
					{
						continue;
					}
					catalog::cargo_limit limit{};
					game_memory::read_cargo_limits(object, limit.shortest, limit.longest);
					const auto known = std::find_if(target.limits.begin(), target.limits.end(), [&](const catalog::cargo_limit &other)
					{
						return other.shortest == limit.shortest && other.longest == limit.longest;
					});
					// Each limit is one bit.
					constexpr std::size_t most_limits = 32;
					int number = static_cast<int>(known - target.limits.begin());
					bool allowed = game_memory::is_cargo_allowed(*memory, economy, object);
					if (known == target.limits.end())
					{
						if (target.limits.size() < most_limits)
						{
							target.limits.push_back(limit);
						}
						else
						{
							number = 0;
							allowed = false;
						}
					}
					const std::wstring name = read_name(translate, game_memory::cargo_name(object));
					target.cargos.push_back({add_name(target.cargo_names, name), number, allowed && !name.empty(),
						trailer && game_memory::fits_trailer(object, trailer), object});
				}
			}
		}
	}

	// Adds the jobs for cars, with their number to the companies where they start and end.
	void read_car_jobs(catalog &target, const std::uint8_t *const economy, const object_index &items,
		const translate_function translate)
	{
		const std::uint8_t *const list = game_memory::car_job_list(*memory);
		const std::uint8_t *const generator = game_memory::car_job_generator(economy);
		if (!list || !generator)
		{
			return;
		}
		const float rating = game_memory::courier_rating(*memory, economy);
		const game_memory::object_list own_types = game_memory::own_car_types(*memory, economy);
		target.has_car = own_types.count > 0;
		std::vector<game_memory::car_job_data> definitions;
		for (std::uint8_t *const object : game_memory::read_list(list))
		{
			const game_memory::car_job_data job = object ? game_memory::read_car_job(economy, object) : game_memory::car_job_data();
			if (!object || job.longest == 0 || job.rating > rating || !game_memory::has_company_car(generator, job.vehicles))
			{
				continue;
			}
			const auto add = [&](const std::uint8_t *const cargo, const char *const text)
			{
				const std::wstring name = read_name(translate, text);
				if (!name.empty())
				{
					// The dispatch market only contains cargo.
					target.car_jobs.push_back({add_name(target.car_job_names, name), job.shortest, job.longest,
						cargo && game_memory::have_common_type(job.vehicles, own_types), object, cargo});
					definitions.push_back(job);
				}
			};
			if (job.cargos.count == 0)
			{
				add(nullptr, job.name);
			}
			for (const std::uint8_t *const cargo : job.cargos)
			{
				if (cargo)
				{
					add(cargo, game_memory::cargo_name(cargo));
				}
			}
		}
		const std::size_t words = (target.car_jobs.size() + 63) / 64;
		const auto mark = [&](const game_memory::object_list &places_of_job, cargo_set catalog::company::*const set, const std::size_t number)
		{
			for (const std::uint8_t *const item : places_of_job)
			{
				const auto place = items.find(item);
				if (place != items.end())
				{
					cargo_set &jobs = target.companies[place->second].*set;
					jobs.resize(words);
					jobs[number / 64] |= 1ull << number % 64;
				}
			}
		};
		for (std::size_t number = 0; number < definitions.size(); ++number)
		{
			mark(definitions[number].starts, &catalog::company::car_starts, number);
			mark(definitions[number].targets, &catalog::company::car_targets, number);
		}
	}

	void read_companies(catalog &target, const std::uint8_t *const economy, object_index &countries,
		const translate_function translate)
	{
		const game_memory::object_list companies = game_memory::job_companies(economy);
		std::vector<game_memory::job_company> values;
		std::vector<const std::uint8_t *> brands;
		std::vector<const std::uint8_t *> objects;
		object_index brand_index;
		object_index city_index;
		// Targets are stored as 16 bits.
		constexpr std::size_t most_companies = 0xFFFF;
		object_index company_index;
		object_index items;
		target.companies.push_back({0, any, any, false, false, false, 0, 0, {}, nullptr});
		for (std::uint8_t *const company : companies)
		{
			const game_memory::job_company value = company && target.companies.size() < most_companies
				? game_memory::read_job_company(*memory, company) : game_memory::job_company();
			if (!value.available || !value.city)
			{
				continue;
			}
			const auto brand = brand_index.emplace(value.brand, static_cast<int>(brands.size()));
			if (brand.second)
			{
				brands.push_back(value.brand);
			}
			const auto city = city_index.emplace(value.city, 0);
			if (city.second)
			{
				city.first->second = add_name(target.city_names, read_name(translate, game_memory::city_name(value.city)));
			}
			company_index.emplace(company, static_cast<int>(target.companies.size()));
			target.companies.push_back({brand.first->second, city.first->second,
				add_country(target, value.country, countries, translate), value.visible && value.jobs > 0,
				value.visible && value.market_jobs > 0, value.position.available, value.position.x, value.position.y, {}, company,
				value.visible});
			if (!value.closed)
			{
				items.emplace(game_memory::company_item(company), static_cast<int>(target.companies.size()) - 1);
			}
		}
		object_index cargos;
		read_cargos(target, economy, brands, cargos, translate);
		for (const std::uint8_t *const brand : brands)
		{
			target.brands.push_back({add_name(target.brand_names, read_name(translate, game_memory::brand_name(brand))),
				read_cargo_set(game_memory::outgoing_cargos(brand), cargos),
				read_cargo_set(game_memory::accepted_cargos(brand), cargos)});
		}
		// The place holder has no cargo.
		target.companies[0].brand = static_cast<int>(target.brands.size());
		target.brands.push_back({any, cargo_set((cargos.size() + 63) / 64), cargo_set((cargos.size() + 63) / 64)});
		if (is_supported(kind::car_quick))
		{
			read_car_jobs(target, economy, items, translate);
		}
		for (catalog::company &company : target.companies)
		{
			if (company.has_freight || company.has_market || (company.has_cars && !company.car_starts.empty()))
			{
				company.targets = read_company_targets(company.object, company_index);
			}
		}
		target.longest_distance = game_memory::longest_job_distance(*memory, economy);
	}

	void read_stops(catalog &target, const std::uint8_t *const economy, object_index &countries,
		const translate_function translate)
	{
		game_memory::bus_limits limits;
		if (!game_memory::read_bus_limits(*memory, economy, limits))
		{
			return;
		}
		target.most_stops = (std::min)(limits.stops, game_memory::max_line_stops);
		target.direction = limits.direction;
		target.shortest_trip = limits.shortest_trip;
		target.longest_trip = limits.longest_trip;
		target.longest_famous_trip = limits.longest_famous_trip;
		target.line_ferry = limits.line_ferry;
		target.trip_ferry = limits.trip_ferry;
		object_index stop_index;
		object_index city_index;
		target.stops.push_back({add_name(target.stop_names, L""), any, any, false, false, false, false, false, 0, 0, {}, nullptr});
		constexpr std::size_t most_stops = 0xFFFF;
		for (std::uint8_t *const stop : game_memory::job_stops(economy))
		{
			const game_memory::job_stop value = stop && target.stops.size() < most_stops ? game_memory::read_job_stop(stop)
				: game_memory::job_stop();
			const std::wstring name = value.available ? read_name(translate, value.name) : std::wstring();
			if (name.empty())
			{
				continue;
			}
			const int city = value.city ? city_index.emplace(value.city, static_cast<int>(city_index.size())).first->second : any;
			// The game only shows the jobs of regular stops.
			const bool start = value.visible && value.type == game_memory::stop_type::regular;
			stop_index.emplace(stop, static_cast<int>(target.stops.size()));
			target.stops.push_back({add_name(target.stop_names, name), city, add_country(target, value.country, countries, translate),
				value.type == game_memory::stop_type::tourist,
				value.famous, value.left_side, start && value.has_lines, start && value.has_trips, value.position.x, value.position.y,
				{}, stop});
		}
		for (catalog::stop &stop : target.stops)
		{
			if (stop.object)
			{
				stop.targets = read_stop_targets(stop.object, stop_index);
			}
		}
	}

	bool is_same_game()
	{
		// The example of a test has no objects.
		return places && (!memory || game_memory::protect_reading([]
		{
			const std::uint8_t *const economy = game_memory::find_economy(*memory);
			return economy == loaded_economy && (!economy || game_memory::job_companies(economy).items == loaded_companies);
		}));
	}

	bool is_same_trailer()
	{
		return game_memory::protect_reading([]
		{
			return game_memory::own_trailer(loaded_economy) == loaded_trailer;
		});
	}

	std::wstring company_text(const int index)
	{
		const catalog::company &company = places->companies[index];
		return places->city_names[company.city] + L" \u2013 " + places->brand_names[places->brands[company.brand].name];
	}

	std::string to_utf8(const std::wstring &text)
	{
		const int length = static_cast<int>(text.size());
		std::string result(WideCharToMultiByte(CP_UTF8, 0, text.c_str(), length, nullptr, 0, nullptr, nullptr), '\0');
		WideCharToMultiByte(CP_UTF8, 0, text.c_str(), length, &result[0], static_cast<int>(result.size()), nullptr, nullptr);
		return result;
	}

	const std::uint8_t *find_start_city(std::uint8_t *const start)
	{
		const std::uint8_t *city = nullptr;
		game_memory::protect_reading([&]
		{
			city = is_bus(current_criteria.type) ? game_memory::read_job_stop(start).city
				: game_memory::read_job_company(*memory, start).city;
			return true;
		});
		return city;
	}

	void finish(const job_source &source, const std::wstring &start, const std::wstring &target, const std::wstring &cargo,
		const std::vector<int> &stops, const std::uint32_t distance, const std::uint32_t due)
	{
		// The last one is the target.
		const int between = stops.empty() ? 0 : static_cast<int>(stops.size()) - 1;
		std::wstring names;
		for (int index = 0; index < between; ++index)
		{
			names += (names.empty() ? L"" : L", ") + places->stop_names[places->stops[stops[index]].name];
		}
		current_result = {status::created, current_criteria.type, start, target, cargo, between, names, distance, due,
			current_result.number + 1};
		created_filter = {loaded_economy, find_start_city(source.start), to_utf8(cargo.empty() ? target : cargo)};
		created_source = source;
	}

	// The game shortens the offer of a short distance to a few minutes. If it has expired or is about to, the game
	// creates the same job again.
	bool renew_job()
	{
		constexpr std::uint32_t shortest_time = 3;
		constexpr int most_attempts = 15;
		const kind type = current_result.type;
		std::uint32_t minute = 0;
		bool offered = false;
		std::uint64_t target_index = 0;
		if (!game_memory::protect_reading([&]
			{
				minute = game_memory::economy_minute(created_filter.economy);
				offered = type == kind::market || (is_car(type)
					? game_memory::is_car_job_offered(created_filter.economy, created_source.car_job, created_source.car_offer)
					: is_bus(type)
					? game_memory::is_bus_job_offered(created_source.start, current_result.due)
					: game_memory::is_job_offered(created_source.start, created_source.cargo, current_result.due));
				target_index = type == kind::freight ? game_memory::find_job_target(created_source.start, created_source.target) : 0;
				return true;
			}))
		{
			return false;
		}
		if (offered && current_result.due >= minute + shortest_time)
		{
			return true;
		}
		if (type == kind::market)
		{
			// Such a job belongs to its minute and cannot be created again. It is offered for at least three hours.
			return false;
		}
		if (is_car(type))
		{
			const bool renewed = game_memory::create_car_job(*memory, created_source.car_job, created_source.cargo, created_source.start,
				created_source.target, created_source.car_offer);
			current_result.due = renewed ? created_source.car_offer.due : current_result.due;
			return renewed;
		}
		game_memory::created_job job;
		bool created = false;
		for (int attempt = 0; attempt < most_attempts && !created; ++attempt)
		{
			created = is_bus(type)
				? game_memory::create_bus_job(*memory, created_source.start, created_source.stops.data(),
					static_cast<int>(created_source.stops.size()), type == kind::trip ? game_memory::stop_type::tourist
					: game_memory::stop_type::regular, job)
				: game_memory::create_job(*memory, created_source.start, created_source.cargo, target_index, job);
		}
		if (created)
		{
			current_result.due = job.due;
		}
		return created;
	}

	void fail()
	{
		current_result.state = status::not_found;
	}

	void try_freight_job()
	{
		// One attempt per frame. The game rejects some combinations.
		constexpr int most_attempts = 15;
		const match selected = find_job(*places, current_criteria, random_numbers);
		if (!selected.found || ++attempts > most_attempts)
		{
			fail();
			return;
		}
		const catalog::cargo &cargo = places->cargos[selected.cargo];
		game_memory::created_job job;
		if (game_memory::create_job(*memory, places->companies[selected.start].object, cargo.object, selected.target_index, job))
		{
			finish({places->companies[selected.start].object, places->companies[selected.target].object, cargo.object, {}},
				company_text(selected.start), company_text(selected.target),
				places->cargo_names[cargo.name], {}, job.distance, job.due);
		}
	}

	void try_bus_job()
	{
		constexpr int most_attempts = 15;
		const match selected = find_job(*places, current_criteria, random_numbers);
		if (!selected.found || ++attempts > most_attempts)
		{
			fail();
			return;
		}
		std::vector<std::uint8_t *> stops;
		for (const int stop : selected.stops)
		{
			stops.push_back(places->stops[stop].object);
		}
		const catalog::stop &start = places->stops[selected.start];
		game_memory::created_job job;
		if (game_memory::create_bus_job(*memory, start.object, stops.data(), static_cast<int>(stops.size()), current_criteria.type == kind::trip
			? game_memory::stop_type::tourist : game_memory::stop_type::regular, job))
		{
			finish({start.object, nullptr, nullptr, stops}, places->stop_names[start.name], places->stop_names[places->stops[selected.target].name], L"",
				selected.stops, job.distance, job.due);
		}
	}

	void try_car_job()
	{
		constexpr int most_attempts = 15;
		const match selected = find_job(*places, current_criteria, random_numbers);
		if (!selected.found || ++attempts > most_attempts)
		{
			fail();
			return;
		}
		const catalog::car_job &job = places->car_jobs[selected.cargo];
		std::uint8_t *const start = places->companies[selected.start].object;
		const std::uint8_t *const target = places->companies[selected.target].object;
		game_memory::created_car_job offer;
		if (game_memory::create_car_job(*memory, job.object, job.cargo, start, target, offer))
		{
			finish({start, target, job.cargo, {}, job.object, offer}, company_text(selected.start), company_text(selected.target),
				places->car_job_names[job.name], {}, offer.distance, offer.due);
		}
	}

	int find_object(const std::uint8_t *const object, const std::vector<catalog::company> &companies)
	{
		const auto found = std::find_if(companies.begin(), companies.end(),
			[object](const catalog::company &company) { return company.object == object; });
		return !object || found == companies.end() ? any : static_cast<int>(found - companies.begin());
	}

	bool use_market_job(const game_memory::market_job &job)
	{
		const int target = find_object(job.target, places->companies);
		const auto cargo = std::find_if(places->cargos.begin(), places->cargos.end(),
			[&job](const catalog::cargo &item) { return item.object == job.cargo; });
		if (target == any || cargo == places->cargos.end() || !matches_market_job(*places, current_criteria, search.start, target,
				static_cast<int>(cargo - places->cargos.begin()), job.distance)
			|| !game_memory::use_market_number(*memory, places->companies[search.start].object, job))
		{
			return false;
		}
		finish({places->companies[search.start].object, job.target, job.cargo, {}}, company_text(search.start), company_text(target),
			places->cargo_names[cargo->name], {}, job.distance, job.number);
		return true;
	}

	void continue_market_search()
	{
		if (!is_same_trailer())
		{
			fail();
			return;
		}
		// The game waits in the meantime.
		constexpr double longest_time = 0.005;
		constexpr int company_batches = 50;
		constexpr int most_batches = 6000;
		LARGE_INTEGER frequency{};
		LARGE_INTEGER begin{};
		QueryPerformanceFrequency(&frequency);
		QueryPerformanceCounter(&begin);
		if (search.start < 0 || search.batches % company_batches == 0)
		{
			const match selected = find_job(*places, current_criteria, random_numbers);
			if (!selected.found || search.batches >= most_batches)
			{
				fail();
				return;
			}
			search.start = selected.start;
		}
		std::uint8_t *const company = places->companies[search.start].object;
		std::uint32_t minute = 0;
		if (!game_memory::protect_reading([&minute]
			{
				minute = game_memory::economy_minute(loaded_economy);
				return true;
			}))
		{
			fail();
			return;
		}
		std::vector<game_memory::market_job> found;
		bool last = false;
		while (!last)
		{
			LARGE_INTEGER now{};
			QueryPerformanceCounter(&now);
			++search.batches;
			last = search.batches % company_batches == 0
				|| static_cast<double>(now.QuadPart - begin.QuadPart) / frequency.QuadPart > longest_time;
			game_memory::market_job tried[game_memory::market_batch];
			const int count =
				game_memory::try_market_numbers(*memory, company, minute + first_number + search.next, last, tried);
			search.next = (search.next + game_memory::market_batch) % (last_number - first_number);
			if (count < 0)
			{
				fail();
				return;
			}
			found.insert(found.end(), tried, tried + count);
		}
		// The company has its own jobs again now.
		for (const game_memory::market_job &job : found)
		{
			if (use_market_job(job))
			{
				return;
			}
		}
	}
}

namespace jobs
{
	void initialize(const game_memory::addresses &source, const bool freight_supported, const bool market_supported,
		const bool bus_supported, const bool car_supported, const bool job_list_supported)
	{
		memory = &source;
		supported = {freight_supported, market_supported, bus_supported, bus_supported, car_supported, car_supported};
		random_numbers.seed(static_cast<unsigned int>(GetTickCount64()));
		current_result = result();
		list_supported = job_list_supported;
		created_filter = list_filter();
		created_source = job_source();
		list_opening = false;
	}

	void shutdown()
	{
		unload();
		supported.fill(false);
		list_supported = false;
		list_opening = false;
		memory = nullptr;
	}

	bool is_supported(const kind type)
	{
		return supported[static_cast<int>(type)];
	}

	void load(const translate_function translate)
	{
		unload();
		if (!memory || !is_supported(kind::freight))
		{
			return;
		}
		auto result = std::make_unique<catalog>();
		const bool read = game_memory::protect_reading([&]
		{
			const std::uint8_t *const economy = game_memory::find_economy(*memory);
			if (!economy)
			{
				return false;
			}
			loaded_economy = economy;
			loaded_companies = game_memory::job_companies(economy).items;
			object_index countries;
			read_companies(*result, economy, countries, translate);
			if (is_supported(kind::line))
			{
				read_stops(*result, economy, countries, translate);
			}
			return true;
		});
		if (read)
		{
			places = std::move(result);
		}
	}

	void unload()
	{
		places.reset();
		loaded_economy = nullptr;
		loaded_companies = nullptr;
		loaded_trailer = nullptr;
		stop();
	}

	const catalog *loaded()
	{
		return places.get();
	}

	void use(const catalog &example)
	{
		places = std::make_unique<catalog>(example);
	}

	void start(const criteria &wanted)
	{
		if (!places || !is_supported(wanted.type))
		{
			return;
		}
		current_criteria = wanted;
		current_result.state = status::searching;
		current_result.type = wanted.type;
		attempts = 0;
		search = market_search();
	}

	void stop()
	{
		if (current_result.state == status::searching)
		{
			current_result.state = status::idle;
		}
	}

	const result &current()
	{
		return current_result;
	}

	void update()
	{
		if (!places)
		{
			return;
		}
		if (!is_same_game())
		{
			// Another game was loaded.
			unload();
			return;
		}
		if (current_result.state != status::searching)
		{
			return;
		}
		switch (current_criteria.type)
		{
		case kind::freight:
			try_freight_job();
			break;
		case kind::market:
			continue_market_search();
			break;
		case kind::car_quick:
		case kind::dispatch:
			try_car_job();
			break;
		default:
			try_bus_job();
			break;
		}
	}

	bool can_show_list()
	{
		return list_supported && current_result.number > 0 && created_filter.economy
			&& created_filter.economy == game_memory::find_economy(*memory)
			// The other jobs are created again if they have expired.
			&& (current_result.type != kind::market || current_result.due > game_memory::economy_minute(created_filter.economy));
	}

	bool show_list()
	{
		// The jobs of the freight market are also quick jobs. The other lists require an own vehicle.
		static const std::initializer_list<const char *> screens[kind_count] = {{"jobs.company", "jobs.quick"}, {"jobs.cargo.market"},
			{"jobs.bus.company", "jobs.bus"}, {"jobs.bus.tourist.company"}, {"jobs.car_quick"}, {"jobs.car_dispatch"}};
		if (!can_show_list() || !renew_job() || !game_memory::open_job_list(*memory, screens[static_cast<int>(current_result.type)]))
		{
			return false;
		}
		list_opening = true;
		list_time = GetTickCount64();
		return true;
	}

	bool update_list()
	{
		if (memory && created_filter.economy && created_filter.economy != game_memory::find_economy(*memory))
		{
			// Another game is loaded.
			created_filter = list_filter();
		}
		if (!list_opening)
		{
			return true;
		}
		constexpr ULONGLONG longest_time = 5000;
		const bool expired = GetTickCount64() - list_time > longest_time;
		const bool same_game = can_show_list();
		const bool filtered = same_game && !expired
			&& game_memory::filter_job_list(*memory, created_filter.city, created_filter.text.c_str());
		list_opening = same_game && !expired && !filtered;
		return filtered || list_opening;
	}
}
