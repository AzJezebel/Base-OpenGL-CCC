#include "Resources/GameSettings.h"

#include <algorithm>

namespace Resources
{
	void GameSettings::Sanitize()
	{
		m_tickRate = std::clamp(m_tickRate, 30, 256);
		m_fov = std::clamp(m_fov, 10.f, 150.f);
		m_crosshair.m_size = std::clamp(m_crosshair.m_size, 1.f, 200.f);
		m_crosshair.m_thickness = std::clamp(m_crosshair.m_thickness, 1.f, 50.f);
		m_crosshair.m_gap = std::clamp(m_crosshair.m_gap, 0.f, 200.f);
		m_crosshair.m_opacity = std::clamp(m_crosshair.m_opacity, 0.f, 1.f);
		m_footsteps.m_volume = std::clamp(m_footsteps.m_volume, 0.f, 4.f);
		m_footsteps.m_pitchVariation = std::clamp(m_footsteps.m_pitchVariation, 0.f, 0.5f);
		m_movement.m_maxSpeed = std::max(m_movement.m_maxSpeed, 0.1f);
		m_movement.m_stepHeight = std::max(m_movement.m_stepHeight, 0.f);
		m_movement.m_fatigueDuration = std::max(m_movement.m_fatigueDuration, 0.01f);
		m_retro.m_lines = std::max(m_retro.m_lines, 16);
		m_retro.m_textureSize = std::max(m_retro.m_textureSize, 1);
		m_retro.m_textureColors = std::max(m_retro.m_textureColors, 2);
		m_retro.m_colorLevels = std::max(m_retro.m_colorLevels, 2);
		m_retro.m_bloomSize = std::clamp(m_retro.m_bloomSize, 1, 12);
		m_retro.m_lensFocus = std::max(m_retro.m_lensFocus, 0.1f);
		m_retro.m_wobbleSize = std::max(m_retro.m_wobbleSize, 0.1f);
	}
}
