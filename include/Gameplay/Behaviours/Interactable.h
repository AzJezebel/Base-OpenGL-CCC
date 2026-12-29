#pragma once

#include "Gameplay/Behaviour.h"

#include <vector>

namespace Gameplay
{
	// The player looks at it and uses it: it sends a signal to its targets
	class Interactable : public Behaviour
	{
	public:
		void Describe(FieldVisitor& fields) override;
		std::optional<Usage> GetUsage() const override { return Usage{ m_prompt, m_distance }; }

		void OnUse(GameSession& game, const Resources::SceneObject& object) const override;

		std::string m_prompt = "Use";
		std::vector<std::string> m_targets; // ids
		float m_distance = 2.5f;
		std::string m_requiredKind;         // collectible needed, empty if none
		int m_requiredCount = 1;

	private:
		struct State
		{
			bool m_unlocked = false; // what it needs was already found once
		};
	};
}
