#include "menu/extrawindow.h"

#include <windowsx.h>

#include <algorithm>

namespace menu_ui
{
	bool extra_window::open(const HWND game_window, const HWND focus_window, void (*const render)())
	{
		game = game_window;
		focus = focus_window;
		if (!create() || !place())
		{
			close();
			return false;
		}
		render();
		ShowWindow(window, SW_SHOWNOACTIVATE);
		return true;
	}

	void extra_window::close()
	{
		if (window)
		{
			DestroyWindow(window);
		}
		surface.release();
	}

	void extra_window::shutdown()
	{
		close();
		if (class_registered && UnregisterClassW(class_name, GetModuleHandleW(nullptr)))
		{
			class_registered = false;
		}
	}

	bool extra_window::create()
	{
		const HINSTANCE instance = GetModuleHandleW(nullptr);
		if (!class_registered)
		{
			WNDCLASSW window_class{};
			window_class.lpfnWndProc = procedure;
			window_class.hInstance = instance;
			window_class.lpszClassName = class_name;
			class_registered = RegisterClassW(&window_class) != 0;
		}
		// New windows are above the other ones of the game, so also above the menu.
		window = class_registered ? CreateWindowExW(WS_EX_LAYERED | WS_EX_NOACTIVATE, class_name, L"TruckerToolbox",
			WS_POPUP, 0, 0, 1, 1, game, nullptr, instance, nullptr) : nullptr;
		return window != nullptr;
	}

	bool extra_window::place()
	{
		MONITORINFO monitor{};
		monitor.cbSize = sizeof(monitor);
		if (!GetMonitorInfoW(MonitorFromWindow(game, MONITOR_DEFAULTTOPRIMARY), &monitor))
		{
			return false;
		}
		const RECT &area = monitor.rcMonitor;
		constexpr REAL largest_part = 0.95f;
		const UINT dpi = GetDpiForWindow(game);
		pixel_scale = (std::min)({dpi ? dpi / 96.0f : 1.0f, (area.right - area.left) * largest_part / width,
			(area.bottom - area.top) * largest_part / height});
		const SIZE size{static_cast<LONG>(width * pixel_scale + 0.5f), static_cast<LONG>(height * pixel_scale + 0.5f)};
		return surface.resize(size) && SetWindowPos(window, HWND_TOP, area.left + (area.right - area.left - size.cx) / 2,
			area.top + (area.bottom - area.top - size.cy) / 2, size.cx, size.cy, SWP_NOACTIVATE);
	}

	Gdiplus::PointF extra_window::to_layout(const LPARAM position) const
	{
		return {GET_X_LPARAM(position) / pixel_scale, GET_Y_LPARAM(position) / pixel_scale};
	}

	bool extra_window::handle_message(const HWND target, const UINT message, LRESULT &result)
	{
		result = 0;
		switch (message)
		{
		case WM_MOUSEACTIVATE:
			SetForegroundWindow(focus);
			result = MA_NOACTIVATE;
			return true;
		case WM_SETCURSOR:
			SetCursor(LoadCursorW(nullptr, MAKEINTRESOURCEW(32512)));
			result = TRUE;
			return true;
		case WM_MOUSEMOVE:
		{
			TRACKMOUSEEVENT track{sizeof(TRACKMOUSEEVENT), TME_LEAVE, target, 0};
			TrackMouseEvent(&track);
			return false;
		}
		case WM_DESTROY:
			// Also happens together with the window of the game.
			window = nullptr;
			return true;
		default:
			return false;
		}
	}

	void extra_window::move(const LPARAM position, const POINT &held) const
	{
		POINT point{GET_X_LPARAM(position), GET_Y_LPARAM(position)};
		ClientToScreen(window, &point);
		SetWindowPos(window, nullptr, point.x - held.x, point.y - held.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
	}

	void extra_window::draw_layer(const std::function<void(Graphics &graphics)> &draw)
	{
		const widget::canvas target = surface.pixels();
		{
			Gdiplus::Bitmap picture(target.width, target.height, target.width * 4, PixelFormat32bppPARGB,
				reinterpret_cast<BYTE *>(target.pixels));
			Graphics graphics(&picture);
			graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
			graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
			graphics.ScaleTransform(pixel_scale, pixel_scale);
			draw(graphics);
		}
		draw_collected_text(surface.device(), surface.size());
		GdiFlush();
	}

	void extra_window::draw_background(Graphics &graphics, const wchar_t *const title) const
	{
		fill_rounded(graphics, RectF(0, 0, width, height), corner_radius, color_outline, color_field_border);
		draw_text(title, RectF(0, 8, width, 34), 19, color_text, true, DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	bool extra_window::show() const
	{
		return surface.show(window);
	}

	void draw_close_button(Graphics &graphics, const control &item)
	{
		Gdiplus::Pen pen(hovered_control == item.id ? color_text : color_muted, 3.2f);
		pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		const REAL x = item.bounds.X + 16;
		const REAL y = item.bounds.Y + 16;
		graphics.DrawLine(&pen, x - 6, y - 6, x + 6, y + 6);
		graphics.DrawLine(&pen, x - 6, y + 6, x + 6, y - 6);
	}

	drawing_context::drawing_context(const REAL new_scale, const int hovered, const int pressed)
		: previous_scale(menu_ui::scale), previous_hovered(hovered_control), previous_pressed(pressed_control)
	{
		menu_ui::scale = new_scale;
		hovered_control = hovered;
		pressed_control = pressed;
	}

	drawing_context::~drawing_context()
	{
		menu_ui::scale = previous_scale;
		hovered_control = previous_hovered;
		pressed_control = previous_pressed;
	}
}
