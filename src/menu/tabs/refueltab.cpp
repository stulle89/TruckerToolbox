#include "menu/tabs/tabs.h"

#include "menu/symbols.h"
#include "menu/timelapse.h"
#include "widget/widget.h"

#include <windowsx.h>

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace menu_ui;

// The fuel level or the charge, with the price and the duration of refueling.
namespace
{
	constexpr REAL fuel_card_height = 276;
	constexpr REAL fuel_padding = 24;
	constexpr REAL fuel_bar_height = 14;
	// The steps of the slider in liters, gallons or kWh. Smaller tanks, for example of cars, need smaller steps.
	constexpr int large_fuel_step = 5;
	constexpr int small_fuel_step = 1;
	constexpr float highest_small_capacity = 100;
	// Price and duration, below the card with the fuel level.
	constexpr REAL option_label_top = content_top + 22 + fuel_card_height + 22;
	constexpr REAL option_top = option_label_top + 22 + card_padding;
	constexpr REAL option_row_height = 38;
	constexpr REAL option_row_gap = 10;
	constexpr REAL refuel_lapse_top = option_top + 2 * option_row_height + option_row_gap + 12;
	constexpr REAL option_card_bottom = refuel_lapse_top + lapse_heading_height + lapse_heading_gap
		+ lapse_button_height + lapse_hint_gap + lapse_hint_height + 14;
	// The switch for the sleep mode is on the right of the buttons for the time lapse, only for electric vehicles.
	constexpr REAL refuel_sleep_left = content_left + content_width - fuel_padding - sleep_width;
	constexpr REAL refuel_sleep_top = refuel_lapse_top + lapse_heading_height + lapse_heading_gap
		+ (lapse_button_height - switch_height) / 2;
	// Fills the lower end of the tab.
	constexpr REAL refuel_button_height = 58;
	constexpr REAL option_value_width = 100;
	constexpr REAL option_button_gap = 6;
	constexpr REAL option_value_left = content_left + content_width - fuel_padding - option_row_height - option_button_gap
		- option_value_width;
	constexpr REAL check_box_size = 22;

	struct result_tile
	{
		const wchar_t *label;
		std::wstring value;
		bool valid;
	};

	// The expected result, shown until the level is reached.
	std::vector<result_tile> running_tiles;
	// Follows the current amount until the user picks another amount.
	unsigned int selected_fuel = 0;
	bool fuel_modified = false;

	REAL lapse_width()
	{
		constexpr REAL width = content_width - 2 * fuel_padding;
		return current_state.electric ? width - sleep_width - 24 : width;
	}

	RectF fuel_card()
	{
		return RectF(content_left, content_top + 22, content_width, fuel_card_height);
	}

	RectF fuel_bar()
	{
		const RectF card = fuel_card();
		return RectF(card.X + fuel_padding, card.Y + 116, card.Width - 2 * fuel_padding, fuel_bar_height);
	}

	REAL fuel_position(const REAL amount)
	{
		const RectF bar = fuel_bar();
		return bar.X + bar.Width * amount / current_state.fuel_capacity;
	}

	// The level to show, which is between the old and the new one while refueling.
	REAL shown_fuel()
	{
		const refueling::state &running = current_state.refueling;
		if (!running.active)
		{
			return static_cast<REAL>(current_state.fuel_amount);
		}
		const REAL first = static_cast<REAL>(running.first);
		return first + (static_cast<REAL>(running.target) - first) * running.progress;
	}

	// Fuel can only be removed if this is switched on, and never more can be added than
	// the tank holds.
	unsigned int limit_fuel(const int amount)
	{
		const int lowest = can_drain() ? 0 : static_cast<int>(current_state.fuel_amount);
		const int highest = static_cast<int>(current_state.fuel_capacity);
		return static_cast<unsigned int>(amount > highest ? highest : amount < lowest ? lowest : amount);
	}

