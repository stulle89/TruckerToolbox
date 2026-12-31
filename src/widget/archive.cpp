#include "widget/archive.h"

#include <algorithm>
#include <cstring>
#include <cwchar>
#include <utility>

namespace
{
	using game_archive::bytes;

	// Nothing that the widget needs is larger. Protects against damaged archives.
	constexpr std::size_t largest_size = 256 * 1024 * 1024;

	template <typename value_type>
	value_type read_value(const std::uint8_t *const data)
	{
		value_type value;
		std::memcpy(&value, data, sizeof(value));
		return value;
	}

	// --- Names --------------------------------------------------------------

	// The archives contain the CityHash64 of the names, in its version 1.0.
	constexpr std::uint64_t k0 = 0xc3a5c85c97cb3127;
	constexpr std::uint64_t k1 = 0xb492b66fbe98f273;
	constexpr std::uint64_t k2 = 0x9ae16a3b2f90404f;
	constexpr std::uint64_t k3 = 0xc949d7c7509e6557;

	std::uint64_t word(const std::uint8_t *const data)
	{
		return read_value<std::uint64_t>(data);
	}

	std::uint64_t half_word(const std::uint8_t *const data)
	{
		return read_value<std::uint32_t>(data);
	}

	std::uint64_t rotate(const std::uint64_t value, const std::size_t shift)
	{
		return shift == 0 ? value : (value >> shift) | (value << (64 - shift));
	}

	std::uint64_t mix(const std::uint64_t value)
	{
		return value ^ (value >> 47);
	}

	std::uint64_t combine(const std::uint64_t first, const std::uint64_t second)
	{
		constexpr std::uint64_t factor = 0x9ddfea08eb382d69;
		const std::uint64_t part = mix((first ^ second) * factor);
		return mix((second ^ part) * factor) * factor;
	}

	std::uint64_t hash_up_to_16(const std::uint8_t *const data, const std::size_t size)
	{
		if (size > 8)
		{
			const std::uint64_t first = word(data);
			const std::uint64_t last = word(data + size - 8);
			return combine(first, rotate(last + size, size)) ^ last;
		}
		if (size >= 4)
		{
			return combine(size + (half_word(data) << 3), half_word(data + size - 4));
		}
		if (size > 0)
		{
			const std::uint64_t first = data[0] + (static_cast<std::uint64_t>(data[size >> 1]) << 8);
			const std::uint64_t second = size + (static_cast<std::uint64_t>(data[size - 1]) << 2);
			return mix((first * k2) ^ (second * k3)) * k2;
		}
		return k2;
	}

	std::uint64_t hash_up_to_32(const std::uint8_t *const data, const std::size_t size)
	{
		const std::uint64_t a = word(data) * k1;
		const std::uint64_t b = word(data + 8);
		const std::uint64_t c = word(data + size - 8) * k2;
		const std::uint64_t d = word(data + size - 16) * k0;
		return combine(rotate(a - b, 43) + rotate(c, 30) + d, a + rotate(b ^ k3, 20) - c + size);
	}

	std::uint64_t hash_up_to_64(const std::uint8_t *const data, const std::size_t size)
	{
		std::uint64_t z = word(data + 24);
		std::uint64_t a = word(data) + (size + word(data + size - 16)) * k0;
		std::uint64_t b = rotate(a + z, 52);
		std::uint64_t c = rotate(a, 37);
		a += word(data + 8);
		c += rotate(a, 7);
		a += word(data + 16);
		const std::uint64_t first_sum = a + z;
		const std::uint64_t first_mix = b + rotate(a, 31) + c;
		a = word(data + 16) + word(data + size - 32);
		z = word(data + size - 8);
		b = rotate(a + z, 52);
		c = rotate(a, 37);
		a += word(data + size - 24);
		c += rotate(a, 7);
		a += word(data + size - 16);
		const std::uint64_t second_sum = a + z;
		const std::uint64_t second_mix = b + rotate(a, 31) + c;
		const std::uint64_t result = mix((first_sum + second_mix) * k2 + (second_sum + first_mix) * k0);
		return mix(result * k0 + first_mix) * k2;
	}

	struct hash_state
	{
		std::uint64_t first;
		std::uint64_t second;
	};

	hash_state hash_32(const std::uint8_t *const data, std::uint64_t a, std::uint64_t b)
	{
		const std::uint64_t z = word(data + 24);
		a += word(data);
		b = rotate(b + a + z, 21);
		const std::uint64_t c = a;
		a += word(data + 8) + word(data + 16);
		b += rotate(a, 44);
		return {a + z, b + c};
	}

