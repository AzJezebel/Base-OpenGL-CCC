#pragma once

#include "Gameplay/Behaviour.h"

namespace Gameplay
{
	// Picked up on contact, and counted by kind
	class Collectible : public Behaviour
	{
	public:
		void Describe(FieldVisitor& fields) override;
		bool IsPassable() const override { return true; }

		void OnStart(GameSession& game, const Resources::SceneObject& object) const override;
		void OnUpdate(GameSession& game, const Resources::SceneObject& object, float dt) const override;
		void OnTouch(GameSession& game, const Resources::SceneObject& object) const override;

		std::string m_kind = "coin"; // coin, key...
		int m_value = 1;
	};
}
