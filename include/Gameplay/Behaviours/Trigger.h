#pragma once

#include "Gameplay/Behaviour.h"

namespace Gameplay
{
	// Invisible zone, the size of the object
	class Trigger : public Behaviour
	{
	public:
		enum class Type
		{
			CHECKPOINT, // the player respawns here
			KILL,       // sends the player back to the last checkpoint
			EXIT        // completes the level
		};

		void Describe(FieldVisitor& fields) override;
		bool IsPassable() const override { return true; }
		bool IsZone() const override { return true; }

		void OnTouch(GameSession& game, const Resources::SceneObject& object) const override;

		Type m_type = Type::CHECKPOINT;
	};
}
