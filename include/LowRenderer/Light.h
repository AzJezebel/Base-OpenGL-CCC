#pragma once

#include <glm/glm.hpp>

namespace LowRenderer
{
	// Directional light (like the sun)
	struct Light
	{
		glm::vec3 m_direction{ -0.5f, -1.f, -0.6f };
		glm::vec3 m_color{ 1.f, 1.f, 1.f };
		float m_ambient = 0.25f;
		float m_diffuse = 0.8f;
		float m_specular = 0.4f;
	};
}
