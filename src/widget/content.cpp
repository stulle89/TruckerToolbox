#include "widget/content.h"

#include "languages/languages.h"

#include <algorithm>
#include <cmath>

namespace
{
	using namespace widget;
	using languages::text_id;
	using settings::widget_item;

	// The colors of the game from its locale/ui_colors.sui and its widgets.
	constexpr color color_background = 0x1E1E1E;
	constexpr color color_text = 0xECECEC;
	constexpr color color_muted = 0xA6A6A6;
	constexpr color color_inactive = 0x999999;
	constexpr color color_selected = 0xFAB003;
	constexpr color color_red = 0xFC4C4C;
	constexpr color color_green = 0x75DD00;
	constexpr color color_blue = 0x04B2FF;
	constexpr color color_black = 0x000000;

	// The sizes of the widgets of the game.
	constexpr float row_height = 26;
	constexpr float spacing = 5;
	constexpr float padding = 6;
	constexpr float symbol_gap = 5;
	constexpr float text_gap = 8;
	constexpr float corner = 4;
	constexpr float unit_size = 0.8f;
	constexpr float gauge_width = 40;
	constexpr float gauge_height = 8;
	constexpr float empty_gauge_opacity = 0.35f;
	// Above this damage the game shows a warning.
	constexpr float high_damage = 0.1f;
	constexpr int long_text = 28;
	// The game shows a smaller delay of a bus as on time. In minutes.
	constexpr int accepted_delay = 4;

	struct item_description
	{
		text_id name;
		symbol shown;
	};

	// The schedule and the delay of a bus already show its arrival. To show it for buses as well, set this to true and
	// remove "(truck)" from the name of the entry.
	constexpr bool bus_arrival_shown = false;

	// Indexed by widget_item.
	constexpr item_description descriptions[] = {
		{text_id::widget_time, symbol::calendar},
		{text_id::widget_real_time, symbol::clock},
		{text_id::widget_time_until_sleep, symbol::fatigue},
		{text_id::widget_time_until_break, symbol::mandatory_break},
		{text_id::common_speed, symbol::truck},
		{text_id::widget_speed_limit, symbol::limit_sign},
		{text_id::widget_engine_speed, symbol::engine},
		{text_id::widget_gear, symbol::gear},
		{text_id::widget_retarder, symbol::retarder},
		{text_id::widget_engine_brake, symbol::engine_brake},
		{text_id::widget_cruise_control, symbol::cruise_control},
		{text_id::widget_adaptive_cruise_control, symbol::adaptive_cruise_control},
		{text_id::widget_lane_assistant, symbol::lane_assistant},
		{text_id::widget_fuel_battery, symbol::fuel},
		{text_id::widget_indicators, symbol::left},
		{text_id::widget_lights, symbol::low_beam},
		{text_id::widget_indicator_lamps, symbol::parking_brake},
		{text_id::widget_g_force_bus, symbol::g_force},
		{text_id::widget_destination_next_stop, symbol::destination},
		{text_id::widget_distance, symbol::place},
		{text_id::widget_driving_time, symbol::place},
		{text_id::widget_arrival_truck, symbol::destination},
		{text_id::widget_time_left_delay, symbol::stopwatch},
		{text_id::widget_cargo_passengers, symbol::cargo},
		{text_id::widget_income_of_the_job, symbol::income},
		{text_id::widget_satisfaction_bus, symbol::satisfaction},
		{text_id::common_damage, symbol::truck},
		{text_id::widget_account_balance, symbol::money}};
	static_assert(sizeof(descriptions) / sizeof(descriptions[0]) == settings::widget_item_count);

	struct backdrop
	{
		color tint = color_background;
		float opacity = 0;
	};

	float to_light(const float value)
	{
		return value <= 0.04045f ? value / 12.92f : std::pow((value + 0.055f) / 1.055f, 2.4f);
	}

	float from_light(const float light)
	{
		return light <= 0.0031308f ? light * 12.92f : 1.055f * std::pow(light, 1 / 2.4f) - 0.055f;
	}

