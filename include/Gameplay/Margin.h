#pragma once

#include "Resources/Texture.h"

#include <glm/glm.hpp>

#include <memory>
#include <string>

namespace Gameplay
{
	// The board around a painting, chosen by the player. As text in the save: "normal", "edges" or a color "#ffcc00".
	struct Margin
	{
		enum class Kind
		{
			NORMAL, // the color of the object in the level
			COLOR,  // one color
			EDGES   // continues the colors at the edges of the image
		};

		Kind m_kind = Kind::NORMAL;
		glm::vec3 m_color{ 1.f }; // only for COLOR

		static Margin FromText(const std::string& text); // NORMAL if it is not valid
		std::string ToText() const;
	};

	// "image" can be nullptr. "inside": part of the board covered by the image, from 0 to 1 on each axis.
	// Returns nullptr for the normal board.
	std::shared_ptr<Resources::Texture> CreateMargin(const Margin& margin, const Resources::Texture* image, const glm::vec2& inside);
}
