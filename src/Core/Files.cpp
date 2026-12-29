#include "Core/Files.h"

#include "Core/Platform.h"

#include <cstdint>
#include <cstring>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace Core
{
	namespace fs = std::filesystem;

	// ---- Format ------------------------------------------------------------
	//
	// program | contents, one after the other | list | end
	// list: for each file, the length of its path, its path, its position and its size
	// end:  position of the list, number of files, MARK

	static constexpr char MARK[] = "CCC-PACK-1"; // the final 0 is written too
	struct End
	{
		std::uint64_t m_listPosition = 0;
		std::uint64_t m_count = 0;
		char m_mark[sizeof(MARK) + 5] = {};
	};

	template<class T>
	static void WriteValue(std::ostream& stream, const T& value)
	{
		stream.write(reinterpret_cast<const char*>(&value), sizeof(T));
	}

	template<class T>
	static T ReadValue(std::istream& stream)
	{
		T value{};
		stream.read(reinterpret_cast<char*>(&value), sizeof(T));
		return value;
	}

	static std::optional<End> ReadEnd(std::istream& stream)
	{
		stream.seekg(-static_cast<std::streamoff>(sizeof(End)), std::ios::end);
		const End end = ReadValue<End>(stream);
		if (!stream || std::memcmp(end.m_mark, MARK, sizeof(MARK)) != 0)
			return std::nullopt;
		return end;
	}

	void Pack::Append(const fs::path& program, const std::map<std::string, std::string>& files)
	{
		std::ofstream stream(program, std::ios::binary | std::ios::app);
		stream.seekp(0, std::ios::end);

		std::ostringstream list;
		for (const auto& [path, content] : files)
		{
			WriteValue(list, static_cast<std::uint64_t>(path.size()));
			list << path;
			WriteValue(list, static_cast<std::uint64_t>(stream.tellp()));
			WriteValue(list, static_cast<std::uint64_t>(content.size()));
			stream.write(content.data(), static_cast<std::streamsize>(content.size()));
		}

		End end;
		end.m_listPosition = static_cast<std::uint64_t>(stream.tellp());
		end.m_count = files.size();
		std::memcpy(end.m_mark, MARK, sizeof(MARK));
		stream << list.str();
		WriteValue(stream, end);
		stream.close();
		if (!stream)
			throw std::runtime_error("couldn't write " + program.filename().u8string());
	}

	bool Pack::Exists(const fs::path& program)
	{
		std::ifstream stream(program, std::ios::binary);
		return stream.is_open() && ReadEnd(stream).has_value();
	}

	// All in memory: a game has a few megabytes of files
	static std::map<std::string, std::string> ReadOwnPack()
	{
		std::map<std::string, std::string> files;
		std::ifstream stream(Platform::GetPackFile(), std::ios::binary);
		if (!stream.is_open())
			return files;

		const std::optional<End> end = ReadEnd(stream);
		if (!end)
			return files;

		stream.seekg(static_cast<std::streamoff>(end->m_listPosition));
		for (std::uint64_t i = 0; i < end->m_count && stream; ++i)
		{
			std::string path(static_cast<size_t>(ReadValue<std::uint64_t>(stream)), '\0');
			stream.read(path.data(), static_cast<std::streamsize>(path.size()));
			const std::uint64_t position = ReadValue<std::uint64_t>(stream);
			std::string content(static_cast<size_t>(ReadValue<std::uint64_t>(stream)), '\0');

			const std::streampos next = stream.tellg();
			stream.seekg(static_cast<std::streamoff>(position));
			stream.read(content.data(), static_cast<std::streamsize>(content.size()));
			stream.seekg(next);
			files[path] = std::move(content);
		}
		return files;
	}

	static const std::map<std::string, std::string>& GetOwnPack()
	{
		static const std::map<std::string, std::string> FILES = ReadOwnPack();
		return FILES;
	}

	bool Pack::ExistsInThisProgram()
	{
		return !GetOwnPack().empty();
	}

	// ---- Reading -----------------------------------------------------------

	// The path inside this program, empty for a normal file
	static std::string GetPackPath(const fs::path& path)
	{
		if (GetOwnPack().empty())
			return "";

		static const fs::path PACK_FILE = Platform::GetPackFile();
		const fs::path relative = path.lexically_normal().lexically_relative(PACK_FILE);
		if (relative.empty() || *relative.begin() == ".." || relative == ".")
			return "";
		return relative.generic_u8string();
	}

	std::optional<std::string> ReadFile(const fs::path& path)
	{
		if (const std::string packPath = GetPackPath(path); !packPath.empty())
		{
			const auto it = GetOwnPack().find(packPath);
			return it != GetOwnPack().end() ? std::optional<std::string>(it->second) : std::nullopt;
		}

		std::ifstream stream(path, std::ios::binary);
		if (!stream.is_open())
			return std::nullopt;

		std::ostringstream content;
		content << stream.rdbuf();
		return content.str();
	}

	bool FileExists(const fs::path& path)
	{
		if (const std::string packPath = GetPackPath(path); !packPath.empty())
			return GetOwnPack().count(packPath) != 0;

		std::error_code error;
		return fs::is_regular_file(path, error);
	}

	std::vector<fs::path> FindFiles(const fs::path& folder)
	{
		std::vector<fs::path> files;
		if (const std::string packPath = GetPackPath(folder); !packPath.empty())
		{
			const std::string start = packPath + "/";
			for (const auto& [path, content] : GetOwnPack())
			{
				if (path.compare(0, start.size(), start) == 0)
					files.push_back(folder / fs::u8path(path.substr(start.size())));
			}
			return files;
		}

		std::error_code error;
		for (auto it = fs::recursive_directory_iterator(folder, error); !error && it != fs::recursive_directory_iterator(); it.increment(error))
		{
			std::error_code ignored;
			if (it->is_regular_file(ignored))
				files.push_back(it->path());
		}
		return files;
	}
}
