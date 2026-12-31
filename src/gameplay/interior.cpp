#include "gameplay/interior.h"

#include "gameplay/vehiclemodel.h"

#include <Windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <exception>
#include <thread>

namespace
{
	using namespace vehicle_model;

	// The model is divided into columns of this width.
	constexpr float cell = 0.05f;
	constexpr float unknown_floor = -100;
	constexpr float unknown_ceiling = 100;

	// The free space of each column at the height of the driver's head.
	struct columns
	{
		int width = 0;
		int depth = 0;
		float left = 0;
		float front = 0;
		std::vector<float> floors;
		std::vector<float> ceilings;
	};

	std::thread worker;
	std::atomic<interior::status> state{interior::status::none};
	// Only changed while the thread is not running.
	interior::definitions measured_parts;
	interior::room measured_room;

	// Everything below the head of the driver is a floor, everything above it a ceiling.
	void add_triangle(columns &target, const point (&corners)[3])
	{
		const point &a = corners[0];
		const point &b = corners[1];
		const point &c = corners[2];
		const float area = (b.z - c.z) * (a.x - c.x) + (c.x - b.x) * (a.z - c.z);
		// Vertical, or not a number.
		if (!(std::abs(area) > 1e-9f))
		{
			return;
		}
		const auto first = [](const float value, const float start, const int count)
		{
			return static_cast<int>((std::min)((std::max)(std::ceil((value - start) / cell - 0.5f), 0.0f), static_cast<float>(count)));
		};
		const int x_begin = first((std::min)({a.x, b.x, c.x}), target.left, target.width);
		const int x_end = first((std::max)({a.x, b.x, c.x}), target.left, target.width);
		const int z_begin = first((std::min)({a.z, b.z, c.z}), target.front, target.depth);
		const int z_end = first((std::max)({a.z, b.z, c.z}), target.front, target.depth);
		for (int row = z_begin; row < z_end; ++row)
		{
			const float z = target.front + (row + 0.5f) * cell;
			for (int column = x_begin; column < x_end; ++column)
			{
				const float x = target.left + (column + 0.5f) * cell;
				const float part_a = ((b.z - c.z) * (x - c.x) + (c.x - b.x) * (z - c.z)) / area;
				const float part_b = ((c.z - a.z) * (x - c.x) + (a.x - c.x) * (z - c.z)) / area;
				const float part_c = 1 - part_a - part_b;
				if (part_a < 0 || part_b < 0 || part_c < 0)
				{
					continue;
				}
				const float y = part_a * a.y + part_b * b.y + part_c * c.y;
				const std::size_t index = static_cast<std::size_t>(row) * target.width + column;
				if (y <= 0)
				{
					target.floors[index] = (std::max)(target.floors[index], y);
				}
				else
				{
					target.ceilings[index] = (std::min)(target.ceilings[index], y);
				}
			}
		}
	}

	// The size of the columns is the one of the interior.
	bool create_columns(const std::vector<std::uint8_t> &model, columns &result)
	{
		constexpr float largest_size = 30;
		point smallest;
		point largest;
		if (!read_corners(model, smallest, largest))
		{
			return false;
		}
		const float width = largest.x - smallest.x;
		const float depth = largest.z - smallest.z;
		if (!(width > 0 && width < largest_size && depth > 0 && depth < largest_size) || !std::isfinite(smallest.x)
			|| !std::isfinite(smallest.z))
		{
			return false;
		}
		result.width = static_cast<int>(width / cell) + 1;
		result.depth = static_cast<int>(depth / cell) + 1;
		result.left = smallest.x;
		result.front = smallest.z;
		const std::size_t count = static_cast<std::size_t>(result.width) * result.depth;
		result.floors.assign(count, unknown_floor);
		result.ceilings.assign(count, unknown_ceiling);
		return true;
	}

	bool add_model(const std::vector<std::uint8_t> &model, const std::vector<std::uint8_t> &description, const std::string &variant,
		const locator &place, columns &result)
	{
		return visit_triangles(model, description, variant, [&place, &result](point (&corners)[3])
		{
			for (point &corner : corners)
			{
				corner = transform(place, corner);
			}
			add_triangle(result, corners);
			return true;
		});
	}

	bool find_room(const columns &space, interior::room &result);

	bool measure(const interior::definitions &parts, interior::room &result)
	{
		archives source;
		std::vector<std::uint8_t> definition;
		std::vector<std::uint8_t> interior_model;
		std::vector<std::uint8_t> model;
		std::vector<std::uint8_t> description;
		columns space;
		if (parts.empty() || !source.read_file(parts[0], definition)
			|| !source.read_model(find_attribute(definition, "model"), interior_model, description) || !create_columns(interior_model, space)
			|| !add_model(interior_model, description, find_attribute(definition, "variant"), locator(), space))
		{
			return false;
		}
		// The moving parts, in many trucks also the seat of the driver.
		if (source.read_model(find_attribute(definition, "animated_model"), model, description)
			&& !add_model(model, description, find_attribute(definition, "variant"), locator(), space))
		{
			return false;
		}
		for (std::size_t index = 1; index < parts.size(); ++index)
		{
			locator place;
			// Without the seats, the player would stand in the middle of them.
			if (find_locator(interior_model, slot_of(parts[index]), place)
				&& (!source.read_file(parts[index], definition)
					|| !source.read_model(find_attribute(definition, "interior_model"), model, description)
					|| !add_model(model, description, find_attribute(definition, "variant"), place, space)))
			{
				return false;
			}
		}
		return find_room(space, result);
	}

