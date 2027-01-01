#include "menu/menu.h"

#include "game/gameinput.h"
#include "menu/designer.h"
#include "menu/extrawindow.h"
#include "menu/planner.h"
#include "menu/symbols.h"
#include "menu/tabs/tabs.h"

#include <windowsx.h>

#include <cmath>

using namespace menu_ui;

namespace
{
	const wchar_t *const window_class_name = L"TruckerToolbox_menu";

	// The menu is moved by dragging the area above the content.
	constexpr REAL title_bar_height = 50;
	// The text in the footer ends at the same height as the lowest tab.
	constexpr REAL footer_text_top = 31;
	// The time lapse and refueling change the values constantly, which does not have to be drawn in
	// every frame.
	constexpr ULONGLONG lapse_redraw_interval = 40;
	// The settings have their own panel below the other tabs.
	constexpr int tab_tiles = control_tab_settings - control_tab_info;

	// In the order of the tabs.
	const page *const pages[] = {&info_page, &jobs_page, &refuel_page, &repair_page, &tuning_page, &vehicle_page,
		&weather_page, &graphics_page, &gameplay_page, &settings_page};

	const page &active_page()
	{
		return *pages[static_cast<int>(active_tab)];
	}

	HWND menu_window = nullptr;
	// An invisible window that covers the game and has the keyboard focus instead of the
	// menu. Overlays such as the one of Discord align themselves with the window that has
	// the focus, and would otherwise be placed on the menu.
	HWND focus_window = nullptr;
	HWND game_window = nullptr;
	HCURSOR menu_cursor = nullptr;
	bool window_class_registered = false;
	ULONG_PTR gdiplus_token = 0;
	ULONGLONG lapse_drawn = 0;
	bool escape_pressed = false;
	// The last key pressed while the menu used the keyboard, or 0.
	int typed_key = 0;
	// The state may have changed while the menu was hidden by Windows.
	bool outdated = false;
	bool dragging = false;
	bool dragged = false;
	// The point of the window that is held, in pixels.
	POINT drag_point{};

	RECT previous_cursor_clip{};
	bool previous_cursor_clip_saved = false;
	bool previous_cursor_visibility_saved = false;
	bool previous_cursor_was_visible = false;

	// --- Mouse cursor -------------------------------------------------------

	void show_menu_cursor()
	{
		CURSORINFO cursor_info{};
		cursor_info.cbSize = sizeof(cursor_info);
		if (menu_cursor && GetCursorInfo(&cursor_info) && cursor_info.flags == CURSOR_SHOWING
			&& cursor_info.hCursor == menu_cursor)
		{
			return;
		}
		int display_count = ShowCursor(TRUE);
		while (display_count < 0)
		{
			display_count = ShowCursor(TRUE);
		}
		if (display_count > 0)
		{
			ShowCursor(FALSE);
		}
		if (menu_cursor)
		{
			SetCursor(menu_cursor);
		}
	}

	// Setting the clipping area again in every frame would be unnecessary work for Windows.
	void keep_cursor_unclipped()
	{
		const LONG left = GetSystemMetrics(SM_XVIRTUALSCREEN);
		const LONG top = GetSystemMetrics(SM_YVIRTUALSCREEN);
		const RECT screen{left, top, left + GetSystemMetrics(SM_CXVIRTUALSCREEN), top + GetSystemMetrics(SM_CYVIRTUALSCREEN)};
		RECT clip{};
		if (!GetClipCursor(&clip) || !EqualRect(&clip, &screen))
		{
			ClipCursor(nullptr);
		}
	}

	void restore_cursor_visibility()
	{
		if (!previous_cursor_visibility_saved)
		{
			return;
		}

		int display_count = ShowCursor(previous_cursor_was_visible ? TRUE : FALSE);
		while (previous_cursor_was_visible ? display_count < 0 : display_count >= 0)
		{
			display_count = ShowCursor(previous_cursor_was_visible ? TRUE : FALSE);
		}
		if (previous_cursor_was_visible && display_count > 0)
		{
			ShowCursor(FALSE);
		}
		previous_cursor_visibility_saved = false;
	}

	void release_mouse()
	{
		if (previous_cursor_clip_saved)
		{
			if (!ClipCursor(&previous_cursor_clip))
			{
				log_error("TruckerToolbox failed to restore the previous mouse cursor clipping area.");
			}
			previous_cursor_clip_saved = false;
		}
		restore_cursor_visibility();
	}

	void activate_mouse()
	{
		if (!previous_cursor_visibility_saved)
		{
			CURSORINFO cursor_info{};
			cursor_info.cbSize = sizeof(cursor_info);
			if (GetCursorInfo(&cursor_info))
			{
				previous_cursor_was_visible = (cursor_info.flags & CURSOR_SHOWING) != 0;
				previous_cursor_visibility_saved = true;
			}
			else
			{
				log_error("TruckerToolbox failed to read the current mouse cursor visibility.");
			}
		}

		if (!previous_cursor_clip_saved)
		{
			if (GetClipCursor(&previous_cursor_clip))
			{
				previous_cursor_clip_saved = true;
			}
			else
			{
				log_error("TruckerToolbox failed to read the current mouse cursor clipping area.");
			}
		}

		if (!ClipCursor(nullptr))
		{
			log_error("TruckerToolbox failed to release the mouse cursor.");
		}
		show_menu_cursor();
	}

	// --- Layout -------------------------------------------------------------

	int to_pixels(const REAL value)
	{
		return static_cast<int>(value * scale + 0.5f);
	}

	void rebuild_controls()
	{
		controls.clear();
		controls.push_back({control_close, RectF(content_left + content_width - 32, 8, 32, 32), true});
		for (int index = 0; index < tab_tiles; ++index)
		{
			controls.push_back({control_tab_info + index, RectF(side_padding, edge_padding + index * tile_height, tile_width, tile_height), true});
		}
		controls.push_back({control_tab_settings,
			RectF(side_padding, menu_height() - edge_padding - tile_height, tile_width, tile_height), true});
		active_page().add_controls();
	}

	int control_at(const LPARAM position)
	{
		const REAL x = GET_X_LPARAM(position) / scale;
		const REAL y = GET_Y_LPARAM(position) / scale;
		for (const control &item : controls)
		{
			if (item.enabled && item.bounds.Contains(x, y)
				&& (item.id != control_time_ring || is_on_ring(x, y)))
			{
				return item.id;
			}
		}
		return control_none;
	}

