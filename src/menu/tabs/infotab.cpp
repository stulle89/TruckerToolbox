#include "menu/symbols.h"
#include "menu/tabs/tabs.h"

#include <cmath>
#include <string>
#include <vector>

using namespace menu_ui;

// The values of the vehicle that the telemetry and the memory of the game provide.
namespace
{
	// One card for each group of values, starting with its heading.
	constexpr REAL data_top = content_top + 22;
	constexpr REAL data_line_height = 21;
	constexpr REAL data_padding = 7;
	constexpr REAL data_card_gap = 6;
	constexpr REAL data_value_offset = 220;
	// Most values change constantly, which would be hard to read and slow to draw.
	constexpr ULONGLONG data_interval = 250;

	// The card with the buttons to leave the vehicle is always at the bottom of the menu. It is a little closer to the footer than
	// in other tabs, so that its heading has some distance to the card above.
	constexpr REAL walking_card_offset = 10;
	constexpr REAL walking_padding = 12;
	constexpr REAL walking_button_height = 38;
	constexpr REAL walking_button_gap = 10;
	constexpr REAL walking_card_height = 2 * walking_padding + 2 * walking_button_height + walking_button_gap + 24;

	// A line of the info tab. A heading starts a new card.
	struct data_line
	{
		bool heading;
		std::wstring label;
		std::wstring value;
		REAL top;
	};

	// The lines as they are shown at the moment.
	std::vector<data_line> data_lines;
	ULONGLONG data_updated = 0;

	// The amount followed by the size of the tank, if it is known.
	std::wstring level_text(const units::amount &level, const units::amount &capacity)
	{
		return !std::isfinite(level.value) || !std::isfinite(capacity.value) ? data_text(level, 0)
			: data_text(level.value, 0, L"") + L"/ " + data_text(capacity, 0);
	}

	std::wstring pressure_text(const float psi)
	{
		return data_text(units::pressure(current_state.units, psi), current_state.units.psi ? 0 : 1);
	}

	std::vector<data_line> read_data_lines()
	{
		std::vector<data_line> lines;
		if (!current_state.truck_configured)
		{
			return lines;
		}
		REAL top = data_top + data_padding;
		const auto add = [&](const wchar_t *const label, const std::wstring &value)
		{
			lines.push_back({false, label, value.empty() ? L"\u2013" : value, top});
			top += data_line_height;
		};
		const auto add_heading = [&](const wchar_t *const label)
		{
			top += lines.empty() ? 0 : 2 * data_padding + data_card_gap;
			lines.push_back({true, label, L"", top});
			top += data_line_height;
		};
		const menu::vehicle_data &data = current_state.data;
		const bool electric = current_state.electric;
		const units::options &units = current_state.units;

		add_heading(localized(text_id::common_general));
		add(localized(text_id::info_model),
			data.brand + (data.brand.empty() || data.model.empty() ? L"" : L" ") + data.model);
		add(localized(text_id::info_license_plate), data.license_plate);
		add(localized(text_id::info_odometer), data_text(units::distance(units, data.odometer), 0));
		// The game describes the length of a bus or the body of a car here.
		add(vehicle_text(text_id::common_cabin, text_id::info_body, text_id::info_body), data.cabin);
		add(localized(text_id::info_chassis), data.chassis);

		add_heading(localized(text_id::info_engine_and_transmission));
		add(localized(text_id::common_engine_power), data.power);
		add(localized(text_id::common_torque), data.torque);
		add(localized(text_id::common_transmission), data.transmission);

		add_heading(localized(text_id::info_brakes));
		add(localized(text_id::info_air_pressure), pressure_text(data.air_pressure));
		add(localized(text_id::info_temperature), data_text(units::temperature(units, data.brake_temperature), 0));

		add_heading(electric ? localized(text_id::info_battery) : localized(text_id::info_fuel_and_adblue));
		add(electric ? localized(text_id::info_charge) : localized(text_id::info_fuel_level),
			electric ? level_text({data.fuel_amount, L"kWh"}, {data.fuel_capacity, L"kWh"})
				: level_text(units::volume(units, data.fuel_amount), units::volume(units, data.fuel_capacity)));
		add(localized(text_id::info_average_consumption),
			data_text(electric ? units::electric_consumption(units, data.fuel_consumption)
				: units::consumption(units, data.fuel_consumption), 1));
		add(localized(text_id::info_estimated_range), data_text(units::distance(units, data.fuel_range), 0));
		if (!electric)
		{
			// Old trucks have no tank for AdBlue.
			add(localized(text_id::info_adblue_level), data.adblue_capacity <= 0 ? L""
					: level_text(units::volume(units, data.adblue_amount), units::volume(units, data.adblue_capacity)));
		}

		add_heading(localized(text_id::info_oil_coolant_and_starter_battery));
		add(localized(text_id::info_oil_pressure), pressure_text(data.oil_pressure));
		add(localized(text_id::info_oil_temperature), data_text(units::temperature(units, data.oil_temperature), 0));
		add(localized(text_id::info_coolant_temperature), data_text(units::temperature(units, data.water_temperature), 0));
		add(localized(text_id::info_battery_voltage), data_text(data.battery_voltage, 1, L"V"));
		return lines;
	}

	RectF data_value_box(const data_line &line)
	{
		return RectF(content_left + card_padding + data_value_offset, line.top, card_content_width - data_value_offset,
			data_line_height);
	}

	RectF walking_card()
	{
		return RectF(content_left, menu_height() - footer_height + walking_card_offset - walking_card_height, content_width, walking_card_height);
	}

