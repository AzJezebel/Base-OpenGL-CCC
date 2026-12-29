#include "Core/Platform.h"

// Only compiled on Linux, see CMakeLists.txt

#include <cstdlib>
#include <iostream>

namespace Core::Platform
{
	std::filesystem::path GetExecutablePath()
	{
		std::error_code error;
		return std::filesystem::read_symlink("/proc/self/exe", error);
	}

	std::filesystem::path GetPackFile()
	{
		return GetExecutablePath();
	}

	std::filesystem::path GetPlayerDir()
	{
		return GetExecutablePath().parent_path() / "resources";
	}

	bool NeedsRealFullscreen()
	{
		return false;
	}

	void ShowError(const std::string& message)
	{
		std::cerr << message << std::endl;
	}

	bool HasFileWindow()
	{
		return false;
	}

	std::filesystem::path ChooseImage()
	{
		return {};
	}

	bool MoveToTrash(const std::filesystem::path& file)
	{
		std::error_code error;
		return std::filesystem::remove_all(file, error) > 0;
	}

	bool SetIconResources(const std::filesystem::path& /*executable*/, const std::string& /*directory*/, const std::vector<std::string>& /*images*/, int /*firstId*/)
	{
		return true;
	}

	void OpenFolder(const std::filesystem::path& folder)
	{
		std::cout << "Folder: " << folder.u8string() << std::endl;
	}

	int Run(const std::string& program, const std::string& arguments, const std::filesystem::path& log)
	{
		return std::system(("\"" + program + "\" " + arguments + " > \"" + log.u8string() + "\" 2>&1").c_str());
	}
}