	HWND window_on_game_monitor()
	{
		return game_window && IsWindow(game_window) ? game_window : menu_window;
	}

	bool read_game_monitor(RECT &monitor)
	{
		MONITORINFO monitor_info{};
		monitor_info.cbSize = sizeof(monitor_info);
		if (!GetMonitorInfoW(MonitorFromWindow(window_on_game_monitor(), MONITOR_DEFAULTTOPRIMARY), &monitor_info))
		{
			log_error("TruckerToolbox failed to get the game monitor dimensions.");
			return false;
		}
		monitor = monitor_info.rcMonitor;
		return true;
	}

	// Returns the position at which the whole window is visible.
	POINT limit_to_monitor(const POINT &position, const int width, const int height, const RECT &monitor)
	{
		POINT result = position;
		result.x = result.x > monitor.right - width ? monitor.right - width : result.x;
		result.y = result.y > monitor.bottom - height ? monitor.bottom - height : result.y;
		result.x = result.x < monitor.left ? monitor.left : result.x;
		result.y = result.y < monitor.top ? monitor.top : result.y;
		return result;
	}

	void place_focus_window(const RECT &monitor)
	{
		RECT area{};
		POINT origin{};
		if (!game_window || !GetClientRect(game_window, &area) || IsRectEmpty(&area) || !ClientToScreen(game_window, &origin))
		{
			area = monitor;
		}
		OffsetRect(&area, origin.x, origin.y);
		if (!SetWindowPos(focus_window, nullptr, area.left, area.top, area.right - area.left, area.bottom - area.top,
			SWP_NOZORDER | SWP_NOACTIVATE))
		{
			log_error("TruckerToolbox failed to place its focus window.");
		}
	}

	// Moves the window to the position in the settings or, if it is only resized,
	// keeps its upper edge in place.
	bool place_window(const bool keep_top = false)
	{
		RECT monitor{};
		if (!read_game_monitor(monitor))
		{
			return false;
		}

		const UINT dpi = GetDpiForWindow(window_on_game_monitor());
		scale = dpi ? dpi / 96.0f : 1.0f;
		const REAL available_height = (monitor.bottom - monitor.top) * 0.95f;
		if (menu_height() * scale > available_height)
		{
			scale = available_height / menu_height();
		}
		const int width = to_pixels(menu_width);
		const int height = to_pixels(menu_height());
		POINT position{monitor.left + (monitor.right - monitor.left - width) / 2,
			monitor.top + (monitor.bottom - monitor.top - height) / 2};
		const settings::position &saved = current_state.options.menu_position;
		if (!saved.centered)
		{
			position = {monitor.left + saved.left, monitor.top + saved.top};
		}
		RECT current{};
		if (keep_top && GetWindowRect(menu_window, &current))
		{
			position.x = dragging ? current.left : position.x;
			// The saved position is used again as soon as there is enough space.
			position.y = dragging || saved.centered ? current.top : position.y;
		}
		position = limit_to_monitor(position, width, height, monitor);
		if (!SetWindowPos(menu_window, nullptr, position.x, position.y, width, height, SWP_NOZORDER | SWP_NOACTIVATE))
		{
			log_error("TruckerToolbox failed to place the menu window.");
			return false;
		}
		place_focus_window(monitor);

		return true;
	}

	// --- Drawing ------------------------------------------------------------

	void draw_tile_symbol(Graphics &graphics, const int id)
	{
		const auto zoom = [&graphics](const REAL factor) { graphics.ScaleTransform(factor, factor); };
		switch (id)
		{
		case control_tab_info:
		{
			const Gdiplus::Pen pen(color_tile_symbol, 2.4f);
			graphics.DrawEllipse(&pen, -13.0f, -13.0f, 26.0f, 26.0f);
			const Gdiplus::SolidBrush brush(color_highlight);
			graphics.FillEllipse(&brush, -2.1f, -8.0f, 4.2f, 4.2f);
			graphics.FillRectangle(&brush, -1.7f, -2.0f, 3.4f, 9.5f);
			break;
		}
		case control_tab_weather:
			draw_sun(graphics, 0, 0, color_highlight, color_tile_symbol);
			break;
		case control_tab_refuel:
			zoom(0.75f);
			if (current_state.electric)
			{
				draw_battery(graphics, 0, 0, color_tile_symbol, color_highlight);
			}
			else
			{
				draw_fuel_pump(graphics, 1.5f, 0, color_tile_symbol, color_highlight);
			}
			break;
		case control_tab_repair:
			zoom(1.75f);
			draw_wrench(graphics, -0.6f, 0.6f, color_tile_symbol, color_highlight);
			break;
		case control_tab_vehicle:
			zoom(1.1f);
			draw_vehicle_symbol(graphics, current_state.vehicle_type, color_tile_symbol, color_highlight);
			break;
		case control_tab_tuning:
		{
			// A rev counter.
			Gdiplus::Pen dial(color_tile_symbol, 2.6f);
			dial.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
			graphics.DrawArc(&dial, -13.0f, -11.0f, 26.0f, 26.0f, 160, 220);
			Gdiplus::Pen needle(color_highlight, 2.6f);
			needle.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
			graphics.DrawLine(&needle, 0.0f, 3.0f, 5.6f, -4.4f);
			const Gdiplus::SolidBrush brush(color_highlight);
			graphics.FillEllipse(&brush, -3.0f, 0.0f, 6.0f, 6.0f);
			break;
		}
		case control_tab_graphics:
		{
			// A screen that shows a tree.
			Gdiplus::Pen frame(color_tile_symbol, 2.4f);
			frame.SetLineJoin(Gdiplus::LineJoinRound);
			graphics.DrawRectangle(&frame, -15.0f, -12.0f, 30.0f, 20.0f);
			const Gdiplus::SolidBrush stand(color_tile_symbol);
			graphics.FillRectangle(&stand, -2.0f, 8.0f, 4.0f, 4.0f);
			graphics.FillRectangle(&stand, -7.5f, 11.4f, 15.0f, 2.4f);
			const Gdiplus::SolidBrush tree(color_highlight);
			const Gdiplus::PointF crown[] = {{0.0f, -9.0f}, {5.6f, 1.4f}, {-5.6f, 1.4f}};
			graphics.FillPolygon(&tree, crown, 3);
			graphics.FillRectangle(&tree, -1.2f, 1.0f, 2.4f, 4.0f);
			break;
		}
		case control_tab_gameplay:
			draw_sliders(graphics, color_tile_symbol, color_highlight);
			break;
		case control_tab_jobs:
		{
			// A clipboard with a list.
			Gdiplus::Pen board(color_tile_symbol, 2.4f);
			board.SetLineJoin(Gdiplus::LineJoinRound);
			graphics.DrawRectangle(&board, -10.5f, -11.0f, 21.0f, 25.0f);
			const Gdiplus::SolidBrush brush(color_highlight);
			graphics.FillRectangle(&brush, -5.5f, -14.5f, 11.0f, 6.5f);
			for (const REAL y : {-3.0f, 2.5f, 8.0f})
			{
				const Gdiplus::Pen line(color_tile_symbol, 2);
				graphics.DrawLine(&line, -5.5f, y, 5.5f, y);
			}
			break;
		}
		default:
		{
			zoom(1.35f);
			draw_gear(graphics, 0, 0, color_tile_symbol);
			const Gdiplus::Pen pen(color_highlight, 2.2f);
			graphics.DrawEllipse(&pen, -4.7f, -4.7f, 9.4f, 9.4f);
			break;
		}
		}
	}

