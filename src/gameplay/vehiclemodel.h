#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

// Reads the visible models of a vehicle (*.pmg and *.pmd, version 0x15 and 4) and their definitions (*.sii) from the archives of the game.
namespace vehicle_model
{
	using bytes = std::vector<std::uint8_t>;

	struct point
	{
		float x = 0, y = 0, z = 0;
	};

	// Where an accessory is attached to the interior.
	struct locator
	{
		std::uint64_t name = 0;
		point position;
		float scale = 1;
		// The rotation as a quaternion.
		float rotation_w = 1, rotation_x = 0, rotation_y = 0, rotation_z = 0;
	};

	// The smallest and the largest corner of a model.
	bool read_corners(const bytes &model, point &smallest, point &largest);
	point transform(const locator &place, const point &value);
	bool find_locator(const bytes &model, const std::string &name, locator &result);

	// Returns false to stop.
	using triangle_function = std::function<bool(point (&corners)[3])>;
	// All triangles that the game shows in this variant. Returns false if the model is damaged or not known, or if it was stopped.
	bool visit_triangles(const bytes &model, const bytes &description, const std::string &variant, const triangle_function &visit);

	// Opens the archives one after the other, as far as they are needed. Must be used by one thread only.
	class archives
	{
	public:
		archives();
		~archives();
		archives(const archives &) = delete;
		archives &operator=(const archives &) = delete;

		// The names of the game have a slash at the beginning, the ones in the archives do not. Opening all archives takes a moment, it
		// stops when the last value becomes true.
		bool read_file(const std::string &name, bytes &result, const std::atomic<bool> *cancelled = nullptr);
		// The geometry (*.pmg) is next to the description of the model (*.pmd).
		bool read_model(const std::string &name, bytes &result, bytes &description, const std::atomic<bool> *cancelled = nullptr);

	private:
		struct content;
		std::unique_ptr<content> data;
	};

	// Returns the text of an attribute in a definition, such as model: "/vehicle/interior.pmd" or variant: exclusive.
	std::string find_attribute(const bytes &definition, const std::string &name);
	// The name of the folder of a definition, such as p_seats, is also the one of the place in the interior.
	std::string slot_of(const std::string &definition);
}