	// The game blends its widgets with the light of the scene, but Windows blends the values of the pixels, which makes
	// the same background much darker. Returns the background that looks most like the one of the game, as the line
	// with the lowest error for all brightnesses of the scene.
	backdrop match_game(const float opacity)
	{
		constexpr int samples = 32;
		const float gray = (color_background & 0xFF) / 255.0f;
		float scene_sum = 0;
		float result_sum = 0;
		float square_sum = 0;
		float product_sum = 0;
		for (int index = 0; index < samples; ++index)
		{
			const float scene = static_cast<float>(index) / (samples - 1);
			const float result = from_light(opacity * to_light(gray) + (1 - opacity) * to_light(scene));
			scene_sum += scene;
			result_sum += result;
			square_sum += scene * scene;
			product_sum += scene * result;
		}
		const float slope = (samples * product_sum - scene_sum * result_sum) / (samples * square_sum - scene_sum * scene_sum);
		const float start = (result_sum - slope * scene_sum) / samples;
		backdrop matched;
		matched.opacity = (std::min)((std::max)(1 - slope, 0.0f), 1.0f);
		const float tint = matched.opacity > 0.001f ? (std::min)((std::max)(start / matched.opacity, 0.0f), gray) : gray;
		matched.tint = static_cast<color>(tint * 255 + 0.5f) * 0x010101;
		return matched;
	}

	// Collects the symbols and texts of an entry from left to right.
	class builder
	{
	public:
		builder(const assets &source, const settings::language language) : source(source), language(language)
		{
		}

		void add_symbol(const symbol shown, const float width, const float height, const color tint)
		{
			piece item;
			item.type = piece::kind::symbol;
			item.shown = shown;
			item.width = width;
			item.height = height;
			item.tint = tint;
			add(item, symbol_gap);
		}

		// The reserved text keeps the width, so that the widget does not move when the number changes.
		void add_text(const std::wstring &text, const color tint = color_text, const std::wstring &reserved = L"",
			const bool bold = false, const float size = 1, const float wanted_gap = symbol_gap)
		{
			piece item;
			item.text = text;
			item.bold = bold;
			item.size = size;
			item.tint = tint;
			const float width = text_width(source, text, bold) * size;
			const float space = (std::max)(0.0f, text_width(source, reserved, bold) * size - width);
			item.width = width;
			left += space;
			add(item, wanted_gap);
		}

		void add_gauge(const float part, const color tint)
		{
			piece item;
			item.type = piece::kind::gauge;
			item.shown = symbol::gauge;
			item.width = gauge_width;
			item.height = gauge_height;
			item.part = part;
			item.tint = tint;
			add(item, symbol_gap);
		}

		void add_sign(const std::wstring &text)
		{
			piece item;
			item.type = piece::kind::sign;
			item.shown = symbol::limit_sign;
			item.text = text;
			item.bold = true;
			item.size = text.size() > 2 ? 0.68f : 0.85f;
			item.width = row_height;
			item.height = row_height;
			item.tint = color_black;
			sign = true;
			add(item, 0);
		}

		// Drawn above the previous symbol, with the distance between their centers.
		void add_overlay(const symbol shown, const float size, const float x, const float y, const color tint)
		{
			piece item;
			item.type = piece::kind::symbol;
			item.shown = shown;
			item.left = pieces.back().left + (pieces.back().width - size) / 2 + x;
			item.width = size;
			item.height = size;
			item.shift = y;
			item.tint = tint;
			pieces.push_back(item);
		}

		// More space than usual before the next piece.
		void separate()
		{
			gap = text_gap;
		}

		box finish()
		{
			box result;
			const float edge = sign ? 0 : padding;
			for (piece &item : pieces)
			{
				item.left += edge;
			}
			result.bounds.width = pieces.empty() ? 0 : left + 2 * edge;
			result.bounds.height = row_height;
			result.background = !sign;
			result.pieces = std::move(pieces);
			return result;
		}

		const wchar_t *localized(const text_id id) const
		{
			return languages::text(id, language);
		}

		const assets &source;
		const settings::language language;

	private:
		void add(piece &item, const float wanted_gap)
		{
			left += pieces.empty() ? 0 : (std::max)(gap, wanted_gap);
			gap = 0;
			item.left = left;
			left += item.width;
			pieces.push_back(item);
		}

		std::vector<piece> pieces;
		float left = 0;
		float gap = 0;
		bool sign = false;
	};

	std::wstring grouped(const std::uint64_t value, const settings::language language)
	{
		std::wstring text = std::to_wstring(value);
		for (std::size_t position = text.size(); position > 3; position -= 3)
		{
			text.insert(position - 3, languages::text(text_id::common_digit_separator, language));
		}
		return text;
	}

	std::wstring two_digits(const std::uint32_t value)
	{
		return (value < 10 ? L"0" : L"") + std::to_wstring(value);
	}

	// In the unit of the game.
	int speed_number(const float speed, const bool miles)
	{
		return static_cast<int>(std::abs(speed) * (miles ? 2.236936f : 3.6f) + 0.5f);
	}

	std::wstring shortened(const std::wstring &text)
	{
		return text.size() <= long_text ? text : text.substr(0, long_text - 1) + L"\u2026";
	}

	void add_time(builder &target, const data &values)
	{
		if (values.time_available)
		{
			target.add_symbol(symbol::calendar, 14, 16, color_text);
			target.add_text(day_and_clock_text(values.minutes, target.language));
		}
	}

