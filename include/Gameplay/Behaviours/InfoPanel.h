#pragma once

#include "Gameplay/Behaviour.h"

namespace Gameplay
{
	// A text shown next to the object when the player comes close: history of a statue, advice...
	class InfoPanel : public Behaviour
	{
	public:
		void Describe(FieldVisitor& fields) override;
		bool NeedsId() const override { return m_editable; } // the save knows it by the id of its object
		std::optional<Usage> GetUsage() const override;
		std::optional<Reading> Read(const GameSession& game, const Resources::SceneObject& object) const override;
		void OnUse(GameSession& game, const Resources::SceneObject& object) const override;

		std::string m_title = "Title";
		std::string m_text = "Text";
		bool m_editable = false; // by the player
		std::string m_prompt = "Change the text";
		float m_range = 2.5f;    // meters
		float m_height = 1.5f;   // bottom of the frame, above the origin of the object
		float m_side = 1.25f;    // middle of the frame, to the right, so the text does not hide the object
	};
}
