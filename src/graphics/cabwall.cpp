#include "graphics/cabwall.h"

#include "gameplay/vehiclemodel.h"

#include <Windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <cmath>
#include <exception>
#include <thread>

namespace
{
	using namespace vehicle_model;

	// The wall is divided into rows of this height.
	constexpr float row_height = 0.05f;
	constexpr int row_count = 100;
	constexpr float no_wall = -100;
	// In the middle of the truck. The parts at its sides are often longer than the wall.
	constexpr float sides[] = {-0.2f, 0.01f, 0.2f};

	// The rearmost point of the cab in each row.
	using rows = std::array<float, row_count>;

	std::thread worker;
	std::atomic<bool> cancelled{false};
	std::atomic<cab_wall::status> state{cab_wall::status::none};
	// Only changed while the thread is not running.
	std::string measured_cab;
	rows measured_rows;

	void add_triangle(rows &target, const point (&corners)[3])
	{
		for (const float side : sides)
		{
			// The line in which the triangle crosses this side.
			point ends[2];
			int count = 0;
			for (int index = 0; index < 3; ++index)
			{
				const point &a = corners[index];
				const point &b = corners[(index + 1) % 3];
				if (count < 2 && (a.x < side) != (b.x < side))
				{
					const float part = (side - a.x) / (b.x - a.x);
					ends[count++] = {side, a.y + part * (b.y - a.y), a.z + part * (b.z - a.z)};
				}
			}
			if (count != 2)
			{
				continue;
			}
			if (ends[0].y > ends[1].y)
			{
				std::swap(ends[0], ends[1]);
			}
			const float height = ends[1].y - ends[0].y;
			if (!(height > 0) || !(ends[0].y > -10 && ends[1].y < 10))
			{
				continue;
			}
			const int first = (std::max)(static_cast<int>(std::ceil(ends[0].y / row_height)), 0);
			for (int row = first; row < row_count && row * row_height <= ends[1].y; ++row)
			{
				const float z = ends[0].z + (row * row_height - ends[0].y) / height * (ends[1].z - ends[0].z);
				target[row] = (std::max)(target[row], z);
			}
		}
	}

	bool measure(const std::string &definition, rows &result)
	{
		result.fill(no_wall);
		archives source;
		bytes text;
		bytes model;
		bytes description;
		if (!source.read_file(definition, text, &cancelled))
		{
			return false;
		}
		std::string name = find_attribute(text, "model");
		if (name.empty())
		{
			name = find_attribute(text, "detail_model");
		}
		std::string variant = find_attribute(text, "variant");
		for (char &character : variant)
		{
			character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
		}
		return source.read_model(name, model, description, &cancelled)
			&& visit_triangles(model, description, variant, [&result](point (&corners)[3])
			{
				add_triangle(result, corners);
				return !cancelled;
			});
	}

	void work()
	{
		SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
		bool success = false;
		try
		{
			success = measure(measured_cab, measured_rows);
		}
		catch (const std::exception &)
		{
			// Not enough memory.
			success = false;
		}
		state = success ? cab_wall::status::ready : cab_wall::status::unavailable;
	}

	int row_at(const float height)
	{
		return static_cast<int>((std::min)((std::max)(std::lround(height / row_height), 0L), row_count - 1L));
	}
}

namespace cab_wall
{
	bool is_cab(const std::string &definition)
	{
		return slot_of(definition) == "cabin" && definition.find("/accessory/") == std::string::npos;
	}

	void request(const std::string &definition)
	{
		if (state == status::loading || (state != status::none && definition == measured_cab))
		{
			return;
		}
		if (worker.joinable())
		{
			worker.join();
		}
		measured_cab = definition;
		if (definition.empty())
		{
			state = status::unavailable;
			return;
		}
		cancelled = false;
		state = status::loading;
		try
		{
			worker = std::thread(work);
		}
		catch (const std::exception &)
		{
			state = status::unavailable;
		}
	}

	status current_status()
	{
		return state;
	}

	bool find_place(const place &fifth_wheel, place &result)
	{
		// High enough to see the fifth wheel from above, but below the roof.
		constexpr float above_fifth_wheel = 1.4f;
		constexpr float below_roof = 0.25f;
		constexpr float smallest_height = 0.6f;
		// The rows that the camera could see, and the ones of the body of the camera.
		constexpr float lowest_row = 0.4f;
		constexpr float highest_row = 0.2f;
		// The cab moves on its springs, but the camera does not.
		constexpr float distance_from_wall = 0.2f;
		constexpr float smallest_distance = 0.3f;
		constexpr float largest_distance = 5.5f;
		if (state != status::ready || !(fifth_wheel.height > 0 && fifth_wheel.height < 3))
		{
			return false;
		}
		int top = row_count - 1;
		while (top > 0 && measured_rows[top] <= no_wall)
		{
			--top;
		}
		place found;
		found.height = (std::min)(fifth_wheel.height + above_fifth_wheel, top * row_height - below_roof);
		if (found.height < fifth_wheel.height + smallest_height)
		{
			return false;
		}
		float wall = no_wall;
		for (int row = row_at(fifth_wheel.height + lowest_row); row <= row_at(found.height + highest_row); ++row)
		{
			wall = (std::max)(wall, measured_rows[row]);
		}
		found.back = wall + distance_from_wall;
		const float distance = fifth_wheel.back - found.back;
		if (!(wall > no_wall && distance > smallest_distance && distance < largest_distance))
		{
			return false;
		}
		result = found;
		return true;
	}

	void shutdown()
	{
		cancelled = true;
		if (worker.joinable())
		{
			worker.join();
		}
		state = status::none;
		measured_cab.clear();
	}
}
