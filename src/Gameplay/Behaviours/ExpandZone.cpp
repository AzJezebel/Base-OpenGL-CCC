#include "Gameplay/Behaviours/ExpandZone.h"

#include "Gameplay/GameSession.h"

namespace Gameplay
{
	void ExpandZone::Describe(FieldVisitor& fields)
	{
		fields.Add({ "prompt", "Prompt" }, m_prompt);
		fields.Add({ "maximum", "Maximum", "How many blocks the player can add.", 1.f, 200.f }, m_maximum);
	}

	void ExpandZone::OnTouch(GameSession& game, const Resources::SceneObject& object) const
	{
		if (game.GetExpansions() < m_maximum)
			game.OfferUse(object, m_prompt);
	}

	void ExpandZone::OnUse(GameSession& game, const Resources::SceneObject& /*object*/) const
	{
		game.OpenPanel(Panel::EXPAND);
	}
}
