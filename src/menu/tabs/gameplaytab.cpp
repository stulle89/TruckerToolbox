#include "menu/tabs/tabs.h"

#include "graphics/barriers.h"
#include "menu/colorpicker.h"
#include "widget/widget.h"

#include <windowsx.h>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <string>

using namespace menu_ui;

// The map that opens while driving, the money and the experience points for jobs, the traffic, the passengers of a bus,
// and the symbols and the collision of blocked roads and gates.
namespace
{
	constexpr REAL card_top = content_top + category_height + 16 + 22;

	constexpr REAL button_top = card_top + card_padding;
	constexpr REAL button_height = 40;
	constexpr REAL button_gap = 12;
	constexpr REAL notice_gap = 12;
	constexpr REAL notice_height = 18;
	constexpr REAL map_card_bottom = button_top + button_height + notice_gap + notice_height + card_padding;

	// The cards for the blocked roads and the gates have rows with two buttons behind their name.
	constexpr REAL barrier_name_width = color_label_width;
	constexpr REAL barrier_notice_step = 24;
	constexpr REAL barrier_row_gap = 18;
	// The controls for the color of the dots are only shown if the dots are selected.
	constexpr REAL dot_color_gap = 14;
	constexpr REAL dot_slider_gap = 12;
	constexpr REAL dot_color_height = 2 * dot_color_gap + color_row_height + color_slider_count * color_slider_height
		+ (color_slider_count - 1) * dot_slider_gap;

	// Both cards have a row for trucks and one for buses: the name above the base value, the slider with its
	// value, and the button for the default.
	constexpr REAL reward_row_height = 38;
	constexpr REAL reward_row_gap = 18;
	constexpr REAL reward_card_height = 2 * card_padding + 2 * reward_row_height + reward_row_gap;
	constexpr REAL reward_card_gap = 16 + 22;
	constexpr REAL reward_name_width = 154;
	constexpr REAL reward_value_width = 52;
	constexpr REAL reward_button_width = 74;
	constexpr REAL reward_bar_top = 5;
	constexpr REAL reward_bar_height = 14;
	constexpr REAL reward_label_gap = 8;
	constexpr REAL reward_label_height = 16;
	constexpr REAL reward_notices_top = card_top + 2 * reward_card_height + reward_card_gap + 16;
	constexpr REAL reward_notice_step = 24;

	// The card for the passengers has buttons for the presets, and the same rows, one for each reaction.
	constexpr REAL preset_gap = 8;
	constexpr REAL preset_height = 34;
	constexpr REAL passenger_rows_top = card_top + card_padding + preset_height + 20;
	constexpr REAL passenger_card_height = passenger_rows_top - card_top + card_padding + settings::passenger_count * reward_row_height
		+ (settings::passenger_count - 1) * reward_row_gap;
	constexpr REAL passenger_notices_top = card_top + passenger_card_height + 16;

	// The card for drunk passengers has a button for each level.
	constexpr REAL drunk_card_top = passenger_notices_top + 3 * reward_notice_step + 16 + 22;
	constexpr REAL drunk_card_height = 2 * card_padding + preset_height;

	// The card for the traffic has one row with a slider, and its notices below it.
	constexpr REAL traffic_row_top = card_top + card_padding;
	constexpr REAL traffic_notices_top = traffic_row_top + reward_row_height + 16;
	constexpr REAL traffic_card_height = traffic_notices_top - card_top + 2 * reward_notice_step + card_padding - 6;

	// The card for the road events has a low row for each kind, with labels only below the last slider, and its notice.
	constexpr REAL event_card_top = card_top + traffic_card_height + 16 + 22;
	constexpr REAL event_row_height = 24;
	constexpr REAL event_row_step = 34;
	constexpr REAL event_notice_top = event_card_top + card_padding + (settings::event_count - 1) * event_row_step + reward_bar_top
		+ reward_bar_height + reward_label_gap + reward_label_height + 11;
	constexpr REAL event_card_height = event_notice_top - event_card_top + reward_notice_step + card_padding - 6;
	constexpr REAL frame_rate_notice_top = event_card_top + event_card_height + 16;

	enum class category
	{
		map,
		economy,
		traffic,
		passengers,
		barriers
	};
	category active_category = category::map;

	const wchar_t *unsupported_text()
	{
		return localized(text_id::common_not_supported_in_this_game_version);
	}

	const wchar_t *coaches_text()
	{
		return localized(text_id::gameplay_requires_the_coaches_dlc);
	}

	bool is_category(const int id)
	{
		return id >= control_gameplay_category_first && id < control_gameplay_category_first + gameplay_category_count;
	}

	bool is_reward_slider(const int id)
	{
		return id >= control_reward_slider_first && id < control_reward_default_first;
	}

	bool is_reward_button(const int id)
	{
		return id >= control_reward_default_first && id < control_after_rewards;
	}

	bool is_passenger_slider(const int id)
	{
		return id >= control_passenger_slider_first && id < control_passenger_default_first;
	}

	bool is_passenger_button(const int id)
	{
		return id >= control_passenger_default_first && id < control_passenger_preset_first;
	}

	bool is_passenger_preset(const int id)
	{
		return id >= control_passenger_preset_first && id < control_after_passengers;
	}

	bool is_drunk_button(const int id)
	{
		return id >= control_drunk_first && id < control_after_drunk;
	}

	bool is_event_slider(const int id)
	{
		return id >= control_event_slider_first && id < control_event_default_first;
	}

	bool is_event_button(const int id)
	{
		return id >= control_event_default_first && id < control_event_name_first;
	}

	bool is_event_name(const int id)
	{
		return id >= control_event_name_first && id < control_after_events;
	}

	bool is_ats()
	{
		return current_state.game == game_kind::ats;
	}

	// ATS has no buses.
	bool is_category_shown(const category shown)
	{
		return shown != category::passengers || !is_ats();
	}

	// The rewards are numbered like in the settings.
	bool is_reward_available(const int reward)
	{
		const bool truck = reward % 2 == 0;
		// Jobs with a car earn no experience points.
		return current_state.rewards_supported && (truck
			|| (is_ats() ? reward < 2 && current_state.car_rewards_supported : !current_state.coaches_missing));
	}

