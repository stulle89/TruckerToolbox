#include "widget/painter.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace
{
	using namespace widget;
	using game_archive::archive;
	using game_archive::bytes;
	using game_archive::picture;

	// From the units of the font to the ones of the user interface.
	constexpr float default_font_scale = 0.83f;
	// The pictures of the symbols have an empty edge with this width.
	constexpr float symbol_reach = 2;

	enum class symbol_kind
	{
		// One distance per pixel, drawn in any color.
		shape,
		// Two distances per pixel, for the white and the red part.
		sign,
		// A white picture that is drawn in any color.
		mask,
		// The bars of the selected distance, the other ones and the vehicle.
		distance
	};

	struct symbol_source
	{
		// The archive base.scs, or base_share.scs.
		bool shared;
		symbol_kind kind;
		// Null if the plugin creates the picture itself.
		const char *name;
	};

	// Indexed by symbol.
	constexpr symbol_source symbol_sources[] = {
		{false, symbol_kind::shape, "adviser/calendar"},
		{false, symbol_kind::shape, nullptr},
		{false, symbol_kind::shape, "adviser/fatigue"},
		{true, symbol_kind::shape, "time_skip_icons/mandatory_break_s"},
		{false, symbol_kind::shape, "adviser/cruise_control"},
		{false, symbol_kind::shape, "adviser/adaptive_cruise_control"},
		{false, symbol_kind::distance, "adviser/adaptive_cruise_control_close"},
		{false, symbol_kind::distance, "adviser/adaptive_cruise_control_normal"},
		{false, symbol_kind::distance, "adviser/adaptive_cruise_control_far"},
		{false, symbol_kind::shape, "adviser/lane_assist"},
		{false, symbol_kind::shape, "adviser/engine"},
		{false, symbol_kind::shape, "adviser/g_force"},
		{false, symbol_kind::shape, "adviser/g_force_pointer"},
		{false, symbol_kind::mask, "adviser/gear"},
		{false, symbol_kind::sign, "adviser/limit_sign"},
		{false, symbol_kind::shape, "adviser/fuel_warning"},
		{false, symbol_kind::shape, "adviser/energy_warning"},
		{false, symbol_kind::mask, "adviser/fuel_gauge"},
		{false, symbol_kind::shape, "adviser/left"},
		{false, symbol_kind::shape, "adviser/right"},
		{false, symbol_kind::shape, "adviser/lights"},
		{false, symbol_kind::shape, "adviser/low_beam"},
		{false, symbol_kind::shape, "adviser/high_beam"},
		{false, symbol_kind::shape, "adviser/beacon"},
		{false, symbol_kind::shape, "adviser/hazard"},
		{false, symbol_kind::shape, "adviser/parking_brake"},
		{false, symbol_kind::shape, "adviser/engine_brake"},
		{false, symbol_kind::shape, "adviser/retarders"},
		{false, symbol_kind::shape, "adviser/lock_differential"},
		{false, symbol_kind::shape, "adviser/air_pressure"},
		{false, symbol_kind::shape, "adviser/wipers"},
		{false, symbol_kind::shape, "adviser/destination"},
		{false, symbol_kind::shape, "adviser/bus_stop"},
		{false, symbol_kind::shape, "adviser/checkpoint"},
		{false, symbol_kind::shape, "adviser/stopwatch"},
		{false, symbol_kind::shape, "adviser/cargo_damage"},
		{false, symbol_kind::shape, "bus/passengers"},
		{false, symbol_kind::shape, "adviser/profit"},
		{false, symbol_kind::shape, "adviser/satisfaction"},
		{false, symbol_kind::shape, "adviser/truck_damage"},
		{false, symbol_kind::shape, "adviser/bus_damage"},
		{false, symbol_kind::shape, "adviser/car_damage"},
		{false, symbol_kind::shape, "adviser/trailer_damage"},
		{false, symbol_kind::shape, "adviser/bank"}};
	static_assert(sizeof(symbol_sources) / sizeof(symbol_sources[0]) == symbol_count);

	// --- Loading ------------------------------------------------------------

	// Only the pages with the letters of Europe. The others are very large and contain Asian ones.
	bool is_page_used(const int page)
	{
		return page == 0 || page == 6;
	}

	// A clock like icon/clock of the game, which only has 16 x 16 pixels without distances and is therefore blurred. This one
	// has the format and the line width of the other symbols.
	picture create_clock()
	{
		constexpr int size = 36;
		constexpr float center = size / 2.0f;
		constexpr float half_line = 1.7f;
		constexpr float ring_radius = center - symbol_reach - half_line;
		constexpr float minute_hand = 9.5f;
		constexpr float hour_hand = 7;
		picture result;
		result.width = size;
		result.height = size;
		result.channels = 1;
		for (int row = 0; row < size; ++row)
		{
			for (int column = 0; column < size; ++column)
			{
				const float x = column + 0.5f - center;
				const float y = row + 0.5f - center;
				// It is three o'clock. The hands are lines from the center with round ends.
				const float ring = std::abs(std::hypot(x, y) - ring_radius);
				const float minute = std::hypot(x, y - (std::min)((std::max)(y, -minute_hand), 0.0f));
				const float hour = std::hypot(x - (std::min)((std::max)(x, 0.0f), hour_hand), y);
				const float inside = half_line - (std::min)({ring, minute, hour});
				const float part = (std::min)((std::max)(inside / (2 * symbol_reach) + 0.5f, 0.0f), 1.0f);
				result.pixels.push_back(static_cast<std::uint8_t>(part * 255 + 0.5f));
			}
		}
		return result;
	}

	bool load_font(archive &source, const std::string &name, font &result)
	{
		bytes content;
		if (!source.read_file("font/" + name + ".font", content))
		{
			return false;
		}
		std::istringstream lines(std::string(content.begin(), content.end()));
		int page = 0;
		for (std::string line; std::getline(lines, line);)
		{
			if (line.compare(0, 6, "image:") == 0)
			{
				font_page item;
				if (sscanf_s(line.c_str(), "image:%*[^,], %*d, %*d, %f, %*f, %f", &item.scale, &item.reach) != 2)
				{
					return false;
				}
				if (is_page_used(page))
				{
					if (!source.read_picture("font/" + name + "_" + std::to_string(page) + ".tobj", item.picture)
						|| item.picture.channels != 4)
					{
						return false;
					}
					result.pages.emplace(page, std::move(item));
				}
				++page;
				continue;
			}
			glyph item;
			unsigned int character = 0;
			if (!line.empty() && line[0] == 'x' && sscanf_s(line.c_str(), "x%x, %f, %f, %f, %f, %f, %f, %f, %d", &character,
					&item.x, &item.y, &item.width, &item.height, &item.left, &item.top, &item.advance, &item.page) == 9
				&& character <= 0xFFFF && result.pages.count(item.page) != 0)
			{
				result.glyphs.emplace(static_cast<wchar_t>(character), item);
			}
		}
		// The position of the text depends on this letter.
		return result.glyphs.count(L'I') != 0;
	}

	std::wstring to_wide(const std::string &text)
	{
		const int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
		std::wstring result(static_cast<std::size_t>(size), L'\0');
		if (size > 0)
		{
			MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), &result[0], size);
		}
		return result;
	}

	// The entries of each currency follow each other. Without them, amounts are shown in euros.
	std::vector<currency> load_currencies(const std::wstring &folder)
	{
		std::vector<currency> result;
		archive definitions;
		bytes content;
		if (!definitions.open(folder + L"def.scs") || !definitions.read_file("def/economy_data.sii", content))
		{
			return result;
		}
		std::istringstream lines(std::string(content.begin(), content.end()));
		for (std::string line; std::getline(lines, line);)
		{
			const std::size_t start = line.find_first_not_of(" \t");
			const std::size_t colon = line.find("[]:");
			if (start == std::string::npos || colon == std::string::npos || line.compare(start, 9, "currency_") != 0)
			{
				continue;
			}
			const std::string name = line.substr(start + 9, colon - start - 9);
			const std::size_t first = line.find('"', colon);
			const std::size_t last = line.rfind('"');
			const std::wstring text = first != std::string::npos && last > first
				? to_wide(line.substr(first + 1, last - first - 1)) : std::wstring();
			if (name == "code")
			{
				result.emplace_back();
				result.back().code = text;
			}
			else if (!result.empty() && name == "ratio")
			{
				const double ratio = std::atof(line.c_str() + colon + 3);
				result.back().ratio = ratio > 0 ? ratio : 1;
			}
			else if (!result.empty() && (name == "sign1" || name == "sign2"))
			{
				result.back().prefix += text;
			}
			else if (!result.empty() && name == "sign3")
			{
				result.back().suffix = text;
			}
		}
		return result;
	}

	// --- Drawing ------------------------------------------------------------

	int to_channel(const color value, const int shift)
	{
		return static_cast<int>(value >> shift & 0xFF);
	}

	// Draws over the pixel. The opacity is between 0 and 1.
	void blend(std::uint32_t &pixel, const color value, const float opacity)
	{
		const float rest = 1 - opacity;
		const auto channel = [&](const int shift, const int added)
		{
			const float result = added * opacity + (pixel >> shift & 0xFF) * rest;
			return static_cast<std::uint32_t>(result + 0.5f) << shift;
		};
		pixel = channel(24, 255) | channel(16, to_channel(value, 16)) | channel(8, to_channel(value, 8))
			| channel(0, to_channel(value, 0));
	}

	color darkened(const color value, const float brightness)
	{
		const auto channel = [&](const int shift)
		{
			return static_cast<color>(to_channel(value, shift) * brightness + 0.5f) << shift;
		};
		return channel(16) | channel(8) | channel(0);
	}

	float limited(const float value, const float lowest, const float highest)
	{
		return value < lowest ? lowest : value > highest ? highest : value;
	}

	// The value between the pixels around the position, whose centers are at .5.
	float sample(const picture &source, const float x, const float y, const int channel)
	{
		const float left = limited(x - 0.5f, 0, static_cast<float>(source.width - 1));
		const float top = limited(y - 0.5f, 0, static_cast<float>(source.height - 1));
		const int column = static_cast<int>(left);
		const int row = static_cast<int>(top);
		const int next_column = (std::min)(column + 1, source.width - 1);
		const int next_row = (std::min)(row + 1, source.height - 1);
		const auto value = [&](const int pixel_x, const int pixel_y)
		{
			return static_cast<float>(
				source.pixels[(static_cast<std::size_t>(pixel_y) * source.width + pixel_x) * source.channels + channel]);
		};
		const float part = left - column;
		const float upper = value(column, row) * (1 - part) + value(next_column, row) * part;
		const float lower = value(column, next_row) * (1 - part) + value(next_column, next_row) * part;
		return upper + (lower - upper) * (top - row);
	}

	// How much of the pixel is inside of the shape. The scale is the number of pixels on the screen for each one of
	// the picture.
	float coverage(const float value, const float reach, const float scale)
	{
		return limited((value / 255 - 0.5f) * 2 * reach * scale + 0.5f, 0, 1);
	}

	// Calls the function for every pixel in the area.
	template <typename function_type>
	void for_each_pixel(const canvas &target, const area &bounds, const function_type &function)
	{
		const int left = (std::max)(0, static_cast<int>(std::floor(bounds.x)));
		const int top = (std::max)(0, static_cast<int>(std::floor(bounds.y)));
		const int right = (std::min)(target.width, static_cast<int>(std::ceil(bounds.x + bounds.width)));
		const int bottom = (std::min)(target.height, static_cast<int>(std::ceil(bounds.y + bounds.height)));
		for (int y = top; y < bottom; ++y)
		{
			for (int x = left; x < right; ++x)
			{
				function(target.pixels[static_cast<std::size_t>(y) * target.width + x], x + 0.5f, y + 0.5f);
			}
		}
	}

	void draw_glyph(const canvas &target, const font_page &page, const glyph &item, const area &bounds, const float scale,
		const color text_color)
	{
		for_each_pixel(target, bounds, [&](std::uint32_t &pixel, const float x, const float y)
		{
			const float column = item.x + (x - bounds.x) / scale;
			const float row = item.y + (y - bounds.y) / scale;
			if (column < item.x || column > item.x + item.width || row < item.y || row > item.y + item.height)
			{
				return;
			}
			const float first = sample(page.picture, column, row, 0);
			const float second = sample(page.picture, column, row, 1);
			const float third = sample(page.picture, column, row, 2);
			// The corners stay sharp, because each side of them belongs to other channels.
			const float middle = (std::max)((std::min)(first, second), (std::min)((std::max)(first, second), third));
			const float opacity = coverage(middle, page.reach, scale);
			if (opacity > 0)
			{
				blend(pixel, darkened(text_color, target.brightness), opacity);
			}
		});
	}

	// The distance from the edge of the rounded rectangle, negative inside of it.
	float edge_distance(const area &bounds, const float radius, const float x, const float y)
	{
		const float half_width = bounds.width / 2;
		const float half_height = bounds.height / 2;
		const float side = std::abs(x - bounds.x - half_width) - half_width + radius;
		const float height = std::abs(y - bounds.y - half_height) - half_height + radius;
		const float outside_x = (std::max)(side, 0.0f);
		const float outside_y = (std::max)(height, 0.0f);
		return std::sqrt(outside_x * outside_x + outside_y * outside_y) + (std::min)((std::max)(side, height), 0.0f) - radius;
	}
}

