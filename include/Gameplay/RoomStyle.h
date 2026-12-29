#pragma once

#include <map>
#include <string>
#include <vector>

namespace Resources { class Scene; }

namespace Gameplay
{
	// Textures of the game that look good together, chosen in one click by the player.
	// Read from the styles.json next to the textures given in CustomImage::m_choices.
	struct RoomStyle
	{
		std::string m_name;
		std::map<std::string, std::string> m_images; // slot -> file in resources/
	};

	std::vector<RoomStyle> LoadRoomStyles(const Resources::Scene& scene);

	// The textures the player can choose, and the styles.json. Relative to resources/, for the export.
	std::vector<std::string> FindChoiceFiles(const Resources::Scene& scene);
}