	// The liters of one liter or gallon, whichever is shown.
	float unit_size()
	{
		return current_state.electric ? 1 : units::volume_size(current_state.units);
	}

	bool has_gallons()
	{
		return current_state.units.volume != units::volume_unit::liters;
	}

	std::wstring fuel_text(const float amount)
	{
		return current_state.electric ? data_text(amount, 0, L"kWh") : data_text(units::volume(current_state.units, amount), 0);
	}

	// Moves the amount by whole units, so that each step is visible.
	unsigned int fuel_in_units(const float count)
	{
		return limit_fuel(static_cast<int>(std::lround(count * unit_size())));
	}

	unsigned int fuel_at(const LPARAM position)
	{
		const RectF bar = fuel_bar();
		REAL part = (GET_X_LPARAM(position) / scale - bar.X) / bar.Width;
		part = part < 0 ? 0 : part > 1 ? 1 : part;
		if (part == 1)
		{
			return current_state.fuel_capacity;
		}
		const float capacity = current_state.fuel_capacity / unit_size();
		const int fuel_step = capacity <= highest_small_capacity ? small_fuel_step : large_fuel_step;
		const int steps = static_cast<int>(part * capacity / fuel_step + 0.5f);
		return fuel_in_units(static_cast<float>(steps * fuel_step));
	}

	// Price and duration are shown for the kind of truck the player drives.
	int &shown_price(settings::refuel_options &options)
	{
		return current_state.electric ? options.price_per_kwh : options.price_per_liter;
	}

	int &shown_time(settings::refuel_options &options)
	{
		return current_state.electric ? options.time_per_kwh : options.time_per_liter;
	}

	unsigned int added_fuel()
	{
		return selected_fuel > current_state.fuel_amount ? selected_fuel - current_state.fuel_amount : 0;
	}

	// The game only knows whole amounts of its first currency.
	unsigned int refuel_cost()
	{
		settings::refuel_options &options = current_state.options.refuel;
		return options.price_enabled ? (added_fuel() * static_cast<unsigned int>(shown_price(options)) + 50) / 100 : 0;
	}

	// In tenths of a second.
	unsigned int refuel_duration()
	{
		settings::refuel_options &options = current_state.options.refuel;
		return options.time_enabled ? added_fuel() * static_cast<unsigned int>(shown_time(options)) : 0;
	}

	bool can_pay()
	{
		return refuel_cost() == 0 || (current_state.money_available && current_state.money >= refuel_cost());
	}

	bool can_pass_time()
	{
		return refuel_duration() == 0 || can_change_time();
	}

	REAL option_row_top(const bool price)
	{
		return price ? option_top : option_top + option_row_height + option_row_gap;
	}

	RectF option_value_box(const bool price)
	{
		return RectF(option_value_left, option_row_top(price), option_value_width, option_row_height);
	}

	// Lowering the fuel level costs nothing and takes no time, the options are not used.
	bool is_draining()
	{
		return current_state.refueling.active ? current_state.refueling.target < current_state.refueling.first
			: selected_fuel < current_state.fuel_amount;
	}

	// The buttons that lower and raise the value are on both sides of it.
	void add_option_controls(const bool price)
	{
		settings::refuel_options &options = current_state.options.refuel;
		const bool enabled = !is_draining() && (price ? options.price_enabled : options.time_enabled);
		const int value = price ? shown_price(options) : shown_time(options);
		const RectF box = option_value_box(price);
		const REAL lower_left = box.X - option_button_gap - option_row_height;
		const REAL left = content_left + fuel_padding;
		controls.push_back({price ? control_price_enabled : control_time_enabled,
			RectF(left, box.Y, lower_left - 12 - left, box.Height), !is_draining()});
		controls.push_back({price ? control_price_lower : control_time_lower,
			RectF(lower_left, box.Y, option_row_height, box.Height),
			enabled && value > (price ? settings::lowest_price : settings::lowest_time)});
		controls.push_back({price ? control_price_raise : control_time_raise,
			RectF(box.GetRight() + option_button_gap, box.Y, option_row_height, box.Height),
			enabled && value < (price ? settings::highest_price : settings::highest_time)});
	}

