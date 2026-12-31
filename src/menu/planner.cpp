#include "menu/planner.h"

#include "gameplay/jobs.h"
#include "menu/extrawindow.h"
#include "widget/widget.h"

#include <windowsx.h>

#include <algorithm>
#include <cmath>

using namespace menu_ui;

namespace
{
	using jobs::field;
	using jobs::kind;

	// All layout values are logical pixels at 96 DPI, as in the menu.
	constexpr REAL planner_width = 1080;
	constexpr REAL planner_margin = 24;
	constexpr REAL title_height = 50;
	constexpr REAL label_height = 22;
	constexpr REAL button_height = 38;
	constexpr REAL button_gap = 8;
	constexpr REAL column_gap = 16;
	constexpr REAL column_width = (planner_width - 2 * planner_margin - column_gap) / 2;
	constexpr REAL right_column = planner_margin + column_width + column_gap;
	constexpr REAL kind_top = title_height + 8 + label_height;
	constexpr REAL card_top = kind_top + button_height + 18 + label_height;
	constexpr REAL padding = 12;
	constexpr REAL inner_width = column_width - 2 * padding;

	constexpr REAL field_height = 34;
	constexpr REAL field_step = field_height + 6;
	constexpr REAL field_label_width = 118;
	constexpr REAL clear_width = 32;
	// The symbol for the map or the information is at the end of the field, next to the pin or the cross.
	constexpr REAL symbol_width = 30;
	// The country is next to its city or stop.
	constexpr REAL country_width = 160;
	constexpr REAL country_label_width = 46;
	constexpr REAL small_label_height = 20;
	constexpr REAL small_button_height = 32;
	constexpr REAL small_button_gap = 6;

	constexpr REAL search_height = 34;
	constexpr REAL row_height = 28;
	constexpr int row_count = 9;
	constexpr REAL rows_top = card_top + padding + search_height + 8;
	constexpr REAL card_height = rows_top - card_top + row_count * row_height + padding;
	constexpr REAL scroll_bar_width = 8;
	constexpr REAL reset_top = card_top + card_height - padding - small_button_height;
	constexpr REAL create_top = card_top + card_height + 16;
	constexpr REAL notice_top = create_top + button_height + 10;
	constexpr REAL result_top = notice_top + 18 + 12;
	constexpr REAL result_height = 66;
	constexpr REAL show_button_width = 180;
	constexpr REAL planner_height = result_top + result_height + 22;

	constexpr int distance_choices = static_cast<int>(jobs::distance_ranges.size()) + 1;

	enum planner_control
	{
		// Behind the controls of the menu, because the drawing functions also know those.
		control_planner_close = control_skybox_first + 2000,
		control_planner_first_kind,
		control_planner_second_kind,
		control_planner_reset,
		control_planner_create,
		control_planner_search,
		control_planner_scroll_bar,
		control_planner_show,
		control_planner_map_start,
		control_planner_map_target,
		control_planner_between_info,
		control_planner_nearest_city,
		// Indexed by jobs::field.
		control_planner_field_first,
		control_planner_clear_first = control_planner_field_first + jobs::field_count,
		// The first one is for any distance.
		control_planner_distance_first = control_planner_clear_first + jobs::field_count,
		control_planner_any_stops = control_planner_distance_first + distance_choices,
		control_planner_stops_slider,
		// The visible rows of the list.
		control_planner_row_first
	};

	LRESULT CALLBACK window_proc(HWND target_window, UINT message, WPARAM wparam, LPARAM lparam);

	extra_window window(L"TruckerToolbox_planner", planner_width, planner_height, window_proc);
	int hovered = control_none;
	int pressed = control_none;
	POINT pressed_point{};
	bool moving_window = false;
	bool outdated = false;

	jobs::criteria wanted;
	field active_field = field::start_city;
	// The city or stop that is selected on the map of the game.
	field map_field = field::start_city;
	// The entries for the active field, and the ones that contain the typed text.
	std::vector<jobs::entry> options;
	std::vector<jobs::entry> shown;
	std::array<bool, jobs::distance_ranges.size()> distances{};
	std::wstring search_text;
	bool search_focused = false;
	int first_row = 0;
	int scroll_remainder = 0;
	// The places are read by the plugin after the window was opened.
	bool loading = false;

	const jobs::catalog *drawn_catalog = nullptr;
	jobs::status drawn_status = jobs::status::idle;
	unsigned int drawn_number = 0;
	std::uint32_t drawn_minute = 0;
	settings::language drawn_language = settings::language::english;
	bool drawn_caret = false;
	bool drawn_available = false;
	bool drawn_position = false;
	bool drawn_map = false;

	bool is_kind_supported(const kind type)
	{
		return type == kind::freight ? current_state.jobs_supported
			: type == kind::market ? current_state.market_jobs_supported
			: jobs::is_bus(type) ? current_state.bus_jobs_supported : current_state.car_jobs_supported;
	}

	bool is_searching()
	{
		return jobs::current().state == jobs::status::searching;
	}

	// The last job can belong to the other mode of the game.
	bool is_result_shown()
	{
		return jobs::vehicle_of(jobs::current().type) == current_state.vehicle_type;
	}

	// The list of the game with the created job can be opened.
	bool is_list_shown()
	{
		return current_state.job_list_supported && is_result_shown() && jobs::current().state == jobs::status::created;
	}

	bool is_selected(const field item, const int id)
	{
		const std::vector<int> &between = wanted.between;
		return item != field::between ? wanted.selected[static_cast<int>(item)] == id
			: id == jobs::any ? between.empty() : std::find(between.begin(), between.end(), id) != between.end();
	}

	// The start and the destination already decide the distance.
	bool is_distance_free()
	{
		return is_selected(field::start_city, jobs::any) || is_selected(field::target_city, jobs::any);
	}

	// The selected stops already decide their number.
	bool is_stop_count_free()
	{
		return wanted.between.empty();
	}

	// The pin takes the place of the cross while no start city or start company is selected.
	bool is_pin_shown(const field item)
	{
		return item == field::start_city && is_selected(item, jobs::any) && jobs::loaded()
			&& jobs::has_positions(*jobs::loaded(), wanted.type);
	}

	bool is_map_shown(const field item)
	{
		return (item == field::start_city || item == field::target_city) && current_state.map_selection_supported && jobs::loaded()
			&& jobs::has_positions(*jobs::loaded(), wanted.type);
	}

	bool has_symbol(const field item)
	{
		return item == field::between || is_map_shown(item);
	}

