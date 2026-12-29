#pragma once

#include "Gameplay/Behaviour.h"

namespace Gameplay
{
	// A small plate with a name written by the player, on a part of the object: the model must have a
	// material named KeepPlate, with the image models/nameplate.png.
	class Nameplate : public Behaviour
	{
	public:
		void Describe(FieldVisitor& fields) override;
		bool NeedsId() const override { return true; } // the save knows a plate by the id of its object
		std::optional<Usage> GetUsage() const override;
		std::optional<Reading> Read(const GameSession& game, const Resources::SceneObject& object) const override;

		void OnUpdate(GameSession& game, const Resources::SceneObject& object, float dt) const override;
		void OnUse(GameSession& game, const Resources::SceneObject& object) const override;

		bool m_editable = true; // by the player
		std::string m_label = "Nameplate";
		std::string m_prompt = "Write the name";
	};
}