	void add_walking_controls()
	{
		const RectF card = walking_card();
		const REAL width = (card_content_width - walking_button_gap) / 2;
		const REAL left = card.X + card_padding;
		const REAL top = card.Y + walking_padding;
		controls.push_back({control_leave_vehicle, RectF(left, top, width, walking_button_height),
			current_state.walking_supported && (!current_state.walking || current_state.standing) && current_state.leaving_available});
		controls.push_back({control_enter_vehicle,
			RectF(left + width + walking_button_gap, top, width, walking_button_height),
			current_state.walking_supported && current_state.walking && !current_state.standing});
		const REAL standing_top = top + walking_button_height + walking_button_gap;
		controls.push_back({control_stand_up, RectF(left, standing_top, width, walking_button_height),
			current_state.standing_supported && !current_state.walking && current_state.leaving_available
				&& current_state.standing_possible});
		controls.push_back({control_sit_down,
			RectF(left + width + walking_button_gap, standing_top, width, walking_button_height), current_state.standing});
	}

	void draw_walking(Graphics &graphics)
	{
		const RectF card = walking_card();
		draw_section_label(localized(text_id::info_on_foot_label), card.Y - 22);
		fill_rounded(graphics, card, corner_radius, color_panel);
		draw_notice(graphics, !current_state.walking_supported
			? localized(text_id::common_not_supported_in_this_game_version)
			: current_state.standing ? localized(text_id::info_esc_or_a_menu_of_the_game_seat)
			: current_state.walking ? localized(text_id::info_esc_or_a_menu_of_the_game_also)
			: !current_state.truck_configured ? localized(text_id::common_available_once_you_have_a_vehicle)
			: !current_state.leaving_available ? localized(text_id::info_only_available_while_your_vehicle_is_standing_with)
			: !current_state.standing_possible ? localized(text_id::info_standing_up_is_not_possible_in_this_vehicle)
			: localized(text_id::info_walk_with_the_keys_from_the_options_of),
			card.Y + walking_padding + 2 * walking_button_height + walking_button_gap + 8);
	}

	void draw_walking_button(Graphics &graphics, const control &item)
	{
		const bool outside = item.id == control_leave_vehicle || item.id == control_enter_vehicle;
		draw_symbol_button(graphics, item, item.id == control_leave_vehicle ? localized(text_id::info_get_out)
			: item.id == control_enter_vehicle ? localized(text_id::info_get_in)
			: item.id == control_stand_up ? localized(text_id::info_stand_up) : localized(text_id::info_sit_down),
			[&](const Color &color)
			{
				if (outside)
				{
					draw_get_out_icon(graphics, item.id == control_leave_vehicle, color);
				}
				else
				{
					draw_person_icon(graphics, item.id == control_stand_up, color);
				}
			});
	}

	void activate(const int id)
	{
		pending_request = {id == control_leave_vehicle ? menu::action::leave_vehicle
			: id == control_stand_up ? menu::action::stand_up : menu::action::enter_vehicle, 0};
	}

	void draw_tab(Graphics &graphics)
	{
		draw_walking(graphics);
		draw_section_label(vehicle_text(text_id::info_truck_label, text_id::info_bus, text_id::info_car_label), content_top);
		if (data_lines.empty())
		{
			const RectF card(content_left, data_top, content_width, 120);
			fill_rounded(graphics, card, corner_radius, color_panel);
			draw_text(vehicle_needed_text(), card, 14, color_muted, false, DWRITE_TEXT_ALIGNMENT_CENTER);
			return;
		}
		for (size_t index = 0; index < data_lines.size(); ++index)
		{
			const data_line &line = data_lines[index];
			if (line.heading)
			{
				size_t end = index + 1;
				while (end < data_lines.size() && !data_lines[end].heading)
				{
					++end;
				}
				fill_rounded(graphics, RectF(content_left, line.top - data_padding, content_width,
					(end - index) * data_line_height + 2 * data_padding), corner_radius, color_panel);
			}
			draw_text(line.label.c_str(), RectF(content_left + card_padding, line.top, card_content_width, data_line_height),
				14, line.heading ? color_highlight : color_muted, line.heading);
			draw_text(line.value.c_str(), data_value_box(line), 14, color_text);
		}
	}

	// The lines have to be read again as well.
	void add_controls()
	{
		data_lines = read_data_lines();
		data_updated = GetTickCount64();
		add_walking_controls();
	}

	// Redraws only the area with the values that have changed.
	void update_data()
	{
		if (active_tab != tab::info || GetTickCount64() - data_updated < data_interval)
		{
			return;
		}
		data_updated = GetTickCount64();
		const std::vector<data_line> latest = read_data_lines();
		if (latest.size() != data_lines.size())
		{
			refresh();
			return;
		}
		RectF changed;
		for (size_t index = 0; index < latest.size(); ++index)
		{
			if (latest[index].value != data_lines[index].value)
			{
				const RectF box = data_value_box(latest[index]);
				if (changed.IsEmptyArea())
				{
					changed = box;
				}
				RectF::Union(changed, changed, box);
			}
		}
		data_lines = latest;
		if (!changed.IsEmptyArea())
		{
			hover_areas.push_back(changed);
		}
	}
}

namespace menu_ui
{
	const page info_page = []
	{
		page result;
		result.add_controls = add_controls;
		result.draw = draw_tab;
		result.draw_control = draw_walking_button;
		result.activate = activate;
		result.update = update_data;
		return result;
	}();
}
