#pragma once

#include "Gameplay/Behaviour.h"

namespace Gameplay
{
	// Invisible zone where the player can make the room longer, see Repeat
	class ExpandZone : public Behaviour
	{
	public:
		void Describe(FieldVisitor& fields) override;
		bool IsPassable() const override { return true; }
		bool IsZone() const override { return true; }

		void OnTouch(GameSession& game, const Resources::SceneObject& object) const override;
		void OnUse(GameSession& game, const Resources::SceneObject& object) const override;

		std::string m_prompt = "Expand the room";
		int m_maximum = 20; // expansions
	};
}