	// With the weekday if it is not today.
	std::wstring arrival_text(const std::uint32_t minutes, const data &values, const settings::language language)
	{
		constexpr std::uint32_t day = 24 * 60;
		return values.time_available && minutes / day != values.minutes / day ? day_and_clock_text(minutes, language) : clock_text(minutes);
	}

	void add_limit(builder &target, const symbol shown, const float width, const float height, const int minutes)
	{
		const color tint = minutes <= 0 ? color_red : minutes <= 60 ? color_selected : color_text;
		target.add_symbol(shown, width, height, tint);
		target.add_text(duration_text(minutes), tint);
	}

	void add_speed(builder &target, const data &values)
	{
		if (std::isnan(values.speed))
		{
			return;
		}
		const int speed = speed_number(values.speed, values.units.miles);
		const bool speeding = values.speed_limit > 0 && speed > speed_number(values.speed_limit, values.units.miles) + 2;
		target.add_text(std::to_wstring(speed), speeding ? color_red : color_text, L"000", true, 1.15f);
		target.add_text(values.units.miles ? L"mph" : L"km/h", color_muted, L"", false, unit_size, 3);
	}

	void add_speed_limit(builder &target, const data &values)
	{
		// The sign stays there on roads without a limit, so that the other entries do not move.
		target.add_sign(values.speed_limit > 0 ? std::to_wstring(speed_number(values.speed_limit, values.units.miles)) : L"-");
	}

	void add_gear(builder &target, const data &values)
	{
		if (values.gear_available)
		{
			target.add_symbol(symbol::gear, 32, 16, color_text);
			target.add_text(values.gear == 0 ? L"N" : values.gear > 0 ? std::to_wstring(values.gear)
				: L"R" + std::to_wstring(-values.gear), color_text, L"00", true);
		}
	}

	void add_retarder(builder &target, const data &values)
	{
		// Not every vehicle has one.
		if (std::isnan(values.speed) || !values.retarder_available || values.retarder_steps == 0)
		{
			return;
		}
		const bool active = values.retarder_level > 0;
		target.add_symbol(symbol::retarder, 22, 18, active ? color_green : color_inactive);
		target.add_text(std::to_wstring(values.retarder_level), active ? color_text : color_inactive, L"0", true);
		if (values.retarder_steps > 0)
		{
			target.add_text(L"/" + std::to_wstring(values.retarder_steps), color_muted, L"", false, unit_size, 2);
		}
	}

	void add_engine_brake(builder &target, const data &values)
	{
		if (std::isnan(values.speed) || !values.engine_brake_available)
		{
			return;
		}
		const bool active = values.engine_brake_working;
		target.add_symbol(symbol::engine_brake, 24, 18, active ? color_green : color_inactive);
		// Like the display in the vehicles, which shows an A if the brake works without a selected step.
		target.add_text(values.engine_brake_level > 0 ? std::to_wstring(values.engine_brake_level) : active ? L"A" : L"0",
			active ? color_text : color_inactive, L"0", true);
		target.add_text(L"/" + std::to_wstring(values.engine_brake_steps), color_muted, L"", false, unit_size, 2);
	}

	void add_cruise_control(builder &target, const data &values)
	{
		if (std::isnan(values.speed))
		{
			return;
		}
		const bool active = values.cruise_control > 0;
		target.add_symbol(symbol::cruise_control, 18, 18, active ? color_green : color_inactive);
		target.add_text(active ? std::to_wstring(speed_number(values.cruise_control, values.units.miles)) : L"-",
			active ? color_text : color_inactive, L"000");
	}

	void add_engine_speed(builder &target, const data &values)
	{
		if (!std::isnan(values.engine_speed))
		{
			// The last digit would change constantly.
			const int speed = static_cast<int>((std::max)(values.engine_speed, 0.0f) / 10 + 0.5f) * 10;
			target.add_symbol(symbol::engine, 23, 18, color_text);
			target.add_text(std::to_wstring(speed), color_text, L"0000");
			target.add_text(target.localized(text_id::widget_rpm), color_muted, L"", false, unit_size, 3);
		}
	}

	void add_adaptive_cruise_control(builder &target, const data &values)
	{
		if (!values.assistants_available)
		{
			return;
		}
		const int distance = values.following_distance;
		if (distance <= 0)
		{
			target.add_symbol(symbol::adaptive_cruise_control, 24, 18, color_inactive);
			target.add_text(L"-", color_inactive, values.units.miles ? L"000 ft" : L"00 m");
			return;
		}
		// It works as soon as the cruise control is switched on.
		target.add_symbol(distance <= 20 ? symbol::distance_close : distance <= 30 ? symbol::distance_normal
			: symbol::distance_far, 22, 22, values.cruise_control > 0 ? color_green : color_text);
		// The game shows 65, 100 and 130 feet.
		target.add_text(values.units.miles ? std::to_wstring(static_cast<int>(distance * 3.28084f / 5 + 0.5f) * 5) + L" ft"
			: std::to_wstring(distance) + L" m", color_text, values.units.miles ? L"000 ft" : L"00 m");
	}

