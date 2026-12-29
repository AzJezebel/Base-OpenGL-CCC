#include "LowRenderer/CameraEffects.h"

#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <cmath>

namespace LowRenderer
{
	static constexpr float DIP_STIFFNESS = 180.f;
	static constexpr float DIP_DAMPING = 21.f;
	static constexpr float MAX_DIP = 0.25f;
	static constexpr float MAX_BOB_SPEED = 9.f; // m/s, above it the steps are longer: faster ones would shake the view
	static constexpr float FAST_BOB = 0.3f;     // part of the speed above MAX_BOB_SPEED that still makes them faster

	// The head is at its lowest point at LOWEST, and half a turn later
	static constexpr float LOWEST = 0.75f * glm::pi<float>();

	// Moves "value" towards "target", at the same speed whatever the FPS
	static float Smooth(float value, float target, float speed, float dt)
	{
		return target + (value - target) * std::exp(-speed * dt);
	}

	void CameraEffects::Reset()
	{
		m_offset = ViewOffset();
		m_steps.clear();
		m_dip = 0.f;
		m_dipVelocity = 0.f;
		m_bobPhase = 0.f;
		m_stepPhase = 0.f;
		m_bobBlend = 0.f;
		m_fastFov = 0.f;
		m_sprintFov = 0.f;
	}

	void CameraEffects::UpdateSteps(const CameraEffectsInput& input, float dt)
	{
		static constexpr float PI = glm::pi<float>();
		static constexpr float SHORTEST_WAIT = 0.12f; // a landing and a step at the same time are one sound
		const float runRatio = std::min(input.m_speed / std::max(input.m_maxSpeed, 0.01f), 1.f);

		m_bobBlend = Smooth(m_bobBlend, input.m_grounded ? runRatio : 0.f, 10.f, dt);

		// Follows the distance travelled
		const float speed = std::min(input.m_speed, MAX_BOB_SPEED) + std::max(input.m_speed - MAX_BOB_SPEED, 0.f) * FAST_BOB;
		const float turnSpeed = speed * 2.f * PI / std::max(m_settings.m_bobStride, 0.1f);
		if (input.m_speed < 0.1f && m_bobBlend < 0.02f)
		{
			// Still: the first step will come soon after the start
			m_bobPhase = LOWEST - 0.45f * PI;
			m_stepPhase = m_bobPhase;
		}
		m_bobPhase += turnSpeed * dt;

		// Never goes back, or slowing down would repeat a step
		const float before = m_stepPhase;
		m_stepPhase = std::max(m_stepPhase, m_bobPhase + turnSpeed * m_stepLead);
		const bool isStep = std::floor((m_stepPhase - LOWEST) / PI) > std::floor((before - LOWEST) / PI);
		if (m_bobPhase > 2.f * PI)
		{
			m_bobPhase -= 2.f * PI;
			m_stepPhase -= 2.f * PI;
		}

		m_stepWait -= dt;
		if (m_stepWait > 0.f)
			return;
		if (input.m_landingSpeed > 2.f)
			m_steps.push_back({ input.m_speed, input.m_landingSpeed });
		else if (isStep && input.m_grounded && input.m_speed > 0.4f)
			m_steps.push_back({ input.m_speed, 0.f });
		else
			return;
		m_stepWait = SHORTEST_WAIT;
	}

	void CameraEffects::Update(const CameraEffectsInput& input, float dt)
	{
		dt = std::min(dt, 0.05f); // keeps the spring stable during a freeze
		const float speedRatio = input.m_speed / std::max(input.m_maxSpeed, 0.01f);

		// Wider view during a sprint. It follows the speed: nothing against a wall.
		const float sprint = input.m_sprinting ? std::min(speedRatio, 1.f) : 0.f;
		const float sprintFov = Smooth(m_sprintFov, sprint * m_settings.m_sprintFov, 8.f, dt);

		UpdateSteps(input, dt);

		if (!m_settings.m_enabled)
		{
			m_offset = ViewOffset();
			m_dip = 0.f;
			m_dipVelocity = 0.f;
			m_fastFov = 0.f;
			m_sprintFov = sprintFov;
			m_offset.m_fov = sprintFov;
			return;
		}
		m_sprintFov = sprintFov;

		// Landing: a spring pushed down once
		m_dipVelocity -= input.m_landingSpeed * m_settings.m_landingDip;
		m_dipVelocity += (-DIP_STIFFNESS * m_dip - DIP_DAMPING * m_dipVelocity) * dt;
		m_dip = std::clamp(m_dip + m_dipVelocity * dt, -MAX_DIP, MAX_DIP);

		// Steps, they fade out in the air
		const float bob = m_settings.m_bobHeight * m_bobBlend;
		m_offset.m_up = m_dip + std::sin(m_bobPhase * 2.f) * bob;
		m_offset.m_right = std::cos(m_bobPhase) * bob * 0.5f;

		// Lean into the strafe
		const float side = std::clamp(input.m_sideSpeed / std::max(input.m_maxSpeed, 0.01f), -1.f, 1.f);
		m_offset.m_roll = Smooth(m_offset.m_roll, side * m_settings.m_strafeRoll, 8.f, dt);

		// Wider view above the running speed (bunny hopping)
		const float extraSpeed = std::clamp(speedRatio - 1.f, 0.f, 1.f);
		m_fastFov = Smooth(m_fastFov, extraSpeed * m_settings.m_speedFov, 5.f, dt);
		m_offset.m_fov = m_fastFov + m_sprintFov;
	}
}