	// Why there are no jobs of the selected kind, or null.
	const wchar_t *missing_reason()
	{
		const jobs::catalog *const places = jobs::loaded();
		if (!is_kind_supported(wanted.type))
		{
			return localized(text_id::common_not_supported_in_this_game_version);
		}
		if (loading)
		{
			return localized(text_id::planner_reading_the_companies_of_the_game);
		}
		if (!places)
		{
			return localized(text_id::planner_the_companies_of_the_game_could_not_be);
		}
		if (wanted.type == kind::market && !places->has_trailer)
		{
			return localized(text_id::planner_the_cargo_market_requires_a_trailer_of_your);
		}
		if (wanted.type == kind::dispatch && !places->has_car)
		{
			return localized(text_id::planner_the_dispatch_market_requires_a_car_of_your);
		}
		// There can be no stop between the selected ones.
		if (options.empty() && active_field != field::between)
		{
			return jobs::is_bus(wanted.type)
				? localized(text_id::planner_you_have_not_discovered_a_bus_stop_with)
				: localized(text_id::planner_you_have_not_discovered_a_company_with_such);
		}
		return nullptr;
	}

	// --- Lists --------------------------------------------------------------

	void limit_scrolling()
	{
		first_row = (std::max)((std::min)(first_row, static_cast<int>(shown.size()) - row_count), 0);
	}

	// The first entry removes the criterion.
	void filter_options()
	{
		shown.clear();
		if (search_text.empty() && !options.empty())
		{
			shown.push_back({jobs::any, localized(text_id::planner_any)});
		}
		for (const jobs::entry &item : options)
		{
			if (search_text.empty() || FindNLSStringEx(LOCALE_NAME_USER_DEFAULT,
				FIND_FROMSTART | LINGUISTIC_IGNORECASE | LINGUISTIC_IGNOREDIACRITIC, item.name.c_str(), -1,
				search_text.c_str(), -1, nullptr, nullptr, nullptr, 0) >= 0)
			{
				shown.push_back(item);
			}
		}
		first_row = 0;
		outdated = true;
	}

	// Selects the country of the selected city or stop if there is none yet. It stays selected when the city is removed.
	void complete_country(const field city)
	{
		if (city != field::start_city && city != field::target_city)
		{
			return;
		}
		const int place = wanted.selected[static_cast<int>(city)];
		int &country = wanted.selected[static_cast<int>(jobs::is_start(city) ? field::start_country : field::target_country)];
		if (place != jobs::any && country == jobs::any && jobs::loaded())
		{
			country = jobs::country_of(*jobs::loaded(), wanted.type, place);
		}
	}

	// Changes the selection of a field with a single entry. Without its country, a city or stop is no longer selected either.
	void change_selection(const field item, const int id)
	{
		int &selected = wanted.selected[static_cast<int>(item)];
		if ((item == field::start_country || item == field::target_country) && selected != jobs::any && id == jobs::any)
		{
			wanted.selected[static_cast<int>(jobs::is_start(item) ? field::start_city : field::target_city)] = jobs::any;
		}
		selected = id;
		complete_country(item);
	}

	void read_options()
	{
		const jobs::catalog *const places = jobs::loaded();
		options.clear();
		distances.fill(false);
		if (places && is_kind_supported(wanted.type))
		{
			options = jobs::find_options(*places, wanted, active_field);
			distances = jobs::find_distances(*places, wanted);
		}
		filter_options();
		// The selected entry is visible.
		const auto selected = std::find_if(shown.begin(), shown.end(), [](const jobs::entry &item)
		{
			return is_selected(active_field, item.id);
		});
		first_row = selected == shown.end() ? 0 : static_cast<int>(selected - shown.begin()) - row_count / 2;
		limit_scrolling();
	}

	void select_field(const field item)
	{
		active_field = item;
		search_text.clear();
		read_options();
	}

	// Only the jobs for the current mode of the game can be created.
	kind first_kind()
	{
		static constexpr kind kinds[vehicle_class_count] = {kind::freight, kind::line, kind::car_quick};
		return kinds[static_cast<int>(current_state.vehicle_type)];
	}

	kind second_kind()
	{
		static constexpr kind kinds[vehicle_class_count] = {kind::market, kind::trip, kind::dispatch};
		return kinds[static_cast<int>(current_state.vehicle_type)];
	}

	void select_kind(const kind type)
	{
		wanted = jobs::criteria();
		wanted.type = type;
		search_focused = false;
		select_field(field::start_city);
	}

	// Several stops can be selected.
	void toggle_between(const int id)
	{
		const auto existing = std::find(wanted.between.begin(), wanted.between.end(), id);
		if (id == jobs::any)
		{
			wanted.between.clear();
		}
		else if (existing != wanted.between.end())
		{
			wanted.between.erase(existing);
		}
		else
		{
			wanted.between.push_back(id);
		}
	}

	// Removes what can no longer be selected.
	void limit_criteria()
	{
		if (!is_distance_free())
		{
			wanted.distance = jobs::any;
		}
		if (!is_stop_count_free())
		{
			wanted.stops = jobs::any;
		}
	}

	void select_entry(const int id)
	{
		if (active_field == field::between)
		{
			// The list does not move, because the user can go on selecting.
			const bool searched = !search_text.empty();
			const int row = first_row;
			toggle_between(id);
			limit_criteria();
			search_text.clear();
			search_focused = false;
			read_options();
			if (!searched)
			{
				first_row = row;
				limit_scrolling();
			}
			return;
		}
		change_selection(active_field, id);
		limit_criteria();
		search_text.clear();
		search_focused = false;
		read_options();
	}

	// Selects the city or stop next to the position, with its country. The company is cleared, because it may not exist there.
	void select_place(const field item, const float x, const float y)
	{
		const bool start = jobs::is_start(item);
		jobs::criteria changed = wanted;
		changed.selected[static_cast<int>(start ? field::start_company : field::target_company)] = jobs::any;
		changed.selected[static_cast<int>(start ? field::start_country : field::target_country)] = jobs::any;
		if (jobs::loaded() && jobs::select_nearest(*jobs::loaded(), changed, item, x, y))
		{
			wanted = changed;
			complete_country(item);
			limit_criteria();
		}
	}

	void select_nearest_start()
	{
		const widget::data &values = widget::last_values();
		if (values.position_available)
		{
			select_place(field::start_city, values.x, values.y);
			read_options();
		}
	}

	void select_on_map(const field item)
	{
		map_field = item;
		// The menu closes when the game has opened the map.
		pending_request = menu::request();
		pending_request.type = menu::action::select_on_map;
	}

