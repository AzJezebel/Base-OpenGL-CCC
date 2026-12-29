#include "Gameplay/Behaviours/Repeat.h"

#include "Gameplay/GameSession.h"

#include <algorithm>

namespace Gameplay
{
	void Repeat::Describe(FieldVisitor& fields)
	{
		// Same order as Role
		static const std::vector<Choice> ROLES = {
			{ "copy", "Copied (block)" },
			{ "move", "Moved (end)" },
		};

		int index = static_cast<int>(m_role);
		fields.AddChoice({ "role", "Role", "Copied: a new one at each expansion.\nMoved: goes further at each expansion." }, ROLES, index);
		m_role = static_cast<Role>(index);

		fields.Add({ "step", "Step", "Distance to the next copy, in the direction of the expansion, in meters." }, m_step);
		fields.Add({ "every", "Every", "Expansions needed for each copy. 3: one copy every 3 blocks.", 1.f, 100.f }, m_every);
		m_every = std::max(m_every, 1);
	}

	// The copies are made by GameSession::SpawnExpansions
	void Repeat::OnUpdate(GameSession& game, const Resources::SceneObject& object, float /*dt*/) const
	{
		if (m_role == Role::MOVE)
			game.GetObjectState(object).m_offset = m_step * static_cast<float>(GetCount(game.GetExpansions()));
	}
}
