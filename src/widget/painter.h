#pragma once

#include "widget/archive.h"

#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>

// The font and the symbols of the game, and how the widget draws with them.
namespace widget
{
	enum class symbol
	{
		calendar,
		clock,
		fatigue,
		mandatory_break,
		cruise_control,
		adaptive_cruise_control,
		distance_close,
		distance_normal,
		distance_far,
		lane_assistant,
		engine,
		g_force,
		g_force_pointer,
		gear,
		limit_sign,
		fuel,
		energy,
		gauge,
		left,
		right,
		parking_lights,
		low_beam,
		high_beam,
		beacon,
		hazard,
		parking_brake,
		engine_brake,
		retarder,
		differential_lock,
		air_pressure,
		wipers,
		destination,
		bus_stop,
		place,
		stopwatch,
		cargo,
		passengers,
		income,
		satisfaction,
		truck,
		bus,
		car,
		trailer,
		money
	};
	constexpr int symbol_count = static_cast<int>(symbol::money) + 1;

	// One kind of money of the game, for example a text such as 1.234 CHF.
	struct currency
	{
		// For example EUR.
		std::wstring code;
		double ratio = 1;
		std::wstring prefix;
		std::wstring suffix;
	};

	struct glyph
	{
		// The place in the picture, in its pixels.
		float x = 0;
		float y = 0;
		float width = 0;
		float height = 0;
		// From the position of the text to the upper left corner of the glyph.
		float left = 0;
		float top = 0;
		float advance = 0;
		int page = 0;
	};

	// The pictures contain the distance of each pixel from the edge of its glyph, so that they can be drawn in every size.
	struct font_page
	{
		game_archive::picture picture;
		float scale = 0;
		// The largest distance in the picture.
		float reach = 0;
	};

	struct font
	{
		std::unordered_map<wchar_t, glyph> glyphs;
		std::unordered_map<int, font_page> pages;
	};

	struct assets
	{
		font normal;
		font bold;
		std::array<game_archive::picture, symbol_count> symbols;
		std::vector<currency> currencies;
	};

	// Reads everything from the archives in the folder of the game. Takes a moment and can be called by any thread.
	bool load_assets(const std::wstring &folder, assets &result);

	// Red, green and blue as in 0xFAB003.
	using color = std::uint32_t;

	// The pixels are blue, green, red and alpha, multiplied by alpha.
	struct canvas
	{
		std::uint32_t *pixels = nullptr;
		int width = 0;
		int height = 0;
		// Of the texts and symbols, between 0 and 1.
		float brightness = 1;
	};

	// All sizes and positions are pixels.
	struct area
	{
		float x = 0;
		float y = 0;
		float width = 0;
		float height = 0;
	};

	// The width for a text size of 1 and a unit of 1 pixel.
	float text_width(const assets &source, const std::wstring &text, bool bold);
	// The capital letters are centered on the line. The size is the factor for a normal text of the game.
	void draw_text(const canvas &target, const assets &source, const std::wstring &text, float x, float center_y, float size,
		color text_color, bool bold);
	// Symbols that have colors of their own ignore the one that is given.
	void draw_symbol(const canvas &target, const assets &source, symbol shown, const area &bounds, color symbol_color,
		float opacity = 1);
	// Only this part of the symbol is drawn, from its left edge.
	void draw_symbol_part(const canvas &target, const assets &source, symbol shown, const area &bounds, float part,
		color symbol_color, float opacity = 1);
	void fill_rounded(const canvas &target, const area &bounds, float radius, color fill, float opacity);
	void draw_frame(const canvas &target, const area &bounds, float radius, float width, color line);
}