	// --- Layout -------------------------------------------------------------

	// The rows, without the countries.
	int field_rows()
	{
		return wanted.type == kind::trip ? 2 : wanted.type == kind::line ? 3 : 5;
	}

	bool has_countries()
	{
		return !jobs::loaded() || !jobs::loaded()->country_names.empty();
	}

	// Buses only have a start, a destination and stops in between.
	field field_at(const int row)
	{
		return !jobs::is_bus(wanted.type) ? static_cast<field>(row)
			: row == 0 ? field::start_city : row == field_rows() - 1 ? field::target_city : field::between;
	}

	RectF left_card()
	{
		return RectF(planner_margin, card_top, column_width, card_height);
	}

	RectF right_card()
	{
		return RectF(right_column, card_top, column_width, card_height);
	}

	struct placed_field
	{
		field type;
		RectF bounds;
	};

	std::vector<placed_field> placed_fields()
	{
		std::vector<placed_field> result;
		for (int row = 0; row < field_rows(); ++row)
		{
			const field type = field_at(row);
			RectF bounds(planner_margin + padding, card_top + padding + row * field_step, inner_width, field_height);
			if (has_countries() && (type == field::start_city || type == field::target_city))
			{
				bounds.Width -= country_width + small_button_gap;
				result.push_back({type == field::start_city ? field::start_country : field::target_country,
					RectF(bounds.GetRight() + small_button_gap, bounds.Y, country_width, field_height)});
			}
			result.push_back({type, bounds});
		}
		return result;
	}

	REAL distance_label_top()
	{
		return card_top + padding + field_rows() * field_step + 2;
	}

	REAL stops_label_top()
	{
		return distance_label_top() + small_label_height + small_button_height + 12;
	}

	REAL distance_button_width()
	{
		return (inner_width - (distance_choices - 1) * small_button_gap) / distance_choices;
	}

	// Next to the button for any number.
	RectF stops_bar()
	{
		constexpr REAL handle_radius = 14;
		const REAL left = planner_margin + padding + distance_button_width() + small_button_gap + 2 * handle_radius;
		return RectF(left, stops_label_top() + small_label_height + 5, planner_margin + column_width - padding - handle_radius - left, 8);
	}

	int most_stops()
	{
		return jobs::loaded() ? jobs::between_limit(*jobs::loaded()) : jobs::most_between;
	}

	REAL stops_position(const int stops)
	{
		const RectF bar = stops_bar();
		return bar.X + bar.Width * static_cast<REAL>(stops) / static_cast<REAL>((std::max)(most_stops(), 1));
	}

	RectF scroll_track()
	{
		return RectF(right_column + column_width - padding - scroll_bar_width, rows_top, scroll_bar_width, row_count * row_height);
	}

	RectF search_box()
	{
		return RectF(right_column + padding, card_top + padding, inner_width, search_height);
	}

	std::vector<control> window_controls()
	{
		const bool searching = is_searching();
		const bool available = missing_reason() == nullptr;
		std::vector<control> result{
			{control_planner_close, RectF(planner_width - planner_margin - 24, 9, 32, 32), true},
			{control_planner_reset, RectF(planner_margin + padding, reset_top, inner_width, small_button_height),
				!searching && wanted != jobs::criteria{wanted.type}},
			{control_planner_create, RectF(planner_margin, create_top, planner_width - 2 * planner_margin, button_height), available}};
		result.push_back({control_planner_first_kind, RectF(planner_margin, kind_top, column_width, button_height), !searching});
		result.push_back({control_planner_second_kind, RectF(right_column, kind_top, column_width, button_height), !searching});
		for (const placed_field &item : placed_fields())
		{
			const int id = static_cast<int>(item.type);
			const RectF &bounds = item.bounds;
			if (has_symbol(item.type))
			{
				const bool map = item.type != field::between;
				result.push_back({!map ? control_planner_between_info
					: item.type == field::start_city ? control_planner_map_start : control_planner_map_target,
					RectF(bounds.GetRight() - symbol_width, bounds.Y, symbol_width, bounds.Height),
					available && !searching && (!map || current_state.map_selection_available)});
			}
			const REAL end_width = has_symbol(item.type) ? symbol_width : 0;
			const RectF end(bounds.GetRight() - end_width - clear_width, bounds.Y, clear_width, bounds.Height);
			if (!is_selected(item.type, jobs::any))
			{
				result.push_back({control_planner_clear_first + id, end, !searching});
			}
			else if (is_pin_shown(item.type))
			{
				result.push_back({control_planner_nearest_city, end,
					available && !searching && widget::last_values().position_available});
			}
			result.push_back({control_planner_field_first + id, bounds, available && !searching});
		}
		for (int index = 0; index < distance_choices; ++index)
		{
			const REAL width = distance_button_width();
			result.push_back({control_planner_distance_first + index, RectF(planner_margin + padding + index * (width + small_button_gap),
				distance_label_top() + small_label_height, width, small_button_height),
				available && !searching && is_distance_free() && (index == 0 || distances[index - 1])});
		}
		if (wanted.type == kind::line)
		{
			const REAL top = stops_label_top() + small_label_height;
			const bool possible = available && !searching && is_stop_count_free() && most_stops() > 0;
			result.push_back({control_planner_any_stops,
				RectF(planner_margin + padding, top, distance_button_width(), small_button_height), possible});
			RectF area = stops_bar();
			area.Inflate(12, 0);
			result.push_back({control_planner_stops_slider, RectF(area.X, top, area.Width, small_button_height), possible});
		}
		if (is_list_shown() && available)
		{
			result.push_back({control_planner_show, RectF(planner_width - planner_margin - padding - show_button_width,
				result_top + (result_height - button_height) / 2, show_button_width, button_height), current_state.job_list_available});
		}
		if (!options.empty())
		{
			result.push_back({control_planner_search, search_box(), available && !searching});
			const int rows = (std::min)(static_cast<int>(shown.size()), row_count);
			for (int row = 0; row < rows; ++row)
			{
				result.push_back({control_planner_row_first + row, RectF(right_column + padding, rows_top + row * row_height,
					inner_width - scroll_bar_width - 8, row_height), available && !searching});
			}
			if (static_cast<int>(shown.size()) > row_count)
			{
				RectF track = scroll_track();
				track.Inflate(4, 0);
				result.push_back({control_planner_scroll_bar, track, available && !searching});
			}
		}
		return result;
	}

	int control_at(const Gdiplus::PointF &point)
	{
		for (const control &item : window_controls())
		{
			if (item.bounds.Contains(point))
			{
				return item.enabled ? item.id : static_cast<int>(control_none);
			}
		}
		return control_none;
	}

