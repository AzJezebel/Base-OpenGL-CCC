#include "Physics/CollisionWorld.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Physics
{
	// Overlaps smaller than this are only contacts, not "stuck inside"
	static constexpr float CONTACT_DEPTH = 0.005f;

	// Smallest way out of "solid" for a point inside it
	static float GetExit(const AABB& solid, const glm::vec3& point, glm::vec3& normal)
	{
		float depth = std::numeric_limits<float>::max();

		for (int axis = 0; axis < 3; ++axis)
		{
			const float toMin = point[axis] - solid.m_min[axis];
			const float toMax = solid.m_max[axis] - point[axis];

			if (std::min(toMin, toMax) < depth)
			{
				depth = std::min(toMin, toMax);
				normal = glm::vec3(0.f);
				normal[axis] = toMin < toMax ? -1.f : 1.f;
			}
		}

		return depth;
	}

	SweepHit CollisionWorld::Sweep(const AABB& box, const glm::vec3& delta) const
	{
		SweepHit result;

		const glm::vec3 center = (box.m_min + box.m_max) * 0.5f;
		const glm::vec3 halfSize = (box.m_max - box.m_min) * 0.5f;
		const AABB path = AABB{ glm::min(box.m_min, box.m_min + delta), glm::max(box.m_max, box.m_max + delta) }.Expanded(glm::vec3(SKIN));

		for (const AABB& obstacle : m_boxes)
		{
			if (!path.Overlaps(obstacle))
				continue;

			// A box against a box is the same as a point against a bigger box
			const AABB solid = obstacle.Expanded(halfSize);

			if (glm::all(glm::greaterThan(center, solid.m_min)) && glm::all(glm::lessThan(center, solid.m_max)))
			{
				glm::vec3 normal;
				const float depth = GetExit(solid, center, normal);

				// Really inside: do not block, FindPushOut handles it
				if (depth < CONTACT_DEPTH && glm::dot(delta, normal) < 0.f)
					return { true, 0.f, normal };
				continue;
			}

			// Ray against box, one axis at a time
			float enter = -std::numeric_limits<float>::max();
			float exit = std::numeric_limits<float>::max();
			int enterAxis = -1;
			bool missed = false;

			for (int axis = 0; axis < 3; ++axis)
			{
				if (std::abs(delta[axis]) < 1e-9f)
				{
					if (center[axis] <= solid.m_min[axis] || center[axis] >= solid.m_max[axis])
						missed = true;
					continue;
				}

				float first = (solid.m_min[axis] - center[axis]) / delta[axis];
				float last = (solid.m_max[axis] - center[axis]) / delta[axis];
				if (first > last)
					std::swap(first, last);

				if (first > enter)
				{
					enter = first;
					enterAxis = axis;
				}
				exit = std::min(exit, last);
			}

			if (missed || enterAxis < 0 || enter >= exit || enter < 0.f || enter > 1.f)
				continue;

			// Stop just before the surface
			const float fraction = std::max(enter - SKIN / std::abs(delta[enterAxis]), 0.f);
			if (!result.m_hit || fraction < result.m_fraction)
			{
				result.m_hit = true;
				result.m_fraction = fraction;
				result.m_normal = glm::vec3(0.f);
				result.m_normal[enterAxis] = delta[enterAxis] > 0.f ? -1.f : 1.f;
			}
		}

		return result;
	}

	bool CollisionWorld::FindPushOut(const AABB& box, glm::vec3& push) const
	{
		const glm::vec3 center = (box.m_min + box.m_max) * 0.5f;
		const glm::vec3 halfSize = (box.m_max - box.m_min) * 0.5f;

		for (const AABB& obstacle : m_boxes)
		{
			if (!box.Overlaps(obstacle))
				continue;

			glm::vec3 normal;
			const float depth = GetExit(obstacle.Expanded(halfSize), center, normal);
			if (depth >= CONTACT_DEPTH)
			{
				push = normal * (depth + SKIN);
				return true;
			}
		}

		return false;
	}
}
