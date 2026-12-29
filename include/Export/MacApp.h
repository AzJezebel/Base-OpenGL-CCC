#pragma once

#include <filesystem>
#include <map>
#include <string>

namespace Export
{
	// A game for a Mac, made from any computer:
	//   Name.app/Contents/MacOS/Name           the program, compiled once by GitHub (see .github/workflows/mac.yml)
	//   Name.app/Contents/Resources/game.pack  the level and its files, see Core::Pack
	struct MacApp
	{
		std::string m_title;
		std::filesystem::path m_program;
		std::map<std::string, std::string> m_files; // path inside the pack -> content
		std::map<int, std::string> m_icon;          // size in pixels -> .png. Empty: the default icon.
	};

	// Sizes that can be in m_icon
	constexpr int MAC_ICON_SIZES[] = { 16, 32, 64, 128, 256 };

	// Writes the .app in a .zip. Throws std::exception if it is not possible.
	void WriteMacApp(const MacApp& app, const std::filesystem::path& zip);
}
