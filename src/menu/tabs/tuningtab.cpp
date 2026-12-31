#include "menu/symbols.h"
#include "menu/tabs/tabs.h"

#include <windowsx.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

using namespace menu_ui;

// The engine, the gearbox, the suspension, the tires and the workshop, each in its own section.
namespace
{
	bool has_route_presets()
	{
		return gearbox::has_route_presets(current_state.vehicle_type);
	}

	// The rows of the tuning tab, each with its slider.
	constexpr REAL tuning_padding = 24;
	constexpr REAL tuning_row_height = 108;
	constexpr REAL tuning_bar_offset = 72;
	constexpr REAL tuning_bar_height = 14;
	constexpr REAL tuning_reset_height = 36;
	constexpr REAL label_top = content_top + category_height + 16;
	constexpr REAL card_top = label_top + 22;
	constexpr REAL preset_height = 30;
	constexpr REAL preset_gap = 8;
	constexpr REAL line_height = 18;
	// Between a slider with its explanation and the next heading, so that it is clear what belongs together.
	constexpr REAL group_gap = 26;
	constexpr REAL torque_top = card_top + tuning_row_height + group_gap;
	constexpr REAL engine_hint_top = torque_top + tuning_row_height + 2;
	constexpr REAL turbo_top = engine_hint_top + line_height + group_gap;
	constexpr REAL turbo_hint_top = turbo_top + tuning_row_height + 2;
	constexpr REAL engine_reset_top = turbo_hint_top + line_height + group_gap;
	constexpr REAL preset_top = card_top + tuning_row_height + 4;
	constexpr REAL mode_label_top = preset_top + preset_height + 10 + group_gap;
	constexpr REAL mode_top = mode_label_top + 20;
	constexpr REAL shift_time_top = mode_top + preset_height + group_gap;
	constexpr REAL gearbox_reset_top = shift_time_top + tuning_row_height + group_gap;
	constexpr REAL scope_top = card_top + 8;
	constexpr REAL suspension_hint_top = scope_top + preset_height + 4;
	// The vehicle from above with its front on the left.
	constexpr REAL vehicle_top = suspension_hint_top + line_height + 4;
	constexpr REAL wheel_text_height = 28;
	constexpr REAL wheel_width = 48;
	constexpr REAL wheel_height = 24;
	constexpr REAL track_width = 26;
	constexpr REAL vehicle_height = 2 * (wheel_text_height + wheel_height) + track_width;
	constexpr REAL height_top = vehicle_top + vehicle_height - 4;
	constexpr REAL stiffness_top = height_top + tuning_row_height;
	constexpr REAL suspension_switch_top = stiffness_top + tuning_row_height + 4;
	// The name and the value are in one line.
	constexpr REAL small_row_height = 40;
	constexpr REAL small_bar_offset = 22;
	constexpr REAL trailer_switch_top = card_top + tuning_row_height + group_gap;
	constexpr REAL trailer_switch_height = 28;
	constexpr REAL grip_reset_top = trailer_switch_top + trailer_switch_height + group_gap;
	constexpr REAL formula_label_top = grip_reset_top + tuning_reset_height + 10 + group_gap;
	constexpr REAL formula_top = formula_label_top + 22;
	constexpr REAL formula_height = 152;
	constexpr REAL notice_gap = 8;
	constexpr int power_step = 5;
	constexpr int torque_step = 50;
	// Also for the percentages and the shift time.
	constexpr int fine_step = 5;
	// In centimeters, also for the travel and the speed.
	constexpr int height_step = 1;
	// The mouse wheel changes the values in smaller steps.
	constexpr int power_wheel_step = 1;
	constexpr int torque_wheel_step = 10;
	constexpr int fine_wheel_step = 1;

	// The torque when the slider of the power was pressed, or the other way round. It is only
	// changed as long as the moved slider requires it.
	// Also the wheels when a slider of the suspension was pressed.
	int kept_second_value = 0;

	// The button of the example that was used last.
	int used_preset = control_none;

	// The wheels that the sliders of the suspension change, as bits. All wheels are selected by default.
	unsigned int clicked_wheels = ~0u;

	enum class category
	{
		engine,
		gearbox,
		suspension,
		tires,
		workshop
	};

	category active_category = category::engine;

	// The sliders of the tuning tab, in the order of their controls.
	enum class tuned_value
	{
		power,
		torque,
		axle,
		turbo,
		shift_time,
		tire_grip,
		height,
		stiffness,
		travel,
		speed
	};

	constexpr tuned_value tuned_values[] = {tuned_value::power, tuned_value::torque, tuned_value::axle, tuned_value::turbo,
		tuned_value::shift_time, tuned_value::tire_grip, tuned_value::height, tuned_value::stiffness,
		tuned_value::travel, tuned_value::speed};

	bool is_category(const int id)
	{
		return id >= control_tuning_category_first && id < control_tuning_category_first + tuning_category_count;
	}

	bool is_suspension(const tuned_value value)
	{
		return value == tuned_value::height || value == tuned_value::stiffness;
	}

	bool is_movement(const tuned_value value)
	{
		return value == tuned_value::travel || value == tuned_value::speed;
	}

	enum class wheel_group
	{
		all,
		front,
		rear
	};

	unsigned int wheels_of(const wheel_group group)
	{
		unsigned int result = 0;
		for (int index = 0; index < current_state.suspension.count; ++index)
		{
			if (group == wheel_group::all || current_state.suspension.wheels[index].front == (group == wheel_group::front))
			{
				result |= 1u << index;
			}
		}
		return result;
	}

	unsigned int selected_wheels()
	{
		// Another vehicle can have fewer wheels.
		const unsigned int all = wheels_of(wheel_group::all);
		return (clicked_wheels & all) != 0 ? clicked_wheels & all : all;
	}

	int wheel_value(const tuned_value value, const suspension::wheel &wheel)
	{
		return value == tuned_value::height ? wheel.height : wheel.stiffness;
	}

	// The lowest and the highest value of the selected wheels.
	tuning::limits selected_values(const tuned_value value)
	{
		tuning::limits result;
		bool found = false;
		for (int index = 0; index < current_state.suspension.count; ++index)
		{
			if (selected_wheels() >> index & 1)
			{
				const int amount = wheel_value(value, current_state.suspension.wheels[index]);
				result.lowest = found ? (std::min)(result.lowest, amount) : amount;
				result.highest = found ? (std::max)(result.highest, amount) : amount;
				found = true;
			}
		}
		return result;
	}

	category category_of(const tuned_value value)
	{
		return value == tuned_value::axle || value == tuned_value::shift_time ? category::gearbox
			: value == tuned_value::tire_grip ? category::tires
			: is_suspension(value) || is_movement(value) ? category::suspension : category::engine;
	}

	// Only trucks have trailers.
	bool has_trailer_switch()
	{
		return current_state.vehicle_type == vehicle_class::truck;
	}

	// The automatic movement has its own card below the one of the wheels.
	REAL wheels_card_bottom()
	{
		return suspension_switch_top + (has_trailer_switch() ? trailer_switch_height : 0) + 8;
	}

	REAL movement_card_top()
	{
		return wheels_card_bottom() + 8;
	}

	REAL movement_top()
	{
		return movement_card_top() + 26;
	}

	REAL travel_top()
	{
		return movement_top() + preset_height + 8;
	}

	REAL movement_card_bottom()
	{
		return travel_top() + 2 * small_row_height + 8;
	}

	REAL suspension_reset_top()
	{
		return movement_card_bottom() + 8;
	}

