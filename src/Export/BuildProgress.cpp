#include "Export/BuildProgress.h"

#include "Core/JsonFile.h"

#include <algorithm>
#include <cstdio>
#include <optional>
#include <set>
#include <sstream>
#include <vector>

namespace Export
{
	namespace fs = std::filesystem;

	// ---- Projects of Visual Studio -----------------------------------------

	// The paths written like <ClCompile Include="path"
	static std::vector<fs::path> FindIncludes(const std::string& text, const std::string& element)
	{
		const std::string start = "<" + element + " Include=\"";
		std::vector<fs::path> paths;
		for (size_t i = text.find(start); i != std::string::npos; i = text.find(start, i))
		{
			i += start.size();
			const size_t end = text.find('"', i);
			if (end == std::string::npos)
				break;
			paths.push_back(fs::u8path(text.substr(i, end - i)));
		}
		return paths;
	}

	// Folder of the .obj files, relative to the project
	static std::string FindObjectFolder(const std::string& text, const std::string& configuration)
	{
		for (size_t i = text.find("<IntDir "); i != std::string::npos; i = text.find("<IntDir ", i + 1))
		{
			const size_t start = text.find('>', i) + 1;
			if (text.substr(i, start - i).find("'" + configuration + "|") == std::string::npos)
				continue;

			std::string folder = text.substr(start, text.find('<', start) - start);
			std::replace(folder.begin(), folder.end(), '\\', '/');
			return folder;
		}
		return "";
	}

	static int CountInProject(const fs::path& project, const std::string& configuration, std::set<fs::path>& visited)
	{
		if (!visited.insert(project.lexically_normal()).second)
			return 0;

		const std::optional<std::string> text = Core::ReadTextFile(project);
		if (!text)
			return 0;

		int count = 0;
		for (const fs::path& reference : FindIncludes(*text, "ProjectReference"))
			count += CountInProject(reference, configuration, visited);

		// After a change in a header, the files that use it are compiled again. All of them are counted.
		std::error_code error;
		fs::file_time_type newestHeader = fs::file_time_type::min();
		for (const fs::path& header : FindIncludes(*text, "ClInclude"))
		{
			const fs::file_time_type time = fs::last_write_time(header, error);
			if (!error)
				newestHeader = std::max(newestHeader, time);
		}

		const fs::path objects = project.parent_path() / fs::u8path(FindObjectFolder(*text, configuration));
		for (const fs::path& source : FindIncludes(*text, "ClCompile"))
		{
			const fs::file_time_type objectTime = fs::last_write_time(objects / source.filename().replace_extension(".obj"), error);
			if (error || objectTime < newestHeader || objectTime < fs::last_write_time(source, error))
				++count;
		}
		return count;
	}

	int CountFilesToCompile(const fs::path& buildFolder, const std::string& target, const std::string& configuration)
	{
		std::set<fs::path> visited;
		return CountInProject(buildFolder / fs::u8path(target + ".vcxproj"), configuration, visited);
	}

	// ---- Log ---------------------------------------------------------------

	static bool IsSourceName(const std::string& line)
	{
		if (line.find_first_of(" /\\:") != std::string::npos)
			return false;

		const std::string extension = fs::u8path(line).extension().string();
		return extension == ".cpp" || extension == ".c" || extension == ".cc" || extension == ".cxx";
	}

	BuildProgress ReadBuildLog(const fs::path& log, int expected)
	{
		BuildProgress progress;
		const std::optional<std::string> text = Core::ReadTextFile(log);
		if (!text)
			return progress;

		std::istringstream lines(*text);
		std::string line;
		while (std::getline(lines, line))
		{
			line.erase(0, line.find_first_not_of(" \t"));
			line.erase(line.find_last_not_of(" \t\r") + 1);

			// Visual Studio writes only the name of each file. Ninja: [3/64] Building...
			int done = 0;
			int total = 0;
			if (std::sscanf(line.c_str(), "[%d/%d]", &done, &total) == 2)
			{
				if (total <= 2)
					continue; // a check of CMake before the real build
				progress.m_done = done;
				progress.m_total = total;
				progress.m_file = fs::path(line.substr(line.find_last_of("/ ") + 1)).stem().string();
			}
			else if (IsSourceName(line))
			{
				++progress.m_done;
				progress.m_total = expected > 0 ? std::max(expected, progress.m_done) : 0;
				progress.m_file = line;
			}
		}
		return progress;
	}
}
