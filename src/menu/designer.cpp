#include "menu/designer.h"

#include "menu/extrawindow.h"
#include "widget/widget.h"

#include <windowsx.h>

#include <algorithm>
#include <cmath>
#include <functional>

using namespace menu_ui;

namespace
{
	using settings::widget_item;
	using settings::widget_items;

	// All layout values are logical pixels at 96 DPI, as in the menu.
	constexpr REAL designer_width = 1080;
	constexpr REAL designer_margin = 24;
	constexpr REAL title_height = 50;
	constexpr REAL label_height = 22;
	constexpr REAL preview_top = 80;
	constexpr REAL preview_height = 92;
	constexpr REAL vehicle_button_width = 96;
	constexpr REAL vehicle_button_gap = 8;
	constexpr REAL list_top = preview_top + preview_height + 18 + label_height;
	constexpr REAL list_gap = 16;
	constexpr REAL list_width = (designer_width - 2 * designer_margin - list_gap) / 2;
	constexpr REAL list_padding = 12;
	// Every list has two columns, which are filled from top to bottom.
	constexpr int list_columns = 2;
	constexpr int list_rows = (settings::widget_item_count + list_columns - 1) / list_columns;
	constexpr REAL cell_gap = 8;
	constexpr REAL cell_width = (list_width - 2 * list_padding - cell_gap) / list_columns;
	constexpr REAL cell_height = 32;
	constexpr REAL cell_step = cell_height + 5;
	constexpr REAL list_height = 2 * list_padding + list_rows * cell_step - (cell_step - cell_height);
	constexpr REAL footer_top = list_top + list_height + 16;
	constexpr REAL footer_button_height = 38;
	constexpr REAL footer_button_width = 200;
	constexpr REAL designer_height = footer_top + footer_button_height + 18;
	// At the right end of an entry, for adding or removing it with a click.
	constexpr REAL end_button_width = 30;
	// The mouse can move a little during a click.
	constexpr REAL drag_distance = 4;
	// The background of the preview, similar to a road by day.
	const Color color_scene(255, 92, 106, 118);

	enum designer_control
	{
		// Behind the controls of the menu, because the drawing functions also know those.
		control_designer_close = control_skybox_first + 1000,
		control_designer_truck,
		control_designer_other,
		control_designer_reset,
		control_designer_done,
		control_item_first,
		control_item_end_first = control_item_first + settings::widget_item_count
	};

	enum class target
	{
		none,
		shown,
		available
	};

	LRESULT CALLBACK window_proc(HWND target_window, UINT message, WPARAM wparam, LPARAM lparam);

	extra_window window(L"TruckerToolbox_designer", designer_width, designer_height, window_proc);
	int hovered = control_none;
	int pressed = control_none;
	POINT pressed_point{};
	bool dragging = false;
	widget_item dragged_item = widget_item::time;
	Gdiplus::PointF cursor;
	// From the upper left corner of the entry to the point where it is held.
	Gdiplus::PointF grip;
	bool moving_window = false;
	vehicle_class preview_type = vehicle_class::truck;
	int edited_widget = 0;
	bool outdated = false;
	settings::widget_options drawn_options;
	settings::language drawn_language = settings::language::english;
	widget::asset_state drawn_assets = widget::asset_state::none;

	settings::widget_options &edited_options()
	{
		return current_state.options.widgets[edited_widget];
	}

	// --- Layout -------------------------------------------------------------

	RectF list_card(const target list)
	{
		return RectF(designer_margin + (list == target::available ? list_width + list_gap : 0), list_top, list_width, list_height);
	}

	RectF cell(const target list, const int index)
	{
		const RectF card = list_card(list);
		return RectF(card.X + list_padding + index / list_rows * (cell_width + cell_gap),
			card.Y + list_padding + index % list_rows * cell_step, cell_width, cell_height);
	}

	RectF end_button(const RectF &bounds)
	{
		return RectF(bounds.GetRight() - end_button_width, bounds.Y, end_button_width, bounds.Height);
	}

	RectF preview_area()
	{
		return RectF(designer_margin, preview_top, designer_width - 2 * designer_margin - vehicle_button_width - 12,
			preview_height);
	}

