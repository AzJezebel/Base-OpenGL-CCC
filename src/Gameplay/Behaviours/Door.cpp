#include "Gameplay/Behaviours/Door.h"

#include "Gameplay/GameSession.h"

namespace Gameplay
{
	void Door::Describe(FieldVisitor& fields)
	{
		fields.Add({ "openOffset", "Open offset", "Movement from closed to open, in meters." }, m_openOffset);
		fields.Add({ "speed", "Speed (m/s)", "", 0.1f, 50.f }, m_speed);
		fields.Add({ "startsOpen", "Starts open" }, m_startsOpen);
	}

	void Door::OnStart(GameSession& game, const Resources::SceneObject& object) const
	{
		if (!m_startsOpen)
			return;

		game.GetState<State>(object).m_open = true;
		game.GetObjectState(object).m_offset = m_openOffset;
	}

	void Door::OnUpdate(GameSession& game, const Resources::SceneObject& object, float dt) const
	{
		Resources::ObjectState& state = game.GetObjectState(object);
		const glm::vec3 target = game.GetState<State>(object).m_open ? m_openOffset : glm::vec3(0.f);
		const glm::vec3 toTarget = target - state.m_offset;
		const float distance = glm::length(toTarget);
		if (distance < 1e-4f)
			return;

		Resources::ObjectState next = state;
		const float step = m_speed * dt;
		next.m_offset = step >= distance ? target : state.m_offset + toTarget * (step / distance);

		// Waits instead of crushing the player
		if (object.m_solid && object.GetBounds(&next).Overlaps(game.GetPlayerBounds()))
			return;

		state = next;
	}

	void Door::OnSignal(GameSession& game, const Resources::SceneObject& object) const
	{
		bool& open = game.GetState<State>(object).m_open;
		open = !open;
	}
}
