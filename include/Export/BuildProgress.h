#pragma once

#include <filesystem>
#include <string>

namespace Export
{
	// How far a CMake build is, from what it writes in its log.
	struct BuildProgress
	{
		int m_done = 0;     // files compiled, or being compiled
		int m_total = 0;    // 0: unknown
		std::string m_file; // the last one
	};

	// Number of files Visual Studio must compile: the ones without .obj, or newer than it.
	// Looks at the target and at all the libraries it uses. 0 with another generator.
	int CountFilesToCompile(const std::filesystem::path& buildFolder, const std::string& target, const std::string& configuration);

	// "expected" is the result of CountFilesToCompile. Not needed with Ninja, which writes [3/64] itself.
	BuildProgress ReadBuildLog(const std::filesystem::path& log, int expected);
}
