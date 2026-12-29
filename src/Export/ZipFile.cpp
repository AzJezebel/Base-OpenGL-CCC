#include "Export/ZipFile.h"

#include <array>
#include <ctime>
#include <limits>
#include <stdexcept>

namespace Export
{
	static void Write(std::string& bytes, std::uint32_t value, int size) // the small end first
	{
		for (int i = 0; i < size; ++i)
			bytes.push_back(static_cast<char>((value >> (8 * i)) & 0xFF));
	}

	static std::uint32_t Crc32(const std::string& bytes)
	{
		static const std::array<std::uint32_t, 256> TABLE = []()
		{
			std::array<std::uint32_t, 256> table{};
			for (std::uint32_t i = 0; i < 256; ++i)
			{
				table[i] = i;
				for (int bit = 0; bit < 8; ++bit)
					table[i] = (table[i] >> 1) ^ ((table[i] & 1) != 0 ? 0xEDB88320u : 0u);
			}
			return table;
		}();

		std::uint32_t crc = 0xFFFFFFFFu;
		for (const char byte : bytes)
			crc = (crc >> 8) ^ TABLE[(crc ^ static_cast<unsigned char>(byte)) & 0xFF];
		return crc ^ 0xFFFFFFFFu;
	}

	ZipFile::ZipFile(const std::filesystem::path& path) : m_stream(path, std::ios::binary | std::ios::trunc)
	{
		const std::time_t now = std::time(nullptr);
		const std::tm* const local = std::localtime(&now);
		if (local != nullptr)
		{
			m_time = static_cast<std::uint16_t>((local->tm_hour << 11) | (local->tm_min << 5) | (local->tm_sec / 2));
			m_date = static_cast<std::uint16_t>(((local->tm_year - 80) << 9) | ((local->tm_mon + 1) << 5) | local->tm_mday);
		}
	}

	void ZipFile::Add(const std::string& name, const std::string& content, bool isProgram)
	{
		if (content.size() > std::numeric_limits<std::uint32_t>::max() - m_position - 1024 * 1024)
			throw std::runtime_error("the game is too big for a .zip (4 GB)");

		const std::uint32_t size = static_cast<std::uint32_t>(content.size());
		std::string common;
		Write(common, 20, 2);     // version of the format
		Write(common, 0x0800, 2); // the names are in UTF-8
		Write(common, 0, 2);      // no compression
		Write(common, m_time, 2);
		Write(common, m_date, 2);
		Write(common, Crc32(content), 4);
		Write(common, size, 4);
		Write(common, size, 4);
		Write(common, static_cast<std::uint32_t>(name.size()), 2);
		Write(common, 0, 2);

		std::string header;
		Write(header, 0x04034B50, 4);
		header += common + name;
		m_stream.write(header.data(), static_cast<std::streamsize>(header.size()));
		m_stream.write(content.data(), static_cast<std::streamsize>(content.size()));

		static constexpr std::uint32_t MADE_ON_UNIX = (3u << 8) | 20u;
		const std::uint32_t permissions = isProgram ? 0100755u : 0100644u;
		Write(m_list, 0x02014B50, 4);
		Write(m_list, MADE_ON_UNIX, 2);
		m_list += common;
		Write(m_list, 0, 2);
		Write(m_list, 0, 2);
		Write(m_list, 0, 2);
		Write(m_list, permissions << 16, 4);
		Write(m_list, m_position, 4);
		m_list += name;

		m_position += static_cast<std::uint32_t>(header.size()) + size;
		++m_count;
	}

	void ZipFile::Close()
	{
		std::string end;
		Write(end, 0x06054B50, 4);
		Write(end, 0, 4);
		Write(end, m_count, 2);
		Write(end, m_count, 2);
		Write(end, static_cast<std::uint32_t>(m_list.size()), 4);
		Write(end, m_position, 4);
		Write(end, 0, 2);
		m_stream << m_list << end;
		m_stream.close();
		if (!m_stream)
			throw std::runtime_error("couldn't write the .zip");
	}
}