	std::vector<control> window_controls()
	{
		const RectF preview = preview_area();
		const REAL button_height = (preview_height - vehicle_button_gap) / 2;
		const REAL button_left = preview.GetRight() + 12;
		return {{control_designer_close, RectF(designer_width - designer_margin - 24, 9, 32, 32), true},
			{control_designer_truck, RectF(button_left, preview.Y, vehicle_button_width, button_height), true},
			{control_designer_other, RectF(button_left, preview.Y + button_height + vehicle_button_gap, vehicle_button_width,
				button_height), true},
			{control_designer_reset, RectF(designer_margin, footer_top, footer_button_width, footer_button_height),
				edited_options().items != settings::widget_options().items},
			{control_designer_done, RectF(designer_width - designer_margin - footer_button_width, footer_top,
				footer_button_width, footer_button_height), true}};
	}

	// The entries that are not shown, in their usual order.
	std::vector<widget_item> available_items(const widget_items &shown)
	{
		std::vector<widget_item> result;
		for (int index = 0; index < settings::widget_item_count; ++index)
		{
			const auto item = static_cast<widget_item>(index);
			if (!shown.contains(item))
			{
				result.push_back(item);
			}
		}
		return result;
	}

	target list_at(const Gdiplus::PointF &point)
	{
		return list_card(target::shown).Contains(point) ? target::shown
			: list_card(target::available).Contains(point) ? target::available : target::none;
	}

	// The list with the shown entries does not contain the dragged one.
	int insertion_index(const Gdiplus::PointF &point, const int count)
	{
		const RectF first = cell(target::shown, 0);
		const int column = point.X >= first.X + cell_width + cell_gap / 2 ? 1 : 0;
		const int row = static_cast<int>(std::floor((point.Y - first.Y) / cell_step));
		const int index = column * list_rows + (row < 0 ? 0 : row >= list_rows ? list_rows - 1 : row);
		return (std::min)(index, count);
	}

	// Calls the function for every visible entry. The dragged one is not there.
	void for_each_item(const std::function<void(widget_item item, target list, int index)> &function)
	{
		widget_items shown = edited_options().items;
		int gap = -1;
		if (dragging)
		{
			shown.remove(dragged_item);
			gap = list_at(cursor) == target::shown ? insertion_index(cursor, shown.count) : -1;
		}
		for (int index = 0; index < shown.count; ++index)
		{
			function(shown.items[index], target::shown, index + (gap >= 0 && index >= gap ? 1 : 0));
		}
		int position = 0;
		for (const widget_item item : available_items(shown))
		{
			if (!dragging || item != dragged_item)
			{
				function(item, target::available, position++);
			}
		}
	}

	int control_at(const Gdiplus::PointF &point)
	{
		for (const control &item : window_controls())
		{
			if (item.enabled && item.bounds.Contains(point))
			{
				return item.id;
			}
		}
		int result = control_none;
		for_each_item([&](const widget_item item, const target list, const int index)
		{
			const RectF bounds = cell(list, index);
			if (bounds.Contains(point))
			{
				result = static_cast<int>(item) + (end_button(bounds).Contains(point) ? control_item_end_first : control_item_first);
			}
		});
		return result;
	}

	bool is_item(const int id)
	{
		return id >= control_item_first && id < control_item_end_first;
	}

	bool is_item_end(const int id)
	{
		return id >= control_item_end_first && id < control_item_end_first + settings::widget_item_count;
	}

	// --- Drawing ------------------------------------------------------------

	void draw_label(const wchar_t *const text, const wchar_t *const hint, const RectF &card)
	{
		const RectF bounds(card.X, card.Y - label_height, card.Width, 16);
		draw_text(text, bounds, 13, color_text, true);
		draw_text(hint, bounds, 12, color_muted, false, DWRITE_TEXT_ALIGNMENT_TRAILING);
	}

	// The symbols of the game are drawn later, because they need the pixels.
	const wchar_t *item_name(const widget_item item)
	{
		// The usual name excludes buses, which ATS does not have.
		return item == widget_item::arrival && current_state.game == game_kind::ats ? localized(text_id::jobs_estimated_arrival)
			: widget::item_name(item, current_state.options.menu_language);
	}

