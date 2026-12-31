#pragma once

#include <Windows.h>

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

// Reads files and pictures from the archives of the game (*.scs, HashFS version 2). The font and the
// symbols of the widget come from there, so that they are not part of the plugin.
namespace game_archive
{
	using bytes = std::vector<std::uint8_t>;

	// The rows of a picture follow each other without a gap.
	struct picture
	{
		int width = 0;
		int height = 0;
		// 1 for one gray value, otherwise 4 for blue, green, red and alpha.
		int channels = 0;
		bytes pixels;
	};

	// The folder with the archives, with a backslash at the end.
	std::wstring game_folder();

	// Unpacks data in the format of zlib without its header. Returns false if it is damaged.
	bool inflate(const std::uint8_t *source, std::size_t source_size, std::uint8_t *target, std::size_t target_size);

	class picture_codec;

	// Must be used by one thread only.
	class archive
	{
	public:
		archive();
		~archive();
		archive(const archive &) = delete;
		archive &operator=(const archive &) = delete;

		bool open(const std::wstring &path);
		// The names have no slash at the beginning, for example font/normal.font.
		bool read_file(const std::string &name, bytes &result);
		// The name of the texture object, for example font/normal_0.tobj.
		bool read_picture(const std::string &name, picture &result);

	private:
		struct entry
		{
			std::uint32_t metadata = 0;
			std::uint32_t metadata_count = 0;
			bool directory = false;
		};

		const entry *find(const std::string &name) const;
		bool read(std::uint64_t offset, std::size_t size, bytes &result);
		bool read_table(std::uint64_t offset, std::size_t packed_size, std::size_t size, bytes &result);
		// The position is a number of 4 byte steps in the metadata.
		bool read_chunk(std::uint32_t position, bytes &result);
		bool read_metadata(std::uint32_t position, std::uint32_t &result) const;
		// Returns the position of the metadata with this type.
		bool find_metadata(const entry &source, std::uint32_t type, std::uint32_t &position) const;

		HANDLE file = INVALID_HANDLE_VALUE;
		std::unique_ptr<picture_codec> codec;
		std::string salt;
		std::unordered_map<std::uint64_t, entry> entries;
		bytes metadata;
	};
}