	void add_g_force(builder &target, const data &values)
	{
		// As in the game, only the passengers of a bus care about them.
		const comfort &passengers = values.passengers;
		if (!passengers.available && (!(values.vehicle_type == vehicle_class::bus || values.line.active) || std::isnan(values.side_force)
			|| std::isnan(values.back_force)))
		{
			return;
		}
		constexpr float size = 24;
		constexpr float reach = 9;
		float force = 0;
		float x = 0;
		float y = 0;
		if (passengers.available)
		{
			// The pointer of the game reaches the edge at the limit of an axis, and stays in the circle.
			force = std::hypot(passengers.side, passengers.back);
			const float length = std::hypot(passengers.side_part, passengers.back_part);
			const float longest = (std::max)(std::abs(passengers.side_part), std::abs(passengers.back_part));
			const float factor = length > 0.001f ? reach * longest / length : 0;
			x = passengers.side_part * factor;
			y = passengers.back_part * factor;
		}
		else
		{
			// The pointer reaches the edge at this force.
			constexpr float range = 0.6f;
			force = std::hypot(values.side_force, values.back_force);
			const float factor = reach / (std::max)(force, range);
			x = values.side_force * factor;
			y = values.back_force * factor;
		}
		const color tint = passengers.limit_exceeded ? color_red : passengers.close_to_limit ? color_selected : color_text;
		const auto rounded = [](const float value) { return std::round(value * 2) / 2; };
		target.add_symbol(symbol::g_force, size, size, color_inactive);
		target.add_overlay(symbol::g_force_pointer, 6, rounded(x), rounded(y), tint);
		const int hundredths = static_cast<int>(force * 100 + 0.5f);
		target.add_text(std::to_wstring(hundredths / 100) + target.localized(text_id::common_decimal_separator)
			+ two_digits(static_cast<std::uint32_t>(hundredths % 100)) + L" g", tint, L"0.00 g");
	}

	void add_fuel(builder &target, const data &values)
	{
		if (std::isnan(values.fuel) || !(values.fuel_capacity > 0))
		{
			return;
		}
		const float part = (std::min)((std::max)(values.fuel / values.fuel_capacity, 0.0f), 1.0f);
		const color tint = values.fuel_warning ? color_red : color_text;
		target.add_symbol(values.electric ? symbol::energy : symbol::fuel, 16, 16, tint);
		target.add_gauge(part, tint);
		target.add_text(std::to_wstring(static_cast<int>(part * 100 + 0.5f)) + L"%", tint, L"100%");
	}

	void add_lamp(builder &target, const symbol shown, const float width, const float height, const bool active,
		const color tint)
	{
		target.add_symbol(shown, width, height, active ? tint : color_inactive);
	}

	void add_lamps(builder &target, const data &values)
	{
		add_lamp(target, symbol::parking_brake, 24, 18, values.parking_brake, color_red);
		add_lamp(target, symbol::engine_brake, 24, 18, values.engine_brake, color_green);
		add_lamp(target, symbol::retarder, 22, 18, values.retarder_level > 0, color_green);
		add_lamp(target, symbol::differential_lock, 18, 18, values.differential_lock, color_selected);
		add_lamp(target, symbol::air_pressure, 20, 17, values.air_pressure_warning, color_red);
		add_lamp(target, symbol::hazard, 20, 18, values.hazard, color_red);
		add_lamp(target, symbol::beacon, 28, 18, values.beacon, color_selected);
		add_lamp(target, symbol::wipers, 24, 18, values.wipers, color_green);
	}

	void add_destination(builder &target, const data &values)
	{
		if (values.line.active)
		{
			target.add_symbol(symbol::bus_stop, 16, 16, color_text);
			target.add_text(shortened(values.line.stop));
		}
		else if (values.freight.active)
		{
			target.add_symbol(symbol::destination, 13, 16, color_text);
			target.add_text(values.freight.city);
			if (!values.freight.company.empty())
			{
				target.add_text(shortened(values.freight.company), color_muted);
			}
		}
	}

	void add_distance(builder &target, const data &values)
	{
		if (!has_route(values))
		{
			return;
		}
		target.add_symbol(symbol::place, 12, 16, color_text);
		target.add_text(distance_text(values.distance, values.units.miles, target.language));
	}

