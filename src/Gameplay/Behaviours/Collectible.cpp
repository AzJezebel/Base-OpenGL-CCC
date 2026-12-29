#include "Gameplay/Behaviours/Collectible.h"

#include "Gameplay/GameSession.h"

#include <cmath>

namespace Gameplay
{
	static constexpr float SPIN_SPEED = 120.f;   // degrees per second
	static constexpr float FLOAT_HEIGHT = 0.08f; // meters

	void Collectible::Describe(FieldVisitor& fields)
	{
		fields.Add({ "kind", "Kind", "Counted together on the screen, and asked by locked objects." }, m_kind);
		fields.Add({ "value", "Value" }, m_value);
	}

	void Collectible::OnStart(GameSession& game, const Resources::SceneObject& /*object*/) const
	{
		game.AddToTotal(m_kind, m_value);
	}

	void Collectible::OnUpdate(GameSession& game, const Resources::SceneObject& object, float /*dt*/) const
	{
		Resources::ObjectState& state = game.GetObjectState(object);
		state.m_spin = std::fmod(game.GetAnimationTime() * SPIN_SPEED, 360.f);
		state.m_offset.y = std::sin(glm::radians(state.m_spin)) * FLOAT_HEIGHT;
	}

	void Collectible::OnTouch(GameSession& game, const Resources::SceneObject& object) const
	{
		game.GetObjectState(object).m_gone = true;
		game.Collect(m_kind, m_value);
	}
}
