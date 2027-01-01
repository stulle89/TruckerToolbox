#include "graphics/sight.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
	// In seconds. The time until a vehicle is checked again, and how long a visible part has to be out of sight, so that a post or a
	// sign does not hide it.
	constexpr float check_interval = 0.1f;
	constexpr float hide_time = 0.5f;
	// How long a part may be unknown, since the last check.
	constexpr float longest_unknown = 0.2f;
	// The time for all checks of a frame in milliseconds, and after reset.
	constexpr double frame_time = 0.5;
	constexpr double first_time = 4;

	struct vehicle_state
	{
		const std::uint8_t *object = nullptr;
		bool checked = false;
		// The parts of the light at the last check, and the ones of them that do not reach the vehicle.
		unsigned parts = 0;
		unsigned hidden = 0;
		// Since the last check, and since each part has reached the vehicle.
		float age = 0;
		float covered_times[sight::most_parts] = {};
	};

	const game_memory::addresses *memory = nullptr;
	bool supported = false;
	bool first = true;
	std::vector<vehicle_state> states;

	std::int64_t counter()
	{
		LARGE_INTEGER value = {};
		QueryPerformanceCounter(&value);
		return value.QuadPart;
	}

	double counts_per_millisecond()
	{
		static const double result = []
		{
			LARGE_INTEGER value = {};
			QueryPerformanceFrequency(&value);
			return static_cast<double>(value.QuadPart) / 1000;
		}();
		return result;
	}

	enum class answer
	{
		ready,
		delayed,
		failed
	};

	// Returns the parts of the light that do not reach the vehicle.
	answer check(const sight::view &view, const std::int64_t deadline, unsigned &blocked_parts)
	{
		answer result = answer::failed;
		blocked_parts = 0;
		game_memory::protect_reading([&]
		{
			for (int part = 0; part < sight::most_parts; ++part)
			{
				if (!(view.parts >> part & 1))
				{
					continue;
				}
				const sight::line (&lines)[sight::line_count] = view.lines[part];
				double from[3] = {};
				double to[3] = {};
				for (const sight::line &line : lines)
				{
					for (int axis = 0; axis < 3; ++axis)
					{
						for (const double (&start)[3] : line.from)
						{
							from[axis] += start[axis] / (sight::line_count * sight::start_count);
						}
						to[axis] += line.to[axis] / sight::line_count;
					}
				}
				double space = 0;
				for (const sight::line &line : lines)
				{
					space = (std::max)({space, std::hypot(line.to[0] - to[0], line.to[2] - to[2]), std::abs(line.to[1] - to[1])});
					for (const double (&start)[3] : line.from)
					{
						space = (std::max)({space, std::hypot(start[0] - from[0], start[2] - from[2]), std::abs(start[1] - from[1])});
					}
				}
				if (!game_memory::prepare_sight(*memory, from, to, static_cast<float>(space) + 1, deadline))
				{
					result = answer::delayed;
					return true;
				}
				bool blocked = true;
				for (int number = 0; number < sight::line_count && blocked; ++number)
				{
					blocked = false;
					for (int start = 0; start < sight::start_count && !blocked; ++start)
					{
						if (!game_memory::read_line_of_sight(*memory, lines[number].from[start], lines[number].to, blocked))
						{
							return false;
						}
					}
				}
				blocked_parts |= static_cast<unsigned>(blocked) << part;
			}
			result = answer::ready;
			return true;
		});
		return result;
	}

	vehicle_state previous_state(const std::uint8_t *const object, const std::size_t index)
	{
		if (index < states.size() && states[index].object == object)
		{
			return states[index];
		}
		const auto found = std::find_if(states.begin(), states.end(), [object](const vehicle_state &state)
			{
				return state.object == object;
			});
		vehicle_state result;
		result.object = object;
		return found == states.end() ? result : *found;
	}
}

namespace sight
{
	void initialize(const game_memory::addresses &source, const bool is_supported)
	{
		memory = &source;
		supported = is_supported;
		reset();
	}

	bool is_supported()
	{
		return supported;
	}

	void reset()
	{
		states.clear();
		first = true;
	}

	bool update(const std::uint8_t *const *const objects, const int count, const float seconds, const view_builder build,
		unsigned *const hidden, unsigned *const known)
	{
		std::fill(hidden, hidden + count, 0u);
		std::fill(known, known + count, ~0u);
		if (!supported)
		{
			return false;
		}
		std::vector<vehicle_state> current;
		std::vector<int> due;
		for (int index = 0; index < count; ++index)
		{
			vehicle_state state = previous_state(objects[index], index);
			// After reset, the light is already on, so nothing may be unknown.
			state.age = first ? longest_unknown : state.age + seconds;
			if (!state.checked || state.age >= check_interval)
			{
				due.push_back(index);
			}
			current.push_back(state);
		}
		states = std::move(current);
		// The ones that have waited longest.
		std::stable_sort(due.begin(), due.end(), [](const int left, const int right)
			{
				const vehicle_state &one = states[left];
				const vehicle_state &other = states[right];
				return one.checked != other.checked ? !one.checked : one.age > other.age;
			});
		const auto deadline = counter() + static_cast<std::int64_t>((first ? first_time : frame_time) * counts_per_millisecond());
		first = first && count == 0;
		for (const int index : due)
		{
			if (counter() >= deadline)
			{
				break;
			}
			static view lines;
			lines.parts = 0;
			build(index, lines);
			unsigned blocked = 0;
			const answer result = check(lines, deadline, blocked);
			if (result == answer::failed)
			{
				reset();
				std::fill(hidden, hidden + count, 0u);
				return false;
			}
			if (result == answer::delayed)
			{
				break;
			}
			vehicle_state &state = states[index];
			unsigned hidden_parts = 0;
			for (int part = 0; part < most_parts; ++part)
			{
				const unsigned bit = 1u << part;
				float &time = state.covered_times[part];
				time = (blocked & bit) ? time + state.age : 0;
				// A part that the vehicle only enters now does not have to wait.
				if ((blocked & bit) && (!(state.parts & bit) || (state.hidden & bit) || time >= hide_time))
				{
					hidden_parts |= bit;
				}
			}
			state.parts = lines.parts;
			state.hidden = hidden_parts;
			state.checked = true;
			state.age = 0;
		}
		for (int index = 0; index < count; ++index)
		{
			hidden[index] = states[index].hidden;
			if (states[index].age < longest_unknown)
			{
				known[index] = states[index].checked ? states[index].parts : 0u;
			}
		}
		return true;
	}
}
