#include "Physics/AABB.h"

#include <algorithm>
#include <limits>
#include <utility>

namespace Physics
{
	bool AABB::Raycast(const glm::vec3& origin, const glm::vec3& direction, float& distance) const
	{
		float enter = 0.f;
		float exit = std::numeric_limits<float>::max();
		bool inside = true;

		for (int axis = 0; axis < 3; ++axis)
		{
			const bool outside = origin[axis] < m_min[axis] || origin[axis] > m_max[axis];
			if (outside)
				inside = false;

			if (direction[axis] == 0.f)
			{
				if (outside)
					return false;
				continue;
			}

			float first = (m_min[axis] - origin[axis]) / direction[axis];
			float last = (m_max[axis] - origin[axis]) / direction[axis];
			if (first > last)
				std::swap(first, last);

			enter = std::max(enter, first);
			exit = std::min(exit, last);
		}

		distance = enter;
		return !inside && enter <= exit;
	}

	AABB AABB::Transformed(const glm::mat4& matrix) const
	{
		AABB result;
		result.m_min = glm::vec3(std::numeric_limits<float>::max());
		result.m_max = glm::vec3(std::numeric_limits<float>::lowest());

		for (int corner = 0; corner < 8; ++corner)
		{
			const glm::vec3 local(
				(corner & 1) ? m_max.x : m_min.x,
				(corner & 2) ? m_max.y : m_min.y,
				(corner & 4) ? m_max.z : m_min.z);
			const glm::vec3 world(matrix * glm::vec4(local, 1.f));

			result.m_min = glm::min(result.m_min, world);
			result.m_max = glm::max(result.m_max, world);
		}

		return result;
	}
}
