#include "Gameplay/Behaviours/Hover.h"

#include "Gameplay/GameSession.h"

#include <glm/gtc/constants.hpp>

#include <cmath>

namespace Gameplay
{
	struct HoverState
	{
		float m_phase = 0.f; // in turns: changing the duration while playing does not make it jump
	};

	void Hover::Describe(FieldVisitor& fields)
	{
		fields.Add(Field::Slider("height", "Height (m)", "How far it goes above and below its place.", 0.f, 1.f), m_height);
		fields.Add(Field::Slider("duration", "Duration (s)", "Time to go up, down, and come back.", 0.5f, 20.f), m_duration);
	}

	void Hover::OnUpdate(GameSession& game, const Resources::SceneObject& object, float dt) const
	{
		float& phase = game.GetState<HoverState>(object).m_phase;
		phase = std::fmod(phase + dt / m_duration, 1.f);
		game.GetObjectState(object).m_offset.y = std::sin(phase * glm::two_pi<float>()) * m_height;
	}
}
