#include "menu/tabs/tabs.h"

#include "game/controllers.h"
#include "info.h"
#include "menu/symbols.h"

#include <shellapi.h>

#include <cmath>
#include <string>
#include <vector>

#pragma comment(lib, "shell32.lib")

using namespace menu_ui;

// The settings of the menu with the details about the plugin, the hotkeys and the language, each in its own section.
namespace
{
	constexpr REAL settings_row_height = 34;
	// The cards of the settings are flatter, so that all of them fit.
	constexpr REAL settings_padding = 8;
	constexpr REAL settings_gap = 14;
	constexpr REAL section_top = content_top + category_height + 16;
	constexpr REAL position_label_top = section_top;
	constexpr REAL position_top = position_label_top + 22 + settings_padding;
	constexpr REAL tank_label_top = position_top + settings_row_height + settings_padding + settings_gap;
	constexpr REAL tank_top = tank_label_top + 22 + settings_padding;
	constexpr REAL limits_label_top = tank_top + settings_row_height + settings_padding + settings_gap;
	constexpr REAL limits_top = limits_label_top + 22 + settings_padding;
	constexpr REAL lapse_label_top = limits_top + settings_row_height + settings_padding + settings_gap;
	constexpr REAL lapse_top = lapse_label_top + 22 + settings_padding;
	constexpr REAL lapse_button_gap = 6;
	constexpr REAL lapse_value_width = 56;
	constexpr REAL info_label_top = lapse_top + settings_row_height + settings_padding + settings_gap;
	constexpr REAL info_top = info_label_top + 22 + settings_padding;
	constexpr REAL info_row_height = 22;
	constexpr REAL info_value_offset = 190;
	constexpr REAL info_hint_height = 20;
	constexpr REAL website_logo_size = 14;
	constexpr REAL website_text_offset = website_logo_size + 6;

	// The languages, in two columns. Each one has its own name, so that it is found in every language.
	constexpr REAL language_top = section_top + 22 + settings_padding;
	constexpr REAL language_gap = 8;
	constexpr int language_columns = 2;
	constexpr int language_rows = (settings::language_count + language_columns - 1) / language_columns;
	// Indexed by settings::language.
	constexpr const wchar_t *language_names[] = {L"English", L"Deutsch", L"Fran\u00e7ais", L"Polski", L"T\u00fcrk\u00e7e",
		L"Portugu\u00eas (Brasil)", L"Espa\u00f1ol", L"Italiano", L"\u010ce\u0161tina"};
	static_assert(ARRAYSIZE(language_names) == settings::language_count, "a language is missing");

	// The hotkeys. Each section has three columns.
	constexpr REAL column_gap = 12;
	constexpr REAL column_width = (card_content_width - 2 * column_gap) / 3;
	constexpr REAL name_height = 18;
	constexpr REAL name_gap = 6;
	constexpr REAL field_height = 44;
	constexpr REAL clear_width = 28;
	constexpr REAL notice_height = 18;
	constexpr REAL notice_gap = 12;
	constexpr REAL hotkey_gap = 24;
	constexpr REAL hotkey_card_height = 2 * card_padding + name_height + name_gap + field_height;
	constexpr REAL menu_label_top = section_top;
	constexpr REAL menu_card_top = menu_label_top + 22;
	constexpr REAL menu_card_height = hotkey_card_height + notice_gap + 2 * notice_height;
	constexpr REAL walking_label_top = menu_card_top + menu_card_height + hotkey_gap;
	constexpr REAL walking_card_top = walking_label_top + 22;
	constexpr REAL walking_card_height = hotkey_card_height + notice_gap + notice_height;
	constexpr REAL wiper_label_top = walking_card_top + walking_card_height + hotkey_gap;
	constexpr REAL wiper_card_top = wiper_label_top + 22;
	constexpr REAL wiper_card_height = hotkey_card_height + notice_gap + notice_height;
	constexpr REAL hotkey_notice_top = wiper_card_top + wiper_card_height + hotkey_gap;
	constexpr REAL field_offset = card_padding + name_height + name_gap;

	enum class category
	{
		general,
		hotkeys,
		language
	};

	category active_category = category::general;

	// The hotkey that is entered at the moment, or the last one.
	settings::hotkey_use captured_use = settings::hotkey_use::menu;
	// The reason why the last pressed combination was not accepted.
	settings::hotkey_check rejected_hotkey = settings::hotkey_check::valid;
	// The combination already belongs to another hotkey.
	bool duplicate_hotkey = false;
	unsigned int shown_controllers = 0;

	bool is_category(const int id)
	{
		return id >= control_settings_category_first && id < control_settings_category_first + settings_category_count;
	}