	void work()
	{
		SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
		bool success = false;
		try
		{
			success = measure(measured_parts, measured_room);
		}
		catch (const std::exception &)
		{
			// Not enough memory.
			success = false;
		}
		state = success ? interior::status::ready : interior::status::unavailable;
	}

	bool find_room(const columns &space, interior::room &result)
	{
		// The floor may have small steps, and the player can stoop a little.
		constexpr float lowest_floor = -1.8f;
		constexpr float highest_floor = -0.3f;
		constexpr float floor_step = 0.05f;
		constexpr float floor_above = 0.05f;
		constexpr float floor_below = 0.1f;
		constexpr float smallest_height = 1.45f;
		constexpr float smallest_width = 0.3f;
		constexpr float smallest_length = 0.45f;
		// A place far away from the driver cannot be reached, for example the toilet of a bus.
		constexpr float largest_distance = 3.5f;
		// The place of the driver with the steering wheel and the pedals, which is not free even if the seat is not part of the models.
		constexpr float driver_side = 0.35f;
		constexpr float driver_front = -0.8f;
		constexpr float driver_back = 0.6f;
		// The largest level area. Each row is the bottom of all rectangles that end there.
		float best = 0;
		std::vector<int> heights(space.width);
		const int levels = static_cast<int>(std::lround((highest_floor - lowest_floor) / floor_step));
		for (int level = 0; level < levels; ++level)
		{
			const float floor = lowest_floor + level * floor_step;
			std::fill(heights.begin(), heights.end(), 0);
			for (int row = 0; row < space.depth; ++row)
			{
				const float z = space.front + (row + 0.5f) * cell;
				const bool beside_driver = z > driver_front && z < driver_back;
				for (int column = 0; column < space.width; ++column)
				{
					const float x = space.left + (column + 0.5f) * cell;
					const std::size_t index = static_cast<std::size_t>(row) * space.width + column;
					const float bottom = space.floors[index];
					const float top = space.ceilings[index];
					const bool free = bottom > floor - floor_below && bottom < floor + floor_above && top < unknown_ceiling
						&& top - bottom > smallest_height && !(beside_driver && std::abs(x) < driver_side);
					heights[column] = free ? heights[column] + 1 : 0;
				}
				for (int right = 0; right < space.width; ++right)
				{
					int height = heights[right];
					for (int left = right; left >= 0 && heights[left] > 0; --left)
					{
						height = (std::min)(height, heights[left]);
						const float width = (right - left + 1) * cell;
						const float length = height * cell;
						if (width * length <= best || (std::min)(width, length) < smallest_width - cell / 2
							|| (std::max)(width, length) < smallest_length - cell / 2)
						{
							continue;
						}
						interior::room candidate;
						candidate.left = space.left + left * cell;
						candidate.right = candidate.left + width;
						candidate.front = space.front + (row - height + 1) * cell;
						candidate.back = candidate.front + length;
						candidate.floor = floor;
						const float side = (std::max)({candidate.left, -candidate.right, 0.0f});
						const float way = (std::max)({candidate.front, -candidate.back, 0.0f});
						if (std::hypot(side, way) > largest_distance)
						{
							continue;
						}
						best = width * length;
						result = candidate;
					}
				}
			}
		}
		if (best <= 0)
		{
			return false;
		}
		result.ceiling = unknown_ceiling;
		const int first_column = static_cast<int>(std::lround((result.left - space.left) / cell));
		const int last_column = static_cast<int>(std::lround((result.right - space.left) / cell));
		const int first_row = static_cast<int>(std::lround((result.front - space.front) / cell));
		const int last_row = static_cast<int>(std::lround((result.back - space.front) / cell));
		for (int row = first_row; row < last_row; ++row)
		{
			for (int column = first_column; column < last_column; ++column)
			{
				result.ceiling = (std::min)(result.ceiling, space.ceilings[static_cast<std::size_t>(row) * space.width + column]);
			}
		}
		return true;
	}
}

namespace interior
{
	bool is_seat(const std::string &definition)
	{
		// The slots for toys contain things that lie on a seat.
		const std::string slot = slot_of(definition);
		return slot.find("seat") != std::string::npos && slot.compare(0, 3, "toy") != 0;
	}

	bool is_interior(const std::string &definition)
	{
		return slot_of(definition) == "interior";
	}

	void request(const definitions &parts)
	{
		if (state == status::loading || (state != status::none && parts == measured_parts))
		{
			return;
		}
		if (worker.joinable())
		{
			worker.join();
		}
		measured_parts = parts;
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

	status current_status(const definitions &parts)
	{
		return parts == measured_parts ? state.load() : status::none;
	}

	bool is_unavailable()
	{
		return state == status::unavailable;
	}

	const room &current_room()
	{
		return measured_room;
	}

	void shutdown()
	{
		if (worker.joinable())
		{
			worker.join();
		}
		state = status::none;
		measured_parts.clear();
	}
}