	RectF tuning_row(const tuned_value value)
	{
		const REAL top = value == tuned_value::torque ? torque_top
			: value == tuned_value::turbo ? turbo_top : value == tuned_value::shift_time ? shift_time_top
			: value == tuned_value::height ? height_top : value == tuned_value::stiffness ? stiffness_top
			: value == tuned_value::travel ? travel_top()
			: value == tuned_value::speed ? travel_top() + small_row_height : card_top;
		return RectF(content_left, top, content_width, is_movement(value) ? small_row_height : tuning_row_height);
	}

	RectF tuning_bar(const tuned_value value)
	{
		const RectF row = tuning_row(value);
		return RectF(row.X + tuning_padding, row.Y + (is_movement(value) ? small_bar_offset : tuning_bar_offset), row.Width - 2 * tuning_padding, tuning_bar_height);
	}

	// Only the sliders of the shown section can be used.
	bool is_tuning_available(const tuned_value value)
	{
		if (category_of(value) != active_category)
		{
			return false;
		}
		switch (value)
		{
		case tuned_value::axle:
			return current_state.gearbox.available;
		case tuned_value::turbo:
			return current_state.engine.available && current_state.turbo.available;
		case tuned_value::shift_time:
			return current_state.gearbox.available && current_state.shift_time.available;
		case tuned_value::tire_grip:
			return current_state.grip.available;
		case tuned_value::height:
		case tuned_value::stiffness:
		case tuned_value::travel:
		case tuned_value::speed:
			return current_state.suspension.available;
		default:
			return current_state.engine.available;
		}
	}

	const tuning::limits &tuning_limits(const tuned_value value)
	{
		switch (value)
		{
		case tuned_value::power:
			return current_state.engine.power_limits;
		case tuned_value::torque:
			return current_state.engine.torque_limits;
		case tuned_value::axle:
			return current_state.gearbox.ratio_limits;
		case tuned_value::turbo:
			return current_state.turbo.limits;
		case tuned_value::shift_time:
			return current_state.shift_time.limits;
		case tuned_value::height:
			return current_state.suspension.heights;
		case tuned_value::stiffness:
			return current_state.suspension.stiffness;
		case tuned_value::speed:
			return suspension::speed_limits;
		case tuned_value::travel:
			return current_state.suspension.travels;
		default:
			return current_state.grip.limits;
		}
	}

	int current_value(const tuned_value value)
	{
		switch (value)
		{
		case tuned_value::power:
			return current_state.engine.power;
		case tuned_value::torque:
			return current_state.engine.torque;
		case tuned_value::axle:
			return current_state.gearbox.ratio;
		case tuned_value::turbo:
			return current_state.turbo.value;
		case tuned_value::shift_time:
			return current_state.shift_time.value;
		case tuned_value::height:
		case tuned_value::stiffness:
		{
			// The middle if the selected wheels have different values.
			const tuning::limits values = selected_values(value);
			return (values.lowest + values.highest) / 2;
		}
		case tuned_value::speed:
			return current_state.suspension.speed;
		case tuned_value::travel:
			return current_state.suspension.travel;
		default:
			return current_state.grip.tires;
		}
	}

	int standard_value(const tuned_value value)
	{
		return value == tuned_value::power ? current_state.engine.standard_power
			: value == tuned_value::torque ? current_state.engine.standard_torque
			: value == tuned_value::axle ? current_state.gearbox.standard_ratio
			: value == tuned_value::shift_time ? current_state.shift_time.standard
			: value == tuned_value::height ? 0 : value == tuned_value::speed ? suspension::standard_speed
			: value == tuned_value::travel ? suspension::standard_travel : 100;
	}

	int preset_ratio(const int id)
	{
		return id == control_preset_default ? current_state.gearbox.standard_ratio
			: current_state.axle_presets[id - control_preset_first];
	}

	int slider_of(const tuned_value value)
	{
		return control_power_slider + static_cast<int>(value);
	}

	REAL tuning_position(const tuned_value value, const int amount)
	{
		const RectF bar = tuning_bar(value);
		const tuning::limits &limits = tuning_limits(value);
		const REAL part = limits.highest > limits.lowest
			? static_cast<REAL>(amount - limits.lowest) / (limits.highest - limits.lowest) : 1.0f;
		return bar.X + bar.Width * (part < 0 ? 0 : part > 1 ? 1 : part);
	}

	int limit_tuning(const tuned_value value, const int amount)
	{
		const tuning::limits &limits = tuning_limits(value);
		return amount < limits.lowest ? limits.lowest : amount > limits.highest ? limits.highest : amount;
	}

	int tuned_value_at(const tuned_value value, const LPARAM position)
	{
		constexpr REAL snap_distance = 5;
		const RectF bar = tuning_bar(value);
		const tuning::limits &limits = tuning_limits(value);
		const int step = value == tuned_value::power ? power_step : value == tuned_value::torque ? torque_step
			: value == tuned_value::height || is_movement(value) ? height_step : fine_step;
		const REAL x = GET_X_LPARAM(position) / scale;
		const int standard = standard_value(value);
		if (standard <= limits.highest && std::fabs(x - tuning_position(value, standard)) <= snap_distance)
		{
			return standard;
		}
		const REAL part = (x - bar.X) / bar.Width;
		if (part <= 0 || part >= 1)
		{
			return part <= 0 ? limits.lowest : limits.highest;
		}
		return limit_tuning(value,
			static_cast<int>(std::floor((limits.lowest + part * (limits.highest - limits.lowest)) / step + 0.5f)) * step);
	}

	// The middle of an axle, horizontally. The distances are the ones of the vehicle.
	REAL axle_center(const int axle)
	{
		const suspension::state &shown = current_state.suspension;
		constexpr REAL left = content_left + tuning_padding + 70;
		constexpr REAL right = content_left + content_width - tuning_padding - 70;
		// Two axles close to each other must not cover the texts of their wheels.
		constexpr REAL smallest_distance = 66;
		const int count = shown.count / 2;
		const float first = shown.wheels[0].position;
		const float length = shown.wheels[(count - 1) * 2].position - first;
		if (count < 2 || length <= 0)
		{
			return (left + right) / 2;
		}
		const REAL distance = (std::min)(smallest_distance, (right - left) / (count - 1));
		std::array<REAL, suspension::max_wheels / 2> centers{};
		for (int index = 0; index < count; ++index)
		{
			centers[index] = left + (right - left) * (shown.wheels[index * 2].position - first) / length;
			centers[index] = index > 0 ? (std::max)(centers[index], centers[index - 1] + distance) : centers[index];
		}
		centers[count - 1] = (std::min)(centers[count - 1], right);
		for (int index = count - 2; index >= 0; --index)
		{
			centers[index] = (std::min)(centers[index], centers[index + 1] - distance);
		}
		return centers[axle];
	}

	// The left wheels are at the bottom, because the vehicle looks to the left.
	bool is_left_wheel(const int index)
	{
		return current_state.suspension.wheels[index].side < 0;
	}

	RectF wheel_bounds(const int index)
	{
		return RectF(axle_center(index / 2) - wheel_width / 2,
			vehicle_top + wheel_text_height + (is_left_wheel(index) ? wheel_height + track_width : 0), wheel_width, wheel_height);
	}

	RectF axle_bounds(const int axle)
	{
		return RectF(axle_center(axle) - wheel_width / 2, vehicle_top + wheel_text_height + wheel_height, wheel_width, track_width);
	}

