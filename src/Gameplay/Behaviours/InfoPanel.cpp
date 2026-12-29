#include "Gameplay/Behaviours/InfoPanel.h"

#include "Gameplay/GameSession.h"
#include "Gameplay/Showroom.h"

namespace Gameplay
{
	void InfoPanel::Describe(FieldVisitor& fields)
	{
		fields.Add({ "title", "Title" }, m_title);
		Field text{ "text", "Text" };
		text.m_isLong = true;
		fields.Add(text, m_text);
		fields.Add({ "editable", "Editable", "The player can write in it. Unchecked: only read." }, m_editable);
		fields.Add({ "prompt", "Prompt", "Only if it is editable." }, m_prompt);
		fields.Add({ "range", "Range", "Shown when the player is closer than this, in meters.", 0.5f, 30.f }, m_range);
		fields.Add({ "height", "Height", "Bottom of the frame above the origin of the object, in meters.", -5.f, 10.f }, m_height);
		fields.Add({ "side", "Side", "Middle of the frame to the right of the object, in meters, so it does not hide it.", -5.f, 5.f }, m_side);
	}

	std::optional<Usage> InfoPanel::GetUsage() const
	{
		if (!m_editable)
			return std::nullopt;
		return Usage{ m_prompt, m_range, true };
	}

	std::optional<Reading> InfoPanel::Read(const GameSession& game, const Resources::SceneObject& object) const
	{
		Reading reading;
		reading.m_title = m_title;
		reading.m_lines = { m_text };
		if (m_editable)
		{
			reading.m_prompt = m_prompt;
			if (game.GetShowroom() != nullptr && !game.GetShowroom()->GetName(object.m_id).empty())
				reading.m_lines = { game.GetShowroom()->GetName(object.m_id) };
		}
		reading.m_range = m_range;
		reading.m_place = object.m_transform.m_position + glm::vec3(0.f, m_height, 0.f);
		reading.m_side = m_side;
		return reading;
	}

	void InfoPanel::OnUse(GameSession& game, const Resources::SceneObject& object) const
	{
		if (m_editable)
			game.OpenPanel(Panel::TEXT, object.m_id, m_title);
	}
}
