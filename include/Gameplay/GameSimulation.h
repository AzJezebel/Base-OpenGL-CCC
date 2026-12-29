#pragma once

#include "Gameplay/GameSession.h"
#include "Gameplay/RoomStyle.h"
#include "Gameplay/Showroom.h"
#include "LowRenderer/Camera.h"
#include "LowRenderer/CameraEffects.h"
#include "Physics/CharacterController.h"
#include "Physics/CollisionWorld.h"

#include <vector>

namespace Gameplay
{
	// The player in the level: runs the physics at a fixed rate and moves the camera.
	// It knows nothing about keys or menus. The feel comes from Scene::m_settings.
	class GameSimulation
	{
	public:
		// Everything back to its place. "sceneFile" gives the name of the folder for what the player makes.
		void Restart(const Resources::Scene& scene, const std::string& sceneFile, LowRenderer::Camera& camera);
		void Respawn(LowRenderer::Camera& camera);                                // at the last checkpoint
		void Stop(LowRenderer::Camera& camera);

		// m_yaw of the input is ignored: the camera gives it
		void Update(const Physics::PlayerInput& input, const Resources::Scene& scene, LowRenderer::Camera& camera, float dt);

		GameSession m_session;
		Showroom m_showroom;
		std::vector<RoomStyle> m_styles; // offered by the level
		Physics::CharacterController m_player;
		LowRenderer::CameraEffects m_cameraEffects;

	private:
		void ApplySettings(const Resources::Scene& scene, LowRenderer::Camera& camera);

		Physics::CollisionWorld m_world;
		bool m_jumpPressed = false; // kept until a tick uses it
		float m_tickTime = 0.f;     // time not simulated yet
		float m_lastTickYaw = 0.f;
	};
}