	bool are_passengers_available()
	{
		return current_state.passengers_supported && !current_state.coaches_missing;
	}

	bool are_drunk_passengers_available()
	{
		return current_state.drunk_passengers_supported && !current_state.coaches_missing;
	}

	settings::passenger_factors preset_factors(const int id)
	{
		settings::passenger_factors result;
		for (int &factor : result.values)
		{
			factor = settings::passenger_presets[id - control_passenger_preset_first];
		}
		return result;
	}

	RectF reward_card(const bool experience)
	{
		return RectF(content_left, card_top + (experience ? reward_card_height + reward_card_gap : 0), content_width,
			reward_card_height);
	}

	// The rewards are numbered like in the settings.
	RectF reward_row(const int reward)
	{
		return RectF(content_left + card_padding,
			reward_card(reward >= 2).Y + card_padding + reward % 2 * (reward_row_height + reward_row_gap), card_content_width,
			reward_row_height);
	}

	RectF passenger_row(const int passenger)
	{
		return RectF(content_left + card_padding, passenger_rows_top + passenger * (reward_row_height + reward_row_gap),
			card_content_width, reward_row_height);
	}

	RectF traffic_row()
	{
		return RectF(content_left + card_padding, traffic_row_top, card_content_width, reward_row_height);
	}

	RectF event_row(const int event)
	{
		return RectF(content_left + card_padding, event_card_top + card_padding + event * event_row_step, card_content_width,
			event_row_height);
	}

	RectF slider_bar(const RectF &row)
	{
		return RectF(row.X + reward_name_width, row.Y + reward_bar_top,
			row.Width - reward_name_width - reward_value_width - button_gap - reward_button_width, reward_bar_height);
	}

	// The slider has steps of 0.1 up to 1, of 1 up to 25 and of 5 up to 50, which are all equally long. Factors
	// between two steps, for example from an older settings file, have a position between them.
	constexpr int fine_reward_steps = 10;
	constexpr int medium_reward_steps = 24;
	constexpr int reward_steps = fine_reward_steps + medium_reward_steps + 5;

	constexpr double reward_position(const int factor)
	{
		return factor <= 10 ? factor : factor <= 250 ? fine_reward_steps + (factor - 10) / 10.0
			: fine_reward_steps + medium_reward_steps + (factor - 250) / 50.0;
	}

	constexpr int reward_at(const int step)
	{
		return step <= fine_reward_steps ? step
			: step <= fine_reward_steps + medium_reward_steps ? 10 + (step - fine_reward_steps) * 10
			: 250 + (step - fine_reward_steps - medium_reward_steps) * 50;
	}
	static_assert(reward_at(reward_steps) == settings::highest_reward);
	static_assert(reward_position(settings::highest_reward) == reward_steps);

	// The factor after the given number of steps. The first one leads from between two steps to the next one.
	int moved_reward(const int factor, const int steps)
	{
		const double position = reward_position(factor);
		const int start = static_cast<int>(steps > 0 ? std::floor(position) : std::ceil(position));
		return reward_at((std::min)((std::max)(start + steps, 0), reward_steps));
	}

	void select_reward(const int reward, const int factor)
	{
		int &selected = current_state.options.rewards[reward];
		const int limited = (std::min)((std::max)(factor, settings::lowest_reward), settings::highest_reward);
		if (!is_reward_available(reward) || limited == selected)
		{
			return;
		}
		selected = limited;
		request_settings_change(current_state.options);
		refresh();
	}

	void select_passenger(const int passenger, const int factor)
	{
		int &selected = current_state.options.passengers[passenger];
		const int limited = (std::min)((std::max)(factor, 0), settings::highest_passenger);
		if (!are_passengers_available() || limited == selected)
		{
			return;
		}
		selected = limited;
		request_settings_change(current_state.options);
		refresh();
	}

	void select_traffic(const int density)
	{
		int &selected = current_state.options.traffic_density;
		const int limited = (std::min)((std::max)(density, 0), settings::highest_traffic);
		if (!current_state.traffic_supported || limited == selected)
		{
			return;
		}
		selected = limited;
		request_settings_change(current_state.options);
		refresh();
	}

	void select_event(const int event, const int factor)
	{
		int &selected = current_state.options.events[event];
		const int limited = (std::min)((std::max)(factor, 0), settings::highest_event);
		if (!current_state.road_events_supported || limited == selected)
		{
			return;
		}
		selected = limited;
		request_settings_change(current_state.options);
		refresh();
	}

	// The slider and the button for the default.
	void add_row_controls(const RectF &row, const int slider, const int button, const REAL height = 30)
	{
		RectF area = slider_bar(row);
		area.Inflate(10, 7);
		controls.push_back({slider, area, true});
		controls.push_back({button, RectF(row.GetRight() - reward_button_width, row.Y, reward_button_width, height), true});
	}

	bool is_dot_color(const int id)
	{
		return id >= control_barrier_color_first && id < control_map_mode_menu;
	}

	// The dots only have a color if they are shown.
	bool has_dot_color()
	{
		return current_state.barriers_supported && current_state.options.barrier_dots;
	}

	color_picker dot_picker()
	{
		color_picker result;
		result.first = control_barrier_color_first;
		result.row = RectF(content_left + card_padding, button_top + button_height + dot_color_gap, card_content_width,
			color_row_height);
		result.sliders_top = result.row.GetBottom() + dot_color_gap;
		result.slider_gap = dot_slider_gap;
		result.swatches = arrow_swatches;
		result.selected = current_state.options.barrier_color;
		result.change = [](const color_picker &) -> settings::map_color & { return current_state.options.barrier_color; };
		result.standard = barriers::standard_color;
		return result;
	}

	// The notice for the symbols is below them and their color.
	REAL symbol_notice_top()
	{
		return button_top + button_height + (has_dot_color() ? dot_color_height : 0) + notice_gap;
	}

