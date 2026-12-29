#pragma once

#include "Physics/AABB.h"

#include <vector>

namespace Physics
{
	struct SweepHit
	{
		bool m_hit = false;
		float m_fraction = 1.f; // part of the movement done before the hit
		glm::vec3 m_normal{ 0.f };
	};

	// All the solid boxes of the level
	class CollisionWorld
	{
	public:
		void Clear() { m_boxes.clear(); }
		void Add(const AABB& box) { m_boxes.push_back(box); }

		// Moves a box along "delta" and returns the first obstacle
		SweepHit Sweep(const AABB& box, const glm::vec3& delta) const;

		// Shortest push that gets the box out of the solids it is inside of. False if it is free.
		bool FindPushOut(const AABB& box, glm::vec3& push) const;

		// Distance kept from surfaces, so rounding errors never put a box inside a wall
		static constexpr float SKIN = 0.001f;

	private:
		std::vector<AABB> m_boxes;
	};
}