	bool is_language(const int id)
	{
		return id >= control_language_first && id < control_language_first + settings::language_count;
	}

	bool is_hotkey(const int id)
	{
		return id >= control_hotkey_first && id < control_hotkey_first + settings::hotkey_count;
	}

	bool is_hotkey_clear(const int id)
	{
		return id >= control_hotkey_clear_first && id < control_hotkey_clear_first + settings::hotkey_count;
	}

	bool is_menu_hotkey(const settings::hotkey_use use)
	{
		return static_cast<int>(use) < settings::menu_hotkey_count;
	}

	REAL column_left(const int column)
	{
		return content_left + card_padding + column * (column_width + column_gap);
	}

	bool is_walking_hotkey(const settings::hotkey_use use)
	{
		return use == settings::hotkey_use::walking || use == settings::hotkey_use::standing;
	}

	RectF hotkey_field(const settings::hotkey_use use)
	{
		const int column = is_menu_hotkey(use) ? static_cast<int>(use)
			: use == settings::hotkey_use::wipers_faster || use == settings::hotkey_use::standing ? 1 : 0;
		const REAL card = is_menu_hotkey(use) ? menu_card_top : is_walking_hotkey(use) ? walking_card_top : wiper_card_top;
		return RectF(column_left(column), card + field_offset, column_width, field_height);
	}

	// The step of the wipers, with the buttons that lower and raise it on both sides.
	RectF wiper_step_row()
	{
		return RectF(column_left(2), wiper_card_top + field_offset, column_width, field_height);
	}

	// One of the hotkeys has to open the menu.
	bool can_clear(const settings::hotkey_use use)
	{
		settings::hotkey_list hotkeys = current_state.options.hotkeys;
		const bool assigned = hotkeys[use].is_assigned();
		hotkeys[use] = settings::hotkey();
		return assigned && hotkeys.opens_menu();
	}

	// The duration of the time lapse, with the buttons that lower and raise it on both sides.
	RectF lapse_row()
	{
		return RectF(content_left + card_padding, lapse_top,
			lapse_value_width + 2 * (settings_row_height + lapse_button_gap), settings_row_height);
	}

	// Splits a list separated by commas into lines that fit into the given width.
	std::vector<std::wstring> wrap_list(const std::wstring &list, const REAL size, const REAL width)
	{
		std::vector<std::wstring> lines(1);
		size_t start = 0;
		while (start < list.size())
		{
			const size_t comma = list.find(L',', start);
			const size_t end = comma == std::wstring::npos ? list.size() : comma + 1;
			std::wstring entry = list.substr(start, end - start);
			entry.erase(0, entry.find_first_not_of(L' '));
			start = end;
			const std::wstring extended = lines.back().empty() ? entry : lines.back() + L" " + entry;
			if (lines.back().empty() || measure_text(extended.c_str(), size, false) <= width)
			{
				lines.back() = extended;
			}
			else
			{
				lines.push_back(entry);
			}
		}
		return lines;
	}

	struct info_row
	{
		const wchar_t *label;
		std::vector<std::wstring> lines;
	};

	// The rows above the website.
	std::vector<info_row> info_rows()
	{
		const auto lines = [](const wchar_t *const value)
		{
			return wrap_list(*value ? value : L"\u2013", 14, card_content_width - info_value_offset);
		};
		return {{localized(text_id::settings_author), lines(TRUCKERTOOLBOX_AUTHOR)},
			{localized(text_id::settings_testers), lines(TRUCKERTOOLBOX_TESTERS)},
			{localized(text_id::settings_tested_game_version), lines(TRUCKERTOOLBOX_GAME_VERSION)}};
	}

	// The link without the protocol in front of it.
	const wchar_t *website_text()
	{
		constexpr size_t protocol_length = ARRAYSIZE(L"https://") - 1;
		return TRUCKERTOOLBOX_WEBSITE + protocol_length;
	}

	// The logo and the text of the link.
	RectF website_link()
	{
		REAL top = info_top;
		for (const info_row &row : info_rows())
		{
			top += row.lines.size() * info_row_height;
		}
		return RectF(content_left + card_padding + info_value_offset, top,
			website_text_offset + std::ceil(measure_text(website_text(), 14, false)), info_row_height);
	}

