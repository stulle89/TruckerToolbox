#include "graphics/mirrorwidgets.h"

#include <cmath>
#include <cstddef>
#include <cstring>

namespace
{
	using game_memory::max_mirror_widgets;
	using game_memory::mirror_widget;
	using game_memory::widget_area;

	// An object whose area was changed.
	struct changed_widget
	{
		const std::uint8_t *data;
		widget_area original;
		widget_area written;
	};

	constexpr int original_size = 100;

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	bool available = false;
	changed_widget changed[max_mirror_widgets];
	int changed_count = 0;

	// The game may calculate the area of a group again from its content.
	bool is_same(const widget_area &first, const widget_area &second)
	{
		constexpr float tolerance = 0.01f;
		return std::fabs(first.left - second.left) < tolerance && std::fabs(first.right - second.right) < tolerance
			&& std::fabs(first.bottom - second.bottom) < tolerance && std::fabs(first.top - second.top) < tolerance;
	}

	// Also false if a value is not a number.
	bool is_valid(const widget_area &area)
	{
		constexpr float limit = 10000;
		return area.left > -limit && area.right < limit && area.bottom > -limit && area.top < limit
			&& area.right > area.left && area.top > area.bottom;
	}

	const changed_widget *find_changed(const mirror_widget &widget)
	{
		for (int index = 0; index < changed_count; ++index)
		{
			// Another area means that the game has loaded the mirrors again.
			if (changed[index].data == widget.data && is_same(changed[index].written, widget.area))
			{
				return &changed[index];
			}
		}
		return nullptr;
	}

	struct point
	{
		float x;
		float y;
	};

	// The upper corner on the side of the mirror.
	point outer_corner(const widget_area &area, const bool is_right)
	{
		return {is_right ? area.right : area.left, area.top};
	}

	// Moves the corner to the target and changes the size around it.
	widget_area place(const widget_area &area, const point &corner, const point &target, const int size)
	{
		const float factor = static_cast<float>(size) / original_size;
		return {target.x + (area.left - corner.x) * factor, target.x + (area.right - corner.x) * factor,
			target.y + (area.bottom - corner.y) * factor, target.y + (area.top - corner.y) * factor};
	}
}

namespace mirror_widgets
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
		update(original_size, false);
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

	void update(const int size, const bool in_corners)
	{
		const bool is_changed = size != original_size || in_corners;
		mirror_widget widgets[max_mirror_widgets];
		const int count = supported ? game_memory::read_mirror_widgets(*memory, widgets) : 0;
		available = count > 0;
		changed_widget kept[max_mirror_widgets];
		int kept_count = 0;
		// The original corner of the current group.
		point corner = {};
		for (int index = 0; index < count; ++index)
		{
			const mirror_widget &widget = widgets[index];
			if (!is_valid(widget.area))
			{
				continue;
			}
			const changed_widget *const previous = find_changed(widget);
			const widget_area original = previous ? previous->original : widget.area;
			if (!widget.is_text)
			{
				corner = outer_corner(original, widget.is_right);
			}
			const widget_area target = !is_changed ? original
				: place(original, corner, in_corners ? outer_corner(widget.window, widget.is_right) : corner, size);
			const bool written = is_same(target, widget.area)
				|| game_memory::write_mirror_widget(*memory, widget, target);
			if (is_changed || !written)
			{
				kept[kept_count++] = {widget.data, original, written ? target : widget.area};
			}
		}
		std::memcpy(changed, kept, kept_count * sizeof(changed_widget));
		changed_count = kept_count;
	}
}
