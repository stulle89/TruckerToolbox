#pragma once

#include "menu/common.h"

#include <dwrite.h>

#include <functional>

// Shapes, texts and buttons that look the same in the whole menu. Shapes are drawn with GDI+,
// text with DirectWrite, because GDI+ cannot smooth text well on a transparent surface.
namespace menu_ui
{
	void add_rounded_rectangle(Gdiplus::GraphicsPath &path, const RectF &bounds, REAL radius);
	void fill_rounded(Graphics &graphics, const RectF &bounds, REAL radius, const Color &fill);
	void fill_rounded(Graphics &graphics, const RectF &bounds, REAL radius, const Color &fill, const Color &border,
		REAL border_width = 1);
	// Fills the part of a panel that belongs to the tile and keeps the rounded corners
	// of the panel.
	void fill_tile(Graphics &graphics, const RectF &panel, const RectF &part, const Color &color);
	void draw_dot(Graphics &graphics, const Gdiplus::PointF &center, REAL radius, const Color &color);
	// The handle of a slider that is filled up to its value.
	void draw_slider_handle(Graphics &graphics, const Gdiplus::PointF &center, bool active);
	// A vertical line that marks a standard value of a slider.
	void draw_slider_mark(Graphics &graphics, const RectF &bar, REAL position);
	// Text is collected and drawn on top of all shapes.
	void draw_text(const wchar_t *text, const RectF &bounds, REAL size, const Color &color, bool semibold = false,
		DWRITE_TEXT_ALIGNMENT alignment = DWRITE_TEXT_ALIGNMENT_LEADING);
	REAL measure_text(const wchar_t *text, REAL size, bool semibold);
	Color button_color(const control &item, bool selected = false);
	constexpr REAL switch_width = 46;
	constexpr REAL switch_height = 24;
	// A name with a switch at the right edge, which has the given colors while it is on.
	void draw_switch(Graphics &graphics, const control &item, const wchar_t *text, bool active, const Color &fill,
		const Color &hover_fill);
	void draw_section_label(const wchar_t *text, REAL top);
	void draw_button(Graphics &graphics, const control &item, const wchar_t *text, bool selected = false);
	// The same with a symbol in front of the text, in the color of the text. The symbol is about 20 units high, around the origin.
	void draw_symbol_button(Graphics &graphics, const control &item, const wchar_t *text,
		const std::function<void(const Color &)> &draw_symbol);
	// A tab with a symbol in front of its text. The symbol is about 20 units high, around the origin.
	void draw_symbol_tab(Graphics &graphics, const control &item, const wchar_t *text, bool active,
		const std::function<void()> &draw_symbol);
	// The explanation of a control: a heading and further lines below it.
	constexpr int tooltip_lines = 3;
	constexpr REAL tooltip_line_height = 16;
	constexpr REAL tooltip_padding = 8;
	constexpr REAL tooltip_height = tooltip_lines * tooltip_line_height + 2 * tooltip_padding;
	// The box is as wide as its text, within the area and if possible centered below the control.
	void draw_tooltip_box(Graphics &graphics, const RectF &area, int id, const wchar_t *const (&lines)[tooltip_lines]);
	// The same for windows that are already scaled. The box is below or above the center, within the area.
	void draw_tooltip_box(Graphics &graphics, const RectF &area, REAL center, const wchar_t *const *lines, int count);
	// An i in a circle.
	void draw_info_symbol(Graphics &graphics, const Gdiplus::PointF &center, const Color &color);
	// A card with its heading and a hint above it. Returns false if the card only shows the reason why its
	// values are not available.
	bool draw_card(Graphics &graphics, const RectF &card, const wchar_t *heading, const wchar_t *hint, bool available,
		const wchar_t *reason);
	// A line with an information symbol in front of it, centered or at the right edge.
	void draw_notice(Graphics &graphics, const wchar_t *text, REAL top, bool trailing = false);
	void draw_notice(Graphics &graphics, const wchar_t *text, const RectF &area, bool trailing = false);
	// The same with a red warning sign.
	void draw_warning(Graphics &graphics, const wchar_t *text, REAL top);
	// The section with the button for the workshop of the game, which several tabs have. The top is the one of its heading.
	void add_workshop_control(REAL top);
	void draw_workshop(Graphics &graphics, REAL top);
	void draw_workshop_button(Graphics &graphics, const control &item);
	bool create_text_resources();
	void release_text_resources();
	// Only the given part is changed, or everything without one.
	void draw_collected_text(HDC target, const SIZE &size, const RECT *part = nullptr);
}
