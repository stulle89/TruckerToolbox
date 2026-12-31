#include "graphics/mapcolors.h"

#include "graphics/daytimelights.h"
#include "graphics/maparrow.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace
{
	using game_memory::cabin_map;
	using game_memory::landscape_colors;
	using game_memory::map_arrow;
	using game_memory::map_arrow_material;
	using game_memory::map_background;
	using game_memory::map_line_colors;
	using game_memory::no_texture;
	using settings::map_element;

	// The blue of the left half in the picture. The game does not have it as a color.
	constexpr std::uint32_t vehicle_arrow_color = 0xFFFFAE12;

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	// The map that was changed last, with the colors that were written, or null.
	cabin_map known;
	map_line_colors original_lines;
	map_background original_background;
	map_colors::state shown;
	// The map that calls functions of the plugin, or null.
	std::uint8_t *hooked_map = nullptr;
	game_memory::map_table hooked_table;
	bool landscape_supported = false;
	// The areas of the landscape have other colors on this map.
	bool landscape_changed = false;
	landscape_colors original_landscape;
	landscape_colors used_landscape;
	// How often the game is currently in prepare_map.
	volatile long prepare_count = 0;
	bool arrow_supported = false;
	// The arrow of the last map with its original material.
	map_arrow known_arrow;
	// Never released, because the game may still draw with it when the plugin is unloaded.
	map_arrow_material *arrow_material = nullptr;
	// The material of the game from which the copy was made.
	std::uint8_t *arrow_original = nullptr;
	// The picture with the arrow in another color. It is no_texture as long as it does not exist.
	std::uint16_t arrow_texture = no_texture;
	settings::map_color arrow_color;
	bool arrow_copied = false;
	bool arrow_failed = false;

	// The elements for the kinds of areas are in the same order as the colors of the game.
	map_element area_element(const int index, const bool discovered)
	{
		return static_cast<map_element>(static_cast<int>(map_element::paved_area) + 2 * index + (discovered ? 0 : 1));
	}

	bool is_same(const map_line_colors &first, const map_line_colors &second)
	{
		return std::memcmp(&first, &second, sizeof(map_line_colors)) == 0;
	}

	bool is_same(const map_background &first, const map_background &second)
	{
		return std::memcmp(&first, &second, sizeof(map_background)) == 0;
	}

	// The game stores red in the lowest byte.
	int color_part(const std::uint32_t color, const int index)
	{
		return color >> (8 * index) & 0xFF;
	}

	int highest_part(const std::uint32_t color)
	{
		return (std::max)({color_part(color, 0), color_part(color, 1), color_part(color, 2)});
	}

	std::uint32_t apply(const std::uint32_t original, const settings::map_color &selected, const float level)
	{
		if (!selected.custom)
		{
			return original;
		}
		const daytime_lights::color color = daytime_lights::color_of(selected.hue, selected.saturation);
		// Keeps the opacity.
		std::uint32_t result = original & 0xFF000000;
		for (int index = 0; index < 3; ++index)
		{
			result |= static_cast<std::uint32_t>(color.parts[index] * selected.brightness / 100.0f * level * 255 + 0.5f)
				<< (8 * index);
		}
		return result;
	}

	map_line_colors apply(const settings::map_palette &selected)
	{
		map_line_colors result = original_lines;
		result.road = apply(original_lines.road, selected[map_element::road], 1);
		result.undiscovered_road = apply(original_lines.undiscovered_road, selected[map_element::undiscovered_road], 1);
		for (int index = 0; index < game_memory::map_area_count; ++index)
		{
			result.areas[index] = apply(original_lines.areas[index], selected[area_element(index, true)], 1);
			result.undiscovered_areas[index] = apply(original_lines.undiscovered_areas[index],
				selected[area_element(index, false)], 1);
		}
		// The parts of the route that are further away are darker than the current one.
		const int current = highest_part(original_lines.current_route);
		const auto apply_route = [&selected, current](std::uint32_t &color)
		{
			const int part = highest_part(color);
			color = apply(color, selected[map_element::route], part < current ? static_cast<float>(part) / current : 1);
		};
		apply_route(result.route);
		apply_route(result.current_route);
		apply_route(result.highlighted_route);
		apply_route(result.faded_route);
		result.arrow = apply(original_lines.arrow, selected[map_element::route_arrows], 1);
		return result;
	}

	bool is_same(const landscape_colors &first, const landscape_colors &second)
	{
		return std::memcmp(&first, &second, sizeof(landscape_colors)) == 0;
	}

	// The kinds of areas that only exist in ATS belong to the paved and green ones. All others are in the same order as the colors.
	int area_kind(const int kind)
	{
		constexpr int paved = 1;
		constexpr int green = 3;
		constexpr int bright_green = 5;
		return kind < game_memory::landscape_kind_count ? kind : kind == bright_green ? green : paved;
	}

	// The areas of the landscape use the colors of the roads and of the other areas of the same kind.
	landscape_colors apply_landscape(const settings::map_palette &selected)
	{
		landscape_colors result;
		result.count = original_landscape.count;
		for (int index = 0; index < static_cast<int>(result.count); ++index)
		{
			const int kind = area_kind(index);
			const map_element discovered = kind == 0 ? map_element::road : area_element(kind - 1, true);
			const map_element undiscovered = kind == 0 ? map_element::undiscovered_road : area_element(kind - 1, false);
			result.discovered[index] = apply(original_landscape.discovered[index], selected[discovered], 1);
			result.undiscovered[index] = apply(original_landscape.undiscovered[index], selected[undiscovered], 1);
		}
		return result;
	}

	// The game calls this only for the map in the cabin. All maps share the colors of the landscape, so they
	// are only changed until the function of the game returns.
	void prepare_map(void *const map)
	{
		InterlockedIncrement(&prepare_count);
		landscape_colors previous;
		const bool changed = landscape_changed && game_memory::exchange_landscape_colors(*memory, &used_landscape, previous);
		reinterpret_cast<game_memory::prepare_map_function>(memory->prepare_map)(map);
		if (changed)
		{
			landscape_colors ignored;
			game_memory::exchange_landscape_colors(*memory, &previous, ignored);
		}
		InterlockedDecrement(&prepare_count);
	}

	std::uint8_t *arrow_copy()
	{
		return arrow_material ? arrow_material->object : nullptr;
	}

	void remove_lost_users()
	{
		if (arrow_material)
		{
			game_memory::remove_lost_users(*arrow_material, arrow_original);
		}
	}

	// The game calls this when it removes the map in the cabin. When the game quits, the plugin is not called
	// anymore after that, so the arrow has to get its original material here.
	void *remove_map(void *const map, const std::uint32_t flags)
	{
		game_memory::restore_arrow_material(static_cast<std::uint8_t *>(map), arrow_copy(), arrow_original);
		if (map == hooked_map)
		{
			hooked_map = nullptr;
			landscape_changed = false;
		}
		void *const result = reinterpret_cast<game_memory::remove_map_function>(memory->remove_map)(map, flags);
		// The game may have removed the arrow already before the map.
		remove_lost_users();
		return result;
	}

	bool is_hooked(const std::uint8_t *const map)
	{
		return map == hooked_map && game_memory::has_map_table(map, hooked_table);
	}

	// The map gets everything back that belongs to the game.
	void release_map()
	{
		if (is_hooked(hooked_map))
		{
			game_memory::restore_arrow_material(hooked_map, arrow_copy(), arrow_original);
			game_memory::restore_map_table(hooked_map, hooked_table);
		}
		hooked_map = nullptr;
		landscape_changed = false;
	}

	bool hook_map(std::uint8_t *const map)
	{
		if (is_hooked(map))
		{
			return true;
		}
		release_map();
		if (!game_memory::replace_map_table(*memory, map, hooked_table, landscape_supported ? prepare_map : nullptr,
				arrow_supported ? remove_map : nullptr))
		{
			return false;
		}
		hooked_map = map;
		return true;
	}

	// Returns true if the map has to be drawn again.
	bool update_landscape(const cabin_map &map, const settings::map_palette &selected)
	{
		if (!landscape_supported)
		{
			return false;
		}
		const bool active = landscape_changed && is_hooked(map.map);
		if (!active)
		{
			landscape_changed = false;
			if (!game_memory::exchange_landscape_colors(*memory, nullptr, original_landscape))
			{
				return false;
			}
		}
		const landscape_colors colors = apply_landscape(selected);
		if (is_same(colors, original_landscape))
		{
			landscape_changed = false;
			return active;
		}
		const bool changed = !active || !is_same(colors, used_landscape);
		used_landscape = colors;
		landscape_changed = hook_map(map.map);
		return landscape_changed && changed;
	}

	// The game clears the picture with a linear color.
	map_background apply(const settings::map_color &selected)
	{
		if (!selected.custom)
		{
			return original_background;
		}
		map_background result;
		const daytime_lights::color color = daytime_lights::color_of(selected.hue, selected.saturation);
		for (int index = 0; index < 3; ++index)
		{
			const float part = color.parts[index] * selected.brightness / 100.0f;
			result.parts[index] = part <= 0.04045f ? part / 12.92f : std::pow((part + 0.055f) / 1.055f, 2.4f);
		}
		result.parts[3] = 1;
		return result;
	}

	// The original material is kept, because the map may still use the copy.
	void forget_arrow()
	{
		arrow_copied = false;
		arrow_failed = false;
	}

	// If the texture exists already, the game only replaces its picture and releases the previous one.
	bool draw_arrow(const settings::map_color &selected)
	{
		const std::vector<map_arrow_picture::pixel> picture = map_arrow_picture::draw(selected);
		game_memory::texture_pixels pixels;
		pixels.width = map_arrow_picture::size;
		pixels.height = map_arrow_picture::size;
		pixels.levels = 1;
		pixels.data[0] = picture.data();
		arrow_color = selected;
		return game_memory::create_texture(*memory, "/truckertoolbox/player.tobj", pixels, arrow_texture);
	}

	bool copy_arrow()
	{
		if (!arrow_material)
		{
			arrow_material = static_cast<map_arrow_material *>(
				HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(map_arrow_material)));
		}
		if (!arrow_material)
		{
			return false;
		}
		// The copy starts with all users again.
		remove_lost_users();
		arrow_original = known_arrow.material;
		return game_memory::copy_arrow_material(known_arrow.material, arrow_texture, *arrow_material);
	}

	// Returns false if the original material has to be used. Sets changed if the map has to prepare
	// the arrow again.
	bool prepare_arrow(const settings::map_color &selected, bool &changed)
	{
		if (!selected.custom || !shown.vehicle_arrow_available)
		{
			return false;
		}
		const bool drawn = arrow_texture != no_texture && arrow_color == selected;
		bool ready = drawn || draw_arrow(selected);
		if (ready && !arrow_copied)
		{
			ready = copy_arrow();
			changed = true;
		}
		else if (ready && !drawn)
		{
			ready = game_memory::refresh_arrow_material(*memory, *arrow_material);
			changed = true;
		}
		arrow_copied = ready;
		arrow_failed = !ready;
		shown.vehicle_arrow_available = ready;
		return ready;
	}

	// Returns true if the map uses the copy.
	bool update_arrow(const cabin_map &map, const settings::map_color &selected)
	{
		map_arrow found;
		if (!arrow_supported || !game_memory::read_map_arrow(map, arrow_copy(), known_arrow.material, found))
		{
			forget_arrow();
			return false;
		}
		if (found.arrow != known_arrow.arrow || found.material != known_arrow.material
			|| found.texture != known_arrow.texture)
		{
			forget_arrow();
		}
		known_arrow = found;
		shown.vehicle_arrow_available = found.plain && !arrow_failed;
		bool changed = false;
		bool copy_needed = prepare_arrow(selected, changed);
		if (copy_needed && !hook_map(map.map))
		{
			copy_needed = false;
			shown.vehicle_arrow_available = false;
		}
		if (changed || copy_needed != found.copied)
		{
			game_memory::write_arrow_material(found, copy_needed ? arrow_copy() : found.material);
		}
		return copy_needed;
	}

	settings::map_color describe(const std::uint32_t color)
	{
		const int highest = highest_part(color);
		const int lowest = (std::min)({color_part(color, 0), color_part(color, 1), color_part(color, 2)});
		settings::map_color result;
		result.brightness = (highest * settings::highest_map_brightness + 127) / 255;
		if (highest == lowest)
		{
			return result;
		}
		const float range = static_cast<float>(highest - lowest);
		const int first = highest == color_part(color, 0) ? 0 : highest == color_part(color, 1) ? 1 : 2;
		const float hue = 120 * first
			+ 60 * (color_part(color, (first + 1) % 3) - color_part(color, (first + 2) % 3)) / range;
		result.hue = (static_cast<int>(std::lround(hue)) + 360) % 360;
		result.saturation = static_cast<int>(range / highest * settings::highest_saturation + 0.5f);
		return result;
	}

	std::uint32_t screen_color(const map_background &background)
	{
		// Without a color of its own, the map shows the dark background of the display.
		std::uint32_t result = 0;
		for (int index = 0; background.parts[3] > 0 && index < 3; ++index)
		{
			const float part = background.parts[index];
			const float screen = part <= 0.0031308f ? part * 12.92f : 1.055f * std::pow(part, 1 / 2.4f) - 0.055f;
			result |= static_cast<std::uint32_t>(screen * 255 + 0.5f) << (8 * index);
		}
		return result;
	}

	bool is_valid(const map_background &background)
	{
		return std::all_of(background.parts, background.parts + 4, [](const float part)
		{
			// Also false if the value is not a number.
			return part >= 0 && part <= 1;
		});
	}

	bool is_equal(const settings::map_color &first, const settings::map_color &second)
	{
		return first.hue == second.hue && first.saturation == second.saturation && first.brightness == second.brightness;
	}
}