	std::uint64_t hash_name(const std::string &name)
	{
		const auto *data = reinterpret_cast<const std::uint8_t *>(name.data());
		std::size_t size = name.size();
		if (size <= 64)
		{
			return size <= 16 ? hash_up_to_16(data, size) : size <= 32 ? hash_up_to_32(data, size) : hash_up_to_64(data, size);
		}
		std::uint64_t x = word(data + size - 40);
		std::uint64_t y = word(data + size - 16) + word(data + size - 56);
		std::uint64_t z = combine(word(data + size - 48) + size, word(data + size - 24));
		hash_state v = hash_32(data + size - 64, size, z);
		hash_state w = hash_32(data + size - 32, y + k1, x);
		x = x * k1 + word(data);
		for (size = (size - 1) & ~static_cast<std::size_t>(63); size != 0; size -= 64, data += 64)
		{
			x = rotate(x + y + v.first + word(data + 8), 37) * k1;
			y = rotate(y + v.second + word(data + 48), 42) * k1;
			x ^= w.second;
			y += v.first + word(data + 40);
			z = rotate(z + w.first, 33) * k1;
			v = hash_32(data, v.second * k1, x + w.first);
			w = hash_32(data + 32, z + w.second, y + word(data + 16));
			std::swap(z, x);
		}
		return combine(combine(v.first, w.first) + mix(y) * k1 + z, combine(v.second, w.second) + x);
	}

	// --- Unpacking ----------------------------------------------------------

	class bit_reader
	{
	public:
		bit_reader(const std::uint8_t *const data, const std::size_t size) : data(data), size(size)
		{
		}

		// The lowest bit comes first. Behind the end only zeros follow.
		std::uint32_t peek(const int count)
		{
			while (available < count)
			{
				if (position < size)
				{
					buffer |= static_cast<std::uint64_t>(data[position]) << available;
				}
				++position;
				available += 8;
			}
			return static_cast<std::uint32_t>(buffer & ((1ull << count) - 1));
		}

		void skip(const int count)
		{
			buffer >>= count;
			available -= count;
		}

		std::uint32_t take(const int count)
		{
			const std::uint32_t result = peek(count);
			skip(count);
			return result;
		}

		void align()
		{
			skip(available % 8);
		}

		// More was read than exists.
		bool is_exhausted() const
		{
			return position - available / 8 > size;
		}

	private:
		const std::uint8_t *data;
		std::size_t size;
		std::size_t position = 0;
		std::uint64_t buffer = 0;
		int available = 0;
	};

	constexpr int longest_code = 15;

	class code_table
	{
	public:
		bool build(const std::uint8_t *const lengths, const int count)
		{
			std::fill(std::begin(numbers), std::end(numbers), static_cast<std::uint16_t>(0));
			for (int symbol = 0; symbol < count; ++symbol)
			{
				++numbers[lengths[symbol]];
			}
			numbers[0] = 0;
			int left = 1;
			std::uint16_t offsets[longest_code + 2]{};
			for (int length = 1; length <= longest_code; ++length)
			{
				left = left * 2 - numbers[length];
				if (left < 0)
				{
					return false;
				}
				offsets[length + 1] = static_cast<std::uint16_t>(offsets[length] + numbers[length]);
			}
			for (int symbol = 0; symbol < count; ++symbol)
			{
				if (lengths[symbol] != 0)
				{
					symbols[offsets[lengths[symbol]]++] = static_cast<std::uint16_t>(symbol);
				}
			}
			return true;
		}

		// Returns -1 if there is no such code.
		int decode(bit_reader &reader) const
		{
			std::uint32_t bits = reader.peek(longest_code);
			int code = 0;
			int first = 0;
			int index = 0;
			for (int length = 1; length <= longest_code; ++length)
			{
				code |= static_cast<int>(bits & 1);
				bits >>= 1;
				if (code - numbers[length] < first)
				{
					reader.skip(length);
					return symbols[index + code - first];
				}
				index += numbers[length];
				first = (first + numbers[length]) * 2;
				code *= 2;
			}
			return -1;
		}

	private:
		std::uint16_t numbers[longest_code + 1]{};
		std::uint16_t symbols[288]{};
	};