namespace widget
{
	bool load_assets(const std::wstring &folder, assets &result)
	{
		archive base;
		archive shared;
		if (!base.open(folder + L"base.scs") || !shared.open(folder + L"base_share.scs")
			|| !load_font(base, "normal", result.normal) || !load_font(base, "normal_bold", result.bold))
		{
			return false;
		}
		for (int index = 0; index < symbol_count; ++index)
		{
			const symbol_source &source = symbol_sources[index];
			picture &target = result.symbols[index];
			if (!source.name)
			{
				target = create_clock();
				continue;
			}
			// The games do not have the same symbols. A missing one is not shown, but its text is.
			const int channels = source.kind == symbol_kind::shape ? 1 : 4;
			if (!(source.shared ? shared : base).read_picture(std::string("material/ui/") + source.name + ".tobj", target)
				|| (target.channels != channels && !(source.kind == symbol_kind::sign && target.channels == 1)))
			{
				target = picture();
			}
		}
		result.currencies = load_currencies(folder);
		return true;
	}

	float text_width(const assets &source, const std::wstring &text, const bool bold)
	{
		const font &used = bold ? source.bold : source.normal;
		float width = 0;
		for (const wchar_t character : text)
		{
			const auto item = used.glyphs.find(character);
			if (item != used.glyphs.end())
			{
				width += item->second.advance * used.pages.at(item->second.page).scale * default_font_scale;
			}
		}
		return width;
	}