	void add_controls()
	{
		if (!current_state.fuel_available)
		{
			return;
		}
		const bool changeable = !current_state.refueling.active
			&& (can_drain() || current_state.fuel_amount < current_state.fuel_capacity);
		const RectF bar = fuel_bar();
		controls.push_back({control_fuel_slider,
			RectF(bar.X - 14, bar.Y - 10, bar.Width + 28, bar.Height + 20), changeable});
		controls.push_back({control_refuel,
			RectF(content_left, menu_height() - footer_height - refuel_button_height, content_width, refuel_button_height),
			current_state.refueling.active
				|| (selected_fuel != current_state.fuel_amount && can_pay() && can_pass_time())});
		add_option_controls(true);
		add_option_controls(false);
		// The time lapse shows the duration of refueling.
		const bool time_passes = !is_draining()
			&& (current_state.options.refuel.time_enabled || current_state.time_lapse_active);
		add_lapse_controls(content_left + fuel_padding, refuel_lapse_top, lapse_width(), time_passes);
		if (current_state.electric)
		{
			add_sleep_switch(refuel_sleep_left, refuel_sleep_top, time_passes);
		}
	}

	void draw_fuel_slider(Graphics &graphics)
	{
		const RectF bar = fuel_bar();
		const REAL current = shown_fuel();
		const REAL selected = static_cast<REAL>(current_state.refueling.active ? current_state.refueling.target
			: selected_fuel);
		const unsigned int capacity = current_state.fuel_capacity;
		fill_rounded(graphics, bar, corner_radius, color_field);

		Gdiplus::GraphicsPath outline;
		add_rounded_rectangle(outline, bar, corner_radius);
		const Gdiplus::GraphicsState before = graphics.Save();
		graphics.SetClip(&outline, Gdiplus::CombineModeIntersect);
		const Gdiplus::SolidBrush current_brush(color_muted);
		const Gdiplus::SolidBrush added_brush(color_selected);
		const Gdiplus::SolidBrush removed_brush(color_removed);
		const REAL current_end = fuel_position(current);
		const REAL selected_end = fuel_position(selected);
		graphics.FillRectangle(&added_brush, bar.X, bar.Y, selected_end - bar.X, bar.Height);
		graphics.FillRectangle(&current_brush, bar.X, bar.Y, current_end - bar.X, bar.Height);
		if (selected < current)
		{
			graphics.FillRectangle(&removed_brush, selected_end, bar.Y, current_end - selected_end, bar.Height);
		}
		graphics.Restore(before);

		for (unsigned int quarter = 0; quarter <= 4; ++quarter)
		{
			wchar_t text[16]{};
			swprintf_s(text, L"%d", static_cast<int>(static_cast<float>(capacity) * quarter / 4 / unit_size() + 0.5f));
			const REAL x = bar.X + bar.Width * quarter / 4;
			const DWRITE_TEXT_ALIGNMENT alignment = quarter == 0 ? DWRITE_TEXT_ALIGNMENT_LEADING
				: quarter == 4 ? DWRITE_TEXT_ALIGNMENT_TRAILING : DWRITE_TEXT_ALIGNMENT_CENTER;
			const REAL left = quarter == 0 ? x : quarter == 4 ? x - 80 : x - 40;
			draw_text(text, RectF(left, bar.GetBottom() + 12, 80, 16), 11, color_muted, false, alignment);
		}

		if (current_state.refueling.active || current_state.fuel_amount < capacity || can_drain())
		{
			const bool active = hovered_control == control_fuel_slider || pressed_control == control_fuel_slider;
			const Gdiplus::PointF handle(selected_end, bar.Y + bar.Height / 2);
			draw_slider_handle(graphics, handle, active);
		}
	}

