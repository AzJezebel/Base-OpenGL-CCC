#pragma once

#include <filesystem>
#include <string>
#include <vector>

// The few things that depend on the operating system. There is one file for each of them in src/Core/Platform:
// nothing else in the project includes the headers of Windows or macOS.
namespace Core::Platform
{
	std::filesystem::path GetExecutablePath();

	// In an exported game
	std::filesystem::path GetPackFile();  // its files, see Core::Pack. The program itself, except on a Mac.
	std::filesystem::path GetPlayerDir(); // what the player makes

	// Full screen is a window as big as the screen. A Mac still draws its menu bar and its Dock above it: this hides them
	// while the program is in front. Elsewhere it does nothing.
	void SetFullscreen(bool fullscreen);

	// Message box, for errors in a game without console
	void ShowError(const std::string& message);

	// Window to choose an image. Empty if it was cancelled, or if the system has none.
	std::filesystem::path ChooseImage();
	bool HasFileWindow();

	// To the recycle bin. On Linux the file is deleted.
	bool MoveToTrash(const std::filesystem::path& file);

	// Replaces the icon of a .exe that is not running. "directory" and "images" are in the format of Windows, see
	// Export::SetProgramIcon. Elsewhere it does nothing. Returns false if it failed.
	bool SetIconResources(const std::filesystem::path& executable, const std::string& directory, const std::vector<std::string>& images, int firstId);

	void OpenFolder(const std::filesystem::path& folder);

	// Runs a program and waits for its end. Its messages go to the log file. Returns its exit code, 0 for a success.
	int Run(const std::string& program, const std::string& arguments, const std::filesystem::path& log);
}
