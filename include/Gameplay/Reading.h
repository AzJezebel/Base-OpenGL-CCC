#pragma once

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace Gameplay
{
	// Transparent frame with a text about an object: titles of a shelf, name of a painting...
	struct Reading
	{
		std::string m_title;
		std::vector<std::string> m_lines;
		std::string m_emptyText; // instead of the lines if there are none
		std::string m_prompt;    // what the use key does, empty: the player can only read

		// 0: shown while the player looks at the object. Otherwise shown when the player is closer than
		// this (meters), next to the object.
		float m_range = 0.f;
		glm::vec3 m_place{ 0.f }; // middle of the bottom side, in the world, with m_range
		float m_side = 0.f;       // meters to the right of the place, as the player sees it
	};
}
