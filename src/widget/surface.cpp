#include "widget/surface.h"

#include <algorithm>

window_surface::~window_surface()
{
	release();
}

void window_surface::release()
{
	if (previous_bitmap)
	{
		SelectObject(context, previous_bitmap);
	}
	if (bitmap)
	{
		DeleteObject(bitmap);
	}
	if (context)
	{
		DeleteDC(context);
	}
	context = nullptr;
	bitmap = nullptr;
	previous_bitmap = nullptr;
	bits = nullptr;
	current_size = {};
}

bool window_surface::resize(const SIZE &new_size)
{
	if (bitmap && current_size.cx == new_size.cx && current_size.cy == new_size.cy)
	{
		return true;
	}
	release();
	BITMAPINFO info{};
	info.bmiHeader.biSize = sizeof(info.bmiHeader);
	info.bmiHeader.biWidth = new_size.cx;
	info.bmiHeader.biHeight = -new_size.cy;
	info.bmiHeader.biPlanes = 1;
	info.bmiHeader.biBitCount = 32;
	info.bmiHeader.biCompression = BI_RGB;
	void *memory = nullptr;
	context = CreateCompatibleDC(nullptr);
	bitmap = CreateDIBSection(nullptr, &info, DIB_RGB_COLORS, &memory, nullptr, 0);
	if (!context || !bitmap)
	{
		release();
		return false;
	}
	previous_bitmap = SelectObject(context, bitmap);
	bits = static_cast<std::uint32_t *>(memory);
	current_size = new_size;
	return true;
}

void window_surface::clear(const std::uint32_t pixel)
{
	GdiFlush();
	std::fill(bits, bits + static_cast<std::size_t>(current_size.cx) * current_size.cy, pixel);
}

bool window_surface::show(const HWND window, const POINT *const position) const
{
	POINT source{0, 0};
	SIZE window_size = current_size;
	BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
	POINT target = position ? *position : POINT{};
	return UpdateLayeredWindow(window, nullptr, position ? &target : nullptr, &window_size, context, &source, 0, &blend,
		ULW_ALPHA) != FALSE;
}