	void add_hotkey_controls()
	{
		for (int index = 0; index < settings::hotkey_count; ++index)
		{
			const auto use = static_cast<settings::hotkey_use>(index);
			const RectF field = hotkey_field(use);
			// It is within the field, so it comes first.
			if (can_clear(use) && !(capturing_hotkey && captured_use == use))
			{
				controls.push_back({control_hotkey_clear_first + index,
					RectF(field.GetRight() - clear_width, field.Y, clear_width, field.Height), true});
			}
			controls.push_back({control_hotkey_first + index, field, true});
		}
		const RectF row = wiper_step_row();
		const int step = current_state.options.wiper_step;
		controls.push_back({control_wiper_step_lower, RectF(row.X, row.Y, settings_row_height, row.Height),
			step > settings::lowest_wiper_step});
		controls.push_back({control_wiper_step_raise,
			RectF(row.GetRight() - settings_row_height, row.Y, settings_row_height, row.Height),
			step < settings::highest_wiper_step});
	}

	void add_language_controls()
	{
		constexpr REAL column_gap = 12;
		constexpr REAL width = (card_content_width - (language_columns - 1) * column_gap) / language_columns;
		for (int index = 0; index < settings::language_count; ++index)
		{
			controls.push_back({control_language_first + index,
				RectF(content_left + card_padding + index % language_columns * (width + column_gap),
					language_top + index / language_columns * (settings_row_height + language_gap), width, settings_row_height), true});
		}
	}

	void add_controls()
	{
		constexpr REAL tab_width = (content_width - (settings_category_count - 1) * category_gap) / settings_category_count;
		for (int index = 0; index < settings_category_count; ++index)
		{
			controls.push_back({control_settings_category_first + index,
				RectF(content_left + index * (tab_width + category_gap), content_top, tab_width, category_height), true});
		}
		if (active_category == category::hotkeys)
		{
			add_hotkey_controls();
			return;
		}
		if (active_category == category::language)
		{
			add_language_controls();
			return;
		}
		const REAL left = content_left + card_padding;
		const REAL width = (card_content_width - 12) / 2;
		const REAL right = left + width + 12;
		controls.push_back({control_center_menu, RectF(left, position_top, width, settings_row_height),
			!current_state.options.menu_position.centered});
		controls.push_back({control_fill, RectF(left, tank_top, width, settings_row_height), true});
		controls.push_back({control_fill_and_drain, RectF(right, tank_top, width, settings_row_height), true});
		controls.push_back({control_realistic_limits, RectF(left, limits_top, width, settings_row_height), true});
		controls.push_back({control_free_limits, RectF(right, limits_top, width, settings_row_height), true});
		const RectF lapse = lapse_row();
		const int duration = current_state.options.time_lapse_duration;
		controls.push_back({control_lapse_duration_lower, RectF(lapse.X, lapse.Y, lapse.Height, lapse.Height),
			current_state.time_lapse_supported && duration > settings::shortest_lapse_duration});
		controls.push_back({control_lapse_duration_raise,
			RectF(lapse.GetRight() - lapse.Height, lapse.Y, lapse.Height, lapse.Height),
			current_state.time_lapse_supported && duration < settings::longest_lapse_duration});
		controls.push_back({control_website, website_link(), true});
		controls.push_back({control_default_values,
			RectF(content_left, menu_height() - footer_height - settings_row_height, content_width, settings_row_height),
			true});
	}

	// The characters of some keys depend on the keyboard layout.
	std::wstring displayed_hotkey(const settings::hotkey &combination)
	{
		if (combination.device != 0)
		{
			return settings::button_text(combination, current_state.options.menu_language);
		}
		std::wstring text = settings::hotkey_text(combination, current_state.options.menu_language);
		const size_t code = text.rfind(L"0x");
		const wchar_t character = static_cast<wchar_t>(MapVirtualKeyW(combination.key, MAPVK_VK_TO_CHAR) & 0xFFFF);
		if (code != std::wstring::npos && character != L'\0')
		{
			text.replace(code, std::wstring::npos, 1, character);
			CharUpperBuffW(&text[code], 1);
		}
		return text;
	}

	// A cross at the right edge of the field.
	void draw_clear_button(Graphics &graphics, const RectF &field, const int id)
	{
		constexpr REAL size = 4;
		const bool highlighted = hovered_control == id || pressed_control == id;
		const REAL x = field.GetRight() - clear_width / 2;
		const REAL y = field.Y + field.Height / 2;
		Gdiplus::Pen pen(highlighted ? color_text : color_muted, 1.8f);
		pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		graphics.DrawLine(&pen, x - size, y - size, x + size, y + size);
		graphics.DrawLine(&pen, x - size, y + size, x + size, y - size);
	}

