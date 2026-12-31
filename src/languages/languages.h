#pragma once

#include "settings/settings.h"

// The texts of the menu and of the widgets. Each language has its own file with the same keys. They are part of the
// DLL. A build fails if a language does not contain every text exactly once.
//
// To add a language, create its file, and add it to tables in languages.cpp, to settings::language, and to all_languages and
// language_codes in settings.cpp, to language_names in
// settingstab.cpp and to Language in CMakeLists.txt.
namespace languages
{
	enum class text_id
	{
#define LANGUAGE_TEXT(key, text) key,
#include "languages/english.inl"
#undef LANGUAGE_TEXT
		count
	};

	const wchar_t *text(text_id id, settings::language language);
}
