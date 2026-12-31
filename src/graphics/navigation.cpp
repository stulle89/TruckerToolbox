#include "graphics/navigation.h"

#include <cmath>
#include <cstddef>
#include <cstring>

namespace
{
	using game_memory::map_section;

	struct replacement
	{
		// The beginning of the name of the vehicle, or null for all vehicles.
		const char *vehicle;
		map_section original;
		map_section improved;
	};

	// The sections in the files of the game, in the order left, right, bottom, top. The first
	// match counts. The better ones show the road ahead larger.
	constexpr replacement replacements[] = {
		{"renault.", {0.125f, 0.875f, 0.35388f, 0.6811f}, {0.125f, 0.875f, 0.42f, 0.71f}},
		{nullptr, {0.125f, 0.875f, 0.35388f, 0.6811f}, {0.125f, 0.875f, 0.46f, 0.7f}},
		{nullptr, {0.125f, 0.875f, 0.3767f, 0.6232f}, {0.125f, 0.875f, 0.46f, 0.7f}},
		{nullptr, {0.125f, 0.875f, 0.288f, 0.712f}, {0.225f, 0.775f, 0.46f, 0.7f}},
		{nullptr, {0.125f, 0.875f, 0.289f, 0.7109f}, {0.225f, 0.775f, 0.46f, 0.7f}},
		{nullptr, {0.125f, 0.875f, 0.2583f, 0.7417f}, {0.225f, 0.775f, 0.46f, 0.7f}},
		{nullptr, {0.125f, 0.875f, 0.2883f, 0.7717f}, {0.225f, 0.775f, 0.46f, 0.7f}},
		{nullptr, {0.025f, 0.775f, 0.334f, 0.665f}, {0.225f, 0.775f, 0.46f, 0.7f}},
		{nullptr, {0.09f, 0.91f, 0.2583f, 0.7417f}, {0.19f, 0.81f, 0.46f, 0.7f}},
		{nullptr, {0, 0.75f, 0.3066f, 0.6933f}, {0.19f, 0.81f, 0.46f, 0.7f}},
		{nullptr, {0.0625f, 0.9375f, 0.1556f, 0.8443f}, {0.2625f, 0.7375f, 0.46f, 0.7f}},
		{nullptr, {0.25f, 0.75f, 0.3805f, 0.6595f}, {0.25f, 0.75f, 0.46f, 0.7f}},
		{nullptr, {0.375f, 0.625f, 0.25f, 0.75f}, {0.375f, 0.625f, 0.4f, 0.7f}}};

	// Older trucks share one file, although their displays have different shapes.
	constexpr map_section shared_section = {0.25f, 0.75f, 0.25f, 0.75f};

	struct shared_replacement
	{
		const char *vehicle;
		// A part of the name of the interior, or null for all interiors.
		const char *interior;
		float bottom;
		float top;
	};

	// The first match counts, the last entry is for all other vehicles.
	constexpr shared_replacement shared_replacements[] = {
		{"daf.xf/", nullptr, 0.325f, 0.763f},
		{"daf.xf_euro6/", nullptr, 0.365f, 0.771f},
		{"iveco.hiway/", nullptr, 0.35f, 0.772f},
		{"iveco.stralis/", nullptr, 0.3f, 0.83f},
		{"man.tgx/", nullptr, 0.31f, 0.822f},
		{"man.tgx_euro6/", nullptr, 0.32f, 0.735f},
		{"mercedes.actros2014/", nullptr, 0.38f, 0.754f},
		{"renault.t/", "_uk.", 0.385f, 0.741f},
		{"renault.t/", "/exclusive_21_", 0.355f, 0.756f},
		{"renault.t/", "/exclusive_22_", 0.355f, 0.756f},
		{"renault.t/", "_19_", 0.37f, 0.749f},
		{"renault.t/", "_21_", 0.37f, 0.749f},
		{"renault.t/", nullptr, 0.325f, 0.755f},
		{"scania.r/", nullptr, 0.32f, 0.812f},
		{"scania.streamline/", nullptr, 0.32f, 0.812f},
		{"scania.r_2016/", nullptr, 0.35f, 0.75f},
		{"scania.s_2016/", nullptr, 0.35f, 0.75f},
		{"scania.s_2024e/", nullptr, 0.35f, 0.75f},
		{"volvo.fh16/", nullptr, 0.34f, 0.782f},
		{"volvo.fh16_2012/", nullptr, 0.365f, 0.8f},
		{"", nullptr, 0.32f, 0.815f}};