	void draw_check_box(Graphics &graphics, const control &item, const wchar_t *const text, const bool checked)
	{
		constexpr REAL size = check_box_size;
		const RectF box(item.bounds.X, item.bounds.Y + (item.bounds.Height - size) / 2, size, size);
		const bool hovered = hovered_control == item.id;
		if (item.enabled)
		{
			fill_rounded(graphics, box, corner_radius, checked ? color_selected : color_field,
				hovered ? color_highlight : checked ? color_selected : color_field_border);
		}
		else
		{
			fill_rounded(graphics, box, corner_radius, color_button_disabled, color_field_border);
		}
		if (checked)
		{
			Gdiplus::Pen pen(item.enabled ? color_text : color_disabled, 0.12f * size);
			pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
			pen.SetLineJoin(Gdiplus::LineJoinRound);
			const Gdiplus::PointF mark[] = {{box.X + 0.25f * size, box.Y + 0.52f * size},
				{box.X + 0.43f * size, box.Y + 0.7f * size}, {box.X + 0.75f * size, box.Y + 0.32f * size}};
			graphics.DrawLines(&pen, mark, 3);
		}
		const REAL text_left = box.GetRight() + 0.55f * size;
		draw_text(text, RectF(text_left, item.bounds.Y, item.bounds.GetRight() - text_left, item.bounds.Height), 15,
			!item.enabled ? color_disabled : checked ? color_text : color_muted, true);
	}

