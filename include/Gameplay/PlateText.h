#pragma once

#include "Resources/Texture.h"

#include <memory>
#include <string>
#include <vector>

namespace Gameplay
{
	// The texture of a plate: resources/models/nameplate.png, with this name engraved in the middle
	std::shared_ptr<Resources::Texture> CreatePlate(const std::string& name);

	// Read by CreatePlate, relative to resources/, for the export
	std::vector<std::string> GetPlateFiles();
}