	// The row for the collision with one notice below it, or two while it is off.
	REAL collision_height(const bool supported, const bool open)
	{
		return button_height + (supported ? notice_gap + notice_height : 0) + (supported && open ? barrier_notice_step : 0);
	}

	// The collision is below the symbols.
	REAL road_block_row_top()
	{
		return (current_state.barriers_supported ? symbol_notice_top() + notice_height : button_top + button_height)
			+ barrier_row_gap;
	}

	RectF blocked_road_card()
	{
		return RectF(content_left, card_top, content_width, road_block_row_top() + card_padding - card_top
			+ collision_height(current_state.road_blocks_supported, current_state.options.open_road_blocks));
	}

	RectF toll_gate_card()
	{
		return RectF(content_left, blocked_road_card().GetBottom() + 16 + 22, content_width, 2 * card_padding
			+ collision_height(current_state.toll_gates_supported, current_state.options.open_toll_gates));
	}

	// Two buttons with consecutive ids in a row, with space for a name in front of them.
	void add_two_buttons(const int first, const REAL top, const REAL name_width = 0)
	{
		const REAL width = (card_content_width - name_width - button_gap) / 2;
		for (int index = 0; index < 2; ++index)
		{
			controls.push_back({first + index, RectF(content_left + card_padding + name_width + index * (width + button_gap),
				top, width, button_height), true});
		}
	}

	void add_controls()
	{
		const int shown_count = is_ats() ? gameplay_category_count - 1 : gameplay_category_count;
		const REAL tab_width = (content_width - (shown_count - 1) * category_gap) / shown_count;
		REAL tab_left = content_left;
		for (int index = 0; index < gameplay_category_count; ++index)
		{
			if (is_category_shown(static_cast<category>(index)))
			{
				controls.push_back({control_gameplay_category_first + index,
					RectF(tab_left, content_top, tab_width, category_height), true});
				tab_left += tab_width + category_gap;
			}
		}
		if (active_category == category::map && current_state.map_mode_supported)
		{
			add_two_buttons(control_map_mode_menu, button_top);
		}
		else if (active_category == category::barriers)
		{
			if (current_state.barriers_supported)
			{
				add_two_buttons(control_barriers_default, button_top, barrier_name_width);
				if (has_dot_color())
				{
					add_color_picker(dot_picker());
				}
			}
			if (current_state.road_blocks_supported)
			{
				add_two_buttons(control_road_blocks_closed, road_block_row_top(), barrier_name_width);
			}
			if (current_state.toll_gates_supported)
			{
				add_two_buttons(control_toll_gates_closed, toll_gate_card().Y + card_padding, barrier_name_width);
			}
		}
		else if (active_category == category::economy && current_state.rewards_supported)
		{
			for (int reward = 0; reward < settings::reward_count; ++reward)
			{
				if (is_reward_available(reward))
				{
					add_row_controls(reward_row(reward), control_reward_slider_first + reward, control_reward_default_first + reward);
				}
			}
		}
		else if (active_category == category::traffic)
		{
			if (current_state.road_events_supported)
			{
				for (int event = 0; event < settings::event_count; ++event)
				{
					add_row_controls(event_row(event), control_event_slider_first + event, control_event_default_first + event,
						event_row_height);
					const RectF row = event_row(event);
					controls.push_back({control_event_name_first + event, RectF(row.X, row.Y, reward_name_width, row.Height), true});
				}
			}
			if (current_state.traffic_supported)
			{
				add_row_controls(traffic_row(), control_traffic_slider, control_traffic_default);
			}
		}
		else if (active_category == category::passengers)
		{
			if (are_drunk_passengers_available())
			{
				constexpr REAL width = (card_content_width - (settings::drunk_level_count - 1) * preset_gap) / settings::drunk_level_count;
				for (int level = 0; level < settings::drunk_level_count; ++level)
				{
					controls.push_back({control_drunk_first + level, RectF(content_left + card_padding + level * (width + preset_gap),
						drunk_card_top + card_padding, width, preset_height), true});
				}
			}
			if (!are_passengers_available())
			{
				return;
			}
			constexpr REAL width = (card_content_width - (settings::passenger_preset_count - 1) * preset_gap)
				/ settings::passenger_preset_count;
			for (int preset = 0; preset < settings::passenger_preset_count; ++preset)
			{
				controls.push_back({control_passenger_preset_first + preset, RectF(content_left + card_padding
					+ preset * (width + preset_gap), card_top + card_padding, width, preset_height), true});
			}
			for (int passenger = 0; passenger < settings::passenger_count; ++passenger)
			{
				add_row_controls(passenger_row(passenger), control_passenger_slider_first + passenger,
					control_passenger_default_first + passenger);
			}
		}
	}

	void draw_map(Graphics &graphics)
	{
		if (!draw_card(graphics, RectF(content_left, card_top, content_width, map_card_bottom - card_top),
				localized(text_id::gameplay_map_mode_label),
				localized(text_id::gameplay_for_the_map_while_driving_in_single_player),
				current_state.map_mode_supported, unsupported_text()))
		{
			return;
		}
		draw_notice(graphics, current_state.options.map_overlay
				? localized(text_id::gameplay_as_in_a_convoy_the_game_continues_while)
				: localized(text_id::gameplay_the_game_is_paused_while_the_map_is),
			button_top + button_height + notice_gap);
	}

	// Up to two decimals, without zeros at the end.
	std::wstring number_text(const double value)
	{
		const long long hundredths = std::llround(value * 100);
		std::wstring text = std::to_wstring(hundredths / 100);
		if (hundredths % 100 != 0)
		{
			text += localized(text_id::common_decimal_separator) + std::to_wstring(hundredths / 10 % 10);
			if (hundredths % 10 != 0)
			{
				text += std::to_wstring(hundredths % 10);
			}
		}
		return text;
	}

