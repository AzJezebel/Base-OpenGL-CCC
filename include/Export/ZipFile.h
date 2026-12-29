#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>

namespace Export
{
	// Writes a .zip, without compression. Made for a Mac: the .zip of Windows forgets which file is a program.
	class ZipFile
	{
	public:
		explicit ZipFile(const std::filesystem::path& path);

		void Add(const std::string& name, const std::string& content, bool isProgram = false);
		void Close(); // Throws std::exception if something could not be written

	private:
		std::ofstream m_stream;
		std::string m_list; // written at the end
		std::uint32_t m_position = 0;
		std::uint16_t m_count = 0;
		std::uint16_t m_time = 0;
		std::uint16_t m_date = 0;
	};
}