	void add_remaining_time(builder &target, const data &values)
	{
		if (!values.time_available)
		{
			return;
		}
		if (values.line.active && values.line.planned_arrival > 0)
		{
			const std::int64_t delay = bus_delay(values);
			target.add_symbol(symbol::stopwatch, 13, 16, color_text);
			target.add_text(arrival_text(values.line.planned_arrival, values, target.language));
			target.add_text(delay > 0 ? L"+" + duration_text(delay) : target.localized(text_id::widget_on_time),
				delay > 0 ? color_red : color_green);
		}
		else if (values.freight.active && values.freight.delivery_time > 0)
		{
			const bool late = is_late(values);
			target.add_symbol(symbol::stopwatch, 13, 16, late ? color_red : color_text);
			target.add_text(duration_text(time_left(values)), late ? color_red : color_text);
		}
	}

	void add_cargo(builder &target, const data &values)
	{
		if (values.line.active)
		{
			target.add_symbol(symbol::passengers, 16, 16, color_text);
			target.add_text(std::to_wstring(values.line.passengers));
		}
		else if (values.freight.active && !values.freight.cargo.empty())
		{
			target.add_symbol(symbol::cargo, 16, 16, color_text);
			target.add_text(shortened(values.freight.cargo));
			if (values.freight.mass > 0)
			{
				const units::amount weight = units::weight(values.units, values.freight.mass);
				const bool pounds = values.units.weight == units::weight_unit::pounds;
				const int tenths = static_cast<int>(weight.value * 10 + 0.5f);
				target.add_text((pounds ? grouped(static_cast<std::uint64_t>(weight.value + 0.5f), target.language) : std::to_wstring(tenths / 10))
					+ (pounds || tenths % 10 == 0 ? L"" : target.localized(text_id::common_decimal_separator) + std::to_wstring(tenths % 10))
					+ L" " + weight.unit, color_muted);
			}
		}
	}

	void add_damage(builder &target, const data &values)
	{
		const auto add = [&target](const symbol shown, const float damage)
		{
			const color tint = damage >= high_damage ? color_red : color_text;
			target.separate();
			target.add_symbol(shown, 16, 16, tint);
			target.add_text(percent_text(damage), tint);
		};
		if (std::isnan(values.vehicle_damage))
		{
			return;
		}
		add(values.vehicle_type == vehicle_class::bus ? symbol::bus : values.vehicle_type == vehicle_class::car ? symbol::car
			: symbol::truck, values.vehicle_damage);
		if (values.trailer)
		{
			add(symbol::trailer, values.trailer_damage);
		}
		if (has_cargo_damage(values))
		{
			add(symbol::cargo, values.cargo_damage);
		}
	}

