// Used by .github/workflows/mac.yml: makes a game with the level of the repository, like the export of the editor does on
// Windows, so that macOS can say if it accepts the app.
//
// mac_check <mac program> <resources folder> <scene> <title> <result.zip>

#include "Core/Files.h"
#include "Export/MacApp.h"

#include <exception>
#include <iostream>
#include <string>

int main(int count, char** arguments)
{
	if (count != 6)
		return 2;

	try
	{
		Export::MacApp app;
		app.m_program = std::filesystem::u8path(arguments[1]);
		app.m_title = arguments[4];

		const std::filesystem::path resources = std::filesystem::u8path(arguments[2]);
		for (const std::filesystem::path& file : Core::FindFiles(resources))
			app.m_files["resources/" + file.lexically_relative(resources).generic_u8string()] = Core::ReadFile(file).value();
		app.m_files["game.json"] = std::string("{ \"version\": 1, \"title\": \"") + app.m_title + "\", \"scene\": \"" + arguments[3] + "\" }";

		Export::WriteMacApp(app, std::filesystem::u8path(arguments[5]));
		return 0;
	}
	catch (const std::exception& error)
	{
		std::cerr << error.what() << std::endl;
		return 1;
	}
}
