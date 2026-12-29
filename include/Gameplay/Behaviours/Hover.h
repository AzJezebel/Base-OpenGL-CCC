#pragma once

#include "Gameplay/Behaviour.h"

namespace Gameplay
{
	// Goes up and down around its place, without moving to the sides
	class Hover : public Behaviour
	{
	public:
		void Describe(FieldVisitor& fields) override;
		void OnUpdate(GameSession& game, const Resources::SceneObject& object, float dt) const override;

		float m_height = 0.12f;  // meters above and below
		float m_duration = 4.f;  // seconds to go up, down, and come back
	};
}
