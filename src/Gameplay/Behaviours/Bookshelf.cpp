#include "Gameplay/Behaviours/Bookshelf.h"

#include "Gameplay/GameSession.h"
#include "Gameplay/Showroom.h"

namespace Gameplay
{
	static constexpr float REACH = 3.5f; // meters

	void Bookshelf::Describe(FieldVisitor& fields)
	{
		fields.Add({ "label", "Label", "Name shown to the player." }, m_label);
		fields.Add({ "editable", "Editable", "The player can write in it. Unchecked: only read." }, m_editable);
		fields.Add({ "prompt", "Prompt" }, m_prompt);
	}

	std::optional<Usage> Bookshelf::GetUsage() const
	{
		return Usage{ m_editable ? m_prompt : "", REACH };
	}

	void Bookshelf::OnUpdate(GameSession& game, const Resources::SceneObject& object, float /*dt*/) const
	{
		if (game.GetShowroom() != nullptr)
			game.GetObjectState(object).m_detailTexture = game.GetShowroom()->GetBookSpines(object.m_id);
	}

	std::optional<Reading> Bookshelf::Read(const GameSession& game, const Resources::SceneObject& object) const
	{
		Reading reading;
		reading.m_title = m_label;
		reading.m_emptyText = "No title yet";
		reading.m_prompt = m_editable ? m_prompt : "";
		if (game.GetShowroom() != nullptr)
		{
			reading.m_lines = game.GetShowroom()->GetBooks(object.m_id);
		}
		return reading;
	}

	void Bookshelf::OnUse(GameSession& game, const Resources::SceneObject& object) const
	{
		if (m_editable)
			game.OpenPanel(Panel::BOOKS, object.m_id, m_label);
	}
}
