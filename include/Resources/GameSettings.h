#pragma once

#include "Gameplay/FootstepSettings.h"
#include "LowRenderer/CameraEffects.h"
#include "LowRenderer/RetroSettings.h"
#include "Physics/CharacterController.h"
#include "Resources/CrosshairSettings.h"

namespace Resources
{
	// The feel and the look of a level. Saved inside its scene file.
	struct GameSettings
	{
		Physics::MovementSettings m_movement;
		int m_tickRate = 128;
		float m_fov = 74.f; // vertical, 74 is 90 in CS:GO
		bool m_showSpeed = true; // on the screen, while playing
		CrosshairSettings m_crosshair;
		Gameplay::FootstepSettings m_footsteps;
		LowRenderer::CameraEffectsSettings m_camera;
		LowRenderer::RetroSettings m_retro;

		// Brings back the values that would freeze or break the game, for files edited by hand
		void Sanitize();
	};
}