	void add_suspension_controls(const REAL left, const REAL width)
	{
		constexpr int scope_count = 3;
		const REAL scope_width = (width - (scope_count - 1) * preset_gap) / scope_count;
		for (int index = 0; index < scope_count; ++index)
		{
			controls.push_back({control_suspension_all + index,
				RectF(left + index * (scope_width + preset_gap), scope_top, scope_width, preset_height),
				wheels_of(static_cast<wheel_group>(index)) != 0});
		}
		for (int index = 0; index < current_state.suspension.count; ++index)
		{
			controls.push_back({control_suspension_wheel_first + index, wheel_bounds(index), true});
		}
		for (int axle = 0; axle < current_state.suspension.count / 2; ++axle)
		{
			controls.push_back({control_suspension_axle_first + axle, axle_bounds(axle), true});
		}
		constexpr int movement_count = 3;
		const REAL movement_width = (width - (movement_count - 1) * preset_gap) / movement_count;
		for (int index = 0; index < movement_count; ++index)
		{
			controls.push_back({control_move_all + index,
				RectF(left + index * (movement_width + preset_gap), movement_top(), movement_width, preset_height), true});
		}
		if (has_trailer_switch())
		{
			controls.push_back({control_trailer_height, RectF(left, suspension_switch_top, width, trailer_switch_height), true});
		}
		controls.push_back({control_reset_suspension,
			RectF(content_left, suspension_reset_top(), content_width, tuning_reset_height),
			current_state.suspension.is_tuned()});
	}

	void add_controls()
	{
		constexpr REAL tab_width = (content_width - (tuning_category_count - 1) * category_gap) / tuning_category_count;
		for (int index = 0; index < tuning_category_count; ++index)
		{
			controls.push_back({control_tuning_category_first + index,
				RectF(content_left + index * (tab_width + category_gap), content_top, tab_width, category_height), true});
		}
		for (const tuned_value value : tuned_values)
		{
			if (is_tuning_available(value))
			{
				const RectF bar = tuning_bar(value);
				controls.push_back({slider_of(value), RectF(bar.X - 14, bar.Y - 10, bar.Width + 28, bar.Height + 20), true});
			}
		}
		const REAL left = content_left + tuning_padding;
		constexpr REAL width = content_width - 2 * tuning_padding;
		if (active_category == category::engine && current_state.engine.available)
		{
			controls.push_back({control_reset_engine, RectF(left, engine_reset_top, width, tuning_reset_height),
				current_state.engine.tuned || current_state.turbo.tuned});
		}
		if (active_category == category::gearbox && current_state.gearbox.available)
		{
			// Electric trucks have no example for Eco, which is the first one.
			const int first_preset = current_state.electric && !has_route_presets() ? 1 : 0;
			const int shown_presets = (has_route_presets() ? gearbox::route_preset_count : preset_count) - first_preset;
			const REAL preset_width = (width - shown_presets * preset_gap) / (shown_presets + 1);
			controls.push_back({control_preset_default, RectF(left, preset_top, preset_width, preset_height), true});
			for (int index = 0; index < shown_presets; ++index)
			{
				controls.push_back({control_preset_first + first_preset + index,
					RectF(left + (index + 1) * (preset_width + preset_gap), preset_top, preset_width, preset_height),
					current_state.axle_presets[first_preset + index] > 0});
			}
			constexpr REAL mode_width = (width - (mode_count - 1) * preset_gap) / mode_count;
			for (int index = 0; index < mode_count; ++index)
			{
				controls.push_back({control_mode_first + index,
					RectF(left + index * (mode_width + preset_gap), mode_top, mode_width, preset_height),
					current_state.shifting.available});
			}
			controls.push_back({control_reset_gearbox, RectF(left, gearbox_reset_top, width, tuning_reset_height),
				current_state.gearbox.tuned || current_state.shifting.is_tuned() || current_state.shift_time.tuned});
		}
		if (active_category == category::suspension && current_state.suspension.available)
		{
			add_suspension_controls(left, width);
		}
		if (active_category == category::tires && current_state.grip.available)
		{
			if (has_trailer_switch())
			{
				controls.push_back({control_trailer_grip, RectF(left, trailer_switch_top, width, trailer_switch_height), true});
			}
			controls.push_back({control_reset_grip, RectF(left, grip_reset_top, width, tuning_reset_height),
				current_state.grip.is_tuned()});
		}
		if (active_category == category::workshop)
		{
			add_workshop_control(label_top);
		}
	}

	std::wstring tuning_text(const tuned_value value, const int amount)
	{
		return value == tuned_value::height ? (amount > 0 ? L"+" : L"") + short_length_text(amount)
			: value == tuned_value::travel ? short_length_text(amount)
			: value == tuned_value::speed ? short_length_text(amount) + L"/s"
			: value == tuned_value::axle ? data_text(amount / 100.0f, 2, L": 1")
			: value == tuned_value::shift_time ? data_text(amount / 100.0f, 2, L"s")
			: data_text(static_cast<float>(amount), 0, value == tuned_value::power ? localized(text_id::tuning_hp)
				: value == tuned_value::torque ? L"Nm" : L"%");
	}

	void draw_tuning_slider(Graphics &graphics, const tuned_value value)
	{
		const RectF bar = tuning_bar(value);
		const REAL end = tuning_position(value, current_value(value));
		fill_rounded(graphics, bar, corner_radius, color_field);
		Gdiplus::GraphicsPath outline;
		add_rounded_rectangle(outline, bar, corner_radius);
		const Gdiplus::GraphicsState before = graphics.Save();
		graphics.SetClip(&outline, Gdiplus::CombineModeIntersect);
		const Gdiplus::SolidBrush brush(color_selected);
		graphics.FillRectangle(&brush, bar.X, bar.Y, end - bar.X, bar.Height);
		graphics.Restore(before);

		draw_slider_mark(graphics, bar, tuning_position(value, standard_value(value)));

		// The small rows have no space for them.
		if (!is_movement(value))
		{
			const RectF labels(bar.X, bar.GetBottom() + 5, bar.Width, 16);
			const tuning::limits &limits = tuning_limits(value);
			draw_text(tuning_text(value, limits.lowest).c_str(), labels, 11, color_muted);
			draw_text(tuning_text(value, limits.highest).c_str(), labels, 11, color_muted, false, DWRITE_TEXT_ALIGNMENT_TRAILING);
		}

		const bool active = hovered_control == slider_of(value) || pressed_control == slider_of(value);
		const Gdiplus::PointF handle(end, bar.Y + bar.Height / 2);
		draw_slider_handle(graphics, handle, active);
	}

	const wchar_t *tuning_name(const tuned_value value)
	{
		switch (value)
		{
		case tuned_value::power:
			return localized(text_id::common_engine_power);
		case tuned_value::torque:
			return localized(text_id::common_torque);
		case tuned_value::axle:
			return localized(text_id::tuning_axle_ratio);
		case tuned_value::turbo:
			return localized(text_id::tuning_turbo_response);
		case tuned_value::shift_time:
			return localized(text_id::tuning_shift_time);
		case tuned_value::height:
			return localized(text_id::tuning_height);
		case tuned_value::stiffness:
			return localized(text_id::tuning_suspension_stiffness);
		case tuned_value::speed:
			return localized(text_id::common_speed);
		case tuned_value::travel:
			return localized(text_id::tuning_suspension_travel);
		default:
			return localized(text_id::tuning_tire_grip);
		}
	}

