#include "menu/common.h"

#include "widget/widget.h"

#include <cmath>
#include <cstdio>

namespace
{
	// A held button changes the value repeatedly after a short delay.
	constexpr ULONGLONG repeat_delay = 400;
	constexpr ULONGLONG repeat_interval = 40;

	// The button that is held down, and its next step.
	int held_step = menu_ui::control_none;
	void (*held_step_function)(int id) = nullptr;
	ULONGLONG next_step_time = 0;
}

namespace menu_ui
{
	menu::state current_state;
	menu::request pending_request;
	std::vector<control> controls;
	tab active_tab = tab::info;
	REAL scale = 1;
	int hovered_control = control_none;
	int pressed_control = control_none;
	int held_control = vehicle::no_control;
	int wheel_remainder = 0;
	bool redraw_needed = false;
	std::vector<RectF> hover_areas;
	menu::log_function log_message = nullptr;

	void log_error(const char *const message)
	{
		if (log_message)
		{
			log_message(message);
		}
	}

	const wchar_t *localized(const text_id id)
	{
		return languages::text(id, current_state.options.menu_language);
	}

	const wchar_t *vehicle_text(const text_id truck, const text_id bus, const text_id car)
	{
		const text_id texts[vehicle_class_count] = {truck, bus, car};
		return localized(texts[static_cast<int>(current_state.vehicle_type)]);
	}

	const wchar_t *class_name(const vehicle_class shown)
	{
		static constexpr text_id names[vehicle_class_count] = {text_id::common_truck, text_id::common_bus, text_id::common_car};
		return localized(names[static_cast<int>(shown)]);
	}

	const wchar_t *vehicle_needed_text()
	{
		return vehicle_text(text_id::common_available_once_you_have_a_truck, text_id::common_available_once_you_have_a_bus,
			text_id::common_available_once_you_have_a_car);
	}

	bool is_vehicle_button(const int id)
	{
		return id >= control_vehicle_first && id < control_vehicle_first + vehicle::control_count;
	}

	bool is_left_button_down()
	{
		const int button = GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON;
		return (GetAsyncKeyState(button) & 0x8000) != 0;
	}

	int wheel_steps(const int delta)
	{
		wheel_remainder += delta;
		const int steps = wheel_remainder / WHEEL_DELTA;
		wheel_remainder %= WHEEL_DELTA;
		return steps;
	}

	void start_step(const int id, void (*const step)(int id))
	{
		held_step = id;
		held_step_function = step;
		set_hovered_control(id);
		step(id);
		next_step_time = GetTickCount64() + repeat_delay;
	}

	void stop_step()
	{
		held_step = control_none;
	}

	void repeat_step()
	{
		if (held_step == control_none)
		{
			return;
		}
		if (!is_left_button_down())
		{
			held_step = control_none;
			return;
		}
		const ULONGLONG now = GetTickCount64();
		// Pauses while the mouse is not over the button.
		if (now >= next_step_time && hovered_control == held_step)
		{
			held_step_function(held_step);
			next_step_time = now + repeat_interval;
		}
	}

	void request_settings_change(const settings::values &options)
	{
		pending_request = {menu::action::change_settings, 0, options};
	}

	std::wstring grouped_digits(std::wstring text)
	{
		for (int index = static_cast<int>(text.size()) - 3; index > 0; index -= 3)
		{
			text.insert(static_cast<size_t>(index), localized(text_id::common_digit_separator));
		}
		return text;
	}

	std::wstring data_text(const float value, const int decimals, const wchar_t *const unit)
	{
		if (!std::isfinite(value))
		{
			return L"\u2013";
		}
		wchar_t digits[64]{};
		swprintf_s(digits, L"%.*f", decimals, std::fabs(value));
		std::wstring text = digits;
		const bool negative = value < 0 && text.find_first_of(L"123456789") != std::wstring::npos;
		const size_t point = text.find(L'.');
		const std::wstring fraction = point == std::wstring::npos ? L"" : localized(text_id::common_decimal_separator) + text.substr(point + 1);
		return (negative ? L"\u2212" : L"") + grouped_digits(text.substr(0, point)) + fraction + L" " + unit;
	}

	std::wstring data_text(const units::amount &shown, const int decimals)
	{
		return data_text(shown.value, decimals, shown.unit);
	}

	std::wstring filled_text(const text_id id, const std::wstring &value)
	{
		std::wstring text = localized(id);
		const std::size_t place = text.find(L"%s");
		return place == std::wstring::npos ? text : text.replace(place, 2, value);
	}

	std::wstring speed_text(const int kilometers_per_hour)
	{
		return data_text(units::speed(current_state.units, static_cast<float>(kilometers_per_hour)), 0);
	}

	std::wstring length_text(const int meters)
	{
		return data_text(units::length(current_state.units, static_cast<float>(meters)), 0);
	}

	std::wstring short_length_text(const int centimeters)
	{
		return data_text(units::short_length(current_state.units, static_cast<float>(centimeters)), current_state.units.miles ? 1 : 0);
	}

	std::wstring weight_text(const float kilograms)
	{
		return data_text(units::weight(current_state.units, kilograms), current_state.units.weight == units::weight_unit::pounds ? 0 : 1);
	}

	std::wstring money_text(const double amount, const int decimals)
	{
		return (amount < 0 ? L"\u2212" : L"") + widget::money_text(std::abs(amount), current_state.units, widget::loaded_assets(),
			current_state.options.menu_language, decimals);
	}
}