	// --- Drawing ------------------------------------------------------------

	std::wstring fitted(const std::wstring &text, const REAL size, const bool semibold, const REAL width)
	{
		if (measure_text(text.c_str(), size, semibold) <= width)
		{
			return text;
		}
		std::wstring result = text;
		while (!result.empty() && measure_text((result + L"\u2026").c_str(), size, semibold) > width)
		{
			result.pop_back();
		}
		return result + L"\u2026";
	}

	void draw_label(const wchar_t *const text, const REAL left, const REAL top, const wchar_t *const hint = L"")
	{
		const RectF bounds(left, top - label_height, column_width, 16);
		draw_text(text, bounds, 13, color_text, true);
		draw_text(hint, bounds, 12, color_muted, false, DWRITE_TEXT_ALIGNMENT_TRAILING);
	}

	const wchar_t *field_name(const field item)
	{
		const bool bus = jobs::is_bus(wanted.type);
		switch (item)
		{
		case field::start_city:
			return bus ? localized(text_id::planner_start_stop) : localized(text_id::planner_start_city);
		case field::start_company:
			return localized(text_id::planner_start_company);
		case field::target_city:
			return wanted.type == kind::trip ? localized(text_id::planner_sight) : bus ? localized(text_id::planner_final_stop)
				: localized(text_id::planner_destination_city);
		case field::target_company:
			return localized(text_id::planner_destination_company);
		case field::start_country:
			return localized(text_id::planner_start_country);
		case field::target_country:
			return localized(text_id::planner_destination_country);
		case field::between:
			return localized(text_id::planner_stops_in_between);
		default:
			return localized(text_id::common_cargo);
		}
	}

	std::wstring distance_choice(const int index)
	{
		if (index == 0)
		{
			return localized(text_id::planner_any);
		}
		const auto number = [](const std::uint32_t kilometers)
		{
			return grouped_digits(std::to_wstring(static_cast<int>(units::distance(current_state.units, static_cast<float>(kilometers)).value + 0.5f)));
		};
		const jobs::distance_range &range = jobs::distance_ranges[index - 1];
		return index == 1 ? L"\u2264 " + number(range.longest) : index == distance_choices - 1 ? L"> " + number(range.shortest)
			: number(range.shortest) + L"\u2013" + number(range.longest);
	}