	void draw_hotkey_field(Graphics &graphics, const control &item)
	{
		const auto use = static_cast<settings::hotkey_use>(item.id - control_hotkey_first);
		const settings::hotkey &combination = current_state.options.hotkeys[use];
		const bool capturing = capturing_hotkey && captured_use == use;
		const bool highlighted = hovered_control == item.id || pressed_control == item.id;
		fill_rounded(graphics, item.bounds, corner_radius, color_field,
			capturing ? color_highlight : highlighted ? color_muted : color_field_border);
		const bool clearable = can_clear(use) && !capturing;
		if (clearable)
		{
			draw_clear_button(graphics, item.bounds, control_hotkey_clear_first + static_cast<int>(use));
		}
		const std::wstring text = capturing ? localized(text_id::settings_press_a_key)
			: combination.is_assigned() ? displayed_hotkey(combination) : localized(text_id::settings_not_assigned);
		// Long combinations use a smaller font. The button that removes the hotkey must not cover the text.
		constexpr REAL normal_size = 15;
		RectF area = item.bounds;
		area.Inflate(-(clearable ? clear_width : 6), 0);
		const REAL text_width = measure_text(text.c_str(), normal_size, true) + 2;
		const REAL size = text_width > area.Width ? normal_size * area.Width / text_width : normal_size;
		const bool button = !capturing && combination.device != 0;
		draw_text(text.c_str(), button ? RectF(area.X, area.Y + 5, area.Width, 20) : area, size,
			capturing || !combination.is_assigned() ? color_muted : color_text, true, DWRITE_TEXT_ALIGNMENT_CENTER);
		if (button)
		{
			constexpr REAL name_size = 11;
			std::wstring name = controllers::name(combination.device);
			const bool connected = !name.empty();
			name = connected ? name : localized(text_id::settings_not_connected);
			const std::wstring whole = name;
			for (size_t length = whole.size(); length > 1 && measure_text(name.c_str(), name_size, false) > area.Width;)
			{
				name = whole.substr(0, --length) + L"\u2026";
			}
			draw_text(name.c_str(), RectF(area.X, area.Y + 24, area.Width, 15), name_size, connected ? color_muted : color_error,
				false, DWRITE_TEXT_ALIGNMENT_CENTER);
		}
	}

	// The text above a section on the right side. While one of its hotkeys is entered, it shows what to do.
	void draw_hotkey_hint(const wchar_t *hint, const REAL top, const bool captured)
	{
		const bool rejected = captured && (duplicate_hotkey || rejected_hotkey != settings::hotkey_check::valid);
		if (captured && duplicate_hotkey)
		{
			hint = localized(text_id::settings_this_hotkey_is_already_used);
		}
		else if (rejected && rejected_hotkey == settings::hotkey_check::modifier_required)
		{
			hint = localized(text_id::settings_combine_this_key_with_ctrl_or_alt);
		}
		else if (rejected)
		{
			hint = localized(text_id::settings_this_key_cannot_be_used);
		}
		else if (captured)
		{
			hint = localized(text_id::settings_keyboard_gamepad_or_steering_wheel_esc_to_cancel);
		}
		draw_text(hint, RectF(content_left, top, content_width, 16), 12, rejected ? color_error : color_muted, false,
			DWRITE_TEXT_ALIGNMENT_TRAILING);
	}

	void draw_hotkey_card(Graphics &graphics, const REAL top, const REAL height)
	{
		fill_rounded(graphics, RectF(content_left, top, content_width, height), corner_radius, color_panel);
	}

