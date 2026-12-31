#include "menu/planner.h"
#include "menu/tabs/tabs.h"
#include "widget/widget.h"

#include <cmath>
#include <string>
#include <vector>

using namespace menu_ui;

// The job that the player is doing, and the job planner.
namespace
{
	constexpr REAL job_card_top = content_top + 22;
	constexpr REAL line_height = 21;
	constexpr REAL line_padding = 9;
	constexpr REAL value_offset = 200;
	constexpr REAL empty_card_height = 120;
	constexpr REAL planner_button_height = 40;
	constexpr REAL notice_step = 20;
	constexpr REAL planner_card_height = 2 * card_padding + planner_button_height + 12 + 3 * notice_step - 6;
	// The remaining distance changes constantly.
	constexpr ULONGLONG update_interval = 250;

	struct job_line
	{
		std::wstring label;
		std::wstring value;
		Color color;
		bool heading;

		bool operator==(const job_line &other) const
		{
			return label == other.label && value == other.value && color.GetValue() == other.color.GetValue()
				&& heading == other.heading;
		}
	};

	std::vector<job_line> job_lines;
	ULONGLONG lines_updated = 0;

	// The names of the lists of jobs in the game.
	const wchar_t *market_name(const std::string &market, const bool bus)
	{
		return market == "quick_job" ? bus ? localized(text_id::jobs_quick_job_bus) : localized(text_id::jobs_quick_job_truck)
			: market == "freight_market" ? localized(text_id::common_freight_market)
			: market == "dispatch_job" ? localized(text_id::common_dispatch_market)
			: market == "cargo_market" ? localized(text_id::common_cargo_market)
			: market == "external_contracts" ? localized(text_id::jobs_external_contract)
			: market == "external_market" ? localized(text_id::jobs_external_market)
			: market == "company_job" ? localized(text_id::common_contract_job)
			: market == "tourist_job" ? localized(text_id::common_tourist_job) : localized(text_id::common_job);
	}

	std::wstring place(const std::wstring &city, const std::wstring &company)
	{
		return company.empty() ? city : city + L" \u2013 " + company;
	}

	std::wstring clock_with_day(const std::uint32_t minutes)
	{
		return widget::day_and_clock_text(minutes, current_state.options.menu_language);
	}

	std::vector<job_line> read_lines()
	{
		std::vector<job_line> lines;
		const widget::data &values = widget::last_values();
		const auto add = [&lines](const wchar_t *const label, const std::wstring &value, const Color &color = color_text)
		{
			lines.push_back({label, value.empty() ? L"\u2013" : value, color, false});
		};
		const auto distance = [&values](const float meters) { return widget::distance_text(meters, values.units.miles, current_state.options.menu_language); };
		const auto income = [](const std::uint64_t amount)
		{
			return money_text(static_cast<double>(amount));
		};
		const auto add_route = [&]
		{
			const bool known = widget::has_route(values);
			add(values.line.active ? localized(text_id::jobs_distance_to_the_stop)
				: localized(text_id::jobs_remaining_distance), known ? distance(values.distance) : L"");
			add(localized(text_id::jobs_estimated_arrival),
				known && values.time_available ? clock_with_day(widget::arrival_time(values)) : L"");
		};
		if (values.line.active)
		{
			const widget::bus_job &job = values.line;
			lines.push_back({market_name(job.market, true), L"", color_highlight, true});
			add(localized(text_id::jobs_from), job.start);
			add(localized(text_id::jobs_to), job.end);
			add(localized(text_id::jobs_next_stop), job.stop + L" (" + std::to_wstring(job.stop_number)
				+ localized(text_id::jobs_of) + std::to_wstring(job.stop_count) + L")");
			add(localized(text_id::jobs_scheduled_arrival),
				job.planned_arrival > 0 ? clock_with_day(job.planned_arrival) : L"");
			add_route();
			if (values.time_available && job.planned_arrival > 0)
			{
				const std::int64_t delay = widget::bus_delay(values);
				add(localized(text_id::common_delay), delay > 0 ? widget::duration_text(delay)
					: localized(text_id::jobs_on_time), delay > 0 ? color_error : color_text);
			}
			add(localized(text_id::jobs_current_passengers), std::to_wstring(job.passengers));
			add(localized(text_id::jobs_interim_satisfaction), std::isnan(values.satisfaction) ? L""
				: std::to_wstring(static_cast<int>(values.satisfaction * 100 + 0.5f)) + L"%");
			add(localized(text_id::jobs_job_income), income(job.income));
		}
		else if (values.freight.active)
		{
			const widget::job &job = values.freight;
			lines.push_back({job.special ? localized(text_id::jobs_special_transport) : market_name(job.market, false), L"",
				color_highlight, true});
			add(localized(text_id::jobs_from), place(job.start_city, job.start_company));
			add(localized(text_id::jobs_to), place(job.city, job.company));
			// Some jobs for cars are only about driving the car somewhere.
			if (!job.by_car || !job.cargo.empty())
			{
				const bool known = widget::has_cargo_damage(values);
				add(localized(text_id::common_cargo), job.cargo + (job.mass > 0 ? L" (" + weight_text(job.mass) + L")" : L""));
				add(localized(text_id::jobs_cargo_damage), known ? widget::percent_text(values.cargo_damage)
					: localized(text_id::jobs_not_loaded_yet), known && values.cargo_damage > 0 ? color_error : color_text);
			}
			add(localized(text_id::jobs_planned_distance), job.planned_distance > 0 ? distance(job.planned_distance * 1000.0f) : L"");
			add_route();
			// There is no limit for some jobs.
			if (job.delivery_time > 0)
			{
				const bool late = values.time_available && widget::is_late(values);
				add(localized(text_id::jobs_deliver_by), clock_with_day(job.delivery_time));
				add(localized(text_id::jobs_remains), values.time_available ? widget::duration_text(widget::time_left(values)) : L"",
					late ? color_error : color_text);
			}
			add(localized(text_id::jobs_job_income), income(job.income));
		}
		return lines;
	}

