#include "gameplay/vehiclemodel.h"

#include "widget/archive.h"

#include <Windows.h>

#include <cstring>

namespace
{
	using vehicle_model::bytes;

	class reader
	{
	public:
		explicit reader(const bytes &source) : data(source)
		{
		}

		template <typename value_type>
		bool read(const std::size_t offset, value_type &result) const
		{
			if (offset > data.size() || data.size() - offset < sizeof(value_type))
			{
				return false;
			}
			std::memcpy(&result, &data[offset], sizeof(value_type));
			return true;
		}

	private:
		const bytes &data;
	};

	bool is_model(const reader &source)
	{
		constexpr std::uint32_t signature = 0x506D6715;
		std::uint32_t version = 0;
		return source.read(0, version) && version == signature;
	}

	// The game stores short names as a number with the base 38.
	std::uint64_t encode_name(const std::string &name)
	{
		static constexpr char characters[] = "0123456789abcdefghijklmnopqrstuvwxyz_";
		std::uint64_t result = 0;
		for (auto character = name.rbegin(); character != name.rend(); ++character)
		{
			const char *const found = std::strchr(characters, *character);
			result = result * 38 + (found ? found - characters + 1 : 0);
		}
		return result;
	}

	// A model contains the parts of all variants of a vehicle, for example with a low and a high roof. Returns the pieces of the
	// parts that the game does not show in this variant. Without a known variant, all of them are shown.
	std::vector<bool> find_hidden_pieces(const bytes &model, const bytes &description,
		const std::string &variant, const std::uint32_t piece_count)
	{
		constexpr std::uint32_t description_version = 4;
		constexpr std::uint32_t part_size = 24;
		constexpr std::uint32_t attribute_size = 16;
		std::vector<bool> result;
		const reader geometry(model);
		const reader source(description);
		std::uint32_t version = 0;
		std::uint32_t variant_count = 0;
		std::uint32_t part_count = 0;
		std::uint32_t values_size = 0;
		std::uint32_t variants = 0;
		std::uint32_t ranges = 0;
		std::uint32_t values = 0;
		std::uint32_t attributes = 0;
		std::uint32_t model_part_count = 0;
		std::uint32_t parts = 0;
		if (!source.read(0, version) || version != description_version || !source.read(0x10, variant_count)
			|| !source.read(0x14, part_count) || !source.read(0x1C, values_size) || !source.read(0x28, variants)
			|| !source.read(0x2C, ranges) || !source.read(0x30, values) || !source.read(0x34, attributes)
			|| !geometry.read(8, model_part_count) || !geometry.read(0x4C, parts) || model_part_count != part_count)
		{
			return result;
		}
		const std::uint64_t wanted = encode_name(variant);
		const std::uint64_t visible = encode_name("visible");
		std::uint32_t selected = 0;
		std::uint64_t name = 0;
		while (selected < variant_count && source.read(variants + static_cast<std::size_t>(selected) * 8, name) && name != wanted)
		{
			++selected;
		}
		if (selected >= variant_count || name != wanted)
		{
			return result;
		}
		result.assign(piece_count, false);
		for (std::uint32_t part = 0; part < part_count; ++part)
		{
			std::uint32_t range[2]{};
			std::uint32_t pieces[2]{};
			if (!source.read(ranges + static_cast<std::size_t>(part) * 8, range)
				|| !geometry.read(parts + static_cast<std::size_t>(part) * part_size + 8, pieces))
			{
				return std::vector<bool>();
			}
			for (std::uint32_t index = range[0]; index < range[1]; ++index)
			{
				const std::size_t start = attributes + static_cast<std::size_t>(index) * attribute_size;
				std::uint32_t offset = 0;
				std::uint32_t shown = 1;
				if (!source.read(start, name) || !source.read(start + 12, offset)
					|| !source.read(values + static_cast<std::size_t>(selected) * values_size + offset, shown))
				{
					return std::vector<bool>();
				}
				if (name != visible || shown != 0)
				{
					continue;
				}
				for (std::uint32_t piece = 0; piece < pieces[0] && pieces[1] < piece_count && piece < piece_count - pieces[1]; ++piece)
				{
					result[pieces[1] + piece] = true;
				}
			}
		}
		return result;
	}

	// The archives that can contain a vehicle. The first ones contain most of them.
	std::vector<std::wstring> list_archives(const std::wstring &folder)
	{
		std::vector<std::wstring> names{L"def.scs", L"base_vehicle.scs"};
		WIN32_FIND_DATAW item{};
		const HANDLE search = FindFirstFileW((folder + L"dlc_*.scs").c_str(), &item);
		if (search != INVALID_HANDLE_VALUE)
		{
			do
			{
				names.push_back(item.cFileName);
			}
			while (FindNextFileW(search, &item));
			FindClose(search);
		}
		return names;
	}
}

namespace vehicle_model
{
	bool read_corners(const bytes &model, point &smallest, point &largest)
	{
		const reader source(model);
		return is_model(source) && source.read(0x30, smallest) && source.read(0x3C, largest);
	}

	point transform(const locator &place, const point &value)
	{
		const float x = value.x * place.scale;
		const float y = value.y * place.scale;
		const float z = value.z * place.scale;
		const float turn_x = 2 * (place.rotation_y * z - place.rotation_z * y);
		const float turn_y = 2 * (place.rotation_z * x - place.rotation_x * z);
		const float turn_z = 2 * (place.rotation_x * y - place.rotation_y * x);
		point result;
		result.x = place.position.x + x + place.rotation_w * turn_x + place.rotation_y * turn_z - place.rotation_z * turn_y;
		result.y = place.position.y + y + place.rotation_w * turn_y + place.rotation_z * turn_x - place.rotation_x * turn_z;
		result.z = place.position.z + z + place.rotation_w * turn_z + place.rotation_x * turn_y - place.rotation_y * turn_x;
		return result;
	}

