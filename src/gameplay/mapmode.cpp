#include "gameplay/mapmode.h"

namespace
{
	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	bool changed = false;
}

namespace map_mode
{
	void initialize(const game_memory::addresses &source, const bool is_supported)
	{
		memory = &source;
		supported = is_supported;
		changed = false;
	}

	void shutdown()
	{
		update(false);
		supported = false;
	}

	bool is_supported()
	{
		return supported;
	}

	void update(const bool overlay)
	{
		if (!supported || overlay == changed)
		{
			return;
		}
		if (game_memory::write_map_key(*memory, overlay))
		{
			changed = overlay;
		}
		else
		{
			// Do not try it again in every frame.
			supported = false;
		}
	}
}