namespace map_colors
{
	bool operator==(const state &first, const state &second)
	{
		return first.available == second.available && first.vehicle_loaded == second.vehicle_loaded
			&& first.vehicle_arrow_available == second.vehicle_arrow_available
			&& std::equal(first.original.colors, first.original.colors + settings::map_element_count,
				second.original.colors, is_equal);
	}

	void initialize(const game_memory::addresses &source, const bool is_supported,
		const bool is_landscape_supported, const bool is_arrow_supported)
	{
		memory = &source;
		supported = is_supported;
		landscape_supported = is_supported && is_landscape_supported;
		hooked_map = nullptr;
		landscape_changed = false;
		arrow_supported = is_supported && is_arrow_supported;
		known_arrow = map_arrow();
		arrow_original = nullptr;
		arrow_texture = no_texture;
		forget_arrow();
		known = cabin_map();
		shown = state();
	}

	void shutdown()
	{
		update({});
		// The game must not return to this function after the plugin was unloaded.
		for (int attempt = 0; prepare_count != 0 && attempt < 200; ++attempt)
		{
			Sleep(1);
		}
		forget_arrow();
		if (memory)
		{
			// The map shows the picture of the game again.
			game_memory::release_texture(*memory, arrow_texture);
		}
		shown = state();
		known = cabin_map();
		supported = false;
	}

