#pragma once

#include "widget/painter.h"

#include <Windows.h>

// The picture of a window with transparent pixels.
class window_surface
{
public:
	window_surface() = default;
	~window_surface();
	window_surface(const window_surface &) = delete;
	window_surface &operator=(const window_surface &) = delete;

	// The content is kept if the size does not change.
	bool resize(const SIZE &new_size);
	void release();
	// Fills everything with the same pixel.
	void clear(std::uint32_t pixel);
	// Shows the picture in the window, which gets its size. The position is not changed without one.
	bool show(HWND window, const POINT *position = nullptr) const;

	HDC device() const
	{
		return context;
	}

	const SIZE &size() const
	{
		return current_size;
	}

	widget::canvas pixels() const
	{
		return {bits, current_size.cx, current_size.cy};
	}

private:
	HDC context = nullptr;
	HBITMAP bitmap = nullptr;
	HGDIOBJ previous_bitmap = nullptr;
	std::uint32_t *bits = nullptr;
	SIZE current_size{};
};
