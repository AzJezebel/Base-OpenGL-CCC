#pragma once

#include <glm/glm.hpp>

namespace LowRenderer
{
	// Light around the player for a short time, drawn by HaloRenderer
	struct Halo
	{
		enum class Shape
		{
			PILLAR, // concave tube, thinner in the middle
			CONCAVE, // the same, but its curve is also visible from inside
			CUP,    // opens like a flower
			SPIRAL, // concave tube made of ribbons that turn
			RINGS   // the first version
		};

		Shape m_shape = Shape::PILLAR;
		glm::vec3 m_color{ 1.f, 0.78f, 0.3f };
		float m_time = 0.f;     // seconds since the start
		float m_duration = 0.f; // completely faded after this

		float GetStrength() const // 0 to 1
		{
			if (m_time >= m_duration)
				return 0.f;
			const float appear = glm::smoothstep(0.f, 0.25f, m_time);
			return appear * (1.f - glm::smoothstep(m_duration * 0.45f, m_duration, m_time));
		}
	};
}