	bool read_code_tables(bit_reader &reader, code_table &literals, code_table &distances)
	{
		static constexpr int order[] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
		const int literal_count = static_cast<int>(reader.take(5)) + 257;
		const int distance_count = static_cast<int>(reader.take(5)) + 1;
		const int length_count = static_cast<int>(reader.take(4)) + 4;
		std::uint8_t lengths[288 + 32]{};
		for (int index = 0; index < length_count; ++index)
		{
			lengths[order[index]] = static_cast<std::uint8_t>(reader.take(3));
		}
		code_table codes;
		if (literal_count > 286 || distance_count > 30 || !codes.build(lengths, 19))
		{
			return false;
		}
		std::memset(lengths, 0, sizeof(lengths));
		for (int index = 0; index < literal_count + distance_count;)
		{
			const int symbol = codes.decode(reader);
			if (symbol < 0 || reader.is_exhausted())
			{
				return false;
			}
			if (symbol < 16)
			{
				lengths[index++] = static_cast<std::uint8_t>(symbol);
				continue;
			}
			if (symbol == 16 && index == 0)
			{
				return false;
			}
			const std::uint8_t repeated = symbol == 16 ? lengths[index - 1] : 0;
			int count = symbol == 16 ? 3 + reader.take(2) : symbol == 17 ? 3 + reader.take(3) : 11 + reader.take(7);
			if (index + count > literal_count + distance_count)
			{
				return false;
			}
			for (; count > 0; --count)
			{
				lengths[index++] = repeated;
			}
		}
		return literals.build(lengths, literal_count) && distances.build(lengths + literal_count, distance_count);
	}

	void use_fixed_tables(code_table &literals, code_table &distances)
	{
		std::uint8_t lengths[288];
		std::fill(lengths, lengths + 144, static_cast<std::uint8_t>(8));
		std::fill(lengths + 144, lengths + 256, static_cast<std::uint8_t>(9));
		std::fill(lengths + 256, lengths + 280, static_cast<std::uint8_t>(7));
		std::fill(lengths + 280, lengths + 288, static_cast<std::uint8_t>(8));
		literals.build(lengths, 288);
		std::fill(lengths, lengths + 30, static_cast<std::uint8_t>(5));
		distances.build(lengths, 30);
	}
}

namespace game_archive
{
	// The program is in bin\win_x64 below this folder.
	std::wstring game_folder()
	{
		std::wstring path(32768, L'\0');
		const DWORD length = GetModuleFileNameW(nullptr, &path[0], static_cast<DWORD>(path.size()));
		path.resize(length < path.size() ? length : 0);
		for (int level = 0; level < 3; ++level)
		{
			const std::size_t end = path.find_last_of(L'\\');
			path.resize(end == std::wstring::npos ? 0 : end);
		}
		return path + L"\\";
	}

	// The pictures are packed for the graphics card. The game brings the library that unpacks them.
	class picture_codec
	{
	public:
		~picture_codec()
		{
			if (codec)
			{
				codec->Release();
			}
			if (library)
			{
				FreeLibrary(library);
			}
		}

		bool unpack(const bytes &source, bytes &target)
		{
			if (!codec && !load())
			{
				return false;
			}
			std::size_t written = 0;
			// The fifth function of the interface.
			using decompress_function = HRESULT(STDMETHODCALLTYPE *)(IUnknown *, const void *, std::size_t, void *, std::size_t,
				std::size_t *);
			const auto decompress = (*reinterpret_cast<decompress_function *const *>(codec))[4];
			return SUCCEEDED(decompress(codec, source.data(), source.size(), target.data(), target.size(), &written))
				&& written == target.size();
		}