	// The reason why the turbocharger or the shift time cannot be changed.
	const wchar_t *unavailable_reason(const tuned_value value)
	{
		if (!current_state.response_supported)
		{
			return localized(text_id::common_not_supported_in_this_game_version);
		}
		if (value == tuned_value::turbo)
		{
			return current_state.electric ? localized(text_id::tuning_electric_engines_have_no_turbocharger)
				: localized(text_id::tuning_no_effect_with_this_engine);
		}
		return current_state.single_gear ? localized(text_id::tuning_no_effect_with_a_single_gear)
			: current_state.electric ? localized(text_id::tuning_electric_vehicles_use_a_fixed_time)
			: localized(text_id::tuning_no_effect_with_this_gearbox);
	}

	void draw_tuning_row(Graphics &graphics, const tuned_value value)
	{
		const RectF row = tuning_row(value);
		const RectF bar = tuning_bar(value);
		const RectF heading(bar.X, row.Y + 10, bar.Width, 18);
		const RectF amount(bar.X, row.Y + 28, bar.Width, 34);
		draw_text(tuning_name(value), heading, 13, color_muted);
		if (!is_tuning_available(value))
		{
			draw_text(unavailable_reason(value), RectF(bar.X, row.Y + 32, bar.Width, 20), 14, color_disabled);
			return;
		}
		std::wstring text = tuning_text(value, current_value(value));
		if (is_suspension(value))
		{
			const tuning::limits values = selected_values(value);
			text = tuning_text(value, values.lowest)
				+ (values.lowest == values.highest ? L"" : L"  \u2026  " + tuning_text(value, values.highest));
		}
		// The effect of the value.
		std::wstring effect;
		if (value == tuned_value::power)
		{
			text += L" (" + std::to_wstring(tuning::to_kilowatts(current_value(value))) + L" kW)";
		}
		else if (value == tuned_value::torque)
		{
			effect = localized(text_id::tuning_at) + current_state.engine_speeds;
		}
		else if (value == tuned_value::axle && current_state.cruising_speed > 0)
		{
			effect = data_text(static_cast<float>(current_state.cruising_speed), 0, filled_text(text_id::tuning_rpm_at_speed,
				speed_text(gearbox::highway_speed(current_state.vehicle_type))).c_str());
		}
		draw_text(text.c_str(), amount, 24, color_text, true);
		draw_text((localized(text_id::tuning_default) + tuning_text(value, standard_value(value))).c_str(), heading, 13,
			color_muted, false, DWRITE_TEXT_ALIGNMENT_TRAILING);
		draw_text(effect.c_str(), amount, 16, color_text, true, DWRITE_TEXT_ALIGNMENT_TRAILING);
		draw_tuning_slider(graphics, value);
	}

	// The name and the value above the slider in one line.
	void draw_small_row(Graphics &graphics, const tuned_value value)
	{
		const RectF row = tuning_row(value);
		const RectF line(row.X + tuning_padding, row.Y, row.Width - 2 * tuning_padding, 18);
		draw_text(tuning_name(value), line, 13, color_muted);
		draw_text(tuning_text(value, current_value(value)).c_str(), line, 13, color_text, true,
			DWRITE_TEXT_ALIGNMENT_TRAILING);
		draw_tuning_slider(graphics, value);
	}