	// A device whose section was changed.
	struct changed_map
	{
		float *section;
		map_section original;
		map_section written;
	};

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	bool available = false;
	changed_map changed[game_memory::max_maps];
	std::size_t changed_count = 0;

	bool is_same(const map_section &first, const map_section &second)
	{
		return std::memcmp(&first, &second, sizeof(map_section)) == 0;
	}

	bool is_close(const map_section &first, const map_section &second)
	{
		constexpr float tolerance = 0.0002f;
		return std::fabs(first.left - second.left) < tolerance && std::fabs(first.right - second.right) < tolerance
			&& std::fabs(first.bottom - second.bottom) < tolerance && std::fabs(first.top - second.top) < tolerance;
	}

	bool starts_with(const char *const text, const char *const beginning)
	{
		return std::strncmp(text, beginning, std::strlen(beginning)) == 0;
	}

	// The interior looks like "daf.xf/interior/exclusive.sii". Returns the same section if there
	// is no better one.
	map_section improve(const map_section &section, const char *const interior)
	{
		for (const replacement &entry : replacements)
		{
			if (is_close(section, entry.original) && (!entry.vehicle || starts_with(interior, entry.vehicle)))
			{
				return entry.improved;
			}
		}
		if (is_close(section, shared_section))
		{
			for (const shared_replacement &entry : shared_replacements)
			{
				if (starts_with(interior, entry.vehicle) && (!entry.interior || std::strstr(interior, entry.interior)))
				{
					return {section.left, section.right, entry.bottom, entry.top};
				}
			}
		}
		// The files of a mod may already contain better sections.
		for (const shared_replacement &entry : shared_replacements)
		{
			if (is_close(section, {shared_section.left, shared_section.right, entry.bottom, entry.top}))
			{
				return section;
			}
		}
		// Devices of mods. Only sections around the center that also show the road behind the
		// vehicle are changed. The comparisons are false for values that are not a number.
		const float width = section.right - section.left;
		const float height = section.top - section.bottom;
		const float center = (section.left + section.right) / 2;
		if (!(section.left >= 0 && section.right <= 1 && section.bottom >= 0 && section.top <= 1 && width >= 0.1f
				&& height >= 0.27f && section.bottom <= 0.37f && std::fabs(center - 0.5f) <= 0.05f))
		{
			return section;
		}
		if (width >= 0.6f)
		{
			constexpr float factor = 0.55f / 0.75f;
			return {center - width / 2 * factor, center + width / 2 * factor, 0.46f, 0.7f};
		}
		return {section.left, section.right, width >= 0.4f ? 0.46f : 0.4f, 0.7f};
	}

	const changed_map *find_changed(const game_memory::map_view &map)
	{
		for (std::size_t index = 0; index < changed_count; ++index)
		{
			// Other values mean that the memory belongs to another device now.
			if (changed[index].section == map.section && is_same(changed[index].written, map.values))
			{
				return &changed[index];
			}
		}
		return nullptr;
	}
}

namespace navigation
{
	void initialize(const game_memory::addresses &source, const bool is_supported)
	{
		memory = &source;
		supported = is_supported;
		available = false;
		changed_count = 0;
	}

	void shutdown()
	{
		update(false);
		supported = false;
		available = false;
		changed_count = 0;
	}

	bool is_supported()
	{
		return supported;
	}

	bool is_available()
	{
		return available;
	}

	void update(const bool improved)
	{
		game_memory::map_view maps[game_memory::max_maps];
		const int count = supported ? game_memory::read_maps(*memory, maps) : -1;
		available = count >= 0;
		changed_map kept[game_memory::max_maps];
		std::size_t kept_count = 0;
		char interior[game_memory::max_text_length] = "";
		bool interior_known = false;
		for (int index = 0; index < count; ++index)
		{
			const game_memory::map_view &map = maps[index];
			const changed_map *const previous = find_changed(map);
			if (previous && improved)
			{
				kept[kept_count++] = *previous;
				continue;
			}
			map_section target = map.values;
			if (previous)
			{
				target = previous->original;
			}
			else if (improved)
			{
				if (!interior_known)
				{
					game_memory::read_interior_name(*memory, interior);
					interior_known = true;
				}
				target = improve(map.values, interior);
			}
			if (!is_same(target, map.values)
				&& game_memory::copy_floats(map.section, &target.left, sizeof(target) / sizeof(float)))
			{
				game_memory::redraw_window(map.window);
				if (improved)
				{
					kept[kept_count++] = {map.section, map.values, target};
				}
			}
		}
		std::memcpy(changed, kept, kept_count * sizeof(changed_map));
		changed_count = kept_count;
	}
}