	// The tabs above the one with the options share one panel.
	RectF upper_tiles()
	{
		return RectF(side_padding, edge_padding, tile_width, tab_tiles * tile_height);
	}

	// A tab with its symbol above the text. The active one is marked on its left side.
	void draw_tile(Graphics &graphics, const control &item, const wchar_t *const text, const bool active)
	{
		const RectF &bounds = item.bounds;
		const RectF panel = item.id == control_tab_settings ? bounds
			: upper_tiles();
		if (active)
		{
			fill_tile(graphics, panel, RectF(bounds.X, bounds.Y, tile_mark_width, bounds.Height), color_highlight);
			fill_tile(graphics, panel, RectF(bounds.X + tile_mark_width, bounds.Y, bounds.Width - tile_mark_width,
				bounds.Height), color_button);
		}
		else if (hovered_control == item.id || pressed_control == item.id)
		{
			fill_tile(graphics, panel, bounds, color_tile_hover);
		}
		const Gdiplus::GraphicsState before = graphics.Save();
		graphics.TranslateTransform(bounds.X + bounds.Width / 2, bounds.Y + 29);
		draw_tile_symbol(graphics, item.id);
		graphics.Restore(before);
		draw_text(text, RectF(bounds.X, bounds.Y + 49, bounds.Width, 22), 15, color_text, true,
			DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	// The title stays centered, the symbols are placed on both sides of it.
	void draw_title(Graphics &graphics)
	{
		constexpr const wchar_t *text = L"TRUCKER TOOLBOX";
		constexpr REAL text_size = 19;
		// The symbols are as high as the capital letters and centered on them.
		constexpr REAL icon_scale = 0.73f;
		constexpr REAL gap = 12;
		constexpr REAL center_x = content_left + content_width / 2;
		constexpr REAL center_y = 25.2f;
		const REAL half_text = measure_text(text, text_size, true) / 2;
		draw_text(text, RectF(content_left, 8, content_width, 32), text_size, color_text, true, DWRITE_TEXT_ALIGNMENT_CENTER);

		const Gdiplus::GraphicsState before_toolbox = graphics.Save();
		graphics.TranslateTransform(center_x - half_text - gap - 11 * icon_scale, center_y);
		graphics.ScaleTransform(icon_scale, icon_scale);
		draw_toolbox(graphics, color_text);
		graphics.Restore(before_toolbox);

		const Gdiplus::GraphicsState before_vehicle = graphics.Save();
		graphics.TranslateTransform(center_x + half_text + gap + 17 * icon_scale, center_y - 0.9f * icon_scale);
		graphics.ScaleTransform(icon_scale, icon_scale);
		draw_vehicle_symbol(graphics, current_state.vehicle_type, color_text, color_text);
		graphics.Restore(before_vehicle);
	}

	// The part of the window that a control uses, including handles that stand out of it and the state
	// below a button.
	RectF area_of(const control &item)
	{
		constexpr REAL overhang = 24;
		RectF area = item.bounds;
		area.Inflate(overhang, overhang);
		return area;
	}

	void draw_background(Graphics &graphics)
	{
		// The second figure leaves a hole for the separator.
		Gdiplus::GraphicsPath path(Gdiplus::FillModeAlternate);
		add_rounded_rectangle(path, RectF(0, 0, menu_width, menu_height()), corner_radius);
		add_rounded_rectangle(path, RectF(separator_left, edge_padding, separator_width, menu_height() - 2 * edge_padding),
			separator_width / 2);
		const Gdiplus::SolidBrush brush(color_window);
		graphics.FillPath(&brush, &path);

		fill_rounded(graphics, upper_tiles(), corner_radius, color_tile);
		fill_rounded(graphics, RectF(side_padding, menu_height() - edge_padding - tile_height, tile_width, tile_height),
			corner_radius, color_tile);
	}

	void draw_menu(Graphics &graphics)
	{
		graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
		// Windows gives the mouse to the game where the menu is fully transparent. The
		// separator and the corners are therefore filled almost invisibly.
		graphics.Clear(Color(1, 0, 0, 0));
		graphics.ScaleTransform(scale, scale);
		draw_background(graphics);

		draw_title(graphics);
		active_page().draw(graphics);

		for (const control &item : controls)
		{
			if (!graphics.IsVisible(area_of(item)))
			{
				continue;
			}
			switch (item.id)
			{
			case control_close:
				draw_close_button(graphics, item);
				break;
			case control_tab_info:
				draw_tile(graphics, item, localized(text_id::menu_info), active_tab == tab::info);
				break;
			case control_tab_weather:
				draw_tile(graphics, item, localized(text_id::menu_weather), active_tab == tab::weather);
				break;
			case control_tab_refuel:
				draw_tile(graphics, item, refuel_text(), active_tab == tab::refuel);
				break;
			case control_tab_repair:
				draw_tile(graphics, item, localized(text_id::menu_repair), active_tab == tab::repair);
				break;
			case control_tab_vehicle:
				draw_tile(graphics, item, localized(text_id::menu_controls), active_tab == tab::vehicle);
				break;
			case control_tab_tuning:
				draw_tile(graphics, item, localized(text_id::menu_tuning), active_tab == tab::tuning);
				break;
			case control_tab_graphics:
				draw_tile(graphics, item, localized(text_id::menu_graphics), active_tab == tab::graphics);
				break;
			case control_tab_gameplay:
				draw_tile(graphics, item, localized(text_id::menu_gameplay), active_tab == tab::gameplay);
				break;
			case control_tab_jobs:
				draw_tile(graphics, item, localized(text_id::common_job), active_tab == tab::jobs);
				break;
			case control_tab_settings:
				draw_tile(graphics, item, localized(text_id::menu_options), active_tab == tab::settings);
				break;
			default:
				active_page().draw_control(graphics, item);
				break;
			}
		}

		if (active_tab == tab::settings && !current_state.settings_saved)
		{
			// Replaces the last line, because the settings need the whole height.
			draw_text(localized(text_id::menu_truckertoolbox_ini_could_not_be_saved_the_settings),
				RectF(content_left, menu_height() - footer_text_top, content_width, 20), 12, color_error, false,
				DWRITE_TEXT_ALIGNMENT_CENTER);
			return;
		}
		draw_text(
			current_state.supported ? localized(text_id::menu_press_esc_to_close) : localized(text_id::menu_this_game_version_is_not_supported),
			RectF(content_left, menu_height() - footer_text_top, content_width, 20), 12,
			current_state.supported ? color_muted : color_error, false, DWRITE_TEXT_ALIGNMENT_CENTER);
		draw_text(L"\u00A9 Stulle", RectF(content_left, menu_height() - footer_text_top, content_width, 20), 12, color_muted);
		draw_text(L"v" TRUCKERTOOLBOX_VERSION, RectF(content_left, menu_height() - footer_text_top, content_width, 20), 12,
			color_muted, false, DWRITE_TEXT_ALIGNMENT_TRAILING);
	}

	// The bitmap of the menu. It is kept, so that parts of it can be redrawn.
	struct render_buffer
	{
		HDC context = nullptr;
		HBITMAP bitmap = nullptr;
		HGDIOBJ previous_bitmap = nullptr;
		void *pixels = nullptr;
		SIZE size{};
	};
	render_buffer buffer;

	void release_buffer()
	{
		if (buffer.previous_bitmap)
		{
			SelectObject(buffer.context, buffer.previous_bitmap);
		}
		if (buffer.bitmap)
		{
			DeleteObject(buffer.bitmap);
		}
		if (buffer.context)
		{
			DeleteDC(buffer.context);
		}
		buffer = render_buffer();
	}

	bool create_buffer(const SIZE &size)
	{
		if (buffer.bitmap && buffer.size.cx == size.cx && buffer.size.cy == size.cy)
		{
			return true;
		}
		release_buffer();
		BITMAPINFO info{};
		info.bmiHeader.biSize = sizeof(info.bmiHeader);
		info.bmiHeader.biWidth = size.cx;
		info.bmiHeader.biHeight = -size.cy;
		info.bmiHeader.biPlanes = 1;
		info.bmiHeader.biBitCount = 32;
		info.bmiHeader.biCompression = BI_RGB;
		buffer.context = CreateCompatibleDC(nullptr);
		buffer.bitmap = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &buffer.pixels, nullptr, 0);
		if (!buffer.context || !buffer.bitmap)
		{
			release_buffer();
			return false;
		}
		buffer.previous_bitmap = SelectObject(buffer.context, buffer.bitmap);
		buffer.size = size;
		return true;
	}

	// The pixels must belong to the bitmap that is selected into the device context.
	// Only the given part is changed, or everything without one.
	void draw_surface(const HDC target, void *const pixels, const SIZE &size, const RECT *const part = nullptr)
	{
		const auto draw_layer = [&](void (*const draw)(Graphics &))
		{
			Gdiplus::Bitmap surface(size.cx, size.cy, size.cx * 4, PixelFormat32bppPARGB, static_cast<BYTE *>(pixels));
			Graphics graphics(&surface);
			if (part)
			{
				graphics.SetClip(Gdiplus::Rect(part->left, part->top, part->right - part->left, part->bottom - part->top));
			}
			draw(graphics);
		};
		draw_layer(draw_menu);
		draw_collected_text(target, size, part);
		GdiFlush();
		if (active_page().has_tooltip(hovered_control))
		{
			draw_layer(active_page().draw_tooltip);
			draw_collected_text(target, size, part);
			GdiFlush();
		}
	}

	void show_buffer(const RECT *const changed_part)
	{
		POINT source{0, 0};
		BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
		UPDATELAYEREDWINDOWINFO info{};
		info.cbSize = sizeof(info);
		info.psize = &buffer.size;
		info.hdcSrc = buffer.context;
		info.pptSrc = &source;
		info.pblend = &blend;
		info.dwFlags = ULW_ALPHA;
		info.prcDirty = changed_part;
		if (!UpdateLayeredWindowIndirect(menu_window, &info))
		{
			log_error("TruckerToolbox failed to draw its menu window.");
		}
	}

	// Draws the menu with per-pixel transparency, so that the game shines through
	// the background while text and buttons stay opaque.
	void render_window()
	{
		redraw_needed = false;
		hover_areas.clear();
		if (create_buffer({to_pixels(menu_width), to_pixels(menu_height())}))
		{
			draw_surface(buffer.context, buffer.pixels, buffer.size);
			show_buffer(nullptr);
		}
	}

	// Redraws only the controls that the mouse has left or reached and changed values. The game waits
	// while the menu is drawn, and drawing all of it would make the mouse jerky.
	void render_hover_areas()
	{
		if (!buffer.bitmap || buffer.size.cx != to_pixels(menu_width) || buffer.size.cy != to_pixels(menu_height()))
		{
			render_window();
			return;
		}
		const RECT window{0, 0, buffer.size.cx, buffer.size.cy};
		RECT changed{};
		for (const RectF &area : hover_areas)
		{
			const RECT pixels{static_cast<LONG>(std::floor(area.X * scale)), static_cast<LONG>(std::floor(area.Y * scale)),
				static_cast<LONG>(std::ceil(area.GetRight() * scale)), static_cast<LONG>(std::ceil(area.GetBottom() * scale))};
			RECT part{};
			if (IntersectRect(&part, &pixels, &window))
			{
				draw_surface(buffer.context, buffer.pixels, buffer.size, &part);
				UnionRect(&changed, &changed, &part);
			}
		}
		hover_areas.clear();
		if (!IsRectEmpty(&changed))
		{
			show_buffer(&changed);
		}
	}

	// --- Input --------------------------------------------------------------

	void drag_window(const LPARAM lparam)
	{
		POINT position{GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
		RECT monitor{};
		RECT current{};
		if (!ClientToScreen(menu_window, &position) || !read_game_monitor(monitor) || !GetWindowRect(menu_window, &current))
		{
			return;
		}
		position.x -= drag_point.x;
		position.y -= drag_point.y;
		position = limit_to_monitor(position, current.right - current.left, current.bottom - current.top, monitor);
		if ((position.x != current.left || position.y != current.top)
			&& SetWindowPos(menu_window, nullptr, position.x, position.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE))
		{
			dragged = true;
		}
	}

	// Saves the new position if the menu was moved.
	void finish_drag()
	{
		if (!dragging)
		{
			return;
		}
		dragging = false;
		RECT monitor{};
		RECT current{};
		if (dragged && read_game_monitor(monitor) && GetWindowRect(menu_window, &current))
		{
			settings::values options = current_state.options;
			options.menu_position = {false, current.left - monitor.left, current.top - monitor.top};
			request_settings_change(options);
		}
	}

	void select_tab(const tab new_tab)
	{
		active_tab = new_tab;
		wheel_remainder = 0;
		leave_time_input();
		stop_hotkey_capture();
		refresh();
	}

	bool is_menu_open()
	{
		return menu_window && IsWindowVisible(menu_window);
	}

	void hide_window(const HWND window)
	{
		ShowWindow(window, SW_HIDE);
		// Rarely, Windows reports success although the window is still visible.
		for (int attempt = 0; window && IsWindowVisible(window) && attempt < 10; ++attempt)
		{
			SetWindowPos(window, nullptr, 0, 0, 0, 0,
				SWP_HIDEWINDOW | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
		}
	}

	void hide()
	{
		stop_hotkey_capture();
		finish_drag();
		held_control = vehicle::no_control;
		for (const page *const item : pages)
		{
			item->close();
		}
		game_input::stop_driving();
		// The menu can be closed with its hotkey while a mouse button is held. The first
		// click after opening it again would be lost otherwise.
		if (GetCapture() == menu_window)
		{
			ReleaseCapture();
		}
		hide_window(menu_window);
		// Returns the focus to the game.
		hide_window(focus_window);
		release_mouse();
	}

	void activate_control(const int id)
	{
		switch (id)
		{
		case control_none:
			break;
		case control_close:
			hide();
			break;
		case control_tab_info:
			select_tab(tab::info);
			break;
		case control_tab_weather:
			select_tab(tab::weather);
			break;
		case control_tab_refuel:
			select_tab(tab::refuel);
			break;
		case control_tab_repair:
			select_tab(tab::repair);
			break;
		case control_tab_vehicle:
			select_tab(tab::vehicle);
			break;
		case control_tab_tuning:
			select_tab(tab::tuning);
			break;
		case control_tab_graphics:
			select_tab(tab::graphics);
			break;
		case control_tab_gameplay:
			select_tab(tab::gameplay);
			break;
		case control_tab_jobs:
			select_tab(tab::jobs);
			break;
		case control_tab_settings:
			select_tab(tab::settings);
			break;
		default:
			active_page().activate(id);
			break;
		}
	}

	// Closes the menu when Escape is released. Closing it earlier would return the
	// focus to the game while the key is still down, and the game would react to it.
	bool handle_escape(const UINT message, const WPARAM wparam, const LPARAM lparam)
	{
		if (wparam != VK_ESCAPE)
		{
			return false;
		}
		if (message == WM_KEYDOWN)
		{
			const bool repeated = (lparam & (1 << 30)) != 0;
			if (!repeated)
			{
				escape_pressed = true;
			}
			return true;
		}
		if (message == WM_KEYUP)
		{
			if (escape_pressed)
			{
				escape_pressed = false;
				if (planner::is_open())
				{
					planner::close();
				}
				else if (designer::is_open())
				{
					designer::close();
				}
				else
				{
					hide();
				}
			}
			return true;
		}
		return false;
	}

	// A text or a key is entered at the moment.
	bool is_input_focused()
	{
		return time_input_focused || capturing_hotkey || planner::is_typing();
	}

	// Handles the messages of both windows. The menu receives the mouse, the focus window
	// the keyboard.
	LRESULT CALLBACK window_proc(const HWND window, const UINT message, const WPARAM wparam, const LPARAM lparam)
	{
		// Keys that are released must always reach the game, they may have been pressed before.
		if ((message == WM_KEYDOWN || message == WM_SYSKEYDOWN) && menu::is_typing())
		{
			if (is_input_focused())
			{
				typed_key = static_cast<int>(wparam);
			}
		}
		// Escape and Alt+F4 only close the menu and not the game.
		else if ((message == WM_KEYDOWN || message == WM_KEYUP || message == WM_SYSKEYDOWN || message == WM_SYSKEYUP)
			&& wparam != VK_ESCAPE && (wparam != VK_F4 || message == WM_KEYDOWN || message == WM_KEYUP))
		{
			game_input::forward_key(message, wparam, lparam);
		}
		if (capturing_hotkey && (message == WM_KEYDOWN || message == WM_SYSKEYDOWN))
		{
			const bool repeated = (lparam & (1 << 30)) != 0;
			if (!repeated)
			{
				capture_hotkey(static_cast<int>(wparam));
			}
			return 0;
		}
		switch (message)
		{
		case WM_SYSKEYDOWN:
		case WM_SYSKEYUP:
			// Alt and F10 would activate the window menu, which blocks the game.
			return wparam == VK_F4 ? DefWindowProcW(window, message, wparam, lparam) : 0;
		case WM_SYSCHAR:
			return 0;
		case WM_CHAR:
			if (planner::is_typing())
			{
				planner::type(static_cast<wchar_t>(wparam));
				return 0;
			}
			active_page().type(static_cast<wchar_t>(wparam));
			return 0;
		case WM_KEYDOWN:
		case WM_KEYUP:
			if (handle_escape(message, wparam, lparam))
			{
				return 0;
			}
			return DefWindowProcW(window, message, wparam, lparam);
		case WM_ACTIVATEAPP:
			if (!wparam && is_menu_open())
			{
				// The other program must not control the truck, and the mouse must not be
				// confined to the game there.
				game_input::stop_driving();
				ClipCursor(nullptr);
			}
			return 0;
		case WM_SHOWWINDOW:
			// Windows hides and shows the menu together with the game if it is minimized.
			// The menu is not updated in the meantime.
			outdated = outdated || lparam == SW_PARENTOPENING;
			return DefWindowProcW(window, message, wparam, lparam);
		case WM_ACTIVATE:
			escape_pressed = false;
			held_control = vehicle::no_control;
			active_page().release();
			stop_hotkey_capture();
			return DefWindowProcW(window, message, wparam, lparam);
		case WM_MOUSEACTIVATE:
			SetForegroundWindow(focus_window);
			return MA_NOACTIVATE;
		case WM_MOUSEMOVE:
		{
			TRACKMOUSEEVENT track{};
			track.cbSize = sizeof(track);
			track.dwFlags = TME_LEAVE;
			track.hwndTrack = window;
			TrackMouseEvent(&track);
			if (dragging)
			{
				drag_window(lparam);
				return 0;
			}
			if (active_page().hold(pressed_control, lparam, false))
			{
				return 0;
			}
			set_hovered_control(control_at(lparam));
			return 0;
		}
		case WM_MOUSELEAVE:
			set_hovered_control(control_none);
			return 0;
		case WM_LBUTTONDOWN:
			SetFocus(focus_window);
			stop_hotkey_capture();
			pressed_control = control_at(lparam);
			SetCapture(window);
			if (pressed_control == control_none && GET_Y_LPARAM(lparam) < title_bar_height * scale)
			{
				dragging = true;
				dragged = false;
				drag_point = {GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
			}
			active_page().hold(pressed_control, lparam, true);
			redraw_needed = true;
			return 0;
		case WM_LBUTTONUP:
		{
			finish_drag();
			const int released_control = control_at(lparam);
			const int clicked_control = released_control == pressed_control ? released_control : control_none;
			pressed_control = control_none;
			active_page().release();
			ReleaseCapture();
			redraw_needed = true;
			activate_control(clicked_control);
			return 0;
		}
		case WM_MOUSEWHEEL:
		{
			if (planner::is_open())
			{
				planner::scroll(GET_WHEEL_DELTA_WPARAM(wparam));
				return 0;
			}
			if (designer::is_open())
			{
				// The menu is covered.
				return 0;
			}
			POINT position{GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
			ScreenToClient(menu_window, &position);
			active_page().scroll(position.x / scale, position.y / scale, GET_WHEEL_DELTA_WPARAM(wparam));
			return 0;
		}
		case WM_CAPTURECHANGED:
			finish_drag();
			pressed_control = control_none;
			return 0;
		case WM_SETCURSOR:
			show_menu_cursor();
			return TRUE;
		case WM_CLOSE:
			hide();
			return 0;
		case WM_DESTROY:
			if (window == focus_window)
			{
				focus_window = nullptr;
				return 0;
			}
			game_input::stop_driving();
			release_mouse();
			menu_window = nullptr;
			return 0;
		default:
			return DefWindowProcW(window, message, wparam, lparam);
		}
	}

	void destroy_windows()
	{
		if (menu_window)
		{
			DestroyWindow(menu_window);
		}
		if (focus_window)
		{
			DestroyWindow(focus_window);
		}
	}

	bool create_windows()
	{
		const HINSTANCE instance = GetModuleHandleW(nullptr);
		if (!gdiplus_token)
		{
			const Gdiplus::GdiplusStartupInput startup_input;
			if (Gdiplus::GdiplusStartup(&gdiplus_token, &startup_input, nullptr) != Gdiplus::Ok)
			{
				gdiplus_token = 0;
				log_error("TruckerToolbox failed to start GDI+.");
				return false;
			}
		}
		if (!create_text_resources())
		{
			return false;
		}
		if (!window_class_registered)
		{
			menu_cursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
			WNDCLASSW window_class{};
			window_class.lpfnWndProc = window_proc;
			window_class.hInstance = instance;
			window_class.hCursor = menu_cursor;
			window_class.lpszClassName = window_class_name;
			if (!RegisterClassW(&window_class))
			{
				log_error("TruckerToolbox failed to register its menu window.");
				return false;
			}
			window_class_registered = true;
		}

		// A window that is owned by the game is always above it, but not above other
		// programs, and has no button in the taskbar.
		menu_window = CreateWindowExW(WS_EX_LAYERED | WS_EX_NOACTIVATE, window_class_name, L"TruckerToolbox", WS_POPUP,
			0, 0, 1, 1, game_window, nullptr, instance, nullptr);
		if (!menu_window)
		{
			log_error("TruckerToolbox failed to create its menu window.");
			return false;
		}
		// A layered window without content is invisible. The mouse reaches the windows below it.
		focus_window = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT, window_class_name, L"TruckerToolbox", WS_POPUP,
			0, 0, 1, 1, game_window, nullptr, instance, nullptr);
		if (!focus_window)
		{
			log_error("TruckerToolbox failed to create its focus window.");
			destroy_windows();
			return false;
		}
		return true;
	}
}

namespace menu_ui
{
	REAL menu_height()
	{
		// The height is the same for all tabs.
		REAL lowest = 0;
		for (const page *const item : pages)
		{
			lowest = item->bottom() > lowest ? item->bottom() : lowest;
		}
		return lowest + footer_height;
	}

	void set_hovered_control(const int id)
	{
		if (hovered_control == id)
		{
			return;
		}
		for (const control &item : controls)
		{
			if (item.id == hovered_control || item.id == id)
			{
				hover_areas.push_back(area_of(item));
			}
		}
		for (const int changed : {hovered_control, id})
		{
			if (active_page().has_tooltip(changed))
			{
				hover_areas.push_back(active_page().tooltip_area(changed));
			}
		}
		hovered_control = id;
	}

	void refresh()
	{
		rebuild_controls();
		redraw_needed = true;
	}
}

namespace menu
{
	void initialize(const log_function log)
	{
		log_message = log;
		game_window = nullptr;
		current_state = state();
		pending_request = request();
		held_control = vehicle::no_control;
		active_tab = tab::info;
		for (const page *const item : pages)
		{
			item->initialize();
		}
	}

	void shutdown()
	{
		designer::shutdown();
		planner::shutdown();
		destroy_windows();
		if (window_class_registered)
		{
			if (UnregisterClassW(window_class_name, GetModuleHandleW(nullptr)))
			{
				window_class_registered = false;
			}
			else
			{
				log_error("TruckerToolbox failed to unregister its menu window.");
			}
		}
		release_text_resources();
		release_buffer();
		if (gdiplus_token)
		{
			Gdiplus::GdiplusShutdown(gdiplus_token);
			gdiplus_token = 0;
		}
		log_message = nullptr;
		game_window = nullptr;
	}

	void toggle()
	{
		if (is_visible())
		{
			hide();
			return;
		}

		const HWND foreground_window = GetForegroundWindow();
		if (foreground_window && foreground_window != menu_window && foreground_window != focus_window)
		{
			game_window = foreground_window;
		}
		if (!menu_window || !focus_window || GetWindow(menu_window, GW_OWNER) != game_window)
		{
			destroy_windows();
		}
		if (!menu_window && !create_windows())
		{
			return;
		}
		if (!place_window())
		{
			return;
		}
		hovered_control = control_none;
		pressed_control = control_none;
		wheel_remainder = 0;
		for (const page *const item : pages)
		{
			item->open();
		}
		select_tab(active_tab);
		render_window();
		ShowWindow(focus_window, SW_SHOWNOACTIVATE);
		ShowWindow(menu_window, SW_SHOWNOACTIVATE);
		activate_mouse();
		SetForegroundWindow(focus_window);
	}

	bool is_visible()
	{
		return is_menu_open();
	}

	bool is_widget_tab_visible()
	{
		return is_menu_open() && active_tab == tab::graphics && are_widgets_selected();
	}

	HWND window()
	{
		return menu_window;
	}

	HWND focus()
	{
		return focus_window;
	}

	HWND game()
	{
		return game_window;
	}

	int held_vehicle_control()
	{
		return held_control;
	}

	bool is_capturing_hotkey()
	{
		return capturing_hotkey;
	}

	bool are_hotkeys_visible()
	{
		return is_menu_open() && active_tab == tab::settings && are_hotkeys_selected();
	}

	bool is_typing()
	{
		if (is_input_focused())
		{
			return true;
		}
		// The game must not react to the key that has finished the input.
		if (typed_key != 0 && (GetAsyncKeyState(typed_key) & 0x8000) == 0)
		{
			typed_key = 0;
		}
		return typed_key != 0;
	}

	bool is_job_planner_open()
	{
		return planner::is_open();
	}

	void resume_job_planner(const map_selection::result &place)
	{
		select_tab(tab::jobs);
		planner::resume(game_window, focus_window, place);
	}

	void update(const state &latest_state)
	{
		state new_state = latest_state;
		const bool lapse_continues = current_state.time_lapse_active && new_state.time_lapse_active;
		const bool refueling_continues = current_state.refueling.active && new_state.refueling.active;
		const bool wait = is_visible() && GetTickCount64() - lapse_drawn < lapse_redraw_interval;
		if (lapse_continues && wait)
		{
			new_state.minute_of_day = current_state.minute_of_day;
			new_state.time_lapse_seconds = current_state.time_lapse_seconds;
		}
		// The other tabs do not show the fuel and the money.
		if (refueling_continues && is_visible() && (wait || active_tab != tab::refuel))
		{
			new_state.refueling.progress = current_state.refueling.progress;
			new_state.fuel_amount = current_state.fuel_amount;
			new_state.money = current_state.money;
		}
		if (!wait)
		{
			lapse_drawn = GetTickCount64();
		}
		const bool changed = outdated || new_state.supported != current_state.supported
			|| new_state.time_available != current_state.time_available
			|| new_state.time_changeable != current_state.time_changeable
			|| new_state.minute_of_day != current_state.minute_of_day
			|| new_state.sleep_supported != current_state.sleep_supported
			|| new_state.time_lapse_supported != current_state.time_lapse_supported
			|| new_state.time_lapse_active != current_state.time_lapse_active
			|| new_state.time_lapse_target != current_state.time_lapse_target
			|| new_state.time_lapse_skippable != current_state.time_lapse_skippable
			|| new_state.time_lapse_seconds != current_state.time_lapse_seconds
			|| new_state.environment_available != current_state.environment_available
			|| new_state.weather != current_state.weather
			|| new_state.snow_supported != current_state.snow_supported
			|| new_state.snowing != current_state.snowing
			|| new_state.temperature_available != current_state.temperature_available
			|| new_state.temperature != current_state.temperature
			|| new_state.skybox_index != current_state.skybox_index
			|| new_state.skybox_count != current_state.skybox_count
			|| new_state.fuel_supported != current_state.fuel_supported
			|| new_state.fuel_available != current_state.fuel_available
			|| new_state.fuel_amount != current_state.fuel_amount
			|| new_state.fuel_capacity != current_state.fuel_capacity
			|| new_state.refueling.active != current_state.refueling.active
			|| new_state.refueling.progress != current_state.refueling.progress
			|| new_state.money_available != current_state.money_available
			|| new_state.money != current_state.money
			|| new_state.electric != current_state.electric
			|| new_state.wear != current_state.wear
			|| new_state.damage != current_state.damage
			|| new_state.truck_available != current_state.truck_available
			|| new_state.trailer_count != current_state.trailer_count
			|| new_state.cargo_loaded != current_state.cargo_loaded
			|| new_state.cargo_name != current_state.cargo_name
			|| new_state.repair_supported != current_state.repair_supported
			|| new_state.protection_supported != current_state.protection_supported
			|| new_state.workshop_supported != current_state.workshop_supported
			|| new_state.workshop_available != current_state.workshop_available
			|| new_state.walking_supported != current_state.walking_supported
			|| new_state.walking != current_state.walking
			|| new_state.leaving_available != current_state.leaving_available
			|| new_state.standing_supported != current_state.standing_supported
			|| new_state.standing != current_state.standing
			|| new_state.standing_possible != current_state.standing_possible
			|| new_state.game != current_state.game
			|| new_state.units != current_state.units
			|| new_state.currencies_loaded != current_state.currencies_loaded
			|| new_state.vehicle_type != current_state.vehicle_type
			|| new_state.vehicle_supported != current_state.vehicle_supported
			|| new_state.truck_configured != current_state.truck_configured
			|| new_state.trailer_connected != current_state.trailer_connected
			|| new_state.truck_axle_liftable != current_state.truck_axle_liftable
			|| new_state.trailer_axle_liftable != current_state.trailer_axle_liftable
			|| new_state.truck_axle_lifted != current_state.truck_axle_lifted
			|| new_state.trailer_axle_lifted != current_state.trailer_axle_lifted
			|| new_state.differential_locked != current_state.differential_locked
			|| !(new_state.lights == current_state.lights)
			|| new_state.auxiliary_lights_supported != current_state.auxiliary_lights_supported
			|| new_state.wipers_supported != current_state.wipers_supported
			|| !(new_state.wipers == current_state.wipers)
			|| new_state.tuning_supported != current_state.tuning_supported
			|| !(new_state.engine == current_state.engine)
			|| new_state.engine_speeds != current_state.engine_speeds
			|| new_state.gearbox_supported != current_state.gearbox_supported
			|| !(new_state.gearbox == current_state.gearbox)
			|| new_state.cruising_speed != current_state.cruising_speed
			|| new_state.axle_presets != current_state.axle_presets
			|| !(new_state.shifting == current_state.shifting)
			|| new_state.single_gear != current_state.single_gear
			|| new_state.response_supported != current_state.response_supported
			|| !(new_state.turbo == current_state.turbo)
			|| !(new_state.shift_time == current_state.shift_time)
			|| new_state.grip_supported != current_state.grip_supported
			|| !(new_state.grip == current_state.grip)
			|| new_state.suspension_supported != current_state.suspension_supported
			|| new_state.bus_lowering_supported != current_state.bus_lowering_supported
			|| !(new_state.suspension == current_state.suspension)
			|| new_state.vegetation_supported != current_state.vegetation_supported
			|| !(new_state.vegetation == current_state.vegetation)
			|| new_state.mirrors_supported != current_state.mirrors_supported
			|| new_state.mirrors_available != current_state.mirrors_available
			|| new_state.mirror_widgets_supported != current_state.mirror_widgets_supported
			|| new_state.mirror_widgets_available != current_state.mirror_widgets_available
			|| new_state.reversing_camera_supported != current_state.reversing_camera_supported
			|| new_state.reversing_display_missing != current_state.reversing_display_missing
			|| new_state.navigation_supported != current_state.navigation_supported
			|| new_state.navigation_available != current_state.navigation_available
			|| new_state.map_zoom_supported != current_state.map_zoom_supported
			|| !(new_state.map_zoom == current_state.map_zoom)
			|| new_state.map_colors_supported != current_state.map_colors_supported
			|| !(new_state.map_colors == current_state.map_colors)
			|| new_state.headlights_supported != current_state.headlights_supported
			|| !(new_state.headlights == current_state.headlights)
			|| new_state.daytime_lights_supported != current_state.daytime_lights_supported
			|| !(new_state.daytime_lights == current_state.daytime_lights)
			|| new_state.ambient_lights_supported != current_state.ambient_lights_supported
			|| !(new_state.ambient_lights == current_state.ambient_lights)
			|| new_state.beacons_supported != current_state.beacons_supported
			|| !(new_state.beacons == current_state.beacons)
			|| new_state.matrix_lights_supported != current_state.matrix_lights_supported
			|| !(new_state.matrix_lights == current_state.matrix_lights)
			|| new_state.cornering_lights_supported != current_state.cornering_lights_supported
			|| !(new_state.cornering_lights == current_state.cornering_lights)
			|| new_state.widget_failed != current_state.widget_failed
			|| new_state.navi_supported != current_state.navi_supported
			|| new_state.widget_view_supported != current_state.widget_view_supported
			|| new_state.barriers_supported != current_state.barriers_supported
			|| new_state.map_mode_supported != current_state.map_mode_supported
			|| new_state.road_blocks_supported != current_state.road_blocks_supported
			|| new_state.toll_gates_supported != current_state.toll_gates_supported
			|| new_state.rewards_supported != current_state.rewards_supported
			|| !(new_state.rewards == current_state.rewards)
			|| new_state.passengers_supported != current_state.passengers_supported
			|| !(new_state.passengers == current_state.passengers)
			|| new_state.drunk_passengers_supported != current_state.drunk_passengers_supported
			|| new_state.traffic_supported != current_state.traffic_supported
			|| !(new_state.traffic == current_state.traffic)
			|| new_state.road_events_supported != current_state.road_events_supported
			|| new_state.jobs_supported != current_state.jobs_supported
			|| new_state.market_jobs_supported != current_state.market_jobs_supported
			|| new_state.bus_jobs_supported != current_state.bus_jobs_supported
			|| new_state.car_jobs_supported != current_state.car_jobs_supported
			|| new_state.car_rewards_supported != current_state.car_rewards_supported
			|| new_state.coaches_missing != current_state.coaches_missing
			|| new_state.options != current_state.options
			|| new_state.settings_saved != current_state.settings_saved;
		const bool moved = new_state.options.menu_position != current_state.options.menu_position;
		for (const page *const item : pages)
		{
			item->change_state(new_state);
		}
		current_state = new_state;
		if (!is_visible())
		{
			return;
		}

		if (changed)
		{
			if (moved || outdated)
			{
				place_window(!moved);
			}
			for (const page *const item : pages)
			{
				item->follow_state();
			}
			refresh();
			outdated = false;
		}
		if (held_control != vehicle::no_control
			&& (!is_left_button_down() || !is_vehicle_control_available(held_control)))
		{
			held_control = vehicle::no_control;
			redraw_needed = true;
		}
		repeat_step();
		for (const page *const item : pages)
		{
			item->update();
		}
		if (redraw_needed)
		{
			render_window();
		}
		else if (!hover_areas.empty())
		{
			render_hover_areas();
		}
		// The mouse belongs to the other program if the user has switched to one.
		DWORD process = 0;
		GetWindowThreadProcessId(GetForegroundWindow(), &process);
		if (process == GetCurrentProcessId())
		{
			keep_cursor_unclipped();
			show_menu_cursor();
		}
	}

	request take_request()
	{
		const request result = pending_request;
		pending_request = request();
		return result;
	}
}
