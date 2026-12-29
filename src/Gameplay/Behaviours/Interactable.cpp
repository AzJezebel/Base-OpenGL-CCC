#include "Gameplay/Behaviours/Interactable.h"

#include "Gameplay/GameSession.h"

namespace Gameplay
{
	void Interactable::Describe(FieldVisitor& fields)
	{
		fields.Add({ "prompt", "Prompt" }, m_prompt);
		fields.Add({ "distance", "Reach (m)", "", 0.5f, 20.f }, m_distance);
		fields.AddTargets({ "targets", "Opens / closes" }, m_targets);

		fields.BeginGroup("requires", !m_requiredKind.empty());
		fields.Add({ "kind", "Needs", "Kind of collectible needed, for example key. Empty: always works." }, m_requiredKind);
		if (!m_requiredKind.empty())
			fields.Add({ "count", "How many", "", 1.f, 1000.f }, m_requiredCount);
		fields.EndGroup();
	}

	void Interactable::OnUse(GameSession& game, const Resources::SceneObject& object) const
	{
		State& state = game.GetState<State>(object);

		if (!m_requiredKind.empty() && !state.m_unlocked)
		{
			if (game.GetCollected(m_requiredKind) < m_requiredCount)
			{
				game.ShowMessage("Needs " + m_requiredKind + " x" + std::to_string(m_requiredCount));
				return;
			}
			state.m_unlocked = true;
		}

		game.SendSignal(m_targets);
	}
}