	// The slider with its value. The marks and the value are hundredths of the default, the last mark is the end of
	// the slider. The function returns the position of a value, for sliders with steps of different sizes.
	void draw_slider(Graphics &graphics, const RectF &row, const int id, const int value, const std::initializer_list<int> marks,
		const bool labeled = true, double (*const position_of)(int value) = [](const int value) { return static_cast<double>(value); })
	{
		const RectF bar = slider_bar(row);
		const int highest = *(marks.end() - 1);
		const auto place = [&bar, highest, position_of](const int shown)
		{
			return bar.X + bar.Width * static_cast<REAL>(position_of(shown) / position_of(highest));
		};
		const REAL position = place(value);
		fill_rounded(graphics, bar, corner_radius, color_field);
		fill_tile(graphics, bar, RectF(bar.X, bar.Y, position - bar.X, bar.Height), color_selected);
		constexpr REAL label_width = 60;
		for (const int mark : marks)
		{
			const REAL left = place(mark);
			draw_slider_mark(graphics, bar, left);
			if (!labeled)
			{
				continue;
			}
			// The outer labels end at the edges of the bar.
			const REAL shift = mark == 0 ? 0 : mark == highest ? 1 : 0.5f;
			draw_text((number_text(mark / 100.0) + L"x").c_str(),
				RectF(left - label_width * shift, bar.GetBottom() + reward_label_gap, label_width, reward_label_height), 11, color_muted,
				false, shift == 0 ? DWRITE_TEXT_ALIGNMENT_LEADING : shift == 1 ? DWRITE_TEXT_ALIGNMENT_TRAILING
					: DWRITE_TEXT_ALIGNMENT_CENTER);
		}
		draw_slider_handle(graphics, {position, bar.Y + bar.Height / 2}, hovered_control == id || pressed_control == id);
		constexpr REAL value_height = 20;
		draw_text((number_text(value / 100.0) + L"x").c_str(), RectF(bar.GetRight(), bar.Y + (bar.Height - value_height) / 2,
			reward_value_width, value_height), 13, color_text, true, DWRITE_TEXT_ALIGNMENT_TRAILING);
	}

	// The name and the text below it.
	void draw_row_name(const RectF &row, const wchar_t *const name, const std::wstring &details)
	{
		draw_text(name, RectF(row.X, row.Y + 2, reward_name_width, 20), 15, color_text, true);
		draw_text(details.c_str(), RectF(row.X, row.Y + 23, reward_name_width, 16), 12, color_muted);
	}

	void draw_slider_row(Graphics &graphics, const RectF &row, const int id, const wchar_t *const name, const std::wstring &details,
		const int value, const std::initializer_list<int> marks)
	{
		draw_row_name(row, name, details);
		draw_slider(graphics, row, id, value, marks);
	}

	void draw_reward(Graphics &graphics, const int reward)
	{
		if (!is_reward_available(reward))
		{
			const RectF row = reward_row(reward);
			draw_text(class_name(second_class(current_state.game)), RectF(row.X, row.Y, reward_name_width, row.Height), 15, color_muted, true);
			draw_text(!is_ats() ? coaches_text() : reward < 2 ? unsupported_text()
					: localized(text_id::gameplay_jobs_with_a_car_earn_no_xp), row, 14, color_muted, false, DWRITE_TEXT_ALIGNMENT_CENTER);
			return;
		}
		const int factor = current_state.options.rewards[reward];
		const bool standard = factor == settings::standard_reward;
		std::wstring text;
		if (current_state.rewards.available[reward])
		{
			// The payout depends on the units of the game, the points do not.
			const double base = current_state.rewards.base[reward]
				* (reward < 2 ? widget::currency_ratio(current_state.units, widget::loaded_assets()) * units::distance_size(current_state.units) : 1);
			text = localized(text_id::gameplay_factor);
			text += standard ? number_text(base) : number_text(base) + L" \u2192 " + number_text(base * factor / 10);
			if (reward < 2)
			{
				text += current_state.units.miles ? localized(text_id::gameplay_per_mile) : localized(text_id::gameplay_per_km);
			}
		}
		// The settings are tenths of the default.
		draw_row_name(reward_row(reward), class_name(reward % 2 != 0 ? second_class(current_state.game) : vehicle_class::truck), text);
		draw_slider(graphics, reward_row(reward), control_reward_slider_first + reward, factor * 10,
			{settings::lowest_reward, settings::standard_reward * 10, 1000, 2500, settings::highest_reward * 10}, true,
			[](const int value) { return reward_position(value / 10); });
	}

	// From when the passengers react, or how much satisfaction an offence costs.
	std::wstring passenger_details(const int passenger)
	{
		const passengers::state &state = current_state.passengers;
		const double base = state.base[passenger];
		if (!state.available[passenger] || base < 0)
		{
			return L"";
		}
		const int factor = current_state.options.passengers[passenger];
		const bool standard = factor == settings::standard_passenger;
		const std::wstring arrow = L" \u2192 ";
		if (passenger == static_cast<int>(settings::passenger::offence))
		{
			const auto range = [](const double lowest, const double highest)
			{
				return std::to_wstring(std::lround(lowest * 100)) + L"\u2013" + std::to_wstring(std::lround(highest * 100));
			};
			return range(base, state.base_loss) + (standard ? L"" : arrow + (factor == 0 ? L"0"
				: range(state.result[passenger], state.loss)))
				+ localized(text_id::gameplay_loss);
		}
		const bool speed = passenger != static_cast<int>(settings::passenger::acceleration)
			&& passenger != static_cast<int>(settings::passenger::delay);
		const std::wstring unit = passenger == static_cast<int>(settings::passenger::acceleration) ? L" m/s\u00b2"
			: passenger == static_cast<int>(settings::passenger::delay) ? L" min" : std::wstring(L" ") + units::speed(current_state.units, 0).unit;
		const bool precise = passenger == static_cast<int>(settings::passenger::acceleration)
			|| passenger == static_cast<int>(settings::passenger::collision);
		const auto rounded = [precise, speed](const double original)
		{
			const double value = speed ? units::speed(current_state.units, static_cast<float>(original)).value : original;
			return precise ? number_text(std::round(value * 10) / 10)
				: std::to_wstring(std::lround(value));
		};
		const std::wstring from = localized(text_id::gameplay_from) + rounded(base);
		return standard ? from + unit : factor == 0 ? from + unit + arrow + localized(text_id::gameplay_never)
			: from + arrow + rounded(state.result[passenger]) + unit;
	}

