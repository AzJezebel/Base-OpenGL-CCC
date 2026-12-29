#pragma once

#include "Audio/AudioManager.h"

#include <glm/glm.hpp>

#include <random>
#include <vector>

namespace LowRenderer { class Camera; }
namespace Resources { class Scene; }

namespace Gameplay
{
	class GameSimulation;

	// What is heard during a game: the sounds of the objects, and the steps of the player
	class GameAudio
	{
	public:
		explicit GameAudio(Audio::AudioManager& audio) : m_audio(audio) {}

		void Update(GameSimulation& game, const Resources::Scene& scene, const LowRenderer::Camera& camera, float dt); // after the game
		void Stop();

	private:
		struct ObjectSound
		{
			unsigned int m_object = 0;
			Audio::VoiceId m_voice = 0;
			float m_volume = 1.f;
			float m_distance = 0.f;
			float m_timeLeft = 0.f; // 0: until its end
			glm::vec3 m_position{ 0.f };
		};

		void UpdateObjects(GameSimulation& game, const LowRenderer::Camera& camera, float dt);
		void UpdateSteps(GameSimulation& game, const Resources::Scene& scene);

		Audio::AudioManager& m_audio;
		std::vector<ObjectSound> m_sounds;
		std::mt19937 m_random{ 1 };
		size_t m_lastStep = 0; // position in the hits of the file
	};
}
