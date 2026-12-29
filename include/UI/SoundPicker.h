#pragma once

#include <string>

namespace UI
{
	// List of the files in resources/sounds. "file" is empty for no sound.
	void DrawSoundPicker(const char* label, std::string& file);
}