	void draw_column_name(const wchar_t *const text, const int column, const REAL card_top)
	{
		draw_text(text, RectF(column_left(column), card_top + card_padding, column_width, name_height), 13, color_muted, false,
			DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	void draw_wiper_step(Graphics &graphics)
	{
		const RectF row = wiper_step_row();
		RectF box = row;
		box.Inflate(-(settings_row_height + lapse_button_gap), 0);
		fill_rounded(graphics, box, corner_radius, color_field, color_field_border);
		const int step = current_state.options.wiper_step;
		const std::wstring text = std::to_wstring(step / 10) + localized(text_id::common_decimal_separator) + std::to_wstring(step % 10);
		draw_text(text.c_str(), box, 15, color_text, true, DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	void draw_hotkeys(Graphics &graphics)
	{
		const wchar_t *const unsupported = localized(text_id::common_not_supported_in_this_game_version);

		draw_section_label(localized(text_id::settings_menu_label), menu_label_top);
		draw_hotkey_hint(localized(text_id::settings_open_and_close), menu_label_top,
			capturing_hotkey && is_menu_hotkey(captured_use));
		draw_hotkey_card(graphics, menu_card_top, menu_card_height);
		for (int index = 0; index < settings::menu_hotkey_count; ++index)
		{
			draw_column_name((localized(text_id::settings_hotkey) + std::to_wstring(index + 1)).c_str(), index, menu_card_top);
		}
		const REAL notice_top = menu_card_top + field_offset + field_height + notice_gap;
		draw_notice(graphics, localized(text_id::settings_the_menu_can_also_be_opened_with_a), notice_top);
		draw_text(localized(text_id::settings_to_use_it_you_still_need_a_mouse),
			RectF(content_left, notice_top + notice_height, content_width, notice_height), 12, color_muted, false,
			DWRITE_TEXT_ALIGNMENT_CENTER);

		draw_section_label(localized(text_id::settings_walking_mode_label), walking_label_top);
		draw_hotkey_hint(!current_state.walking_supported ? unsupported
			: localized(text_id::settings_get_out_or_stand_up_inside), walking_label_top,
			capturing_hotkey && is_walking_hotkey(captured_use));
		draw_hotkey_card(graphics, walking_card_top, walking_card_height);
		draw_column_name(localized(text_id::settings_get_out_in), 0, walking_card_top);
		draw_column_name(localized(text_id::settings_stand_up_sit_down), 1, walking_card_top);
		draw_notice(graphics, localized(text_id::settings_your_vehicle_must_be_standing_with_the_parking),
			walking_card_top + field_offset + field_height + notice_gap);

		draw_section_label(localized(text_id::common_windshield_wipers_label), wiper_label_top);
		draw_hotkey_hint(!current_state.wipers_supported ? unsupported
			: localized(text_id::settings_faster_also_switches_them_on_slower_also_off), wiper_label_top,
			capturing_hotkey && (captured_use == settings::hotkey_use::wipers_slower || captured_use == settings::hotkey_use::wipers_faster));
		draw_hotkey_card(graphics, wiper_card_top, wiper_card_height);
		draw_column_name(localized(text_id::settings_slower), 0, wiper_card_top);
		draw_column_name(localized(text_id::settings_faster), 1, wiper_card_top);
		draw_column_name(localized(text_id::settings_stages_per_key_press), 2, wiper_card_top);
		draw_wiper_step(graphics);
		draw_notice(graphics, localized(text_id::settings_you_can_also_set_the_speed_under_controls),
			wiper_card_top + field_offset + field_height + notice_gap);

		draw_notice(graphics, localized(text_id::settings_click_a_field_and_press_the_new_key), hotkey_notice_top);
		draw_text(localized(text_id::settings_on_the_keyboard_every_field_also_accepts_combinations),
			RectF(content_left, hotkey_notice_top + notice_height, content_width, notice_height), 12, color_muted, false,
			DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	void draw_website(Graphics &graphics, const control &item)
	{
		const RectF &bounds = item.bounds;
		const bool highlighted = hovered_control == item.id || pressed_control == item.id;
		const Gdiplus::GraphicsState before = graphics.Save();
		graphics.TranslateTransform(bounds.X + website_logo_size / 2, bounds.Y + bounds.Height / 2 + 0.5f);
		graphics.ScaleTransform(website_logo_size / 16, website_logo_size / 16);
		draw_github_logo(graphics, color_text);
		graphics.Restore(before);

		const REAL left = bounds.X + website_text_offset;
		draw_text(website_text(), RectF(left, bounds.Y, bounds.Width - website_text_offset, bounds.Height), 14, color_highlight);
		if (highlighted)
		{
			const Gdiplus::SolidBrush brush(color_highlight);
			graphics.FillRectangle(&brush, left, bounds.GetBottom() - 4, bounds.Width - website_text_offset, 1.0f);
		}
	}

	void draw_info(Graphics &graphics)
	{
		draw_section_label(localized(text_id::settings_info_label), info_label_top);
		const REAL left = content_left + card_padding;
		REAL top = info_top;
		for (const info_row &row : info_rows())
		{
			draw_text(row.label, RectF(left, top, info_value_offset, info_row_height), 14, color_muted);
			for (const std::wstring &line : row.lines)
			{
				draw_text(line.c_str(), RectF(left + info_value_offset, top, card_content_width - info_value_offset, info_row_height),
					14, color_text);
				top += info_row_height;
			}
		}
		// The link itself is a control.
		draw_text(localized(text_id::settings_website), RectF(left, top, info_value_offset, info_row_height), 14, color_muted);
		top += info_row_height;
		draw_text(localized(text_id::settings_updates_have_to_be_downloaded_installed_manually),
			RectF(left + info_value_offset, top, card_content_width - info_value_offset, info_hint_height), 12, color_muted);
		const REAL bottom = top + info_hint_height + settings_padding;
		fill_rounded(graphics, RectF(content_left, info_top - settings_padding, content_width, bottom - info_top + settings_padding),
			corner_radius, color_panel);
	}

	// The card of a section with a single row.
	void draw_settings_card(Graphics &graphics, const REAL row_top)
	{
		fill_rounded(graphics,
			RectF(content_left, row_top - settings_padding, content_width, settings_row_height + 2 * settings_padding),
			corner_radius, color_panel);
	}

	void draw_lapse_duration(Graphics &graphics)
	{
		draw_section_label(localized(text_id::settings_time_lapse_label), lapse_label_top);
		draw_settings_card(graphics, lapse_top);

		const bool enabled = current_state.time_lapse_supported;
		const RectF row = lapse_row();
		RectF box = row;
		box.Inflate(-(row.Height + lapse_button_gap), 0);
		fill_rounded(graphics, box, corner_radius, enabled ? color_field : color_button_disabled, color_field_border);
		const std::wstring text = std::to_wstring(current_state.options.time_lapse_duration) + L" s";
		draw_text(text.c_str(), box, 15, enabled ? color_text : color_disabled, true, DWRITE_TEXT_ALIGNMENT_CENTER);

		const wchar_t *const lines[] = {
			localized(text_id::settings_real_seconds_per_in_game_hour_value_applies),
			localized(text_id::settings_speed_2_is_twice_and_speed_3_three)};
		const REAL left = row.GetRight() + card_padding;
		const REAL width = content_left + content_width - card_padding - left;
		for (int index = 0; index < 2; ++index)
		{
			draw_text(lines[index], RectF(left, row.Y + index * row.Height / 2, width, row.Height / 2), 12, color_muted);
		}
	}

	void draw_languages(Graphics &graphics)
	{
		draw_section_label(localized(text_id::settings_language_label), section_top);
		fill_rounded(graphics, RectF(content_left, language_top - settings_padding, content_width,
			language_rows * settings_row_height + (language_rows - 1) * language_gap + 2 * settings_padding), corner_radius, color_panel);
	}

	// A globe for the language.
	void draw_globe(Graphics &graphics)
	{
		constexpr REAL radius = 8.5f;
		const Gdiplus::Pen outline(color_tile_symbol, 1.6f);
		const Gdiplus::Pen grid(color_highlight, 1.4f);
		graphics.DrawEllipse(&grid, -radius * 0.45f, -radius, radius * 0.9f, 2 * radius);
		graphics.DrawLine(&grid, -radius, 0.0f, radius, 0.0f);
		graphics.DrawEllipse(&outline, -radius, -radius, 2 * radius, 2 * radius);
	}

	void draw_tab(Graphics &graphics)
	{
		if (active_category == category::hotkeys)
		{
			draw_hotkeys(graphics);
			return;
		}
		if (active_category == category::language)
		{
			draw_languages(graphics);
			return;
		}
		draw_section_label(localized(text_id::settings_menu_position_label), position_label_top);
		draw_settings_card(graphics, position_top);
		draw_text(localized(text_id::settings_drag_the_title_to_move_the_menu),
			RectF(content_left + card_padding + (card_content_width + 12) / 2, position_top, (card_content_width - 12) / 2, settings_row_height),
			12, color_muted, false, DWRITE_TEXT_ALIGNMENT_CENTER);

		draw_section_label(localized(text_id::settings_fuel_tank_battery_mode_label), tank_label_top);
		draw_settings_card(graphics, tank_top);

		draw_section_label(localized(text_id::settings_tuning_limits_label), limits_label_top);
		draw_text(current_state.options.realistic_tuning
				? localized(text_id::settings_depend_on_the_installed_engine)
				: localized(text_id::settings_the_same_for_all_engines),
			RectF(content_left, limits_label_top, content_width, 16), 12, color_muted, false, DWRITE_TEXT_ALIGNMENT_TRAILING);
		draw_settings_card(graphics, limits_top);

		draw_lapse_duration(graphics);
		draw_info(graphics);
	}

	void draw_category_tab(Graphics &graphics, const control &item)
	{
		const auto shown = static_cast<category>(item.id - control_settings_category_first);
		const text_id name = shown == category::general ? text_id::common_general
			: shown == category::hotkeys ? text_id::settings_hotkeys : text_id::settings_language;
		draw_symbol_tab(graphics, item, localized(name), shown == active_category,
			[&graphics, shown]
			{
				if (shown == category::general)
				{
					graphics.ScaleTransform(0.9f, 0.9f);
					// Like the symbol of the whole tab.
					draw_gear(graphics, 0, 0, color_tile_symbol);
					const Gdiplus::Pen ring(color_highlight, 2.2f);
					graphics.DrawEllipse(&ring, -4.7f, -4.7f, 9.4f, 9.4f);
				}
				else if (shown == category::language)
				{
					draw_globe(graphics);
				}
				else
				{
					draw_keyboard(graphics, color_tile_symbol, color_highlight);
				}
			});
	}

	void draw_control(Graphics &graphics, const control &item)
	{
		if (is_category(item.id))
		{
			draw_category_tab(graphics, item);
			return;
		}
		if (is_hotkey(item.id))
		{
			draw_hotkey_field(graphics, item);
			return;
		}
		if (is_language(item.id))
		{
			const int index = item.id - control_language_first;
			draw_button(graphics, item, language_names[index], index == static_cast<int>(current_state.options.menu_language));
			return;
		}
		switch (item.id)
		{
		case control_wiper_step_lower:
			draw_button(graphics, item, L"\u2212");
			break;
		case control_wiper_step_raise:
			draw_button(graphics, item, L"+");
			break;
		case control_center_menu:
			draw_button(graphics, item, localized(text_id::settings_center_menu));
			break;
		case control_website:
			draw_website(graphics, item);
			break;
		case control_default_values:
			draw_button(graphics, item,
				localized(text_id::settings_reset_all_settings_to_defaults));
			break;
		case control_fill:
			draw_button(graphics, item, localized(text_id::settings_fill), !can_drain());
			break;
		case control_fill_and_drain:
			draw_button(graphics, item, localized(text_id::settings_fill_drain), can_drain());
			break;
		case control_realistic_limits:
			draw_button(graphics, item, localized(text_id::common_realistic), current_state.options.realistic_tuning);
			break;
		case control_free_limits:
			draw_button(graphics, item, localized(text_id::settings_free), !current_state.options.realistic_tuning);
			break;
		case control_lapse_duration_lower:
			draw_button(graphics, item, L"\u2212");
			break;
		case control_lapse_duration_raise:
			draw_button(graphics, item, L"+");
			break;
		default:
			break;
		}
	}

	void start_hotkey_capture(const settings::hotkey_use use)
	{
		stop_hotkey_capture();
		capturing_hotkey = true;
		captured_use = use;
		controllers::discard_pressed();
		refresh();
	}

	void change_hotkey(const settings::hotkey_use use, const settings::hotkey &combination)
	{
		// Used at once, because another change can follow before the next update.
		current_state.options.hotkeys[use] = combination;
		request_settings_change(current_state.options);
		refresh();
	}

	// The hotkey stays selected if the combination cannot be used.
	void accept_hotkey(const settings::hotkey &combination)
	{
		const settings::hotkey_list &hotkeys = current_state.options.hotkeys;
		rejected_hotkey = settings::check_hotkey(combination);
		duplicate_hotkey = false;
		for (int index = 0; index < settings::hotkey_count; ++index)
		{
			duplicate_hotkey = duplicate_hotkey
				|| (static_cast<settings::hotkey_use>(index) != captured_use && hotkeys.items[index] == combination);
		}
		redraw_needed = true;
		if (rejected_hotkey == settings::hotkey_check::valid && !duplicate_hotkey)
		{
			stop_hotkey_capture();
			change_hotkey(captured_use, combination);
		}
	}

	// Called once per frame while the menu is visible.
	void update()
	{
		if (capturing_hotkey)
		{
			const controllers::button pressed = controllers::take_pressed();
			if (pressed.device != 0)
			{
				accept_hotkey({0, pressed.number, pressed.device});
			}
		}
		// The fields show whether the controllers are connected.
		if (shown_controllers != controllers::changes())
		{
			shown_controllers = controllers::changes();
			redraw_needed = redraw_needed || (active_tab == tab::settings && active_category == category::hotkeys);
		}
	}

	void initialize()
	{
		active_category = category::general;
	}

	void request_language(const settings::language language)
	{
		settings::values options = current_state.options;
		options.menu_language = language;
		request_settings_change(options);
	}

	void center_menu()
	{
		settings::values options = current_state.options;
		options.menu_position = settings::position();
		request_settings_change(options);
	}

	void open_website()
	{
		SHELLEXECUTEINFOW info{};
		info.cbSize = sizeof(info);
		// The game must not wait until the browser has started.
		info.fMask = SEE_MASK_ASYNCOK | SEE_MASK_FLAG_NO_UI;
		info.lpVerb = L"open";
		info.lpFile = TRUCKERTOOLBOX_WEBSITE;
		info.nShow = SW_SHOWNORMAL;
		if (!ShellExecuteExW(&info))
		{
			log_error("TruckerToolbox failed to open its website.");
		}
	}

	void step_lapse_duration(const int steps)
	{
		int &duration = current_state.options.time_lapse_duration;
		const int changed = duration + steps;
		const int limited = changed < settings::shortest_lapse_duration ? settings::shortest_lapse_duration
			: changed > settings::longest_lapse_duration ? settings::longest_lapse_duration : changed;
		if (limited != duration)
		{
			// Used at once, because several steps can follow before the next update.
			duration = limited;
			request_settings_change(current_state.options);
			refresh();
		}
	}

	void step_wipers(const int steps)
	{
		int &step = current_state.options.wiper_step;
		const int changed = step + steps;
		const int limited = changed < settings::lowest_wiper_step ? settings::lowest_wiper_step
			: changed > settings::highest_wiper_step ? settings::highest_wiper_step : changed;
		if (limited != step)
		{
			step = limited;
			request_settings_change(current_state.options);
			refresh();
		}
	}

	void press_step_button(const int id)
	{
		if (id == control_wiper_step_lower || id == control_wiper_step_raise)
		{
			step_wipers(id == control_wiper_step_raise ? 1 : -1);
			return;
		}
		step_lapse_duration(id == control_lapse_duration_raise ? 1 : -1);
	}

	bool hold(const int id, const LPARAM, const bool pressed)
	{
		if (pressed && (id == control_lapse_duration_lower || id == control_lapse_duration_raise
			|| id == control_wiper_step_lower || id == control_wiper_step_raise))
		{
			start_step(id, press_step_button);
		}
		return false;
	}

	void scroll(const REAL x, const REAL y, const int delta)
	{
		if (active_category == category::hotkeys)
		{
			if (pressed_control == control_none && wiper_step_row().Contains(x, y))
			{
				step_wipers(wheel_steps(delta));
			}
			return;
		}
		if (!current_state.time_lapse_supported || pressed_control != control_none || !lapse_row().Contains(x, y))
		{
			return;
		}
		step_lapse_duration(wheel_steps(delta));
	}

	void activate(const int id)
	{
		if (is_category(id))
		{
			active_category = static_cast<category>(id - control_settings_category_first);
			wheel_remainder = 0;
			stop_hotkey_capture();
			refresh();
			return;
		}
		if (is_hotkey(id))
		{
			start_hotkey_capture(static_cast<settings::hotkey_use>(id - control_hotkey_first));
			return;
		}
		if (is_hotkey_clear(id))
		{
			change_hotkey(static_cast<settings::hotkey_use>(id - control_hotkey_clear_first), settings::hotkey());
			return;
		}
		if (is_language(id))
		{
			request_language(static_cast<settings::language>(id - control_language_first));
			return;
		}
		switch (id)
		{
		case control_center_menu:
			center_menu();
			break;
		case control_website:
			open_website();
			break;
		case control_default_values:
			pending_request = {menu::action::reset_settings};
			break;
		case control_fill:
		case control_fill_and_drain:
		{
			settings::refuel_options options = current_state.options.refuel;
			options.drain_enabled = id == control_fill_and_drain;
			change_refuel_options(options);
			follow_current_fuel();
			break;
		}
		case control_realistic_limits:
		case control_free_limits:
			current_state.options.realistic_tuning = id == control_realistic_limits;
			request_settings_change(current_state.options);
			refresh();
			break;
		default:
			break;
		}
	}
}

namespace menu_ui
{
	bool capturing_hotkey = false;

	bool are_hotkeys_selected()
	{
		return active_category == category::hotkeys;
	}

	void stop_hotkey_capture()
	{
		rejected_hotkey = settings::hotkey_check::valid;
		duplicate_hotkey = false;
		redraw_needed = true;
		if (capturing_hotkey)
		{
			capturing_hotkey = false;
			// The button that removes the hotkey is shown again.
			refresh();
		}
	}

	void capture_hotkey(const int key)
	{
		if (key == VK_ESCAPE)
		{
			stop_hotkey_capture();
			return;
		}
		if (key == VK_CONTROL || key == VK_SHIFT || key == VK_MENU)
		{
			return;
		}
		accept_hotkey({(GetKeyState(VK_CONTROL) < 0 ? settings::modifier_control : 0U)
			| (GetKeyState(VK_SHIFT) < 0 ? settings::modifier_shift : 0U)
			| (GetKeyState(VK_MENU) < 0 ? settings::modifier_alt : 0U), key});
	}

	const page settings_page = []
	{
		page result;
		result.add_controls = add_controls;
		result.draw = draw_tab;
		result.draw_control = draw_control;
		result.activate = activate;
		result.hold = hold;
		result.release = stop_step;
		result.close = stop_step;
		result.scroll = scroll;
		result.update = update;
		result.initialize = initialize;
		return result;
	}();
}
