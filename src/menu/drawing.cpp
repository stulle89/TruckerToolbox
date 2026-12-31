#include "menu/drawing.h"

#include <d2d1.h>

#include <cmath>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")

using namespace menu_ui;

namespace
{
	struct text_item
	{
		std::wstring text;
		RectF bounds;
		REAL size;
		Color color;
		bool semibold;
		DWRITE_TEXT_ALIGNMENT alignment;
	};
	std::vector<text_item> text_items;
	ID2D1Factory *d2d_factory = nullptr;
	IDWriteFactory *dwrite_factory = nullptr;
	IDWriteRenderingParams *text_rendering = nullptr;
	ID2D1DCRenderTarget *text_target = nullptr;

	template <typename interface_type>
	void release(interface_type *&object)
	{
		if (object)
		{
			object->Release();
			object = nullptr;
		}
	}

	IDWriteTextLayout *create_text_layout(const text_item &item)
	{
		IDWriteTextFormat *format = nullptr;
		if (FAILED(dwrite_factory->CreateTextFormat(L"Segoe UI", nullptr,
				item.semibold ? DWRITE_FONT_WEIGHT_SEMI_BOLD : DWRITE_FONT_WEIGHT_NORMAL,
				DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, item.size, L"", &format)))
		{
			return nullptr;
		}
		format->SetTextAlignment(item.alignment);
		format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
		format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
		IDWriteTextLayout *layout = nullptr;
		dwrite_factory->CreateTextLayout(item.text.c_str(), static_cast<UINT32>(item.text.size()), format,
			item.bounds.Width, item.bounds.Height, &layout);
		format->Release();
		return layout;
	}
}

namespace menu_ui
{
	void add_rounded_rectangle(Gdiplus::GraphicsPath &path, const RectF &bounds, const REAL radius)
	{
		const REAL size = 2 * radius;
		path.AddArc(bounds.X, bounds.Y, size, size, 180, 90);
		path.AddArc(bounds.GetRight() - size, bounds.Y, size, size, 270, 90);
		path.AddArc(bounds.GetRight() - size, bounds.GetBottom() - size, size, size, 0, 90);
		path.AddArc(bounds.X, bounds.GetBottom() - size, size, size, 90, 90);
		path.CloseFigure();
	}

	void fill_rounded(Graphics &graphics, const RectF &bounds, const REAL radius, const Color &fill)
	{
		Gdiplus::GraphicsPath path;
		add_rounded_rectangle(path, bounds, radius);
		const Gdiplus::SolidBrush brush(fill);
		graphics.FillPath(&brush, &path);
	}

	void fill_rounded(Graphics &graphics, const RectF &bounds, const REAL radius, const Color &fill,
		const Color &border, const REAL border_width)
	{
		Gdiplus::GraphicsPath path;
		RectF inner = bounds;
		inner.Inflate(-border_width / 2, -border_width / 2);
		add_rounded_rectangle(path, inner, radius);
		const Gdiplus::SolidBrush brush(fill);
		const Gdiplus::Pen pen(border, border_width);
		graphics.FillPath(&brush, &path);
		graphics.DrawPath(&pen, &path);
	}

	void fill_tile(Graphics &graphics, const RectF &panel, const RectF &part, const Color &color)
	{
		const Gdiplus::GraphicsState before = graphics.Save();
		graphics.SetClip(part, Gdiplus::CombineModeIntersect);
		fill_rounded(graphics, panel, corner_radius, color);
		graphics.Restore(before);
	}

	void draw_dot(Graphics &graphics, const Gdiplus::PointF &center, const REAL radius, const Color &color)
	{
		const Gdiplus::SolidBrush brush(color);
		graphics.FillEllipse(&brush, center.X - radius, center.Y - radius, 2 * radius, 2 * radius);
	}

	void draw_slider_handle(Graphics &graphics, const Gdiplus::PointF &center, const bool active)
	{
		draw_dot(graphics, center, active ? 14.0f : 12.0f, color_outline);
		draw_dot(graphics, center, active ? 11.0f : 9.0f, color_highlight);
		draw_dot(graphics, center, 4, color_text);
	}

	void draw_slider_mark(Graphics &graphics, const RectF &bar, const REAL position)
	{
		const Gdiplus::SolidBrush mark(color_muted);
		graphics.FillRectangle(&mark, position - 1, bar.Y - 5, 2.0f, bar.Height + 10);
	}

	void release_text_resources()
	{
		release(text_target);
		release(text_rendering);
		release(dwrite_factory);
		release(d2d_factory);
	}