	box build(const widget_item item, const data &values, const assets &source, const settings::language language)
	{
		builder target(source, language);
		switch (item)
		{
		case widget_item::time:
			add_time(target, values);
			break;
		case widget_item::real_time:
			if (values.real_time >= 0)
			{
				target.add_symbol(symbol::clock, 16, 16, color_text);
				target.add_text(clock_text(static_cast<std::uint32_t>(values.real_time)));
			}
			break;
		case widget_item::rest:
			if (values.rest_available)
			{
				add_limit(target, symbol::fatigue, 23, 16, values.rest);
			}
			break;
		case widget_item::mandatory_break:
			if (values.break_available)
			{
				add_limit(target, symbol::mandatory_break, 17, 17, values.mandatory_break);
			}
			break;
		case widget_item::speed:
			add_speed(target, values);
			break;
		case widget_item::speed_limit:
			if (!std::isnan(values.speed))
			{
				add_speed_limit(target, values);
			}
			break;
		case widget_item::gear:
			add_gear(target, values);
			break;
		case widget_item::retarder:
			add_retarder(target, values);
			break;
		case widget_item::engine_brake:
			add_engine_brake(target, values);
			break;
		case widget_item::cruise_control:
			add_cruise_control(target, values);
			break;
		case widget_item::engine_speed:
			add_engine_speed(target, values);
			break;
		case widget_item::adaptive_cruise_control:
			add_adaptive_cruise_control(target, values);
			break;
		case widget_item::lane_assistant:
			if (values.assistants_available)
			{
				target.add_symbol(symbol::lane_assistant, 30, 17, values.active_lane_assistant ? color_green
					: values.lane_assistant ? color_text : color_inactive);
			}
			break;
		case widget_item::g_force:
			add_g_force(target, values);
			break;
		case widget_item::fuel:
			add_fuel(target, values);
			break;
		case widget_item::blinkers:
			if (!std::isnan(values.speed))
			{
				add_lamp(target, symbol::left, 14, 17, values.left_blinker, color_green);
				add_lamp(target, symbol::right, 14, 17, values.right_blinker, color_green);
			}
			break;
		case widget_item::lights:
			if (!std::isnan(values.speed))
			{
				add_lamp(target, symbol::parking_lights, 28, 17, values.parking_lights, color_green);
				add_lamp(target, symbol::low_beam, 16, 17, values.low_beam, color_green);
				add_lamp(target, symbol::high_beam, 16, 17, values.high_beam, color_blue);
			}
			break;
		case widget_item::lamps:
			if (!std::isnan(values.speed))
			{
				add_lamps(target, values);
			}
			break;
		case widget_item::destination:
			add_destination(target, values);
			break;
		case widget_item::distance:
			add_distance(target, values);
			break;
		case widget_item::driving_time:
			if (has_route(values))
			{
				target.add_symbol(symbol::place, 12, 16, color_text);
				target.add_text(duration_text(static_cast<std::int64_t>(values.driving_time / 60 + 0.5f)));
			}
			break;
		case widget_item::arrival:
			if (has_route(values) && values.time_available && (bus_arrival_shown || !(values.vehicle_type == vehicle_class::bus || values.line.active)))
			{
				// The same symbols as for the destination.
				const bool stop = values.line.active;
				target.add_symbol(stop ? symbol::bus_stop : symbol::destination, stop ? 16.0f : 13.0f, 16, color_text);
				target.add_text(arrival_text(arrival_time(values), values, target.language));
			}
			break;
		case widget_item::remaining_time:
			add_remaining_time(target, values);
			break;
		case widget_item::cargo:
			add_cargo(target, values);
			break;
		case widget_item::income:
			if (values.line.active || values.freight.active)
			{
				target.add_symbol(symbol::income, 16, 16, color_text);
				target.add_text(money_text(static_cast<double>(values.line.active ? values.line.income
					: values.freight.income), values.units, &target.source, target.language));
			}
			break;
		case widget_item::satisfaction:
			if (values.line.active && !std::isnan(values.satisfaction))
			{
				target.add_symbol(symbol::satisfaction, 17, 17, color_text);
				target.add_text(std::to_wstring(static_cast<int>(values.satisfaction * 100 + 0.5f)) + L"%");
			}
			break;
		case widget_item::damage:
			add_damage(target, values);
			break;
		case widget_item::money:
			if (values.money_available)
			{
				target.add_symbol(symbol::money, 16, 16, color_text);
				target.add_text(money_text(static_cast<double>(values.money), values.units, &target.source, target.language), values.money < 0 ? color_red : color_text);
			}
			break;
		}
		return target.finish();
	}
}

namespace widget
{
	std::wstring clock_text(const std::uint32_t minutes)
	{
		return two_digits(minutes / 60 % 24) + L":" + two_digits(minutes % 60);
	}

	std::wstring day_and_clock_text(const std::uint32_t minutes, const settings::language language)
	{
		// The time of the game begins on a Monday.
		static constexpr text_id days[] = {text_id::widget_monday, text_id::widget_tuesday, text_id::widget_wednesday,
			text_id::widget_thursday, text_id::widget_friday, text_id::widget_saturday, text_id::widget_sunday};
		return std::wstring(languages::text(days[minutes / (24 * 60) % 7], language)) + L" " + clock_text(minutes);
	}

	std::wstring duration_text(const std::int64_t minutes)
	{
		const std::int64_t length = minutes < 0 ? -minutes : minutes;
		return (minutes < 0 ? L"-" : L"") + (length >= 60 ? std::to_wstring(length / 60) + L"h " : L"")
			+ (length >= 60 ? two_digits(static_cast<std::uint32_t>(length % 60)) : std::to_wstring(length)) + L"min";
	}

	std::wstring percent_text(const float part)
	{
		// Slight damage is not shown as none.
		const int percent = part > 0 ? static_cast<int>(std::ceil(part * 100 - 0.001f)) : 0;
		return std::to_wstring((std::min)(percent, 100)) + L"%";
	}

	std::wstring distance_text(const float meters, const bool miles, const settings::language language)
	{
		const float distance = meters / (miles ? 1609.344f : 1000.0f);
		const int tenths = static_cast<int>(distance * 10 + 0.5f);
		return (tenths >= 100 ? grouped(static_cast<std::uint64_t>(distance + 0.5f), language)
			: std::to_wstring(tenths / 10) + languages::text(text_id::common_decimal_separator, language) + std::to_wstring(tenths % 10)) + (miles ? L" mi" : L" km");
	}

	double currency_ratio(const units::options &units, const assets *const source)
	{
		return source && units.currency >= 0 && units.currency < static_cast<int>(source->currencies.size())
			? source->currencies[units.currency].ratio : 1;
	}