	bool find_locator(const bytes &model, const std::string &name, locator &result)
	{
		constexpr std::uint32_t locator_size = 44;
		const reader source(model);
		std::uint32_t count = 0;
		std::uint32_t locators = 0;
		if (!is_model(source) || !source.read(0x14, count) || !source.read(0x50, locators))
		{
			return false;
		}
		const std::uint64_t wanted = encode_name(name);
		for (std::uint32_t index = 0; index < count; ++index)
		{
			// The numbers follow the name without a gap.
			const std::size_t start = locators + static_cast<std::size_t>(index) * locator_size;
			float values[8]{};
			if (!source.read(start, result.name) || !source.read(start + 8, values))
			{
				return false;
			}
			if (result.name == wanted)
			{
				result.position = {values[0], values[1], values[2]};
				result.scale = values[3];
				result.rotation_w = values[4];
				result.rotation_x = values[5];
				result.rotation_y = values[6];
				result.rotation_z = values[7];
				return true;
			}
		}
		return false;
	}

	bool visit_triangles(const bytes &model, const bytes &description, const std::string &variant, const triangle_function &visit)
	{
		constexpr std::uint32_t piece_size = 100;
		const reader source(model);
		std::uint32_t piece_count = 0;
		std::uint32_t pieces = 0;
		if (!is_model(source) || !source.read(4, piece_count) || !source.read(0x54, pieces))
		{
			return false;
		}
		// A damaged file could have any number.
		if (piece_count > model.size() / piece_size)
		{
			return false;
		}
		const std::vector<bool> hidden = find_hidden_pieces(model, description, variant, piece_count);
		for (std::uint32_t piece = 0; piece < piece_count; ++piece)
		{
			if (!hidden.empty() && hidden[piece])
			{
				continue;
			}
			const std::size_t start = pieces + static_cast<std::size_t>(piece) * piece_size;
			std::uint32_t index_count = 0;
			std::uint32_t vertex_count = 0;
			std::uint32_t vertex_size = 0;
			std::uint32_t vertices = 0;
			std::uint32_t indices = 0;
			if (!source.read(start, index_count) || !source.read(start + 4, vertex_count) || !source.read(start + 60, vertex_size)
				|| !source.read(start + 64, vertices) || !source.read(start + 96, indices))
			{
				return false;
			}
			for (std::uint32_t index = 0; index + 2 < index_count; index += 3)
			{
				std::uint16_t triangle[3]{};
				point corners[3];
				if (!source.read(indices + static_cast<std::size_t>(index) * 2, triangle))
				{
					return false;
				}
				for (int corner = 0; corner < 3; ++corner)
				{
					if (triangle[corner] >= vertex_count
						|| !source.read(vertices + static_cast<std::size_t>(triangle[corner]) * vertex_size, corners[corner]))
					{
						return false;
					}
				}
				if (!visit(corners))
				{
					return false;
				}
			}
		}
		return true;
	}

	struct archives::content
	{
		std::wstring folder;
		std::vector<std::wstring> names;
		std::vector<std::unique_ptr<game_archive::archive>> opened;
	};

	archives::archives() : data(std::make_unique<content>())
	{
		data->folder = game_archive::game_folder();
		data->names = list_archives(data->folder);
	}

	archives::~archives() = default;

	bool archives::read_file(const std::string &name, bytes &result, const std::atomic<bool> *const cancelled)
	{
		if (name.size() < 2 || name[0] != '/')
		{
			return false;
		}
		for (std::size_t index = 0; index < data->names.size(); ++index)
		{
			if (cancelled && *cancelled)
			{
				return false;
			}
			if (index == data->opened.size())
			{
				data->opened.push_back(std::make_unique<game_archive::archive>());
				data->opened.back()->open(data->folder + data->names[index]);
			}
			if (data->opened[index]->read_file(name.substr(1), result))
			{
				return true;
			}
		}
		return false;
	}

	bool archives::read_model(const std::string &name, bytes &result, bytes &description, const std::atomic<bool> *const cancelled)
	{
		return !name.empty() && read_file(name, description, cancelled)
			&& read_file(name.substr(0, name.size() - 1) + "g", result, cancelled);
	}

	std::string find_attribute(const bytes &definition, const std::string &name)
	{
		const std::string text(definition.begin(), definition.end());
		for (std::size_t position = text.find(name); position != std::string::npos; position = text.find(name, position + 1))
		{
			const std::size_t end = text.find_first_not_of(" \t", position + name.size());
			if (position == 0 || !std::strchr(" \t\r\n{", text[position - 1]) || end == std::string::npos || text[end] != ':')
			{
				continue;
			}
			const std::size_t first = text.find_first_not_of(" \t", end + 1);
			if (first == std::string::npos)
			{
				return std::string();
			}
			const bool quoted = text[first] == '"';
			const std::size_t start = quoted ? first + 1 : first;
			const std::size_t last = text.find_first_of(quoted ? "\"" : " \t\r\n}", start);
			return last == std::string::npos ? std::string() : text.substr(start, last - start);
		}
		return std::string();
	}

	std::string slot_of(const std::string &definition)
	{
		const std::size_t end = definition.rfind('/');
		const std::size_t start = end == std::string::npos || end == 0 ? std::string::npos : definition.rfind('/', end - 1);
		return start == std::string::npos ? std::string() : definition.substr(start + 1, end - start - 1);
	}
}
