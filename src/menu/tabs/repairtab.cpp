#include "menu/tabs/tabs.h"

#include "menu/symbols.h"

#include <cstdio>

using namespace menu_ui;

// Wear and damage of the vehicle, the trailer and the cargo.
namespace
{
	constexpr REAL damage_row_height = 25;
	constexpr REAL damage_padding = 8;
	constexpr REAL damage_header_height = 18;
	constexpr REAL damage_section_gap = 16;
	constexpr REAL wrench_width = 30;
	// Distance between the middle of a percentage and its wrench.
	constexpr REAL wrench_distance = 38;
	constexpr REAL damage_column = content_left + content_width - card_padding - wrench_width - wrench_distance;
	constexpr REAL wear_column = damage_column - 176;
	constexpr REAL button_height = 38;
	constexpr REAL button_gap = 12;
	constexpr REAL switch_gap = 40;
	constexpr REAL button_width = (content_width - button_gap) / 2;

	// The rows of the truck, the trailer and the cargo are numbered consecutively.
	REAL damage_row_top(const int part)
	{
		const int section = part < truck_parts ? 0 : part < truck_parts + trailer_parts ? 1 : 2;
		return content_top + 22 + damage_padding + damage_header_height + part * damage_row_height
			+ section * (2 * damage_padding + damage_section_gap + 22 + damage_header_height);
	}

	// Returns whether the values of the truck, the trailer or the cargo are shown.
	bool is_damage_shown(const int part)
	{
		return current_state.repair_supported
			&& (part < truck_parts ? current_state.truck_available
				: part < truck_parts + trailer_parts ? current_state.trailer_count > 0 : current_state.cargo_loaded);
	}

	REAL repair_buttons_top()
	{
		return damage_row_top(repair_parts - 1) + damage_row_height + damage_padding + 12;
	}

	RectF protection_card()
	{
		return RectF(content_left, repair_buttons_top() + button_height + damage_section_gap + 22, content_width,
			2 * card_padding + button_height + 26);
	}

	REAL workshop_top()
	{
		return protection_card().GetBottom() + damage_section_gap;
	}

	void add_protection_controls()
	{
		const RectF card = protection_card();
		constexpr REAL width = (card_content_width - switch_gap) / 2;
		const REAL left = card.X + card_padding;
		const REAL top = card.Y + card_padding;
		// In the order of the columns.
		controls.push_back({control_no_wear, RectF(left, top, width, button_height), current_state.protection_supported});
		controls.push_back({control_no_damage, RectF(left + width + switch_gap, top, width, button_height),
			current_state.protection_supported});
	}

	void add_controls()
	{
		bool any_wear = false;
		bool any_damage = false;
		for (int part = 0; part < repair_parts; ++part)
		{
			if (!is_damage_shown(part))
			{
				continue;
			}
			const REAL top = damage_row_top(part) + 2;
			constexpr REAL height = damage_row_height - 4;
			if (part < truck_parts + trailer_parts)
			{
				const bool worn = current_state.wear[part] > 0;
				any_wear = any_wear || worn;
				controls.push_back({control_repair_wear_first + part,
					RectF(wear_column + wrench_distance, top, wrench_width, height), worn});
			}
			const bool damaged = current_state.damage[part] > 0;
			any_damage = any_damage || damaged;
			controls.push_back({control_repair_damage_first + part,
				RectF(damage_column + wrench_distance, top, wrench_width, height), damaged});
		}
		const REAL button_top = repair_buttons_top();
		controls.push_back({control_repair_all_wear, RectF(content_left, button_top, button_width, button_height), any_wear});
		controls.push_back({control_repair_all_damage,
			RectF(content_left + button_width + button_gap, button_top, button_width, button_height), any_damage});
		add_protection_controls();
		add_workshop_control(workshop_top());
	}

