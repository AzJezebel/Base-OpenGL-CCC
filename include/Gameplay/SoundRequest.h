#pragma once

#include <glm/glm.hpp>

#include <string>

namespace Gameplay
{
	// What a behaviour wants to be heard, see GameSession::PlaySound
	struct SoundRequest
	{
		std::string m_file; // in resources/, empty: stops the sound of the object
		float m_volume = 1.f;
		float m_pitch = 1.f;
		bool m_loop = false;
		bool m_skipSilence = false; // heard at once, even if the file starts with a silence
		float m_duration = 0.f;     // seconds before it fades, 0: until its end
		float m_distance = 0.f;     // meters: silent further than this. 0: the same everywhere
		glm::vec3 m_position{ 0.f };
		unsigned int m_object = 0;  // one sound at a time for each object
	};
}
