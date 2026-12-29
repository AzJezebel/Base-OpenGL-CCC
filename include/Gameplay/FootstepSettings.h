#pragma once

#include <string>

namespace Gameplay
{
	struct FootstepSettings
	{
		std::string m_file = "sounds/Walk_on_wood.mp3"; // one step, or several with a silence between them. Empty: none
		float m_volume = 0.5f;
		float m_pitchVariation = 0.05f; // each step is a little different
		bool m_followSpeed = true;      // quieter while walking slowly, louder during a sprint or a blessing
	};
}
