#include "Gameplay/Behaviours/AdjustableHeight.h"

#include "Gameplay/GameSession.h"
#include "Gameplay/Showroom.h"

namespace Gameplay
{
	void AdjustableHeight::Describe(FieldVisitor& fields)
	{
		fields.Add({ "slot", "Slot", "The objects with the same slot move together." }, m_slot);
		fields.Add({ "label", "Label", "Name of the slider shown to the player." }, m_label);
		fields.Add({ "minimum", "Minimum", "Lowest position of the object, in meters.", 0.f, 20.f }, m_minimum);
		fields.Add({ "maximum", "Maximum", "Highest position of the object, in meters.", 0.f, 20.f }, m_maximum);
	}

	void AdjustableHeight::OnUpdate(GameSession& game, const Resources::SceneObject& object, float /*dt*/) const
	{
		if (game.GetShowroom() != nullptr)
			game.GetObjectState(object).m_offset.y = game.GetShowroom()->GetRaise(m_slot);
	}
}