	void draw_percentage(const int value, const REAL column, const REAL top)
	{
		wchar_t text[16]{};
		swprintf_s(text, localized(text_id::repair_d_d), value / 10, value % 10);
		draw_text(text, RectF(column - 40, top, 80, damage_row_height), 14, value > 0 ? color_text : color_muted, true,
			DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	// Draws the rows of one section. The message replaces them if there is nothing to show.
	void draw_damage_section(Graphics &graphics, const wchar_t *const label, const wchar_t *const note,
		const int first_part, const int count, const wchar_t *const message)
	{
		const wchar_t *const names[repair_parts] = {
			localized(text_id::common_engine), localized(text_id::common_transmission), localized(text_id::common_cabin),
			localized(text_id::repair_chassis), localized(text_id::repair_wheels), localized(text_id::repair_body),
			localized(text_id::repair_chassis), localized(text_id::repair_wheels), localized(text_id::common_cargo)};
		const REAL first_row = damage_row_top(first_part);
		const RectF card(content_left, first_row - damage_header_height - damage_padding, content_width,
			damage_header_height + count * damage_row_height + 2 * damage_padding);
		draw_section_label(label, card.Y - 22);
		draw_text(note, RectF(content_left, card.Y - 22, content_width, 16), 12, color_muted, false,
			DWRITE_TEXT_ALIGNMENT_TRAILING);
		fill_rounded(graphics, card, corner_radius, color_panel);
		if (!is_damage_shown(first_part))
		{
			draw_text(current_state.repair_supported ? message : localized(text_id::common_not_supported_in_this_game_version), card, 14,
				color_muted, false, DWRITE_TEXT_ALIGNMENT_CENTER);
			return;
		}

		const bool has_wear = first_part < truck_parts + trailer_parts;
		const REAL header_top = card.Y + damage_padding - 2;
		if (has_wear)
		{
			draw_text(localized(text_id::repair_wear), RectF(wear_column - 40, header_top, 80, damage_header_height), 14, color_highlight, true,
				DWRITE_TEXT_ALIGNMENT_CENTER);
		}
		draw_text(localized(text_id::common_damage), RectF(damage_column - 40, header_top, 80, damage_header_height), 14, color_highlight, true,
			DWRITE_TEXT_ALIGNMENT_CENTER);
		for (int part = first_part; part < first_part + count; ++part)
		{
			const REAL top = damage_row_top(part);
			draw_text(names[part], RectF(content_left + card_padding, top, 160, damage_row_height), 14, color_text);
			if (has_wear)
			{
				draw_percentage(current_state.wear[part], wear_column, top);
			}
			draw_percentage(current_state.damage[part], damage_column, top);
		}
	}

	void draw_protection(Graphics &graphics)
	{
		const RectF card = protection_card();
		draw_section_label(localized(text_id::repair_protection_label), card.Y - 22);
		fill_rounded(graphics, card, corner_radius, color_panel);
		draw_notice(graphics, current_state.protection_supported
			? localized(text_id::repair_repairs_existing_wear_damage_and_prevents_new)
			: localized(text_id::common_not_supported_in_this_game_version),
			card.Y + card_padding + button_height + 10);
	}

	// The switch is red while the protection is on.
	void draw_protection_switch(Graphics &graphics, const control &item, const wchar_t *const text, const bool active)
	{
		draw_switch(graphics, item, text, active, color_removed, color_removed_hover);
	}

	void draw_tab(Graphics &graphics)
	{
		wchar_t trailer_note[64]{};
		if (current_state.trailer_count > 1)
		{
			swprintf_s(trailer_note, localized(text_id::repair_u_trailers_highest_values_shown), current_state.trailer_count);
		}
		draw_damage_section(graphics, vehicle_text(text_id::repair_truck_damage_label,
			text_id::repair_bus_damage_label, text_id::repair_car_damage_label), L"", 0, truck_parts, vehicle_needed_text());
		draw_damage_section(graphics, localized(text_id::repair_trailer_damage_label), trailer_note, truck_parts, trailer_parts,
			localized(text_id::repair_no_trailer_connected));
		draw_damage_section(graphics, localized(text_id::repair_cargo_damage_label), current_state.cargo_loaded ? current_state.cargo_name.c_str() : L"",
			truck_parts + trailer_parts, 1, localized(text_id::repair_no_cargo_loaded));
		draw_protection(graphics);
		draw_workshop(graphics, workshop_top());
	}

	void draw_repair_button(Graphics &graphics, const control &item)
	{
		fill_rounded(graphics, item.bounds, corner_radius, button_color(item));
		const Color &color = item.enabled ? color_text : color_disabled;
		draw_wrench(graphics, item.bounds.X + item.bounds.Width / 2, item.bounds.Y + item.bounds.Height / 2,
			color, color);
	}

	void draw_control(Graphics &graphics, const control &item)
	{
		switch (item.id)
		{
		case control_repair_all_wear:
			draw_button(graphics, item, localized(text_id::repair_repair_all_wear));
			break;
		case control_repair_all_damage:
			draw_button(graphics, item, localized(text_id::repair_repair_all_damage));
			break;
		case control_no_wear:
			draw_protection_switch(graphics, item, localized(text_id::repair_no_wear), current_state.options.no_wear);
			break;
		case control_no_damage:
			draw_protection_switch(graphics, item, localized(text_id::repair_no_damage), current_state.options.no_damage);
			break;
		case control_open_workshop:
			draw_workshop_button(graphics, item);
			break;
		default:
			draw_repair_button(graphics, item);
			break;
		}
	}

	void change_protection(const int id)
	{
		settings::values options = current_state.options;
		bool &active = id == control_no_wear ? options.no_wear : options.no_damage;
		active = !active;
		request_settings_change(options);
	}

	void activate(const int id)
	{
		switch (id)
		{
		case control_repair_all_wear:
			pending_request = {menu::action::repair_all_wear, 0};
			break;
		case control_repair_all_damage:
			pending_request = {menu::action::repair_all_damage, 0};
			break;
		case control_no_wear:
		case control_no_damage:
			change_protection(id);
			break;
		case control_open_workshop:
			pending_request = {menu::action::open_workshop, 0};
			break;
		default:
			if (id < control_repair_damage_first)
			{
				pending_request = {menu::action::repair_wear, static_cast<unsigned int>(id - control_repair_wear_first)};
			}
			else
			{
				pending_request = {menu::action::repair_damage, static_cast<unsigned int>(id - control_repair_damage_first)};
			}
			break;
		}
	}
}

namespace menu_ui
{
	const page repair_page = []
	{
		page result;
		result.add_controls = add_controls;
		result.draw = draw_tab;
		result.draw_control = draw_control;
		result.activate = activate;
		return result;
	}();
}
