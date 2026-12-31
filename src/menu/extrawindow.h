#pragma once

#include "menu/drawing.h"
#include "widget/surface.h"

#include <functional>

namespace menu_ui
{
	// A window of its own above the menu, for what is too large for a tab. It has the look of the menu, and is closed
	// together with it.
	class extra_window
	{
	public:
		// The size is in logical pixels, as in the menu.
		extra_window(const wchar_t *const class_name, const REAL width, const REAL height, const WNDPROC procedure)
			: class_name(class_name), width(width), height(height), procedure(procedure)
		{
		}

		// Shows the window in the middle of the monitor of the game, and not larger than it. The function draws it.
		bool open(HWND game, HWND focus, void (*render)());
		void close();
		// The plugin is unloaded.
		void shutdown();

		bool is_open() const
		{
			return window != nullptr;
		}

		HWND game_window() const
		{
			return game;
		}

		// The size of a logical pixel.
		REAL scale() const
		{
			return pixel_scale;
		}

		Gdiplus::PointF to_layout(LPARAM position) const;

		// Handles the messages that do not depend on the content. Returns false for the other ones.
		bool handle_message(HWND target, UINT message, LRESULT &result);
		// Moves the window with the mouse, which holds it at the given point.
		void move(LPARAM position, const POINT &held) const;

		window_surface surface;
		void draw_layer(const std::function<void(Graphics &graphics)> &draw);
		void draw_background(Graphics &graphics, const wchar_t *title) const;
		bool show() const;

	private:
		bool create();
		bool place();

		const wchar_t *class_name;
		REAL width;
		REAL height;
		WNDPROC procedure;
		HWND window = nullptr;
		HWND game = nullptr;
		HWND focus = nullptr;
		bool class_registered = false;
		REAL pixel_scale = 1;
	};

	void draw_close_button(Graphics &graphics, const control &item);

	// The drawing functions of the menu use the scale and the controls of the menu window. They use the ones of another
	// window as long as this object exists.
	class drawing_context
	{
	public:
		drawing_context(REAL new_scale, int hovered, int pressed);
		~drawing_context();
		drawing_context(const drawing_context &) = delete;
		drawing_context &operator=(const drawing_context &) = delete;

	private:
		REAL previous_scale;
		int previous_hovered;
		int previous_pressed;
	};
}