	private:
		bool load()
		{
			if (!GetModuleHandleExW(0, L"dstorage.dll", &library))
			{
				// Next to the program. The core must be loaded first, otherwise it is not found.
				wchar_t path[MAX_PATH]{};
				const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
				wchar_t *const name = length > 0 && length < MAX_PATH ? std::wcsrchr(path, L'\\') : nullptr;
				if (!name)
				{
					return false;
				}
				const std::wstring folder(path, name + 1);
				LoadLibraryExW((folder + L"dstoragecore.dll").c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
				library = LoadLibraryExW((folder + L"dstorage.dll").c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
			}
			using create_function = HRESULT(WINAPI *)(int format, unsigned int threads, REFIID id, void **result);
			const auto create = library
				? reinterpret_cast<create_function>(GetProcAddress(library, "DStorageCreateCompressionCodec")) : nullptr;
			constexpr IID codec_id = {0x84ef5121, 0x9b43, 0x4d03, {0xb5, 0xc1, 0xcc, 0x34, 0x60, 0x6b, 0x26, 0x2d}};
			constexpr int gdeflate = 1;
			return create && SUCCEEDED(create(gdeflate, 1, codec_id, reinterpret_cast<void **>(&codec))) && codec;
		}

		HMODULE library = nullptr;
		IUnknown *codec = nullptr;
	};

	bool inflate(const std::uint8_t *const source, const std::size_t source_size, std::uint8_t *const target,
		const std::size_t target_size)
	{
		static constexpr std::uint16_t length_bases[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51,
			59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
		static constexpr std::uint8_t length_bits[] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4,
			4, 5, 5, 5, 5, 0};
		static constexpr std::uint16_t distance_bases[] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257,
			385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
		static constexpr std::uint8_t distance_bits[] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9,
			10, 10, 11, 11, 12, 12, 13, 13};
		bit_reader reader(source, source_size);
		std::size_t written = 0;
		bool last = false;
		while (!last)
		{
			last = reader.take(1) != 0;
			const std::uint32_t type = reader.take(2);
			if (type == 3 || reader.is_exhausted())
			{
				return false;
			}
			if (type == 0)
			{
				reader.align();
				const std::uint32_t size = reader.take(16);
				const std::uint32_t inverted = reader.take(16);
				if (size != (inverted ^ 0xFFFF) || size > target_size - written)
				{
					return false;
				}
				for (std::uint32_t index = 0; index < size; ++index)
				{
					target[written++] = static_cast<std::uint8_t>(reader.take(8));
				}
				continue;
			}
			code_table literals;
			code_table distances;
			if (type == 1)
			{
				use_fixed_tables(literals, distances);
			}
			else if (!read_code_tables(reader, literals, distances))
			{
				return false;
			}
			while (true)
			{
				const int symbol = literals.decode(reader);
				if (symbol < 0 || reader.is_exhausted())
				{
					return false;
				}
				if (symbol == 256)
				{
					break;
				}
				if (symbol < 256)
				{
					if (written >= target_size)
					{
						return false;
					}
					target[written++] = static_cast<std::uint8_t>(symbol);
					continue;
				}
				if (symbol > 285)
				{
					return false;
				}
				const std::size_t length = length_bases[symbol - 257] + reader.take(length_bits[symbol - 257]);
				const int code = distances.decode(reader);
				if (code < 0 || code > 29)
				{
					return false;
				}
				const std::size_t distance = distance_bases[code] + reader.take(distance_bits[code]);
				if (distance > written || length > target_size - written)
				{
					return false;
				}
				// The areas can overlap.
				for (std::size_t index = 0; index < length; ++index, ++written)
				{
					target[written] = target[written - distance];
				}
			}
		}
		return written == target_size && !reader.is_exhausted();
	}

	archive::archive() = default;

	archive::~archive()
	{
		if (file != INVALID_HANDLE_VALUE)
		{
			CloseHandle(file);
		}
	}

	bool archive::read(const std::uint64_t offset, const std::size_t size, bytes &result)
	{
		LARGE_INTEGER position{};
		position.QuadPart = static_cast<LONGLONG>(offset);
		if (size > largest_size || !SetFilePointerEx(file, position, nullptr, FILE_BEGIN))
		{
			return false;
		}
		result.resize(size);
		DWORD count = 0;
		return ReadFile(file, result.data(), static_cast<DWORD>(size), &count, nullptr) && count == size;
	}

	bool archive::read_table(const std::uint64_t offset, const std::size_t packed_size, const std::size_t size, bytes &result)
	{
		bytes packed;
		if (size > largest_size || !read(offset, packed_size, packed) || packed.size() < 6)
		{
			return false;
		}
		result.resize(size);
		return inflate(packed.data() + 2, packed.size() - 2, result.data(), size);
	}

	bool archive::open(const std::wstring &path)
	{
		constexpr std::size_t header_size = 48;
		constexpr std::size_t entry_size = 16;
		file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
			OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		bytes header;
		if (file == INVALID_HANDLE_VALUE || !read(0, header_size, header) || std::memcmp(header.data(), "SCS#", 4) != 0
			|| read_value<std::uint16_t>(&header[4]) != 2 || std::memcmp(&header[8], "CITY", 4) != 0)
		{
			return false;
		}
		const std::uint16_t salt_number = read_value<std::uint16_t>(&header[6]);
		salt = salt_number != 0 ? std::to_string(salt_number) : std::string();
		const std::size_t count = read_value<std::uint32_t>(&header[12]);
		bytes table;
		if (!read_table(read_value<std::uint64_t>(&header[28]), read_value<std::uint32_t>(&header[16]), count * entry_size, table)
			|| !read_table(read_value<std::uint64_t>(&header[36]), read_value<std::uint32_t>(&header[24]),
				static_cast<std::size_t>(read_value<std::uint32_t>(&header[20])) * 4, metadata))
		{
			return false;
		}
		entries.reserve(count);
		for (std::size_t index = 0; index < count; ++index)
		{
			const std::uint8_t *const source = &table[index * entry_size];
			entry item;
			item.metadata = read_value<std::uint32_t>(source + 8);
			item.metadata_count = read_value<std::uint16_t>(source + 12);
			item.directory = (read_value<std::uint16_t>(source + 14) & 1) != 0;
			entries.emplace(read_value<std::uint64_t>(source), item);
		}
		return true;
	}

