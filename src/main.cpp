#include "App.h"

#include "Core/Paths.h"

#include <fstream>
#include <iostream>

int main()
{
	// An exported game has no console: its messages go to a file in the temporary folder of the computer
	std::ofstream log;
	std::streambuf* const consoleOut = std::cout.rdbuf();
	std::streambuf* const consoleErr = std::cerr.rdbuf();
	if (Core::IsStandalone())
	{
		log.open(Core::GetLogFile());
		std::cout.rdbuf(log.rdbuf());
		std::cerr.rdbuf(log.rdbuf());
	}

	int result = 0;
	{
		App app;
		result = app.Run();
	}

	std::cout.rdbuf(consoleOut);
	std::cerr.rdbuf(consoleErr);
	return result;
}
