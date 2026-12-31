// The macros of Windows would replace std::min and std::max.
#define NOMINMAX
#include "vehicle/gearbox.h"

#include <algorithm>

namespace
{
	using game_memory::gearbox_values;

	const game_memory::addresses *memory = nullptr;
	bool is_supported = false;
	bool is_realistic = false;
	gearbox::state shown;
	// The gearbox the shown values belong to, with its original ratio.
	gearbox_values standard;
	// The ratio that was written last.
	float written_ratio = 0;

	int to_hundredths(const float ratio)
	{
		return static_cast<int>(ratio * 100 + 0.5f);
	}

	void update_limits()
	{
		shown.ratio_limits = is_realistic ? gearbox::realistic_limits : gearbox::free_limits;
		// Some vehicles, for example electric ones, have completely different ratios.
		if (shown.standard_ratio < shown.ratio_limits.lowest || shown.standard_ratio > shown.ratio_limits.highest)
		{
			shown.ratio_limits.lowest = std::max(1, shown.standard_ratio * (is_realistic ? 3 : 2) / 4);
			shown.ratio_limits.highest = shown.standard_ratio * (is_realistic ? 6 : 8) / 4;
		}
	}

	int to_preset(const gearbox::state &values, const float ratio)
	{
		constexpr int step = 5;
		const int rounded = static_cast<int>(ratio / step + 0.5f) * step;
		return ratio > 0 ? std::max(values.ratio_limits.lowest, std::min(values.ratio_limits.highest, rounded)) : 0;
	}

	void use_gearbox(const gearbox_values &values)
	{
		standard = values;
		shown = gearbox::state();
		shown.available = true;
		shown.standard_ratio = to_hundredths(values.shared_ratio);
		shown.ratio = shown.standard_ratio;
		update_limits();
	}

	// The data is used by all vehicles with the same gearbox, so its ratio must be restored
	// even if the vehicle does not exist anymore.
	void restore_shared_ratio()
	{
		if (shown.tuned)
		{
			game_memory::restore_gearbox(standard, written_ratio);
		}
	}

	void follow_gearbox()
	{
		gearbox_values values;
		if (!is_supported || !game_memory::read_gearbox(*memory, values))
		{
			// The values are kept, because the vehicle can be missing for a moment.
			shown.available = false;
			return;
		}
		if (shown.standard_ratio == 0)
		{
			use_gearbox(values);
			return;
		}
		if (values.data != standard.data)
		{
			restore_shared_ratio();
			use_gearbox(values);
			return;
		}
		shown.available = true;
		const float expected = shown.tuned ? written_ratio : standard.shared_ratio;
		if (values.shared_ratio == expected && values.own_ratio == expected)
		{
			return;
		}
		if (values.shared_ratio == expected || values.shared_ratio == standard.shared_ratio)
		{
			// The game has created the vehicle again or read the data of the gearbox again.
			game_memory::write_gearbox(*memory, standard, expected);
			return;
		}
		use_gearbox(values);
	}
}

namespace gearbox
{
	float engine_speed(const float turns_per_meter, const int vehicle_speed, const int ratio)
	{
		constexpr float meters_per_minute = 1000 / 60.0f;
		return turns_per_meter * vehicle_speed * meters_per_minute * ratio / 100;
	}

	preset_ratios calculate_presets(const state &values, const tuning::state &engine, const float turns_per_meter,
		const vehicle_class type, const bool electric)
	{
		preset_ratios result{};
		if (!values.available)
		{
			return result;
		}
		const bool speeds_known = engine.available && turns_per_meter > 0;
		// The engine speed is proportional to the ratio, which is in hundredths.
		const float speed = engine_speed(turns_per_meter, highway_speed(type), 100);
		const float highway = electric || type == vehicle_class::car ? values.standard_ratio * 0.9f
			: speeds_known ? engine.standard_torque_speed * 100 / speed : 0;
		if (has_route_presets(type))
		{
			result[static_cast<int>(route_preset::highway)] = to_preset(values, highway);
			result[static_cast<int>(route_preset::country)] = to_preset(values, values.standard_ratio * 1.2f);
			result[static_cast<int>(route_preset::mountains)] = to_preset(values, values.standard_ratio * 1.4f);
			return result;
		}
		result[static_cast<int>(preset::heavy_load)] = to_preset(values, values.standard_ratio * (electric ? 1.3f : 1.5f));
		result[static_cast<int>(preset::highway)] = to_preset(values, highway);
		if (electric)
		{
			result[static_cast<int>(preset::racing)] = to_preset(values, values.standard_ratio * 1.15f);
		}
		else if (speeds_known)
		{
			result[static_cast<int>(preset::eco)] = std::min(values.standard_ratio, to_preset(values, highway * 0.9f));
			result[static_cast<int>(preset::racing)] = to_preset(values,
				engine.standard_power_speed * 100 / engine_speed(turns_per_meter, racing_speed, 100));
		}
		return result;
	}

	void initialize(const game_memory::addresses &addresses, const bool supported)
	{
		memory = &addresses;
		is_supported = supported;
		standard = gearbox_values();
		shown = state();
	}

	void shutdown()
	{
		if (is_supported)
		{
			follow_gearbox();
			if (!reset())
			{
				restore_shared_ratio();
			}
		}
		is_supported = false;
		shown = state();
	}

	void update(const bool realistic)
	{
		follow_gearbox();
		if (!shown.available || is_realistic == realistic)
		{
			return;
		}
		is_realistic = realistic;
		update_limits();
		if (shown.tuned)
		{
			change(shown.ratio);
		}
	}

	const state &current()
	{
		return shown;
	}

	bool change(const int ratio)
	{
		if (!shown.available)
		{
			return false;
		}
		const int limited = std::max(shown.ratio_limits.lowest, std::min(shown.ratio_limits.highest, ratio));
		if (limited == shown.standard_ratio)
		{
			return reset();
		}
		const float value = limited / 100.0f;
		if (!game_memory::write_gearbox(*memory, standard, value))
		{
			return false;
		}
		written_ratio = value;
		shown.ratio = limited;
		shown.tuned = true;
		return true;
	}

	bool reset()
	{
		if (!shown.available || (shown.tuned && !game_memory::write_gearbox(*memory, standard, standard.shared_ratio)))
		{
			return false;
		}
		shown.tuned = false;
		shown.ratio = shown.standard_ratio;
		return true;
	}
}
