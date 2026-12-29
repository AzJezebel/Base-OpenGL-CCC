#include "Gameplay/GameSimulation.h"

#include <algorithm>

namespace Gameplay
{
	void GameSimulation::ApplySettings(const Resources::Scene& scene, LowRenderer::Camera& camera)
	{
		m_player.m_settings = scene.m_settings.m_movement;
		m_cameraEffects.m_settings = scene.m_settings.m_camera;
		camera.m_fov = scene.m_settings.m_fov;
	}

	void GameSimulation::Restart(const Resources::Scene& scene, const std::string& sceneFile, LowRenderer::Camera& camera)
	{
		ApplySettings(scene, camera);
		m_showroom.Open(sceneFile);
		m_styles = LoadRoomStyles(scene);
		m_session.Start(scene, &m_showroom);
		camera.SetRotation(scene.m_spawnYaw, 0.f);
		Respawn(camera);
	}

	void GameSimulation::Respawn(LowRenderer::Camera& camera)
	{
		m_player.Teleport(m_session.GetRespawnPosition());
		m_cameraEffects.Reset();
		m_tickTime = 0.f;
		m_lastTickYaw = camera.GetYaw();
		m_jumpPressed = false;

		camera.SetPosition(m_player.GetEyePosition(1.f));
		camera.SetViewOffset(m_cameraEffects.GetOffset());
	}

	void GameSimulation::Stop(LowRenderer::Camera& camera)
	{
		m_session.Stop();
		m_showroom.Close();
		camera.SetViewOffset({});
	}

	void GameSimulation::Update(const Physics::PlayerInput& frameInput, const Resources::Scene& scene, LowRenderer::Camera& camera, float dt)
	{
		ApplySettings(scene, camera); // they can change at any time in the panels

		Physics::PlayerInput input = frameInput;
		m_jumpPressed = m_jumpPressed || frameInput.m_jumpPressed;

		m_session.Update(scene, m_player.GetBounds(), camera.GetPosition(), camera.GetFront(), dt);

		m_player.m_speedBonus = m_session.GetSpeedBonus();

		// Rebuilt every frame, so doors and objects moved in the panel stay solid
		scene.BuildCollision(m_world, &m_session.GetLevel());

		// Runs as many ticks as the frame lasted. After a freeze, the lost time is skipped.
		const float tickDuration = 1.f / static_cast<float>(scene.m_settings.m_tickRate);
		m_tickTime += std::min(dt, 0.1f);
		const int tickCount = static_cast<int>(m_tickTime / tickDuration);

		const float startYaw = m_lastTickYaw;
		for (int i = 1; i <= tickCount; ++i)
		{
			// The mouse is read once per frame: spread the turn over the ticks for smooth air strafes
			const float progress = static_cast<float>(i) / static_cast<float>(tickCount);
			input.m_yaw = glm::mix(startYaw, camera.GetYaw(), progress);
			input.m_jumpPressed = m_jumpPressed;
			m_jumpPressed = false;

			m_player.Tick(input, m_world, tickDuration);

			m_lastTickYaw = input.m_yaw;
			m_tickTime -= tickDuration;

			if (m_session.Touch(scene, m_player.GetBounds()) || m_player.GetPosition().y < scene.m_killHeight)
			{
				Respawn(camera);
				break;
			}
		}

		camera.SetPosition(m_player.GetEyePosition(std::clamp(m_tickTime / tickDuration, 0.f, 1.f)));

		LowRenderer::CameraEffectsInput effects;
		effects.m_speed = m_player.GetHorizontalSpeed();
		effects.m_sideSpeed = glm::dot(m_player.GetVelocity(), camera.GetRight());
		effects.m_maxSpeed = m_player.GetRunSpeed();
		effects.m_landingSpeed = m_player.ConsumeLandingSpeed();
		effects.m_grounded = m_player.IsGrounded();
		effects.m_sprinting = m_player.IsSprinting();
		m_cameraEffects.Update(effects, dt);
		camera.SetViewOffset(m_cameraEffects.GetOffset());
	}
}
