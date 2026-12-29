#pragma once

#include <glm/glm.hpp>

namespace Physics
{
	struct Transform
	{
		glm::vec3 m_position{ 0.f };
		glm::vec3 m_rotation{ 0.f }; // Euler angles, in degrees
		glm::vec3 m_scale{ 1.f };

		// Scale first, then rotation, then translation
		glm::mat4 GetMatrix() const;
	};
}
