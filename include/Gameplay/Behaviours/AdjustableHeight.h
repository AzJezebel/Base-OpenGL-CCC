#pragma once

#include "Gameplay/Behaviour.h"

namespace Gameplay
{
	// The player can move the object up and down in the panel of the room. The objects with the same slot
	// move together: frames, paintings, plates...
	class AdjustableHeight : public Behaviour
	{
	public:
		void Describe(FieldVisitor& fields) override;
		void OnUpdate(GameSession& game, const Resources::SceneObject& object, float dt) const override;

		std::string m_slot = "height";
		std::string m_label = "Height";
		float m_minimum = 0.f; // meters, for the center of the object
		float m_maximum = 5.f;
	};
}