	const archive::entry *archive::find(const std::string &name) const
	{
		const auto item = entries.find(hash_name(salt + name));
		return item != entries.end() && !item->second.directory ? &item->second : nullptr;
	}

	bool archive::read_metadata(const std::uint32_t position, std::uint32_t &result) const
	{
		const std::size_t offset = static_cast<std::size_t>(position) * 4;
		if (offset + 4 > metadata.size())
		{
			return false;
		}
		result = read_value<std::uint32_t>(&metadata[offset]);
		return true;
	}

	bool archive::find_metadata(const entry &source, const std::uint32_t type, std::uint32_t &position) const
	{
		for (std::uint32_t index = 0; index < source.metadata_count; ++index)
		{
			std::uint32_t value = 0;
			if (read_metadata(source.metadata + index, value) && value >> 24 == type)
			{
				position = value & 0xFFFFFF;
				return true;
			}
		}
		return false;
	}

	bool archive::read_chunk(const std::uint32_t position, bytes &result)
	{
		std::uint32_t values[4]{};
		for (std::uint32_t index = 0; index < 4; ++index)
		{
			if (!read_metadata(position + index, values[index]))
			{
				return false;
			}
		}
		constexpr std::uint32_t size_mask = 0x0FFFFFFF;
		const std::uint32_t packing = values[0] >> 28;
		const std::uint32_t size = values[1] & size_mask;
		bytes packed;
		if (size > largest_size || !read(static_cast<std::uint64_t>(values[3]) * 16, values[0] & size_mask, packed))
		{
			return false;
		}
		result.resize(size);
		switch (packing)
		{
		case 0:
			result = std::move(packed);
			return true;
		case 1:
			return packed.size() > 6 && inflate(packed.data() + 2, packed.size() - 2, result.data(), size);
		case 2:
			return inflate(packed.data(), packed.size(), result.data(), size);
		case 3:
			if (!codec)
			{
				codec = std::make_unique<picture_codec>();
			}
			return codec->unpack(packed, result);
		default:
			return false;
		}
	}

	bool archive::read_file(const std::string &name, bytes &result)
	{
		constexpr std::uint32_t plain = 128;
		std::uint32_t position = 0;
		const entry *const item = find(name);
		return item && find_metadata(*item, plain, position) && read_chunk(position, result);
	}

	bool archive::read_picture(const std::string &name, picture &result)
	{
		constexpr std::uint32_t picture_type = 1;
		constexpr std::uint32_t pixel_type = 132;
		std::uint32_t description = 0;
		std::uint32_t pixels = 0;
		std::uint32_t size = 0;
		std::uint32_t flags = 0;
		bytes data;
		const entry *const item = find(name);
		if (!item || !find_metadata(*item, picture_type, description) || !find_metadata(*item, pixel_type, pixels)
			|| !read_metadata(description, size) || !read_metadata(description + 1, flags) || !read_chunk(pixels, data))
		{
			return false;
		}
		// The numbers of DXGI_FORMAT.
		const std::uint32_t format = flags >> 4 & 0xFF;
		result.channels = format == 61 ? 1 : format == 87 || format == 88 || format == 91 || format == 93 ? 4 : 0;
		result.width = static_cast<int>(size & 0xFFFF) + 1;
		result.height = static_cast<int>(size >> 16) + 1;
		if (result.channels == 0)
		{
			return false;
		}
		// The graphics card needs rows with a multiple of 256 bytes. Smaller versions of the picture follow.
		const std::size_t row = static_cast<std::size_t>(result.width) * result.channels;
		const std::size_t pitch = (row + 255) & ~static_cast<std::size_t>(255);
		if (pitch * (result.height - 1) + row > data.size())
		{
			return false;
		}
		result.pixels.resize(row * result.height);
		for (int y = 0; y < result.height; ++y)
		{
			std::memcpy(&result.pixels[y * row], &data[y * pitch], row);
		}
		return true;
	}
}
