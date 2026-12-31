#include "gameplay/traffic.h"

#include "settings/settings.h"

#include <algorithm>

namespace
{
	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	bool changed = false;
}

namespace traffic
{
	void initialize(const game_memory::addresses &source, const bool is_supported)
	{
		memory = &source;
		supported = is_supported;
		changed = false;
	}

	void shutdown()
	{
		update(settings::standard_traffic);
		supported = false;
	}

	bool is_supported()
	{
		return supported;
	}

	state current()
	{
		state result;
		result.available = supported && game_memory::read_traffic_limit(*memory, result.limit);
		return result;
	}

	void update(const int density)
	{
		const bool standard = density == settings::standard_traffic;
		if (!supported || (standard && !changed))
		{
			return;
		}
		float value = 0;
		float saved = 0;
		if (!game_memory::read_variable(memory->traffic_variable, value, saved))
		{
			// Do not try it again in every frame.
			supported = false;
			return;
		}
		const float wanted = standard ? saved : (std::min)(saved * density / settings::standard_traffic, game_memory::highest_traffic);
		if (value != wanted && !game_memory::write_traffic(*memory, wanted))
		{
			supported = false;
			return;
		}
		changed = !standard;
	}
}
