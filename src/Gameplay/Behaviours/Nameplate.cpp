#include "Gameplay/Behaviours/Nameplate.h"

#include "Gameplay/GameSession.h"
#include "Gameplay/Showroom.h"

namespace Gameplay
{
	static constexpr float REACH = 3.5f; // meters

	void Nameplate::Describe(FieldVisitor& fields)
	{
		fields.Add({ "label", "Label", "Name shown to the player." }, m_label);
		fields.Add({ "editable", "Editable", "The player can write in it. Unchecked: only read." }, m_editable);
		fields.Add({ "prompt", "Prompt" }, m_prompt);
	}

	std::optional<Usage> Nameplate::GetUsage() const
	{
		return Usage{ m_editable ? m_prompt : "", REACH, false, true };
	}

	void Nameplate::OnUpdate(GameSession& game, const Resources::SceneObject& object, float /*dt*/) const
	{
		if (game.GetShowroom() != nullptr)
			game.GetObjectState(object).m_detailTexture = game.GetShowroom()->GetPlate(object.m_id);
	}

	std::optional<Reading> Nameplate::Read(const GameSession& game, const Resources::SceneObject& object) const
	{
		Reading reading;
		reading.m_title = m_label;
		reading.m_emptyText = "No name yet";
		reading.m_prompt = m_editable ? m_prompt : "";
		if (game.GetShowroom() != nullptr)
		{
			if (const std::string& name = game.GetShowroom()->GetName(object.m_id); !name.empty())
				reading.m_lines = { name };
		}
		return reading;
	}

	void Nameplate::OnUse(GameSession& game, const Resources::SceneObject& object) const
	{
		if (m_editable)
			game.OpenPanel(Panel::NAME, object.m_id, m_label);
	}
}
