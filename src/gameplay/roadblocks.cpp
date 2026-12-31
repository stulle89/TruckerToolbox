#include "gameplay/roadblocks.h"

namespace
{
	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	bool changed = false;
}

namespace road_blocks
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

	void update(const bool open)
	{
		if (!supported || (!open && !changed))
		{
			return;
		}
		if (!game_memory::write_road_blocks(*memory, open))
		{
			// Do not try it again in every frame.
			supported = false;
			return;
		}
		changed = open;
	}
}
