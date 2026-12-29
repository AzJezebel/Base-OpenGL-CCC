#pragma once

#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace Core
{
	// Reading files. An exported game has its files inside its .exe: a path that continues after the
	// name of the program, such as Game.exe/resources/shaders/x.glsl, is read from there.
	std::optional<std::string> ReadFile(const std::filesystem::path& path); // empty if it cannot be read
	bool FileExists(const std::filesystem::path& path);
	std::vector<std::filesystem::path> FindFiles(const std::filesystem::path& folder); // also in the folders inside it

	// Files added at the end of a program. The system ignores what follows the program itself.
	namespace Pack
	{
		// "files": path inside the program -> content. Throws std::exception if it cannot be written.
		void Append(const std::filesystem::path& program, const std::map<std::string, std::string>& files);

		bool Exists(const std::filesystem::path& program); // has files added by Append
		bool ExistsInThisProgram();
	}
}
