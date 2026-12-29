#pragma once

#include "Gameplay/Behaviour.h"

namespace Gameplay
{
	// Books with the titles written by the player. The model must have a material named KeepBooks,
	// with the image models/books.png (see BookSpines.h).
	class Bookshelf : public Behaviour
	{
	public:
		void Describe(FieldVisitor& fields) override;
		bool NeedsId() const override { return true; } // the save knows a shelf by the id of its object
		std::optional<Usage> GetUsage() const override;
		std::optional<Reading> Read(const GameSession& game, const Resources::SceneObject& object) const override;

		void OnUpdate(GameSession& game, const Resources::SceneObject& object, float dt) const override;
		void OnUse(GameSession& game, const Resources::SceneObject& object) const override;

		bool m_editable = true; // by the player
		std::string m_label = "Books";
		std::string m_prompt = "Write the titles";
	};
}
