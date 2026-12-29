#pragma once

#include "LowRenderer/Camera.h"

#include <utility>
#include <vector>

namespace LowRenderer
{
	struct CameraEffectsSettings
	{
		bool m_enabled = true;
		float m_landingDip = 0.2f;      // how much of the fall speed is given to the spring
		float m_bobHeight = 0.015f;     // meters
		float m_bobStride = 3.4f;       // meters for two steps
		float m_strafeRoll = 1.5f;      // degrees at full speed
		float m_speedFov = 10.f;        // degrees added at twice the running speed
		float m_sprintFov = 10.f;       // degrees added while sprinting, even if m_enabled is false
	};

	// What the effects need to know about the player this frame
	struct CameraEffectsInput
	{
		float m_speed = 0.f;            // horizontal
		float m_sideSpeed = 0.f;        // to the right of the view
		float m_maxSpeed = 1.f;         // of the run, or of the sprint
		float m_landingSpeed = 0.f;     // 0 when there was no landing
		bool m_grounded = false;
		bool m_sprinting = false;
	};

	// A foot that touches the ground
	struct Step
	{
		float m_speed = 0.f;   // of the player
		float m_landing = 0.f; // speed of the fall, 0 for a normal step
	};

	// Small movements added on top of the eye position.
	// They never change where the center of the screen points: aiming stays exact.
	class CameraEffects
	{
	public:
		void Reset();
		void Update(const CameraEffectsInput& input, float dt);

		const ViewOffset& GetOffset() const { return m_offset; }

		// The steps since the last call, even if the camera does not move. A step is when the head is at its lowest point.
		std::vector<Step> TakeSteps() { return std::exchange(m_steps, {}); }
		float m_stepLead = 0.f; // announces them this many seconds before

		CameraEffectsSettings m_settings;

	private:
		void UpdateSteps(const CameraEffectsInput& input, float dt);

		ViewOffset m_offset;

		float m_dip = 0.f;
		float m_dipVelocity = 0.f;
		float m_bobPhase = 0.f;  // one turn is two steps
		float m_stepPhase = 0.f; // the same, in advance of m_stepLead
		float m_stepWait = 0.f;  // seconds before another step can be heard
		std::vector<Step> m_steps;
		float m_bobBlend = 0.f;
		float m_fastFov = 0.f;   // the two parts of ViewOffset::m_fov
		float m_sprintFov = 0.f;
	};
}