	std::wstring money_text(const double amount, const units::options &units, const assets *const source, const settings::language language,
		const int decimals)
	{
		const currency *const known = source && units.currency >= 0
			&& units.currency < static_cast<int>(source->currencies.size()) ? &source->currencies[units.currency] : nullptr;
		const std::int64_t scale = decimals > 0 ? 100 : 1;
		const auto parts = std::llround(std::abs(amount) * (known ? known->ratio : 1) * scale);
		const std::wstring number = (amount < 0 ? L"-" : L"") + grouped(static_cast<std::uint64_t>(parts / scale), language)
			+ (decimals > 0 ? languages::text(text_id::common_decimal_separator, language) + two_digits(static_cast<std::uint32_t>(parts % scale)) : L"");
		// Each language has its own place for the sign of the euro.
		if (known ? known->code == L"EUR" : units.game == game_kind::ets2)
		{
			return languages::text(text_id::widget_euro_prefix, language) + number + languages::text(text_id::widget_euro_suffix, language);
		}
		return known ? known->prefix + number + known->suffix : L"$" + number;
	}

	bool has_route(const data &values)
	{
		return values.distance > 0 && values.driving_time > 0;
	}

	std::uint32_t arrival_time(const data &values)
	{
		const std::uint32_t driving = static_cast<std::uint32_t>(values.driving_time / 60 + 0.5f);
		// Matches the schedule and the delay of a bus.
		return values.line.active ? (std::max)(values.minutes, values.timetable.departure) + driving + values.timetable.reserve
			: values.minutes + driving;
	}

	std::int64_t bus_delay(const data &values)
	{
		// The expected delay at the next stop as in the game, or the one that the bus already has.
		const std::int64_t arrival = has_route(values) ? arrival_time(values)
			: (std::max)(values.minutes, values.timetable.departure);
		const std::int64_t difference = arrival - values.line.planned_arrival;
		return difference > accepted_delay ? difference : 0;
	}

	std::int64_t time_left(const data &values)
	{
		return static_cast<std::int64_t>(values.freight.delivery_time) - values.minutes;
	}

	bool is_late(const data &values)
	{
		const std::int64_t left = time_left(values);
		return left < 0 || (has_route(values) && values.driving_time / 60 > left);
	}

	bool has_cargo_damage(const data &values)
	{
		return values.cargo_loaded || (values.freight.active && values.freight.by_car && !values.freight.cargo.empty());
	}

	data example(const vehicle_class type, const game_kind game, const settings::language language, const data &given)
	{
		data result;
		result.units = given.units;
		result.vehicle_type = type;
		result.electric = given.electric;
		result.time_available = true;
		result.minutes = 2 * 24 * 60 + 14 * 60 + 35;
		result.real_time = 20 * 60 + 15;
		result.rest_available = true;
		result.rest = 7 * 60 + 40;
		result.break_available = true;
		result.mandatory_break = 2 * 60 + 5;
		result.speed = 82 / 3.6f;
		result.speed_limit = (given.units.miles ? 88.51f : 80) / 3.6f;
		result.cruise_control = 82 / 3.6f;
		result.engine_speed = 1240;
		result.assistants_available = true;
		result.following_distance = 30;
		result.active_lane_assistant = true;
		result.side_force = 0.12f;
		result.back_force = -0.08f;
		result.gear_available = true;
		result.gear = 12;
		result.retarder_available = true;
		result.retarder_level = 2;
		result.retarder_steps = 5;
		result.fuel = 64;
		result.fuel_capacity = 100;
		result.left_blinker = true;
		result.parking_lights = true;
		result.low_beam = true;
		result.engine_brake = true;
		result.engine_brake_available = true;
		result.engine_brake_working = true;
		result.engine_brake_level = 2;
		result.engine_brake_steps = 3;
		result.distance = 347000;
		result.driving_time = 4 * 3600 + 12 * 60;
		result.vehicle_damage = 0.02f;
		result.money_available = true;
		result.money = 1254300;
		if (type == vehicle_class::bus)
		{
			result.line.active = true;
			result.line.stop = L"Innsbruck Hbf";
			result.line.planned_arrival = result.minutes + 4 * 60 + 15;
			result.line.passengers = 38;
			result.line.income = 21480;
			result.satisfaction = 0.94f;
		}
		else
		{
			result.freight.active = true;
			const bool american = game == game_kind::ats;
			result.freight.city = american ? L"Denver" : L"Innsbruck";
			result.freight.company = american ? L"Wallbert" : L"Tradeaux";
			result.freight.cargo = languages::text(text_id::widget_example_cargo, language);
			result.freight.income = 21480;
			result.freight.delivery_time = result.minutes + 12 * 60 + 20;
			result.freight.by_car = type == vehicle_class::car;
			if (type == vehicle_class::truck)
			{
				result.freight.mass = 22000;
				result.trailer = true;
				result.trailer_damage = 0.01f;
				result.cargo_loaded = true;
			}
		}
		return result;
	}