	void draw_text(const canvas &target, const assets &source, const std::wstring &text, float x, const float center_y,
		const float size, const color text_color, const bool bold)
	{
		const font &used = bold ? source.bold : source.normal;
		const glyph &capital = used.glyphs.at(L'I');
		const float top = center_y
			- (capital.top + capital.height / 2) * used.pages.at(capital.page).scale * default_font_scale * size;
		for (const wchar_t character : text)
		{
			const auto item = used.glyphs.find(character);
			if (item == used.glyphs.end())
			{
				continue;
			}
			const glyph &shown = item->second;
			const font_page &page = used.pages.at(shown.page);
			const float scale = page.scale * default_font_scale * size;
			draw_glyph(target, page, shown,
				{x + shown.left * scale, top + shown.top * scale, shown.width * scale, shown.height * scale}, scale, text_color);
			x += shown.advance * scale;
		}
	}

	void draw_symbol_part(const canvas &target, const assets &source, const symbol shown, const area &bounds, const float part,
		const color symbol_color, const float opacity)
	{
		const picture &image = source.symbols[static_cast<int>(shown)];
		if (image.width <= 0 || image.height <= 0)
		{
			return;
		}
		const symbol_kind kind = symbol_sources[static_cast<int>(shown)].kind;
		const float scale = bounds.width / image.width;
		const float edge = bounds.x + bounds.width * limited(part, 0, 1);
		for_each_pixel(target, bounds, [&](std::uint32_t &pixel, const float x, const float y)
		{
			const float column = (x - bounds.x) / bounds.width * image.width;
			const float row = (y - bounds.y) / bounds.height * image.height;
			if (x > edge || column < 0 || column > image.width || row < 0 || row > image.height)
			{
				return;
			}
			const auto draw = [&](const color value, const float covered)
			{
				if (covered > 0)
				{
					blend(pixel, darkened(value, target.brightness), covered * opacity);
				}
			};
			const auto channel = [&](const int index) { return sample(image, column, row, index); };
			switch (kind)
			{
			case symbol_kind::shape:
				draw(symbol_color, coverage(channel(0), symbol_reach, scale));
				break;
			case symbol_kind::sign:
				if (image.channels == 1)
				{
					// The rectangular sign of ATS with the color of its material.
					draw(0xD9D9D9, coverage(channel(0), symbol_reach, scale));
					break;
				}
				// The colors of its material.
				draw(0xEAEAEA, coverage(channel(2), symbol_reach, scale));
				draw(0xFF4E4E, coverage(channel(1), symbol_reach, scale));
				break;
			case symbol_kind::distance:
				// The last two colors are the ones of its material.
				draw(symbol_color, coverage(channel(2), symbol_reach, scale));
				draw(0x999999, coverage(channel(1), symbol_reach, scale));
				draw(0xB3B3B3, coverage(channel(0), symbol_reach, scale));
				break;
			case symbol_kind::mask:
				draw(symbol_color, channel(3) / 255);
				break;
			}
		});
	}

	void draw_symbol(const canvas &target, const assets &source, const symbol shown, const area &bounds,
		const color symbol_color, const float opacity)
	{
		draw_symbol_part(target, source, shown, bounds, 1, symbol_color, opacity);
	}

	void fill_rounded(const canvas &target, const area &bounds, const float radius, const color fill, const float opacity)
	{
		for_each_pixel(target, bounds, [&](std::uint32_t &pixel, const float x, const float y)
		{
			const float covered = limited(0.5f - edge_distance(bounds, radius, x, y), 0, 1);
			if (covered > 0)
			{
				blend(pixel, fill, covered * opacity);
			}
		});
	}

	void draw_frame(const canvas &target, const area &bounds, const float radius, const float width, const color line)
	{
		for_each_pixel(target, bounds, [&](std::uint32_t &pixel, const float x, const float y)
		{
			const float distance = edge_distance(bounds, radius, x, y);
			const float covered = limited(0.5f - distance, 0, 1) * limited(distance + width + 0.5f, 0, 1);
			if (covered > 0)
			{
				blend(pixel, line, covered);
			}
		});
	}
}
