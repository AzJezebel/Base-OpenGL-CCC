#include "Physics/Transform.h"

#include <glm/gtc/matrix_transform.hpp>

namespace Physics
{
	glm::mat4 Transform::GetMatrix() const
	{
		glm::mat4 matrix(1.f);

		matrix = glm::translate(matrix, m_position);
		matrix = glm::rotate(matrix, glm::radians(m_rotation.y), { 0.f, 1.f, 0.f });
		matrix = glm::rotate(matrix, glm::radians(m_rotation.x), { 1.f, 0.f, 0.f });
		matrix = glm::rotate(matrix, glm::radians(m_rotation.z), { 0.f, 0.f, 1.f });
		matrix = glm::scale(matrix, m_scale);

		return matrix;
	}
}
