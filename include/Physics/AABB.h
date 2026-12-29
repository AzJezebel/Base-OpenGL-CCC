#pragma once

#include <glm/glm.hpp>

namespace Physics
{
	// Axis-aligned box
	struct AABB
	{
		glm::vec3 m_min{ 0.f };
		glm::vec3 m_max{ 0.f };

		bool Overlaps(const AABB& other) const
		{
			return glm::all(glm::lessThan(m_min, other.m_max)) && glm::all(glm::greaterThan(m_max, other.m_min));
		}

		AABB Expanded(const glm::vec3& amount) const { return { m_min - amount, m_max + amount }; }

		// "direction" must have a length of 1. False from inside the box.
		bool Raycast(const glm::vec3& origin, const glm::vec3& direction, float& distance) const;

		// Smallest axis-aligned box around this one once transformed
		AABB Transformed(const glm::mat4& matrix) const;
	};
}