	void draw_option_value(Graphics &graphics, const bool price)
	{
		settings::refuel_options &options = current_state.options.refuel;
		const bool enabled = !is_draining() && (price ? options.price_enabled : options.time_enabled);
		// The settings are hundredths and tenths of a second for each liter.
		const std::wstring text = price ? money_text(shown_price(options) / 100.0 * unit_size(), 2)
			: data_text(shown_time(options) / 10.0f * unit_size(), 1, L"s");
		const RectF box = option_value_box(price);
		fill_rounded(graphics, box, corner_radius, enabled ? color_field : color_button_disabled, color_field_border);
		draw_text(text.c_str(), box, 15, enabled ? color_text : color_disabled, true, DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	void draw_refuel_options(Graphics &graphics)
	{
		const Color hint_color = is_draining() ? color_disabled : color_muted;
		draw_section_label(localized(text_id::refuel_options_label), option_label_top);
		draw_text(localized(text_id::refuel_hold_the_button_or_scroll_to_change_quickly),
			RectF(content_left, option_label_top, content_width, 16), 12, hint_color, false, DWRITE_TEXT_ALIGNMENT_TRAILING);
		const REAL card_top = option_top - card_padding;
		fill_rounded(graphics, RectF(content_left, card_top, content_width, option_card_bottom - card_top), corner_radius,
			color_panel);
		draw_option_value(graphics, true);
		draw_option_value(graphics, false);

		draw_lapse_heading(content_left + fuel_padding, refuel_lapse_top, lapse_width(),
			can_change_time() ? refuel_duration() / 600.0 : 0, hint_color);
		constexpr REAL lapse_hint_top = refuel_lapse_top + lapse_heading_height + lapse_heading_gap + lapse_button_height
			+ lapse_hint_gap;
		draw_text(!current_state.supported || current_state.time_lapse_supported
				? localized(text_id::refuel_time_lapse_is_only_visual_the_in_game)
				: localized(text_id::common_time_lapse_not_supported_in_this_game_version),
			RectF(content_left + fuel_padding, lapse_hint_top, lapse_width(), lapse_hint_height), 11, hint_color);
		if (current_state.electric)
		{
			draw_sleep_hint(refuel_sleep_left, lapse_hint_top, hint_color);
		}
	}

	// Above the switch, because the button for charging is below it.
	RectF tooltip_area(int)
	{
		return RectF(content_left, refuel_sleep_top - 4 - tooltip_height, content_width, tooltip_height);
	}

	void draw_tooltip(Graphics &graphics)
	{
		draw_sleep_tooltip(graphics, tooltip_area(hovered_control),
			localized(text_id::refuel_sleep_while_charging));
	}

	const wchar_t *refuel_button_text()
	{
		if (current_state.refueling.active)
		{
			if (is_draining())
			{
				return current_state.electric ? localized(text_id::refuel_stop_discharging)
					: localized(text_id::refuel_stop_draining);
			}
			return current_state.electric ? localized(text_id::refuel_stop_charging)
				: localized(text_id::refuel_stop_refueling);
		}
		if (!is_draining())
		{
			return refuel_text();
		}
		return current_state.electric ? localized(text_id::refuel_discharge) : localized(text_id::refuel_drain);
	}

	// Crosses out a symbol. The gap beside the line has the color of the background.
	void draw_strike(Graphics &graphics, const REAL x, const REAL y, const Color &color, const Color &background)
	{
		constexpr REAL reach = 14;
		Gdiplus::Pen pen(background, 7);
		graphics.DrawLine(&pen, x - reach, y + reach, x + reach, y - reach);
		pen.SetColor(color);
		pen.SetWidth(3);
		pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		graphics.DrawLine(&pen, x - reach, y + reach, x + reach, y - reach);
	}

	// The symbol and the text are centered together.
	void draw_refuel_button(Graphics &graphics, const control &item)
	{
		constexpr REAL text_size = 20;
		constexpr REAL symbol_width = 28;
		constexpr REAL gap = 14;
		const Color background = button_color(item);
		const Color color = item.enabled ? color_text : color_disabled;
		fill_rounded(graphics, item.bounds, corner_radius, background);
		const REAL text_width = measure_text(refuel_button_text(), text_size, true);
		const REAL left = item.bounds.X + (item.bounds.Width - symbol_width - gap - text_width) / 2;
		const REAL center_y = item.bounds.Y + item.bounds.Height / 2;
		if (current_state.electric)
		{
			draw_charging_plug(graphics, left + symbol_width / 2, center_y, color, background);
		}
		else
		{
			draw_fuel_nozzle(graphics, left + symbol_width / 2, center_y, color);
		}
		if (current_state.refueling.active)
		{
			draw_strike(graphics, left + symbol_width / 2, center_y, color, background);
		}
		draw_text(refuel_button_text(), RectF(left + symbol_width + gap, item.bounds.Y, text_width + 4, item.bounds.Height),
			text_size, color, true);
	}

	// Rounded to whole seconds, units without a value are left out.
	std::wstring duration_text(const unsigned int tenths)
	{
		const unsigned int seconds = (tenths + 5) / 10;
		const std::pair<unsigned int, const wchar_t *> parts[] = {
			{seconds / 3600, L" h"}, {seconds / 60 % 60, L" min"}, {seconds % 60, L" s"}};
		std::wstring text;
		for (const auto &part : parts)
		{
			if (part.first > 0)
			{
				text += (text.empty() ? L"" : L" ") + std::to_wstring(part.first) + part.second;
			}
		}
		return text.empty() ? L"0 s" : text;
	}

	// The result of refueling. Duration, cost and balance are only included if they are
	// switched on. If refueling is not possible, the label shows the reason.
	std::vector<result_tile> result_tiles()
	{
		const settings::refuel_options &options = current_state.options.refuel;
		const wchar_t *const unsupported = localized(text_id::refuel_not_supported);
		std::vector<result_tile> tiles;
		tiles.push_back({localized(text_id::refuel_new_level),
			fuel_text(static_cast<float>(selected_fuel)), true});
		if (selected_fuel < current_state.fuel_amount)
		{
			return tiles;
		}
		if (options.time_enabled)
		{
			tiles.push_back({can_pass_time() ? localized(text_id::refuel_duration) : unsupported,
				duration_text(refuel_duration()), can_pass_time()});
		}
		if (options.price_enabled)
		{
			tiles.push_back({localized(text_id::refuel_cost), money_text(refuel_cost()), true});
			const bool available = current_state.money_available;
			tiles.push_back({!available ? unsupported : can_pay() ? localized(text_id::refuel_new_balance)
					: localized(text_id::refuel_not_enough_money),
				available ? money_text(current_state.money - refuel_cost()) : L"\u2013", available && can_pay()});
		}
		return tiles;
	}

	void draw_result_tiles(Graphics &graphics, const RectF &bounds)
	{
		constexpr REAL gap = 8;
		constexpr REAL padding = 6;
		const std::vector<result_tile> tiles = current_state.refueling.active && !running_tiles.empty() ? running_tiles
			: result_tiles();
		const REAL width = (bounds.Width + gap) / tiles.size() - gap;
		REAL left = bounds.X;
		for (const result_tile &tile : tiles)
		{
			const RectF area(left, bounds.Y, width, bounds.Height);
			fill_rounded(graphics, area, corner_radius, color_outline);
			draw_text(tile.label, RectF(left, area.Y + 9, width, 16), 12, tile.valid ? color_muted : color_error, false,
				DWRITE_TEXT_ALIGNMENT_CENTER);
			// Long values are drawn smaller, so that they fit.
			REAL size = 16;
			const REAL text_width = measure_text(tile.value.c_str(), size, true);
			size = text_width > width - 2 * padding ? size * (width - 2 * padding) / text_width : size;
			draw_text(tile.value.c_str(), RectF(left, area.Y + 27, width, 22), size, tile.valid ? color_text : color_error,
				true, DWRITE_TEXT_ALIGNMENT_CENTER);
			left += width + gap;
		}
	}

	void draw_tab(Graphics &graphics)
	{
		const RectF card = fuel_card();
		draw_section_label(current_state.electric ? localized(text_id::refuel_battery_label) : localized(text_id::refuel_fuel_tank_label), content_top);
		fill_rounded(graphics, card, corner_radius, color_panel);
		if (!current_state.fuel_available)
		{
			const REAL center = card.Y + card.Height / 2;
			draw_fuel_pump(graphics, card.X + card.Width / 2, center - 26, color_disabled, color_disabled);
			draw_text(current_state.fuel_supported ? vehicle_needed_text()
					: localized(text_id::refuel_refueling_is_not_supported_in_this_game_version),
				RectF(card.X, center + 12, card.Width, 22), 14, color_muted, false, DWRITE_TEXT_ALIGNMENT_CENTER);
			return;
		}

		const refueling::state &running = current_state.refueling;
		const unsigned int current = running.active ? running.first : current_state.fuel_amount;
		const unsigned int selected = running.active ? running.target : selected_fuel;
		const unsigned int capacity = current_state.fuel_capacity;
		const RectF bar = fuel_bar();
		if (current_state.electric)
		{
			draw_battery(graphics, bar.X + 20, card.Y + 52, color_text, color_highlight);
		}
		else
		{
			draw_fuel_pump(graphics, bar.X + 22, card.Y + 52, color_text, color_highlight);
		}
		const RectF heading(bar.X + 64, card.Y + 26, bar.Width - 64, 18);
		const RectF amount(heading.X, card.Y + 46, heading.Width, 34);
		draw_text(localized(text_id::refuel_current_level), heading, 13, color_muted);
		draw_text(fuel_text(shown_fuel()).c_str(), amount, 26, color_text, true);
		draw_text(localized(text_id::refuel_capacity), heading, 13, color_muted, false, DWRITE_TEXT_ALIGNMENT_TRAILING);
		draw_text(fuel_text(static_cast<float>(capacity)).c_str(), amount, 26, color_text, true, DWRITE_TEXT_ALIGNMENT_TRAILING);
		draw_fuel_slider(graphics);
		draw_refuel_options(graphics);

		const RectF summary(bar.X, bar.GetBottom() + 38, bar.Width, 24);
		if (!current_state.refueling.active && current >= capacity && !can_drain())
		{
			draw_text(current_state.electric ? localized(text_id::refuel_the_battery_is_full) : localized(text_id::refuel_the_tank_is_full), summary, 15,
				color_highlight, true, DWRITE_TEXT_ALIGNMENT_CENTER);
			return;
		}
		if (selected == current)
		{
			draw_text(localized(text_id::refuel_drag_the_slider_scroll_for_single_steps), summary, 13, color_muted, false,
				DWRITE_TEXT_ALIGNMENT_CENTER);
			return;
		}
		const bool lowered = selected < current;
		const std::wstring text = (lowered ? L"\u2212 " : L"+ ") + fuel_text(static_cast<float>(lowered ? current - selected : selected - current));
		draw_text(text.c_str(), summary, 17, lowered ? color_error : color_highlight, true, DWRITE_TEXT_ALIGNMENT_CENTER);
		draw_result_tiles(graphics, RectF(bar.X, summary.GetBottom() + 8, bar.Width, 58));
	}

	void draw_control(Graphics &graphics, const control &item)
	{
		switch (item.id)
		{
		case control_lapse_off:
		case control_lapse_slow:
		case control_lapse_medium:
		case control_lapse_fast:
			draw_lapse_button(graphics, item);
			break;
		case control_sleep:
			draw_sleep_switch(graphics, item);
			break;
		case control_refuel:
			draw_refuel_button(graphics, item);
			break;
		case control_price_enabled:
			draw_check_box(graphics, item, current_state.electric ? localized(text_id::refuel_price_per_kwh)
					: has_gallons() ? localized(text_id::refuel_price_per_gallon) : localized(text_id::refuel_price_per_liter),
				current_state.options.refuel.price_enabled);
			break;
		case control_time_enabled:
			draw_check_box(graphics, item, current_state.electric ? localized(text_id::refuel_time_per_kwh)
					: has_gallons() ? localized(text_id::refuel_time_per_gallon) : localized(text_id::refuel_time_per_liter),
				current_state.options.refuel.time_enabled);
			break;
		case control_price_lower:
		case control_time_lower:
			draw_button(graphics, item, L"\u2212");
			break;
		case control_price_raise:
		case control_time_raise:
			draw_button(graphics, item, L"+");
			break;
		default:
			break;
		}
	}

	void select_fuel(const unsigned int amount)
	{
		selected_fuel = amount;
		fuel_modified = amount != current_state.fuel_amount;
		refresh();
	}

	void start_refueling()
	{
		pending_request = {selected_fuel < current_state.fuel_amount ? menu::action::drain : menu::action::refuel,
			selected_fuel};
		pending_request.cost = refuel_cost();
		pending_request.duration = refuel_duration();
		running_tiles = result_tiles();
		fuel_modified = false;
		refresh();
	}

	void step_option(const bool price, const int steps)
	{
		settings::refuel_options options = current_state.options.refuel;
		int &value = price ? shown_price(options) : shown_time(options);
		const int lowest = price ? settings::lowest_price : settings::lowest_time;
		const int highest = price ? settings::highest_price : settings::highest_time;
		const int changed = value + steps * (price ? settings::price_step : settings::time_step);
		value = changed < lowest ? lowest : changed > highest ? highest : changed;
		if (options != current_state.options.refuel)
		{
			change_refuel_options(options);
		}
	}

	bool is_step_button(const int id)
	{
		return id == control_price_lower || id == control_price_raise || id == control_time_lower
			|| id == control_time_raise;
	}

	void press_step_button(const int id)
	{
		step_option(id == control_price_lower || id == control_price_raise,
			id == control_price_raise || id == control_time_raise ? 1 : -1);
	}

	// Returns whether the mouse is over one of the values or its buttons.
	bool scroll_option(const REAL x, const REAL y, const int delta)
	{
		for (const bool price : {true, false})
		{
			RectF area = option_value_box(price);
			area.Inflate(option_button_gap + option_row_height, 0);
			const settings::refuel_options &options = current_state.options.refuel;
			if (!area.Contains(x, y) || is_draining() || !(price ? options.price_enabled : options.time_enabled))
			{
				continue;
			}
			wheel_remainder += delta;
			const int steps = wheel_remainder / WHEEL_DELTA;
			wheel_remainder %= WHEEL_DELTA;
			step_option(price, steps);
			return true;
		}
		return false;
	}

	void activate(const int id)
	{
		switch (id)
		{
		case control_lapse_off:
		case control_lapse_slow:
		case control_lapse_medium:
		case control_lapse_fast:
			request_lapse_speed(static_cast<settings::time_lapse_speed>(id - control_lapse_off));
			break;
		case control_sleep:
			toggle_sleep();
			break;
		case control_price_enabled:
		case control_time_enabled:
		{
			settings::refuel_options options = current_state.options.refuel;
			bool &enabled = id == control_price_enabled ? options.price_enabled : options.time_enabled;
			enabled = !enabled;
			change_refuel_options(options);
			break;
		}
		case control_refuel:
			if (current_state.refueling.active)
			{
				pending_request = {menu::action::stop_refueling};
			}
			else
			{
				start_refueling();
			}
			break;
		default:
			break;
		}
	}

	REAL bottom()
	{
		return option_card_bottom + 16 + refuel_button_height;
	}

	bool hold(const int id, const LPARAM position, const bool pressed)
	{
		if (id == control_fuel_slider)
		{
			select_fuel(fuel_at(position));
			return true;
		}
		if (pressed && is_step_button(id))
		{
			start_step(id, press_step_button);
		}
		return false;
	}

	void release()
	{
		stop_step();
	}

	void scroll(const REAL x, const REAL y, const int delta)
	{
		if (!current_state.fuel_available || current_state.refueling.active || pressed_control != control_none
			|| scroll_option(x, y, delta) || !fuel_card().Contains(x, y))
		{
			return;
		}
		wheel_remainder += delta;
		const int steps = wheel_remainder / WHEEL_DELTA;
		wheel_remainder %= WHEEL_DELTA;
		if (steps != 0)
		{
			select_fuel(fuel_in_units(std::round(selected_fuel / unit_size()) + steps));
		}
	}

	void open()
	{
		// The currencies of the game.
		widget::request_assets();
		fuel_modified = false;
		follow_current_fuel();
	}

	void close()
	{
		stop_step();
	}
}

namespace menu_ui
{
	const wchar_t *refuel_text()
	{
		return current_state.electric ? localized(text_id::refuel_charge) : localized(text_id::refuel_refuel);
	}

	bool can_drain()
	{
		return current_state.options.refuel.drain_enabled;
	}

	void change_refuel_options(const settings::refuel_options &options)
	{
		current_state.options.refuel = options;
		request_settings_change(current_state.options);
		refresh();
	}

	void follow_current_fuel()
	{
		if (!current_state.fuel_available || !fuel_modified)
		{
			selected_fuel = current_state.fuel_amount;
			fuel_modified = false;
			return;
		}
		selected_fuel = limit_fuel(static_cast<int>(selected_fuel));
		fuel_modified = selected_fuel != current_state.fuel_amount;
	}

	bool is_refueling()
	{
		return current_state.refueling.active || pending_request.type == menu::action::refuel
			|| pending_request.type == menu::action::drain;
	}

	const page refuel_page = []
	{
		page result;
		result.add_controls = add_controls;
		result.bottom = bottom;
		result.draw = draw_tab;
		result.draw_control = draw_control;
		result.activate = activate;
		result.hold = hold;
		result.release = release;
		result.scroll = scroll;
		result.open = open;
		result.close = close;
		result.follow_state = follow_current_fuel;
		result.has_tooltip = has_sleep_tooltip;
		result.tooltip_area = tooltip_area;
		result.draw_tooltip = draw_tooltip;
		return result;
	}();
}
