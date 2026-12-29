#include "Gameplay/Behaviours/LampSource.h"

#include "Gameplay/GameSession.h"

#include <cmath>

namespace Gameplay
{
	void LampSource::Describe(FieldVisitor& fields)
	{
		fields.Add({ "color", "Light color", "Red, green, blue.", 0.f, 1.f }, m_color);
		fields.Add({ "intensity", "Intensity", "", 0.f, 10.f }, m_intensity);
		fields.Add({ "range", "Range", "In meters.", 0.5f, 60.f }, m_range);
		fields.Add({ "direction", "Direction", "Turns with the object." }, m_direction);
		fields.Add({ "angle", "Angle", "Of the cone, in degrees. 360: in every direction.", 5.f, 360.f }, m_angle);
		fields.Add({ "flicker", "Flicker", "0: steady light. A fire is around 0.2.", 0.f, 1.f }, m_flicker);
		fields.Add({ "glow", "Glow", "The object itself is not darkened. With some flicker, it also moves like a flame." }, m_glow);
	}

	std::optional<LowRenderer::Lamp> LampSource::GetLamp() const
	{
		LowRenderer::Lamp lamp;
		lamp.m_direction = m_direction;
		lamp.m_color = m_color * m_intensity;
		lamp.m_range = m_range;
		lamp.m_angle = m_angle;
		return lamp;
	}

	void LampSource::OnUpdate(GameSession& game, const Resources::SceneObject& object, float /*dt*/) const
	{
		if (m_flicker <= 0.f)
			return;

		// Waves that never line up look random. Each lamp starts at a different moment.
		const float time = game.GetAnimationTime() + static_cast<float>(object.m_handle % 97) * 1.7f;
		const float wave = 0.5f * std::sin(time * 5.3f) + 0.3f * std::sin(time * 11.9f) + 0.2f * std::sin(time * 23.7f);

		Resources::ObjectState& state = game.GetObjectState(object);
		state.m_lampPower = 1.f + m_flicker * wave;
		if (m_glow)
		{
			state.m_flameTime = 1.f + time; // never 0
			state.m_scale = glm::vec3(1.f - 0.4f * m_flicker * wave, 1.f + m_flicker * wave, 1.f - 0.4f * m_flicker * wave);
		}
	}
}