	void draw_item(Graphics &graphics, const widget_item item, const RectF &bounds, const int number, const bool held)
	{
		const int id = static_cast<int>(item);
		const bool highlighted = held || hovered_control == control_item_first + id || pressed_control == control_item_first + id
			|| hovered_control == control_item_end_first + id;
		fill_rounded(graphics, bounds, corner_radius, highlighted ? color_button_hover : color_button);
		// The points show that the entry can be moved.
		for (const REAL x : {6.0f, 10.0f})
		{
			for (const REAL y : {-5.0f, 0.0f, 5.0f})
			{
				draw_dot(graphics, {bounds.X + x, bounds.Y + bounds.Height / 2 + y}, 1.1f, color_muted);
			}
		}
		if (number > 0)
		{
			draw_text(std::to_wstring(number).c_str(), RectF(bounds.X + 14, bounds.Y, 18, bounds.Height), 11, color_muted, false,
				DWRITE_TEXT_ALIGNMENT_CENTER);
		}
		draw_text(item_name(item), RectF(bounds.X + 66, bounds.Y, bounds.Width - 66, bounds.Height), 13,
			color_text, true);
		if (held)
		{
			return;
		}
		const RectF button = end_button(bounds);
		const Gdiplus::PointF center(button.X + button.Width / 2, button.Y + button.Height / 2);
		Gdiplus::Pen pen(hovered_control == control_item_end_first + id ? color_highlight : color_muted, 2);
		pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		if (number > 0)
		{
			graphics.DrawLine(&pen, center.X - 4, center.Y - 4, center.X + 4, center.Y + 4);
			graphics.DrawLine(&pen, center.X - 4, center.Y + 4, center.X + 4, center.Y - 4);
		}
		else
		{
			graphics.DrawLine(&pen, center.X - 5, center.Y, center.X + 5, center.Y);
			graphics.DrawLine(&pen, center.X, center.Y - 5, center.X, center.Y + 5);
		}
	}

	void draw_item_symbol(const widget_item item, const RectF &bounds)
	{
		const widget::assets *const source = widget::loaded_assets();
		if (!source)
		{
			return;
		}
		const widget::symbol shown = widget::item_symbol(item);
		const game_archive::picture &picture = source->symbols[static_cast<int>(shown)];
		if (picture.width <= 0 || picture.height <= 0)
		{
			return;
		}
		constexpr REAL space = 22;
		const REAL factor = space / (std::max)(picture.width, picture.height);
		const REAL width = picture.width * factor * window.scale();
		const REAL height = picture.height * factor * window.scale();
		widget::draw_symbol(window.surface.pixels(), *source, shown, {(bounds.X + 48) * window.scale() - width / 2,
			(bounds.Y + bounds.Height / 2) * window.scale() - height / 2, width, height}, 0xECECEC);
	}

	void draw_footer_button(Graphics &graphics, const control &item)
	{
		switch (item.id)
		{
		case control_designer_close:
			draw_close_button(graphics, item);
			break;
		case control_designer_truck:
			draw_button(graphics, item, class_name(vehicle_class::truck), preview_type == vehicle_class::truck);
			break;
		case control_designer_other:
			draw_button(graphics, item, class_name(second_class(current_state.game)), preview_type != vehicle_class::truck);
			break;
		case control_designer_reset:
			draw_button(graphics, item, localized(text_id::common_default));
			break;
		default:
			draw_button(graphics, item, localized(text_id::designer_done));
			break;
		}
	}

