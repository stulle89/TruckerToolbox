#include "gameplay/roadevents.h"

#include <algorithm>
#include <cstring>

namespace
{
	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	bool changed = false;
	// The values of the game, and the ones that the plugin has written.
	game_memory::road_event_data original;
	game_memory::road_event_data written;
	settings::event_factors used;

	// The option of the game does not reduce the distance between two events any further.
	constexpr double highest_density = 3;

	// The names in the files of the game start with the kind of the event. Returns -1 for the events that are not changed:
	// the marks on the road, the weigh stations and unknown ones, for example of a mod.
	int find_kind(const char *const name)
	{
		using settings::road_event;
		static constexpr struct
		{
			const char *name;
			road_event kind;
		} kinds[] = {{"Accident", road_event::accident}, {"Roadwork", road_event::roadwork}, {"Police", road_event::police},
			{"Customs", road_event::police}, {"Traffic", road_event::barrier}, {"Tires", road_event::debris},
			{"Trash", road_event::debris}, {"City", road_event::city}, {"Helicopter", road_event::sky},
			{"Flyover", road_event::sky}, {"Birds", road_event::sky}};
		for (const auto &item : kinds)
		{
			if (std::strncmp(name, item.name, std::strlen(item.name)) == 0)
			{
				return static_cast<int>(item.kind);
			}
		}
		return -1;
	}

	void calculate(const settings::event_factors &factors)
	{
		written = original;
		double before[game_memory::road_event_sets]{};
		double after[game_memory::road_event_sets]{};
		for (int index = 0; index < original.count; ++index)
		{
			const game_memory::road_event &event = original.events[index];
			const int kind = find_kind(event.name);
			const double factor = kind < 0 ? 1 : static_cast<double>(factors[kind]) / settings::standard_event;
			before[event.set] += event.weight * event.share;
			after[event.set] += event.weight * event.share * factor;
			if (factor == 0)
			{
				// The game could still select an event without a weight if there is no other one for a road.
				written.events[index].first_minute = game_memory::never_minute;
				written.events[index].last_minute = game_memory::never_minute + 1;
			}
			else
			{
				written.events[index].weight = static_cast<float>(event.weight * factor);
			}
		}
		// The weights only distribute the events among the kinds. Their total number has to change as well, otherwise
		// others would replace the ones that are switched off.
		for (int set = 0; set < game_memory::road_event_sets; ++set)
		{
			if (before[set] > 0)
			{
				const double density = after[set] / before[set];
				written.probabilities[set] = static_cast<float>((std::min)(original.probabilities[set] * density, 1.0));
				written.distances[set] = static_cast<float>(original.distances[set]
					/ (std::min)((std::max)(density, 1.0), highest_density));
			}
		}
	}
}

namespace road_events
{
	void initialize(const game_memory::addresses &source, const bool is_supported)
	{
		memory = &source;
		supported = is_supported;
		changed = false;
	}

	void shutdown()
	{
		update(settings::event_factors());
		supported = false;
	}

	bool is_supported()
	{
		return supported;
	}

	void update(const settings::event_factors &factors)
	{
		const bool standard = factors == settings::event_factors();
		if (!supported || (standard && !changed) || !game_memory::are_road_events_loaded(*memory))
		{
			return;
		}
		// The game creates new events when a game is loaded.
		if (changed && !game_memory::has_road_events(*memory, written))
		{
			changed = false;
		}
		if ((changed && factors == used) || (!changed && (standard || !game_memory::read_road_events(*memory, original))))
		{
			return;
		}
		calculate(factors);
		game_memory::write_road_events(written);
		used = factors;
		changed = !standard;
	}
}