	// Shown instead of the sliders.
	void draw_tuning_message(const RectF &card, const bool supported)
	{
		draw_text(!supported ? localized(text_id::tuning_tuning_is_not_supported_in_this_game_version)
				: vehicle_needed_text(),
			card, 14, color_muted, false, DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	bool is_preset(const int id)
	{
		return id >= control_preset_default && id < control_preset_first + preset_count;
	}

	// Several examples can have the same ratio at a limit, but only one of them is active: the
	// one used last, otherwise the first one.
	bool is_active_preset(const int id)
	{
		const auto matches = [](const control &item)
		{
			return is_preset(item.id) && item.enabled && preset_ratio(item.id) == current_state.gearbox.ratio;
		};
		int active = control_none;
		for (const control &item : controls)
		{
			if (matches(item) && (active == control_none || item.id == used_preset))
			{
				active = item.id;
			}
		}
		return active == id;
	}

	// The shifting mode that suits the example best.
	shifting::mode preset_mode(const int id)
	{
		if (id == control_preset_default)
		{
			return current_state.shifting.standard;
		}
		if (has_route_presets())
		{
			const auto preset = static_cast<gearbox::route_preset>(id - control_preset_first);
			return preset == gearbox::route_preset::highway ? shifting::mode::eco
				: preset == gearbox::route_preset::country ? shifting::mode::normal : shifting::mode::power;
		}
		const auto preset = static_cast<gearbox::preset>(id - control_preset_first);
		return preset == gearbox::preset::eco ? shifting::mode::eco
			: preset == gearbox::preset::highway ? shifting::mode::normal : shifting::mode::power;
	}

	bool is_mode(const int id)
	{
		return id >= control_mode_first && id < control_mode_first + mode_count;
	}

	const wchar_t *mode_name(const shifting::mode mode)
	{
		return mode == shifting::mode::eco ? localized(text_id::tuning_eco) : mode == shifting::mode::normal ? localized(text_id::tuning_normal)
			: mode == shifting::mode::power ? localized(text_id::tuning_power) : localized(text_id::tuning_disabled);
	}

	void draw_hint(const wchar_t *const text, const REAL top)
	{
		draw_text(text, RectF(content_left, top, content_width, line_height), 12, color_muted, false,
			DWRITE_TEXT_ALIGNMENT_CENTER);
	}

	// Returns false if the card only shows the reason why its values are not available.
	bool draw_tuning_card(Graphics &graphics, const REAL reset_top, const bool available, const bool supported)
	{
		const RectF card(content_left, card_top, content_width, reset_top + tuning_reset_height + 10 - card_top);
		fill_rounded(graphics, card, corner_radius, color_panel);
		if (!available)
		{
			draw_tuning_message(card, supported);
		}
		return available;
	}

	void draw_engine(Graphics &graphics)
	{
		draw_section_label(localized(text_id::tuning_engine_label), label_top);
		if (draw_tuning_card(graphics, engine_reset_top, current_state.engine.available, current_state.tuning_supported))
		{
			draw_tuning_row(graphics, tuned_value::power);
			draw_tuning_row(graphics, tuned_value::torque);
			// Electric engines turn so fast that both values can be changed independently.
			draw_hint(current_state.electric
					? localized(text_id::tuning_more_nm_helps_when_pulling_away_more_hp)
					: localized(text_id::tuning_power_and_torque_depend_on_each_other_the),
				engine_hint_top);
			draw_tuning_row(graphics, tuned_value::turbo);
			if (is_tuning_available(tuned_value::turbo))
			{
				draw_hint(localized(text_id::tuning_the_boost_pressure_builds_up_faster_with_a), turbo_hint_top);
			}
		}
		draw_notice(graphics, localized(text_id::tuning_reset_when_the_engine_is_replaced), engine_reset_top + tuning_reset_height + 10 + notice_gap);
	}

	void draw_gearbox(Graphics &graphics)
	{
		draw_section_label(localized(text_id::tuning_gearbox_label), label_top);
		if (draw_tuning_card(graphics, gearbox_reset_top, current_state.gearbox.available, current_state.gearbox_supported))
		{
			draw_tuning_row(graphics, tuned_value::axle);
			const RectF label(content_left + tuning_padding, mode_label_top, content_width - 2 * tuning_padding, 16);
			draw_text(localized(text_id::tuning_shifting_mode_of_the_automatic_gearbox), label, 13, color_muted);
			const std::wstring standard = current_state.shifting.available
				? localized(text_id::tuning_default) + std::wstring(mode_name(current_state.shifting.standard))
				: current_state.single_gear ? localized(text_id::tuning_no_effect_with_a_single_gear)
				: localized(text_id::tuning_not_available);
			draw_text(standard.c_str(), label, 13, color_muted, false, DWRITE_TEXT_ALIGNMENT_TRAILING);
			draw_tuning_row(graphics, tuned_value::shift_time);
		}
		draw_notice(graphics, localized(text_id::tuning_reset_when_the_gearbox_is_replaced), gearbox_reset_top + tuning_reset_height + 10 + notice_gap);
	}

	void draw_vehicle(Graphics &graphics)
	{
		const suspension::state &shown = current_state.suspension;
		constexpr REAL overhang = 58;
		constexpr REAL inset = 5;
		const RectF front_axle = axle_bounds(0);
		const REAL left = axle_center(0) - overhang;
		const REAL right = axle_center(shown.count / 2 - 1) + overhang;
		const RectF body(left, front_axle.Y - wheel_height + inset, right - left, track_width + 2 * (wheel_height - inset));
		fill_rounded(graphics, body, 2 * corner_radius, color_field, color_field_border);
		// The headlights show where the front is.
		constexpr REAL light_width = 5;
		constexpr REAL light_height = 10;
		for (const REAL top : {body.Y + 8, body.GetBottom() - 8 - light_height})
		{
			fill_rounded(graphics, RectF(body.X + 4, top, light_width, light_height), 2, color_highlight);
		}
		for (int index = 0; index < shown.count; ++index)
		{
			const suspension::wheel &wheel = shown.wheels[index];
			const RectF bounds = wheel_bounds(index);
			constexpr REAL text_width = 64;
			constexpr REAL text_height = 13;
			const REAL text_left = bounds.X + (bounds.Width - text_width) / 2;
			const REAL top = is_left_wheel(index) ? bounds.GetBottom() + 2 : bounds.Y - wheel_text_height;
			const bool selected = selected_wheels() >> index & 1;
			draw_text(tuning_text(tuned_value::height, wheel.height).c_str(), RectF(text_left, top, text_width, text_height), 11,
				wheel.height != 0 ? color_highlight : selected ? color_text : color_muted, false, DWRITE_TEXT_ALIGNMENT_CENTER);
			draw_text(tuning_text(tuned_value::stiffness, wheel.stiffness).c_str(),
				RectF(text_left, top + text_height, text_width, text_height), 11,
				wheel.stiffness != 100 ? color_highlight : selected ? color_text : color_muted, false, DWRITE_TEXT_ALIGNMENT_CENTER);
		}
	}

	void draw_suspension(Graphics &graphics)
	{
		draw_section_label(localized(text_id::tuning_suspension_label), label_top);
		// Without a vehicle there is only one card.
		const REAL card_bottom = current_state.suspension.available ? wheels_card_bottom() : movement_card_bottom();
		if (draw_tuning_card(graphics, card_bottom - tuning_reset_height - 10, current_state.suspension.available,
			current_state.suspension_supported))
		{
			draw_hint(localized(text_id::tuning_click_a_wheel_or_an_axle), suspension_hint_top);
			draw_vehicle(graphics);
			draw_tuning_row(graphics, tuned_value::height);
			draw_tuning_row(graphics, tuned_value::stiffness);
			const RectF card(content_left, movement_card_top(), content_width, movement_card_bottom() - movement_card_top());
			fill_rounded(graphics, card, corner_radius, color_panel);
			draw_text(localized(text_id::tuning_lowrider), RectF(card.X + tuning_padding, card.Y + 6, card.Width - 2 * tuning_padding, 18),
				14, color_text, true);
			draw_small_row(graphics, tuned_value::travel);
			draw_small_row(graphics, tuned_value::speed);
		}
		draw_notice(graphics, localized(text_id::tuning_reset_when_the_chassis_is_replaced),
			suspension_reset_top() + tuning_reset_height + notice_gap);
	}

	bool is_wheel(const int id)
	{
		return id >= control_suspension_wheel_first && id < control_suspension_wheel_first + suspension::max_wheels;
	}

	bool is_axle(const int id)
	{
		return id >= control_suspension_axle_first && id < control_suspension_axle_first + suspension::max_wheels / 2;
	}

	bool is_scope(const int id)
	{
		return id >= control_suspension_all && id <= control_suspension_rear;
	}

	// The wheels that are selected with a button, a wheel or an axle.
	unsigned int wheels_of_control(const int id)
	{
		return is_scope(id) ? wheels_of(static_cast<wheel_group>(id - control_suspension_all))
			: is_wheel(id) ? 1u << (id - control_suspension_wheel_first) : 3u << (2 * (id - control_suspension_axle_first));
	}

	void draw_wheel(Graphics &graphics, const control &item)
	{
		const bool selected = (selected_wheels() & wheels_of_control(item.id)) != 0;
		fill_rounded(graphics, item.bounds, 5, button_color(item, selected), color_outline);
		// The tread.
		Gdiplus::Pen pen(color_outline, 1.2f);
		for (int line = 1; line < 6; ++line)
		{
			const REAL x = item.bounds.X + item.bounds.Width * line / 6;
			graphics.DrawLine(&pen, x, item.bounds.Y + 5, x, item.bounds.GetBottom() - 5);
		}
	}

	void draw_axle(Graphics &graphics, const control &item)
	{
		const unsigned int wheels = wheels_of_control(item.id);
		constexpr REAL thickness = 10;
		const RectF beam(item.bounds.X + (item.bounds.Width - thickness) / 2, item.bounds.Y, thickness, item.bounds.Height);
		fill_rounded(graphics, beam, 1, button_color(item, (selected_wheels() & wheels) == wheels));
	}

	bool is_movement(const int id)
	{
		return id >= control_move_all && id <= control_move_rear;
	}

	suspension::movement movement_of(const int id)
	{
		return id == control_move_all ? suspension::movement::all
			: id == control_move_front ? suspension::movement::front : suspension::movement::rear;
	}

	const wchar_t *surface_name()
	{
		struct surface
		{
			const char *name;
			text_id text;
		};
		static constexpr surface surfaces[] = {{"road", text_id::tuning_asphalt}, {"road_smooth", text_id::tuning_smooth_road},
			{"road_coarse", text_id::tuning_coarse_road}, {"road_snow", text_id::tuning_snowy_road},
			{"road_dirt", text_id::tuning_dirt_road}, {"dirt", text_id::tuning_dirt}, {"snow", text_id::common_snow},
			{"grass", text_id::common_grass}, {"ice", text_id::tuning_ice}, {"metal", text_id::tuning_metal}, {"rubber", text_id::tuning_rubber},
			{"rumble_stripe", text_id::tuning_rumble_strip}, {"plastic", text_id::tuning_plastic},
			{"glass", text_id::tuning_glass}, {"wood", text_id::tuning_wood}, {"gravel", text_id::tuning_gravel},
			{"concrete", text_id::tuning_concrete}};
		if (current_state.grip.surface.empty())
		{
			return localized(text_id::tuning_mixed);
		}
		for (const surface &item : surfaces)
		{
			if (current_state.grip.surface == item.name)
			{
				return localized(item.text);
			}
		}
		return localized(text_id::tuning_other);
	}

	std::wstring grip_text(const int hundredths)
	{
		std::wstring text = data_text(hundredths / 100.0f, 2, L"");
		return text.substr(0, text.find_last_not_of(L' ') + 1);
	}

	// The values that the game uses at the moment, below the formula.
	void draw_grip_values(const REAL top)
	{
		const grip::state &grip = current_state.grip;
		const bool known = grip.available && grip.values_known;
		const std::wstring unknown = L"\u2013";
		const std::wstring percent = std::to_wstring(grip.tires) + L" %";
		struct column
		{
			std::wstring value;
			const wchar_t *name;
			std::wstring detail;
		};
		const column columns[] = {
			{grip_text(grip.surface_grip), localized(text_id::tuning_surface), surface_name()},
			{grip_text(grip.tire_grip), localized(text_id::tuning_tire_grip), percent},
			{grip_text(grip.wetness), localized(text_id::tuning_wetness),
				grip.wetness >= 100 ? localized(text_id::tuning_dry) : localized(text_id::tuning_wet)},
			{grip_text(grip.total_grip), localized(text_id::tuning_total_grip), L""}};
		static constexpr const wchar_t *signs[] = {L"\u00d7", L"\u00d7", L"="};
		constexpr REAL width = (content_width - 2 * card_padding) / 4;
		for (int index = 0; index < 4; ++index)
		{
			const REAL left = content_left + card_padding + index * width;
			const column &item = columns[index];
			draw_text((known ? item.value : unknown).c_str(), RectF(left, top, width, 30), 22,
				index == 3 ? color_highlight : color_text, true, DWRITE_TEXT_ALIGNMENT_CENTER);
			draw_text(item.name, RectF(left, top + 31, width, 16), 12, color_muted, false, DWRITE_TEXT_ALIGNMENT_CENTER);
			if (known)
			{
				draw_text(item.detail.c_str(), RectF(left, top + 47, width, 16), 12, color_text, false, DWRITE_TEXT_ALIGNMENT_CENTER);
			}
			if (index < 3)
			{
				draw_text(signs[index], RectF(left + width - 15, top, 30, 30), 20, color_muted, false, DWRITE_TEXT_ALIGNMENT_CENTER);
			}
		}
	}

	void draw_tires(Graphics &graphics)
	{
		draw_section_label(localized(text_id::tuning_tires_label), label_top);
		if (draw_tuning_card(graphics, grip_reset_top, current_state.grip.available, current_state.grip_supported))
		{
			draw_tuning_row(graphics, tuned_value::tire_grip);
		}
		draw_section_label(localized(text_id::tuning_current_grip_label), formula_label_top);
		fill_rounded(graphics, RectF(content_left, formula_top, content_width, formula_height), corner_radius, color_panel);
		draw_text(localized(text_id::tuning_grip_of_the_surface_tire_grip_wetness),
			RectF(content_left, formula_top + 12, content_width, 24), 16, color_text, true, DWRITE_TEXT_ALIGNMENT_CENTER);
		draw_grip_values(formula_top + 46);
		draw_hint(vehicle_text(text_id::tuning_average_of_all_wheels_of_the_truck_without,
			text_id::tuning_average_of_all_wheels_of_the_bus, text_id::tuning_average_of_all_wheels_of_the_car),
			formula_top + formula_height - 32);
		draw_notice(graphics, localized(text_id::tuning_the_grip_is_not_saved_and_stays_until),
			formula_top + formula_height + notice_gap);
	}

	void draw_tab(Graphics &graphics)
	{
		if (active_category == category::workshop)
		{
			draw_workshop(graphics, label_top);
			return;
		}
		draw_text(current_state.options.realistic_tuning ? localized(text_id::tuning_limits_realistic)
				: localized(text_id::tuning_limits_free),
			RectF(content_left, label_top, content_width, 16), 12, color_muted, false, DWRITE_TEXT_ALIGNMENT_TRAILING);
		if (active_category == category::engine)
		{
			draw_engine(graphics);
		}
		else if (active_category == category::gearbox)
		{
			draw_gearbox(graphics);
		}
		else if (active_category == category::suspension)
		{
			draw_suspension(graphics);
		}
		else
		{
			draw_tires(graphics);
		}
	}

	void draw_category_symbol(Graphics &graphics, const category shown)
	{
		Gdiplus::Pen pen(color_tile_symbol, 1.6f);
		pen.SetLineJoin(Gdiplus::LineJoinRound);
		Gdiplus::Pen accent(color_highlight, 1.8f);
		accent.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapRound);
		if (shown == category::engine)
		{
			// An engine block with its fan.
			const Gdiplus::PointF block[] = {{-5.4f, -4.4f}, {3.4f, -4.4f}, {6.0f, -1.6f}, {9.0f, -1.6f}, {9.0f, 6.6f},
				{6.0f, 6.6f}, {3.4f, 7.6f}, {-3.0f, 7.6f}, {-5.4f, 5.2f}};
			graphics.DrawPolygon(&pen, block, 9);
			graphics.DrawLine(&pen, -1.0f, -4.4f, -1.0f, -7.8f);
			graphics.DrawLine(&pen, -4.0f, -7.8f, 2.0f, -7.8f);
			graphics.DrawLine(&accent, -9.0f, -2.6f, -9.0f, 5.0f);
			graphics.DrawLine(&accent, -9.0f, 1.2f, -6.2f, 1.2f);
		}
		else if (shown == category::gearbox)
		{
			// The pattern of a gear lever.
			for (const REAL x : {-7.0f, 0.0f, 7.0f})
			{
				graphics.DrawLine(&pen, x, -5.0f, x, 7.6f);
			}
			graphics.DrawLine(&accent, -7.0f, 1.2f, 7.0f, 1.2f);
			draw_dot(graphics, {-7, -6}, 2.4f, color_highlight);
		}
		else if (shown == category::suspension)
		{
			// A spring between its plates.
			graphics.DrawLine(&pen, -6.0f, -8.4f, 6.0f, -8.4f);
			graphics.DrawLine(&pen, -6.0f, 8.4f, 6.0f, 8.4f);
			const Gdiplus::PointF spring[] = {{-5, -5.6f}, {5, -3.4f}, {-5, -1.1f}, {5, 1.1f}, {-5, 3.4f}, {5, 5.6f}};
			accent.SetLineJoin(Gdiplus::LineJoinRound);
			graphics.DrawLines(&accent, spring, 6);
		}
		else if (shown == category::workshop)
		{
			draw_wrench(graphics, 0, 0, color_tile_symbol, color_highlight);
		}
		else
		{
			// A tire with its tread.
			graphics.DrawEllipse(&pen, -8.6f, -8.6f, 17.2f, 17.2f);
			graphics.DrawEllipse(&accent, -4.0f, -4.0f, 8.0f, 8.0f);
			for (int index = 0; index < 8; ++index)
			{
				const REAL angle = index * pi / 4;
				graphics.DrawLine(&pen, 6.2f * std::cos(angle), 6.2f * std::sin(angle), 8.6f * std::cos(angle), 8.6f * std::sin(angle));
			}
		}
	}

	void draw_control(Graphics &graphics, const control &item)
	{
		if (is_category(item.id))
		{
			const auto shown = static_cast<category>(item.id - control_tuning_category_first);
			draw_symbol_tab(graphics, item, shown == category::engine ? localized(text_id::common_engine)
					: shown == category::gearbox ? localized(text_id::tuning_gearbox)
					: shown == category::suspension ? localized(text_id::tuning_suspension)
					: shown == category::tires ? localized(text_id::tuning_tires) : localized(text_id::tuning_workshop),
				shown == active_category, [&graphics, shown]
				{
					draw_category_symbol(graphics, shown);
				});
			return;
		}
		if (is_wheel(item.id))
		{
			draw_wheel(graphics, item);
			return;
		}
		if (is_axle(item.id))
		{
			draw_axle(graphics, item);
			return;
		}
		switch (item.id)
		{
		case control_suspension_all:
		case control_suspension_front:
		case control_suspension_rear:
			draw_button(graphics, item, localized(item.id == control_suspension_all ? text_id::tuning_all_wheels
					: item.id == control_suspension_front ? text_id::tuning_front : text_id::tuning_rear),
				item.enabled && selected_wheels() == wheels_of_control(item.id));
			break;
		case control_preset_default:
			draw_button(graphics, item, localized(text_id::common_default), is_active_preset(item.id));
			break;
		case control_preset_first:
		case control_preset_first + 1:
		case control_preset_first + 2:
		case control_preset_first + 3:
		{
			static constexpr text_id names[preset_count] = {text_id::tuning_eco, text_id::tuning_highway,
				text_id::tuning_heavy_load, text_id::tuning_racing};
			static constexpr text_id route_names[gearbox::route_preset_count] = {text_id::tuning_highway,
				text_id::tuning_country, text_id::tuning_mountains};
			const int index = item.id - control_preset_first;
			const text_id name = has_route_presets() ? route_names[index] : names[index];
			draw_button(graphics, item, localized(name), is_active_preset(item.id));
			break;
		}
		case control_mode_first:
		case control_mode_first + 1:
		case control_mode_first + 2:
		case control_mode_first + 3:
		{
			const auto mode = static_cast<shifting::mode>(item.id - control_mode_first);
			draw_button(graphics, item, mode_name(mode), item.enabled && current_state.shifting.selected == mode);
			break;
		}
		case control_reset_engine:
		case control_reset_gearbox:
		case control_reset_grip:
		case control_reset_suspension:
			draw_button(graphics, item, localized(text_id::tuning_reset_to_default));
			break;
		case control_move_all:
		case control_move_front:
		case control_move_rear:
			draw_button(graphics, item, localized(item.id == control_move_all ? text_id::tuning_up_and_down
					: item.id == control_move_front ? text_id::tuning_front_only : text_id::tuning_rear_only),
				current_state.suspension.moving == movement_of(item.id));
			break;
		case control_trailer_height:
			draw_switch(graphics, item, localized(text_id::tuning_height_also_for_the_trailer),
				current_state.options.trailer_height, color_selected, color_highlight);
			break;
		case control_trailer_grip:
			draw_switch(graphics, item, localized(text_id::tuning_tire_grip_also_for_the_trailer),
				current_state.options.trailer_grip, color_selected, color_highlight);
			break;
		case control_open_workshop:
			draw_workshop_button(graphics, item);
			break;
		default:
			break;
		}
	}

	bool is_tuning_slider(const int id)
	{
		return id >= control_power_slider && id <= control_suspension_speed_slider;
	}

	tuned_value value_of(const int slider)
	{
		return static_cast<tuned_value>(slider - control_power_slider);
	}

	menu::action action_of(const tuned_value value)
	{
		static constexpr menu::action actions[] = {menu::action::tune_power, menu::action::tune_torque, menu::action::tune_axle,
			menu::action::tune_turbo, menu::action::tune_shift_time, menu::action::tune_tire_grip,
			menu::action::tune_suspension_height, menu::action::tune_suspension_stiffness,
			menu::action::tune_suspension_travel, menu::action::tune_suspension_speed};
		return actions[static_cast<int>(value)];
	}

	// The second value of a request. Only the power and the torque depend on each other, and the suspension needs the wheels.
	int second_value(const tuned_value value)
	{
		return value == tuned_value::power ? current_value(tuned_value::torque)
			: value == tuned_value::torque ? current_value(tuned_value::power)
			: is_suspension(value) ? static_cast<int>(selected_wheels()) : 0;
	}

	void request_tuning(const tuned_value value, const int amount, const int other_value)
	{
		if (!is_tuning_available(value))
		{
			return;
		}
		pending_request = {action_of(value), static_cast<unsigned int>(amount)};
		pending_request.other_value = static_cast<unsigned int>(other_value);
	}

	void scroll_tuning(const REAL x, const REAL y, const int delta)
	{
		for (const tuned_value value : tuned_values)
		{
			if (!is_tuning_available(value) || pressed_control != control_none || !tuning_row(value).Contains(x, y))
			{
				continue;
			}
			wheel_remainder += delta;
			const int steps = wheel_remainder / WHEEL_DELTA;
			wheel_remainder %= WHEEL_DELTA;
			if (steps == 0)
			{
				continue;
			}
			// Several steps can follow before the next update.
			const int amount = pending_request.type == action_of(value) ? static_cast<int>(pending_request.value)
				: current_value(value);
			const int step = value == tuned_value::power ? power_wheel_step
				: value == tuned_value::torque ? torque_wheel_step : fine_wheel_step;
			request_tuning(value, limit_tuning(value, amount + steps * step), second_value(value));
		}
	}

	void activate(const int id)
	{
		if (is_category(id))
		{
			active_category = static_cast<category>(id - control_tuning_category_first);
			refresh();
			return;
		}
		if (is_scope(id) || is_wheel(id) || is_axle(id))
		{
			// Also keeps all wheels selected for another vehicle.
			clicked_wheels = id == control_suspension_all ? ~0u : wheels_of_control(id);
			refresh();
			return;
		}
		if (is_movement(id))
		{
			// The active button stops the movement.
			const suspension::movement selected = movement_of(id);
			pending_request = {menu::action::move_suspension, static_cast<unsigned int>(
				current_state.suspension.moving == selected ? suspension::movement::none : selected)};
			return;
		}
		switch (id)
		{
		case control_reset_suspension:
			pending_request = {menu::action::reset_suspension};
			break;
		case control_reset_engine:
			pending_request = {menu::action::reset_engine};
			break;
		case control_preset_default:
		case control_preset_first:
		case control_preset_first + 1:
		case control_preset_first + 2:
		case control_preset_first + 3:
			used_preset = id;
			pending_request = {menu::action::use_axle_preset, static_cast<unsigned int>(preset_ratio(id))};
			pending_request.other_value = static_cast<unsigned int>(preset_mode(id));
			break;
		case control_mode_first:
		case control_mode_first + 1:
		case control_mode_first + 2:
		case control_mode_first + 3:
			pending_request = {menu::action::tune_shifting, static_cast<unsigned int>(id - control_mode_first)};
			break;
		case control_reset_gearbox:
			used_preset = control_none;
			pending_request = {menu::action::reset_gearbox};
			break;
		case control_trailer_height:
		{
			settings::values options = current_state.options;
			options.trailer_height = !options.trailer_height;
			request_settings_change(options);
			break;
		}
		case control_trailer_grip:
		{
			settings::values options = current_state.options;
			options.trailer_grip = !options.trailer_grip;
			request_settings_change(options);
			break;
		}
		case control_reset_grip:
			pending_request = {menu::action::reset_grip};
			break;
		case control_open_workshop:
			pending_request = {menu::action::open_workshop, 0};
			break;
		default:
			break;
		}
	}

	bool hold(const int id, const LPARAM position, const bool pressed)
	{
		if (!is_tuning_slider(id))
		{
			return false;
		}
		const tuned_value value = value_of(id);
		if (pressed)
		{
			kept_second_value = second_value(value);
		}
		request_tuning(value, tuned_value_at(value, position), kept_second_value);
		return true;
	}

	bool has_tooltip(const int id)
	{
		return current_state.gearbox.available
			&& ((is_preset(id) && preset_ratio(id) > 0) || (is_mode(id) && current_state.shifting.available));
	}

	// The tooltips of all buttons in the same row are within this area.
	RectF tooltip_area(const int id)
	{
		return RectF(content_left, (is_mode(id) ? mode_top : preset_top) + preset_height + 4, content_width,
			tooltip_height);
	}

	// The speeds and weights of the texts in the units of the game.
	std::wstring tooltip_text(const text_id id)
	{
		// In kilograms.
		constexpr float light = 15000;
		constexpr float heavy = 25000;
		const auto weight = [](const float kilograms)
		{
			// Pounds in thousands.
			const units::amount shown = units::weight(current_state.units, kilograms);
			const float step = current_state.units.weight == units::weight_unit::pounds ? 1000.0f : 1.0f;
			return data_text(std::round(shown.value / step) * step, 0, shown.unit);
		};
		switch (id)
		{
		case text_id::tuning_full_torque_from_speed:
			return filled_text(id, speed_text(gearbox::highway_speed(current_state.vehicle_type)));
		case text_id::tuning_full_power_at_speed:
			return filled_text(id, speed_text(gearbox::racing_speed));
		case text_id::tuning_for_empty_or_light_trips_up_to_15:
			return filled_text(id, weight(light));
		case text_id::tuning_for_long_distances_with_usual_cargo_of_15:
		{
			const std::wstring lowest = weight(light);
			return filled_text(id, lowest.substr(0, lowest.find(L' ')) + L"\u2013" + weight(heavy));
		}
		case text_id::tuning_for_heavy_cargo_from_25_tonnes_and_steep:
			return filled_text(id, weight(heavy));
		default:
			return localized(id);
		}
	}

	void draw_tooltip(Graphics &graphics)
	{
		using explanation = text_id[tooltip_lines];
		static constexpr explanation bus_texts[gearbox::route_preset_count] = {
			{text_id::tuning_for_long_journeys,
				text_id::tuning_full_torque_from_speed,
				text_id::tuning_quiet_driving_at_a_low_engine_speed},
			{text_id::tuning_for_country_roads_and_cities_with_many_stops,
				text_id::tuning_pulls_away_faster_after_every_stop,
				text_id::tuning_slightly_higher_engine_speed},
			{text_id::tuning_for_mountain_passes_and_steep_slopes,
				text_id::tuning_much_force_even_with_a_full_bus,
				text_id::tuning_higher_engine_speed_lower_top_speed}};
		// The full torque of a car depends too much on the engine to describe it.
		static constexpr explanation car_texts[gearbox::route_preset_count] = {
			{text_id::tuning_for_long_distances,
				text_id::tuning_lower_engine_speed_higher_top_speed,
				text_id::tuning_less_force_when_pulling_away},
			{text_id::tuning_for_country_roads_and_cities_with_many_stops,
				text_id::tuning_pulls_away_faster_after_every_stop,
				text_id::tuning_slightly_higher_engine_speed},
			{text_id::tuning_for_mountain_passes_and_steep_slopes,
				text_id::tuning_more_force_when_pulling_away,
				text_id::tuning_higher_engine_speed_lower_top_speed}};
		static constexpr explanation truck_texts[preset_count] = {
			{text_id::tuning_for_empty_or_light_trips_up_to_15,
				text_id::tuning_relaxed_driving_at_a_very_low_engine_speed,
				text_id::tuning_less_force_especially_on_slopes},
			{text_id::tuning_for_long_distances_with_usual_cargo_of_15,
				text_id::tuning_full_torque_from_speed,
				text_id::tuning_low_engine_speed_without_losing_force},
			{text_id::tuning_for_heavy_cargo_from_25_tonnes_and_steep,
				text_id::tuning_more_force_when_pulling_away,
				text_id::tuning_higher_engine_speed_lower_top_speed},
			{text_id::tuning_for_the_race_track_without_a_trailer,
				text_id::tuning_full_power_at_speed,
				text_id::tuning_works_best_together_with_engine_tuning}};
		static constexpr explanation default_texts = {
			text_id::tuning_the_original_axle_ratio,
			text_id::tuning_as_the_installed_gearbox_is_delivered,
			text_id::tuning_also_resets_the_shifting_mode};
		static constexpr explanation electric_highway_texts = {
			text_id::tuning_for_long_distances,
			text_id::tuning_lower_engine_speed_higher_top_speed,
			text_id::tuning_less_force_when_pulling_away};
		static constexpr explanation electric_racing_texts = {
			text_id::tuning_for_the_race_track_without_a_trailer,
			text_id::tuning_faster_acceleration_slightly_lower_top_speed,
			text_id::tuning_works_best_together_with_engine_tuning};
		static constexpr explanation mode_texts[mode_count] = {
			{text_id::tuning_economical_shifting,
				text_id::tuning_shifts_up_early_and_keeps_the_engine_speed,
				text_id::tuning_only_works_with_automatic_shifting},
			{text_id::tuning_balanced_shifting,
				text_id::tuning_the_middle_between_eco_and_power,
				text_id::tuning_only_works_with_automatic_shifting},
			{text_id::tuning_powerful_shifting,
				text_id::tuning_shifts_up_late_and_uses_higher_engine_speeds,
				text_id::tuning_only_works_with_automatic_shifting},
			{text_id::tuning_normal_shifting_of_the_game,
				text_id::tuning_the_shifting_does_not_adapt,
				text_id::tuning_only_works_with_automatic_shifting}};
		const int highway = control_preset_first + (has_route_presets() ? static_cast<int>(gearbox::route_preset::highway)
			: static_cast<int>(gearbox::preset::highway));
		const text_id *const texts = is_mode(hovered_control) ? mode_texts[hovered_control - control_mode_first]
			: hovered_control == control_preset_default ? default_texts
			: current_state.electric && hovered_control == highway ? electric_highway_texts
			: current_state.electric && !has_route_presets()
				&& hovered_control == control_preset_first + static_cast<int>(gearbox::preset::racing) ? electric_racing_texts
			: current_state.vehicle_type == vehicle_class::bus ? bus_texts[hovered_control - control_preset_first]
			: current_state.vehicle_type == vehicle_class::car ? car_texts[hovered_control - control_preset_first]
			: truck_texts[hovered_control - control_preset_first];
		const tuning::limits &limits = current_state.gearbox.ratio_limits;
		const int ratio = is_preset(hovered_control) ? preset_ratio(hovered_control) : 0;
		std::wstring texts_shown[tooltip_lines];
		const wchar_t *lines[tooltip_lines];
		for (int index = 0; index < tooltip_lines; ++index)
		{
			texts_shown[index] = tooltip_text(texts[index]);
			lines[index] = texts_shown[index].c_str();
			// The goal may not be reached completely at a limit.
			if (index == tooltip_lines - 1 && hovered_control != control_preset_default && (ratio == limits.lowest || ratio == limits.highest))
			{
				lines[index] = localized(text_id::tuning_adjusted_to_the_selected_limits);
			}
		}
		draw_tooltip_box(graphics, tooltip_area(hovered_control), hovered_control, lines);
	}

	void initialize()
	{
		active_category = category::engine;
		clicked_wheels = ~0u;
	}
}

namespace menu_ui
{
	const page tuning_page = []
	{
		page result;
		result.add_controls = add_controls;
		result.draw = draw_tab;
		result.draw_control = draw_control;
		result.activate = activate;
		result.hold = hold;
		result.scroll = scroll_tuning;
		result.initialize = initialize;
		result.has_tooltip = has_tooltip;
		result.tooltip_area = tooltip_area;
		result.draw_tooltip = draw_tooltip;
		return result;
	}();
}