	void draw_content(Graphics &graphics)
	{
		const std::wstring title = localized(text_id::designer_widget_designer_label) + std::wstring(L" \u2013 W")
			+ std::to_wstring(edited_widget + 1);
		window.draw_background(graphics, title.c_str());
		const RectF preview = preview_area();
		draw_label(localized(text_id::designer_preview_label), localized(text_id::designer_with_example_values), preview);
		fill_rounded(graphics, preview, corner_radius, color_scene);
		const widget::asset_state state = widget::current_asset_state();
		if (state != widget::asset_state::ready)
		{
			draw_text(state == widget::asset_state::failed
				? localized(text_id::common_the_font_and_the_symbols_of_the_game)
				: localized(text_id::designer_loading_the_symbols_of_the_game), preview, 14,
				color_text, false, DWRITE_TEXT_ALIGNMENT_CENTER);
		}
		else if (edited_options().items.count == 0)
		{
			draw_text(localized(text_id::designer_nothing_is_selected), preview, 14, color_text, false,
				DWRITE_TEXT_ALIGNMENT_CENTER);
		}

		const target hovered_list = dragging ? list_at(cursor) : target::none;
		for (const target list : {target::shown, target::available})
		{
			const RectF card = list_card(list);
			if (list == hovered_list)
			{
				fill_rounded(graphics, card, corner_radius, color_panel, color_highlight, 1.5f);
			}
			else
			{
				fill_rounded(graphics, card, corner_radius, color_panel);
			}
		}
		draw_label(localized(text_id::designer_shown_label), localized(text_id::designer_drag_to_change_the_order),
			list_card(target::shown));
		draw_label(localized(text_id::designer_available_label), localized(text_id::designer_drag_to_the_left_to_show_it),
			list_card(target::available));
		if (hovered_list == target::shown)
		{
			widget_items shown = edited_options().items;
			shown.remove(dragged_item);
			Gdiplus::GraphicsPath gap;
			RectF bounds = cell(target::shown, insertion_index(cursor, shown.count));
			bounds.Inflate(-1, -1);
			add_rounded_rectangle(gap, bounds, corner_radius);
			Gdiplus::Pen pen(color_highlight, 1.5f);
			pen.SetDashStyle(Gdiplus::DashStyleDash);
			graphics.DrawPath(&pen, &gap);
		}
		for_each_item([&graphics](const widget_item item, const target list, const int index)
		{
			draw_item(graphics, item, cell(list, index), list == target::shown ? index + 1 : 0, false);
		});
		for (const control &item : window_controls())
		{
			draw_footer_button(graphics, item);
		}
		draw_text(localized(text_id::designer_entries_without_a_value_are_hidden_while_driving),
			RectF(designer_margin + footer_button_width, footer_top, designer_width - 2 * (designer_margin + footer_button_width),
				footer_button_height), 12, color_muted, false, DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	void draw_preview()
	{
		const widget::assets *const source = widget::loaded_assets();
		RECT client{};
		if (!source || !GetClientRect(window.game_window(), &client) || IsRectEmpty(&client))
		{
			return;
		}
		// A very wide row would be too small to read here, so it is wrapped earlier than on an ultra-wide screen.
		constexpr float widest = 1410;
		const settings::widget_options &options = edited_options();
		const SIZE screen{client.right, client.bottom};
		const widget::layout content = widget::arrange(options.items,
			widget::example(preview_type, current_state.game, current_state.options.menu_language, widget::last_values()), *source, current_state.options.menu_language,
			(std::min)(widget::available_width(screen, options.size), widest));
		if (content.boxes.empty())
		{
			return;
		}
		constexpr REAL space = 10;
		constexpr REAL largest = 1.3f;
		const RectF area = preview_area();
		const REAL factor = (std::min)({largest, (area.Width - 2 * space) / content.width,
			(area.Height - 2 * space) / content.height});
		widget::draw(window.surface.pixels(), content, *source,
			(area.X + (area.Width - content.width * factor) / 2) * window.scale(),
			(area.Y + (area.Height - content.height * factor) / 2) * window.scale(), factor * window.scale(),
			options.background / 100.0f, options.brightness / 100.0f, options.continuous);
	}

	void render()
	{
		outdated = false;
		drawn_options = edited_options();
		drawn_language = current_state.options.menu_language;
		drawn_assets = widget::current_asset_state();
		const drawing_context context(window.scale(), dragging ? control_none : hovered, dragging ? control_none : pressed);
		// The mouse must not reach the game at the corners.
		window.surface.clear(0x01000000);
		window.draw_layer(draw_content);
		draw_preview();
		for_each_item([](const widget_item item, const target list, const int index)
		{
			draw_item_symbol(item, cell(list, index));
		});
		if (dragging)
		{
			const RectF bounds(cursor.X - grip.X, cursor.Y - grip.Y, cell_width, cell_height);
			window.draw_layer([&bounds](Graphics &graphics)
			{
				draw_item(graphics, dragged_item, bounds, 0, true);
			});
			draw_item_symbol(dragged_item, bounds);
		}
		if (!window.show())
		{
			log_error("TruckerToolbox failed to draw its widget designer.");
		}
	}

	// --- Input --------------------------------------------------------------

	void change_items(const widget_items &items)
	{
		if (items != edited_options().items)
		{
			edited_options().items = items;
			request_settings_change(current_state.options);
			// The menu below does not show the entries.
		}
		outdated = true;
	}

	void show_item(const widget_item item, const int index)
	{
		widget_items items = edited_options().items;
		items.place(item, index);
		change_items(items);
	}

	void hide_item(const widget_item item)
	{
		widget_items items = edited_options().items;
		items.remove(item);
		change_items(items);
	}

	void drop()
	{
		const target list = list_at(cursor);
		dragging = false;
		outdated = true;
		if (list == target::shown)
		{
			widget_items others = edited_options().items;
			others.remove(dragged_item);
			show_item(dragged_item, insertion_index(cursor, others.count));
		}
		else if (list == target::available)
		{
			hide_item(dragged_item);
		}
	}

	void activate(const int id)
	{
		if (is_item_end(id))
		{
			const auto item = static_cast<widget_item>(id - control_item_end_first);
			if (edited_options().items.contains(item))
			{
				hide_item(item);
			}
			else
			{
				show_item(item, edited_options().items.count);
			}
			return;
		}
		switch (id)
		{
		case control_designer_close:
		case control_designer_done:
			designer::close();
			break;
		case control_designer_truck:
		case control_designer_other:
			preview_type = id == control_designer_other ? second_class(current_state.game) : vehicle_class::truck;
			break;
		case control_designer_reset:
			change_items(settings::widget_options().items);
			break;
		default:
			break;
		}
	}

	void start_dragging(const Gdiplus::PointF &point)
	{
		const Gdiplus::PointF start(pressed_point.x / window.scale(), pressed_point.y / window.scale());
		if (std::abs(point.X - start.X) < drag_distance && std::abs(point.Y - start.Y) < drag_distance)
		{
			return;
		}
		dragged_item = static_cast<widget_item>(pressed - control_item_first);
		for_each_item([&start](const widget_item item, const target list, const int index)
		{
			if (item == dragged_item)
			{
				const RectF bounds = cell(list, index);
				grip = {start.X - bounds.X, start.Y - bounds.Y};
			}
		});
		dragging = true;
	}

	void move_mouse(const LPARAM position)
	{
		if (moving_window)
		{
			window.move(position, pressed_point);
			return;
		}
		cursor = window.to_layout(position);
		if (!dragging && is_item(pressed))
		{
			start_dragging(cursor);
		}
		const int id = control_at(cursor);
		outdated = outdated || dragging || id != hovered;
		hovered = id;
	}

	void cancel_input()
	{
		outdated = outdated || dragging || pressed != control_none;
		pressed = control_none;
		dragging = false;
		moving_window = false;
	}

	LRESULT CALLBACK window_proc(const HWND target_window, const UINT message, const WPARAM wparam, const LPARAM lparam)
	{
		LRESULT result = 0;
		if (window.handle_message(target_window, message, result))
		{
			return result;
		}
		switch (message)
		{
		case WM_MOUSEMOVE:
			move_mouse(lparam);
			return 0;
		case WM_MOUSELEAVE:
			outdated = outdated || hovered != control_none;
			hovered = control_none;
			return 0;
		case WM_LBUTTONDOWN:
			cursor = window.to_layout(lparam);
			pressed = control_at(cursor);
			pressed_point = {GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
			moving_window = pressed == control_none && cursor.Y < title_height;
			outdated = true;
			SetCapture(target_window);
			return 0;
		case WM_LBUTTONUP:
		{
			cursor = window.to_layout(lparam);
			const int released = control_at(cursor);
			const int clicked = !dragging && released == pressed ? released : control_none;
			if (dragging)
			{
				drop();
			}
			cancel_input();
			ReleaseCapture();
			outdated = true;
			// Can close the window.
			activate(clicked);
			return 0;
		}
		case WM_CAPTURECHANGED:
			cancel_input();
			return 0;
		case WM_CLOSE:
			designer::close();
			return 0;
		default:
			return DefWindowProcW(target_window, message, wparam, lparam);
		}
	}
}

namespace designer
{
	void open(const HWND game, const HWND focus, const int widget)
	{
		if (is_open())
		{
			return;
		}
		edited_widget = widget;
		hovered = control_none;
		cancel_input();
		preview_type = current_state.vehicle_type;
		widget::request_assets();
		if (!window.open(game, focus, render))
		{
			log_error("TruckerToolbox failed to open its widget designer.");
		}
	}

	void close()
	{
		window.close();
	}

	bool is_open()
	{
		return window.is_open();
	}

	void update()
	{
		if (is_open() && (outdated || drawn_options != edited_options()
			|| drawn_language != current_state.options.menu_language || drawn_assets != widget::current_asset_state()))
		{
			render();
		}
	}

	void shutdown()
	{
		window.shutdown();
	}
}