	void draw_passengers(Graphics &graphics)
	{
		if (draw_card(graphics, RectF(content_left, card_top, content_width, passenger_card_height),
				localized(text_id::gameplay_sensitivity_of_the_passengers_label), L"",
				are_passengers_available(), current_state.passengers_supported ? coaches_text() : unsupported_text()))
		{
			const wchar_t *const names[settings::passenger_count] = {localized(text_id::gameplay_g_force),
				localized(text_id::common_delay), localized(text_id::common_speed),
				localized(text_id::gameplay_traffic_offences),
				localized(text_id::gameplay_collisions)};
			for (int passenger = 0; passenger < settings::passenger_count; ++passenger)
			{
				draw_slider_row(graphics, passenger_row(passenger), control_passenger_slider_first + passenger, names[passenger],
					passenger_details(passenger), current_state.options.passengers[passenger],
					{settings::passenger_presets[0], settings::passenger_presets[1], settings::passenger_presets[2],
						settings::passenger_presets[3], settings::passenger_presets[4]});
			}
		}
		const wchar_t *const notices[] = {
			localized(text_id::gameplay_0x_no_penalty_2x_the_passengers_are_twice),
			localized(text_id::gameplay_only_takes_effect_on_tours_with_a_bus),
			localized(text_id::gameplay_with_passenger_mods_default_uses_the_values_of)};
		REAL top = passenger_notices_top;
		for (const wchar_t *const notice : notices)
		{
			draw_notice(graphics, notice, top);
			top += reward_notice_step;
		}
		draw_card(graphics, RectF(content_left, drunk_card_top, content_width, drunk_card_height), localized(text_id::gameplay_drunk_passengers_label),
			localized(text_id::gameplay_only_in_a_bus), are_drunk_passengers_available(),
			current_state.drunk_passengers_supported ? coaches_text() : unsupported_text());
	}

	void draw_economy(Graphics &graphics)
	{
		for (const bool experience : {false, true})
		{
			if (draw_card(graphics, reward_card(experience), experience ? localized(text_id::gameplay_xp) : localized(text_id::gameplay_payout_label),
					L"", current_state.rewards_supported, unsupported_text()))
			{
				draw_reward(graphics, experience ? 2 : 0);
				draw_reward(graphics, experience ? 3 : 1);
			}
		}
		const wchar_t *const notices[] = {
			localized(text_id::gameplay_the_factors_take_effect_when_a_job_is),
			localized(text_id::gameplay_with_economy_mods_default_uses_the_values_of),
			localized(text_id::gameplay_hired_drivers_also_receive_the_truck_factors_for)};
		REAL top = reward_notices_top;
		for (const wchar_t *const notice : notices)
		{
			draw_notice(graphics, notice, top);
			top += reward_notice_step;
		}
	}

	void draw_events(Graphics &graphics)
	{
		if (!draw_card(graphics, RectF(content_left, event_card_top, content_width, event_card_height),
				localized(text_id::gameplay_road_events_label), localized(text_id::gameplay_point_at_a_name_for_an_explanation),
				current_state.road_events_supported, unsupported_text()))
		{
			return;
		}
		const wchar_t *const names[settings::event_count] = {localized(text_id::gameplay_accidents),
			localized(text_id::gameplay_roadworks), localized(text_id::gameplay_police_customs),
			localized(text_id::gameplay_barriers), localized(text_id::gameplay_tires_trash),
			localized(text_id::gameplay_city_events), localized(text_id::gameplay_in_the_sky)};
		for (int event = 0; event < settings::event_count; ++event)
		{
			const RectF row = event_row(event);
			draw_text(names[event], RectF(row.X, row.Y + 2, reward_name_width, 20), 15, color_text, true);
			// The settings are tenths of the default.
			draw_slider(graphics, row, control_event_slider_first + event, current_state.options.events[event] * 10,
				{0, 100, 250, settings::highest_event * 10}, event == settings::event_count - 1);
		}
		draw_notice(graphics, localized(text_id::gameplay_road_events_change_on_roads_that_are_loaded), event_notice_top);
	}

	bool has_tooltip(const int id)
	{
		return is_event_name(id) && active_category == category::traffic && current_state.road_events_supported;
	}

	RectF tooltip_area(const int id)
	{
		return RectF(content_left, event_row(id - control_event_name_first).GetBottom() + 4, content_width, tooltip_height);
	}

	void draw_tooltip(Graphics &graphics)
	{
		// Indexed by settings::road_event.
		static constexpr text_id texts[settings::event_count][tooltip_lines] = {
			{text_id::gameplay_crashed_vehicles_on_the_road,
				text_id::gameplay_from_small_collisions_to_burning_trucks_and_lost,
				text_id::gameplay_often_with_police_fire_service_and_ambulance},
			{text_id::gameplay_construction_sites_with_closed_lanes,
				text_id::gameplay_on_country_roads_on_motorways_and_in_cities,
				text_id::gameplay_by_far_the_most_frequent_road_event_of},
			{text_id::gameplay_police_and_customs_at_the_roadside,
				text_id::gameplay_parked_patrol_cars_and_officers_next_to_the,
				text_id::gameplay_customs_only_appear_in_a_few_countries},
			{text_id::gameplay_traffic_cones_and_barriers,
				text_id::gameplay_block_a_short_part_of_the_road,
				text_id::gameplay_without_a_construction_site},
			{text_id::gameplay_objects_on_the_road,
				text_id::gameplay_remains_of_burst_tires,
				text_id::gameplay_trash_that_is_lying_around},
			{text_id::gameplay_work_at_the_roadside_in_cities,
				text_id::gameplay_garbage_collection_deliveries_and_work_at_manholes,
				text_id::gameplay_only_at_certain_places_on_the_map},
			{text_id::gameplay_events_above_the_road,
				text_id::gameplay_rescue_helicopters_low_flying_jets_and_birds,
				text_id::gameplay_very_rare_in_the_game}};
		const auto &selected = texts[hovered_control - control_event_name_first];
		const wchar_t *lines[tooltip_lines];
		for (int index = 0; index < tooltip_lines; ++index)
		{
			lines[index] = localized(selected[index]);
		}
		draw_tooltip_box(graphics, tooltip_area(hovered_control), hovered_control, lines);
	}

