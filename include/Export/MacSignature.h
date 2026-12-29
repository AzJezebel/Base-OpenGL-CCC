#pragma once

#include <map>
#include <string>

namespace Export
{
	// A Mac only opens an app when its signature matches its files. The program from GitHub is already signed, but the
	// signature also holds a hash of two files of the app, which are different for each game: they are replaced here.
	// It is an "ad hoc" signature: valid, but it does not say who made the game.

	// Length of the identifier in the program, which must not change
	constexpr char MAC_IDENTIFIER[] = "com.baseopengl.game-00000000";

	// Content of Contents/_CodeSignature/CodeResources. "resources": path inside Contents -> content.
	std::string MakeCodeResources(const std::map<std::string, std::string>& resources);

	// "program": the whole file, changed in place. Throws std::exception if it is not a signed program of a Mac.
	void UpdateSignature(std::string& program, const std::string& identifier, const std::string& infoPlist, const std::string& codeResources);

	std::string Sha256(const std::string& bytes); // 32 bytes
}
