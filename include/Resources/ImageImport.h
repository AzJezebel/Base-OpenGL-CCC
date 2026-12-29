#pragma once

#include "Resources/Pixels.h"

#include <filesystem>
#include <string>

namespace Resources
{
	constexpr int MAX_IMAGE_SIZE = 2048; // pixels, longest side of an imported image

	// Copies an image (png, jpg, jpeg, bmp) into a folder, ready to be loaded quickly.
	//   - photos turned by a camera or a phone are put upright
	//   - images bigger than MAX_IMAGE_SIZE are reduced. The original file is never changed.
	// Returns the name of the copy. Throws std::exception with a readable message if it is not possible.
	std::string ImportImage(const std::filesystem::path& source, const std::filesystem::path& folder);

	// ---- Icon of a program ----
	constexpr int ICON_SIZE = 256;
	Pixels LoadIcon(const std::filesystem::path& source); // ICON_SIZE, transparent around if it is not a square. Same exceptions.
	Pixels ResizeIcon(const Pixels& image, int size);
	std::string EncodePng(const Pixels& pixels);
}