	void draw_density(Graphics &graphics)
	{
		if (!draw_card(graphics, RectF(content_left, card_top, content_width, traffic_card_height),
				localized(text_id::gameplay_traffic_density_label), L"", current_state.traffic_supported, unsupported_text()))
		{
			return;
		}
		// The setting is in tenths.
		draw_slider_row(graphics, traffic_row(), control_traffic_slider, localized(text_id::gameplay_density),
			current_state.traffic.available ? L"max. " + std::to_wstring(current_state.traffic.limit)
				+ localized(text_id::gameplay_vehicles) : L"",
			current_state.options.traffic_density * 10, {0, 100, 250, 500, settings::highest_traffic * 10});
		draw_notice(graphics, localized(text_id::gameplay_less_traffic_takes_effect_at_once_more_traffic), traffic_notices_top);
		draw_notice(graphics, localized(text_id::gameplay_if_traffic_mods_are_active_default_should_be), traffic_notices_top + reward_notice_step);
	}

	void draw_traffic(Graphics &graphics)
	{
		draw_density(graphics);
		draw_events(graphics);
		draw_notice(graphics, localized(text_id::gameplay_high_values_can_reduce_the_frame_rate),
			frame_rate_notice_top);
	}

	const wchar_t *collision_text(const bool open)
	{
		return open ? localized(text_id::common_off) : localized(text_id::gameplay_on_default);
	}

	// The name of a row, and the reason if it has no buttons.
	void draw_barrier_name(const REAL top, const wchar_t *const name, const bool supported)
	{
		const RectF row(content_left + card_padding, top, card_content_width, button_height);
		draw_text(name, row, 15, color_text, true);
		if (!supported)
		{
			draw_text(unsupported_text(), RectF(row.X + barrier_name_width, top, row.Width - barrier_name_width, row.Height), 14,
				color_muted, false, DWRITE_TEXT_ALIGNMENT_CENTER);
		}
	}

	// The row for the collision. The notices are the one while it is on, and two lines while it is off.
	void draw_collision(Graphics &graphics, const REAL top, const bool supported, const bool open, const wchar_t *const closed_text,
		const wchar_t *const open_text, const wchar_t *const further_text)
	{
		draw_barrier_name(top, localized(text_id::gameplay_collision), supported);
		const REAL notice_top = top + button_height + notice_gap;
		if (supported && open)
		{
			draw_notice(graphics, open_text, notice_top);
			draw_notice(graphics, further_text, notice_top + barrier_notice_step);
		}
		else if (supported)
		{
			draw_notice(graphics, closed_text, notice_top);
		}
	}

	void draw_barriers(Graphics &graphics)
	{
		if (draw_card(graphics, blocked_road_card(), localized(text_id::gameplay_blocked_roads_label),
				localized(text_id::gameplay_symbols_and_invisible_walls_at_roads_that_cannot),
				current_state.barriers_supported || current_state.road_blocks_supported, unsupported_text()))
		{
			draw_barrier_name(button_top, localized(text_id::gameplay_symbols), current_state.barriers_supported);
			if (has_dot_color())
			{
				draw_color_picker(graphics, dot_picker(), localized(text_id::common_color));
			}
			if (current_state.barriers_supported)
			{
				draw_notice(graphics, localized(text_id::gameplay_only_visible_if_the_barrier_symbols_are_switched), symbol_notice_top());
			}
			draw_collision(graphics, road_block_row_top(), current_state.road_blocks_supported, current_state.options.open_road_blocks,
				localized(text_id::gameplay_the_vehicle_is_stopped_at_blocked_roads),
				localized(text_id::gameplay_the_vehicle_can_pass_through_all_blocked_roads),
				localized(text_id::gameplay_the_road_can_end_behind_them_so_the));
		}
		const RectF card = toll_gate_card();
		if (draw_card(graphics, card, localized(text_id::gameplay_toll_and_border_gates_label),
				localized(text_id::gameplay_gates_at_toll_stations_and_borders), current_state.toll_gates_supported,
				unsupported_text()))
		{
			draw_collision(graphics, card.Y + card_padding, true, current_state.options.open_toll_gates,
				localized(text_id::gameplay_the_vehicle_is_stopped_at_closed_toll_and),
				localized(text_id::gameplay_the_vehicle_can_drive_through_toll_and_border),
				localized(text_id::gameplay_gates_at_companies_and_level_crossings_still_stop));
		}
	}

	void draw_tab(Graphics &graphics)
	{
		if (active_category == category::map)
		{
			draw_map(graphics);
		}
		else if (active_category == category::economy)
		{
			draw_economy(graphics);
		}
		else if (active_category == category::traffic)
		{
			draw_traffic(graphics);
		}
		else if (active_category == category::barriers)
		{
			draw_barriers(graphics);
		}
		else
		{
			draw_passengers(graphics);
		}
	}

