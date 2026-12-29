#pragma once

#include <glm/glm.hpp>

namespace LowRenderer
{
	// Spotlight of an object: torch, ceiling light... It does not make shadows.
	struct Lamp
	{
		// Same value in VertexShader.glsl and FragmentShader.glsl. If a level has more, the closest ones are used.
		static constexpr int MAX_COUNT = 48;

		glm::vec3 m_position{ 0.f };
		glm::vec3 m_direction{ 0.f, -1.f, 0.f };
		glm::vec3 m_color{ 1.f };   // already multiplied with the intensity
		float m_range = 10.f;       // meters, no light further
		float m_angle = 90.f;       // degrees, of the whole cone. The edge is soft.
	};
}
