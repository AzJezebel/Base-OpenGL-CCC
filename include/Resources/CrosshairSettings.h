#pragma once

#include <glm/glm.hpp>

namespace Resources
{
	// Mark in the middle of the screen. The sizes are for a screen of 1080 lines.
	struct CrosshairSettings
	{
		enum class Shape
		{
			DOT,
			CROSS,
			CIRCLE,
			NONE
		};
		static constexpr const char* SHAPE_IDS[] = { "dot", "cross", "circle", "none" }; // in the files, same order

		Shape m_shape = Shape::DOT;
		float m_size = 5.f;      // pixels, from one side to the other
		float m_thickness = 2.f; // of the lines
		float m_gap = 8.f;       // empty middle of the cross
		glm::vec3 m_color{ 1.f };
		float m_opacity = 0.6f;
		bool m_outline = true;   // thin and dark, to see it on a white wall
	};
}