	void draw_category_symbol(Graphics &graphics, const category shown)
	{
		Gdiplus::Pen pen(color_tile_symbol, 1.6f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		Gdiplus::Pen accent(color_highlight, 1.8f);
		accent.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		accent.SetLineJoin(Gdiplus::LineJoinRound);
		if (shown == category::map)
		{
			// A folded map with a route.
			const Gdiplus::PointF outline[] = {{-9, -5.4f}, {-3, -8}, {3, -5.4f}, {9, -8}, {9, 5.4f}, {3, 8}, {-3, 5.4f}, {-9, 8}};
			graphics.DrawPolygon(&pen, outline, 8);
			graphics.DrawLine(&pen, -3.0f, -8.0f, -3.0f, 5.4f);
			graphics.DrawLine(&pen, 3.0f, -5.4f, 3.0f, 8.0f);
			const Gdiplus::PointF route[] = {{-6, 3.4f}, {-0.6f, -1.4f}, {1.4f, 1.2f}, {6, -3.4f}};
			graphics.DrawLines(&accent, route, 4);
			return;
		}
		if (shown == category::barriers)
		{
			// A barrier on two posts.
			graphics.DrawLine(&pen, -6.0f, 1.8f, -6.0f, 8.6f);
			graphics.DrawLine(&pen, 6.0f, 1.8f, 6.0f, 8.6f);
			graphics.DrawRectangle(&pen, -9.0f, -5.2f, 18.0f, 7.0f);
			for (const REAL offset : {-4.8f, 0.0f, 4.8f})
			{
				graphics.DrawLine(&accent, offset - 1.4f, -0.2f, offset + 1.4f, -3.2f);
			}
			return;
		}
		if (shown == category::passengers)
		{
			// Two people, the one in front in the color of the highlights.
			graphics.DrawEllipse(&pen, 1.4f, -7.4f, 5.6f, 5.6f);
			const Gdiplus::PointF back[] = {{4.6f, 1.0f}, {7.4f, 1.6f}, {9.2f, 4.0f}, {9.2f, 7.6f}, {5.6f, 7.6f}};
			graphics.DrawLines(&pen, back, 5);
			graphics.DrawEllipse(&accent, -6.8f, -6.6f, 6.4f, 6.4f);
			const Gdiplus::PointF front[] = {{-9.4f, 8.0f}, {-9.4f, 5.4f}, {-6.6f, 2.8f}, {-0.6f, 2.8f}, {2.2f, 5.4f}, {2.2f, 8.0f}};
			graphics.DrawPolygon(&accent, front, 6);
			return;
		}
		if (shown == category::traffic)
		{
			// A car from the side, with its windows in the color of the highlights.
			const Gdiplus::PointF body[] = {{-9.4f, 4.6f}, {-9.4f, 0.4f}, {-6.6f, -1.0f}, {-3.8f, -5.6f}, {3.4f, -5.6f},
				{6.4f, -1.0f}, {9.4f, 0.4f}, {9.4f, 4.6f}};
			graphics.DrawPolygon(&pen, body, 8);
			graphics.DrawLine(&accent, -4.2f, -0.8f, 4.2f, -0.8f);
			const Gdiplus::SolidBrush wheels(color_tile_symbol);
			graphics.FillEllipse(&wheels, -7.4f, 2.2f, 5.0f, 5.0f);
			graphics.FillEllipse(&wheels, 2.4f, 2.2f, 5.0f, 5.0f);
			return;
		}
		// Bars with a rising line.
		const Gdiplus::SolidBrush bars(color_tile_symbol);
		graphics.FillRectangle(&bars, -8.4f, 3.6f, 4.0f, 5.4f);
		graphics.FillRectangle(&bars, -2.0f, 0.8f, 4.0f, 8.2f);
		graphics.FillRectangle(&bars, 4.4f, -2.4f, 4.0f, 11.4f);
		const Gdiplus::PointF line[] = {{-8, -1.6f}, {-1.6f, -5}, {7.6f, -8.6f}};
		graphics.DrawLines(&accent, line, 3);
	}

	void draw_control(Graphics &graphics, const control &item)
	{
		if (is_category(item.id))
		{
			const auto shown = static_cast<category>(item.id - control_gameplay_category_first);
			draw_symbol_tab(graphics, item, shown == category::map ? localized(text_id::gameplay_map)
					: shown == category::economy ? localized(text_id::gameplay_economy)
					: shown == category::traffic ? localized(text_id::gameplay_traffic)
					: shown == category::passengers ? localized(text_id::gameplay_passengers) : localized(text_id::gameplay_barriers_section),
				shown == active_category, [&graphics, shown]
				{
					draw_category_symbol(graphics, shown);
				});
		}
		else if (item.id == control_map_mode_menu || item.id == control_map_mode_overlay)
		{
			const bool overlay = item.id == control_map_mode_overlay;
			draw_button(graphics, item, overlay ? localized(text_id::gameplay_overlay) : localized(text_id::gameplay_menu_default),
				current_state.options.map_overlay == overlay);
		}
		else if (item.id == control_barriers_default || item.id == control_barriers_dots)
		{
			const bool dots = item.id == control_barriers_dots;
			draw_button(graphics, item, dots ? localized(text_id::gameplay_dots) : localized(text_id::common_default),
				current_state.options.barrier_dots == dots);
		}
		else if (is_dot_color(item.id))
		{
			draw_color_button(graphics, dot_picker(), item);
		}
		else if (item.id == control_road_blocks_closed || item.id == control_road_blocks_open)
		{
			const bool open = item.id == control_road_blocks_open;
			draw_button(graphics, item, collision_text(open), current_state.options.open_road_blocks == open);
		}
		else if (item.id == control_toll_gates_closed || item.id == control_toll_gates_open)
		{
			const bool open = item.id == control_toll_gates_open;
			draw_button(graphics, item, collision_text(open), current_state.options.open_toll_gates == open);
		}
		else if (is_reward_button(item.id))
		{
			draw_button(graphics, item, localized(text_id::common_default),
				current_state.options.rewards[item.id - control_reward_default_first] == settings::standard_reward);
		}
		else if (is_passenger_button(item.id))
		{
			draw_button(graphics, item, localized(text_id::common_default),
				current_state.options.passengers[item.id - control_passenger_default_first] == settings::standard_passenger);
		}
		else if (is_passenger_preset(item.id))
		{
			const wchar_t *const names[settings::passenger_preset_count] = {localized(text_id::common_off), localized(text_id::gameplay_relaxed),
				localized(text_id::common_default), localized(text_id::gameplay_sensitive), localized(text_id::gameplay_stressed)};
			draw_button(graphics, item, names[item.id - control_passenger_preset_first],
				current_state.options.passengers == preset_factors(item.id));
		}
		else if (is_drunk_button(item.id))
		{
			const auto level = static_cast<settings::drunk_level>(item.id - control_drunk_first);
			draw_button(graphics, item, level == settings::drunk_level::off ? localized(text_id::common_off)
					: level == settings::drunk_level::medium ? localized(text_id::gameplay_medium) : localized(text_id::gameplay_strong),
				current_state.options.drunk_passengers == level);
		}
		else if (is_event_button(item.id))
		{
			draw_button(graphics, item, localized(text_id::common_default),
				current_state.options.events[item.id - control_event_default_first] == settings::standard_event);
		}
		else if (item.id == control_traffic_default)
		{
			draw_button(graphics, item, localized(text_id::common_default),
				current_state.options.traffic_density == settings::standard_traffic);
		}
	}

	void activate(const int id)
	{
		if (is_category(id))
		{
			active_category = static_cast<category>(id - control_gameplay_category_first);
			refresh();
		}
		else if (id == control_map_mode_menu || id == control_map_mode_overlay)
		{
			current_state.options.map_overlay = id == control_map_mode_overlay;
			request_settings_change(current_state.options);
			refresh();
		}
		else if (id == control_barriers_default || id == control_barriers_dots)
		{
			current_state.options.barrier_dots = id == control_barriers_dots;
			request_settings_change(current_state.options);
			refresh();
		}
		else if (is_dot_color(id))
		{
			activate_color(dot_picker(), id);
		}
		else if (id == control_road_blocks_closed || id == control_road_blocks_open)
		{
			current_state.options.open_road_blocks = id == control_road_blocks_open;
			request_settings_change(current_state.options);
			refresh();
		}
		else if (id == control_toll_gates_closed || id == control_toll_gates_open)
		{
			current_state.options.open_toll_gates = id == control_toll_gates_open;
			request_settings_change(current_state.options);
			refresh();
		}
		else if (is_reward_button(id))
		{
			select_reward(id - control_reward_default_first, settings::standard_reward);
		}
		else if (is_passenger_button(id))
		{
			select_passenger(id - control_passenger_default_first, settings::standard_passenger);
		}
		else if (is_passenger_preset(id))
		{
			current_state.options.passengers = preset_factors(id);
			request_settings_change(current_state.options);
			refresh();
		}
		else if (is_drunk_button(id))
		{
			current_state.options.drunk_passengers = static_cast<settings::drunk_level>(id - control_drunk_first);
			request_settings_change(current_state.options);
			refresh();
		}
		else if (is_event_button(id))
		{
			select_event(id - control_event_default_first, settings::standard_event);
		}
		else if (id == control_traffic_default)
		{
			select_traffic(settings::standard_traffic);
		}
	}

	bool hold(const int id, const LPARAM position, const bool)
	{
		if (is_dot_color(id))
		{
			return has_dot_color() && hold_color(dot_picker(), id, position);
		}
		if (is_passenger_slider(id))
		{
			const int passenger = id - control_passenger_slider_first;
			const RectF bar = slider_bar(passenger_row(passenger));
			constexpr int steps = settings::highest_passenger / settings::passenger_step;
			select_passenger(passenger, static_cast<int>(std::lround((GET_X_LPARAM(position) / scale - bar.X) / bar.Width * steps))
				* settings::passenger_step);
			return true;
		}
		if (is_event_slider(id))
		{
			const int event = id - control_event_slider_first;
			const RectF bar = slider_bar(event_row(event));
			select_event(event, static_cast<int>(std::lround((GET_X_LPARAM(position) / scale - bar.X) / bar.Width
				* settings::highest_event)));
			return true;
		}
		if (id == control_traffic_slider)
		{
			const RectF bar = slider_bar(traffic_row());
			select_traffic(static_cast<int>(std::lround((GET_X_LPARAM(position) / scale - bar.X) / bar.Width
				* settings::highest_traffic)));
			return true;
		}
		if (!is_reward_slider(id))
		{
			return false;
		}
		const int reward = id - control_reward_slider_first;
		const RectF bar = slider_bar(reward_row(reward));
		const int step = static_cast<int>(std::lround((GET_X_LPARAM(position) / scale - bar.X) / bar.Width * reward_steps));
		select_reward(reward, reward_at((std::min)((std::max)(step, 0), reward_steps)));
		return true;
	}

	void scroll(const REAL x, const REAL y, const int delta)
	{
		if (pressed_control != control_none)
		{
			return;
		}
		if (active_category == category::passengers)
		{
			for (int passenger = 0; passenger < settings::passenger_count; ++passenger)
			{
				if (passenger_row(passenger).Contains(x, y))
				{
					select_passenger(passenger,
						current_state.options.passengers[passenger] + wheel_steps(delta) * settings::passenger_step);
				}
			}
			return;
		}
		if (active_category == category::traffic)
		{
			if (traffic_row().Contains(x, y))
			{
				select_traffic(current_state.options.traffic_density + wheel_steps(delta));
				return;
			}
			for (int event = 0; event < settings::event_count; ++event)
			{
				if (event_row(event).Contains(x, y))
				{
					select_event(event, current_state.options.events[event] + wheel_steps(delta));
					return;
				}
			}
			return;
		}
		if (active_category == category::barriers)
		{
			if (has_dot_color())
			{
				scroll_color(dot_picker(), x, y, delta);
			}
			return;
		}
		if (active_category != category::economy)
		{
			return;
		}
		for (int reward = 0; reward < settings::reward_count; ++reward)
		{
			if (reward_row(reward).Contains(x, y))
			{
				const int steps = wheel_steps(delta);
				if (steps != 0)
				{
					select_reward(reward, moved_reward(current_state.options.rewards[reward], steps));
				}
				return;
			}
		}
	}

	void open()
	{
		// The currencies of the game.
		widget::request_assets();
	}

	void initialize()
	{
		active_category = category::map;
	}
}

namespace menu_ui
{
	const page gameplay_page = []
	{
		page result;
		result.add_controls = add_controls;
		result.draw = draw_tab;
		result.draw_control = draw_control;
		result.activate = activate;
		result.hold = hold;
		result.scroll = scroll;
		result.open = open;
		result.initialize = initialize;
		result.has_tooltip = has_tooltip;
		result.tooltip_area = tooltip_area;
		result.draw_tooltip = draw_tooltip;
		return result;
	}();
}