	const wchar_t *item_name(const widget_item item, const settings::language language)
	{
		return languages::text(descriptions[static_cast<int>(item)].name, language);
	}

	symbol item_symbol(const widget_item item)
	{
		return descriptions[static_cast<int>(item)].shown;
	}

	bool operator==(const layout &first, const layout &second)
	{
		const auto same_piece = [](const piece &one, const piece &other)
		{
			return one.type == other.type && one.shown == other.shown && one.text == other.text && one.tint == other.tint
				&& one.left == other.left && one.shift == other.shift && one.width == other.width && one.part == other.part && one.size == other.size;
		};
		const auto same_box = [&same_piece](const box &one, const box &other)
		{
			return one.bounds.x == other.bounds.x && one.bounds.y == other.bounds.y && one.bounds.width == other.bounds.width
				&& std::equal(one.pieces.begin(), one.pieces.end(), other.pieces.begin(), other.pieces.end(), same_piece);
		};
		return std::equal(first.boxes.begin(), first.boxes.end(), second.boxes.begin(), second.boxes.end(), same_box);
	}

	layout arrange(const settings::widget_items &items, const data &values, const assets &source, const settings::language language,
		const float available_width, const float alignment)
	{
		layout result;
		std::size_t row_start = 0;
		float left = 0;
		float top = 0;
		std::vector<float> row_widths;
		std::vector<std::size_t> row_ends;
		const auto finish_row = [&]
		{
			if (result.boxes.size() > row_start)
			{
				row_widths.push_back(left - spacing);
				row_ends.push_back(result.boxes.size());
				result.width = (std::max)(result.width, left - spacing);
				row_start = result.boxes.size();
				top += row_height + spacing;
				left = 0;
			}
		};
		for (int index = 0; index < items.count; ++index)
		{
			box item = build(items.items[index], values, source, language);
			if (item.pieces.empty())
			{
				continue;
			}
			if (left > 0 && left + item.bounds.width > available_width)
			{
				finish_row();
			}
			item.bounds.x = left;
			item.bounds.y = top;
			left += item.bounds.width + spacing;
			result.boxes.push_back(std::move(item));
		}
		finish_row();
		result.height = (std::max)(0.0f, top - spacing);
		std::size_t position = 0;
		for (std::size_t row = 0; row < row_ends.size(); ++row)
		{
			for (; position < row_ends[row]; ++position)
			{
				result.boxes[position].bounds.x += (result.width - row_widths[row]) * alignment;
			}
		}
		return result;
	}

	void draw(const canvas &surface, const layout &content, const assets &source, const float x, const float y,
		const float scale, const float background, const float brightness, const bool continuous)
	{
		canvas target = surface;
		target.brightness = brightness;
		const backdrop behind = match_game(background);
		if (continuous && !content.boxes.empty())
		{
			fill_rounded(target, {x, y, content.width * scale, content.height * scale}, corner * scale, behind.tint, behind.opacity);
		}
		for (const box &item : content.boxes)
		{
			const area bounds{x + item.bounds.x * scale, y + item.bounds.y * scale, item.bounds.width * scale,
				item.bounds.height * scale};
			const float center = bounds.y + bounds.height / 2;
			if (item.background && !continuous)
			{
				fill_rounded(target, bounds, corner * scale, behind.tint, behind.opacity);
			}
			for (const piece &part : item.pieces)
			{
				const area place{bounds.x + part.left * scale, center + (part.shift - part.height / 2) * scale, part.width * scale,
					part.height * scale};
				switch (part.type)
				{
				case piece::kind::symbol:
					draw_symbol(target, source, part.shown, place, part.tint);
					break;
				case piece::kind::text:
					draw_text(target, source, part.text, place.x, center, part.size * scale, part.tint, part.bold);
					break;
				case piece::kind::gauge:
					draw_symbol(target, source, part.shown, place, color_inactive, empty_gauge_opacity);
					draw_symbol_part(target, source, part.shown, place, part.part, part.tint);
					break;
				case piece::kind::sign:
				{
					draw_symbol(target, source, part.shown, place, 0);
					const float size = part.size * scale;
					const float width = text_width(source, part.text, part.bold) * size;
					draw_text(target, source, part.text, place.x + (place.width - width) / 2, center, size, part.tint, part.bold);
					break;
				}
				}
			}
		}
	}
}