	RectF job_card()
	{
		return RectF(content_left, job_card_top, content_width,
			job_lines.empty() ? empty_card_height : job_lines.size() * line_height + 2 * line_padding);
	}

	RectF planner_card()
	{
		return RectF(content_left, job_card().GetBottom() + 16 + 22, content_width, planner_card_height);
	}

	void add_controls()
	{
		job_lines = read_lines();
		lines_updated = GetTickCount64();
		const RectF card = planner_card();
		controls.push_back({control_job_planner, RectF(card.X + card_padding, card.Y + card_padding, card_content_width,
			planner_button_height), current_state.jobs_supported});
	}

	void draw(Graphics &graphics)
	{
		const RectF card = job_card();
		const bool missing = job_lines.empty();
		draw_card(graphics, card, localized(text_id::jobs_current_job_label), L"", !missing,
			localized(text_id::jobs_currently_you_have_no_job));
		REAL top = card.Y + line_padding;
		for (const job_line &line : job_lines)
		{
			const RectF bounds(content_left + card_padding, top, card_content_width, line_height);
			draw_text(line.label.c_str(), bounds, 14, line.heading ? color_highlight : color_muted, line.heading);
			draw_text(line.value.c_str(), RectF(bounds.X + value_offset, top, bounds.Width - value_offset, line_height), 14, line.color);
			top += line_height;
		}

		const RectF planner = planner_card();
		draw_card(graphics, planner, localized(text_id::common_job_planner_label), L"", true, L"");
		const REAL notice_top = planner.Y + card_padding + planner_button_height + 10;
		draw_notice(graphics, current_state.jobs_supported
			? localized(text_id::jobs_lets_the_game_create_a_job_with_your)
			: localized(text_id::common_not_supported_in_this_game_version), notice_top);
		draw_notice(graphics, localized(text_id::common_only_for_single_player_jobs_no_external_contracts), notice_top + notice_step);
		// The planner opens the list of the game, which pauses it.
		draw_warning(graphics, localized(text_id::jobs_only_use_in_single_player),
			notice_top + 2 * notice_step);
	}

	void draw_control(Graphics &graphics, const control &item)
	{
		draw_button(graphics, item, localized(text_id::jobs_open_job_planner));
	}

	void activate(const int id)
	{
		if (id == control_job_planner)
		{
			planner::open(menu::game(), menu::focus());
		}
	}

	void open()
	{
		// The currencies of the game.
		widget::request_assets();
		// The values are the ones from the last time until the next frame.
		lines_updated = 0;
	}

	void update()
	{
		planner::update();
		if (active_tab != tab::jobs || GetTickCount64() - lines_updated < update_interval)
		{
			return;
		}
		lines_updated = GetTickCount64();
		std::vector<job_line> latest = read_lines();
		if (latest == job_lines)
		{
			return;
		}
		if (latest.size() != job_lines.size())
		{
			refresh();
			return;
		}
		job_lines = std::move(latest);
		hover_areas.push_back(job_card());
	}
}

namespace menu_ui
{
	const page jobs_page = []
	{
		page result;
		result.add_controls = add_controls;
		result.draw = draw;
		result.draw_control = draw_control;
		result.activate = activate;
		result.open = open;
		result.close = planner::close;
		result.update = update;
		return result;
	}();
}