	bool create_text_resources()
	{
		if (text_target)
		{
			return true;
		}
		const D2D1_RENDER_TARGET_PROPERTIES properties = D2D1::RenderTargetProperties(
			D2D1_RENDER_TARGET_TYPE_SOFTWARE,
			D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96, 96);
		if (SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &d2d_factory))
			&& SUCCEEDED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
				reinterpret_cast<IUnknown **>(&dwrite_factory)))
			&& SUCCEEDED(dwrite_factory->CreateCustomRenderingParams(1.8f, 0.5f, 0, DWRITE_PIXEL_GEOMETRY_FLAT,
				DWRITE_RENDERING_MODE_NATURAL_SYMMETRIC, &text_rendering))
			&& SUCCEEDED(d2d_factory->CreateDCRenderTarget(&properties, &text_target)))
		{
			text_target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
			text_target->SetTextRenderingParams(text_rendering);
			return true;
		}
		release_text_resources();
		log_error("TruckerToolbox failed to start DirectWrite.");
		return false;
	}

	void draw_text(const wchar_t *const text, const RectF &bounds, const REAL size, const Color &color,
		const bool semibold, const DWRITE_TEXT_ALIGNMENT alignment)
	{
		text_items.push_back({text, bounds, size, color, semibold, alignment});
	}

	REAL measure_text(const wchar_t *const text, const REAL size, const bool semibold)
	{
		DWRITE_TEXT_METRICS metrics{};
		IDWriteTextLayout *layout = create_text_layout(
			{text, RectF(0, 0, menu_width, 100), size, color_text, semibold, DWRITE_TEXT_ALIGNMENT_LEADING});
		if (layout)
		{
			layout->GetMetrics(&metrics);
			layout->Release();
		}
		return metrics.width;
	}

	void draw_collected_text(const HDC target, const SIZE &size, const RECT *const part)
	{
		// Direct2D copies the whole area, which takes longer than drawing the text.
		const RECT area = part ? *part : RECT{0, 0, size.cx, size.cy};
		if (!create_text_resources() || FAILED(text_target->BindDC(target, &area)))
		{
			text_items.clear();
			return;
		}
		text_target->BeginDraw();
		text_target->SetTransform(D2D1::Matrix3x2F::Scale(scale, scale)
			* D2D1::Matrix3x2F::Translation(static_cast<REAL>(-area.left), static_cast<REAL>(-area.top)));
		for (const text_item &item : text_items)
		{
			// A text can be wider than its bounds, but it is never much higher.
			if (part && ((item.bounds.GetBottom() + item.size) * scale < part->top
				|| (item.bounds.Y - item.size) * scale > part->bottom))
			{
				continue;
			}
			ID2D1SolidColorBrush *brush = nullptr;
			IDWriteTextLayout *layout = create_text_layout(item);
			const D2D1_COLOR_F color = D2D1::ColorF(item.color.GetR() / 255.0f, item.color.GetG() / 255.0f,
				item.color.GetB() / 255.0f, item.color.GetA() / 255.0f);
			if (layout && SUCCEEDED(text_target->CreateSolidColorBrush(color, &brush)))
			{
				text_target->DrawTextLayout(D2D1::Point2F(item.bounds.X, item.bounds.Y), layout, brush);
			}
			release(brush);
			release(layout);
		}
		text_items.clear();
		if (text_target->EndDraw() == D2DERR_RECREATE_TARGET)
		{
			release_text_resources();
			redraw_needed = true;
		}
	}

	Color button_color(const control &item, const bool selected)
	{
		if (!item.enabled)
		{
			return color_button_disabled;
		}
		const bool held = is_vehicle_button(item.id) && held_control == item.id - control_vehicle_first;
		if (selected || held || pressed_control == item.id)
		{
			return color_selected;
		}
		return hovered_control == item.id ? color_button_hover : color_button;
	}

	void draw_switch(Graphics &graphics, const control &item, const wchar_t *const text, const bool active,
		const Color &fill, const Color &hover_fill)
	{
		const RectF track(item.bounds.GetRight() - switch_width, item.bounds.Y + (item.bounds.Height - switch_height) / 2,
			switch_width, switch_height);
		const bool hovered = item.enabled && hovered_control == item.id;
		const Color &color = !item.enabled ? color_button_disabled
			: active ? hovered ? hover_fill : fill : hovered ? color_button_hover : color_button;
		fill_rounded(graphics, track, switch_height / 2, color);
		constexpr REAL radius = switch_height / 2;
		draw_dot(graphics, {active ? track.GetRight() - radius : track.X + radius, track.Y + radius}, radius - 3,
			item.enabled ? color_text : color_disabled);
		draw_text(text, RectF(item.bounds.X, item.bounds.Y, item.bounds.Width - switch_width, item.bounds.Height), 15,
			!item.enabled ? color_disabled : color_text, true);
	}

	void draw_section_label(const wchar_t *const text, const REAL top)
	{
		draw_text(text, RectF(content_left, top, content_width, 16), 13, color_text, true);
	}

	void draw_button(Graphics &graphics, const control &item, const wchar_t *const text, const bool selected)
	{
		fill_rounded(graphics, item.bounds, corner_radius, button_color(item, selected));
		draw_text(text, item.bounds, 15, item.enabled ? color_text : color_disabled, true,
			DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	void draw_symbol_button(Graphics &graphics, const control &item, const wchar_t *const text,
		const std::function<void(const Color &)> &draw_symbol)
	{
		constexpr REAL symbol_width = 20;
		constexpr REAL gap = 8;
		const RectF &bounds = item.bounds;
		const Color color = item.enabled ? color_text : color_disabled;
		const REAL text_width = std::ceil(measure_text(text, 15, true)) + 2;
		const REAL left = bounds.X + (bounds.Width - symbol_width - gap - text_width) / 2;
		fill_rounded(graphics, bounds, corner_radius, button_color(item));
		const Gdiplus::GraphicsState before = graphics.Save();
		graphics.TranslateTransform(left + symbol_width / 2, bounds.Y + bounds.Height / 2);
		draw_symbol(color);
		graphics.Restore(before);
		draw_text(text, RectF(left + symbol_width + gap, bounds.Y, text_width, bounds.Height), 15, color, true);
	}

	void draw_symbol_tab(Graphics &graphics, const control &item, const wchar_t *const text, const bool active,
		const std::function<void()> &draw_symbol)
	{
		const RectF &bounds = item.bounds;
		const bool highlighted = item.enabled && (hovered_control == item.id || pressed_control == item.id);
		constexpr REAL category_mark_height = 3;
		fill_rounded(graphics, bounds, corner_radius, active ? color_button : highlighted ? color_tile_hover : color_panel);
		if (active)
		{
			fill_tile(graphics, bounds, RectF(bounds.X, bounds.GetBottom() - category_mark_height, bounds.Width,
				category_mark_height), color_highlight);
		}
		constexpr REAL symbol_width = 20;
		constexpr REAL gap = 7;
		const REAL text_width = std::ceil(measure_text(text, 14, true)) + 2;
		const REAL left = bounds.X + (bounds.Width - symbol_width - gap - text_width) / 2;
		const Gdiplus::GraphicsState before = graphics.Save();
		graphics.TranslateTransform(left + symbol_width / 2, bounds.Y + bounds.Height / 2);
		draw_symbol();
		graphics.Restore(before);
		draw_text(text, RectF(left + symbol_width + gap, bounds.Y, text_width, bounds.Height), 14,
			!item.enabled ? color_disabled : active || highlighted ? color_text : color_muted, true);
	}

	void draw_tooltip_box(Graphics &graphics, const RectF &area, const int id, const wchar_t *const (&lines)[tooltip_lines])
	{
		REAL center = area.X + area.Width / 2;
		for (const control &item : controls)
		{
			center = item.id == id ? item.bounds.X + item.bounds.Width / 2 : center;
		}
		graphics.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		graphics.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
		graphics.ScaleTransform(scale, scale);
		draw_tooltip_box(graphics, area, center, lines, tooltip_lines);
	}

	void draw_tooltip_box(Graphics &graphics, const RectF &area, const REAL center, const wchar_t *const *const lines, const int count)
	{
		REAL width = 0;
		for (int index = 0; index < count; ++index)
		{
			width = (std::max)(width, measure_text(lines[index], 12, index == 0));
		}
		width = (std::min)(std::ceil(width) + 2 * tooltip_padding + 4, area.Width);
		const REAL left = (std::max)(area.X, (std::min)(area.GetRight() - width, center - width / 2));
		fill_rounded(graphics, RectF(left, area.Y, width, area.Height), corner_radius, color_outline, color_field_border);
		for (int index = 0; index < count; ++index)
		{
			draw_text(lines[index], RectF(left + tooltip_padding, area.Y + tooltip_padding + index * tooltip_line_height,
				width - 2 * tooltip_padding, tooltip_line_height), 12, index == 0 ? color_text : color_muted, index == 0);
		}
	}

	bool draw_card(Graphics &graphics, const RectF &card, const wchar_t *const heading, const wchar_t *const hint,
		const bool available, const wchar_t *const reason)
	{
		draw_section_label(heading, card.Y - 22);
		draw_text(hint, RectF(content_left, card.Y - 22, content_width, 16), 12, color_muted, false,
			DWRITE_TEXT_ALIGNMENT_TRAILING);
		fill_rounded(graphics, card, corner_radius, color_panel);
		if (!available)
		{
			draw_text(reason, card, 14, color_muted, false, DWRITE_TEXT_ALIGNMENT_CENTER);
		}
		return available;
	}

	void draw_notice(Graphics &graphics, const wchar_t *const text, const REAL top, const bool trailing)
	{
		constexpr REAL height = 18;
		draw_notice(graphics, text, RectF(content_left, top, content_width, height), trailing);
	}

	constexpr REAL info_radius = 6.5f;

	void draw_info_symbol(Graphics &graphics, const Gdiplus::PointF &center, const Color &color)
	{
		Gdiplus::Pen pen(color, 1.5f);
		graphics.DrawEllipse(&pen, center.X - info_radius, center.Y - info_radius, 2 * info_radius, 2 * info_radius);
		graphics.DrawLine(&pen, center.X, center.Y - 0.8f, center.X, center.Y + 3.6f);
		draw_dot(graphics, {center.X, center.Y - 3.1f}, 1, color);
	}

	void draw_notice(Graphics &graphics, const wchar_t *const text, const RectF &area, const bool trailing)
	{
		constexpr REAL radius = info_radius;
		constexpr REAL gap = 7;
		const REAL text_width = std::ceil(measure_text(text, 12, false)) + 2;
		const REAL space = area.Width - text_width - 2 * radius - gap;
		const REAL left = area.X + (trailing ? space : space / 2);
		const REAL x = left + radius;
		draw_info_symbol(graphics, {x, area.Y + area.Height / 2}, color_highlight);
		draw_text(text, RectF(x + radius + gap, area.Y, text_width, area.Height), 12, color_muted);
	}

	void draw_warning(Graphics &graphics, const wchar_t *const text, const REAL top)
	{
		constexpr REAL height = 18;
		constexpr REAL sign_width = 15;
		constexpr REAL sign_height = 13;
		constexpr REAL gap = 7;
		const REAL text_width = std::ceil(measure_text(text, 12, false)) + 2;
		const REAL left = content_left + (content_width - text_width - sign_width - gap) / 2;
		const REAL x = left + sign_width / 2;
		const REAL sign_top = top + (height - sign_height) / 2 - 0.5f;
		const Gdiplus::PointF corners[] = {{x, sign_top}, {left + sign_width, sign_top + sign_height}, {left, sign_top + sign_height}};
		Gdiplus::Pen pen(color_error, 1.5f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		graphics.DrawPolygon(&pen, corners, 3);
		graphics.DrawLine(&pen, x, sign_top + 4.5f, x, sign_top + 8.3f);
		draw_dot(graphics, {x, sign_top + 10.6f}, 0.9f, color_error);
		draw_text(text, RectF(left + sign_width + gap, top, text_width, height), 12, color_text);
	}

	namespace
	{
		constexpr REAL workshop_padding = 12;
		constexpr REAL workshop_button_height = 38;

		RectF workshop_card(const REAL top)
		{
			return RectF(content_left, top + 22, content_width, 2 * workshop_padding + workshop_button_height + 24);
		}
	}

	void add_workshop_control(const REAL top)
	{
		const RectF card = workshop_card(top);
		controls.push_back({control_open_workshop,
			RectF(card.X + card_padding, card.Y + workshop_padding, card_content_width, workshop_button_height),
			current_state.workshop_supported && current_state.workshop_available});
	}

	void draw_workshop(Graphics &graphics, const REAL top)
	{
		const RectF card = workshop_card(top);
		draw_section_label(localized(text_id::common_workshop_label), top);
		fill_rounded(graphics, card, corner_radius, color_panel);
		const REAL notice_top = card.Y + workshop_padding + workshop_button_height + 8;
		if (current_state.workshop_supported && current_state.workshop_available)
		{
			// Other players do not wait, and some multiplayer mods do not release the controls afterwards.
			draw_warning(graphics, localized(text_id::common_only_use_in_single_player_pauses_the_game), notice_top);
			return;
		}
		draw_notice(graphics, !current_state.workshop_supported
			? localized(text_id::common_not_supported_in_this_game_version)
			: !current_state.truck_configured ? localized(text_id::common_available_once_you_have_a_vehicle)
			: localized(text_id::common_only_available_while_your_vehicle_is_standing), notice_top);
	}

	void draw_workshop_button(Graphics &graphics, const control &item)
	{
		draw_button(graphics, item, localized(text_id::common_open_workshop));
	}
}
