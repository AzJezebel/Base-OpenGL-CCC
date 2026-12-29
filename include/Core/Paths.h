#pragma once

#include <filesystem>
#include <string>

namespace Core
{
	// True in an exported game: its files are inside the .exe, see Core::Pack
	bool IsStandalone();

	// The project, or the folder of the .exe of an exported game
	std::filesystem::path GetRootDir();

	// What the game is made of. In an exported game they are inside the .exe: read them with Core::ReadFile.
	std::filesystem::path GetResourcesDir();
	std::filesystem::path GetGameFile();     // game.json, only in an exported game
	std::filesystem::path GetIconFile();     // icon.png, only in an exported game that has one
	std::filesystem::path GetDefaultsDir();  // only in an exported game: the museum, the controls and the volume of a new player
	std::filesystem::path GetLicensesFile(); // of the libraries

	// What the person makes and changes
	std::filesystem::path GetSettingsDir();
	std::filesystem::path GetSaveDir(const std::string& level); // in an exported game: the "resources" folder next to the .exe
	std::filesystem::path GetLogFile();      // only in an exported game

	std::filesystem::path GetExportsDir();
	std::filesystem::path GetPresetsDir();  // saved from the panels, to use in any level

	// For the names typed in the editor, without extension
	bool IsValidFileName(const std::string& name);
	constexpr const char* FILE_NAME_RULE = "without \\ / : * ? \" < > | and without a final dot or space";
}
