#include "Gameplay/Behaviours/Trigger.h"

#include "Gameplay/GameSession.h"

namespace Gameplay
{
	void Trigger::Describe(FieldVisitor& fields)
	{
		// Same order as Type
		static const std::vector<Choice> TYPES = {
			{ "checkpoint", "Checkpoint" },
			{ "kill", "Kill zone" },
			{ "exit", "Level exit" },
		};

		int index = static_cast<int>(m_type);
		fields.AddChoice({ "type", "Type" }, TYPES, index);
		m_type = static_cast<Type>(index);
	}

	void Trigger::OnTouch(GameSession& game, const Resources::SceneObject& object) const
	{
		switch (m_type)
		{
		case Type::CHECKPOINT:
			game.SetCheckpoint(object);
			break;
		case Type::KILL:
			game.RespawnPlayer();
			break;
		case Type::EXIT:
			game.CompleteLevel();
			break;
		}
	}
}