	void draw_small_button(Graphics &graphics, const control &item, const std::wstring &text, const bool selected)
	{
		fill_rounded(graphics, item.bounds, corner_radius, button_color(item, selected));
		draw_text(text.c_str(), item.bounds, 13, item.enabled ? color_text : color_disabled, true, DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	// The handle is gray while the number does not matter, or if the selected stops decide it.
	void draw_stops_slider(Graphics &graphics, const control &item)
	{
		const RectF bar = stops_bar();
		const int most = most_stops();
		const int stops = is_stop_count_free() ? wanted.stops : static_cast<int>(wanted.between.size());
		const REAL position = stops_position((std::max)(stops, 0));
		const bool active = item.enabled && stops != jobs::any;
		fill_rounded(graphics, bar, 4, item.enabled ? color_field : color_button_disabled);
		if (active)
		{
			fill_tile(graphics, bar, RectF(bar.X, bar.Y, position - bar.X, bar.Height), color_selected);
		}
		constexpr REAL label_width = 30;
		for (int mark = 0; mark <= most; ++mark)
		{
			const REAL center = stops_position(mark);
			draw_dot(graphics, {center, bar.Y + bar.Height / 2}, 1.5f, item.enabled ? color_muted : color_disabled);
			draw_text(std::to_wstring(mark).c_str(), RectF(center - label_width / 2, bar.GetBottom() + 7, label_width, 14), 12,
				!item.enabled ? color_disabled : mark == stops ? color_text : color_muted, active && mark == stops,
				DWRITE_TEXT_ALIGNMENT_CENTER);
		}
		const Gdiplus::PointF center(position, bar.Y + bar.Height / 2);
		const bool hovered_slider = item.enabled && (hovered_control == item.id || pressed_control == item.id);
		if (active)
		{
			draw_slider_handle(graphics, center, hovered_slider);
		}
		else
		{
			draw_dot(graphics, center, hovered_slider ? 9.0f : 7.0f, item.enabled ? color_muted : color_disabled);
		}
	}

	std::wstring selection_text(const field item)
	{
		const jobs::catalog *const places = jobs::loaded();
		std::wstring text;
		if (places && item == field::between)
		{
			for (const int stop : wanted.between)
			{
				text += (text.empty() ? L"" : L", ") + jobs::name_of(*places, wanted.type, item, stop);
			}
		}
		else if (places)
		{
			text = jobs::name_of(*places, wanted.type, item, wanted.selected[static_cast<int>(item)]);
		}
		return text.empty() ? localized(text_id::planner_any) : text;
	}

	void draw_field(Graphics &graphics, const control &item)
	{
		const auto type = static_cast<field>(item.id - control_planner_field_first);
		const bool active = item.enabled && type == active_field;
		const Color color = button_color(item);
		fill_rounded(graphics, item.bounds, corner_radius, color, active ? color_highlight : color, active ? 1.5f : 1.0f);
		const REAL left = item.bounds.X + 12;
		const bool country = type == field::start_country || type == field::target_country;
		// The name of a country needs the space of the label.
		const bool labeled = !country || is_selected(type, jobs::any);
		const REAL label_width = !labeled ? 0 : country ? country_label_width + 8 : field_label_width + 8;
		if (labeled)
		{
			draw_text(country ? localized(text_id::planner_country) : field_name(type), RectF(left, item.bounds.Y, label_width - 8,
				item.bounds.Height), 12, item.enabled ? color_muted : color_disabled);
		}
		const REAL width = item.bounds.Width - 12 - label_width - (has_symbol(type) ? symbol_width : 0)
			- (is_selected(type, jobs::any) && !is_pin_shown(type) ? 8 : clear_width);
		draw_text(fitted(selection_text(type), 14, true, width).c_str(), RectF(left + label_width, item.bounds.Y, width,
			item.bounds.Height), 14, !item.enabled ? color_disabled : is_selected(type, jobs::any) ? color_muted : color_text, true);
	}

	void draw_cross(Graphics &graphics, const control &item)
	{
		Gdiplus::Pen pen(!item.enabled ? color_disabled : hovered_control == item.id ? color_highlight : color_muted, 2);
		pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		const REAL x = item.bounds.X + item.bounds.Width / 2;
		const REAL y = item.bounds.Y + item.bounds.Height / 2;
		graphics.DrawLine(&pen, x - 4, y - 4, x + 4, y + 4);
		graphics.DrawLine(&pen, x - 4, y + 4, x + 4, y - 4);
	}

	// Selects the place where the vehicle is.
	void draw_pin(Graphics &graphics, const control &item)
	{
		const Color color = !item.enabled ? color_disabled : hovered_control == item.id ? color_highlight : color_muted;
		constexpr REAL radius = 5;
		const REAL x = item.bounds.X + item.bounds.Width / 2;
		const REAL y = item.bounds.Y + item.bounds.Height / 2 - 2;
		Gdiplus::GraphicsPath path;
		path.AddArc(x - radius, y - radius, 2 * radius, 2 * radius, 150, 240);
		path.AddLine(x + 4.33f, y + 2.5f, x, y + 9);
		path.CloseFigure();
		Gdiplus::Pen pen(color, 2);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		graphics.DrawPath(&pen, &path);
		draw_dot(graphics, {x, y}, 1.5f, color);
	}

	// A folded map: selects a place on the map of the game.
	void draw_map(Graphics &graphics, const control &item)
	{
		Gdiplus::Pen pen(!item.enabled ? color_disabled : hovered_control == item.id ? color_highlight : color_muted, 1.8f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		const REAL x = item.bounds.X + item.bounds.Width / 2 - 2;
		const REAL y = item.bounds.Y + item.bounds.Height / 2;
		const Gdiplus::PointF outline[] = {{x - 8, y - 5}, {x - 3, y - 7}, {x + 3, y - 5}, {x + 8, y - 7},
			{x + 8, y + 5}, {x + 3, y + 7}, {x - 3, y + 5}, {x - 8, y + 7}};
		graphics.DrawPolygon(&pen, outline, static_cast<INT>(std::size(outline)));
		graphics.DrawLine(&pen, x - 3, y - 7, x - 3, y + 5);
		graphics.DrawLine(&pen, x + 3, y - 5, x + 3, y + 7);
	}

	bool is_caret_visible()
	{
		return search_focused && GetTickCount64() / 500 % 2 == 0;
	}

	void draw_search(Graphics &graphics, const control &item)
	{
		fill_rounded(graphics, item.bounds, corner_radius, color_field,
			search_focused ? color_highlight : item.enabled && hovered_control == item.id ? color_muted : color_field_border);
		// A magnifying glass.
		Gdiplus::Pen pen(item.enabled ? color_muted : color_disabled, 2);
		pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		const REAL y = item.bounds.Y + item.bounds.Height / 2;
		graphics.DrawEllipse(&pen, item.bounds.X + 11, y - 7, 10.0f, 10.0f);
		graphics.DrawLine(&pen, item.bounds.X + 20, y + 2, item.bounds.X + 24, y + 6);
		const RectF bounds(item.bounds.X + 34, item.bounds.Y, item.bounds.Width - 44, item.bounds.Height);
		if (search_text.empty() && !search_focused)
		{
			draw_text(localized(text_id::planner_search), bounds, 14, item.enabled ? color_muted : color_disabled);
		}
		draw_text(search_text.c_str(), bounds, 14, color_text);
		if (is_caret_visible())
		{
			const Gdiplus::SolidBrush brush(color_text);
			graphics.FillRectangle(&brush, bounds.X + measure_text(search_text.c_str(), 14, false) + 1, bounds.Y + 8, 2.0f,
				bounds.Height - 16);
		}
	}

	void draw_row(Graphics &graphics, const control &item)
	{
		const jobs::entry &row = shown[first_row + item.id - control_planner_row_first];
		const bool selected = is_selected(active_field, row.id);
		if (selected || (item.enabled && (hovered_control == item.id || pressed_control == item.id)))
		{
			fill_rounded(graphics, item.bounds, corner_radius, selected ? color_selected : color_button_hover);
		}
		const REAL width = item.bounds.Width - 20;
		draw_text(fitted(row.name, 14, false, width).c_str(), RectF(item.bounds.X + 10, item.bounds.Y, width, item.bounds.Height), 14,
			!item.enabled ? color_disabled : color_text);
	}

	RectF scroll_handle()
	{
		constexpr REAL smallest = 24;
		const RectF track = scroll_track();
		const REAL count = static_cast<REAL>(shown.size());
		const REAL height = (std::max)(track.Height * row_count / count, smallest);
		return RectF(track.X, track.Y + (track.Height - height) * first_row / (count - row_count), track.Width, height);
	}

	void draw_control(Graphics &graphics, const control &item)
	{
		const vehicle_class type = jobs::vehicle_of(wanted.type);
		const int id = item.id;
		if (id >= control_planner_row_first)
		{
			draw_row(graphics, item);
		}
		else if (id == control_planner_stops_slider)
		{
			draw_stops_slider(graphics, item);
		}
		else if (id == control_planner_any_stops)
		{
			draw_small_button(graphics, item, localized(text_id::planner_any), wanted.stops == jobs::any);
		}
		else if (id >= control_planner_distance_first)
		{
			const int index = id - control_planner_distance_first;
			draw_small_button(graphics, item, distance_choice(index), index - 1 == wanted.distance);
		}
		else if (id >= control_planner_clear_first)
		{
			draw_cross(graphics, item);
		}
		else if (id >= control_planner_field_first)
		{
			draw_field(graphics, item);
		}
		else
		{
			switch (id)
			{
			case control_planner_close:
				draw_close_button(graphics, item);
				break;
			case control_planner_first_kind:
				draw_button(graphics, item, type == vehicle_class::bus ? localized(text_id::common_contract_job)
					: type == vehicle_class::car ? localized(text_id::jobs_quick_job_truck)
					: localized(text_id::common_freight_market), wanted.type == first_kind());
				break;
			case control_planner_second_kind:
				draw_button(graphics, item, type == vehicle_class::bus ? localized(text_id::common_tourist_job)
					: type == vehicle_class::car ? localized(text_id::common_dispatch_market)
					: localized(text_id::common_cargo_market), wanted.type == second_kind());
				break;
			case control_planner_reset:
				draw_button(graphics, item, localized(text_id::planner_reset));
				break;
			case control_planner_create:
				draw_button(graphics, item, is_searching() ? localized(text_id::common_cancel)
					: localized(text_id::planner_create_job));
				break;
			case control_planner_search:
				draw_search(graphics, item);
				break;
			case control_planner_nearest_city:
				draw_pin(graphics, item);
				break;
			case control_planner_map_start:
			case control_planner_map_target:
				draw_map(graphics, item);
				break;
			case control_planner_between_info:
				draw_info_symbol(graphics, {item.bounds.X + item.bounds.Width / 2 - 2, item.bounds.Y + item.bounds.Height / 2},
					!item.enabled ? color_disabled : hovered_control == id ? color_highlight : color_muted);
				break;
			case control_planner_show:
				draw_button(graphics, item, localized(text_id::planner_view_job));
				break;
			case control_planner_scroll_bar:
			{
				fill_rounded(graphics, scroll_track(), scroll_bar_width / 2, color_button_disabled);
				fill_rounded(graphics, scroll_handle(), scroll_bar_width / 2,
					item.enabled && (hovered_control == id || pressed_control == id) ? color_muted : color_field_border);
				break;
			}
			default:
				break;
			}
		}
	}

	const wchar_t *place_in_game(const kind type)
	{
		switch (type)
		{
		case kind::freight:
			return localized(text_id::planner_see_quick_jobs_and_freight_market);
		case kind::market:
			return localized(text_id::planner_see_cargo_market);
		case kind::line:
			return localized(text_id::planner_see_quick_jobs_and_contract_jobs);
		case kind::car_quick:
			return localized(text_id::planner_see_quick_jobs);
		case kind::dispatch:
			return localized(text_id::planner_see_dispatch_market);
		default:
			return localized(text_id::planner_see_tourist_jobs);
		}
	}

	std::wstring describe(const jobs::result &job)
	{
		const widget::data &values = widget::last_values();
		const wchar_t *const separator = L"  \u00b7  ";
		std::wstring text = job.cargo.empty() ? L"" : job.cargo + separator;
		text += widget::distance_text(job.distance * 1000.0f, current_state.units.miles, current_state.options.menu_language);
		// The names of many stops are too long.
		if (job.stops == 1 || job.stops == 2)
		{
			text += separator + std::wstring(localized(text_id::planner_via)) + job.between;
		}
		else if (job.stops > 0)
		{
			text += separator + std::to_wstring(job.stops) + localized(text_id::planner_count_of_stops_in_between);
		}
		const std::int64_t left = static_cast<std::int64_t>(job.due) - values.minutes;
		const bool expired = values.time_available && job.due > 0 && left <= 0;
		if (values.time_available && left > 0)
		{
			text += separator + std::wstring(localized(text_id::planner_offered_for)) + widget::duration_text(left);
		}
		else if (expired)
		{
			text += separator + std::wstring(!is_list_shown() || job.type == kind::market ? localized(text_id::planner_offer_expired)
				: localized(text_id::planner_offer_expired_is_created_again_when_viewed));
		}
		// An expired job cannot be found anywhere.
		return expired ? text : text + separator + place_in_game(job.type);
	}

	void draw_result(Graphics &graphics)
	{
		const RectF card(planner_margin, result_top, planner_width - 2 * planner_margin, result_height);
		fill_rounded(graphics, card, corner_radius, color_panel);
		const auto draw_lines = [&card](const std::wstring &first, const std::wstring &second, const Color &color)
		{
			// The text stays in the middle next to the button.
			const REAL width = card.Width - 2 * padding - (is_list_shown() ? show_button_width + padding : 0);
			draw_text(fitted(first, 15, true, width).c_str(), RectF(card.X + padding, card.Y + 10, width, 22), 15, color, true,
				DWRITE_TEXT_ALIGNMENT_CENTER);
			draw_text(fitted(second, 13, false, width).c_str(), RectF(card.X + padding, card.Y + 35, width, 20), 13, color_muted, false,
				DWRITE_TEXT_ALIGNMENT_CENTER);
		};
		const jobs::result &job = jobs::current();
		const wchar_t *const reason = missing_reason();
		if (reason)
		{
			draw_text(reason, card, 14, color_muted, false, DWRITE_TEXT_ALIGNMENT_CENTER);
		}
		else if (job.state == jobs::status::searching)
		{
			draw_lines(localized(text_id::planner_searching_for_a_job),
				localized(text_id::planner_this_can_take_some_seconds), color_text);
		}
		else if (job.state == jobs::status::created && is_result_shown())
		{
			draw_lines(localized(text_id::planner_job_created) + job.start + L"  \u2192  " + job.target, describe(job),
				color_highlight);
		}
		else if (job.state == jobs::status::not_found && is_result_shown())
		{
			draw_lines(localized(text_id::planner_the_game_has_not_created_a_matching_job),
				localized(text_id::planner_try_it_again_or_select_fewer_criteria), color_error);
		}
		else
		{
			draw_lines(localized(text_id::planner_select_what_your_job_has_to_be_like),
				jobs::is_bus(wanted.type)
					? localized(text_id::planner_only_discovered_bus_stops)
					: localized(text_id::planner_only_discovered_companies), color_text);
		}
	}

	void draw_content(Graphics &graphics)
	{
		window.draw_background(graphics, localized(text_id::common_job_planner_label));
		draw_label(jobs::is_bus(wanted.type) ? localized(text_id::planner_job_for_buses_label)
			: jobs::is_car(wanted.type) ? localized(text_id::planner_job_for_cars_label) : localized(text_id::planner_job_for_trucks_label),
			planner_margin, kind_top);
		draw_label(L"", right_column, kind_top,
			wanted.type == kind::freight ? localized(text_id::planner_also_shown_as_a_quick_job_truck)
			: wanted.type == kind::market ? localized(text_id::planner_for_your_own_trailer)
			: wanted.type == kind::line ? localized(text_id::planner_also_shown_as_a_quick_job_bus)
			: wanted.type == kind::car_quick ? localized(text_id::planner_with_a_company_car)
			: wanted.type == kind::dispatch ? localized(text_id::planner_for_your_own_car) : L"");
		draw_label(localized(text_id::planner_criteria_label), planner_margin, card_top,
			localized(text_id::planner_all_optional_the_rest_is_random));
		std::wstring list_name = field_name(active_field);
		// In Turkish, i becomes İ.
		const bool turkish = current_state.options.menu_language == settings::language::turkish;
		LCMapStringEx(turkish ? L"tr-TR" : LOCALE_NAME_INVARIANT, LCMAP_UPPERCASE | LCMAP_LINGUISTIC_CASING, list_name.c_str(),
			static_cast<int>(list_name.size()), &list_name[0], static_cast<int>(list_name.size()), nullptr, nullptr, 0);
		const int count = static_cast<int>(options.size());
		std::wstring list_hint = options.empty() ? L"" : grouped_digits(std::to_wstring(count)) + localized(text_id::planner_possible);
		if (active_field == field::between && !options.empty())
		{
			list_hint = localized(text_id::planner_up_to) + std::to_wstring(jobs::between_limit(*jobs::loaded()))
				+ localized(text_id::planner_limit_of_stops) + list_hint;
		}
		draw_label(list_name.c_str(), right_column, card_top, list_hint.c_str());
		fill_rounded(graphics, left_card(), corner_radius, color_panel);
		fill_rounded(graphics, right_card(), corner_radius, color_panel);

		const RectF line(planner_margin + padding, distance_label_top(), inner_width, 16);
		draw_text((std::wstring(localized(text_id::planner_distance)) + (current_state.units.miles ? L" (mi)" : L" (km)")).c_str(),
			line, 12, color_muted);
		const wchar_t *const random_hint = localized(text_id::planner_random_generation);
		draw_text(random_hint, line, 12, color_muted, false, DWRITE_TEXT_ALIGNMENT_TRAILING);
		if (wanted.type == kind::line)
		{
			const RectF stops_line(line.X, stops_label_top(), line.Width, line.Height);
			draw_text(localized(text_id::planner_number_of_stops_in_between), stops_line, 12, color_muted);
			draw_text(random_hint, stops_line, 12, color_muted, false, DWRITE_TEXT_ALIGNMENT_TRAILING);
		}
		const bool nothing_between = options.empty() && active_field == field::between && !missing_reason();
		if (nothing_between || (!options.empty() && shown.empty()))
		{
			draw_text(nothing_between ? localized(text_id::planner_no_stops_in_between_are_possible)
				: localized(text_id::planner_nothing_found), RectF(right_column, rows_top, column_width, 3 * row_height), 14,
				color_muted, false, DWRITE_TEXT_ALIGNMENT_CENTER);
		}
		// The cross or the pin of a field is on top of it.
		const std::vector<control> items = window_controls();
		for (auto item = items.rbegin(); item != items.rend(); ++item)
		{
			draw_control(graphics, *item);
		}
		draw_result(graphics);
		draw_notice(graphics, localized(text_id::common_only_for_single_player_jobs_no_external_contracts),
			RectF(planner_margin, notice_top, planner_width - 2 * planner_margin, 18));
	}

	// Explains the symbol below the mouse.
	void draw_tooltip(Graphics &graphics)
	{
		const bool map = hovered == control_planner_map_start || hovered == control_planner_map_target;
		const bool pin = hovered == control_planner_nearest_city;
		if (!map && !pin && hovered != control_planner_between_info)
		{
			return;
		}
		// The pin only has a heading.
		const int count = pin ? 1 : 2;
		const wchar_t *const lines[] = {
			pin ? localized(text_id::planner_set_current_position)
				: map ? localized(text_id::planner_opens_the_map) : localized(text_id::planner_automatic_order),
			map ? localized(text_id::planner_move_it_with_a_right_click_select_a)
				: localized(text_id::planner_the_stops_in_between_are_put_in_the)};
		for (const control &item : window_controls())
		{
			if (item.id == hovered && item.enabled)
			{
				draw_tooltip_box(graphics, RectF(planner_margin, item.bounds.GetBottom() + 4, planner_width - 2 * planner_margin,
					count * tooltip_line_height + 2 * tooltip_padding), item.bounds.X + item.bounds.Width / 2, lines, count);
			}
		}
	}

	void render()
	{
		outdated = false;
		drawn_status = jobs::current().state;
		drawn_number = jobs::current().number;
		drawn_minute = widget::last_values().minutes;
		drawn_language = current_state.options.menu_language;
		drawn_caret = is_caret_visible();
		drawn_available = current_state.job_list_available;
		drawn_map = current_state.map_selection_available;
		drawn_position = widget::last_values().position_available;
		const drawing_context context(window.scale(), hovered, pressed);
		// The mouse must not reach the game at the corners.
		window.surface.clear(0x01000000);
		window.draw_layer(draw_content);
		// Above the texts of the content.
		window.draw_layer(draw_tooltip);
		if (!window.show())
		{
			log_error("TruckerToolbox failed to draw its job planner.");
		}
	}

	// --- Input --------------------------------------------------------------

	void request_job()
	{
		pending_request = menu::request();
		pending_request.type = is_searching() ? menu::action::cancel_job : menu::action::create_job;
		pending_request.job = wanted;
	}

	void drag_scroll_bar(const Gdiplus::PointF &point)
	{
		const RectF track = scroll_track();
		const RectF handle = scroll_handle();
		const REAL part = (point.Y - track.Y - handle.Height / 2) / (track.Height - handle.Height);
		first_row = static_cast<int>(std::lround(part * (static_cast<REAL>(shown.size()) - row_count)));
		limit_scrolling();
		outdated = true;
	}

	void drag_stops_slider(const Gdiplus::PointF &point)
	{
		const RectF bar = stops_bar();
		const int most = most_stops();
		const int stops = static_cast<int>(std::lround((point.X - bar.X) / bar.Width * most));
		wanted.stops = (std::max)(0, (std::min)(stops, most));
		outdated = true;
	}

	void activate(const int id)
	{
		if (id >= control_planner_row_first)
		{
			const std::size_t row = static_cast<std::size_t>(first_row) + id - control_planner_row_first;
			if (row < shown.size())
			{
				select_entry(shown[row].id);
			}
		}
		else if (id == control_planner_any_stops)
		{
			wanted.stops = jobs::any;
		}
		else if (id == control_planner_stops_slider)
		{
			// The number was already changed while the mouse button was pressed.
		}
		else if (id >= control_planner_distance_first)
		{
			wanted.distance = id - control_planner_distance_first - 1;
			read_options();
		}
		else if (id >= control_planner_clear_first)
		{
			const auto type = static_cast<field>(id - control_planner_clear_first);
			if (type == field::between)
			{
				wanted.between.clear();
			}
			change_selection(type, jobs::any);
			read_options();
		}
		else if (id >= control_planner_field_first)
		{
			select_field(static_cast<field>(id - control_planner_field_first));
			search_focused = true;
		}
		else
		{
			switch (id)
			{
			case control_planner_close:
				planner::close();
				break;
			case control_planner_first_kind:
				select_kind(first_kind());
				break;
			case control_planner_second_kind:
				select_kind(second_kind());
				break;
			case control_planner_reset:
				select_kind(wanted.type);
				break;
			case control_planner_create:
				request_job();
				break;
			case control_planner_search:
				search_focused = true;
				break;
			case control_planner_nearest_city:
				select_nearest_start();
				break;
			case control_planner_map_start:
				select_on_map(field::start_city);
				break;
			case control_planner_map_target:
				select_on_map(field::target_city);
				break;
			case control_planner_between_info:
				select_field(field::between);
				break;
			case control_planner_show:
				// The menu closes when the game has opened the list.
				pending_request = menu::request();
				pending_request.type = menu::action::show_job_list;
				break;
			default:
				break;
			}
		}
	}

	void cancel_input()
	{
		outdated = outdated || pressed != control_none;
		pressed = control_none;
		moving_window = false;
	}

	LRESULT CALLBACK window_proc(const HWND target_window, const UINT message, const WPARAM wparam, const LPARAM lparam)
	{
		LRESULT result = 0;
		if (window.handle_message(target_window, message, result))
		{
			return result;
		}
		switch (message)
		{
		case WM_MOUSEMOVE:
		{
			if (moving_window)
			{
				window.move(lparam, pressed_point);
				return 0;
			}
			const Gdiplus::PointF point = window.to_layout(lparam);
			if (pressed == control_planner_scroll_bar)
			{
				drag_scroll_bar(point);
				return 0;
			}
			if (pressed == control_planner_stops_slider)
			{
				drag_stops_slider(point);
				return 0;
			}
			const int id = control_at(point);
			outdated = outdated || id != hovered;
			hovered = id;
			return 0;
		}
		case WM_MOUSELEAVE:
			outdated = outdated || hovered != control_none;
			hovered = control_none;
			return 0;
		case WM_LBUTTONDOWN:
		{
			const Gdiplus::PointF point = window.to_layout(lparam);
			pressed = control_at(point);
			pressed_point = {GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
			moving_window = pressed == control_none && point.Y < title_height;
			// The keyboard drives again after a click somewhere else.
			search_focused = search_focused && (pressed == control_planner_search || pressed == control_planner_scroll_bar);
			outdated = true;
			SetCapture(target_window);
			if (pressed == control_planner_scroll_bar)
			{
				drag_scroll_bar(point);
			}
			else if (pressed == control_planner_stops_slider)
			{
				drag_stops_slider(point);
			}
			return 0;
		}
		case WM_LBUTTONUP:
		{
			const int released = control_at(window.to_layout(lparam));
			const int clicked = released == pressed ? released : control_none;
			cancel_input();
			ReleaseCapture();
			outdated = true;
			// Can close the window.
			activate(clicked);
			return 0;
		}
		case WM_MOUSEWHEEL:
			// Windows sends it to the window below the mouse, or to the one with the focus, which passes it on.
			planner::scroll(GET_WHEEL_DELTA_WPARAM(wparam));
			return 0;
		case WM_CAPTURECHANGED:
			cancel_input();
			return 0;
		case WM_CLOSE:
			planner::close();
			return 0;
		default:
			return DefWindowProcW(target_window, message, wparam, lparam);
		}
	}
}

namespace planner
{
	void open(const HWND game, const HWND focus)
	{
		if (is_open())
		{
			return;
		}
		hovered = control_none;
		cancel_input();
		scroll_remainder = 0;
		loading = true;
		drawn_catalog = nullptr;
		select_kind(first_kind());
		options.clear();
		shown.clear();
		// The numbers of the places can be different from the last time.
		pending_request = menu::request();
		pending_request.type = menu::action::load_jobs;
		if (!window.open(game, focus, render))
		{
			log_error("TruckerToolbox failed to open its job planner.");
		}
	}

	void resume(const HWND game, const HWND focus, const map_selection::result &place)
	{
		// The places are still loaded. The vehicle can only change in another screen of the game.
		if (is_open() || !jobs::loaded() || jobs::vehicle_of(wanted.type) != current_state.vehicle_type)
		{
			return;
		}
		hovered = control_none;
		cancel_input();
		scroll_remainder = 0;
		loading = false;
		drawn_catalog = jobs::loaded();
		if (place.state == map_selection::status::selected)
		{
			select_place(map_field, place.x, place.y);
			select_field(map_field);
		}
		if (!window.open(game, focus, render))
		{
			log_error("TruckerToolbox failed to open its job planner.");
		}
	}

	void close()
	{
		search_focused = false;
		window.close();
	}

	bool is_open()
	{
		return window.is_open();
	}

	bool is_typing()
	{
		return is_open() && search_focused;
	}

	void type(const wchar_t character)
	{
		if (!is_typing())
		{
			return;
		}
		constexpr std::size_t longest = 40;
		if (character == VK_RETURN)
		{
			if (!shown.empty())
			{
				select_entry(shown.front().id);
			}
			return;
		}
		if (character == VK_BACK)
		{
			if (!search_text.empty())
			{
				search_text.pop_back();
			}
		}
		else if (character >= L' ' && search_text.size() < longest)
		{
			search_text += character;
		}
		filter_options();
	}

	void scroll(const int delta)
	{
		// The list moves three rows for each step, also without the mouse above it.
		constexpr int rows = 3;
		scroll_remainder += delta * rows;
		const int steps = scroll_remainder / WHEEL_DELTA;
		scroll_remainder %= WHEEL_DELTA;
		if (is_searching() || steps == 0)
		{
			return;
		}
		first_row -= steps;
		limit_scrolling();
		outdated = true;
	}

	void update()
	{
		if (!is_open())
		{
			return;
		}
		if (loading && pending_request.type != menu::action::load_jobs)
		{
			loading = false;
			outdated = true;
		}
		if (!loading && jobs::loaded() != drawn_catalog)
		{
			drawn_catalog = jobs::loaded();
			read_options();
		}
		if (jobs::vehicle_of(wanted.type) != current_state.vehicle_type)
		{
			// The player has changed to another class of vehicle.
			if (is_searching())
			{
				pending_request = menu::request();
				pending_request.type = menu::action::cancel_job;
			}
			select_kind(first_kind());
		}
		if (drawn_language != current_state.options.menu_language)
		{
			filter_options();
		}
		if (outdated || drawn_status != jobs::current().state || drawn_number != jobs::current().number
			|| (jobs::current().state == jobs::status::created && drawn_minute != widget::last_values().minutes)
			|| drawn_caret != is_caret_visible() || drawn_available != current_state.job_list_available
			|| drawn_position != widget::last_values().position_available || drawn_map != current_state.map_selection_available)
		{
			render();
		}
	}

	void shutdown()
	{
		window.shutdown();
	}
}
