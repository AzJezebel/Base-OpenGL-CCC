#pragma once

#include "Resources/Pixels.h"

#include <filesystem>
#include <string>
#include <vector>

namespace Export
{
	// One size of an icon, as it is stored in a .ico file or in a .exe
	struct IconImage
	{
		int m_size = 0; // pixels
		std::string m_bytes;
	};
	std::vector<IconImage> MakeIconImages(const Resources::Pixels& icon);

	// List of the images in the format of Windows. In a .exe "firstId" is the number of the first one.
	// In a .ico file it is followed by the images: use firstId = 0.
	std::string MakeIconDirectory(const std::vector<IconImage>& images, int firstId);

	// Puts the icon in a .exe, before anything is added at its end. Does nothing outside of Windows.
	// Throws std::exception if it is not possible.
	void SetProgramIcon(const std::filesystem::path& executable, const Resources::Pixels& icon);
}
