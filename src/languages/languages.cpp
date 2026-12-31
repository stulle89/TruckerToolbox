#include "languages/languages.h"

#include <cstddef>

namespace
{
	using languages::text_id;

	constexpr std::size_t text_count = static_cast<std::size_t>(text_id::count);

	struct table
	{
		const wchar_t *texts[text_count] = {};
		std::size_t entries = 0;
	};

	constexpr void add(table &target, const text_id id, const wchar_t *const text)
	{
		target.texts[static_cast<std::size_t>(id)] = text;
		++target.entries;
	}

	// Every key exists exactly once.
	constexpr bool is_complete(const table &source)
	{
		for (const wchar_t *const text : source.texts)
		{
			if (!text)
			{
				return false;
			}
		}
		return source.entries == text_count;
	}

#define LANGUAGE_TEXT(key, text) add(result, text_id::key, text);

	constexpr table read_english()
	{
		table result;
#include "languages/english.inl"
		return result;
	}

	constexpr table read_german()
	{
		table result;
#include "languages/german.inl"
		return result;
	}

	constexpr table read_french()
	{
		table result;
#include "languages/french.inl"
		return result;
	}

	constexpr table read_polish()
	{
		table result;
#include "languages/polish.inl"
		return result;
	}

	constexpr table read_turkish()
	{
		table result;
#include "languages/turkish.inl"
		return result;
	}

	constexpr table read_portuguese()
	{
		table result;
#include "languages/portuguese.inl"
		return result;
	}

	constexpr table read_spanish()
	{
		table result;
#include "languages/spanish.inl"
		return result;
	}

	constexpr table read_italian()
	{
		table result;
#include "languages/italian.inl"
		return result;
	}

	constexpr table read_czech()
	{
		table result;
#include "languages/czech.inl"
		return result;
	}

#undef LANGUAGE_TEXT

	// Indexed by settings::language.
	constexpr table tables[] = {read_english(), read_german(), read_french(), read_polish(), read_turkish(),
		read_portuguese(), read_spanish(), read_italian(), read_czech()};
	static_assert(sizeof(tables) / sizeof(tables[0]) == settings::language_count, "a language is missing");
	static_assert(is_complete(tables[static_cast<int>(settings::language::english)]), "english.inl is incomplete");
	static_assert(is_complete(tables[static_cast<int>(settings::language::german)]),
		"german.inl does not contain every text of english.inl exactly once");
	static_assert(is_complete(tables[static_cast<int>(settings::language::french)]),
		"french.inl does not contain every text of english.inl exactly once");
	static_assert(is_complete(tables[static_cast<int>(settings::language::polish)]),
		"polish.inl does not contain every text of english.inl exactly once");
	static_assert(is_complete(tables[static_cast<int>(settings::language::turkish)]),
		"turkish.inl does not contain every text of english.inl exactly once");
	static_assert(is_complete(tables[static_cast<int>(settings::language::portuguese)]),
		"portuguese.inl does not contain every text of english.inl exactly once");
	static_assert(is_complete(tables[static_cast<int>(settings::language::spanish)]),
		"spanish.inl does not contain every text of english.inl exactly once");
	static_assert(is_complete(tables[static_cast<int>(settings::language::italian)]),
		"italian.inl does not contain every text of english.inl exactly once");
	static_assert(is_complete(tables[static_cast<int>(settings::language::czech)]),
		"czech.inl does not contain every text of english.inl exactly once");
}

namespace languages
{
	const wchar_t *text(const text_id id, const settings::language language)
	{
		return tables[static_cast<int>(language)].texts[static_cast<std::size_t>(id)];
	}
}