	bool is_supported()
	{
		return supported;
	}

	void update(const settings::map_palette &selected)
	{
		remove_lost_users();
		shown = state();
		cabin_map found;
		shown.vehicle_loaded = supported && game_memory::read_cabin_map(*memory, found);
		if (!found.map || !is_valid(found.background))
		{
			// The game has removed the map with its colors.
			known = cabin_map();
			release_map();
			forget_arrow();
			return;
		}
		if (found.map != known.map || found.surface != known.surface)
		{
			// What was prepared for drawing the arrow may belong to the previous picture.
			arrow_copied = false;
			arrow_failed = false;
		}
		// Other colors mean that the game has loaded them again.
		if (found.map != known.map || !is_same(found.lines, known.lines))
		{
			original_lines = found.lines;
		}
		if (found.surface != known.surface || !is_same(found.background, known.background))
		{
			original_background = found.background;
		}
		shown.available = true;
		shown.original[map_element::road] = describe(original_lines.road);
		shown.original[map_element::undiscovered_road] = describe(original_lines.undiscovered_road);
		shown.original[map_element::route] = describe(original_lines.current_route);
		shown.original[map_element::route_arrows] = describe(original_lines.arrow);
		shown.original[map_element::vehicle_arrow] = describe(vehicle_arrow_color);
		shown.original[map_element::background] = describe(screen_color(original_background));
		for (int index = 0; index < game_memory::map_area_count; ++index)
		{
			shown.original[area_element(index, true)] = describe(original_lines.areas[index]);
			shown.original[area_element(index, false)] = describe(original_lines.undiscovered_areas[index]);
		}
		const map_line_colors lines = apply(selected);
		const bool redraw = update_landscape(found, selected);
		if ((redraw || !is_same(lines, found.lines)) && game_memory::write_map_lines(*memory, found, lines))
		{
			found.lines = lines;
		}
		const map_background background = apply(selected[map_element::background]);
		if (!is_same(background, found.background) && game_memory::copy_floats(found.surface_color, background.parts, 4))
		{
			found.background = background;
		}
		known = found;
		if (!update_arrow(found, selected[map_element::vehicle_arrow]) && !landscape_changed)
		{
			release_map();
		}
	}

	const state &current()
	{
		return shown;
	}
}
